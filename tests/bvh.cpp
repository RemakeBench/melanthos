// Run bvh_test from the build directory. Optional --stress times a million
// unique synthetic triangles, 200k moving instances and one TLAS refit.
#include "scene.hpp"

#include <array>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>

namespace {
using namespace polis;

void require(bool condition,const char* what) {
    if (!condition) throw std::runtime_error(what);
}

struct Ray { V3 o,d; };
struct Hit { float t=1e20f; uint32_t id=NONE; };

bool intersects(const Node& node,Ray ray,float tmax) {
    float tmin=0;
    for (int i=0;i<3;++i) {
        if (ray.d[i]==0) {
            if (ray.o[i]<node.lo[i] || ray.o[i]>node.hi[i]) return false;
            continue;
        }
        float a=(node.lo[i]-ray.o[i])/ray.d[i];
        float b=(node.hi[i]-ray.o[i])/ray.d[i];
        tmin=std::max(tmin,std::min(a,b));
        tmax=std::min(tmax,std::max(a,b));
    }
    return tmin<=tmax;
}

void testTri(Hit& hit,Ray ray,uint32_t id,V3 a,V3 u,V3 v) {
    V3 s=ray.o-a, p=cross(ray.d,v), q=cross(s,u);
    float d=dot(u,p);
    if (std::abs(d)<1e-10f) return;
    float x=dot(s,p)/d, y=dot(ray.d,q)/d, t=dot(v,q)/d;
    if (x>=0 && y>=0 && x+y<=1 && t>1e-5f && t<hit.t) hit={t,id};
}

template<int depth,class Visit>
void walk(const std::vector<Node>& nodes,uint32_t root,Ray ray,Hit& hit,Visit visit) {
    uint32_t stack[depth+1]={root};
    int n=1;
    while (n) {
        const Node& node=nodes.at(stack[--n]);
        if (!intersects(node,ray,hit.t)) continue;
        if (node.count==0) {
            require(n+2<=depth+1,"stack overflow");
            stack[n++]=node.first+1;
            stack[n++]=node.first;
        } else for (uint32_t k=0;k<node.count;k++) visit(node.first+k);
    }
}

Hit trace(const Scene& scene,Ray ray,float dt) {
    Hit hit;
    walk<TLAS_DEPTH>(scene.tlas,0,ray,hit,[&](uint32_t i) {
        const Instance& inst=scene.instances.at(i);
        Ray local{point(inst.inv,ray.o-inst.velocity*dt),vector(inst.inv,ray.d)};
        walk<BLAS_DEPTH>(scene.blas,inst.root,local,hit,[&](uint32_t j) {
            const Tri& t=scene.tris.at(j);
            testTri(hit,local,inst.id,t.a,t.e1,t.e2);
        });
    });
    return hit;
}

// Isolated, slightly tilted triangles with clear gaps. Exercise global
// smooth-index remapping when successive meshes append their own normals.
Mesh data(int side) {
    Mesh m;
    m.tris.reserve(side*side);
    for (int x=0;x<side;x++) for (int y=0;y<side;y++) {
        V3 a=V3{float(x),float(y),.5f*std::sin(float(x+y))}/float(side);
        V3 b=a+V3{.8f,0,.06f}/float(side);
        V3 c=a+V3{0,.8f,.12f}/float(side);
        V3 n=normalize(cross(b-a,c-a));
        if ((x+y)%2) m.smooth(a,b,c,n,n,n,MARBLE,0xabc123);
        else m.tri(a,b,c,IRON);
    }
    return m;
}

struct Source {
    MeshId mesh;
    Affine pose;
    Motion motion;

