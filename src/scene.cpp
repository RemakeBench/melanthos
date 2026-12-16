#include "scene.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace polis {
namespace {

bool finite(V3 v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

uint32_t indexOf(size_t n) {
    if (n >= NONE) throw std::overflow_error("scene exceeds 32-bit addressing");
    return static_cast<uint32_t>(n);
}

struct Box {
    V3 lo{std::numeric_limits<float>::max()}, hi{-std::numeric_limits<float>::max()};
    void include(V3 p) {
        lo = {std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi = {std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    void include(const Box& b) {
        lo = {std::min(lo.x,b.lo.x),std::min(lo.y,b.lo.y),std::min(lo.z,b.lo.z)};
        hi = {std::max(hi.x,b.hi.x),std::max(hi.y,b.hi.y),std::max(hi.z,b.hi.z)};
    }
    V3 centre() const { return (lo+hi)*.5f; }
    float area() const {
        if (hi.x < lo.x) return 0;
        V3 e=hi-lo;
        return e.x*e.y + e.z*(e.x+e.y); // half area; ratios only
    }
};

// Conservatively cover reconstruction/transform rounding and zero-thickness
// boxes. Small meshes at the origin need much less slack than distant ridges.
void pad(Box& b) {
    V3 e=(maxv(absv(b.lo),absv(b.hi))+V3(1))*(6*std::numeric_limits<float>::epsilon());
    b.lo-=e;
    b.hi+=e;
}

struct Ref {
    Box box;
    uint32_t id;
};

constexpr int BINS=16;
struct Bin {
    Box box;
    uint32_t n=0;
    void include(const Bin& other) { box.include(other.box); n+=other.n; }
    float cost() const { return box.area()*float(n); }
};

struct Cut {
    float cost=std::numeric_limits<float>::max();
    int axis=-1, firstRight=0;
    float offset=0, scale=0;
    int bin(const Ref& r) const {
        int i=int((r.box.centre()[axis]-offset)*scale);
        return std::clamp(i,0,BINS-1);
    }
};

// Split one permutation of primitive references. The output nodes use
// consecutive sibling pairs, so traversal needs only one child pointer.
class Builder {
    std::vector<Node>& nodes;
    Ref* refs;
    uint32_t base;
    int depthLimit;
    bool top;

    static Cut choose(Ref* begin,Ref* end,const Box& centres) {
        Cut best;
        for (int axis=0;axis<3;axis++) {
            float extent=centres.hi[axis]-centres.lo[axis];
            if (extent<1e-9f) continue;
            Cut cut;
            cut.axis=axis;
            cut.scale=BINS/extent;
            cut.offset=centres.lo[axis];
            Bin bins[BINS];
            for (Ref* it=begin;it!=end;++it) {
                Bin& b=bins[cut.bin(*it)];
                b.box.include(it->box);
                b.n++;
            }
            float rightCost[BINS];
            Bin right,left;
            for (int i=BINS-1;i>0;--i) {
                right.include(bins[i]);
                rightCost[i]=right.cost();
            }
            for (int i=1;i<BINS;++i) {
                left.include(bins[i-1]);
                float cost=left.cost()+rightCost[i];
                if (cost<best.cost) {
                    cut.firstRight=i;
                    cut.cost=cost;
                    best=cut;
                }
            }
        }
        return best;
    }

    void split(uint32_t index,Ref* begin,Ref* end,int depth) {
        Box bounds,centres;
        for (auto it=begin;it!=end;++it) {
            bounds.include(it->box);
            centres.include(it->box.centre());
        }
        uint32_t n=uint32_t(end-begin);
        nodes[index]={bounds.lo,base+uint32_t(begin-refs),bounds.hi,n};
        if (n<=(top ? 1u : 2u) || depth>=depthLimit) return;
        Cut cut=choose(begin,end,centres);
        // Traversing a whole BLAS costs more than a triangle test.
        float traversal=top ? .18f : 1.f;
        if (n<=(top ? 2u : 6u) && cut.cost >= bounds.area()*(n-traversal)) return;
        Ref* mid=begin;
        if (cut.axis>=0) {
            mid=std::partition(begin,end,[&](const Ref& r) { return cut.bin(r)<cut.firstRight; });
        }
        // Coincident centroids or a pathological sequence of one-sided cuts.
        if (mid==begin || mid==end || (depth>=depthLimit-8 && std::min(mid-begin,end-mid)*4<n))
            mid=begin+n/2;
        uint32_t first=indexOf(nodes.size());
        indexOf(nodes.size()+1);
        nodes[index].count=0;
        nodes[index].first=first;
        nodes.resize(nodes.size()+2);
        split(first,begin,mid,depth+1);
        split(first+1,mid,end,depth+1);
    }

public:
    Builder(std::vector<Node>& out,std::vector<Ref>& data,uint32_t base,bool tlas)
        : nodes(out), refs(data.data()), base(base),
          depthLimit(tlas?TLAS_DEPTH:BLAS_DEPTH), top(tlas) {
        if (data.empty()) return;
        indexOf(base+data.size());
        uint32_t root=indexOf(nodes.size());
        nodes.emplace_back();
        split(root,refs,refs+data.size(),0);
    }
};

bool validTriangle(V3 a,V3 b,V3 c,Mat mat) {
    if (mat>=MAT_COUNT || !finite(a) || !finite(b) || !finite(c))
        throw std::invalid_argument("non-finite triangle or invalid material");
    return length2(cross(b-a,c-a))>1e-28f;
}

} // namespace

void Mesh::tri(V3 a,V3 b,V3 c,Mat mat,Tint color) {
    if (validTriangle(a,b,c,mat)) tris.push_back({a,mat,b-a,color,c-a,NONE});
}

void Mesh::smooth(V3 a,V3 b,V3 c,V3 na,V3 nb,V3 nc,Mat mat,Tint color) {
    if (!validTriangle(a,b,c,mat)) return;
    V3 fallback=cross(b-a,c-a);
    auto encode=[&](V3 n){ return packNormal(finite(n) && length2(n)>0 ? n : fallback); };
    tris.push_back({a,mat,b-a,color,c-a,indexOf(normals.size())});
    normals.push_back({encode(na),encode(nb),encode(nc)});
}

uint32_t Scene::intern(std::string_view name) {
    auto [it,added]=lookup_.try_emplace(std::string(name),indexOf(labels_.size()));
    if (added) labels_.emplace_back(name);
    return it->second;
}

MeshId Scene::addMesh(std::string_view name,Mesh mesh) {
    if (mesh.tris.empty()) throw std::invalid_argument("empty mesh: "+std::string(name));
    std::vector<Ref> refs(mesh.tris.size());
    indexOf(smooth.size()+mesh.normals.size());
    for (size_t i=0;i<mesh.tris.size();i++) {
        Tri& t=mesh.tris[i];
        if (t.smooth!=NONE) {
            if (t.smooth>=mesh.normals.size()) throw std::invalid_argument("invalid normal index");
            t.smooth+=uint32_t(smooth.size());
        }
        Box box{t.a,t.a};
        box.include(t.a+t.e1);
        box.include(t.a+t.e2);
        pad(box);
        refs[i]={box,indexOf(i)};
    }
    uint32_t root=indexOf(blas.size());
    Builder build(blas,refs,indexOf(tris.size()),false);
    smooth.insert(smooth.end(),mesh.normals.begin(),mesh.normals.end());
    for (const Ref& r:refs) tris.push_back(mesh.tris[r.id]);
    MeshId id=indexOf(meshes_.size());
    meshes_.push_back({intern(name),root,indexOf(mesh.tris.size())});
    return id;
}

uint32_t Scene::place(MeshId mesh,const Affine& pose,Mat mat,Tint color,
                      const Motion& motion,std::string_view label) {
    if (mesh>=meshes_.size() || (mat!=INHERIT && mat>=MAT_COUNT))
        throw std::invalid_argument("invalid placement mesh or material");
    uint32_t name=label.empty() ? meshes_[mesh].name : intern(label);
    float det=determinant(pose);
    if (!std::isfinite(det) || std::abs(det)<1e-20f || !finite(pose.p))
        throw std::invalid_argument("singular or invalid placement: "+labels_[name]);
    uint32_t mid=NONE;
    if (motion.angle!=0 || length2(motion.velocity)!=0 || length2(motion.amplitude)!=0) {
        if (!finite(motion.velocity) || !finite(motion.amplitude) ||
            !finite(motion.axis) || !finite(motion.pivot) ||
            !std::isfinite(motion.angle+motion.hz+motion.phase) ||
            (motion.angle!=0 && length2(motion.axis)==0))
            throw std::invalid_argument("invalid motion: "+labels_[name]);
        mid=indexOf(motions_.size());
        motions_.push_back(motion);
    }
    uint32_t id=indexOf(placements_.size());
    placements_.push_back({pose,mesh,mat,color,mid,name});
    return id;
}

Instance Scene::evaluate(uint32_t id,V3& lo,V3& hi) const {
    const Placement& item=placements_[id];
    const Shape& mesh=meshes_[item.mesh];
    Affine a=item.pose;
    V3 velocity{};
    if (item.motion!=NONE) {
        const Motion& m=motions_[item.motion];
        float omega=TAU*m.hz, arg=omega*time+m.phase, wave=sinf(arg);
        if (m.angle!=0)
            a=a*translate(m.pivot)*rotate(m.axis,m.angle*wave)*translate(-m.pivot);
        a.p+=m.velocity*time+m.amplitude*wave;
        velocity=m.velocity+m.amplitude*(omega*cosf(arg));
    }
    const Node& root=blas[mesh.root];
    V3 centre=point(a,(root.lo+root.hi)*.5f);
    V3 half=(root.hi-root.lo)*.5f;
    V3 radius=absv(a.x)*half.x+absv(a.y)*half.y+absv(a.z)*half.z+absv(velocity)*(.5f*shutter);
    Box world{centre-radius,centre+radius};
    pad(world);
    lo=world.lo;
    hi=world.hi;
    return {inverse(a),velocity,mesh.root,item.mat,item.color,id,0};
}

void Scene::build(float t,float duration) {
    if (!std::isfinite(t) || !std::isfinite(duration) || duration<0)
        throw std::invalid_argument("invalid time or shutter");
    time=t;
    shutter=duration;
    tlas.clear();
    std::vector<Ref> refs(placements_.size());
    std::vector<Instance> unsorted(placements_.size());
    for (uint32_t i=0;i<refs.size();i++) {
        refs[i].id=i;
        unsorted[i]=evaluate(i,refs[i].box.lo,refs[i].box.hi);
    }
    Builder build(tlas,refs,0,true);
    instances.resize(refs.size());
    for (size_t i=0;i<refs.size();i++) instances[i]=unsorted[refs[i].id];
}

void Scene::update(float t,float duration) {
    if (instances.size()!=placements_.size()) return build(t,duration);
    if (!std::isfinite(t) || !std::isfinite(duration) || duration<0)
        throw std::invalid_argument("invalid time or shutter");
    if (time==t && shutter==duration) return;
    time=t;
    shutter=duration;
    if (motions_.empty()) return;
    // Refit bottom up; children always follow their parents in memory.
    for (auto it=tlas.rbegin();it!=tlas.rend();++it) {
        Box box;
        if (it->count) {
            for (uint32_t i=it->first;i<it->first+it->count;++i) {
                Box bounds;
                instances[i]=evaluate(instances[i].id,bounds.lo,bounds.hi);
                box.include(bounds);
            }
        } else {
            const Node& a=tlas[it->first];
            const Node& b=tlas[it->first+1];
            box={minv(a.lo,b.lo), maxv(a.hi,b.hi)};
        }
        it->lo=box.lo;
        it->hi=box.hi;
    }
}

void Scene::addCamera(std::string_view name,const Camera& camera) {
    if (findCamera(name)) throw std::invalid_argument("duplicate camera: "+std::string(name));
    cameras.push_back({std::string(name),camera});
}

const Camera* Scene::findCamera(std::string_view name) const {
    for (const auto& view:cameras) if (view.name==name) return &view.camera;
    return nullptr;
}

std::string_view Scene::label(uint32_t placementId) const {
    return labels_.at(placements_.at(placementId).label);
}

std::vector<InventoryItem> Scene::inventory() const {
    std::vector<InventoryItem> result;
    std::vector<uint32_t> slot(labels_.size(),NONE);
    for (uint32_t id=0;id<placements_.size();++id) {
        const auto& p=placements_[id];
        V3 lo,hi;
        evaluate(id,lo,hi);
        uint32_t& i=slot[p.label];
        if (i==NONE) {
            i=indexOf(result.size());
            result.push_back({labels_[p.label],lo,hi,0,0});
        }
        auto& item=result[i];
        item.lo=minv(lo,item.lo);
        item.hi=maxv(hi,item.hi);
        item.instances++;
        item.triangles+=meshes_[p.mesh].count;
    }
    return result;
}

namespace {

// Private cache on the render host. Use the native POD layout directly for
// large arrays. Bump the version on any incompatible semantic or field change.
constexpr uint64_t CACHE_MAGIC=0x53494c4f50485642ull;
constexpr uint32_t CACHE_VERSION=2;

struct Writer {
    std::ofstream out;
    explicit Writer(const std::filesystem::path& file) {
        out.exceptions(std::ios::badbit | std::ios::failbit);
        out.open(file,std::ios::binary | std::ios::trunc);
    }
    template<class T> void data(const T* p,size_t n) {
        static_assert(std::is_trivially_copyable_v<T>);
        if (n) out.write(reinterpret_cast<const char*>(p),sizeof(T)*n);
    }
    template<class T> void value(const T& v) { data(&v,1); }
    template<class Container> void array(const Container& v) {
        value(indexOf(v.size()));
        data(v.data(),v.size());
    }
};

struct Reader {
    std::ifstream in;
    uintmax_t remaining;
    explicit Reader(const std::filesystem::path& file) {
        in.exceptions(std::ios::badbit | std::ios::failbit);
        in.open(file,std::ios::binary | std::ios::ate);
        remaining=uintmax_t(in.tellg());
        in.seekg(0);
    }
    void require(bool ok) {
        if (!ok) throw std::runtime_error("incompatible or incomplete scene cache");
    }
    template<class T> void data(T* p,size_t n) {
        static_assert(std::is_trivially_copyable_v<T>);
        require(n<=remaining/sizeof(T));
        if (n) in.read(reinterpret_cast<char*>(p),sizeof(T)*n);
        remaining-=sizeof(T)*n;
    }
    template<class T> T value() { T v; data(&v,1); return v; }
    uint32_t count(size_t bytes) {
        uint32_t n=value<uint32_t>();
        require(n<NONE && n<=remaining/bytes);
        return n;
    }
    template<class Container> void array(Container& v) {
        v.resize(count(sizeof(typename Container::value_type)));
        data(v.data(),v.size());
    }
};

} // namespace

void Scene::save(const std::filesystem::path& file) const {
    if (instances.size()!=placements_.size()) throw std::logic_error("build scene before saving");
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path());
    // Publish by rename only after a complete write. Other render jobs may
    // be reading the existing cache while a builder is replacing it.
    std::filesystem::path temp=file;
    temp+=".tmp."+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    try {
        Writer w(temp);
        w.value(CACHE_MAGIC);
        w.value(CACHE_VERSION);
        w.value(MAT_COUNT);
        w.value(time);
        w.value(shutter);
        w.array(tris);
        w.array(smooth);
        w.array(blas);
        w.array(tlas);
        w.array(instances);
        w.array(lamps);
        w.array(plumes);
        w.array(wakes);
        w.array(meshes_);
        w.array(placements_);
        w.array(motions_);
        w.value(indexOf(labels_.size()));
        for (const auto& name:labels_) w.array(name);
        w.value(indexOf(cameras.size()));
        for (const auto& view:cameras) {
            w.array(view.name);
            w.value(view.camera);
        }
        w.value(CACHE_MAGIC);
        w.out.close();
        std::filesystem::rename(temp,file);
    } catch (...) {
        std::error_code ec;
        std::filesystem::remove(temp,ec);
        throw;
    }
}

Scene Scene::load(const std::filesystem::path& file) {
    Reader r(file);
    r.require(r.value<uint64_t>()==CACHE_MAGIC && r.value<uint32_t>()==CACHE_VERSION &&
              r.value<Mat>()==MAT_COUNT);
    Scene s;
    s.time=r.value<float>();
    s.shutter=r.value<float>();
    r.array(s.tris);
    r.array(s.smooth);
    r.array(s.blas);
    r.array(s.tlas);
    r.array(s.instances);
    r.array(s.lamps);
    r.array(s.plumes);
    r.array(s.wakes);
    r.array(s.meshes_);
    r.array(s.placements_);
    r.array(s.motions_);
    for (uint32_t i=0,n=r.count(sizeof(uint32_t));i<n;i++) {
        std::string name;
        r.array(name);
        r.require(s.intern(name)==i);
    }
    s.cameras.resize(r.count(sizeof(uint32_t)+sizeof(Camera)));
    for (auto& view:s.cameras) {
        r.array(view.name);
        view.camera=r.value<Camera>();
    }
    r.require(r.value<uint64_t>()==CACHE_MAGIC && r.remaining==0 &&
              s.instances.size()==s.placements_.size() &&
              s.instances.empty()==s.tlas.empty() && s.tris.empty()==s.blas.empty());
    return s;
}

} // namespace polis
