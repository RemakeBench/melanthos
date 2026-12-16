// Standalone construction check. See docs/evidence/architecture.md.
// Generate a camera cache for the renderer or run a 256-plot memory test.
#include "architecture.hpp"
#include "geom.hpp"

#include <algorithm>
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

// Query the assembled, instanced triangles. A contact needs a level
// face on both members at the same height, with opposite winding.
void bearings() {
    struct Contact {
        V3 at;
        float margin,up=-1,down=-1;
    };
    int supports=0,seats=0;
    float low=1,high=1;
    for(unsigned n=0;n<24;n++) {
        Scene s;
        arch::Kit kit(s);
        float width=.155f+.018f*(n%6),height=2.28f+.31f*(n%7);
        float k=width/.18f;
        float left=n&1?.59f:0.f,right=n&2?.80f:0.f;
        kit.post({},"test.post",{height,width,left,right,1201+n});
        s.build();
        std::vector<Contact> tests;
        for(float y:{0.f,.112f,.198f,.218f})
            for(int u:{-1,1}) for(int v:{-1,1}) {
                float radius=y<.15f?.105f:y<.2f?.086f:.050f;
                tests.push_back({V3{u*radius,y,v*radius}*k,.00001f,y==0?0.f:-1.f});
                supports++;
            }
        for(int side:{-1,1}) if(side<0?left>0:right>0)
            for(int z:{-1,1}) {
                tests.push_back({{side*.081f*k,height-.96f*std::max(left,right),z*.042f*k},.06f});
                seats++;
            }
        float lowerArea=0,upperArea=0;
        for(auto& inst:s.instances) {
            auto pose=inverse(inst.inv);
            std::vector<uint32_t> pending{inst.root};
            while(!pending.empty()) {
                auto node=s.blas[pending.back()];
                pending.pop_back();
                if(!node.count) {
                    pending.push_back(node.first);
                    pending.push_back(node.first+1);
                    continue;
                }
                for(uint32_t i=0;i<node.count;i++) {
                    auto& tri=s.tris[node.first+i];
                    V3 a=point(pose,tri.a),b=vector(pose,tri.e1),c=vector(pose,tri.e2);
                    if(fabsf(b.y)>.000001f || fabsf(c.y)>.000001f) continue;
                    float area=cross(b,c).y;
                    if(fabsf(area)<1e-10f) continue;
                    bool up=area*determinant(pose)>0;
                    if(tri.mat==LIMESTONE && up) {
                        float scale=.5f/(k*k);
                        if(fabsf(a.y-.112f*k)<1e-6f) lowerArea+=fabsf(area)*scale;
                        if(fabsf(a.y-.198f*k)<1e-6f) upperArea+=fabsf(area)*scale;
                    }
                    for(auto& p:tests) if(fabsf(a.y-p.at.y)<p.margin) {
                        V3 d=p.at-a;
                        float u=cross(d,c).y/area,v=cross(b,d).y/area;
                        if(u>=-1e-5f && v>=-1e-5f && u+v<=1.00001f)
                            (up?p.up:p.down)=a.y;
                    }
                }
            }
        }
        for(auto& p:tests) {
            if(p.up<0 || p.down<0 || std::abs(p.up-p.down)>.00001f) {
                std::cerr<<"Unpaired bearing in post "<<n<<" at "<<p.at.x<<", "<<p.at.y
                         <<", "<<p.at.z<<" (upper face "<<p.up<<", underside "<<p.down<<")\n";
                throw std::runtime_error("gap under bearing");
            }
        }
        low=std::min(low,lowerArea);
        high=std::min(high,upperArea);
    }
    require(low>.096f && high>.054f,"projecting pad lost too much of its bearing");
    std::cout<<supports<<" foot probes, "<<seats<<" knee probes paired within 10 micrometres\n"
             <<"Smallest flat beds at 180 mm post width: "<<low<<" / "<<high<<" m^2\n";
}