    Affine forward(float time,float dt) const {
        float omega=TAU*motion.hz, arg=omega*time+motion.phase;
        float wave=std::sin(arg);
        Affine a=pose*translate(motion.pivot)*rotate(motion.axis,motion.angle*wave)*
                 translate(-motion.pivot);
        a.p+=motion.velocity*(time+dt)+motion.amplitude*(wave+omega*dt*std::cos(arg));
        return a;
    }
};

void checkRays(const Scene& s,const std::vector<Source>& objects,const std::vector<Mesh>& meshes) {
    std::mt19937 gen(771);
    for (int i=0;i<768;i++) {
        float dt=(float(i%3)-1)*s.shutter*.5f;
        uint32_t id=gen()%objects.size();
        const Source& target=objects[id];
        const auto& tris=meshes[target.mesh].tris;
        const Tri& tri=tris[gen()%tris.size()];
        Affine pose=target.forward(s.time,dt);
        V3 centre=point(pose,tri.a+(tri.e1+tri.e2)/3);
        V3 dir=normalize(vector(pose,{.15f,-.15f,1}));
        Ray ray{centre-dir*1.2f,dir};
        if (i%5==0) ray.d={0,1,0}; // misses, parallel slabs, incidental hits
        Hit brute;
        for (uint32_t j=0;j<objects.size();++j) {
            const Source& src=objects[j];
            Affine a=src.forward(s.time,dt);
            for (const Tri& t:meshes[src.mesh].tris)
                testTri(brute,ray,j,point(a,t.a),vector(a,t.e1),vector(a,t.e2));
        }
        Hit hit=trace(s,ray,dt);
        require(i%5==0 || brute.id!=NONE,"invalid target ray");
        require(brute.id==hit.id && std::abs(brute.t-hit.t)<1e-4f,"BVH and world brute force differ");
    }
}

template<class T>
bool identical(const std::vector<T>& a,const std::vector<T>& b) {
    return a.size()==b.size() && !std::memcmp(a.data(),b.data(),a.size()*sizeof(T));
}

// Version 2 ends with cameras immediately followed by the trailer. Make a
// small v2 fixture by dropping v3's empty cycle table from a no-cycle scene.
void legacyFixture(const std::filesystem::path& path) {
    std::fstream file;
    file.exceptions(std::ios::badbit | std::ios::failbit);
    file.open(path,std::ios::binary | std::ios::in | std::ios::out);
    uint32_t version;
    file.seekg(sizeof(uint64_t));
    file.read(reinterpret_cast<char*>(&version),sizeof(version));
    require(version==3,"new saves must use version 3");
    version=2;
    file.seekp(sizeof(uint64_t));
    file.write(reinterpret_cast<const char*>(&version),sizeof(version));
    auto end=std::filesystem::file_size(path)-sizeof(uint32_t);
    file.seekg(end-sizeof(uint64_t));
    uint32_t count;
    uint64_t trailer;
    file.read(reinterpret_cast<char*>(&count),sizeof(count));
    require(count==0,"expected empty cycle table");
    file.read(reinterpret_cast<char*>(&trailer),sizeof(trailer));
    file.seekp(end-sizeof(uint64_t));
    file.write(reinterpret_cast<const char*>(&trailer),sizeof(trailer));
    file.close();
    std::filesystem::resize_file(path,end);
}

void check() {
    std::mt19937 gen(35);
    std::uniform_real_distribution<float> dist(-1,1);
    for (int i=0;i<10000;i++) {
        V3 n=normalize({dist(gen),dist(gen),dist(gen)});
        require(length(n-unpackNormal(packNormal(n)))<.00008f,"normal encoding error");
    }
    require(tint(untint(0x3345fe))==0x3345fe,"tint encoding error");
    Scene s;
    s.build();
    require(s.tlas.empty(),"unexpected empty-scene root");
    std::vector<Mesh> meshes{data(5),data(10),data(7)};
    for (auto& mesh:meshes) s.addMesh("synthetic",mesh);
    for (const Tri& t:s.tris) {
        require((t.mat==MARBLE)==(t.smooth!=NONE),"lost triangle material");
        if (t.smooth!=NONE) {
            require(t.tint==0xabc123,"lost tint");
            V3 n=unpackNormal(s.smooth.at(t.smooth).a);
            require(dot(n,normalize(cross(t.e1,t.e2)))>.9999f,"wrong smooth normal");
        }
    }
    std::vector<Source> sources;
    for (int i=0;i<32;i++) {
        Affine a=translate({5.f*(i%8),5.f*(i/8),0})*rotX(i*.41f)*rotY(-i*.32f)*
                 rotZ(i*.74f)*scale({i%2?-.4f:1.5f,1.3f,.75f});
        a.z+=a.x*.32f;
        Motion motion;
        if (i%3) {
            motion.velocity={.1f,-.13f,.6f};
            motion.amplitude={0,0,.5f};
            motion.hz=.8f;
            motion.phase=i*.3f;
            motion.pivot={.5f,.5f,0};
            motion.axis={1,-1,2};
            motion.angle=.7f;
        }
        MeshId mesh=i%meshes.size();
        sources.push_back({mesh,a,motion});
        require(s.place(mesh,a,i%2?GOLD:INHERIT,0xaabbcc,motion,i%2?"odd":"")==uint32_t(i),
                "bad placement id");
        V3 n=normal(inverse(a),{0,0,1});
        require(std::abs(dot(n,a.x))+std::abs(dot(n,a.y))<1e-5f,"wrong normal transform");
    }
    s.addCamera("test",Camera{});
    s.lamps.push_back({{1,2,3},.15f,{.2f,.3f,.4f}});
    s.plumes.push_back({{1,2,3},4,{2,0,0},.1f});
    s.wakes.push_back({{4,0,-1},2.5f,{1,0,-.25f},10});
    s.wakes.push_back({{-7,0,9},3.5f,{-.5f,0,2},22});
    require(s.placementCount()==sources.size(),"placement count before build");
    std::vector<Instance> early;
    for (uint32_t i=0;i<s.placementCount();++i) early.push_back(s.placementInstance(i));
    bool outOfRange=false;
    try { s.placementInstance(s.placementCount()); }
    catch (const std::out_of_range&) { outOfRange=true; }
    require(outOfRange,"unchecked placement id");
    s.build(0,.12f);
    require(s.placementCount()==s.instances.size(),"placement count after build");
    for (const auto& inst:s.instances) {
        const Instance& first=early.at(inst.id);
        require(first.id==inst.id && first.root==inst.root,"placement changed on TLAS build");
    }
    checkRays(s,sources,meshes);
    s.update(2.1f,.1f);
    for (const auto& inst:s.instances) {
        Instance current=s.placementInstance(inst.id);
        require(current.id==inst.id && current.root==inst.root &&
                length(current.inv.p-inst.inv.p)<1e-6f,"placement query after motion");
    }
    checkRays(s,sources,meshes);
    auto path=std::filesystem::path("bvh_test_"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count())+".bin");
    s.save(path);
    Scene loaded=Scene::load(path);
    legacyFixture(path);
    Scene legacy=Scene::load(path);
    std::filesystem::resize_file(path,std::filesystem::file_size(path)-1);
    bool rejected=false;
    try { Scene::load(path); }
    catch (const std::exception&) { rejected=true; }
    std::filesystem::remove(path);
    require(rejected,"accepted truncated cache");
    require(loaded.findCamera("test") && loaded.meshCount()==3 && loaded.label(0)=="synthetic" &&
            loaded.inventory().size()==2 && loaded.inventory()[1].instances==16,"lost metadata");
    require(identical(s.tris,loaded.tris) && identical(s.smooth,loaded.smooth) &&
            identical(s.blas,loaded.blas) && identical(s.tlas,loaded.tlas) &&
            identical(s.instances,loaded.instances) && identical(s.lamps,loaded.lamps) &&
            identical(s.plumes,loaded.plumes) && identical(s.wakes,loaded.wakes),
            "cache data mismatch");
    loaded.update(-.5f,.03f);
    legacy.update(-.5f,.03f);
    require(identical(legacy.instances,loaded.instances) && identical(legacy.tlas,loaded.tlas) &&
            identical(legacy.wakes,loaded.wakes),"version 2 motion compatibility");
    checkRays(loaded,sources,meshes);
    loaded.update(2.1f,.1f);
    require(identical(s.instances,loaded.instances) && identical(s.tlas,loaded.tlas),
            "non-deterministic time sampling");
    std::cout<<"BVH ok: 2304 world-space ray comparisons, 10000 normals, animated refit, cache\n";
}

