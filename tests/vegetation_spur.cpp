#include "cameras.hpp"
#include "vegetation_ray.hpp"
#include <array>

using namespace polis;
namespace {
constexpr V3 lo{-229.1f,63,-121.16f},hi{-217.62f,76.25f,-112.60f};
float distanceToTree(const Camera& c) {
    V3 v=maxv(maxv(lo-c.eye,c.eye-hi),V3(0));
    return length(v)-c.aperture-.5f*FILM_SHUTTER*length(c.velocity);
}

// Project rays from the registered eye on a 1/800 x 1/400 grid.
// Count pixels covered by this tree alone, including holes in its crown.
int testWindow(const Scene& s,const Camera& c) {
    V3 f=normalize(c.target-c.eye),r=normalize(cross(f,c.up)),u=cross(r,f);
    float h=tanf(.5f*radians(c.vfov));
    int branch=0,glint=0,island=0,overlap=0;
    float left=1,low=0;
    for(int i=600;i<=800;i++) for(int j=0;j<=168;j++) {
        float x=i/800.f,y=j/400.f;
        V3 d=f+h*(r*((x-.5f)*32.f/9.f)+u*(1.f-2*y));
        plant_test::Ray ray{c.eye,d};
        ray.best=24;
        ray.cast(s,[](auto l){return l=="vegetation.spur";});
        if(ray.id==NONE) continue;
        ++branch;
        if(i>=704&&j>=80) ++glint;
        if(j>=40&&j<80) ++island;
        // Also test the actual undulating skyline, including its higher
        // peaks above the protected rectangular window.
        plant_test::Ray summit{c.eye,d};
        summit.cast(s,[](auto l){return l.starts_with("terrain.east-island");});
        if(summit.id!=NONE) {
            if(!overlap) std::printf("First island overlap %.5f %.5f, shoot %u\n",x,y,ray.id);
            ++overlap;
        }
        left=std::min(left,x);low=std::max(low,y);
    }
    std::printf("Time %.2f s. Olive %d of 33969 rays, leftmost x %.5f lowest y %.5f, "
                "glint %d, island window %d, island silhouette %d.\n",
                s.time,branch,left,low,glint,island,overlap);
    return !branch||glint||island||overlap;
}
}
int main(int argc,char** argv) {
    if(argc!=2) {std::puts("usage: vegetation_spur SCENE.bin");return 2;}
    auto s=Scene::load(argv[1]);
    auto c=*s.findCamera("7");
    float reverse=1e5f;
    for(int i=1296;i<=1583;i++) reverse=std::min(reverse,distanceToTree(sampleFilm(i)));
    std::printf("To the olive envelope. Still 7 %.3f m, reverse 1296..1583 minimum %.3f m.\n",
                distanceToTree(c),reverse);
    int failed=reverse<.08f||distanceToTree(c)<.08f;
    std::puts("First hits from 7 at time zero");
    s.update(0,FILM_SHUTTER);
    for(auto p:std::array<V3,11>{{{-127,34,-45},{-127,40,-29},{-131,35.5f,-43.3f},
              {-119.64f,35.5f,-42.74f},{-187,53,-103.7f},{-211,52,-82},{-38,1,267},
              {43,1,250},{470,8,2350},{345,8,2350},{-220.248f,74.922f,-116.66f}}}) {
        plant_test::Ray ray{c.eye,normalize(p-c.eye)};
        ray.cast(s,[](auto){return true;});
        std::string label=ray.id==NONE?"miss":std::string(s.label(ray.id));
        std::printf("%8.2f %7.2f %8.2f first hit %s %.3f m\n",p.x,p.y,p.z,label.c_str(),ray.best);
        if((p.y<73)==(label=="vegetation.spur")) failed++;
    }
    std::puts("Glint x .88..1 y .20...42. Island x .75..1 y .10...1975.");
    failed+=testWindow(s,c);
    for(float t:{.24f,.93f,1.62f,2.31f,3.f,3.69f}) {
        s.update(t,FILM_SHUTTER);
        failed+=testWindow(s,c);
    }
    return failed!=0;
}