// Test sightlines through an unbacked, closed doorway. Project each
// triangle along the probe direction to a plane through the stiles.
// Coverage includes the entire clear hole with 1 mm sample spacing.
void closedDoor() {
    Scene s;
    arch::Kit kit(s);
    kit.door({},"test.closed",{.depth=.693f,.seed=263});
    s.build();
    constexpr int cols=972,rows=2026;
    std::vector<unsigned char> covered(cols*rows);
    for(V3 slope:{V3{},V3{.33f,.21f,0},V3{-.33f,-.21f,0}}) {
        std::fill(covered.begin(),covered.end(),0);
        for(const auto& inst:s.instances) {
            Affine pose=inverse(inst.inv);
            auto project=[&](V3 local) {
                auto p=point(pose,local);
                auto q=p-slope*(p.z+.609f);
                return q*1000+V3{485.5f,-92.5f,0};
            };
            std::vector<uint32_t> pending{inst.root};
            while(!pending.empty()) {
                auto node=s.blas[pending.back()];
                pending.pop_back();
                if(!node.count) {
                    pending.push_back(node.first);
                    pending.push_back(node.first+1);
                    continue;
                }
                for(uint32_t k=0;k<node.count;k++) {
                    auto& t=s.tris[node.first+k];
                    V3 a=project(t.a),b=project(t.a+t.e1),c=project(t.a+t.e2);
                    V3 lo=minv(a,minv(b,c)),hi=maxv(a,maxv(b,c));
                    V3 ab=b-a,ac=c-a;
                    float area=cross(ab,ac).z;
                    if(std::abs(area)<1e-8f) continue;
                    for(int j=std::max(0,int(lo.y));j<=int(hi.y) && j<rows;j++)
                        for(int i=std::max(0,int(lo.x));i<=int(hi.x) && i<cols;i++) {
                            if(covered[j*cols+i]) continue;
                            V3 d{float(i)-a.x,float(j)-a.y,0};
                            float u=cross(d,ac).z/area,v=cross(ab,d).z/area;
                            if(u>=-1e-5f && v>=-1e-5f && u+v<1.00001f)
                                covered[j*cols+i]=1;
                        }
                }
            }
        }
        auto gaps=std::count(covered.begin(),covered.end(),0);
        std::cout<<"Closed doorway probes "<<slope.x<<" "<<slope.y<<", "<<gaps
                 <<" sightlines open out of "<<covered.size()<<"\n";
        require(!gaps,"sightline through closed door");
    }
}

