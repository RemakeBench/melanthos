// Snapshot published housing interfaces in registration order. Full
// precision lets a builder check coordinates against a prior assembly.
#include "world.hpp"
#include "vegetation_ray.hpp"
#include <cstdio>
#include <map>

namespace {
using namespace polis;
void coordinate(V3 p) {
    std::printf(" %a %a %a",p.x,p.y,p.z);
}
const WorldModule probe{"houseprobe",72,[](World& w) {
    for(const auto& a:w.anchors) {
        std::printf("anchor %s %a",a.tag.c_str(),a.yaw);
        coordinate(a.p);
        std::putchar('\n');
    }
    for(const auto& path:w.paths) {
        std::printf("path %s %a",path.tag.c_str(),path.width);
        for(auto p:path.points) coordinate(p);
        std::putchar('\n');
    }
}};

// The grate's local Z travels downslope in metres. Check the invert
// against all triangles in the built city, downstream of the last bar.
int drains(const char* cache) {
    auto scene=Scene::load(cache);
    int count=0,blocked=0,rays=0;
    float minfall=100,minrun=1.e4f,maxrun=0;
    for(const auto& i:scene.instances) {
        if(scene.label(i.id)!="houses.drain") continue;
        auto box=scene.blas[i.root];
        if(fabsf(box.hi.x-.127f)>.001f || fabsf(box.lo.x+.127f)>.001f) continue;
        auto f=inverse(i.inv);
        if(f.z.y>-.01f) continue;
        float run=-.052f/f.z.y;
        ++count;
        minrun=std::min(minrun,run);
        maxrun=std::max(maxrun,run);
        bool fail=false;
        for(float x:{-.061f,0.f,.061f}) for(int k=0;k<=40;k++) {
            float z=k==40?run+.081f:mix(.399f,run-.007f,k/39.f);
            V3 q=point(f,{x,.073f,z});
            plant_test::Ray r{q,{.0001f,-1,.0001f}};
            r.cast(scene,[](auto){return true;});
            ++rays;
            if(k==40) minfall=std::min(minfall,r.best-.073f);
            if(k==40?r.best>.388f||r.best<.073f:fabsf(r.best-.073f)>.001f) {
                if(!fail) std::printf("Check X %.3f Y %.3f Z %.3f distance %.4f at %.3f of %.3f, %s\n",
                    q.x,q.y,q.z,r.best,z,run,
                    r.id==NONE?"empty":std::string(scene.label(r.id)).c_str());
                fail=true;
            }
        }
        blocked+=fail;
    }
    std::printf("Tested %d grates, %d first hits, runs %.3f to %.3f m, minimum residual fall %.4f m, %d flagged.\n",
                count,rays,minrun,maxrun,minfall,blocked);
    return count!=261 || blocked;
}

// Compare adjoining top surfaces just either side of each gate toe.
// Sample the cartway at 50 mm intervals across its width.
int gates(const char* cache) {
    auto s=Scene::load(cache);
    int flagged=0;
    for(float x:{-195.134f,191.536f}) {
        float worst=0;
        for(float dx:{-3.f,-1.5f,-1.f,-.5f,-.25f,-.125f,-.026f,0.f,.1f,.25f,.5f,1.f}) {
            std::printf("dx %g",dx);
            for(float z:{46.5f,47.f,47.5f,48.f,48.5f,49.f,49.5f}) {
                float u=x+(x<0?1:-1)*dx;
                plant_test::Ray ray{{u,18,z},{.0001f,-1,.0001f}};
                ray.cast(s,[](auto label){return label.starts_with("terrain.");});
                std::printf(" %.4f",18-ray.best);
            }
            std::putchar('\n');
        }
        for(int k=-25;k<=25;k++) {
            float change=0;
            for(int sign:{-1,1}) {
                float u=x+(x<0?1:-1)*sign*.011f;
                plant_test::Ray ray{{u,18,48+k*.05f},{.0001f,-1,.0001f}};
                ray.cast(s,[](auto label){
                    return label.starts_with("terrain.")||label=="houses.gateway";
                });
                change+=sign*ray.best;
            }
            worst=std::max(worst,fabsf(change));
        }
        std::printf("Gate toe X %.3f. Largest of 51 changes across 22 mm %.5f m\n",x,worst);
        flagged+=worst>.024f;
    }
    return flagged;
}

// Count visible labels to distinguish header blocks from wall plaster,
// or otherwise similar roofs. This pinhole trace is at mid-shutter.
int panels(const char* cache) {
    auto s=Scene::load(cache);
    using Seen=std::map<std::string,int>;
    std::map<std::string,Seen> seen;
    constexpr int w=160,h=90;
    for(auto [name,c]:s.cameras) {
        if(!name.starts_with("houses-") && name.size()>1) continue;
        if(name=="houses-open-detail") {
            c.eye={-184.89f,21.23f,89.312f};
            c.target={-185.16f,20.34f,87.13f};
            c.vfov=51;
        }
        if(name=="houses-porch-detail") {
            c.eye={-83.46f,25.82f,40.025f};
            c.target={-83.73f,24.88f,37.52f};
            c.vfov=51;
        }
        if(name=="houses-line-oblique") {
            c.eye={-162.365f,4.28f,129.31f};
            c.target={-163.397f,4.51f,128.37f};
            c.vfov=43;
        }
        V3 forward=normalize(c.target-c.eye);
        V3 side=normalize(cross(forward,c.up)),up=cross(side,forward);
        float scale=tanf(radians(c.vfov)*.5f)/h;
        for(int y=0;y<h;y++) for(int x=0;x<w;x++) {
            V3 d=forward+(side*(2*x+1-w)+up*(h-1-2*y))*scale;
            plant_test::Ray r{c.eye,d};
            r.cast(s,[](auto){return true;});
            if(r.id==NONE) continue;
            auto label=s.label(r.id);
            if(label.starts_with("houses.") || label.starts_with("cloth.") ||
               label.starts_with("effects.") || label.starts_with("vegetation.") ||
               label.starts_with("understory."))
                ++seen[std::string(label)][name];
        }
    }
    std::puts("placement\tviews in decreasing sample count per 160x90 frame");
    for(auto& [label,views]:seen) {
        std::printf("%s",label.c_str());
        std::vector<std::pair<int,std::string>> ranked;
        for(auto& [name,n]:views) ranked.emplace_back(n,name);
        std::sort(ranked.rbegin(),ranked.rend());
        for(auto& [n,name]:ranked) std::printf("\t%s %d",name.c_str(),n);
        std::putchar('\n');
    }
    return 0;
}

// From between the posts of the store screen, estimate which recess
// has the most open sky above the goods. The direct sun needn't enter.
int recesses(const char* cache) {
    auto s=Scene::load(cache);
    std::vector<Affine> posts;
    for(auto& i:s.instances) if(s.label(i.id)=="houses.inner") {
        auto a=inverse(i.inv);
        auto b=s.blas[i.root];
        V3 h=b.hi-b.lo;
        if(fabsf(fabsf(a.x.x*h.x)-.192f)<.001f && fabsf(a.y.y*h.y-.207f)<.001f &&
           fabsf(a.z.z*h.z-.211f)<.001f) {
            a.x=a.x/fabsf(a.x.x);
            a.y={0,1,0};a.z={0,0,1};
            posts.push_back(a);
        }
    }
    for(auto& a:posts) for(auto& b:posts) {
        V3 d=point(inverse(a),b.p);
        if(d.x<1.3f || d.x>2.62f || fabsf(d.y)>.001f || fabsf(d.z)>.001f) continue;
        V3 p=point(a,{.841f,.621f,-.5f});
        int free=0;
        for(int j=0;j<1536;j++) {
            float angle=2.39996f*j,h=(j+.5f)/1536;
            V3 v=normalize(V3{cosf(angle),0,sinf(angle)})*sqrtf(1-h*h)+V3{0,h,0};
            plant_test::Ray r{p,v};
            r.cast(s,[](auto){return true;});
            free+=r.id==NONE;
        }
        std::printf("%04d rays at %.5f %.5f %.5f direction %.0f %.6f span %.4f\n",
                    free,a.p.x,a.p.y,a.p.z,a.x.x,a.x.z,d.x);
    }
    return posts.size()!=84;
}
}
int main(int argc,char** argv) {
    if(argc==3 && std::string_view(argv[1])=="--gates") return gates(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--stores") return recesses(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--panels") return panels(argv[2]);
    if(argc==2) return drains(argv[1]);
    polis::Scene scene;
    polis::buildWorld(scene,"houses,houseprobe");
}
