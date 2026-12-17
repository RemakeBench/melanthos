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
// Inspect both sides of each hidden bearing. A downward ray starts
// inside the through stone and hits the rock. An upward one starts
// in the rock and touches the underside of the stone, 2 mm into its
// bed. A broken arris or an end joint may leave one sample uncovered.
int support(const Scene& s){
    struct Cut {float start;int rows;};
    int samples=0,contact=0,failed=0,beds=0,open=0;
    auto ledges=[&](int index,std::initializer_list<Cut> survey){
        bool diagonal=index==6;
        float side=index&1?-1:1;
        auto last=survey.end()-1;
        for(auto at=survey.begin();at!=last;at++){
            float y=diagonal?77-6.397f-.485f*at->rows:49+index*7-.589f-.445f*at->rows;
            int joined=0;
            for(float u:{.17f,.31f,.45f,.62f,.81f}){
                float x=mix(at->start,at[1].start,u),reach=.414f;
                auto paired=[&](float x){
                    V3 p{48+side*(10+reach),y,-19-4.f*index-x-(index==4?3.29f:0.f)};
                    if(diagonal)p={55.079f+.70710678f*(x+reach),y,-35.161f+.70710678f*(reach-x)};
                    plant_test::Ray a{p+V3{0,.064f,0},{1.e-6f,-1,1.e-6f}};
                    plant_test::Ray b{p-V3{0,.038f,0},{1.e-6f,1,1.e-6f}};
                    for(auto* ray:{&a,&b})ray->cast(s,[](auto label){return label=="acropolis.turns";});
                    return fabsf(a.best-.064f)<.001f && fabsf(b.best-.036f)<.001f;
                };
                ++samples;
                if(paired(x))++joined;
                else{
                    int nearby=paired(x-.06f)+paired(x+.06f);
                    std::printf("Break in seat %d near x=%.4f y=%.4f, neighbours at 60 mm %d/2\n",
                                index,x,y,nearby);
                    open+=nearby!=2;
                }
            }
            if(joined<4){
                ++failed;
                std::printf("Seat %d x %.3f y %.3f, only %d/5 pairs\n",index,at->start,y,joined);
            }
            contact+=joined;
            beds++;
        }
    };
    ledges(0,{{0,9},{1.78f,7},{3.34f,8},{5.04f,6},{6.78f,4},{8,0}});
    ledges(1,{{0,10},{2.19f,8},{4.06f,6},{5.89f,4},{8,0}});
    ledges(2,{{0,10},{1.42f,8},{3.51f,6},{5.14f,7},{6.29f,5},{8,0}});
    ledges(3,{{0,9},{1.23f,7},{2.83f,5},{4.65f,7},{6.38f,5},{8,0}});
    ledges(4,{{0,16},{1.26f,12},{2.29f,9},{3.39f,6},{4.71f,0}});
    ledges(5,{{0,8},{1.34f,6},{2.43f,4},{4,0}});
    ledges(6,{{0,7},{1.37f,6},{2.72f,4},{4.331f,0}});
    std::printf("Bearing pairs %d/%d at 2 mm embedment +/-1 mm, %d/%d seats below 4/5\n",
                contact,samples,failed,beds);
    return failed+open;
}

