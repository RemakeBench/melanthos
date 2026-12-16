#include "geom.hpp"

#include <array>
#include <cstring>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace polis;
using namespace polis::geo;

int checked=0;
size_t faces=0;

void check(bool ok,const char* what) {
    if (!ok) throw std::runtime_error(what);
}

// A mesh stores position + edge vectors. Weld only within the roundoff
// incurred when reconstructing the two non-anchor corners of a triangle.
double solid(const Mesh& m,const char* name,int euler=2) {
    try {
        check(!m.tris.empty(),"empty output");
        std::vector<V3> vertices;
        auto weld=[&](V3 p) {
            check(std::isfinite(p.x+p.y+p.z),"non-finite vertex");
            for (size_t i=0;i<vertices.size();i++)
                if (length2(vertices[i]-p)<4e-12f) return int(i);
            vertices.push_back(p);
            return int(vertices.size()-1);
        };
        std::set<std::pair<int,int>> edges;
        double volume=0;
        for (const Tri& t:m.tris) {
            V3 n=cross(t.e1,t.e2);
            check(length2(n)>1e-23f,"degenerate face");
            volume+=dot(t.a-m.tris.front().a,n)/6.;
            int a=weld(t.a), b=weld(t.a+t.e1), c=weld(t.a+t.e2);
            check(a!=b && b!=c && c!=a,"collapsed edge");
            check(edges.emplace(a,b).second && edges.emplace(b,c).second &&
                  edges.emplace(c,a).second,"multiply used directed edge");
            if (t.smooth!=NONE) {
                auto g=m.normals.at(t.smooth);
                for (auto w:{g.a,g.b,g.c}) {
                    V3 normal=unpackNormal(w);
                    check(std::abs(length2(normal)-1)<1e-5f,"non-unit normal");
                    check(dot(normal,n)>0,"inverted smooth normal");
                }
            }
        }
        for (auto [a,b]:edges) check(edges.contains({b,a}),"open edge");
        check(int(vertices.size())-int(edges.size()/2)+int(m.tris.size())==euler,
              "wrong topology");
        check(volume>0,"inward winding or zero volume");
        checked++;
        faces+=m.tris.size();
        return volume;
    } catch (const std::exception& e) {
        throw std::runtime_error(std::string(name)+": "+e.what());
    }
}

void solids() {
    Mesh m;
    block(m,{},V3{1,2,3},WOOD,0);
    check(m.tris.size()==12 && std::abs(solid(m,"square")-6)<1e-6,"block volume");
    m={};
    block(m,{},V3{1,2,3},WOOD,.1f);
    double v=solid(m,"chamfer");
    check(m.tris.size()==44 && v<5.99 && v>5.85,"missing chamfer volume");
    for (const auto& t:m.tris) check(dot(t.a,cross(t.e1,t.e2))>0,"inward cut");
    m={};
    block(m,{4,1,5},{.004f,.03f,1.2f},GOLD,.4f);
    solid(m,"clamped small chamfer");
    m={};
    lathe(m,{},{{0,1},{1,1},{1,.87f},{.12f,.87f}},CERAMIC,32);
    double vessel=solid(m,"open mouth");
    double disc=16*std::sin(TAU/32);
    check(std::abs(vessel-disc*(1-.87*.87*.88))<1e-5,"wrong cavity volume");
    m={};
    lathe(m,{},{{0,1},{.8f,1},{.8f,.85f},{0,.85f},{0,1}},BRONZE);
    solid(m,"through hole",0);
    m={};
    lathe(m,{},{{0,1},{.8f,1},{.8f,.85f},{0,.85f}},BRONZE);
    solid(m,"annular base",0);
    m={};
    bool bad=false;
    try { lathe(m,{},{{1,.1f},{0,.1f}},BRONZE); }
    catch (const std::invalid_argument&) { bad=true; }
    check(bad && m.tris.empty(),"accepted reversed lathe");
    m={};
    lathe(m,{},{{0,0},{0,.4f},{.4f,.55f},{.7f,.48f},{.85f,.3f},{1,0}},WOOD);
    solid(m,"poles");
    m={};
    ellipsoid(m,{.2f,1,2},{1,.4f,.12f},LEATHER,19,10);
    check(std::abs(solid(m,"ellipsoid")/(4*PI*.4*.12/3)-1)<.05,"ellipsoid volume");
    m={};
    tube(m,{{{0,0,0},.03f},{{0,.4f,0},.055f},{{.2f,.68f,.1f},.05f},
            {{.4f,.78f,.25f},.03f},{{.75f,1,.31f},0}},BARK);
    solid(m,"tapered sweep");
    m={};
    tube(m,{{{0,0,0},.002f},{{0,.03f,0},.002f},{{.03f,.03f,0},.002f}},ROPE,6);
    solid(m,"tight right angle");
    m={};
    std::vector<Knot> loop;
    for (int i=0;i<32;i++) {
        float a=TAU*i/32;
        loop.push_back({{.6f*cosf(a),.06f*sinf(3*a),.8f*sinf(a)},.04f});
    }
    loop.push_back(loop.front());
    tube(m,loop,ROPE);
    solid(m,"loop",0);
    m={};
    rope(m,{0,2,0},{4,3,0},.012f,.7f,ROPE,12,8);
    solid(m,"asymmetric catenary");
    // The mean of a ring lies on the centreline, including on a slope.
    V3 atMid{};
    for (int i=0;i<8;i++) atMid+=m.tris[(6*8+i)*2].a;
    check(length(atMid/8-V3{2,1.8f,0})<1e-5f,"wrong catenary sag");
    m={};
    rope(m,{1,2,3},{1,6,3},.012f,.2f);
    solid(m,"vertical rope");
}

