// Usage: quay_check <full cache>. Conservative clearance at sampled
// shutter centres between actors on shore and the furniture of the port.
#include "scene.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <string_view>
#include <vector>

using namespace polis;

namespace {
struct Box {
    V3 c,r;
    float gap(Box b) const {
        return length(maxv(absv(c-b.c)-r-b.r,V3{}));
    }
};
struct Object {
    uint32_t id,root;
    Affine pose;
    V3 travel;
    Box bounds;
    Box extent(const Node& n) const {
        V3 h=(n.hi-n.lo)*.5f;
        V3 half=absv(pose.x)*h.x+absv(pose.y)*h.y+absv(pose.z)*h.z;
        return {point(pose,(n.lo+n.hi)*.5f),half+travel};
    }
    Object(const Scene& s, uint32_t index):id(index) {
        Instance i=s.placementInstance(index);
        root=i.root;
        pose=inverse(i.inv);
        travel=absv(i.velocity)*(.5f*s.shutter)+V3(.0005f);
        bounds=extent(s.blas[root]);
    }
};
// Subdivide only nearby boxes. The minimum distance between any two
// boxes is a lower bound on the separation of all enclosed surfaces.
float descend(const Scene& s,const Object& a,const Object& b,
              uint32_t i,uint32_t j,float threshold,int depth) {
    const Node& p=s.blas[i];
    const Node& q=s.blas[j];
    auto x=a.extent(p),y=b.extent(q);
    float d=x.gap(y);
    if(d>=threshold||depth==0||(p.count&&q.count)) return d;
    if(q.count||(!p.count&&length2(x.r)>length2(y.r))) {
        float u=descend(s,a,b,p.first,j,threshold,depth-1);
        if(u==0)return 0;
        return std::min(u,descend(s,a,b,p.first+1,j,std::min(u,threshold),depth-1));
    }
    float u=descend(s,a,b,i,q.first,threshold,depth-1);
    if(u==0)return 0;
    return std::min(u,descend(s,a,b,i,q.first+1,std::min(u,threshold),depth-1));
}
struct Result {
    float gap=10;
    int frame=-1;
    uint32_t actor=NONE,item=NONE;
    V3 centre;
};
bool shore(Box b) {
    auto p=b.c;
    if(p.y<.65f||p.y>5.45f)return false;
    if(p.z>=134&&p.z<=151.65f&&fabsf(p.x)<152)return true;
    if(p.z>=162.75f&&p.z<=171&&p.x>110&&p.x<143)return true;
    return false;
}
} // namespace

int main(int argc,char** argv) try {
    if(argc!=2) throw std::runtime_error("quay_check <assembled cache>");
    auto s=Scene::load(argv[1]);
    s.time=0;
    s.shutter=1/60.f;
    std::vector<uint32_t> people,items,coils,nets;
    std::map<std::string_view,Result> nearest;
    for(uint32_t i=0;i<s.placementCount();i++) {
        auto l=s.label(i);
        if(l.starts_with("life.")) people.push_back(i);
        if(l=="harbour.awning"||l=="harbour.racks"||l=="harbour.freight"||
           l=="harbour.crates"||l=="harbour.bales"||l=="harbour.baskets"||
           l=="harbour.net"||l=="harbour.mending"||l=="harbour.bollard"||
           l=="harbour.coil"||l=="effects.tripod"||l=="effects.brazier") {
            if(shore(Object(s,i).bounds)||l=="harbour.awning") {
                items.push_back(i);
                nearest.try_emplace(l);
                if(l=="harbour.coil")coils.push_back(i);
                if(l=="harbour.net")nets.push_back(i);
            }
        }
    }
    if(people.empty()||!nearest.contains("harbour.racks"))
        throw std::runtime_error("missing harbour or life");
    Result netGap;
    for(auto a:coils)for(auto b:nets) {
        Object p(s,a),q(s,b);
        float d=descend(s,p,q,p.root,q.root,.20f,22);
        if(d<netGap.gap) netGap={d,0,a,b,p.bounds.c};
    }
    int samples=0;
    size_t peak=0;
    for(int frame=0;frame<1800;frame=std::min(1799,frame+10)) {
        s.time=frame/30.f;
        std::vector<Object> cast;
        for(auto i:people) {
            Object a(s,i);
            if(shore(a.bounds)) cast.push_back(a);
        }
        peak=std::max(peak,cast.size());
        for(auto id:items) {
            Object item(s,id);
            auto& best=nearest[s.label(id)];
            for(const auto& a:cast) {
                if(fabsf(item.bounds.c.x-a.bounds.c.x)>
                         best.gap+item.bounds.r.x+a.bounds.r.x)continue;
                float d=item.bounds.gap(a.bounds);
                if(d>=best.gap)continue;
                if(d<.16f) d=descend(s,a,item,a.root,item.root,std::min(best.gap,.16f),22);
                if(d<best.gap)best={d,frame,a.id,id,a.bounds.c};
            }
        }
        samples++;
        if(frame==1799)break;
    }
    std::printf("life placements %zu, peak in the padded zones %zu, furniture %zu\n",
                people.size(),peak,items.size());
    std::printf("%d samples at 10 frame intervals including 0 and 1799, 1/60 s shutter\n",samples);
    std::puts("Lower bound in m at samples. Zero means overlapping boxes requiring inspection.");
    std::printf("coil %u to net %u: %.4f m\n",netGap.actor,netGap.item,netGap.gap);
    for(auto [l,r]:nearest) {
        if(r.frame<0)continue;
        auto a=s.label(r.actor);
        std::printf("%.*s\t%u\t%.4f\tf%d\t%.*s\t%u\t(%.3f,%.3f,%.3f)\n",
            int(l.size()),l.data(),r.item,r.gap,r.frame,int(a.size()),a.data(),r.actor,
            r.centre.x,r.centre.y,r.centre.z);
    }
    return 0;
} catch(const std::exception& e) {
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