const Instance& byId(const Scene& s,uint32_t id) {
    for (const Instance& inst:s.instances) if (inst.id==id) return inst;
    throw std::runtime_error("missing placement");
}

void nearPose(const Instance& inst,Affine expected) {
    Affine a=inverse(inst.inv);
    require(length(a.x-expected.x)<1e-5f && length(a.y-expected.y)<1e-5f &&
            length(a.z-expected.z)<1e-5f && length(a.p-expected.p)<1e-5f,
            "incorrect animation transform");
}

void checkCycles() {
    Scene scene;
    Mesh tri;
    tri.tri({},{.12f,0,0},{0,.12f,0},WOOD);
    MeshId mesh=scene.addMesh("cycle",std::move(tri));
    scene.place(mesh,translate({20,0,0}));
    Motion m{{1.2f,0,0},{0,.25f,0},.5f,.25f,{.25f,.2f,0},{1,0,0},.3f};
    Affine rest=translate({5,1,0})*rotY(.3f)*scale({-2,1.25f,.5f});
    uint32_t id=scene.place(mesh,rest,INHERIT,WHITE,m,"moving");
    uint32_t other=scene.place(mesh,translate({-12,1,0}));

    std::array<Affine,4> keys{Affine{},translate({2,0,0})*rotZ(.5f*PI),
                             translate({2,2,0})*rotZ(PI),translate({0,2,0})*rotZ(-.5f*PI)};
    auto reject=[&](uint32_t index,std::span<const Affine> samples,float hz,float phase=0) {
        try { scene.animate(index,samples,hz,phase); }
        catch (const std::invalid_argument&) { return; }
        throw std::runtime_error("accepted invalid cycle");
    };
    float nan=std::numeric_limits<float>::quiet_NaN();
    reject(NONE,keys,1);
    reject(id,{},1);
    reject(id,std::span(keys).first(1),1);
    reject(id,keys,0);
    reject(id,keys,-1);
    reject(id,keys,std::numeric_limits<float>::infinity());
    reject(id,keys,1,nan);
    reject(id,std::array{Affine{},scale(0)},1);
    reject(id,std::array{Affine{},scale({-1,1,1})},1);
    reject(id,std::array{Affine{},translate({nan,0,0})},1);

    // A cycle alone must drive update(), even for a placement that had no
    // original Motion. Exercise replacement and same-time re-evaluation.
    Scene simple;
    auto simpleId=simple.place(simple.addMesh("simple",data(1)));
    simple.build(0,0);
    simple.animate(simpleId,keys,1);
    simple.update(.125f,0);
    nearPose(simple.instances.front(),translate({1,0,0})*rotZ(.25f*PI));
    simple.animate(simpleId,keys,1,-.5f*PI);
    simple.update(.125f,0);
    nearPose(simple.instances.front(),translate({0,1,0})*rotZ(-.25f*PI));

    // Mirrored shear and a full half-turn must retain an invertible frame.
    Affine shear=scale({2,1,-1});
    shear.y.x=.4f;
    Affine flip{{-1,0,0},{0,-1,0},{0,0,1},{}};
    scene.animate(other,std::array{shear,flip*shear},1);
    scene.animate(id,keys,.5f,.5f*PI);
    keys.fill(scale(0)); // the scene must own a copy
    scene.build(-.25f,.125f);
    nearPose(byId(scene,other),translate({-12,1,0})*rotZ(.5f*PI)*shear);

    auto verify=[&](const Scene& s,V3 p,float angle,V3 derivative) {
        float arg=PI*s.time+m.phase;
        Affine carrier=rest*translate(m.pivot)*rotX(m.angle*std::sin(arg))*translate(-m.pivot);
        carrier.p+=m.velocity*s.time+m.amplitude*std::sin(arg);
        Affine a=carrier*translate(p)*rotZ(angle);
        const Instance& inst=byId(s,id);
        nearPose(inst,a);
        V3 v=m.velocity+m.amplitude*(PI*std::cos(arg))+
             vector(carrier,derivative+cross(m.axis,p-m.pivot)*(m.angle*PI*std::cos(arg)));
        require(length(inst.velocity-v)<1e-5f,"cycle world velocity mismatch");
        V3 n=normal(inverse(a),{0,0,1});
        V3 centre=point(a,{.04f,.04f,0});
        for (float dt:{-s.shutter*.5f,0.f,s.shutter*.5f}) {
            Hit h=trace(s,{centre+v*dt+n,-n},dt);
            require(h.id==id && std::abs(h.t-1)<1e-5f,"cycle lost shutter contact in TLAS");
        }
    };
    verify(scene,{1,0,0},.25f*PI,{4,0,0});
    auto path=std::filesystem::path("cycle_test_"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count())+".bin");
    scene.save(path);
    Scene loaded=Scene::load(path);
    std::filesystem::remove(path);
    require(identical(scene.instances,loaded.instances),"lost cached animation pose");
    loaded.update(-.75f,.125f);
    verify(loaded,{0,1,0},-.25f*PI,{0,-4,0}); // last to first sample
    loaded.update(-.5f,.125f);
    verify(loaded,{},0,{2,-2,0}); // seam, velocity averages both segments
    loaded.update(.25f,.125f);
    verify(loaded,{2,1,0},.75f*PI,{0,4,0});
    loaded.update(.75f,.125f);
    verify(loaded,{1,2,0},1.25f*PI,{-4,0,0});
    loaded.update(-.25f,.125f);
    require(identical(scene.instances,loaded.instances) && identical(scene.tlas,loaded.tlas),
            "non-deterministic cycle refit after reload");
    std::cout<<"Cycles ok: v2/v3 cache, phase and wrap, carrier, reflection, 15 shutter contacts\n";
}

