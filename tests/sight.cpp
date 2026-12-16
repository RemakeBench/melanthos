// Registration of the bronze-to-theatre cut. Run against a full scene cache.
// See docs/evidence/director.md for the survey and invocation.
#include "cameras.hpp"
#include "vegetation_ray.hpp"

#include <array>
#include <map>
#include <stdexcept>
#include <string>

using namespace polis;

namespace {
constexpr int start=1296;
constexpr int intervals=512;
constexpr int last=start+FILM_BEAT;
constexpr float pixelTolerance=.5f;

// Projected left tip, nearest point and right tip from the approved camera
// path, sampled every third frame. The fractions are measured from top left.
struct Mark { float x,y; };
struct Reference { int frame; std::array<Mark,3> edge; };
constexpr Reference reference[]={
    {1296, {{{.3082f,.4294f},{.5465f,.6737f},{.8382f,.4926f}}}},
    {1299, {{{.3118f,.4364f},{.5464f,.6815f},{.8379f,.5030f}}}},
    {1302, {{{.3154f,.4433f},{.5462f,.6892f},{.8375f,.5134f}}}},
    {1305, {{{.3189f,.4502f},{.5460f,.6969f},{.8372f,.5238f}}}},
    {1308, {{{.3224f,.4571f},{.5457f,.7045f},{.8368f,.5342f}}}},
    {1311, {{{.3259f,.4638f},{.5454f,.7119f},{.8364f,.5446f}}}},
    {1314, {{{.3293f,.4706f},{.5450f,.7193f},{.8359f,.5550f}}}}
};
static_assert(start==18*FILM_BAR && last==reference[6].frame);

Mark project(const Camera& c,V3 p) {
    V3 f=normalize(c.target-c.eye);
    V3 r=normalize(cross(f,c.up)), u=cross(r,f);
    auto d=p-c.eye;
    float z=dot(f,d);
    if(!(z>0)) throw std::runtime_error("theatre behind camera");
    float h=.5f/(z*tanf(radians(c.vfov)*.5f));
    return {.5f+.5625f*h*dot(r,d),.5f-h*dot(u,d)};
}

bool check(Scene& s) {
    if(s.tlas.empty()) throw std::runtime_error("missing geometry");
    // Only the rear wall is circular. The seating uses a shallower central
    // arc. The radius and elevation probe the projected outside of the cap.
    constexpr float radius=41.58f, y=49.615f, halfArc=1.231f;
    int missed=0, marks=0;
    float worst=0;
    std::printf("Frames %d..%d at shutter centre. %d rays per pose. "
                "0 missed revetment rays allowed. Maximum registration error %.2f px at 3840 x 2160.\n",
                start,last,intervals+1,pixelTolerance);
    for(int f=start;f<=last;f++) {
        auto c=sampleFilm(f);
        s.update(f/float(FILM_FPS),FILM_SHUTTER);
        std::map<std::string,int> hits;
        float error=0;
        int first=-1;
        std::printf("%d",f);
        for(int j=0;j<=intervals;j++) {
            float theta=(1-2.f*j/intervals)*halfArc;
            V3 p{-127+radius*sinf(theta),y,-45-radius*cosf(theta)};
            plant_test::Ray ray{c.eye,p-c.eye};
            ray.cast(s,[](auto){return true;});
            std::string label=ray.id==NONE?"miss":std::string(s.label(ray.id));
            ++hits[label];
            if(label!="theatre.revetment") {
                ++missed;
                if(first<0) first=j;
            }
            if(j%(intervals/2)) continue;
            auto m=project(c,p);
            if(!(m.x>=0 && m.x<=1 && m.y>=0 && m.y<=1))
                throw std::runtime_error("parapet outside frame "+std::to_string(f));
            std::printf(" (%.4f,%.4f)",m.x,m.y);
            for(const auto& v:reference) if(f==v.frame) {
                auto target=v.edge[j/(intervals/2)];
                error=std::max(error,std::hypot(3840*(m.x-target.x),2160*(m.y-target.y)));
                ++marks;
            }
        }
        for(const auto& [name,count]:hits) std::printf("  %s %d",name.c_str(),count);
        if(first>=0) std::printf("  first miss %d/%d",first,intervals);
        if((f-start)%3==0) std::printf("  max delta %.3f px",error);
        worst=std::max(worst,error);
        std::puts("");
    }
    std::printf("%d rays, %d missed. %d registration marks, largest error %.3f px.\n",
                (last-start+1)*(intervals+1),missed,marks,worst);
    return missed==0 && marks==3*std::size(reference) && worst<=pixelTolerance;
}
} // namespace

int main(int argc,char** argv) try {
    if(argc!=2) throw std::runtime_error("expected one full scene cache path");
    auto s=Scene::load(argv[1]);
    if(!check(s)) throw std::runtime_error("parapet occluded or camera registration changed");
    return 0;
} catch(const std::exception& e) {
    std::fprintf(stderr,"theatre sightline check failed: %s\n",e.what());
    return 1;
}