void oriented() {
    Rng rng(3391);
    for (int i=0;i<64;i++) {
        V3 a{rng.range(-4,4),rng.range(-4,4),rng.range(-4,4)};
        Affine f=translate(a)*rotY(rng.range(-PI,PI))*rotX(rng.range(-PI,PI))*rotZ(.67f);
        V3 axis=i==0 ? V3{0,1,0} : (i==1 ? V3{0,0,-1} : f.y);
        V3 b=a+axis*2;
        Mesh m;
        beam(m,a,b,.12f,.18f,WOOD);
        double volume=solid(m,"oriented beam");
        check(std::abs(volume-.12*.18*2)<.001,"beam dimensions");
        m={};
        post(m,a,b,i%3==0 ? 0 : .12f,i%3==1 ? 0 : .07f,WOOD,11);
        solid(m,"oriented post");
        m={};
        post(m,a,b,.07f,.07f,WOOD,11,0);
        check(std::abs(solid(m,"post volume")-11*.07*.07*std::sin(TAU/11))<1e-5,"post dimensions");
        m={};
        ashlar(m,a,{1.26f,.34f,.65f},LIMESTONE,rng.next());
        solid(m,"ashlar");
        m={};
        slab(m,a,a+f.x*3,a+f.x*2.7f+f.z,a+f.z,.09f,TERRACOTTA);
        solid(m,"trapezoid");
        for (const auto& t:m.tris) for (V3 p:{t.a,t.a+t.e1,t.a+t.e2}) {
            float h=dot(p-a,f.y);
            check(h>=-1e-5 && h<=.09001f,"slab thickness or direction");
        }
        std::vector<V3> grid;
        for (int j=0;j<5;j++) for (int k=0;k<7;k++)
            grid.push_back(point(f,{k*.2f,.05f*sinf(.7f*k+j),j*.2f}));
        m={};
        sheet(m,7,5,grid,.008f,FABRIC);
        solid(m,"curved sheet");
    }
}

void copies() {
    Rng a(13),b(13);
    for (int i=0;i<10000;i++) {
        check(a.next()==b.next(),"unstable seed");
        check(a.unit()<1 && b.index(7)<7,"random range");
    }
    Mesh part,group;
    ellipsoid(part,{},V3{.4f,.28f,.2f},WOOD,16,8,0xfd6040);
    Affine f=rotZ(.73f)*scale({-1.2f,1.6f,.8f});
    f.x+=f.z*.37f;
    append(group,part,f,BRONZE,0xbaccff);
    double initial=solid(part,"source");
    check(std::abs(solid(group,"mirrored shear")+determinant(f)*initial)<1e-5,
          "mirror determinant");
    for (const auto& t:group.tris) {
        check(t.mat==BRONZE && t.tint==tint(untint(0xfd6040)*untint(0xbaccff)),"copy finish");
        V3 n=normal(inverse(f),point(inverse(f),t.a)/V3{.4f*.4f,.28f*.28f,.2f*.2f});
        check(dot(n,unpackNormal(group.normals.at(t.smooth).a))>.99999f,"normal transform");
    }
    group={};
    std::array<Copy,2> items{{{}, {translate({2,0,0}),WOOD,0xcceeff}}};
    batch(group,part,items);
    check(group.tris.size()==2*part.tris.size(),"batch size");
    Scene s;
    MeshId id=instances(s,"copies",std::move(group),items,translate({0,2,0}));
    s.place(id,translate({0,4,0}));
    s.build();
    check(s.meshCount()==1 && s.instances.size()==3 && s.tris.size()==2*part.tris.size() &&
          s.inventory().front().triangles==6*part.tris.size(),"mesh reuse");
    Mesh first,second;
    ashlar(first,{},V3(1),LIMESTONE,178);
    ashlar(second,{},V3(1),LIMESTONE,178);
    check(first.tris.size()==second.tris.size() &&
          std::memcmp(first.tris.data(),second.tris.data(),first.tris.size()*sizeof(Tri))==0,
          "unstable dressing");
}

} // namespace

int main() {
    try {
        solids();
        oriented();
        copies();
        std::cout<<"Geometry ok: "<<checked<<" closed meshes, "<<faces
                 <<" triangles, normals, winding, volume, seed and BLAS reuse\n";
    } catch (const std::exception& e) {
        std::cerr<<"Geometry failed: "<<e.what()<<" after "<<checked<<" solids\n";
        return 1;
    }
}
