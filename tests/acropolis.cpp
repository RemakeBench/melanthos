// Standalone probe for a cached POLIS city. Build and run instructions
// are in docs/evidence/acropolis.md. Use the fixed still eye throughout
// to distinguish obstruction by a moving branch from camera movement.
#include "cameras.hpp"
#include "vegetation_ray.hpp"

#include <array>
#include <map>
#include <stdexcept>
#include <string>

using namespace polis;

namespace {
int lane(const Scene& s) {
    int samples=0,bad=0;
    // A centre and two pairs of offsets on each transverse step.
    // Cast from head height. Count a joint deeper than 14 mm or any
    // corresponding intrusion into the lane as a failed sample.
    for(int i=0;i<6;i++)for(int j=0;j<40;j++)for(int k=-2;k<=2;k++){
        float u=.325f*(j+.5f),z=-21-4*i+.355f*k;
        float x=i%2?54.5f-u:41.5f+u,h=42+i*7+.175f*(j+1);
        plant_test::Ray ray{{x,h+2.21f,z},{1.e-6f,-1,1.e-6f}};
        ray.cast(s,[](auto label){return label.starts_with("acropolis.");});
        ++samples;
        if(fabsf(ray.best-2.21f)>.014f){
            if(bad<8)std::printf("Flight %d, step %d, offset %.3f, difference %.4f m\n",
                                 i+1,j+1,.355f*k,2.21f-ray.best);
            ++bad;
        }
    }
    std::printf("%d vertical checks from 2.21 m over the transverse flights, "
                "%d outside +/- 14 mm of the intended tread\n",samples,bad);
    return bad;
}

struct Nearest {
    float t=1;
    int frame=-1;
    V3 hit{},origin{};
    uint32_t id=NONE;
    void measure(const Scene& s,const plant_test::Ray& ray,int time){
        if(ray.best>=t)return;
        t=ray.best;
        id=ray.id;
        frame=time;
        hit=ray.eye+ray.d*t;
        origin=inverse(s.placementInstance(id).inv).p;
    }
    void print(const Scene& s)const {
        if(id!=NONE)std::printf(" frame %d %s #%u t %.8f hit (%.5f %.5f %.5f)"
            " placement origin (%.5f %.5f %.5f)\n",frame,std::string(s.label(id)).c_str(),
            id,t,hit.x,hit.y,hit.z,origin.x,origin.y,origin.z);
    }
};
int market(Scene& s){
    constexpr V3 eye{-10,16.65f,81.5f};
    constexpr int first=576,last=719;
    std::array<int,21> frames{};
    std::array<Nearest,21> near{};
    std::map<std::string,int> hits;
    int covered=0,own=0;
    bool still=false;
    for(int frame=first-1;frame<=last;frame++){
        int n=frame<first?0:frame;
        s.update(n/float(FILM_FPS),FILM_SHUTTER);
        std::string mask;
        Nearest earliest;
        for(int j=0;j<=20;j++){
            V3 target{85,90+.25f*j,-80};
            plant_test::Ray ray{eye,target-eye};
            ray.best=1;
            ray.cast(s,[](auto label){return !label.starts_with("temple.");});
            if(frame>=first){
                // Test the stair separately even if hidden behind a leaf.
                plant_test::Ray stone{eye,target-eye};
                stone.best=1;
                stone.cast(s,[](auto label){return label.starts_with("acropolis.");});
                own+=stone.id!=NONE;
            }
            mask+=ray.id==NONE?'.':'X';
            if(ray.id==NONE)continue;
            earliest.measure(s,ray,n);
            if(frame<first)continue;
            ++frames[j];
            ++hits[std::string(s.label(ray.id))];
            near[j].measure(s,ray,n);
        }
        if(frame<first)still=earliest.id!=NONE;
        else if(earliest.id!=NONE)++covered;
        std::printf("%d %s",n,mask.c_str());
        if(earliest.id==NONE)std::puts("");
        else earliest.print(s);
        if(frame<first)std::fflush(stdout);
    }
    std::printf("Fixed market eye. Frames %d..%d only. X indicates any hit excluding "
                "temple geometry on the 21 rays, Y 90..95 ascending by 0.25 m.\n",first,last);
    for(int j=0;j<=20;j++){
        std::printf("Y %.2f %d/%d frames",90+.25f*j,frames[j],last-first+1);
        if(near[j].id==NONE)std::puts("");
        else near[j].print(s);
    }
    for(auto& [label,count]:hits)std::printf("%s %d first hits\n",label.c_str(),count);
    std::printf("%d/%d frames with any obstruction, %d/%d rays with an acropolis hit.\n",
                covered,last-first+1,own,(last-first+1)*21);
    return still+covered+own;
}
}

int main(int argc,char** argv)try{
    if(argc!=2)throw std::runtime_error("expected a city cache path");
    auto s=Scene::load(argv[1]);
    s.update(0,FILM_SHUTTER);
    int failed=lane(s);
    return failed+market(s)>0;
}catch(const std::exception& e){
    std::fprintf(stderr,"acropolis check failed: %s\n",e.what());
    return 2;
}
