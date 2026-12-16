// Deliberately synthetic stress test. It is never added to a city render.
// A million-triangle sloped bed and a tiled field of open racks exercise
// water, grazing shadows, indirect light, mixed-size instances and refits.
#include "world.hpp"

#include <array>
#include <cmath>
#include <random>

namespace polis {
namespace {

Mesh cube() {
    Mesh m;
    for (int axis=0;axis<3;axis++) for (int sign: {-1,1}) {
        V3 n{},u{},v{};
        n[axis]=.5f*sign;
        u[(axis+1)%3]=.5f*sign;
        v[(axis+2)%3]=.5f;
        m.quad(n-u-v,n+u-v,n+u+v,n-u+v,NEUTRAL);
    }
    return m;
}

Mesh sphere(int lon,int lat) {
    Mesh m;
    auto p=[&](int i,int j) {
        if (j==0 || j==lat) return V3{0,j==0?-1.f:1.f,0};
        float a=TAU*(i%lon)/lon, b=PI*(float(j)/lat-.5f);
        return V3{cosf(a)*cosf(b),sinf(b),sinf(a)*cosf(b)};
    };
    for (int j=0;j<lat;j++) for (int i=0;i<lon;i++) {
        V3 a=p(i,j), b=p(i,j+1), c=p(i+1,j+1), d=p(i+1,j);
        m.smooth(a,b,c,a,b,c,NEUTRAL);
        m.smooth(a,c,d,a,c,d,NEUTRAL);
    }
    return m;
}

float height(float x,float z) {
    float slope=z>0 ? -.1f*z : -.16f*z;
    return slope+(.15f+.012f*fabsf(z))*(sinf(x*.078f)+cosf(z*.085f))
        +.035f*cosf(x*1.1f+z*.79f);
}

void bed(Scene& s) {
    for (int tz=0;tz<16;tz++) for (int tx=0;tx<16;tx++) {
        Mesh m;
        auto vertex=[&](int i,int j) {
            float x=(tx*48+i-384)*.75f, z=(tz*48+j-512)*.75f;
            return V3{x,height(x,z),z};
        };
        for (int j=0;j<48;j++) for (int i=0;i<48;i++) {
            V3 a=vertex(i,j), b=vertex(i,j+1), c=vertex(i+1,j+1), d=vertex(i+1,j);
            m.quad(a,b,c,d,a.y<.5f ? SAND : SOIL);
        }
        s.place(s.addMesh("calibration.ground",std::move(m)));
    }
    Mesh m;
    m.quad({-4000,0,-80},{-4000,0,4000},{4000,0,4000},{4000,0,-80},SEA);
    s.place(s.addMesh("calibration.water",std::move(m)));
}

} // namespace

void buildCalibration(Scene& s) {
    bed(s);
    MeshId block=s.addMesh("calibration.racks",cube());
    MeshId bead=s.addMesh("calibration.beads",sphere(12,8));
    MeshId ball=s.addMesh("calibration.samples",sphere(64,32));
    std::mt19937 rng(2026);
    auto u=[&] { return (rng()>>8)*(1.f/16777216); };
    constexpr std::array paints{LIMESTONE,MARBLE,PLASTER,TERRACOTTA,CERAMIC,WOOD,BRONZE,
        GOLD,IRON,RED_PAINT,BLUE_PAINT,FABRIC,LEAF,CRAG,ROPE,SAIL};
    for (int row=0;row<42;row++) for (int i=-30;i<30;i++) {
        float x=(i+.5f)*8, z=-16-row*8;
        Affine frame=translate({x,height(x,z)+.6f,z})*rotY((u()-.5f)*.27f);
        int n=2+int(u()*4);
        auto box=[&](V3 p,V3 size,Mat mat) {
            s.place(block,frame*translate(p)*scale(size),mat,tint(V3(.65f+.35f*u())));
        };
        box({0,-1,0},{7,2,7},LIMESTONE);
        for (int a: {-1,1}) for (int b: {-1,1})
            box({a*2.8f,n*.9f,b*2.8f},{.48f,n*1.8f,.48f},i%2?WOOD:MARBLE);
        for (int j=0;j<n;j++) {
            float y=j*1.8f;
            box({0,y+1.73f,0},{6.6f,.14f,6.6f},j+1==n?TERRACOTTA:PLASTER);
            for (int k=0;k<18;k++) {
                float r=.12f+.39f*u();
                V3 p{(k%6-2.5f)*.98f,y+r,(k/6-1)*1.7f};
                s.place(bead,frame*translate(p)*scale(r),paints[rng()%paints.size()]);
            }
        }
        if (row%7==0 && i%8==0)
            s.plumes.push_back({{x,frame.p.y+1.8f*n,z},8,{3,0,0},.3f,.32f,6*u()});
    }
    for (int i=0;i<16;i++) {
        float x=(i-7.5f)*3;
        s.place(block,translate({x,0,-2})*scale({2.85f,3,4}),LIMESTONE);
        s.place(ball,translate({x,2.5f,-2}),paints[i]);
        if (i%2) {
            s.lamps.push_back({{x,1.8f,.1f},.06f,{2.5f,1.1f,.25f}});
            s.place(ball,translate({x,1.8f,.1f})*scale(.06f),EMITTER);
        }
    }
    for (int i=-16;i<=16;i++) {
        Motion motion;
        motion.hz=.23f; motion.amplitude={0,.18f,0}; motion.phase=i*.68f;
        s.place(bead,translate({i*2.f,0,12})*scale(.34f),i%3?WOOD:RED_PAINT,WHITE,motion);
    }
    auto camera=[&](int shot,V3 eye,V3 target,float vfov) {
        Camera cam{eye,target}; cam.vfov=vfov; cam.lighting=shot;
        s.addCamera(std::to_string(shot),cam);
    };
    camera(1,{6,28,83},{0,10,-38},39);
    camera(2,{-7,3.5f,6},{-9,2.35f,-2},33);
    camera(3,{0,6,-19},{4,8,-32},56);
    camera(4,{0,24,-120},{0,7,0},45);
    camera(5,{20,58,-44},{0,8,-45},50);
    camera(6,{16,1.75f,4},{-4,1.8f,.5f},37);
    camera(7,{-90,100,-240},{0,5,-18},46);
    camera(8,{3,2.4f,28},{0,6,-10},39);
    Camera sampleView=*s.findCamera("2");
    s.addCamera("samples",sampleView);
}

} // namespace polis