int lane(const Scene& s) {
    int samples=0,bad=0;
    // A centre and three pairs of offsets on each transverse step.
    // Cast from head height. Count a joint deeper than 14 mm or any
    // corresponding intrusion into the lane as a failed sample.
    for(int i=0;i<6;i++)for(int j=0;j<40;j++)for(int k=-3;k<=3;k++){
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

// Sample the sloping waterway above every tread and at the two
// quarter-points. Look for rock or nosings above the channel bed.
int channel(const Scene& s) {
    int samples=0,bad=0;
    for(int i=0;i<6;i++)for(int j=0;j<40;j++)for(int k=1;k<=3;k++){
        float u=j+.25f*k,h=42+i*7+.175f*u+.205f;
        float x=i%2?54.5f-.325f*u:41.5f+.325f*u,z=-23-4*i+.48f;
        plant_test::Ray ray{{x,h+1.42f,z},{1.e-6f,-1,1.e-6f}};
        ray.cast(s,[](auto label){return label.starts_with("acropolis.") ||
                                         label.starts_with("terrain.");});
        ++samples;
        if(fabsf(ray.best-1.42f)>.023f){
            if(bad<8)std::printf("Flight %d, step %d, channel %.3f %.3f %.3f, difference %.4f m, %s\n",
                        i+1,j+1,x,h,z,1.42f-ray.best,
                        ray.id==NONE?"miss":std::string(s.label(ray.id)).c_str());
            ++bad;
        }
    }
    std::printf("%d checks down to the centre of the six channels, %d outside +/- 23 mm\n",
                samples,bad);
    return bad;
}

// Survey the five outside return drains from the end of the rising
// flight to the outlet. Keep the origin below the stone lintel.
int drain(const Scene& s){
    constexpr V3 axis[]={{0,.205f,.48f},{.75f,.193f,.48f},{1.67f,.178f,.48f},
        {2.34f,.167f,.48f},{2.628f,.159f,.768f},{2.628f,.136f,1.73f},
        {2.628f,.115f,2.81f},{2.628f,.099f,3.75f},{2.628f,.079f,4.87f},
        {2.628f,.059f,5.83f},{2.628f,.047f,6.57f},{2.325f,.041f,6.873f},
        {1.738f,.028f,6.873f},{1.47f,.024f,7.141f},{1.47f,.017f,7.49f},
        {1.47f,-.12f,9.08f},{1.47f,-.177f,9.226f}};
    int samples=0,bad=0;
    for(int i=0;i<5;i++){
        float sign=i%2?-1:1;
        V3 origin{48+6.5f*sign,49+7.f*i,-27-4.f*i};
        for(int j=1;j<int(std::size(axis));j++){
            V3 a=axis[j-1],b=axis[j];
            int n=int(ceilf(length(b-a)/.036f));
            for(int k=0;k<n;k++){
                V3 p=origin+mix(a,b,(k+.5f)/n)*V3{sign,1,1};
                plant_test::Ray ray{p+V3{0,.156f,0},{1.e-6f,-1,1.e-6f}};
                ray.cast(s,[](auto label){return label.starts_with("acropolis.") ||
                                                 label.starts_with("terrain.");});
                ++samples;
                if(fabsf(.156f-ray.best)>.021f){
                    if(bad<8)std::printf("Outlet %d at %.3f %.3f %.3f difference %.4f m\n",
                            i+1,p.x,p.y,p.z,.156f-ray.best);
                    if(bad<8 && ray.id!=NONE){
                        auto pose=inverse(s.placementInstance(ray.id).inv);
                        std::printf("%s at %.3f %.3f %.3f spans %.3f %.3f %.3f\n",
                            std::string(s.label(ray.id)).c_str(),pose.p.x,pose.p.y,pose.p.z,
                            length(pose.x),length(pose.y),length(pose.z));
                    }
                    ++bad;
                }
            }
        }
    }
    std::printf("%d checks along five return gutters, %d outside +/- 21 mm of surveyed fall\n",
            samples,bad);
    return bad;
}

// Follow the inclined outer binding stones and the top of the inner
// curb. Leave room for a chipped joint at a crossing. A high hit
// catches any projecting overhang at hand height, a miss catches an
// open bed or loss of contact at the end of a turn.
int coping(const Scene& s){
    int checked=0,bad=0;
    auto test=[&](V3 p){
        plant_test::Ray ray{p+V3{0,.317f,0},{1.e-6f,-1,1.e-6f}};
        ray.cast(s,[](auto label){return label.starts_with("acropolis.") ||
                                         label.starts_with("terrain.");});
        ++checked;
        if(ray.best>.358f || ray.best<.294f){
            if(bad<8)std::printf("Coping at %.3f %.3f %.3f, difference %.4f m %s\n",
                p.x,p.y,p.z,.317f-ray.best,
                ray.id==NONE?"miss":std::string(s.label(ray.id)).c_str());
            ++bad;
        }
    };
    for(int sign:{-1,1})for(int i=0;i<160;i++){
        float l=(i+.5f)*.1f;
        float y=15+.5f*clamp(l,0,6)+.5f*clamp(l-8,0,6);
        test({48+sign*5.825f,y-.11f,42-l});
    }
    for(int i=0;i<6;i++)for(int j=0;j<130;j++){
        float l=(j+.5f)*.1f;
        float x=i%2?54.5f-l:41.5f+l;
        test({x,42+7*i+7*l/13+.967f,-23-4*i+.273f});
    }
    std::printf("%d coping checks (320 at foot and 780 on inner runs), "
                "%d outside -41 to +23 mm\n",checked,bad);
    return bad;
}

// Follow the level turn pads and then the strip between shafts and
// parapet. Allow the compacted bedding 33 mm below worn flag joints.
int returns(const Scene& s){
    int samples=0,bad=0;
    auto survey=[&](V3 a,V3 b,V3 across){
        int count=int(ceilf(length(b-a)/.1f));
        for(int i=0;i<=count;i++)for(int k=-1;k<=1;k++){
            auto p=mix(a,b,float(i)/count)+across*(.31f*k);
            plant_test::Ray ray{p+V3{0,2.21f,0},{1.e-6f,-1,1.e-6f}};
            ray.cast(s,[](auto label){return label.starts_with("acropolis.") ||
                                             label.starts_with("terrain.");});
            ++samples;
            if(ray.best>2.25f || ray.best<2.196f){
                if(bad<8)std::printf("Pad at %.3f %.3f %.3f, difference %.4f m\n",
                        p.x,p.y,p.z,2.21f-ray.best);
                ++bad;
            }
        }
    };
    for(int i=0;i<6;i++){
        float x=i%2?39.85f:56.15f,h=49+7*i,z=-21-4*i;
        survey({x,h,z},{x,h,i==5?-44.38f:z-4},{1,0,0});
    }
    survey({39.85f,84,-44.38f},{48,84,-44.38f},{0,0,1});
    survey({48,84,-44.38f},{48,84,-55},{1,0,0});
    std::printf("%d vertical checks through the turns and doorway, %d outside -40..+14 mm\n",
                samples,bad);
    return bad;
}

// Check three points near the optical axis through the door at
// each of the six crossing views.
int gateway(Scene& s){
    int hits=0;
    for(int n=1063;n<=1068;n++){
        auto c=s.findCamera("acropolis-film-"+std::to_string(n));
        if(!c)throw std::runtime_error("missing registered crossing camera");
        s.update(n/float(FILM_FPS),FILM_SHUTTER);
        int bad=0;
        for(float dx:{-1.f,0.f,1.f}){
            plant_test::Ray ray{c->eye,c->target-c->eye+V3{dx,0,0}};
            ray.best=1;
            ray.cast(s,[](auto){return true;});
            bad+=ray.id!=NONE;
        }
        std::printf("Frame %d, %d/3 obstructions before aim point at Z %.4f\n",n,bad,c->target.z);
        hits+=bad;
    }
    return hits;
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
    const auto* view=s.findCamera("3");
    if(!view)throw std::runtime_error("missing registered market still");
    const V3 eye=view->eye;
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
    int failed=support(s);
    failed+=lane(s);
    failed+=channel(s);
    failed+=drain(s);
    failed+=coping(s);
    failed+=returns(s);
    failed+=gateway(s);
    return failed+market(s)>0;
}catch(const std::exception& e){
    std::fprintf(stderr,"acropolis check failed: %s\n",e.what());
    return 2;
}