void stress() {
    using Clock=std::chrono::steady_clock;
    Scene s;
    auto t0=Clock::now();
    MeshId id=s.addMesh("stress",data(1024));
    auto t1=Clock::now();
    for (int i=0;i<200000;i++) {
        V3 offset{(i%500)*1.1f,(i/500)*1.1f,0};
        s.place(id,translate(offset),INHERIT,WHITE,Motion{{.12f,.08f,-.1f}});
    }
    s.build();
    auto t2=Clock::now();
    s.update(1,1.f/60);
    auto t3=Clock::now();
    auto bytes=s.tris.size()*sizeof(Tri)+s.smooth.size()*sizeof(Smooth)+
        (s.blas.size()+s.tlas.size())*sizeof(Node)+s.instances.size()*sizeof(Instance);
    auto ms=[](auto b,auto a) { return std::chrono::duration<double,std::milli>(b-a).count(); };
    std::cout<<"stress: "<<s.tris.size()<<" triangles, "<<s.instances.size()<<" instances, "
             <<bytes<<" GPU bytes, BLAS + input "<<ms(t1,t0)<<" ms, TLAS + input "<<ms(t2,t1)
             <<" ms, refit "<<ms(t3,t2)<<" ms\n";
}

} // namespace

int main(int argc,char** argv) {
    try {
        check();
        checkCycles();
        if (argc>1 && std::string_view(argv[1])=="--stress") stress();
    } catch (const std::exception& e) {
        std::cerr<<"BVH test failed: "<<e.what()<<"\n";
        return 1;
    }
}
