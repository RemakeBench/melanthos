// Standalone survey of built sites. Link the same module objects as
// render, omitting main.cpp. See docs/evidence/terrain.md for the command.
#include "world.hpp"
#include "terrain.hpp"
#include "houses.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>

using namespace polis;
namespace {
struct Bounds {
    V3 lo,hi;
    bool overlap(const Bounds& b) const {
        return maxcomp(maxv(lo-b.hi,b.lo-hi))<=0;
    }
};
Bounds transform(const Node& n,const Affine& pose) {
    V3 p=point(pose,(n.lo+n.hi)*.5f),r=(n.hi-n.lo)*.5f;
    V3 d=absv(pose.x)*r.x+absv(pose.y)*r.y+absv(pose.z)*r.z;
    return {p-d,p+d};
}
float crest(const Scene& s,uint32_t index,const Affine& pose) {
    const Node& n=s.blas[index];
    if(!n.count) return std::max(crest(s,n.first,pose),crest(s,n.first+1,pose));
    float peak=-1e30f;
    for(uint32_t k=0;k<n.count;k++) {
        const auto& t=s.tris[n.first+k];
        for(auto p:{t.a,t.a+t.e1,t.a+t.e2}) peak=std::max(peak,point(pose,p).y);
    }
    return peak;
}

// Use the actual triangle, including the offset of an overhanging lip.
bool crosses(const Scene& s,uint32_t index,V3 p,V3 v,const Affine* pose=nullptr) {
    const Node& n=s.blas[index];
    float lower=0,upper=1;
    for(int i=0;i<3;i++) {
        if(v[i]==0) {
            if(p[i]<n.lo[i] || p[i]>n.hi[i]) return false;
        } else {
            float a=(n.lo[i]-p[i])/v[i],b=(n.hi[i]-p[i])/v[i];
            lower=std::max(lower,std::min(a,b));
            upper=std::min(upper,std::max(a,b));
            if(lower>upper) return false;
        }
    }
    if(!n.count) return crosses(s,n.first,p,v,pose)||crosses(s,n.first+1,p,v,pose);
    for(uint32_t k=0;k<n.count;k++) {
        auto& t=s.tris[n.first+k];
        V3 det=cross(v,t.e2);
        float scale=dot(t.e1,det);
        if(std::abs(scale)<1e-15f) continue;
        float a=dot(p-t.a,det)/scale;
        if(a<0 || a>1) continue;
        V3 w=cross(p-t.a,t.e1);
        float b=dot(v,w)/scale,d=dot(t.e2,w)/scale;
        if(b>=0 && a+b<=1 && d>=0 && d<=1) {
            if(pose) {
                V3 h=point(*pose,p+v*d);
                V3 q=point(*pose,t.a),r=point(*pose,t.a+t.e1),u=point(*pose,t.a+t.e2);
                V3 lo=minv(q,minv(r,u)),hi=maxv(q,maxv(r,u));
                std::printf("Hit (%.3f,%.3f,%.3f) triangle X %.3f..%.3f Z %.3f..%.3f\n",
                            h.x,h.y,h.z,lo.x,hi.x,lo.z,hi.z);
            }
            return true;
        }
    }
    return false;
}

// Snapshot once before housing so a cliff-side foundation is not
// mistaken for a dwelling. Every housing plot, lane, turn and workshop
// publishes its footprint subsequently, including the two gate ramps.
std::optional<World> precinct;
const WorldModule snapshot{"survey",69,[](World& w){precinct.emplace(w);}};
int faults;
void inspect(World& w) {
    const auto& s=w.s;
    auto& prior=*precinct;
    std::vector<Bounds> anchors,paths;
    std::vector<V3> climb;
    int laundry=0,grades=0,plateau=0,points=0;
    auto contact=[&](V3 p,const char* name) {
        float excess=ground(p.x,p.z)-p.y;
        if(excess>.012f) {
            if(grades<10) std::printf("%s above seat %.3f m at %.3f %.3f %.3f\n",
                name,excess,p.x,p.y,p.z);
            ++grades;
        }
    };
    for(size_t i=prior.anchors.size();i<w.anchors.size();i++) {
        const Anchor& a=w.anchors[i];
        anchors.push_back({a.p-V3(.23f),a.p+V3{.23f,1.96f,.23f}});
        contact(a.p,a.tag.c_str());
    }
    for(size_t i=prior.paths.size();i<w.paths.size();i++) {
        const Path& path=w.paths[i];
        bool wash=path.tag=="washing";
        laundry+=wash;
        for(V3 p:path.points) contact(p,path.tag.c_str());
        for(size_t j=1;j<path.points.size();j++) {
            V3 a=path.points[j-1],b=path.points[j];
            auto side=wash?V3(.18f):absv(normalize(cross(V3{0,1,0},b-a)))*(.5f*path.width);
            paths.push_back({minv(a,b)-side-V3{0,wash?1.3f:.012f,0},maxv(a,b)+side+V3{0,2,0}});
        }
    }
    for(auto& path:prior.paths) if(path.tag=="steps") {
        for(V3 p:path.points) {
            contact(p,"sacred way");
            climb.push_back(p);
            ++points;
        }
    }
    // Check the two approach slabs and every point under the recessed
    // footing. A cross-walk at Z=-71 must retain a complete bed.
    for(float x=34;x<=54;x+=.125f)
        for(float z=x<=42?40:42;z<=44;z+=.125f)
            if(std::abs(ground(x,z)-14.88f)>.002f) ++plateau;
    for(float x=55;x<=104;x+=.125f)
        for(float z=summitRecess;z>=-71.5f;z-=.125f)
            if(std::abs(ground(x,z)-83.88f)>.002f) ++plateau;
    for(float x=22.5f;x<140;x+=.25f) {
        if(std::abs(ground(x,-125.5f)-83.88f)>.002f) ++plateau;
        if((x<55 || x>104) && std::abs(ground(x,-48.5f)-83.88f)>.002f) ++plateau;
    }
    for(float z=-125.5f;z<=-48.5f;z+=.25f)
        for(float x:{22.5f,139.5f})
            if(std::abs(ground(x,z)-83.88f)>.002f) ++plateau;

    int stone=0,plots=0,routes=0,fixtures=0,stair=0,terrain=0,masonry=0;
    int intrusions=0,berth=0,proud=0,pine=0,road=0;
    float highest=0;
    const V3 eye{-10,16.65f,81.5f},target{85,90,-80};
    for(uint32_t id=0;id<s.placementCount();id++) {
        auto label=s.label(id);
        auto instance=s.placementInstance(id);
        bool land=label.starts_with("terrain.");
        auto inv=instance.inv;
        auto frame=inverse(inv);
        if(crosses(s,instance.root,point(inv,eye),vector(inv,target-eye),terrain+masonry<12?&frame:nullptr)) {
            if(terrain+masonry<8) std::printf("Market line crosses %.*s %u\n",int(label.size()),label.data(),id);
            ++(land?terrain:masonry);
        }
        // Earth tiles and the sea are in world coordinates. All fitted
        // and loose stones have separate transformed placements.
        if(!land || length2(inv.p)==0) continue;
        auto box=transform(s.blas[instance.root],frame);
        if(box.overlap({{-238.1f,59.8f,-98.6f},{-237,65,-97.5f}})) ++pine;
        if(box.overlap({{-939,-2,-81},{-193,138,117}}) && label!="terrain.road.gravel") {
            for(float x=box.lo.x;x<=box.hi.x+.125f;x+=.125f) {
                float centre=farmRoadZ(x);
                if(centre>=box.lo.z-1.6f && centre<=box.hi.z+1.6f) {
                    if(road<5) std::printf("Road at %.2f %.2f overlaps %.*s %u\n",
                                           x,centre,int(label.size()),label.data(),id);
                    ++road;
                    break;
                }
            }
        }
        if(label=="terrain.seabed.rubble" && box.overlap({{107,-2.799f,171},{134,0,181}}))
            ++berth;
        if(!box.overlap({{-198,-5,-152},{198,110,138}})) continue;
        ++stone;
        V3 a=box.lo,b=box.hi;
        bool clash=w.occupied(a.x,a.z,b.x,b.z) && !prior.occupied(a.x,a.z,b.x,b.z);
        for(auto& row:housing::plan)
            clash|=box.overlap({{row.left,-5,row.north},{row.right,110,row.south}});
        if(clash) {
            if(plots<8) std::printf("Housing footprint %u %.3f %.3f %.3f to %.3f %.3f %.3f\n",
                                    id,a.x,a.y,a.z,b.x,b.y,b.z);
            ++plots;
        }
        for(auto& h:anchors) fixtures+=box.overlap(h);
        for(auto& p:paths) routes+=box.overlap(p);
        if(box.overlap({{34,14.98f,-74},{98,86,44}})) {
            for(auto p:climb) if(box.overlap({p,p+V3{0,1.98f,0}}) &&
                   crosses(s,instance.root,point(inv,p),vector(inv,V3{0,1.98f,0}))) ++intrusions;
        }
        if(!label.starts_with("terrain.spur.")) continue;
        if(box.hi.y>std::min(highest,83.88f)) {
            float peak=crest(s,instance.root,frame);
            highest=std::max(highest,peak);
            if(peak>83.88f) ++proud;
        }
        if(box.overlap({{38,0,-48},{58,90,26}})) {
            if(stair<5) std::printf("Stair reservation %u %.3f %.3f %.3f to %.3f %.3f %.3f\n",
                                    id,a.x,a.y,a.z,b.x,b.y,b.z);
            ++stair;
        }
    }
    std::printf("%zu residential strips, %zu anchors, %zu paths (%d washing), %zu segments\n",
                std::size(housing::plan),anchors.size(),w.paths.size()-prior.paths.size(),laundry,paths.size());
    std::printf("%d urban stone bounds, %d housing clashes, %d anchor overlaps, %d access overlaps\n",
                stone,plots,fixtures,routes);
    std::printf("%d sacred way points, %d approach or court grade errors, %d path/anchor grade flags, %d stair overlaps\n",
                points,plateau,grades,stair);
    std::printf("%d raised rock hits on sacred way, %d berth bounds above minimum depth\n",intrusions,berth);
    std::printf("Highest rock on the spur %.4f m, %d above the court bed\n",highest,proud);
    std::printf("Inset %.2f, market line to Y=90 encounters %d terrain and %d other placements\n",
                summitRecess,terrain,masonry);
    float passage=-1e6f;
    for(float z=1376;z<=1460;z+=4) for(float x=-2016;x<=-404;x+=4)
        passage=std::max(passage,ground(x,z));
    float root=ground(-237.55f,-98.05f),lookout=ground(-236,-104);
    std::printf("Pine seat %.4f m, %d stone bounds across trunk, shot 7 eye height above grade %.4f m\n",
                root,pine,69-lookout);
    std::printf("%d rock or wall bounds in the 3.2 m farm road\n",road);
    std::printf("West passage least sampled depth %.4f m, 4 m grid across X -2016..-404, Z 1376..1460\n",
                -passage);
    faults=plots+routes+fixtures+plateau+grades+stair+intrusions+berth+proud+terrain+masonry+
           pine+road+(passage>-3)+(lookout>=69);
}
const WorldModule verify{"test",72,inspect};
}
int main(int argc,char** argv) {
    Scene s;
    buildWorld(s,"terrain,acropolis,houses,potters,survey,test");
    if(argc==2) {
        s.build(0,1.f/60);
        s.save(argv[1]);
    }
    return faults?1:0;
}
