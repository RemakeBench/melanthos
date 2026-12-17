// Inspection of a compiled city. Build against libscene, pass the cache
// as argv[1]. For collision sweeps against the actors use quay_check.
#include "vegetation_ray.hpp"

#include <array>
#include <map>
#include <set>

using namespace polis;

namespace {
constexpr V3 Y{0,1,0};
using Name=std::string_view;
struct Envelope {
    uint32_t id;
    V3 p,tip;
};

bool burner(Name tag) {
    return tag=="effects.wick" || tag.ends_with("-fire");
}

void landing(const Scene& s,Affine pose) {
    // Cast at the bearing centre and around the pad, just inside the
    // bevel. The stand has three separate bronze feet on paving.
    std::printf("Stand X %.3f Y %.3f Z %.3f, contact samples by foot",pose.p.x,pose.p.y,pose.p.z);
    float largestGap=-1;
    for(int k=0;k<3;k++) {
        auto leg=pose*rotY(TAU*(k+.5f)/3);
        int contact=0;
        float minimum=1;
        for(int i=0;i<=12;i++) {
            float a=TAU*i/12,r=i?.051f:0;
            V3 p=point(leg,{r*sinf(a),-.006f,.448f+r*cosf(a)});
            plant_test::Ray ray{p+.061f*Y,V3(.00001f,-1,.00001f),.161f};
            ray.cast(s,[](Name l){return !l.starts_with("effects.");});
            float gap=ray.best-.061f;
            if(gap<=.00005f) ++contact;
            minimum=std::min(minimum,gap);
        }
        largestGap=std::max(largestGap,minimum);
        std::printf(" %d/13",contact);
    }
    std::printf(", least seated foot %.3f mm\n",largestGap*1000);
    // Check a vertical column around the new stands for mooring lines,
    // cargo and fabric above. The endpoints avoid coincident slab joints.
    if(pose.p.z<148) {
        for(int i=-8;i<=8;i++) for(int j=-8;j<=8;j++) {
            V3 p=pose.p+V3(i*.058f,.039f,j*.058f);
            plant_test::Ray ray{p,V3(.00001f,1,.00001f),3.96f};
            ray.cast(s,[](Name l){return !l.starts_with("effects.")&&!l.starts_with("life.");});
            if(ray.id!=NONE) throw std::runtime_error("obstruction over new stand");
        }
        if(largestGap>.00005f) throw std::runtime_error("new stand lacks bearing");
    }
}
}

int main(int argc,char** argv) try {
    if(argc!=2) throw std::runtime_error("effects_check <full cache>");
    Scene s=Scene::load(argv[1]);
    std::vector<Envelope> flames;
    std::set<uint32_t> roots;
    std::map<Name,float> gaps;
    auto count=[&](auto&& self,uint32_t id)->size_t {
        const Node& n=s.blas[id];
        return n.count?n.count:self(self,n.first)+self(self,n.first+1);
    };
    size_t unique=0,instances=0,stands=0;
    for(const auto& obj:s.instances) {
        Name l=s.label(obj.id);
        if(!l.starts_with("effects."))continue;
        ++instances;
        if(roots.insert(obj.root).second) unique+=count(count,obj.root);
        auto f=inverse(obj.inv);
        if(l=="effects.tripod" && f.p.z>135) {
            landing(s,f);
            ++stands;
        }
        if(!burner(l))continue;
        flames.push_back({obj.id,f.p,point(f,Y)});
        // Report any vertical gap between a root and the nearest visible
        // fuel beneath. A negative result means the source is embedded.
        float above=l=="effects.wick"?.012f:.128f;
        plant_test::Ray ray{f.p+Y*above,V3(.00001f,-1,.00001f),above+.12f};
        ray.cast(s,[](Name label){return !burner(label);});
        gaps[l]=std::max(gaps[l],ray.best-above);
    }
    std::printf("%zu stands, %zu meshes, %zu unique triangles, %zu placements, %zu flames\n",
        stands,roots.size(),unique,instances,flames.size());
    for(auto [l,d]:gaps)std::printf("%.*s maximum positive vertical gap %.3f mm\n",
        int(l.size()),l.data(),1000*d);
    if(stands!=14 || flames.empty())throw std::runtime_error("expected the assembled city");
    for(float t:{.23f,.73f,1.27f,58.8f}) {
        s.time=t;
        float drift=0,change=0;
        int moving=0;
        for(auto& start:flames) {
            auto f=inverse(s.placementInstance(start.id).inv);
            drift=std::max(drift,length(f.p-start.p));
            float d=length(point(f,Y)-start.tip);
            change=std::max(change,d);
            moving+=d>.0002f;
        }
        std::printf("%.2f s, root drift %.4f mm, %d tips displaced >0.2 mm, max %.1f mm\n",
            t,1000*drift,moving,1000*change);
        if(drift>.00025f)throw std::runtime_error("detached root in animation");
    }
    return 0;
} catch(const std::exception& e) {
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