void stress() {
    bearings();
    closedDoor();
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
    // A stepped wall. The projecting lower bed carries the porch plate.
    // Continue the rear half up to a second eave over the weather joint.
    for(int side=0;side<2;side++) {
        float z=side?-2.393f:-2.05f,y=side?4.14f:3.12f;
        wall(3.60f,5,0,y,z,PLASTER);
        wall(5,6.2f,2.30f,y,z,PLASTER);
        wall(6.2f,7.6f,0,y,z,PLASTER);
    }
    kit.door(translate({5.6f,0,-2.05f}),"test.closed",{.depth=.693f,.seed=263});
    Mesh lintel;
    geo::block(lintel,{},{.18f,4,.20f},WOOD,.009f,0x9f9385);
    s.place(s.addMesh("test.support",std::move(lintel)),translate({5.6f,2.37f,-.1f})*rotZ(-.5f*PI));
    for(int i=0;i<3;i++)
        kit.post(translate({3.71f+i*1.89f,0,-.1f}),"test.post",
                 {.height=2.28f,.left=i==0?0:.59f,.right=i==2?0:.59f,.seed=612u+i});
    kit.roof(translate({5.6f,2.46f,-1.2f}),"test.lean",
             {.length=4,.depth=2.4f,.pitch=.275f,.overhang=.29f,.lean=true,
              .gable=INHERIT,.back=0,.seed=719});
    kit.roof(translate({5.6f,4.14f,-3.593f}),"test.gable",
             {.length=4,.depth=2.4f,.pitch=.358f,.overhang=.23f,.gable=INHERIT,.seed=817});
    Mesh rear;
    geo::block(rear,{},{.24f,4,.20f},WOOD,.012f,0xafa28f);
    s.place(s.addMesh("test.support",std::move(rear)),translate({5.6f,4.02f,-4.693f})*rotZ(-.5f*PI));
    for(int i=0;i<2;i++)
        kit.post(translate({3.73f+i*3.74f,0,-4.693f}),"test.post",
                 {.height=3.90f,.width=.24f,.left=i?.76f:0,.right=i?0:.76f,.seed=318u+i});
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
    view("a-face",{2.25f,2.4f,11.6f},{2.25f,2.10f,0},33);
    view("b-oblique",{5.7f,6.3f,5.2f},{-.05f,2.0f,-1.78f},32);
    view("c-eave",{2.13f,2.19f,1.18f},{1.59f,2.876f,.126f},26);
    view("d-course",{3.48f,3.98f,1.1f},{2.75f,3.234f,-.226f},29);
    view("e-door",{-.4f,1.42f,3.22f},{-1.45f,1.18f,-.20f},42);
    view("f-shutter",{2.26f,1.79f,1.89f},{1.24f,1.7f,0},35);
    // The porch has an open back so sky light reaches the reverse of
    // the second door, where its pegs and pivot seats can be inspected.
    view("g-pivot",{5.65f,1.89f,-3.90f},{5.27f,1.89f,-2.72f},29);
    view("h-grip",{-1.99f,1.24f,.34f},{-1.313f,1.21f,-.544f},18);
    view("i-porch",{9.61f,2.5f,5.3f},{5.6f,2.1f,-1},45);
    view("j-brace",{6.25f,1.66f,1.65f},{5.6f,2.07f,-.1f},28);
    view("k-foot",{4.95f,.43f,.89f},{5.6f,.136f,-.1f},23);
    view("l-ridge",{4.54f,4.60f,-.9f},{2.84f,3.63f,-2.0f},31);
    view("m-arm",{6.42f,2.09f,-3.28f},{6.024f,2.05f,-2.693f},21);
    view("n-closed",{5.22f,1.35f,-.24f},{5.60f,1.14f,-2.05f},68);
    view("o-end",{-8.07f,2.57f,-.68f},{-3.01f,2.75f,-2},35);
    view("p-tiles",{8.55f,4.94f,2.29f},{5.6f,2.65f,-1.1f},34);
    view("q-bay",{44.1f,1.41f,17.4f},{35,2.28f,16},42);
    view("r-scarf",{29,2.78f,21.3f},{28.333f,3.17f,20.55f},26);
    view("s-ties",{38.2f,2.7f,17.8f},{35,3.95f,16.1f},38);
    view("t-purlin",{36.28f,3.18f,18.83f},{35,3.70f,18.30f},42);
    view("u-foot",{36.03f,3.28f,19.87f},{35,3.265f,20.28f},34);
    view("v-ridge",{36.19f,4.07f,16.36f},{35,4.38f,16},35);
    view("w-tenon",{36.23f,3.19f,16.36f},{35,3.46f,16},33);
    view("x-heel",{35.77f,2.91f,21.6f},{35,3.18f,20.48f},31);
    view("y-side",{12.1f,3.28f,-.16f},{7.51f,3.4f,-2.13f},40);
    view("z-seat",{8.72f,2.72f,-1.69f},{7.44f,3.24f,-2.206f},29);
    view("za-apron",{8.41f,3.96f,-1.78f},{7.21f,3.51f,-2.23f},24);
    view("zb-closure",{6.13f,3.92f,-1.32f},{6.78f,3.50f,-2.34f},29);
    view("zc-reverse",{5.60f,1.27f,-5.22f},{5.60f,1.15f,-2.77f},55);
    view("zd-shoe",{5.38f,.28f,-3.27f},{5.15f,.147f,-2.69f},27);
    view("ze-bolt",{4.83f,1.26f,-3.57f},{5.20f,1.01f,-2.78f},27);
    view("zf-sill",{-.73f,.54f,.86f},{-1.47f,.093f,-.128f},28);
    view("zg-plate",{7.9f,2.72f,-1.23f},{7.42f,3.222f,-2.18f},28);
    view("zh-pivot",{1.28f,1.93f,.58f},{1.54f,2.040f,-.03f},21);
    view("zi-shutter",{.56f,1.27f,.46f},{1.034f,1.44f,.109f},48);
    view("zj-knee",{6.06f,1.87f,.34f},{5.7f,1.82f,-.04f},33);
    view("zk-bearing",{7.97f,.245f,.48f},{7.49f,.084f,-.073f},30);
    view("zl-housing",{4.33f,1.58f,.32f},{3.808f,1.813f,-.062f},28);
    view("zm-track",{-1.87f,.334f,1.43f},{-1.52f,.118f,-.08f},34);
    view("zn-fillet",{5.06f,3.91f,-1.93f},{5.51f,3.694f,-2.32f},28);
    s.build(0,1.f/60);
    report(s);
    s.save(file);
}

} // namespace

int main(int argc,char** argv) {
    if(argc==1) stress();
    else sample(argv[1]);
}
