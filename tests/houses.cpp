// Snapshot published housing interfaces in registration order. Full
// precision lets a builder check coordinates against a prior assembly.
#include "world.hpp"
#include "vegetation_ray.hpp"
#include <cstdio>
#include <cstdlib>
#include <map>

namespace {
using namespace polis;
std::vector<Path> surveyed;
bool capture=false;
void coordinate(V3 p) {
    std::printf(" %a %a %a",p.x,p.y,p.z);
}
const WorldModule probe{"houseprobe",72,[](World& w) {
    if(capture) {surveyed=w.paths;return;}
    if(std::getenv("POLIS_HOUSES_LIST")) {
        for(auto& a:w.anchors)
            std::printf("%s %.5f %.5f %.5f %.4f\n",a.tag.c_str(),a.p.x,a.p.y,a.p.z,a.yaw);
        for(auto& path:w.paths) if(path.tag=="washing")
            for(auto& p:path.points) std::printf("line %.5f %.5f %.5f\n",p.x,p.y,p.z);
        return;
    }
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

// Record the nearest wall to every bed once at its trunk, then at
// 1.5 m and 2.5 m. An oriented instance box transformed to world
// axes is conservative for a leaning member or a sloping roof.
int clear(const char* cache) {
    capture=true;
    {Scene town;buildWorld(town,"houses,houseprobe");}
    auto s=Scene::load(cache);
    struct Site {
        V3 p;
        float low=0,high=0,bole=100,line=100;
        std::string inner,outer;
    };
    std::vector<Site> beds;
    for(auto& i:s.instances) if(s.label(i.id)=="houses.garden") {
        Site q{};
        q.p=point(inverse(i.inv),{0,.199f,0});
        beds.push_back(q);
    }
    for(auto& i:s.instances) {
        auto name=s.label(i.id);
        if(!name.starts_with("houses.")&&!name.starts_with("cloth.")&&
           !name.starts_with("walls.")&&!name.starts_with("potters.")) continue;
        auto c=inverse(i.inv);
        auto bounds=s.blas[i.root];
        V3 p=point(c,.5f*(bounds.lo+bounds.hi));
        V3 r=.5f*(bounds.hi-bounds.lo);
        V3 d=maxv(c.x,-c.x)*r.x+maxv(c.y,-c.y)*r.y+maxv(c.z,-c.z)*r.z;
        for(auto& bed:beds) {
            V3 q=p-bed.p;
            float top=q.y+d.y;
            if(q.y-d.y>15) continue;
            float dist=hypotf(std::max(0.f,std::abs(q.x)-d.x),std::max(0.f,std::abs(q.z)-d.z));
            if(name.starts_with("cloth.")) bed.line=std::min(dist,bed.line);
            if(top>.111f) bed.bole=std::min(dist,bed.bole);
            if(dist<1.5f&&top>bed.low) {bed.low=top;bed.inner=name;}
            if(dist<2.5f&&top>bed.high) {bed.high=top;bed.outer=name;}
        }
    }
    int open=0,checked=0,over=0,lost=0;
    for(auto& b:beds) {
        bool broad=b.low<3.50f&&b.high<5.581f&&b.bole>=.51f&&b.line>3.3f;
        open+=broad;
        std::printf("%s %.5f %.5f %.5f trunk radius %.3f inner %.3f %s outer %.3f %s cloth %.3f\n",
            broad?"wide":"trim",b.p.x,b.p.y,b.p.z,b.bole,b.low,b.inner.c_str(),b.high,b.outer.c_str(),b.line);
    }
    for(auto& path:surveyed) if(path.tag=="lane"||path.tag=="steps") {
        for(size_t i=1;i<path.points.size();i++) {
            auto a=path.points[i-1],z=path.points[i];
            auto d=z-a;
            float n=std::max(1.f,ceilf(length(d)/.334f));
            for(int j=0;j<int(n);j++) {
                V3 p=mix(a,z,(j+.5f)/n);
                V3 side={d.z,0,-d.x};
                if(length(side)<.001f) continue;
                for(float k:{-.33f,0.f,.33f}) {
                    V3 base=p+normalize(side)*(k*path.width);
                    plant_test::Ray r{base+V3{0,.39f,0},{.0001f,1,.0001f}};
                    r.cast(s,[](auto name){return name.starts_with("houses.")||name.starts_with("potters.");});
                    ++checked;
                    if(r.id==NONE) continue;
                    ++over;
                    if(r.best<1.75f) {
                        if(lost<8) std::printf("obstacle %.3f at %.2f %.2f %.2f %s\n",
                            r.best+.39f,base.x,base.y,base.z,std::string(s.label(r.id)).c_str());
                        ++lost;
                    }
                }
            }
        }
    }
    std::printf("Wide crowns possible at %d of %zu beds. Walk samples %d, overhead housing %d, under 2.14 m %d.\n",
               open,beds.size(),checked,over,lost);
    return !checked||lost;
}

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

// Test the actual support of each saucer in a lit opening by casting
// under its axis and its foot. Only sill and opening geometry counts.
int lamps(const char* cache) {
    auto s=Scene::load(cache);
    int lit=0,failed=0;
    for(auto& i:s.instances) if(s.label(i.id)=="effects.saucer") {
        Affine f=inverse(i.inv);
        if(fabsf(length(f.y)-.94f)>.0001f) continue;
        ++lit;
        int hits=0;
        float worst=0;
        for(int j=0;j<=12;j++) {
            float a=j*TAU/12,d=j?.049f:0;
            V3 p=point(f,{d*cosf(a),0,d*sinf(a)});
            plant_test::Ray r{p+V3{0,.012f,0},{.0001f,-1,.0001f}};
            r.cast(s,[](auto name) {
                return name=="houses.shutter"||name=="houses.wing"||name=="houses.inner"||
                       name=="houses.lime"||name=="houses.return"||name.starts_with("potters.");
            });
            if(r.id==NONE) continue;
            ++hits;
            worst=std::max(worst,fabsf(r.best-.012f));
        }
        failed+=hits!=13||worst>.003f;
        std::printf("Sill %.5f %.5f %.5f contacts %d of 13, max %.6f m\n",f.p.x,f.p.y,f.p.z,hits,worst);
    }
    std::printf("%d lit window saucers, %d flags.\n",lit,failed);
    return !lit||failed>0;
}

// Work in the unskewed local coordinates of each three-flag inlet.
// Look for the underside of the open door board above the flags. A
// second downward ray measures the actual vertical separation there.
int inlets(const char* cache) {
    auto s=Scene::load(cache);
    int tested=0,contact=0,hit=0,bad=0;
    float gap=1;
    for(auto& i:s.instances) if(s.label(i.id)=="houses.inner") {
        auto b=s.blas[i.root];
        if(fabsf(b.lo.z+1.215f)>.003f||fabsf(b.hi.z+.361f)>.008f||
           fabsf(b.lo.x+.582f)>.01f||fabsf(b.hi.x-.58f)>.01f) continue;
        Affine g=inverse(i.inv);
        ++tested;
        int captures=0;
        for(int j=0;j<15;j++) for(int k=0;k<51;k++) {
            V3 p=point(g,{-.471f+.009f*k,.095f,-.408f-j*.028f});
            plant_test::Ray up{p,{.00001f,1,.00001f}},down{p,{.00001f,-1,.00001f}};
            auto inner=[](auto name){return name=="houses.inner";};
            up.cast(s,inner);
            if(up.id==NONE||up.best>.023f) continue;
            down.cast(s,inner);
            if(down.id==NONE||down.best>.046f) continue;
            float clearance=up.best+down.best;
            ++captures;
            gap=std::min(gap,clearance);
            contact+=clearance<.006f;
        }
        hit+=captures;
        bad+=!captures;
    }
    std::printf("Three-flag inlets %d. Floor to leaf samples %d. Minimum clearance %.5f m. "
        "Under 6 mm %d. Inlets with no sample %d.\n",tested,hit,gap,contact,bad);
    return tested!=261||contact||bad;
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
        if(name=="houses-brow-detail") {
            c.eye={-143.17f,54.977f,-101.236f};
            c.target={-143.472f,54.404f,-102.291f};
            c.vfov=37;
        }
        if(name=="houses-slope-detail") {
            c.eye={70.07f,10.127f,127.691f};
            c.target={70.967f,10.305f,126.875f};
            c.vfov=47;
        }
        if(name=="houses-yard-detail") {
            c.eye={-23.98f,3.118f,130.02f};
            c.target={-23.11f,2.412f,129.01f};
            c.vfov=47;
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
    size_t pairs=0;
    for(auto& a:posts) for(auto& b:posts) {
        V3 d=point(inverse(a),b.p);
        if(d.x<1.3f || d.x>2.62f || fabsf(d.y)>.001f || fabsf(d.z)>.001f) continue;
        V3 p=point(a,{.841f,.621f,-.5f});
        ++pairs;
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
    return !pairs || pairs*2!=posts.size();
}
}
int main(int argc,char** argv) {
    if(argc==3 && std::string_view(argv[1])=="--inlets") return inlets(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--lamps") return lamps(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--clear") return clear(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--gates") return gates(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--stores") return recesses(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--panels") return panels(argv[2]);
    if(argc==2) return drains(argv[1]);
    polis::Scene scene;
    polis::buildWorld(scene,"houses,houseprobe");
}
