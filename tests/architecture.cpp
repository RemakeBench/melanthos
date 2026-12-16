// Standalone construction check. See docs/evidence/architecture.md.
// Generate a camera cache for the renderer or run a 256-plot memory test.
#include "architecture.hpp"
#include "geom.hpp"

#include <iostream>
#include <stdexcept>

using namespace polis;

namespace {

void require(bool condition,const char* error) {
    if(!condition) throw std::runtime_error(error);
}

void report(const Scene& s) {
    uint64_t effective=0;
    for(auto& row:s.inventory()) {
        std::cout <<row.label<<" "<<row.instances<<" instances "<<row.triangles<<" effective triangles\n";
        effective+=row.triangles;
    }
    std::cout <<s.meshCount()<<" meshes "<<s.tris.size()<<" unique triangles "<<effective
              <<" effective triangles "<<s.instances.size()<<" instances\n";
}

void stress() {
    Scene s;
    arch::Kit kit(s);
    geo::Rng rng(71384);
    for(int i=0;i<256;i++) {
        auto base=translate({float(i%16)*25,0,float(i/16)*24});
        for(int j=0;j<4;j++) {
            float length=rng.range(4.25f,10.5f),depth=rng.range(2.8f,5.3f);
            auto pad=base*translate({(j%2)*12.f,0,(j/2)*10.f});
            kit.roof(pad*translate({0,2.85f,0}),"test.roof",
                     {length,depth,rng.range(.24f,.41f),rng.range(.18f,.45f),
                      j%2==1,PLASTER,-1,-1,rng.next()});
            kit.post(pad*translate({1.65f,0,depth*.5f-.10f}),"test.post",
                     {.height=2.85f,.width=rng.range(.16f,.22f),.seed=rng.next()});
            kit.door(pad*translate({-.9f,0,depth*.5f}),"test.door",
                     {.width=rng.range(.98f,1.48f),.left=rng.unit(),.right=rng.unit(),
                      .single=j%3==0,.seed=rng.next()});
            kit.window(pad*translate({.74f,1.05f,depth*.5f}),"test.shutter",
                       {.width=rng.range(.54f,1.04f),.height=1.15f,
                        .left=rng.unit(),.right=rng.unit(),.single=j%2==0,.seed=rng.next()});
        }
    }
    s.build();
    report(s);
    for(auto t:s.tris) {
        V3 g=normalize(cross(t.e1,t.e2));
        require(length2(g)>.99f,"invalid triangle");
        if(t.smooth==NONE) continue;
        auto n=s.smooth.at(t.smooth);
        require(dot(g,unpackNormal(n.a))>0 && dot(g,unpackNormal(n.b))>0 &&
                dot(g,unpackNormal(n.c))>0,"inverted shading normal");
    }
    require(s.tris.size()<2000000,"kit exceeded triangle allocation");
    require(s.instances.size()<300000,"kit exceeded placement allocation");
    require(s.inventory().size()==4,"inventory did not preserve caller labels");
}

void sample(const char* file) {
    Scene s;
    arch::Kit kit(s);
    Mesh support;
    auto wall=[&](float x0,float x1,float y0,float y1,float front,Mat mat=OCHRE) {
        geo::block(support,{(x0+x1)*.5f,(y0+y1)*.5f,front-.175f},
                   {x1-x0,y1-y0,.35f},mat,.004f);
    };
    geo::block(support,{0,-.10f,0},{140,.20f,140},SOIL,.006f);
    wall(-3,-2.13f,0,2.82f,0);
    wall(-2.13f,-.77f,2.36f,2.82f,0);
    wall(-.77f,.78f,0,2.82f,0);
    wall(.78f,1.70f,0,1.14f,0);
    wall(.78f,1.70f,2.20f,2.82f,0);
    wall(1.70f,3,0,2.82f,0);
    wall(-3,3,0,2.82f,-3.65f);
    for(int sign:{-1,1}) geo::block(support,{sign*2.825f,1.41f,-2},{.35f,2.82f,3.3f},OCHRE,.005f);
    kit.roof(translate({0,2.82f,-2}),"test.gable",
             {.length=6,.depth=4,.pitch=.35f,.overhang=.34f,.gable=OCHRE,.seed=1184});
    kit.door(translate({-1.45f,0,0}),"test.open",
             {.width=1.36f,.height=2.36f,.left=1.5f,.right=.54f,.seed=778});
    kit.window(translate({1.24f,1.14f,0}),"test.shutter",
               {.width=.92f,.height=1.06f,.left=.87f,.right=0,.seed=9151});
    wall(3.60f,5,0,3.12f,-2.05f,PLASTER);
    wall(5,6.2f,2.30f,3.12f,-2.05f,PLASTER);
    wall(6.2f,7.6f,0,3.12f,-2.05f,PLASTER);
    kit.door(translate({5.6f,0,-2.05f}),"test.closed",{.seed=263});
    Mesh lintel;
    geo::block(lintel,{},{.18f,4,.20f},WOOD,.009f,0x9f9385);
    s.place(s.addMesh("test.support",std::move(lintel)),translate({5.6f,2.37f,-.1f})*rotZ(-.5f*PI));
    for(int i=0;i<3;i++)
        kit.post(translate({3.71f+i*1.89f,0,-.1f}),"test.post",
                 {.height=2.28f,.left=i==0?0:.59f,.right=i==2?0:.59f,.seed=612u+i});
    kit.roof(translate({5.6f,2.46f,-1.2f}),"test.lean",
             {.length=4,.depth=2.4f,.pitch=.275f,.overhang=.29f,.lean=true,
              .gable=INHERIT,.back=.09f,.seed=719});
    s.place(s.addMesh("test.support",std::move(support)));
    // An open bay exposes the ridge supports, purlins and cross ties
    // that are hidden inside the smaller, enclosed workshop.
    Mesh beam;
    geo::block(beam,{},{.20f,3.4f,.20f},WOOD,.008f,0xb7a897);
    auto id=s.addMesh("test.support",std::move(beam));
    for(float z:{11.5f,20.5f}) {
        for(int i=-1;i<=1;i++)
            s.place(id,translate({30+i*3.4f,3,z})*rotZ(-.5f*PI));
        for(int j=0;j<=3;j++)
            kit.post(translate({25+j*10.f/3,0,z}),"test.post",
                     {.height=2.9f,.width=.22f,.left=j?.81f:0,.right=j==3?0:.81f,.seed=95u+j});
    }
    kit.roof(translate({30,3.1f,16}),"test.bay",
             {.length=10.2f,.depth=9.2f,.pitch=.31f,.overhang=.39f,.gable=INHERIT,.seed=916});
    auto view=[&](const char* name,V3 eye,V3 target,float vfov) {
        s.addCamera(name,{eye,target,{0,1,0},vfov});
    };
    view("a-face",{2.25f,2.1f,11.6f},{2.25f,1.86f,0},33);
    view("b-oblique",{5.7f,6.3f,5.2f},{-.05f,2.0f,-1.78f},32);
    view("c-eave",{2.13f,2.19f,1.18f},{1.59f,2.876f,.126f},26);
    view("d-course",{3.48f,3.98f,1.1f},{2.75f,3.234f,-.226f},29);
    view("e-door",{-.4f,1.42f,3.22f},{-1.45f,1.18f,-.20f},42);
    view("f-shutter",{2.26f,1.79f,1.89f},{1.24f,1.7f,0},35);
    // The porch has an open back so sky light reaches the reverse of
    // the second door, where its pegs and pivot seats can be inspected.
    view("g-pivot",{5.65f,1.89f,-3.55f},{5.27f,1.89f,-2.38f},29);
    view("h-grip",{-1.99f,1.24f,.34f},{-1.313f,1.21f,-.544f},18);
    view("i-porch",{8.5f,2.5f,4.8f},{5.6f,1.38f,-1},34);
    view("j-brace",{6.25f,1.66f,1.65f},{5.6f,2.07f,-.1f},28);
    view("k-foot",{5.0f,.5f,.78f},{5.6f,.21f,-.1f},27);
    view("l-ridge",{4.54f,4.60f,-.9f},{2.84f,3.63f,-2.0f},31);
    view("m-arm",{6.42f,2.09f,-2.91f},{5.984f,2.11f,-2.35f},14);
    view("n-closed",{5.12f,1.50f,-.24f},{5.60f,1.14f,-2.05f},68);
    view("o-end",{-8.07f,2.57f,-.68f},{-3.01f,2.75f,-2},35);
    view("p-tiles",{8.55f,4.94f,2.29f},{5.6f,2.65f,-1.1f},34);
    view("q-bay",{43.1f,1.41f,18.1f},{35,2.28f,16},42);
    view("r-scarf",{29,2.78f,21.3f},{28.333f,3.17f,20.55f},26);
    view("s-ties",{31,1.64f,18.4f},{28.34f,3.65f,15.8f},51);
    view("t-purlin",{31.2f,3.38f,15.6f},{31.666f,3.84f,13.7f},30);
    s.build(0,1.f/60);
    report(s);
    s.save(file);
}

} // namespace

int main(int argc,char** argv) {
    if(argc==1) stress();
    else sample(argv[1]);
}
