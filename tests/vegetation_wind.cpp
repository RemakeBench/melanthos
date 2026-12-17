// Standalone planting inspection against an assembled city. The tripod
// remains fixed in world space through all five samples of the breeze.
#include "render.hpp"
#include "image.hpp"
#include "cameras.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

using namespace polis;
namespace {
using Clock=std::chrono::steady_clock;
constexpr float seconds[]={0.f,.5f,1.f,1.5f,2.f};

// The camera 'pulse' targets the 47.9% station on an annual shoot in
// its rest pose. 'crest' supplies the actual terminal mesh vertex.
int survey(Scene& scene,std::string name) {
    V3 centre=scene.findCamera("vegetation-"+name+"-pulse")->target;
    V3 tip=scene.findCamera("vegetation-"+name+"-crest")->target;
    V3 pivot=tip+(centre-tip)/.521f;
    float closest=1e8f;
    unsigned id=NONE;
    std::string label="vegetation."+name;
    for(auto& i:scene.instances) {
        if(scene.label(i.id)!=label) continue;
        float gap=length(scene.placementPose(i.id).p-pivot);
        if(gap<closest) {closest=gap;id=i.id;}
    }
    if(closest>.001f) {
        std::printf("Missing shoot %s. Closest pivot %.6f m.\n",name.c_str(),closest);
        return 1;
    }
    Affine pose=scene.placementPose(id);
    V3 local=point(inverse(pose),tip);
    float drift=0,delta=0,swing=0;
    V3 last{},first{};
    std::printf("%s shoot %u rest length %.4f m.\n",name.c_str(),id,length(tip-pivot));
    for(int k=0;k<=240;k++) {
        scene.time=k/120.f;
        auto a=inverse(scene.placementInstance(id).inv);
        V3 v=point(a,local);
        if(!k) first=last=v;
        drift=std::max(drift,length(a.p-pose.p));
        delta=std::max(delta,length(v-last));
        swing=std::max(swing,length(v-first));
        if(k%60==0) std::printf("  %4.2fs anchor %.3f mm, tip from 0 (mm) %+.2f %+.2f %+.2f\n",
            scene.time,1000*length(a.p-pose.p),1000*(v.x-first.x),1000*(v.y-first.y),1000*(v.z-first.z));
        last=v;
    }
    std::printf("  Max anchor drift %.3f mm. Furthest from 0 %.2f mm. Max step at 120 Hz %.3f mm.\n",
        drift*1000,swing*1000,delta*1000);
    return drift>.00025f||swing<.001f||delta>.02f;
}
}

int main(int argc,char** argv) {
    if(argc!=4&&argc!=5) {
        std::puts("usage: vegetation_wind CITY.bin DIRECTORY clay|colour [low]");
        return 2;
    }
    std::string mode=argv[3];
    if(mode!="clay"&&mode!="colour") return 2;
    bool clay=mode=="clay";
    auto begin=Clock::now();
    auto elapsed=[&](){return std::chrono::duration<double>(Clock::now()-begin).count();};
    auto s=Scene::load(argv[1]);
    int failed=0;
    std::vector<std::string> subjects{"spur","hillside","pine","spire"};
    for(auto& species:subjects) failed+=survey(s,species);
    s.update(0,FILM_SHUTTER);
    Renderer renderer(s);
    RenderOptions o;
    o.clay=clay;
    o.bounces=3;
    std::filesystem::path root=argv[2];
    std::filesystem::create_directories(root);
    auto take=[&](const std::string& name,std::string file) {
        const Camera* c=s.findCamera(name);
        if(!c) throw std::invalid_argument("No camera "+name);
        auto start=elapsed();
        Image image{o.w,o.h,renderer.render(*c,o)};
        writePNG(root/(file+".png"),image);
        std::printf("%s time %.3f EV %+.2f %dx%d %d spp in %.3f s, cumulative %.3f s\n",
            name.c_str(),s.time,o.exposure,o.w,o.h,o.spp,elapsed()-start,elapsed());
        std::fflush(stdout);
    };
    auto batch=[&](std::initializer_list<const char*> views,int w,int samples,float ev) {
        o.w=w;
        o.h=(w*9+8)/16;
        o.spp=samples;
        o.exposure=ev;
        for(auto name:views) take(std::string("vegetation-")+name,name);
    };
    if(argc==5) {
        if(std::string(argv[4])!="low") return 2;
        o.w=560;o.h=315;o.spp=clay?16:36;o.exposure=clay?-.38f:.56f;
        for(std::string name:{"wild","sacred"}) {
            Camera c=*s.findCamera("vegetation-"+name+"-back");
            V3 origin=c.target;
            c.target.y+=.008f;
            c.vfov=43;
            for(int k=0;k<3;k++) {
                V3 dir=k==0?normalize(origin-c.eye):k==1?V3{.73f,.16f,.71f}:V3{-.43f,.19f,.86f};
                c.eye=origin+dir*(k==0?.058f:.071f);
                std::string id=name+"-calyx-"+std::to_string(k);
                s.addCamera(id,c);
                take(id,id);
            }
        }
        // View the same fixed forks from below, so overlapping spray
        // edges can also be traced against the sky during a gust.
        for(auto name:subjects) {
            Camera c=*s.findCamera("vegetation-"+name+"-pulse");
            V3 tip=s.findCamera("vegetation-"+name+"-crest")->target;
            float lengthToTip=length(tip-c.target)/.521f;
            c.eye=c.target+V3{.768f,-1.034f,.116f}*lengthToTip;
            c.vfov=47;
            s.addCamera("low-"+name,c);
        }
        o.w=464;o.h=261;o.spp=clay?8:14;o.exposure=clay?-.23f:.59f;
        for(int k=0;k<5;k++) {
            if(k) {s.update(seconds[k],FILM_SHUTTER);renderer.update(s);}
            for(auto name:subjects) take("low-"+name,name+"-"+std::to_string(k));
        }
        return failed!=0;
    }
    batch({"potter-day","potter-back","wild-back","sacred-back","potter-stem","potter-sun",
           "wild-stem","sacred-stem"},720,clay?22:56,clay?-.75f:0);
    batch({"spur-join","spur-ledge","spur-cut","spur-rind","hillside-join","hillside-ledge",
           "hillside-cut","hillside-rind","belly","fissure","rim","elbow"},672,clay?8:16,clay?-.58f:.26f);
    batch({"plane-face","plane-oblique","plane-fork","bifurcation","lane-face","forks","lane-fork",
           "foreshore","spire-face","spire-oblique","spire-fork","spire-crest","cross","gate",
           "step-shade","post","spur-face","hillside-face"},608,clay?7:13,clay?-.68f:.13f);
    batch({"f108"},1920,clay?7:15,clay?-.7f:0);
    o.w=784;o.h=441;
    for(std::string view:{"4","7"}) take(view,view);
    for(int k=0;k<5;k++) {
        if(k) {s.update(seconds[k],FILM_SHUTTER);renderer.update(s);}
        o.w=416;o.h=234;o.spp=clay?6:11;
        o.exposure=clay?-.48f:.28f;
        for(auto name:subjects) {
            take("vegetation-"+name+"-pulse",name+"-pulse-"+std::to_string(k));
            take("vegetation-"+name+"-sway",name+"-sway-"+std::to_string(k));
        }
    }
    std::printf("Finished %.3f s, failed motion checks %d\n",elapsed(),failed);
    return failed!=0;
}
