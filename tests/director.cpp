// Standalone diagnostic for the assembled city. See docs/evidence/director.md.
#include "cameras.hpp"
#include "scene.hpp"
#include "vegetation_ray.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>

using namespace polis;

namespace {
void check(bool ok, int frame, const char* message) {
    if (!ok) throw std::runtime_error(std::to_string(frame)+"  "+message);
}

// Position in the 4K gate, plus pixels per metre normal to the optical axis.
V3 plate(int frame,V3 mark) {
    auto c=sampleFilm(frame);
    V3 z=normalize(c.target-c.eye),x=normalize(cross(z,c.up)),y=cross(x,z);
    float depth=dot(mark-c.eye,z);
    check(depth>0,frame,"match mark behind camera");
    float scale=1080/(tanf(.5f*radians(c.vfov))*depth);
    return {1920+scale*dot(mark-c.eye,x),1080-scale*dot(mark-c.eye,y),scale};
}

// Follow the spar height on the mast axis. The hull is the first placement
// of each boat and shares the rigid roll of its spars. The survey marks
// below are world positions before that roll, in metres.
V3 yard(Scene& scene,int frame) {
    bool merchant=frame==1655;
    auto label=merchant?"ships.berth":"ships.left";
    V3 mark=merchant?V3{120,7.92f,176}:V3{41.16f,8,233.19f};
    scene.time=frame/float(FILM_FPS);
    scene.shutter=0;
    for(uint32_t id=0;id<scene.placementCount();++id) {
        if(scene.label(id)!=label)continue;
        V3 local=point(inverse(scene.placementPose(id)),mark);
        return point(inverse(scene.placementInstance(id).inv),local);
    }
    throw std::runtime_error("missing mast for the dusk cut");
}

constexpr V3 offering{100.98f,86.125f,-75.963f};

void matches(Scene& s) {
    // Locate the two mantled actors by their standing marks. In this cast
    // the open right hand follows the head, torso, cloth, belt and limbs.
    auto palm=[&](int f,V3 origin,std::string_view label) {
        for (uint32_t id=0;id+10<s.placementCount();++id) {
            if(s.label(id)!=label || length(s.placementPose(id).p-origin)>.004f)continue;
            check(s.label(id+10)==label,f,"missing raised hand");
            s.time=f/float(FILM_FPS);
            s.shutter=0;
            return plate(f,point(inverse(s.placementInstance(id+10).inv),{0,0,.12f}));
        }
        throw std::runtime_error("missing actor on greeting mark");
    };
    auto pair=[](int f,V3 a,V3 b) {
        auto error=std::hypot(a.x-b.x,a.y-b.y);
        std::printf("%d/%d  (%.3f,%.3f) to (%.3f,%.3f)  %.3f px, scale x%.3f\n",
                    f,f+1,a.x,a.y,b.x,b.y,error,b.z/a.z);
        check(error<.5f,f,"match exceeds half a pixel at 4K");
    };
    auto greeting=palm(719,{-18.3f,15,67},"life.walkers");
    auto answer=palm(720,{-131,34,-43.32f},"life.leader");
    pair(719,greeting,answer);
    constexpr V3 corner{97.55f,96.25f,-80.45f};
    auto far=plate(1151,corner),near=plate(1152,corner);
    pair(1151,far,near);
    check(near.z>2.5f*far.z,1152,"lost change of scale on temple corner");
    for (int f:{1151,1152}) {
        auto west=plate(f,{88,96.25f,-80.45f}),east=plate(f,corner);
        check(west.x<east.x && west.y<east.y,f,"reversed the slope of the cornice");
    }
    auto hand=plate(1259,offering),dish=plate(1260,offering);
    pair(1259,hand,dish);
    check(dish.z>4.5f*hand.z,1260,"lost change of scale on bowl");
    check(dot(normalize(offering-sampleFilm(1259).eye),normalize(offering-sampleFilm(1260).eye))>.9999f,
          1259,"jump across the offering axis");
    auto merchant=plate(1655,yard(s,1655)),launch=plate(1656,yard(s,1656));
    pair(1655,merchant,launch);
}

// Check the frame edges at both shutter limits as well as at mid-exposure.
// These points follow the hulls. Geometry checks cover actual intersections.
float edgeRoom(const Camera& c,V3 p,float dt) {
    V3 eye=c.eye+c.velocity*dt;
    V3 f=normalize(c.target+c.targetVelocity*dt-eye);
    V3 right=normalize(cross(f,c.up)),up=cross(right,f);
    float depth=dot(p-eye,f);
    if (depth<=0) return -1;
    float half=depth*tanf(.5f*radians(c.vfov));
    return .5f-.5f*std::max(fabsf(dot(p-eye,right))*(9.f/16),fabsf(dot(p-eye,up)))/half;
}
void framing() {
    float sail=1,galley=1,crown=1;
    for (int i=0;i<FILM_FRAMES;i++) {
        if (i>=216 && (i<288 || i>=360) && i<1656) continue;
        Camera c=sampleFilm(i);
        for (float dt:{-.5f*FILM_SHUTTER,0.f,.5f*FILM_SHUTTER}) {
            float t=i/float(FILM_FPS)+dt;
            if (i<216) {
                V3 mast=V3{-32,0,350}+V3{.45f,0,-1.43f}*t;
                for (auto p:{V3{-8,15,-2.5f},V3{8,15,2.5f},V3{0,16.74f,0},V3{-2.7f,0,8.6f}})
                    sail=std::min(sail,edgeRoom(c,mast+p,dt));
                check(sail>0,i,"inbound yard or stern outside frame");
            } else if (i<360) {
                for (float end:{-17.56f,17.56f})
                    galley=std::min(galley,edgeRoom(c,{-86+1.2f*t+end,2.5f,210},dt));
                check(galley>0,i,"galley end outside frame");
            } else {
                for (float x:{48.f,98.f})
                    crown=std::min(crown,edgeRoom(c,{x,101,-91},dt));
                check(crown>.025f,i,"insufficient sky around the dusk temple crest");
            }
        }
    }
    std::printf("Minimum margin as a fraction of the relevant dimension: merchant %.5f, "
                "galley %.5f, dusk temple %.5f\n",sail,galley,crown);
}

float edgeDistance2(V3 p, V3 a, V3 b) {
    V3 d=b-a;
    return length2(p-(a+d*saturate(dot(p-a,d)/std::max(length2(d),1.e-18f))));
}
float faceDistance(V3 p, V3 a, V3 b, V3 c) {
    V3 normal=cross(b-a,c-a);
    if (length2(normal)>1.e-22f && dot(cross(b-a,p-a),normal)>=0 &&
        dot(cross(c-b,p-b),normal)>=0 && dot(cross(a-c,p-c),normal)>=0)
        return fabsf(dot(normal,p-a))/length(normal);
    return sqrtf(std::min({edgeDistance2(p,a,b),edgeDistance2(p,b,c),edgeDistance2(p,c,a)}));
}
bool outside(const Node& n, V3 p, V3 r) {
    return maxcomp(maxv(n.lo-p,p-n.hi)-r)>0;
}
struct Report {
    float clearance=2.5f, peakSpeed=0, peakSpin=0, maxAim=0;
    int closest=-1;
    uint32_t id=NONE;
    void print(int a, int b, const Scene& scene) const {
        std::printf("%d..%d  speed %.3f m/s  pan %.3f deg/s  aim %.3f m/s  clear %s%.4f m",
                    a,b,peakSpeed,peakSpin,maxAim,id==NONE?">=":"",clearance);
        if (id!=NONE)
            std::printf("  frame %d  %s (%u)",closest,std::string(scene.label(id)).c_str(),id);
        std::puts("");
        std::fflush(stdout);
    }
};

// Follow the renderer. A pose is fixed at the shutter centre and translates
// with the instance velocity. Enclose the aperture in a sphere and reserve
// the full relative travel from shutter centre to either end. The extra
// 2 mm is padding for round-off when traversing the two hierarchies.
struct Probe {
    const Scene& scene;
    const Camera& c;
    Report& r;
    int frame;
    void faces(uint32_t root, const Instance& i, const Affine& pose,
               V3 local, V3 half, float margin) const {
        const Node& n=scene.blas[root];
        if (outside(n,local,half)) return;
        if (n.count==0) {
            faces(n.first,i,pose,local,half,margin);
            faces(n.first+1,i,pose,local,half,margin);
            return;
        }
        for (unsigned j=n.first;j<n.first+n.count;j++) {
            const Tri& t=scene.tris[j];
            V3 a=point(pose,t.a);
            float d=faceDistance(c.eye,a,a+vector(pose,t.e1),a+vector(pose,t.e2))-margin;
            if (d<r.clearance) {
                r.clearance=d;
                r.closest=frame;
                r.id=i.id;
            }
        }
    }
    void test(unsigned root=0) const {
        // Instance motion is already included in world bounds.
        const Node& n=scene.tlas[root];
        if (outside(n,c.eye,V3(r.clearance+c.aperture+length(c.velocity)*FILM_SHUTTER*.5f+.002f))) return;
        if (n.count==0) {
            test(n.first);
            test(n.first+1);
            return;
        }
        for (unsigned j=n.first;j<n.first+n.count;j++) {
            const auto& i=scene.instances[j];
            float margin=c.aperture+length(i.velocity-c.velocity)*FILM_SHUTTER*.5f;
            const auto& a=i.inv;
            auto local=point(a,c.eye);
            auto half=(r.clearance+margin+.002f)*(absv(a.x)+absv(a.y)+absv(a.z));
            faces(i.root,i,inverse(a),local,half,margin);
        }
    }
};
void stills(Scene& scene) {
    Scene registration;
    addCameras(registration);
    scene.update(0,FILM_SHUTTER);
    for (int i=1;i<=8;i++) {
        auto name=std::to_string(i);
        auto c=scene.findCamera(name), expected=registration.findCamera(name);
        check(c && expected,-i,"missing numbered camera");
        check(length(c->eye-expected->eye)<.0001f && length(c->target-expected->target)<.0001f &&
              length(c->up-expected->up)<.0001f && fabsf(c->vfov-expected->vfov)<.0001f &&
              c->lighting==i && c->focus==expected->focus && fabsf(c->aperture-expected->aperture)<1.e-7f &&
              length2(c->velocity)==0 && length2(c->targetVelocity)==0,-i,"stale still camera in cache");
        Report r;
        Probe{scene,*c,r,-i}.test();
        std::printf("Still %d  ",i);
        r.print(-i,-i,scene);
        check(r.clearance>.08f,-i,"still camera too close to geometry");
        if (i==8) {
            auto end=sampleFilm(FILM_FRAMES-2*FILM_BEAT);
            check(length(c->eye-end.eye)<.0001f && length(c->target-end.target)<.0001f &&
                  c->vfov==end.vfov && c->focus==end.focus && c->aperture==end.aperture &&
                  c->lighting==end.lighting,-i,"still 8 no longer returns on the final hold");
        }
    }
}
void film(Scene& scene) {
    static_assert(FILM_FPS==30 && FILM_FRAMES==1800 && FILM_BEAT==18);
    matches(scene);
    framing();
    for (int n:{-1,FILM_FRAMES}) {
        try {sampleFilm(n);} catch (const std::out_of_range&) {continue;}
        check(false,n,"out-of-bounds frame accepted");
    }
    int begin=0;
    for (int end:{216,288,360,432,504,576,720,864,1008,1152,1260,1296,1584,1656,FILM_FRAMES}) {
        Report r;
        check(begin%FILM_BEAT==0,begin,"cut off the beat");
        for (int i=begin;i<end;i++) {
            auto c=sampleFilm(i);
            V3 d=c.target-c.eye;
            check(c.focus>0 && c.aperture>0 && c.vfov>5 && c.vfov<60,i,"invalid lens");
            check(length(cross(d,c.up))>2,i,"camera axis too close to vertical");
            check(c.lighting==(i<216?9:i<432?6:i<576?4:i<1296?10:i<1584?7:8),i,"wrong light");
            if (i>=1764 || (i>=990 && i<1008))
                check(length2(c.velocity)==0 && length2(c.targetVelocity)==0,i,"moving during hold");
            if (i>begin && i+1<end) {
                auto a=sampleFilm(i-1), b=sampleFilm(i+1);
                // Include the gateway and offering joins and the holds.
                check(length((b.eye-a.eye)*(.5f*FILM_FPS)-c.velocity)<.25f &&
                      length((b.target-a.target)*(.5f*FILM_FPS)-c.targetVelocity)<.25f,
                      i,"discontinuity or inconsistent shutter velocity");
            }
            r.peakSpeed=std::max(r.peakSpeed,length(c.velocity));
            r.maxAim=std::max(r.maxAim,length(c.targetVelocity));
            float angular=length(cross(d,c.targetVelocity-c.velocity))/length2(d);
            r.peakSpin=std::max(r.peakSpin,angular*180/PI);
            scene.update(i/float(FILM_FPS),FILM_SHUTTER);
            if (i>=1224 && i<=1260) {
                plant_test::Ray ray{c.eye,offering-c.eye};
                ray.best=1;
                ray.cast(scene,[](auto){return true;});
                check(ray.id!=NONE && scene.label(ray.id)=="sculpture.libation.phiale",
                      i,"bowl obscured before or at the insert");
                check(edgeRoom(c,offering,0)>.25f,i,"bowl too near the edge before the insert");
            }
            // Test the moving doorway on every frame around the crossing.
            // Stop at the aim plane so the walker in the court beyond is free.
            if (i>=1060 && i<=1076) {
                for (float dx:{-1.f,0.f,1.f}) {
                    plant_test::Ray ray{c.eye,d+V3{dx,0,0}};
                    ray.best=1;
                    ray.cast(scene,[](auto){return true;});
                    check(ray.id==NONE,i,"gateway blocked before the court");
                }
            }
            Probe{scene,c,r,i}.test();
            if (r.clearance<=.08f) {
                r.print(begin,i,scene);
                check(false,i,"film camera too close to geometry");
            }
        }
        r.print(begin,end-1,scene);
        begin=end;
    }
    std::puts("1800 shutter centres, 15 moves, both holds, 51 gateway rays, lighting and timing checked.");
}
} // namespace

int main(int argc, char** argv) try {
    if (argc!=2) throw std::runtime_error("expected one full scene cache path");
    auto scene=Scene::load(argv[1]);
    if (scene.tlas.empty()) throw std::runtime_error("missing geometry");
    std::printf("%u instances. Clearance subtracts lens radius and maximum relative shutter travel. Capped at 2.5 m.\n",scene.placementCount());
    stills(scene);
    film(scene);
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr,"director check failed: %s\n",error.what());
    return 1;
}
