// Standalone survey of built sites. Link the same module objects as
// render, omitting main.cpp. See docs/evidence/terrain.md for the command.
#include "world.hpp"
#include "terrain.hpp"
#include "houses.hpp"
#include "vegetation_ray.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>

using namespace polis;
namespace {
constexpr V3 westRoot{-224.29f,67.75005f,-116.88f};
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
template<class Check>
void alongFoot(Check test) {
    for(float z=26.75f;z<=39.5f;z+=.125f) for(float side:{-1.f,1.f}) {
        float limit=14.1f+.5f*(std::clamp(42-z,0.f,6.f)+std::clamp(34-z,0.f,6.f));
        for(float d=-.45f;d<(z>=32.5f?1.39f:.49f);d+=.15f) {
            float x=48+side*(5.614f+d);
            V3 p{x,ground(x,z),z};
            test(p,d,p.y-limit);
        }
    }
}
// Report the actual overlying builder for the eased margin. Separate
// the inner bevel along the flight from the outer toe of the mound.
int footing(const char* cache) {
    Scene s=Scene::load(cache);
    int inside=0,outside=0,open=0,high=0;
    float worst=-1e6f;
    alongFoot([&](V3 p,float d,float excess) {
        worst=std::max(worst,excess);
        if(excess<=.002f) return;
        if(excess>.014f) ++high;
        plant_test::Ray probe{p+V3{0,2,0},{.000001f,-1,.000001f}};
        probe.cast(s,[](auto label){return label=="acropolis.approach";});
        const char* kind;
        if(probe.id==NONE || probe.best>2) {++open; kind="exposed";}
        else if(d<0) {++inside; kind="inside";}
        else {++outside; kind="outside";}
        std::printf("%s X %.4f Z %.4f ground %.6f delta %+.4f mm, approach height above ground %+.4f m (id %u)\n",
            kind,p.x,p.z,p.y,1000*excess,2-probe.best,probe.id);
    });
    std::printf("Above +2 mm, inside covered %d, outside covered %d, exposed %d. "
                "Maximum %.5f mm, %d over +14 mm\n",inside,outside,open,1000*worst,high);
    return inside || outside || open;
}
void inspect(World& w) {
    const auto& s=w.s;
    const auto* square=s.findCamera("3");
    const auto* hill=s.findCamera("7");
    if(!square||!hill) {
        std::fprintf(stderr,"missing registered market or hill still\n");
        ++faults;
        return;
    }
    auto& prior=*precinct;
    // Record the survey independently of placements. Changes to retaining
    // stones or cut edges must preserve the agricultural and urban beds.
    uint64_t field=14695981039346656037ULL,rows=field;
    auto digest=[](uint64_t& h,float f) {
        h=(h^std::bit_cast<uint32_t>(f))*1099511628211ULL;
    };
    int sites=0,lines=0,samples=0;
    for(float x=-940;x<=218;x+=.5f) for(float z=-258;z<=152;z+=.5f) {
        digest(field,ground(x,z));
        ++sites;
    }
    for(const auto& row:prior.paths) {
        if(row.tag!="olive-row" && row.tag!="vine-row" && row.tag!="farm-road") continue;
        digest(rows,row.width);
        ++lines;
        for(auto p:row.points) {
            digest(rows,p.x);digest(rows,p.y);digest(rows,p.z);
            ++samples;
        }
    }
    std::printf("Survey %d heights %016llx, %d rows and road with %d points %016llx\n",
                sites,(unsigned long long)field,lines,samples,(unsigned long long)rows);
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

    int cheeks=0,rebate=0,seats=0,fringe=0;
    float highEdge=0;
    alongFoot([&](V3,float,float excess) {
        ++seats;
        // At the last sample before the transition some triangles
        // span both surfaces. Report nominal error and the same
        // 14 mm tolerance as the assembled stair survey.
        highEdge=std::max(highEdge,excess);
        if(excess>.002f) ++fringe;
        if(excess>.014f) ++rebate;
    });
    int stone=0,plots=0,routes=0,fixtures=0,stair=0,terrain=0,masonry=0;
    int intrusions=0,berth=0,proud=0,pine=0,road=0,market=0,olives=0;
    float highest=0;
    // The western olive now grips the sloping stone ledge above the soil.
    // Survey its 420 mm square collar at 30 mm intervals. The exposed rock
    // spans Y 67.484..68.076, so test the centre separately to 35 mm.
    bool seated[15][15]{};
    const V3 eye=square->eye,target{85,90,-80};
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
        if(box.overlap({{62.01f,69.51f,-43.27f},{63.22f,72,-42.06f}})) ++olives;
        if(box.overlap({westRoot+V3{-.21f,-.35f,-.21f},westRoot+V3{.21f,3.72f,.21f}})) {
            bool ledge=label=="terrain.hills.lenses";
            for(int x=-7;x<=7;x++)for(int z=-7;z<=7;z++) {
                V3 p=westRoot+V3{x*.03f,0,z*.03f};
                float band=x==0&&z==0?.035f:.35f;
                if(ledge && crosses(s,instance.root,point(inv,p+V3{0,band,0}),
                                      vector(inv,V3{0,-2*band,0})))
                    seated[x+7][z+7]=true;
                float base=ledge?band:.06f;
                if(crosses(s,instance.root,point(inv,p+V3{0,base,0}),
                           vector(inv,V3{0,3.72f-base,0}))) ++olives;
            }
        }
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
        if(box.overlap({{37.22f,-5,-43},{58.78f,110,-19}}) ||
           box.overlap({{41.7f,-5,26},{42.6f,110,42}}) ||
           box.overlap({{53.4f,-5,26},{54.25f,110,42}})) ++cheeks;
        if(box.overlap({{-60,14.88f,14},{34,17.2f,82}})) ++market;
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
    std::printf("%d footing samples, %d over +2 mm, %d over +14 mm (maximum %+.2f mm), "
                "%d bounds across cheek or approach beds\n",seats,fringe,rebate,highEdge*1000,cheeks);
    std::printf("Highest rock on the spur %.4f m, %d above the court bed\n",highest,proud);
    std::printf("Inset %.2f, market line to Y=90 encounters %d terrain and %d other placements\n",
                summitRecess,terrain,masonry);
    float passage=-1e6f;
    for(float z=1376;z<=1460;z+=4) for(float x=-2016;x<=-404;x+=4)
        passage=std::max(passage,ground(x,z));
    float root=ground(-237.55f,-98.05f),lookout=ground(hill->eye.x,hill->eye.z);
    std::printf("Pine seat %.4f m, %d stone bounds across trunk, shot 7 eye height above grade %.4f m\n",
                root,pine,hill->eye.y-lookout);
    float west=westRoot.y,east=ground(62.6177f,-42.6618f);
    int missing=0;
    for(auto& row:seated)for(bool hit:row)missing+=!hit;
    std::printf("Olive seats west %.4f m and east %.4f m, %d stone intrusions, "
                "%d/225 unsupported ledge samples\n",west,east,olives,missing);
    std::printf("%d rock or wall bounds in the 3.2 m farm road\n",road);
    std::printf("%d stone bounds intrude onto the market pad\n",market);
    std::printf("West passage least sampled depth %.4f m, 4 m grid across X -2016..-404, Z 1376..1460\n",
                -passage);
    faults=plots+routes+fixtures+plateau+grades+stair+intrusions+berth+proud+terrain+masonry+
           pine+road+market+(passage>-3)+(lookout>=hill->eye.y)+olives+cheeks+fringe+
           missing+(fabsf(east-69.5155f)>.035f);
}
const WorldModule verify{"test",72,inspect};

// The four outcrop groups use closed stones set about their local
// origin. Sample the interior against the actual earth. For stacks
// trace a line through both centres and require a shared interior
// interval. An unresolved stone is a candidate for further inspection.
int beds(const char* cache) {
    Scene s=Scene::load(cache);
    auto subject=[](std::string_view tag) {
        return tag=="terrain.spur.beds" || tag=="terrain.headlands.beds" ||
               tag=="terrain.west-island.beds" || tag=="terrain.east-island.beds";
    };
    std::vector<int> state(s.instances.size(),-1);
    auto inside=[&](auto& inst,V3 p) {
        V3 q=point(inst.inv,p);
        const auto& node=s.blas[inst.root];
        if(maxcomp(maxv(node.lo-q,q-node.hi))>0) return false;
        return !crosses(s,inst.root,{},q);
    };
    int thin=0,total=0,buried=0;
    for(auto& inst:s.instances) {
        if(!subject(s.label(inst.id))) continue;
        ++total;
        auto pose=inverse(inst.inv);
        float a=length(pose.x),b=length(pose.y),c=length(pose.z);
        if(std::min({a,b,c})<.102f*std::max({a,b,c}) && ++thin<=10)
            std::printf("Narrow %s (%g,%g,%g) radii %g %g %g\n",std::string(s.label(inst.id)).c_str(),
                pose.p.x,pose.p.y,pose.p.z,a,b,c);
        state[inst.id]=0;
        auto anchored=[&](V3 p) {
            V3 q=point(pose,p);
            if(q.y>ground(q.x,q.z)) return false;
            if(length2(p)>0 && crosses(s,inst.root,{},p)) return false;
            ++buried;
            state[inst.id]=1;
            return true;
        };
        if(anchored({}) || anchored({0,-.62f,0})) continue;
        for(float y:{-.43f,-.81f,.21f}) for(float x:{-.61f,0.f,.61f})
            for(float z:{-.61f,0.f,.61f}) {
                if(state[inst.id]) break;
                if(anchored({x,y,z})) break;
            }
    }
    for(int pass=0;pass<5;pass++) {
        int found=0;
        for(auto& inst:s.instances) if(!state[inst.id]) {
            auto pose=inverse(inst.inv);
            auto box=transform(s.blas[inst.root],pose);
            auto linked=[&](auto& self,uint32_t i)->bool {
                const Node& node=s.tlas[i];
                if(!box.overlap({node.lo,node.hi})) return false;
                if(!node.count) return self(self,node.first)||self(self,node.first+1);
                for(uint32_t k=node.first;k<node.first+node.count;k++) {
                    const auto& other=s.instances[k];
                    if(state[other.id]!=1) continue;
                    auto root=inverse(other.inv);
                    if(!box.overlap(transform(s.blas[other.root],root))) continue;
                    for(int j=0;j<=16;j++) {
                        V3 p=mix(pose.p,root.p,float(j)/16);
                        if(inside(inst,p)&&inside(other,p)) return true;
                    }
                }
                return false;
            };
            if(linked(linked,0)) {++found;state[inst.id]=1;}
        }
        if(!found) break;
    }
    int unresolved=0;
    for(auto& inst:s.instances) if(!state[inst.id]) {
        auto pose=inverse(inst.inv);
        if(unresolved++<26) std::printf("Check %s (%g,%g,%g) radii %g %g %g\n",
            std::string(s.label(inst.id)).c_str(),pose.p.x,pose.p.y,pose.p.z,
            length(pose.x),length(pose.y),length(pose.z));
    }
    std::printf("%d placements, %d direct, %d by neighbour, %d unresolved, %d short/long axes under .102\n",
                total,buried,total-buried-unresolved,unresolved,thin);
    return !total||unresolved||thin;
}

// Clip every triangle in the berth and at the entrance against a
// rectangular prism in plan. A linear triangle reaches its highest
// point at a clipped vertex, including on a sloping rubble face.
int soundings(const char* cache) {
    Scene s=Scene::load(cache);
    int faults=0;
    auto soil=[](std::string_view name) {
        return name.starts_with("terrain.") && name!="terrain.sea";
    };
    auto inspect=[&](const char* label,Bounds area,float required) {
        V3 highest{0,-1e4f,0};
        int clips=0;
        std::string source;
        for(auto& inst:s.instances) {
            if(!soil(s.label(inst.id))) continue;
            auto pose=inverse(inst.inv);
            auto visit=[&](auto& self,uint32_t id)->void {
                const Node& node=s.blas[id];
                if(!area.overlap(transform(node,pose))) return;
                if(!node.count) {self(self,node.first);self(self,node.first+1);return;}
                for(uint32_t k=node.first;k<node.first+node.count;k++) {
                    auto& tri=s.tris[k];
                    V3 q[12]={point(pose,tri.a),point(pose,tri.a+tri.e1),point(pose,tri.a+tri.e2)};
                    int n=3;
                    for(int axis:{0,2})for(float sign:{-1.f,1.f}) {
                        float c=sign<0?area.lo[axis]:area.hi[axis];
                        V3 next[12];
                        int m=0;
                        for(int i=0;i<n;i++){
                            V3 a=q[i],b=q[(i+1)%n];
                            float u=(a[axis]-c)*sign,v=(b[axis]-c)*sign;
                            if(u<=0) next[m++]=a;
                            if((u<0&&v>0)||(u>0&&v<0)) next[m++]=mix(a,b,u/(u-v));
                        }
                        n=m;
                        std::copy_n(next,n,q);
                    }
                    clips+=n>0;
                    for(int i=0;i<n;i++) if(q[i].y>highest.y) {
                        highest=q[i];
                        source=s.label(inst.id);
                    }
                }
            };
            visit(visit,inst.root);
        }
        std::printf("%s X[%g,%g] Z[%g,%g] %d triangles, least depth %.4f m at %.4f %.4f on %s\n",
            label,area.lo.x,area.hi.x,area.lo.z,area.hi.z,clips,-highest.y,
            highest.x,highest.z,source.c_str());
        if(!clips || -highest.y<required) ++faults;
    };
    inspect("Merchant",{{107,-100,171},{134,5,181}},2.8f);
    inspect("Entrance",{{-20,-100,222},{20,5,336}},2.8f);
    inspect("Western hull",{{26,-100,221},{53,5,241}},2.8f);
    inspect("Eastern hull",{{50,-100,218},{75,5,238}},2.8f);
    std::printf("Depth to first terrain (m). X -90 -70 -50 -30 -20 -10 0 10 20 30 50 70 90\n");
    for(float z:{181.f,200.f,220.f,240.f,250.f,260.f,270.f,280.f,290.f,300.f,320.f,340.f}) {
        std::printf("Z%3.0f",z);
        for(int x:{-90,-70,-50,-30,-20,-10,0,10,20,30,50,70,90}) {
            plant_test::Ray ray{{float(x),2,z},{1e-6f,-1,1e-6f}};
            ray.cast(s,soil);
            std::printf(" %5.2f",ray.best-2);
            if(ray.id==NONE) ++faults;
        }
        std::printf("\n");
    }
    int rubble=0,proud=0;
    for(auto& inst:s.instances) if(s.label(inst.id)=="terrain.seabed.rubble") {
        ++rubble;
        V3 p=inverse(inst.inv).p;
        if(p.y>ground(p.x,p.z)+.002f) ++proud;
    }
    std::printf("%d rubble placements, %d centres >2 mm above bare grade\n",rubble,proud);
    // Isolate the visible edges across the right flank of the cape.
    // A downward cast from each attachment gives the free projection
    // of the stone face over the bare grade at the same point in plan.
    if(auto c=s.findCamera("terrain-cape-detail")) {
        auto forward=normalize(c->target-c->eye);
        auto side=normalize(cross(forward,c->up)),up=cross(side,forward);
        std::printf("Cape visible stone heights over earth (m)\n");
        float high=0;
        V3 corner;
        int count=0;
        for(int i=0;i<40;i++) for(int j=0;j<48;j++) {
            float u=.597f+.009f*i,v=.46f+.009f*j;
            V3 d=forward+(side*((2*u-1)*16/9)+up*(1-2*v))*tanf(radians(c->vfov)*.5f);
            plant_test::Ray ray{c->eye,d};
            ray.cast(s,soil);
            if(ray.id==NONE||s.label(ray.id)!="terrain.headlands.beds") continue;
            V3 p=ray.eye+ray.d*ray.best;
            float height=p.y-ground(p.x,p.z);
            if(height>high) {high=height;corner=p;}
            ++count;
        }
        std::printf("%d samples, tallest %.4f m at %.2f %.2f %.2f\n",count,high,corner.x,corner.y,corner.z);
    }
    return faults || !rubble || proud;
}

// The theatre owner runs a stepped entrance across the raised bank.
// Test the finished terrain, including the loose rock, against the
// unchanged base on which those steps were surveyed.
int theatreExit(const char* cache) {
    Scene s=Scene::load(cache);
    constexpr V3 start{-131.50f,0,-86.32f},end{-135.8f,0,-94.035f};
    V3 right=normalize(cross(end-start,V3{0,1,0}));
    int covered=0,count=0;
    float high=-1e3f;
    for(int j=0;j<=120;j++) for(int i=-19;i<=19;i++) {
        V3 p=mix(start,end,j/120.f)+right*(i*.075f);
        p.y=ground(p.x,p.z);
        plant_test::Ray ray{p+V3{0,18,0},{1e-7f,-1,1e-7f}};
        ray.cast(s,[](auto label){return label.starts_with("terrain.");});
        float depth=18-ray.best;
        high=std::max(high,depth);
        ++count;
        if(ray.id==NONE || depth>.003f) {
            if(++covered<=5) std::printf("Check %.4f %.4f %.4f rise %.4f\n",p.x,p.y,p.z,depth);
        }
    }
    std::printf("Theatre access width 2.85 m, %d samples, %d over 3 mm or missing. "
                "Maximum rise %+.3f mm\n",count,covered,high*1000);
    return covered!=0;
}

// Trace vertically through the bearing of a coping slab. The
// local bearing is the flat Y=0 polygon. Downward rays starting
// above it measure the highest exposed part of the course below.
// Ignore neighbouring coping, rubble and all uncut ground.
int bearing(const char* cache) {
    Scene s=Scene::load(cache);
    int total=0,bedded=0,wide=0;
    float air=-1e6f;
    for(auto& i:s.instances) {
        if(s.label(i.id)!="terrain.terraces.coping") continue;
        auto pose=inverse(i.inv);
        ++total;
        int spans=0;
        float gap=1e6f;
        for(float u:{-.34f,-.18f,0.f,.18f,.34f}) {
            bool contact=false;
            for(float z:{-.29f,-.37f,-.47f,-.57f}) {
                V3 p=point(pose,{u,0,z});
                plant_test::Ray ray{p+V3{0,.173f,0},{.00001f,-1,.00001f}};
                ray.cast(s,[](auto name){return name=="terrain.terraces.wall";});
                if(ray.id==NONE) continue;
                float d=ray.best-.173f;
                gap=std::min(gap,d);
                contact|=d<=0;
            }
            spans+=contact;
        }
        air=std::max(air,gap);
        if(spans>0) ++bedded;
        if(spans>2) ++wide;
        if(spans==0 && total-bedded<=5)
            std::printf("Check coping %.4f %.4f %.4f, gap %.5f m\n",
                        pose.p.x,pose.p.y,pose.p.z,gap);
    }
    std::printf("%d slabs, %d seats on wall, %d across three or more of five stations. "
                "Largest least gap %+.2f mm. Negative values mean embedment.\n",
                total,bedded,wide,1000*air);
    return !total || total!=bedded;
}

// Fitted corner keys occur after the hearting stone, in assembly order.
// Trace a segment from the inside of a key to an interior point in
// each adjacent header. An overlap requires the same point to lie in
// both closed solids. Test the top key against the two headers and,
// for stacked keys, against the chock below.
int packing(const char* cache) {
    Scene s=Scene::load(cache);
    std::vector<const Instance*> byId(s.placementCount());
    for(auto& i:s.instances) byId[i.id]=&i;
    auto wall=[&](int id){return s.label(id)=="terrain.terraces.wall";};
    auto key=[&](int id) {
        if(s.label(id)!="terrain.terraces.pinning") return false;
        auto& n=s.blas[byId[id]->root];
        auto a=s.placementPose(id);
        // Negative Z is the depth into the wall, Y the rise. Return
        // headers have vertical sides. Only the fitted keys have a
        // per-joint correction in X in the upright axis.
        return n.lo.z<-.87f && n.hi.z<.23f && fabsf(a.y.x)>1e-8f &&
               a.z.z>.263f && a.z.z<.476f && fabsf(a.z.x)<.0001f;
    };
    auto overlap=[&](int a,int b,bool low) {
        auto& one=*byId[a];
        auto& two=*byId[b];
        auto& box=s.blas[one.root];
        auto& target=s.blas[two.root];
        for(float z:{-.337f,-.574f,-.19f,-.771f}) for(float height:{.45f,.72f,.27f,.849f}) {
            V3 p{0,mix(box.lo.y,box.hi.y,height),z};
            // The neighbour may have a different slope along its bed.
            // Also approach its upper shoulders from under the corner.
            for(float shoulder:{0.f,.162f,.276f}) for(float rise:{.724f,.471f,.212f}) {
                if(rise<.59f && shoulder>.21f) continue;
                V3 q{low?0.f:(a>b?shoulder:-shoulder),low?mix(target.lo.y,target.hi.y,.51f)
                     :rise+shoulder*.26f,-.31f+.54f*shoulder};
                V3 a0=point(s.placementPose(a),p),b0=point(s.placementPose(b),q);
                V3 a1=point(one.inv,b0),b1=point(two.inv,a0);
                float near=0,far=1;
                for(int k=0;k<13;k++) {
                    float t=(near+far)*.5f;
                    if(crosses(s,one.root,p,(a1-p)*t)) far=t;
                    else near=t;
                }
                if(!crosses(s,two.root,q,(b1-q)*(1-near))) return true;
            }
        }
        return false;
    };
    int count=0,both=0,stacked=0,pairs=0;
    for(int i=1;i+1<int(byId.size());i++) if(key(i)) {
        if(key(i+1)) continue;
        int l=i-1,r=i+1;
        while(l>=0&&!wall(l)) --l;
        while(r<int(byId.size())&&!wall(r)) ++r;
        if(l<0||r==int(byId.size())) return 2;
        bool pair=key(i-1);
        if(pair) {++stacked; pairs+=overlap(i,i-1,true);}
        ++count;
        bool west=overlap(i,l,false),east=overlap(i,r,false);
        if(west&&east) ++both;
        else if(count-both<=7) {
            auto p=s.placementPose(i).p;
            std::printf("Recheck %d at %.3f %.3f %.3f, west %d east %d\n",i,p.x,p.y,p.z,west,east);
            for(int k:{l,i,r}) {
                auto a=s.placementPose(k);
                auto n=s.blas[byId[k]->root];
                std::printf("%d p %.4f %.4f %.4f width %.4f height %.4f offset %.4f, vertical bounds %.4f…%.4f\n",
                            k,a.p.x,a.p.y,a.p.z,a.x.x,a.y.y,a.y.x,n.lo.y,n.hi.y);
            }
        }
    }
    std::printf("%d fitted keys. %d verified against both headers. %d of %d stacked pairs verified.\n",
                count,both,pairs,stacked);
    return !count || !stacked || count!=both || pairs!=stacked;
}

// Inspect new work from above the rootstock in the complete assembly.
// A tree planted into the edge of a rock can pass a check for a hanging
// root. Report stones which might instead cover part of its lower trunk.
int roots(const char* cache) {
    Scene s=Scene::load(cache);
    int trees=0,buried=0;
    float high=0;
    for(const auto& i:s.instances) {
        if(!s.label(i.id).starts_with("vegetation.")) continue;
        const auto& bounds=s.blas[i.root];
        if(bounds.lo.y>-.75f || bounds.hi.y<1.62f) continue;
        ++trees;
        V3 p=inverse(i.inv).p;
        plant_test::Ray ray{p+V3{0,3,0},{.00001f,-1,.00001f}};
        bool collar=(std::abs(p.x-westRoot.x)<.1f && std::abs(p.z-westRoot.z)<.1f) ||
                    (std::abs(p.x-62.6177f)<.1f && std::abs(p.z+42.6618f)<.1f) ||
                    (std::abs(p.x+237.55f)<.1f && std::abs(p.z+98.05f)<.1f);
        ray.cast(s,[collar](auto name){
            return (collar && (name.starts_with("terrain.spur") || name.starts_with("terrain.hills"))) ||
                   name=="terrain.polis" || name=="terrain.road.gravel" ||
                   name=="terrain.hills.shale" || name.starts_with("terrain.terraces.");
        });
        if(ray.id!=NONE && (collar || (std::abs(p.x+64.41f)<.002f && std::abs(p.z-42.8f)<.002f) ||
           (p.x>-174 && p.x<-81 && p.z<-63 && p.z>-94))) {
            std::printf("Bank at %.4f %.4f %.4f, work minus root %+.2f mm\n",
                        p.x,p.y,p.z,(3-ray.best)*1000);
        }
        if(ray.id==NONE || ray.best>3) continue;
        float rise=3-ray.best;
        high=std::max(high,rise);
        if(rise>.019f) {
            auto name=s.label(ray.id);
            std::printf("%.*s over root at %.4f %.4f %.4f, rise %.4f m\n",
                int(name.size()),name.data(),p.x,p.y,p.z,rise);
        }
        if(rise>.025f) ++buried;
    }
    std::printf("%d tree bases, highest new work above a root %.4f m, %d above 25 mm\n",
                trees,high,buried);
    return !trees || buried;
}

// Attribute exposed rock and the cut behind the wall to the mesh
// actually visible at the camera. Use a separate set of close views
// since a bare survey omits the framing of the city-wide checks.
int faces(const char* cache) {
    Scene s=Scene::load(cache);
    int errors=0;
    for(std::string_view name:{"terrain-rebate-detail","terrain-rebate-join","acropolis-abut-5",
                              "terrain-climb-oblique","terrain-climb-detail","terrain-shoulder-detail",
                              "terrain-film-648","terrain-film-1008","terrain-film-1038",
                              "terrain-film-1068","1","3","8"}) {
        auto c=s.findCamera(name);
        if(!c) return 2;
        V3 forward=normalize(c->target-c->eye);
        V3 side=normalize(cross(forward,c->up)),up=cross(side,forward);
        float scale=tanf(radians(c->vfov)*.5f);
        auto at=[&](float u,float v) {
            V3 d=forward+(side*((2*u-1)*16/9)+up*(1-2*v))*scale;
            plant_test::Ray ray{c->eye,d};
            ray.cast(s,[](auto label){return label!="terrain.sea";});
            return ray;
        };
        std::printf("%.*s at 320 by 180\n",int(name.size()),name.data());
        std::map<std::string,int> visible;
        for(int y=0;y<180;y++)for(int x=0;x<320;x++) {
            auto hit=at((x+.5f)/320,(y+.5f)/180);
            if(hit.id==NONE) continue;
            auto tag=s.label(hit.id);
            if(tag.starts_with("terrain.spur")||tag.starts_with("acropolis.")) ++visible[std::string(tag)];
            if(tag.starts_with("temple.")) ++visible["temple"];
        }
        for(auto& [tag,n]:visible)std::printf("  %s %d\n",tag.c_str(),n);
        if(name=="terrain-rebate-detail") for(float v:{.31f,.43f,.57f}) {
            for(float u:{.38f,.43f,.49f,.51f,.55f,.59f}) {
                auto hit=at(u,v);
                if(hit.id==NONE) continue;
                V3 p=hit.eye+hit.d*hit.best;
                auto label=s.label(hit.id);
                std::printf("  (%.2f,%.2f) %.*s at %.2f %.2f %.2f\n",
                            u,v,int(label.size()),label.data(),p.x,p.y,p.z);
            }
        }
        if((name=="1"||name=="3"||name=="8"||name=="terrain-film-648")&&
           (!visible["temple"]||!visible["acropolis.turns"])) ++errors;
    }
    return errors;
}

// Pinholes at the centre of the shutter. Count first-hit samples so
// a future bank or root change can be checked against the visible
// temple, street, theatre rim and the top of the island in the build.
int views(const char* cache) {
    Scene s=Scene::load(cache);
    constexpr int width=224,height=126;
    int lost=0;
    for(std::string_view name:{"1","3","4","5","6","7","8","terrain-film-1296","terrain-film-1512","terrain-film-1583"}) {
        auto c=s.findCamera(name);
        if(!c) return 2;
        s.update(name=="terrain-film-1296"?43.2f:(name=="terrain-film-1512"?50.4f:
                 (name=="terrain-film-1583"?1583.f/30:0.f)),0);
        V3 forward=normalize(c->target-c->eye);
        V3 side=normalize(cross(forward,c->up)),up=cross(side,forward);
        float scale=tanf(radians(c->vfov)*.5f)/height;
        std::map<std::string,int> hits;
        for(int y=0;y<height;y++) for(int x=0;x<width;x++) {
            V3 d=forward+(side*(2*x+1-width)+up*(height-1-2*y))*scale;
            plant_test::Ray ray{c->eye,d};
            ray.cast(s,[](auto){return true;});
            if(ray.id==NONE) continue;
            auto label=s.label(ray.id);
            for(auto group:{"temple.","acropolis.","potters.stair","ships.","ships.canvas",
                            "terrain.east-island","terrain.west-island","terrain.spur","terrain.headlands",
                            "vegetation.pine","vegetation.spur","vegetation.wild","vegetation.hillside",
                            "theatre.benches","theatre.orchestra"})
                if(label.starts_with(group)) ++hits[group];
        }
        std::printf("%.*s at %d by %d\n",int(name.size()),name.data(),width,height);
        for(auto& [label,count]:hits) std::printf("  %s %d\n",label.c_str(),count);
        if(name=="3") lost+=hits["temple."]==0;
        if(name=="4") lost+=hits["potters.stair"]==0;
        if(name=="7") lost+=hits["terrain.east-island"]==0 || hits["vegetation.pine"]==0;
        if(name=="terrain-film-1296") lost+=hits["theatre.benches"]==0;
    }
    return lost;
}
}
int main(int argc,char** argv) {
    if(argc==3 && std::string_view(argv[1])=="--footing") return footing(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--beds") return beds(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--soundings") return soundings(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--exit") return theatreExit(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--bearing") return bearing(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--packing") return packing(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--roots") return roots(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--views") return views(argv[2]);
    if(argc==3 && std::string_view(argv[1])=="--faces") return faces(argv[2]);
    Scene s;
    buildWorld(s,"terrain,acropolis,houses,potters,survey,test");
    if(argc==2) {
        s.build(0,1.f/60);
        s.save(argv[1]);
    }
    return faults?1:0;
}
