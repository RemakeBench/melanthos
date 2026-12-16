// The muleteer waits on the level ground between flights.  +Z points to
// the nose, +X to the handler's side.  All the animal surfaces, including
// the feet, come from sections drawn here in metres.
#include "world.hpp"
#include "geom.hpp"
#include "cameras.hpp"
#include "terrain.hpp"
#include "props.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace polis {
namespace {
using geo::Rng;
using Label=std::string_view;
using Points=std::vector<V3>;
using Knots=std::vector<geo::Knot>;
using Cycle=std::vector<Affine>;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr uint32_t rootSeed=0xa562b915;
constexpr Label ass="animals.donkey", tack="animals.halter", line="animals.lead",
        yoke="animals.packsaddle", pannier="animals.pannier", caprine="animals.goat",
        gull="animals.gull";

float sq(float x) {return x*x;}
float ease(float low,float high,float x) {
    x=saturate((x-low)/(high-low)); return x*x*(3-2*x);
}
float bump(float x,float w){return sq(std::max(0.f,1-sq(x/w)));}
Tint fade(Tint c,float f){return tint(untint(c)*f);}
Tint blend(Tint a,Tint b,float f){return tint(mix(untint(a),untint(b),saturate(f)));}
Affine about(V3 p,const Affine& r){return translate(p)*r*translate(-p);}
V3 cubic(V3 a,V3 b,V3 c,V3 d,float t) {
    return b+(c-a+((a*2-b*5+c*4-d)+(b*3-c*3+d-a)*t)*t)*(.5f*t);
}
Points spline(const Points& path,int n) {
    Points r;
    for(size_t i=1;i<path.size();i++){
        auto a=path[i-1],b=path[i];
        for(int j=0;j<n;j++)
            r.push_back(cubic(i==1?a*2-b:path[i-2],a,b,i+1==path.size()?b*2-a:path[i+1],j/float(n)));
    }
    r.push_back(path.back());
    return r;
}
void cord(Mesh& m,const Points& p,float radius,Mat mat,Tint t=WHITE,int n=4,int edges=7){
    Knots k;
    for(auto a:spline(p,n)) k.push_back({a,radius});
    geo::tube(m,k,mat,edges,t);
}
void loop(Mesh& m,V3 c,V3 u,V3 v,float radius,Mat mat,Tint t=WHITE,int count=24) {
    Knots p;
    for(int i=0;i<count;i++){
        float a=TAU*i/count;
        p.push_back({c+u*cosf(a)+v*sinf(a),radius});
    }
    p.push_back(p[0]);
    geo::tube(m,p,mat,8,t);
}
// Closed circular grids. Sections advance along the spine, up a leg
// or down a feather shaft. Both tangents come from the shaped surface.
template<typename Position,typename Paint>
void loft(Mesh& out,int n,int sections,Position pos,Paint paint,Mat mat,bool caps=true){
    Points p((sections+1)*n),normal(p.size());
    for(int j=0;j<=sections;j++)for(int i=0;i<n;i++)
        p[n*j+i]=pos(TAU*i/n,j/float(sections));
    for(int j=0;j<=sections;j++)for(int i=0;i<n;i++){
        V3 x=p[n*j+(i+1)%n]-p[n*j+(i+n-1)%n];
        V3 z=p[n*std::min(j+1,sections)+i]-p[n*std::max(0,j-1)+i];
        normal[n*j+i]=normalize(cross(x,z));
    }
    for(int j=0;j<sections;j++)for(int i=0;i<n;i++) {
        int a=j*n+i,b=j*n+(i+1)%n,c=b+n,d=a+n;
        Tint t=paint((p[a]+p[b]+p[c]+p[d])*.25f,(i+.5f)*TAU/n,(j+.5f)/sections);
        out.smooth(p[a],p[b],p[c],normal[a],normal[b],normal[c],mat,t);
        out.smooth(p[c],p[d],p[a],normal[c],normal[d],normal[a],mat,t);
    }
    if(caps)for(int k:{0,n*sections}){
        V3 c{};
        for(int i=0;i<n;i++)c+=p[k+i]/float(n);
        for(int i=0;i<n;i++){
            V3 a=p[k+i],b=p[k+(i+1)%n];
            out.tri(c,k?a:b,k?b:a,mat,paint(a,TAU*i/n,k?1.f:0.f));
        }
    }
}
auto solid(Tint t){return [=](V3,float,float){return t;};}
struct PathPose {
    World& w;
    Affine f;
    MeshId mesh(Label name,Mesh m){return w.s.addMesh(name,std::move(m));}
    void place(Label label,Mesh m,const Affine& tr={},Tint colour=WHITE){
        w.s.place(mesh(label,std::move(m)),f*tr,INHERIT,colour);
    }
    template<typename Fn> void moving(MeshId id,Fn fn,int n,float hz,float phase,Tint colour=WHITE,
                                      const Motion& motion={}){
        Cycle keys;
        for(int i=0;i<n;i++)keys.push_back(fn(TAU*i/n));
        w.s.animate(w.s.place(id,f,INHERIT,colour,motion),keys,hz,phase);
    }
    void cam(std::string name,V3 eye,V3 aim,float fov,int light=1) {
        w.view("animals-"+name,point(f,eye),point(f,aim),fov,light);
    }
};

// Skin must run continuously across the hip, stifle, barrel and scapula.
// Blend a family of shaped transverse sections in a narrow band at those
// joins. One vertex per mixed cell, positioned by the skin crossings.
float join(float a,float b,float roll){
    return std::min(a,b)-.25f*roll*sq(saturate(1-fabsf(a-b)/roll));
}
template<class Field,class Paint>
void hide(Mesh& out,V3 lo,V3 hi,float pitch,Field field,Paint pigment,Mat mat=FUR) {
    int nx=int(ceilf((hi.x-lo.x)/pitch))+1,ny=int(ceilf((hi.y-lo.y)/pitch))+1;
    int nz=int(ceilf((hi.z-lo.z)/pitch))+1;
    int sy=nx,sz=nx*ny;
    std::vector<float> d(nx*ny*nz);
    std::vector<int> ind(d.size(),-1);
    Points p,n;
    auto pt=[&](int i,int j,int k){return lo+pitch*V3{float(i),float(j),float(k)};};
    for(int k=0;k<nz;k++)for(int j=0;j<ny;j++)for(int i=0;i<nx;i++)
        d[i+sy*j+sz*k]=field(pt(i,j,k));
    int corners[]={0,1,sy,sy+1,sz,sz+1,sz+sy,sz+sy+1};
    int edges[]={1,sy,sz};
    for(int k=0;k<nz-1;k++)for(int j=0;j<ny-1;j++)for(int i=0;i<nx-1;i++) {
        int u=i+sy*j+sz*k,mask=0;
        for(int v=0;v<8;v++) if(d[u+corners[v]]<0)mask|=1<<v;
        if(!mask||mask==255)continue;
        V3 a{},g{};
        int count=0;
        for(int v=0;v<8;v++)for(int t=0;t<3;t++)if(!(v&(1<<t))){
            int q=u+corners[v];
            float v0=d[q],v1=d[q+edges[t]];
            g[t]+=v1-v0;
            if((v0<0)==(v1<0))continue;
            V3 offset{float(v&1),float((v>>1)&1),float(v>>2)};
            offset[t]=v0/(v0-v1);
            a+=offset;
            ++count;
        }
        V3 h=pt(i,j,k)+pitch*a/float(count);
        ind[u]=int(p.size());p.push_back(h);n.push_back(normalize(g));
        for(int t=0;t<3;t++)if((d[u]<0)!=(d[u+edges[t]]<0)){
            int l=edges[(t+1)%3],r=edges[(t+2)%3];
            if(u-l-r<0) continue;
            int x=ind[u],y=ind[u-l],z=ind[u-l-r],v=ind[u-r];
            if(y<0||z<0||v<0)continue;
            if(d[u]>0)std::swap(y,v);
            auto col=pigment((p[x]+p[y]+p[z]+p[v])*.25f);
            out.smooth(p[x],p[y],p[z],n[x],n[y],n[z],mat,col);
            out.smooth(p[z],p[v],p[x],n[z],n[v],n[x],mat,col);
        }
    }
}

// Comb a pair of tapered ridges through the coat. The tilt follows
// the hip, the hanging hair of the flank and the short nap on the poll.
template<class Direction>
void hair(Mesh& m,Rng& rng,float density,float size,Direction comb){
    size_t end=m.tris.size();
    for(size_t i=0;i<end;i++) {
        auto tri=m.tris[i];
        auto nn=cross(tri.e1,tri.e2);
        float area=.5f*length(nn);
        if(area<.00000001f)continue;
        auto n=normalize(nn);
        for(float q=area*density;q>0;q-=1){
            if(!rng.chance(q))continue;
            float s=rng.unit(),t=rng.unit();
            if(s+t>1){s=1-s;t=1-t;}
            auto a=tri.a+tri.e1*s+tri.e2*t;
            auto flow=comb(a);
            float len=length(flow)*size*rng.range(.48f,1.24f);
            if(len<.001f)continue;
            V3 edge=normalize(cross(n,flow));
            V3 dir=normalize(cross(edge,n)+edge*rng.range(-.23f,.23f));
            V3 w=edge*std::min(.0026f,len*rng.range(.075f,.127f));
            V3 p=a-w-n*.0005f,r=a+w-n*.0005f;
            V3 b=a+(dir*.36f+n*rng.range(.102f,.18f))*len;
            V3 c=a+(dir+n*rng.range(.07f,.26f))*len;
            auto light=fade(tri.tint,rng.range(.82f,1.3f));
            m.smooth(p,c,b,n-edge*.31f,n,n,tri.mat,light);
            m.smooth(b,c,r,n,n,n+edge*.31f,tri.mat,fade(light,.83f));
            m.tri(p,r,c,tri.mat,tri.tint);
            m.tri(p,b,r,tri.mat,light);
        }
    }
}
struct Section {
    float station;
    V3 shape; // centre, width, depth
};
template<size_t N> V3 read(const Section (&r)[N],float v){
    if(v<=r[0].station)return r[0].shape;
    for(size_t i=1;i<N;i++) if(v<=r[i].station){
        auto u=r[i-1],w=r[i];
        return cubic(i>1?r[i-2].shape:u.shape,u.shape,w.shape,i+1<N?r[i+1].shape:w.shape,
                     (v-u.station)/(w.station-u.station));
    }
    return r[N-1].shape;
}
float oval(float x,float y,float a,float b) {
    return (sqrtf(sq(x/a)+sq(y/b))-1)*std::min(a,b);
}
// Transverse croup, lumbar hollow, barrel, withers, brisket.
constexpr Section barrel[]={
    {-.735f,{.910f,.015f,.025f}}, {-.714f,{.929f,.100f,.114f}},
    {-.665f,{.940f,.164f,.190f}}, {-.585f,{.953f,.202f,.239f}},
    {-.485f,{.964f,.225f,.261f}}, {-.379f,{.965f,.213f,.242f}},
    {-.270f,{.957f,.211f,.228f}}, {-.149f,{.921f,.236f,.251f}},
    {0,{.902f,.254f,.275f}}, {.138f,{.911f,.247f,.284f}},
    {.262f,{.936f,.219f,.287f}}, {.375f,{.944f,.202f,.288f}},
    {.474f,{.944f,.184f,.250f}}, {.583f,{.948f,.106f,.150f}},
    {.618f,{.970f,.029f,.038f}}
};
constexpr Section rear[]={
    {.025f,{-.486f,.017f,.016f}}, {.064f,{-.487f,.036f,.039f}},
    {.104f,{-.516f,.032f,.032f}}, {.152f,{-.544f,.042f,.045f}},
    {.194f,{-.545f,.032f,.036f}}, {.331f,{-.544f,.030f,.031f}},
    {.418f,{-.547f,.036f,.047f}}, {.465f,{-.545f,.044f,.065f}},
    {.526f,{-.499f,.046f,.066f}}, {.588f,{-.454f,.062f,.081f}},
    {.687f,{-.411f,.092f,.128f}}, {.753f,{-.407f,.109f,.178f}},
    {.874f,{-.476f,.126f,.187f}}, {.986f,{-.475f,.131f,.165f}},
    {1.109f,{-.487f,.106f,.125f}}, {1.17f,{-.484f,.043f,.071f}}
};
constexpr Section fore[]={
    {.027f,{.411f,.018f,.017f}}, {.065f,{.410f,.037f,.039f}},
    {.105f,{.388f,.031f,.031f}}, {.158f,{.367f,.042f,.043f}},
    {.198f,{.374f,.029f,.034f}}, {.315f,{.378f,.026f,.034f}},
    {.387f,{.382f,.033f,.044f}}, {.438f,{.391f,.040f,.052f}},
    {.478f,{.383f,.036f,.044f}}, {.560f,{.367f,.053f,.058f}},
    {.632f,{.353f,.065f,.081f}}, {.693f,{.354f,.062f,.100f}},
    {.755f,{.403f,.080f,.112f}}, {.849f,{.432f,.097f,.145f}},
    {.935f,{.418f,.102f,.139f}}, {1.042f,{.369f,.081f,.104f}},
    {1.163f,{.317f,.036f,.048f}}
};
float stance(bool front,float side) {return side*(front?.080f:-.093f);}
float axle(bool front,float side){return side*(front?.118f:.128f);}
float neckField(V3 p);
float torso(V3 p,bool goat){
    float x=fabsf(p.x),y=p.y,z=p.z;
    V3 s=read(barrel,z);
    float u=(y-s.x)/s.z;
    float w=s.y*(1-.095f*u+.008f*cosf(36*z+2*u)*bump(z,.36f));
    float body=oval(x,y-s.x,std::max(.01f,w),s.z);
    body=std::max(body,std::max(-.736f-z,z-.619f));
    for(bool front:{false,true}){
        auto t=front?read(fore,y):read(rear,y);
        float k=signNZ(p.x),h=ease(.51f,1.14f,y);
        float dx=x-fabsf(axle(front,k))*(1-.34f*h);
        float dz=z-t.x-stance(front,k)*ease(.885f,.106f,y);
        float mass=1-(goat?.152f:0.f)*ease(.82f,.34f,y);
        float tendon=1-.083f*ease(.51f,.26f,y)*bump(dz-.013f,.012f);
        float a=oval(dx,dz,t.y*mass*tendon,t.z*mass);
        a=std::max(a,std::max(.026f-y,y-(front?1.161f:1.169f)));
        body=join(body,a,.049f);
    }
    return goat?body:join(body,neckField(p),.079f);
}
Tint pelt(V3 p,bool goat){
    float x=fabsf(p.x),z=p.z,y=p.y,cloud=.49f*sinf(31*x+19*y-7*z)+.51f*sinf(10*y+21*z);
    float light=ease(.825f,.68f,y+.025f*cloud)*ease(.49f,.26f,fabsf(z));
    float legs=ease(.61f,.25f,y);
    Tint base=goat?blend(0xf6e3b7,0x8c623a,ease(.11f,.01f,y-.94f+.073f*cloud-.32f*z)):
                   blend(0x746056,0x413a35,ease(.7f,1.18f,y+.061f*cloud));
    base=blend(base,goat?0xffe7b9:0xefe1d5,light);
    base=blend(base,goat?0x442d22:0x272324,legs*.88f);
    if(!goat){
        float stripe=std::max(bump(x,.034f),bump(z-.265f+.06f*x,.045f));
        base=blend(base,0x211819,stripe*ease(.908f,1.12f,y));
    }
    return fade(base,1+.08f*cloud);
}
Mesh body(bool goat) {
    Rng rng(rootSeed+goat);
    Mesh m;
    hide(m,{-.32f,-.008f,-.81f},{.32f,goat?1.31f:1.47f,goat?.701f:1.01f},goat?.0127f:.0105f,
         [&](V3 p){return torso(p,goat);},[&](V3 p){return pelt(p,goat);});
    hair(m,rng,goat?5900:7900,goat?.056f:.016f,[](V3 p) {
        return V3{.02f,-mix(.2f,.85f,ease(.13f,.58f,p.y)),-.54f*ease(.44f,.83f,p.y)};
    });
    return m;
}

// The foot beds a few millimetres into the dust. Flat bearing rim,
// forward flare, narrower heel bulbs, banded horn and uneven coronet.
Mesh hoof(bool goat) {
    Mesh m;
    constexpr Section wall[]={{-.007f,{.010f,.049f,.063f}},{-.002f,{.011f,.052f,.064f}},
        {.009f,{.009f,.051f,.063f}},{.044f,{-.003f,.046f,.054f}},
        {.063f,{-.009f,.042f,.048f}},{.068f,{-.010f,.040f,.045f}},
        {.075f,{-.011f,.041f,.045f}},{.081f,{-.011f,.035f,.036f}}};
    for(int j=0;j<(goat?2:1);j++){
        loft(m,32,13,[&](float a,float t) {
            float y=mix(-.007f,.081f,t),c=cosf(a),s=-sinf(a);
            auto h=read(wall,y);
            float x=h.y*c*(1+.13f*s+.016f*cosf(29*a));
            if(goat)x=x*.422f+(j?1:-1)*(.020f+.007f*s);
            return V3{x,y+t*(.009f*s+.0023f*cosf(3*a)),h.x+s*h.z};
        },[](V3,float a,float t){
            return fade(blend(0x9c836a,0x524746,ease(.17f,.84f,t)),.93f+.085f*sinf(17*a)+.064f*sinf(t*25));
        },LEATHER);
    }
    Rng rng(rootSeed+22);
    for(int i=0;i<76;i++){
        float a=i*TAU/76;
        float x=.039f*cosf(a),s=sinf(a);
        V3 p{x,.089f+.011f*s,.033f*s-.012f};
        geo::tube(m,{{p*.88f,.0014f},{p,.0028f},{p+V3{x*.14f,rng.range(-.037f,-.017f),s*.014f},0}},
                  FUR,4,fade(0x4a392e,rng.range(.63f,1.2f)));
    }
    return m;
}

constexpr Section neck[]={
    {-.056f,{0,.092f,.125f}},{.015f,{-.012f,.157f,.188f}},
    {.095f,{-.003f,.173f,.214f}},{.225f,{.007f,.147f,.201f}},
    {.312f,{.027f,.130f,.173f}},{.435f,{.033f,.100f,.129f}},
    {.498f,{.028f,.086f,.103f}},{.551f,{.011f,.057f,.054f}}
};
constexpr V3 shoulder{0,1.016f,.397f}, poll{0,1.302f,.891f};
const Affine headFrame=translate(poll)*rotX(.9f);
const Affine nape=translate(shoulder)*rotX(-.52f);
float neckField(V3 v){
    if(v.y<.72f||v.z<.20f)return 1;
    auto p=point(inverse(nape),v);
    auto s=read(neck,p.z);
    float h=(p.y-s.x)/s.z;
    float w=s.y*clamp(1-.22f*h,.56f,1.14f);
    return std::max(oval(p.x,p.y-s.x,w,s.z),std::max(-.052f-p.z,p.z-.55f));
}
Mesh mane(bool goat) {
    Rng rng(rootSeed+30);
    Mesh m;
    if(goat)loft(m,54,46,[=](float a,float t){
        float z=mix(-.056f,.551f,t);
        auto p=read(neck,z);
        float k=goat?.831f:1;
        float y=p.x+p.z*sinf(a)*k;
        return V3{p.y*cosf(a)*k*(1-.22f*sinf(a)+.04f*cosf(7*a-z*4)),y,z};
    },[=](V3 p,float,float){
        auto c=goat?0x965d32u:0x524945u;
        return blend(c,goat?0xfcebb6:0xc4b195,ease(-.071f,-.139f,p.y));
    },FUR);
    hair(m,rng,8500,goat?.039f:.014f,[](V3){return V3{0,-.96f,-.35f};});
    if(!goat)for(int j=0;j<455;j++){
        float z=rng.range(.137f,.534f),h=read(neck,z).x+read(neck,z).z;
        V3 a{rng.range(-.031f,.031f),h-.031f,z};
        float l=rng.range(.043f,.079f)*(.91f+.08f*cosf(59*z));
        auto b=a+V3{.23f*a.x,.034f,-.012f};
        auto c=b+V3{a.x*.27f,.55f*l,-.015f};
        auto d=c+V3{a.x*.17f,.35f*l,rng.range(-.026f,.007f)};
        geo::tube(m,{{a,.0038f},{b,.0049f},{c,.0032f},{d,0}},
                  FUR,5,fade(0x201919,rng.range(.58f,1.19f)));
    }
    return m;
}
constexpr Section cranium[]={
    {-.137f,{-.006f,.018f,.035f}},{-.118f,{-.011f,.068f,.079f}},
    {-.071f,{-.010f,.098f,.121f}},{-.019f,{-.010f,.112f,.130f}},
    {.032f,{-.018f,.113f,.130f}},{.080f,{-.024f,.101f,.122f}},
    {.135f,{-.022f,.089f,.106f}},{.204f,{-.009f,.075f,.086f}},
    {.265f,{-.004f,.068f,.078f}},{.314f,{-.003f,.070f,.073f}},
    {.369f,{-.009f,.084f,.079f}},{.405f,{-.015f,.078f,.074f}},
    {.434f,{-.008f,.062f,.050f}},{.449f,{-.005f,.045f,.035f}},
    {.457f,{-.004f,.016f,.011f}}
};
constexpr V3 eye{.103f,.042f,.039f};
constexpr V3 nostril{.071f,.028f,.389f};
float faceField(V3 p,bool goat){
    auto a=read(cranium,p.z);
    p.x=fabsf(p.x);
    float x=p.x,y=p.y,z=p.z;
    float brow=.010f*bump(y-.061f,.031f)*bump(z-.014f,.073f);
    float hollow=.016f*bump(y-.046f,.024f)*bump(z-.042f,.041f);
    float cheek=(goat?.003f:.011f)*bump(y-.019f+.3f*(z-.08f),.021f)*bump(z-.125f,.086f);
    float groove=.008f*bump(y+.019f,.013f)*ease(.34f,.38f,z);
    float jaw=.012f*bump(y+.065f,.045f)*bump(z,.103f);
    float flare=.008f*bump(y-.038f,.040f)*bump(z-.387f,.048f);
    float w=a.y+brow-hollow+cheek+flare+jaw-groove;
    float d=oval(x,y-a.x,w,a.z);
    d=std::max(d,std::max(-.137f-z,z-.457f));
    auto h=p-nostril;
    float k=sq(h.y/.017f)+sq(h.z/.024f)+sq(h.x/.022f);
    d=std::max(d,.017f*(1-sqrtf(k)));
    if(goat){
        d-=.012f*bump(y-.082f,.043f)*bump(z-.145f,.139f);
        d-=.017f*bump(y+.081f,.074f)*bump(z-.159f,.149f);
        d+=.007f*bump(y+.031f,.10f)*bump(z-.364f,.078f);
    }
    return d;
}
Mesh face(bool goat) {
    Mesh m;
    Rng rng(rootSeed+44);
    hide(m,{-.16f,-.179f,-.159f},{.16f,.150f,.479f},.0049f,
        [=](V3 p){return faceField(p,goat);},
        [=](V3 p){
            p.x=fabsf(p.x);
            float a=ease(.080f,.020f,length(p-eye));
            float b=ease(.266f,.356f,p.z-.018f*sinf(p.x*47));
            Tint base=goat?0x90582a:0x4f423a;
            if(goat)base=blend(base,0xf6ddbb,ease(.061f,.034f,p.x)*ease(.012f,.06f,p.y));
            return blend(blend(base,0xba9578,a),goat?0x32211d:0xd8c7ae,b);
        });
    hair(m,rng,24000,goat?.011f:.008f,[](V3 p){
        return V3{0,-.52f,-.71f}*ease(.384f,.24f,p.z);
    });
    for(float s:{-1.f,1.f}){
        // Almond eyelids, dark orbital rim and the horizontal pupil
        // of a grazing animal. Eye axis cants forward from the cheek.
        V3 e=eye*V3{s,1,1};
        V3 u=normalize(V3{s,.22f,.21f}),v=normalize(cross(u,Y)),w=cross(v,u);
        Mesh iris;
        geo::ellipsoid(iris,{}, {.015f,.015f,.024f},CERAMIC,24,12,0x0c0806);
        geo::ellipsoid(iris,{.011f,0,0},{.0047f,.0109f,.0128f},CERAMIC,22,10,goat?0x56391a:0x0d0a06);
        geo::ellipsoid(iris,{.014f,0,0},{.0021f,.005f,.0115f},CERAMIC,20,10,0x040305);
        geo::append(m,iris,{u,w,v,e});
        for(float top:{-1.f,1.f}){
            Knots lid;
            for(int i=0;i<=22;i++){
                float t=i/11.f-1;
                auto center=e+v*(.028f*t)+w*(.014f*top*(1-sq(t))-.002f*t)+u*(.008f-.014f*sq(t));
                lid.push_back({center,.003f+.0026f*(1-sq(t))});
                if(top>0 && i%2)geo::tube(m,{{center,.0015f},{center+u*.007f,.0009f},
                    {center+u*.012f+w*.005f-v*.005f,0}},HAIR,4);
            }
            geo::tube(m,lid,FUR,8,0x34221b);
        }
        V3 h=nostril*V3{s,1,1};
        V3 axis=normalize(V3{s,.53f,.22f}),along=normalize(cross(axis,Z));
        auto hole=h-axis*.013f;
        Mesh inside;
        geo::ellipsoid(inside,{}, {.020f,.027f,.004f},FUR,18,9,0x1e1313);
        geo::append(m,inside,{along,cross(axis,along),axis,hole});
        Knots rim;
        for(int j=0;j<32;j++){
            float a=TAU*j/32;
            auto p=h-axis*(.0029f-.0019f*cosf(a))+
                along*(.018f*cosf(a)-.0041f*sinf(2*a))+cross(axis,along)*(.024f*sinf(a));
            rim.push_back({p,.0054f+.0028f*cosf(a)});
        }
        rim.push_back(rim.front());
        geo::tube(m,rim,FUR,8,goat?0x392823:0x876958);
        cord(m,{{s*.063f,-.036f,.331f},{s*.074f,-.033f,.379f},{s*.066f,-.028f,.411f},
             {s*.049f,-.024f,.441f},{s*.022f,-.022f,.451f},{0,-.022f,.452f}},
             .0034f,HAIR,0xdbcac0);
        for(int i=0;i<24;i++){
            float a=rng.range(-.19f,.6f);
            V3 root{s*rng.range(.024f,.05f),rng.range(-.029f,.014f),.422f};
            auto mid=root+V3{s*.021f,a*.005f,.011f};
            geo::tube(m,{{root,.0008f},{mid,.0006f},{mid+V3{s*.018f,a*.021f,.013f},0}},FUR,4,0x715853);
        }
    }
    return m;
}

// Folded pinnae. The long free margin is rolled over a trough which
// catches the light when an ear swivels to face a sound.
Mesh ear(bool goat){
    Mesh m;
    constexpr Section cut[]={{0,{0,.020f,.018f}},{.14f,{.006f,.030f,.019f}},
        {.32f,{.012f,.043f,.020f}},{.63f,{.005f,.050f,.017f}},
        {.81f,{.009f,.039f,.013f}},{.941f,{.018f,.023f,.009f}},{1,{.024f,.003f,.004f}}};
    loft(m,32,28,[=](float a,float t){
        auto p=read(cut,t);
        float x=cosf(a),z=-sinf(a);
        float cup=sinf(PI*t)*ease(.04f,.27f,t);
        return V3{p.y*x,t*(goat?.184f:.289f),
            p.x+p.z*z+cup*(.023f*x*x-.018f*ease(-1,1,z))};
    },[=](V3,float a,float t){
        auto base=goat?0x8a532c:0x534437;
        auto inside=blend(0x835453,0xf3d9b9,ease(.37f,.87f,fabsf(cosf(a))));
        return blend(sinf(a)<0?inside:base,0x201819,ease(.76f,.95f,t));
    },FUR);
    Rng rng(rootSeed+56);
    hair(m,rng,28000,.012f,[](V3 p){return V3{-.44f*signNZ(p.x),.84f,.22f};});
    return m;
}
Mesh tail(bool goat){
    Rng rng(rootSeed+61);
    Mesh m;
    Points base={{0,0,0},{0,-.056f,-.086f},{-.006f,-.218f,-.119f},{.012f,-.385f,-.122f},
            {.028f,-.601f,-.116f},{.039f,-.77f,-.132f}};
    if(goat)base={{0,0,0},{0,.035f,-.072f},{0,.136f,-.128f},{0,.204f,-.157f}};
    Knots stem;
    for(auto p:spline(base,5))
        stem.push_back({p,goat?.047f-.16f*p.y:.035f-.026f*ease(0,-.65f,p.y)});
    geo::tube(m,stem,FUR,14,goat?0x986036:0x483932);
    for(int i=0;i<165;i++){
        float angle=rng.range(0,TAU);
        V3 side=V3{cosf(angle),0,sinf(angle)}*rng.range(.32f,1);
        auto p=base[goat?1:3]+side*.021f;
        auto r=base[goat?2:4]+side*(goat?.049f:.037f);
        auto q=base.back()+side*rng.range(.015f,.044f)+Y*rng.range(-.046f,.024f);
        geo::tube(m,{{p,.0026f},{mix(p,r,.49f)+side*.01f,.005f},
            {r,.0055f},{mix(q,r,.43f),.004f},{q,0}},FUR,5,
            fade(goat?0xffe8c1:0x261f1d,rng.range(.52f,1.4f)));
    }
    return m;
}

// Flat leather, a turned edge and a line of uneven flax stitches.
// "Across" is the webbing direction projected normal to the strap.
void strap(Mesh& m,const Points& control,V3 across,float width,float thick,Tint colour,bool sew=false) {
    auto p=spline(control,5);
    std::array<Knots,2> edges;
    Points grid;
    float lengthRun=0;
    for(size_t i=0;i<p.size();i++){
        V3 tangent=normalize(p[std::min(i+1,p.size()-1)]-p[i?i-1:i]);
        V3 n=normalize(cross(across,tangent)),axis=cross(tangent,n);
        for(float v:{-.5f,-.4f,.4f,.5f})
            grid.push_back(p[i]+axis*(v*width)+n*(thick*(fabsf(v)>.45f?.29f:.52f)));
        for(int k=0;k<2;k++){
            auto edge=p[i]+axis*((k-.5f)*width);
            edges[k].push_back({edge,thick*.45f});
            if(sew){
                for(float side:{-1.f,1.f}){
                    V3 h=p[i]+axis*((k-.5f)*.72f*width)+n*(thick*.51f*side);
                    if(i>0 && i+1<p.size() && lengthRun>.007f)
                        geo::tube(m,{{h-tangent*.003f,.00086f},{h+tangent*.003f,.00086f}},ROPE,5,0xb1a695);
                }
            }
        }
        if(lengthRun>.007f)lengthRun=0;
        if(i+1<p.size())lengthRun+=length(p[i+1]-p[i]);
    }
    geo::sheet(m,4,p.size(),grid,thick,LEATHER,colour);
    for(auto& k:edges)geo::tube(m,k,LEATHER,6,fade(colour,.69f));
}

constexpr V3 cheekRing{.080f,-.009f,.286f};
constexpr V3 leadEye{.112f,-.032f,.289f};
Mesh bridle(){
    Mesh m;
    Tint t=0xa48971;
    for(float k:{-1.f,1.f}){
        auto ring=cheekRing*V3{k,1,1};
        loop(m,ring,Y*.022f,Z*.022f,.0037f,BRONZE);
        Points cheek={ring-Z*.018f,{k*.091f,-.026f,.215f},{k*.111f,-.041f,.157f},
              {k*.125f,-.048f,.054f},{k*.129f,-.032f,-.016f},{k*.107f,.016f,-.079f},
              {k*.082f,.061f,-.126f},{k*.037f,.085f,-.134f},{0,.089f,-.134f}};
        strap(m,cheek,Y+Z*.57f,.022f,.005f,t,true);
        for(int i:{1,2,3}){
            V3 p=cheek[i];
            geo::post(m,p-X*.005f,p+X*.005f,.0038f,.0038f,BRONZE,9,.0008f);
        }
    }
    for(float q:{-1.f,1.f}){
        Points nose;
        for(int i=0;i<=16;i++){
            float a=.246f+(PI-.492f)*i/16;
            nose.push_back(V3{.0755f*cosf(a),-.006f+q*.079f*sinf(a),.286f+.008f*sinf(a)});
        }
        strap(m,nose,Z,.029f,.005f,t,true);
    }
    // A loop spliced back on the standing part through the near ring.
    cord(m,{leadEye,{.095f,-.029f,.285f},{.074f,-.019f,.285f},{.071f,-.037f,.286f},
          {.088f,-.045f,.289f},leadEye+V3{.002f,-.009f,-.002f}},.0076f,ROPE);
    for(int i=0;i<4;i++)loop(m,leadEye+V3{.003f*i-.009f,-.003f,0},Y*.012f,Z*.009f,.0018f,ROPE,0x8e5538,14);
    return m;
}


constexpr float handYaw=-.33f;

const V3 alongGrip=rotY(handYaw).x;
constexpr float gripRun=.075f;

constexpr int leadParts=18;
using Drape=std::array<V3,leadParts+1>;
// Solve for constant line length between a moving knot and a fixed grip.
// The short fingers' section and the loose fall stay in the handler frame.
Drape reins(V3 start,V3 pinch,float lengthPaid){
    Drape p;
    float lo=.001f,hi=.36f;
    for(int pass=0;pass<14;pass++){
        float sag=.5f*(lo+hi),d=0;
        for(int i=0;i<=leadParts;i++){
            float v=i/float(leadParts);
            p[i]=mix(start,pinch,v)-Y*(4*sag*v*(1-v));
            if(i)d+=length(p[i]-p[i-1]);
        }
        if(d>lengthPaid)hi=sag;else lo=sag;
    }
    return p;
}
Affine align(V3 start,V3 end){
    auto z=normalize(end-start);
    auto x=normalize(cross(Y,z));
    return {x,cross(z,x),end-start,start};
}
Mesh tether(V3 grip,V3 pinch){
    Mesh m;
    V3 f=rotY(handYaw).z;
    V3 e=grip+alongGrip*.080f;
    cord(m,{pinch,grip,e-alongGrip*.021f,e,e+alongGrip*.043f-Y*.027f,e+alongGrip*.056f-Y*.114f,
        e+alongGrip*.022f-Y*.242f+f*.011f,e+alongGrip*.037f-Y*.363f+f*.031f,
        e+alongGrip*.030f-Y*.395f+f*.047f},.008f,ROPE,WHITE,6,10);
    auto tip=e+alongGrip*.03f-Y*.395f+f*.047f;
    for(int i=0;i<4;i++)loop(m,tip+Y*(i*.003f),X*.0084f,Z*.0084f,.0019f,ROPE,0x966249,11);
    for(int i=0;i<9;i++){
        V3 a=X*cosf(i*2.34f)+Z*sinf(i*2.34f);
        geo::tube(m,{{tip+a*.005f,.0024f},{tip+a*.007f-Y*.014f,.0021f},{tip+a*.009f-Y*(.024f+.001f*i),0}},ROPE,5);
    }
    return m;
}
Mesh piece(){
    Mesh m;
    // Unit length mapped between successive samples of the line.
    loft(m,13,7,[](float a,float t){
        float r=.00772f+.0005f*sinf(3*a+t*TAU);
        return V3{r*cosf(a),r*sinf(a),t*1.16f-.08f};
    },solid(WHITE),ROPE);
    return m;
}

// The wool pad lies against the actual barrel profile. A girth keeps
// the two curved trees square to the spine. Lashings on each horn lead
// to the slings that pass under the bottom of each loaded hamper.
V3 padding(float angle,float z,float depth=0){
    auto a=read(barrel,z);
    float c=cosf(angle),s=sinf(angle);
    float w=a.y*(1-.095f*c+.008f*cosf(36*z+2*c)*bump(z,.36f));
    return {(w+depth)*s,a.x+(a.z+depth)*c,z};
}
constexpr float yokes[]={-.243f,.137f};
Mesh rig(){
    Mesh m;
    Rng rng(rootSeed+115);
    Points cloth;
    for(int i=0;i<=28;i++)for(int j=0;j<=42;j++){
        float a=-1.837f+3.674f*j/42,z=mix(-.327f,.220f,i/28.f);
        float l=.032f+.0037f*cosf(19*a+z*27)+.0029f*sinf(78*z+2*a);
        cloth.push_back(padding(a,z,l));
    }
    // first column runs to animal's left, rows to the rump
    for(int i=0;i<=28;i++)
        std::reverse(cloth.begin()+43*i,cloth.begin()+43*(i+1));
    geo::sheet(m,43,29,cloth,.035f,FABRIC,0x79331b);
    for(float z:{-.327f,.218f}){
        Knots hem;
        for(int j=0;j<=60;j++)hem.push_back({padding(-1.837f+3.674f*j/60,z,.030f),.010f});
        geo::tube(m,hem,FABRIC,8,0xebcf8f);
        for(int i=-32;i<=32;i++){
            float a=i*.056f;
            auto p=padding(a,z,.017f);
            auto q=p+Z*(signNZ(z)*.019f)-Y*.006f;
            geo::tube(m,{{p,.0036f},{q,.0042f},{q+V3{rng.range(-.009f,.009f),-.022f,signNZ(z)*.012f},0}},
                      FABRIC,5,0xf1d5a1);
        }
    }
    for(float z:yokes){
        Points tree;
        for(int j=-8;j<=8;j++)tree.push_back(padding(.13f*j,z,.055f));
        cord(m,tree,.026f,WOOD,0xd9bc8e,2,10);
        for(float s:{-1.f,1.f}){
            auto p=padding(s*.79f,z,.055f);
            V3 horn{s*.370f,1.274f,z};
            geo::beam(m,p-V3{.019f*s,.015f,0},horn,.049f,.055f,WOOD,.006f);
            geo::post(m,horn-Y*.061f,horn+Y*.028f,.022f,.017f,WOOD,11,.003f);
            for(int j=0;j<4;j++)
                loop(m,horn-Y*(.017f+j*.008f),X*.024f,Z*.035f,.0049f,ROPE);
        }
    }
    for(float s:{-1.f,1.f}){
        V3 a=padding(s*.91f,yokes[0],.059f),b=padding(s*.91f,yokes[1],.059f);
        geo::beam(m,a-Z*.051f,b+Z*.052f,.042f,.053f,WOOD,.005f);
        for(auto p:{a,b}){
            for(int j=-1;j<=1;j++)
                loop(m,p+Z*(.012f*j),X*.033f,Y*.034f,.0059f,ROPE);
            auto q=V3{s*.331f,1.241f,p.z};
            cord(m,{p-Z*.035f,p-X*(s*.015f)+Y*.026f,q+Z*.027f,q+Y*.033f,q-Z*.024f,p+Z*.032f},
                 .007f,ROPE,0xb88960);
        }
    }
    Points girth;
    for(int j=0;j<=34;j++){
        float a=.77f+(TAU-1.54f)*j/34;
        girth.push_back(padding(a,.137f,.008f+.048f*ease(2.34f,1.07f,std::min(a,TAU-a))));
    }
    strap(m,girth,Z,.073f,.008f,0xaf9375,true);
    for(float s:{-1.f,1.f}){
        // Breeching crosses below the dock, taking thrust on the stair.
        strap(m,{{s*.237f,1.103f,-.243f},{s*.245f,1.020f,-.377f},{s*.233f,.946f,-.527f},
              {s*.196f,.904f,-.649f},{s*.109f,.895f,-.713f},{0,.899f,-.741f}},Y,
              .043f,.006f,0x82553d,true);
        // Fit the broad collar over the shoulder rather than the barrel
        // alone. Sweep it down around the leading edge of the brisket.
        Points web;
        for(int i=0;i<=18;i++){
            float theta=PI*.5f*i/18;
            V3 dir{s*cosf(theta),0,sinf(theta)};
            V3 origin{0,.891f+.037f*sq(cosf(theta)),.39f};
            float l=.1f,h=.32f;
            for(int k=0;k<13;k++){
                float r=(l+h)*.5f;
                if(torso(origin+dir*r,false)>0)h=r;else l=r;
            }
            web.push_back(origin+dir*(h+.0055f));
        }
        web.insert(web.begin(),{{s*.266f,1.040f,.139f},{s*.258f,.997f,.211f},
                                 {s*.227f,.953f,.303f}});
        strap(m,web,Y,.041f,.006f,0xab825e,true);
        loop(m,web.front(),Z*.024f,Y*.029f,.0044f,BRONZE);
    }
    return m;
}

constexpr V3 hamper{.484f,.797f,-.053f};
V3 reed(float a,float t,float lift=0){
    float c=cosf(a),s=sinf(a),bulge=sinf(PI*t);
    return V3{(.152f+.033f*t+.009f*bulge+lift)*c,
              .422f*t+.003f*t*sinf(a*3),(.230f+.039f*t+.008f*bulge+lift)*s};
}
Mesh basket(){
    Mesh m;
    Rng rng(rootSeed+121);
    // Woven floor and turned-up stakes. Every other weaver changes
    // sides at a stake. The double wale and laid turns hold the mouth.
    for(int j=-12;j<=12;j++){
        float u=j/13.f,h=.234f*sqrtf(1-sq(u));
        Knots strand;
        for(int i=0;i<=30;i++){
            float z=h*(i/15.f-1);
            strand.push_back({{u*.151f,.0029f*cosf(z*PI/.014f+j*PI),z},.0065f});
        }
        geo::tube(m,strand,ROPE,6,0xb49c7c);
    }
    for(int j=-16;j<=16;j++){
        float u=j*.014f/.230f,h=.156f*sqrtf(1-sq(u));
        Knots strand;
        for(int i=0;i<=20;i++){
            float x=h*(i/10.f-1);
            strand.push_back({{x,-.0032f*cosf(x*13*PI/.151f+j*PI),j*.014f},.0069f});
        }
        geo::tube(m,strand,ROPE,6,0xc4b795);
    }
    for(int j=0;j<42;j++){
        float a=j*TAU/42;
        Knots stake;
        for(int q=0;q<=14;q++)stake.push_back({reed(a,q/14.f),.0062f});
        geo::tube(m,stake,WOOD,7,fade(0xffebbc,rng.range(.71f,1)));
    }
    for(int row=0;row<39;row++){
        float v=(row+.45f)/39;
        Knots run;
        for(int k=0;k<168;k++){
            float a=TAU*k/168;
            float d=.0098f*cosf(k*PI/2+row*PI);
            run.push_back({reed(a,v,d)+Y*(.0014f*sinf(6*a+row)),.0055f});
        }
        run.push_back(run.front());
        geo::tube(m,run,ROPE,6,fade(0xffefa9,rng.range(.69f,1)));
    }
    for(float t:{0.f,1.f}){
        for(int q=-1;q<=1;q++){
            Knots ring;
            for(int k=0;k<196;k++)
                ring.push_back({reed(TAU*k/196,t,.011f*q),.0089f});
            ring.push_back(ring.front());
            geo::tube(m,ring,ROPE,8,0xf6c783);
        }
        for(int i=0;i<84;i++){
            float a=TAU*i/84;
            loop(m,reed(a,t),V3{cosf(a),0,sinf(a)}*.022f,Y*.014f,.0037f,ROPE,0xeaab71,10);
        }
    }
    for(float s:{-1.f,1.f}){
        Points handle={{-.075f,.395f,s*.254f},{-.057f,.471f,s*.266f},
              {0,.498f,s*.268f},{.062f,.466f,s*.262f},{.078f,.393f,s*.258f}};
        cord(m,handle,.012f,ROPE,0xebc797);
        for(auto p:{handle.front(),handle.back()}) for(int j=0;j<3;j++){
            loop(m,p+Y*(j*.008f),X*.016f,Z*.017f,.004f,ROPE,0x8f5833,10);
        }
    }
    return m;
}
Mesh sling(){
    Mesh m;
    for(float z:yokes){
        auto c=V3{.370f,1.253f,z};
        float s=signNZ(z+.053f),u=-.053f+s*.121f;
        Points strapPath={c-Y*.022f,{.306f,1.194f,z},{.298f,1.034f,u},
              {.309f,.856f,u},{.337f,.795f,u},{.381f,.778f,u},{.546f,.778f,u},
              {.626f,.789f,u},{.650f,.853f,u},{.661f,1.091f,u},{.671f,1.206f,u},
              {.648f,1.241f,u},{.606f,1.239f,u}};
        strap(m,strapPath,Z,.042f,.007f,0x915a35,true);
        V3 end=strapPath.back();
        loop(m,end,Z*.029f,X*.019f,.005f,BRONZE);
        for(float v:{-.01f,.01f})
            cord(m,{end+Z*v,{.531f,1.269f,u+v},{.423f,1.293f,z+v},c+Z*v-Y*.021f},.0072f,ROPE);
    }
    return m;
}
Mesh straw(){
    Mesh m;
    Rng g(rootSeed+129);
    for(int i=0;i<314;i++){
        float a=g.range(0,TAU);
        V3 dir=V3{cosf(a),0,sinf(a)};
        float l=g.range(.58f,.91f);
        auto p=dir*l*V3{.170f,0,.243f}+Y*.331f;
        V3 q=p+Y*g.range(.079f,.149f)+dir*g.range(-.014f,.019f);
        auto r=q+dir*g.range(.016f,.064f)+V3{g.range(-.02f,.02f),g.range(-.039f,.043f),g.range(-.03f,.03f)};
        geo::tube(m,{{p,.0022f},{q,.0024f},{r,.001f}},ROPE,4,fade(0xfbea99,g.range(.65f,1)));
    }
    return m;
}

// A turn towards the keeper, a drop of the chin, and a shorter return.
// Synchronise all the rigging with the moving near cheek.
Affine muzzle(float t){
    return translate(Y*(.003f*sinf(2*t+.5f)))*about(poll-V3{0,.036f,.060f},
        rotY(.234f*sinf(t)+.047f*sinf(2*t-.33f))*
        rotX(.137f*sinf(t*2+1.9f)+.065f*sinf(t)-.037f*cosf(t*3))) *headFrame;
}
// Optional build survey. Query the actual upper triangles of the
// square or stair before TLAS assembly. For the verge ground() already
// returns the height on its tessellation.
bool survey(){return std::getenv("POLIS_ANIMALS_CHECK")!=nullptr;}
void sole(const Scene& scene,Affine f,Label pavement){
    if(!survey())return;
    V3 p=f.p;
    float top=-1000;
    if(pavement.empty())top=ground(p.x,p.z);
    else for(uint32_t i=0;i<scene.placementCount();i++){
        if(scene.label(i)!=pavement)continue;
        auto hit=scene.placementInstance(i);
        Affine frame=inverse(hit.inv);
        auto trace=[&](auto&& self,uint32_t index)->void{
            auto node=scene.blas[index];
            V3 extent=(node.hi-node.lo)*.5f;
            V3 r=absv(frame.x)*extent.x+absv(frame.y)*extent.y+absv(frame.z)*extent.z;
            V3 a=point(frame,(node.hi+node.lo)*.5f);
            if(fabsf(a.x-p.x)>r.x+.0001f||fabsf(a.z-p.z)>r.z+.0001f)return;
            if(node.count==0){self(self,node.first);self(self,node.first+1);return;}
            for(unsigned j=0;j<node.count;j++){
                auto tri=scene.tris[node.first+j];
                V3 corner=point(frame,tri.a),d=p-corner,u=vector(frame,tri.e1),v=vector(frame,tri.e2);
                auto det=[](V3 a,V3 b){return a.x*b.z-a.z*b.x;};
                float area=det(u,v);
                if(fabsf(area)<1e-9f)continue;
                float x=det(d,v)/area,y=det(u,d)/area;
                if(x>=0&&y>=0&&x+y<=1)top=std::max(top,corner.y+x*u.y+y*v.y);
            }
        };
        trace(trace,hit.root);
    }
    std::cerr<<"Sole "<<(pavement.empty()?"farm-road":pavement)<<" x "<<p.x<<" z "<<p.z
             <<" mm into finished surface "<<1000*(top-p.y+.007f*f.y.y)<<'\n';
}
void surveyLead(Scene& scene,unsigned head,unsigned lead,V3 pinch){
    if(!survey())return;
    float saved=scene.time;
    float maxGap=0,maxNear=0,maxFar=0,shortest=99,longest=0;
    for(int frame=0;frame<FILM_FRAMES;frame++){
        scene.time=frame/float(FILM_FPS);
        auto frameOf=[&](unsigned id){return inverse(scene.placementInstance(id).inv);};
        auto last=point(frameOf(head),leadEye);
        float len=0;
        for(int j=0;j<leadParts;j++){
            auto line=frameOf(lead+j);
            if(j)maxGap=std::max(maxGap,length(last-line.p));
            else maxNear=std::max(maxNear,length(last-line.p));
            len+=length(line.z);last=point(line,Z);
        }
        maxFar=std::max(maxFar,length(last-pinch));
        shortest=std::min(shortest,len);longest=std::max(longest,len);
    }
    scene.time=saved;
    std::cerr<<"Rein range mm "<<1000*shortest<<" "<<1000*longest
             <<" max joint offsets mm at muzzle "<<1000*maxNear
             <<" between sections "<<1000*maxGap<<" at hand "<<1000*maxFar<<'\n';
}
void donkey(World& w,const std::vector<Anchor>& sites){
    if(sites.empty())return;
    PathPose d{w,{}};
    auto trunk=d.mesh(ass,body(false)),foot=d.mesh(ass,hoof(false)),crest=d.mesh(ass,mane(false));
    auto head=d.mesh(ass,face(false)),ears=d.mesh(ass,ear(false)),switchEnd=d.mesh(ass,tail(false));
    auto bridleId=d.mesh(tack,bridle()),cordId=d.mesh(line,piece());
    auto saddle=d.mesh(yoke,rig()),slingId=d.mesh(pannier,sling());
    auto wicker=d.mesh(pannier,basket()),packing=d.mesh(pannier,straw());
    props::Kit goods(w.s);
    for(auto a:sites){
        bool steps=a.p.x>50;
        d.f=translate(a.p)*rotY(a.yaw);
        Affine f=d.f;
        V3 handler=steps?V3{1,0,.89f}:V3{.81f,0,1.38f};
        V3 grip=handler+vector(rotY(handYaw),{-.285f,1.03f,.365f});
        V3 pinch=grip-alongGrip*gripRun;
        w.anchors.push_back({"handler",point(f,handler),a.yaw+handYaw});
        w.anchors.push_back({"handler-grip",point(f,grip),a.yaw+handYaw+PI*.5f});
        Tint fur=steps?0xbfc9db:0xfbd09e;
        float hz=steps?.197f:.175f,phase=steps?.61f:2.92f;
        Motion rise;
        rise.hz=hz*2;rise.phase=2*phase+.5f;rise.amplitude=Y*.003f;
        w.s.place(trunk,f,INHERIT,fur,rise);
        for(float side:{1.f,-1.f}){
            for(bool front:{false,true}) {
                V3 p{axle(front,side),steps?.002f:0.f,(front?.410f:-.486f)+stance(front,side)};
                w.s.place(foot,f*translate(p)*rotY(.066f*side));
                sole(w.s,f*translate(p)*rotY(.066f*side),steps?"potters.stair":"agora.earth");
            }
            d.moving(ears,[&](float t){
                float v=.18f+.36f*bump(cosf(2*t+side),.36f)+.05f*sinf(t*3);
                return muzzle(t)*translate({side*.056f,.079f,-.071f})*rotZ(-side*v)*
                    rotX(-.81f+.13f*sinf(t+side))*rotY(side*(.47f+.55f*cosf(t+.7f*side)));
            },72,hz,phase,fur);
            auto mirror=scale({side,1,1});
            auto load=f*mirror*translate(hamper);
            w.s.place(wicker,load,INHERIT,side<0?0xffdec6:WHITE,rise);
            w.s.place(packing,load,INHERIT,WHITE,rise);
            w.s.place(slingId,f*mirror,INHERIT,WHITE,rise);
            if(steps)goods.place(props::Item::Jar,load*translate(Y*.007f)*rotY(.16f*side)*
                          scale({.84f,1.04f,.86f}),"animals.jars",side>0?55:37,rise);
            else goods.place(props::Item::Sack,load*translate(Y*.007f)*rotY(1.5f)*
                       scale({.96f,.95f,.81f}),"animals.sacks",side>0?66:72,rise);
        }
        w.s.place(saddle,f,INHERIT,WHITE,rise);
        w.s.place(crest,f*nape,INHERIT,fur,rise);
        d.moving(head,muzzle,72,hz,phase,fur);
        auto headPlacement=w.s.placementCount();
        d.moving(bridleId,muzzle,72,hz,phase);
        d.moving(switchEnd,[&](float t){
            float arc=sinf(2*t+.72f)*(.19f+.39f*sq(sinf(t+.2f)))+.08f*sinf(5*t);
            return translate({0,1.060f+.003f*sinf(t*2+.5f),-.648f})*
                      rotZ(arc)*rotX(.22f*sq(sinf(t*2))+.043f);
        },72,hz,phase,fur);
        auto firstSegment=w.s.placementCount();
        for(int i=0;i<leadParts;i++){
            d.moving(cordId,[&](float t){
                auto curve=reins(point(muzzle(t),leadEye),pinch,steps?.586f:.732f);
                return align(curve[i],curve[i+1]);
            },72,hz,phase);
        }
        d.place(line,tether(grip,pinch));
        surveyLead(w.s,headPlacement,firstSegment,point(f,pinch));
        if(steps){
            d.cam("stair-face",{.05f,1.54f,-4.4f},{.28f,.82f,.14f},29);
            d.cam("stair-oblique",{1.69f,1.36f,-2.79f},{.238f,.841f,.199f},40);
            d.cam("stair-join",{.50f,.24f,-1.32f},{0,.164f,-.442f},29);
            d.cam("stair-detail",{1.37f,1.82f,-.73f},{.413f,1.073f,-.051f},39);
        } else {
            d.cam("donkey-face",{-3.962f,1.048f,-.184f},{0,.858f,.366f},29);
            d.cam("donkey-oblique",{-2.636f,1.17f,3.068f},{.16f,.847f,.163f},35);
            d.cam("donkey-join",{-1.0f,.227f,1.029f},{0,.248f,.435f},28);
            d.cam("donkey-detail",{-.697f,1.393f,2.001f},{0,1.298f,.983f},43);
            d.cam("lead-face",{3.027f,1.065f,-2.342f},{.28f,.839f,.464f},33);
            d.cam("lead-oblique",{-1.41f,1.14f,4.76f},{.307f,.837f,.65f},32);
            d.cam("lead-join",grip+V3{-.207f,.16f,.464f},grip,22);
            d.cam("lead-detail",{.46f,1.204f,1.439f},{.12f,1.083f,1.069f},25);
            d.cam("pack-face",{-1.616f,1.184f,-.053f},{0,.992f,-.052f},45);
            d.cam("pack-oblique",{1.214f,2.192f,-.497f},{0,1.073f,-.07f},43);
            d.cam("pack-join",{-.825f,.262f,-.07f},{-.233f,.738f,.09f},32);
            d.cam("pack-detail",{-.825f,1.655f,-.501f},{-.36f,1.241f,-.159f},34);
        }
    }
}

// A shorter pastern and cloven feet, angular withers, a ragged coat
// over the ribs, ridged backward-growing horns and a keel of chin hair.
Mesh horns(){
    Mesh m;
    Rng rng(rootSeed+325);
    for(float side:{-1.f,1.f}){
        loft(m,20,118,[=](float a,float t){
            float bend=t*1.69f;
            auto centre=V3{side*(.054f+.053f*t),.079f+.292f*sinf(bend),
                          -.059f-.426f*(1-cosf(bend))-.202f*t};
            V3 back{0,-sinf(bend),-cosf(bend)};
            float r=(.040f*powf(1-t,.74f)+.001f)*(1+.037f*cosf(37*PI*t)+.04f*cosf(3*a+.4f*t));
            return centre+r*(X*(.82f*cosf(a))+back*sinf(a));
        },[&](V3,float,float t){
            return fade(blend(0xc6a185,0x322c29,ease(.24f,.99f,t)),
                .87f+.123f*cosf(t*37*PI)+rng.range(-.044f,.044f));
        },FUR);
    }
    return m;
}
Mesh whiskers(){
    Mesh m;
    Rng rng(rootSeed+335);
    for(int j=0;j<121;j++) {
        auto p=V3{rng.range(-.035f,.035f),-.041f,rng.range(.23f,.349f)};
        auto q=p+V3{rng.range(-.009f,.009f),-.066f,.008f};
        float l=rng.range(.073f,.166f);
        geo::tube(m,{{p,.007f},{q,.007f},{q-Y*(l*.55f)-X*(p.x*.42f),.004f},
                  {q-X*(p.x*.63f)-Y*l-Z*.012f,0}},FUR,5,fade(0x774c33,rng.range(.53f,1.26f)));
    }
    return m;
}

// Soft tips of goat fodder. Cupped lanceolate leaves straddle a fibrous stem.
void leaves(Mesh& m,V3 a,V3 b,Rng& rng){
    auto d=b-a;
    geo::tube(m,{{a,.0028f},{a+d*.62f+Y*.013f,.0023f},{b,.0006f}},GRASS,6,0xfad98d);
    for(int j=0;j<7;j++){
        float t=.29f+j*.108f;
        auto root=a+d*t+Y*(.013f*std::min(t/.62f,(1-t)/.38f));
        float theta=j*2.45f+.68f;
        V3 v=V3{cosf(theta),0,sinf(theta)},x=cross(Y,v);
        float size=rng.range(.034f,.058f);
        Points leaf;
        for(int i=0;i<=5;i++){
            float q=i*.20f;
            for(float l:{-1.f,0.f,1.f}){
                auto p=root+size*(q*v+Y*(.56f*q-.77f*sq(q)));
                leaf.push_back(p+(.0006f+.0071f*sinf(PI*q))*(x*l+Y*(.22f*fabsf(l))));
            }
        }
        geo::sheet(m,3,6,leaf,.00064f,LEAF,fade(0xc1be54,rng.range(.43f,1.2f)));
    }
}
constexpr Label forage="animals.browse";
Mesh sprig(){
    Mesh m;
    Rng rng(rootSeed+362);
    leaves(m,{-.034f,-.025f,.417f},{-.221f,-.013f,.366f},rng);
    leaves(m,{.05f,-.023f,.404f},{.164f,.031f,.448f},rng);
    return m;
}
Mesh herbage(){
    Mesh m;
    Rng rng(rootSeed+367);
    for(int i=0;i<17;i++){
        float a=rng.range(0,TAU),r=rng.range(.041f,.155f);
        V3 u{cosf(a),0,sinf(a)};
        leaves(m,u*.018f-Y*.027f,u*r+Y*rng.range(.063f,.168f),rng);
    }
    return m;
}

float groundHeight(V3 a){return ground(a.x,a.z);}
struct Stone {V3 lo,hi;};
std::vector<Stone> bank(const Scene& s){
    std::vector<Stone> out;
    for(uint32_t i=0;i<s.placementCount();i++)if(s.label(i)=="terrain.road.gravel"){
        auto hit=s.placementInstance(i);
        auto frame=inverse(hit.inv);
        const auto& node=s.blas[hit.root];
        V3 c=point(frame,(node.lo+node.hi)*.5f);
        if(c.x<-230||c.x>-217)continue;
        V3 h=(node.hi-node.lo)*.5f;
        V3 r=absv(frame.x)*h.x+absv(frame.y)*h.y+absv(frame.z)*h.z;
        out.push_back({c-r,c+r});
    }
    return out;
}
Affine pasture(float station,float facing,float k,const std::vector<Stone>& stones){
    // Look for stable support outside the wheel ruts, avoiding the
    // steepest crossfall. Refit the soles to local terrain afterwards.
    float best=1e5f;
    Affine choice;
    for(int i=-5;i<=5;i++)for(int j=0;j<8;j++){
        float x=station+i*.117f; V3 a{x,0,farmRoadZ(x)-2.268f-.072f*j};a.y=groundHeight(a);
        Affine f=translate(a)*rotY(facing)*scale(k*V3{.571f,.613f,.660f});
        float h[4],rough=0;
        for(int leg=0;leg<4;leg++){
            bool front=leg<2;
            float s=leg%2?1:-1;
            auto q=point(f,{axle(front,s),0,(front?.410f:-.486f)+stance(front,s)});
            h[leg]=groundHeight(q)-a.y;
            for(auto& rock:stones){
                if(q.x<rock.lo.x-.043f||q.z<rock.lo.z-.046f||
                   q.x>rock.hi.x+.043f||q.z>rock.hi.z+.046f)continue;
                rough+=2.7f*std::max(0.f,rock.hi.y-a.y-h[leg]-.012f);
            }
        }
        float dz=((h[0]+h[1])-(h[2]+h[3]))/1.792f;
        float dx=((h[1]-h[0])+(h[3]-h[2]))/.492f;
        float err=rough+fabsf((h[1]-h[0])-(h[3]-h[2]))+.27f*fabsf(dx)+.17f*fabsf(dz)+.004f*abs(i);
        f.x.y=dx;f.z.y=dz;f.p.y+=(h[0]+h[1]+h[2]+h[3])*.25f+.038f*dz;
        V3 tuft=point(f,{0,0,.991f});
        err+=1.85f*fabsf(tuft.y-groundHeight(tuft));
        if(err<best){best=err;choice=f;}
    }
    return choice;
}
constexpr V3 grazePivot{0,1.03f,.352f};
Affine browse(float t) {
    float raise=ease(.19f,.936f,cosf(t));
    return translate(grazePivot)*rotY(.088f*sinf(t)+.041f*sinf(3*t+.13f))*
         rotX(.986f-raise*1.514f+.021f*cosf(11*t+.1f));
}
Affine goatHead(float t) {
    float raise=ease(.19f,.936f,cosf(t));
    auto neck=browse(t);
    auto centre=point(neck,{0,0,.671f});
    auto turn=rotY(.088f*sinf(t)+.126f*sinf(3*t+.46f));
    return translate(centre)*turn*rotX(1.127f-.58f*raise+.034f*sinf(11*t))*scale({1.052f,1.089f,.685f});
}

void goats(World& w){
    PathPose d{w,{}};
    auto bodyId=d.mesh(caprine,body(true)),foot=d.mesh(caprine,hoof(true));
    auto neckId=d.mesh(caprine,mane(true)),skull=d.mesh(caprine,face(true));
    auto horn=d.mesh(caprine,horns()),earId=d.mesh(caprine,ear(true));
    auto brush=d.mesh(caprine,tail(true)),beard=d.mesh(caprine,whiskers());
    auto mouthful=d.mesh(forage,sprig()),greens=d.mesh(forage,herbage());
    auto rubble=bank(w.s);
    for(int j=0;j<3;j++){
        float phase[]={3.10f,.34f,5.07f},speed[]={.158f,.143f,.201f};
        float hz=speed[j],start=phase[j];
        Tint c[]={0xf2faff,0x775f46,0x4b4341};
        float k[]={1.05f,.988f,.934f};
        float yaw[]={1.82f,2.037f,-1.997f};
        d.f=pasture(-221-2.24f*j,yaw[j],k[j],rubble);
        Affine f=d.f;
        w.s.place(bodyId,f,INHERIT,c[j]);
        for(float side:{-1.f,1.f}) {
            for(bool front:{false,true}){
                V3 ankle{axle(front,side),0,(front?.410f:-.486f)+stance(front,side)};
                auto bed=f*translate(ankle)*rotY(.096f*side)*scale({.87f,1,.88f});
                bed.p.y=groundHeight(bed.p)-.002f;
                bed.x.y=(groundHeight(bed.p+bed.x*.048f)-groundHeight(bed.p-bed.x*.048f))/.096f;
                bed.z.y=(groundHeight(bed.p+bed.z*.064f)-groundHeight(bed.p-bed.z*.064f))/.128f;
                w.s.place(foot,bed,INHERIT,0x90776a);
                sole(w.s,bed,{});
            }
            d.moving(earId,[&](float t){
                return goatHead(t)*translate({side*.085f,.046f,-.024f})*
                    rotZ(-side*(1.72f+.39f*bump(sinf(3*t+side),.41f)))*
                    rotY(side*.652f)*rotX(-.66f+.21f*cosf(t*4))*scale({1.08f,1.28f,1});
            },128,hz,start,c[j]);
        }
        d.moving(neckId,[](float t){return browse(t)*scale({1,1,1.304f});},128,hz,start,c[j]);
        d.moving(skull,goatHead,128,hz,start,c[j]);
        d.moving(horn,[&](float t){return goatHead(t)*scale({1,1-j*.13f,1-j*.13f});},128,hz,start);
        d.moving(beard,[&](float t){
            return goatHead(t)*about({0,-.05f,.295f},rotX(-.89f+.4f*ease(.19f,.936f,cosf(t))+.055f*cosf(8*t))*
                scale({1,1-.18f*j,1}));
        },128,hz,start,c[j]);
        d.moving(brush,[](float t){return translate({0,1.032f,-.656f})*
               rotZ(.35f*sinf(t*5)*sq(cosf(2*t)))*rotX(.18f*cosf(6*t));},128,hz,start,c[j]);
        d.moving(mouthful,[](float t){
            return goatHead(t)*about({0,-.027f,.414f},rotY(.094f*cosf(13*t))*rotX(.15f*sinf(13*t)));
        },128,hz,start);
        auto crop=point(f,point(goatHead(PI),{0,-.021f,.445f}));
        crop.y=groundHeight(crop);
        w.s.place(greens,translate(crop)*rotY(-.61f*j));
        if(j==0){
            d.cam("goat-face",{-3.159f,1.002f,.226f},{0,.752f,.147f},35);
            d.cam("goat-oblique",{-4.618f,2.586f,3.067f},{.113f,.71f,-2.58f},38);
            d.cam("goat-join",{-.84f,.156f,.615f},{.002f,.13f,.424f},36);
            d.cam("goat-detail",{-1.062f,.546f,1.456f},{0,.514f,.837f},59);
            d.cam("browse-face",{-3.452f,1.126f,.763f},{0,.897f,.196f},40);
            d.cam("browse-oblique",{-1.204f,1.061f,1.918f},{0,.568f,.97f},48);
            d.cam("browse-join",{-.884f,.307f,1.413f},{-.044f,.224f,.889f},37);
            d.cam("browse-detail",{-.781f,.268f,.988f},{-.056f,.211f,.839f},30);
        } else if(j==1){
            d.cam("horn-face",{-2.63f,1.72f,1.32f},{0,.91f,.24f},47);
            d.cam("horn-oblique",{-1.404f,1.825f,1.56f},{0,1.421f,.991f},45);
            d.cam("horn-join",{-.896f,1.756f,1.107f},{0,1.551f,.935f},42);
            d.cam("horn-detail",{-.817f,1.512f,1.472f},{0,1.32f,1.02f},36);
        } else {
            d.cam("verge-face",{3.78f,2.543f,.643f},{0,.745f,.122f},31);
            d.cam("verge-oblique",{3.31f,2.403f,2.56f},{0,.818f,.26f},31);
            d.cam("verge-join",{1.069f,.997f,-.449f},{0,.135f,-.505f},28);
            d.cam("verge-detail",{.611f,1.4f,-1.013f},{0,1.124f,-.681f},35);
        }
    }
}

// White-backed coastal gull. The arm carries the secondaries. The hand
// sweeps in and twists on recovery, taking its primaries and coverts too.
// Each closed vane narrows along a shaft and rolls down on its free edge.
void feather(Mesh& m,V3 a,V3 b,float width,float arch,int pattern,float warmth) {
    V3 axis=normalize(b-a),side=normalize(cross(Y,axis)),up=cross(axis,side);
    bool primary=pattern>=3;
    auto spine=[&](float t){
        return mix(a,b,t)+up*(arch*4*t*(1-t))-side*(.39f*width*t*t);
    };
    loft(m,10,16,[&](float angle,float t) {
        float u=cosf(angle),v=sinf(angle);
        float w=width*(.068f+.932f*powf(std::max(0.f,sinf(PI*t)),primary?.39f:.29f));
        float skew=(1-.25f*u);
        return spine(t)+side*(w*u*skew)+up*(.0013f*v-.0036f*u*u+.0018f*u)*(1.1f-.46f*t);
    },[&](V3,float angle,float t){
        float r=t-.021f*cosf(angle);
        bool dark=primary&&r>.78f-.025f*(pattern-2)&&r<.938f;
        bool mirror=pattern>7&&r>.78f&&r<.895f;
        Tint c=pattern==0?0xfffaf4:0xc3d2ee;
        if(r>.963f)c=0xfffbf5;
        if(dark)c=mirror?0xfffcfd:0x151519;
        return fade(c,warmth*(.933f+.063f*cosf(angle)));
    },PIGMENT);
    geo::tube(m,{{a,.0012f},{spine(.24f)+Y*.0012f,.0016f},{spine(.53f)+Y*.0011f,.0012f},
                  {spine(.82f)+Y*.0011f,.0008f},{b,0}},FUR,5,pattern>4?0x827c7a:0xecdfcc);
}
// A file of overlapping carpal coverts spans the changing break at
// the wrist. Each layer follows the half angle of the outer primaries.
constexpr V3 elbow{.057f,.024f,.032f}, wrist{.355f,.055f,.061f};
Mesh alula(){
    Mesh m;
    for(float s:{1.f,-1.f})for(int i=-3;i<=3;i++){
        auto root=wrist+V3{.008f*i,.015f*s,.016f};
        auto tip=wrist+V3{.019f*i,-.041f+.011f*s,-.227f};
        feather(m,root,tip,.023f,.011f*s,s>0?1:0,.95f);
        feather(m,root+Y*(s*.005f)-X*.019f,mix(root,tip,.72f)+Y*(s*.009f),.020f,.013f*s,s>0?1:0,.964f);
    }
    return m;
}
Mesh gullBody(){
    Mesh m;
    Rng rng(rootSeed+611);
    constexpr Section back[]={
        {-.219f,{.019f,.011f,.009f}},{-.172f,{.018f,.041f,.028f}},
        {-.106f,{.008f,.066f,.053f}},{-.019f,{.002f,.077f,.073f}},
        {.043f,{.003f,.076f,.076f}},{.094f,{.005f,.066f,.062f}},
        {.138f,{.022f,.048f,.041f}},{.162f,{.041f,.042f,.042f}},
        {.187f,{.049f,.044f,.045f}},{.216f,{.053f,.036f,.035f}},
        {.24f,{.051f,.014f,.016f}}
    };
    loft(m,40,57,[&](float a,float t){
        float z=mix(-.219f,.24f,t);
        auto s=read(back,z);
        return V3{cosf(a)*s.y,s.x+sinf(a)*s.z,z};
    },[&](V3 p,float,float){
        auto saddle=ease(.117f,.064f,p.z)*ease(.017f,.044f,p.y);
        return fade(blend(0xfffbf6,0x8f9fc4,saddle),rng.range(.92f,1.0f));
    },PIGMENT);
    hair(m,rng,27736,.0082f,[](V3 p){return -Z*ease(.173f,.075f,p.z);});
    constexpr Section bill[]={
        {.187f,{.044f,.013f,.006f}},{.212f,{.046f,.019f,.011f}},
        {.241f,{.047f,.014f,.014f}},{.264f,{.047f,.012f,.012f}},
        {.285f,{.045f,.009f,.013f}},{.295f,{.043f,.007f,.010f}},
        {.303f,{.036f,.002f,.005f}}
    };
    loft(m,18,22,[&](float a,float t){
        float z=mix(.187f,.303f,t);
        auto h=read(bill,z);
        return V3{cosf(a)*h.y,h.x+sinf(a)*h.z,z};
    },[](V3 p,float,float){
        return p.z>.273f&&p.z<.294f&&p.y<.043f?0xcb3a09:0xf7a220;
    },PIGMENT);
    for(float k:{-1.f,1.f}){
        auto eye=V3{.042f*k,.059f,.197f};
        geo::ellipsoid(m,eye,{.004f,.0061f,.0063f},CERAMIC,20,10,0x241610);
        loop(m,eye,Y*.0066f,Z*.0067f,.0014f,PIGMENT,0xd16a18,18);
        geo::ellipsoid(m,{k*.0142f,.051f,.246f},{.0012f,.0016f,.0051f},HAIR,12,6,0x4e3925);
        cord(m,{{k*.019f,.044f,.218f},{k*.015f,.042f,.239f},{k*.012f,.043f,.26f},
             {k*.009f,.042f,.285f},{k*.004f,.034f,.297f}},.00093f,HAIR);
        // Tucked tarsus, ankle and three webbed toes.
        V3 h{k*.030f,-.039f,-.091f},foot=h+V3{.006f*k,.005f,-.075f};
        geo::tube(m,{{h+Z*.049f,.014f},{h,.007f},{h-Z*.034f,.0047f},{foot,.006f}},PIGMENT,7,0xe69424);
        Points web;
        for(int i=0;i<=4;i++)for(int j=-2;j<=2;j++){
            float t=i*.25f,v=j*.5f;
            web.push_back(foot+V3{v*(.003f+.019f*t),-.0026f*t*(j%2==0)-.006f*t,
                          -t*(.052f-.005f*fabsf(v)-.009f*(j%2!=0))});
        }
        geo::sheet(m,5,5,web,.0014f,PIGMENT,0xf3b73d);
        for(int j=0;j<5;j+=2){
            V3 tip=web[20+j];
            geo::tube(m,{{foot,.0027f},{mix(foot,tip,.61f),.0026f},{tip,.0018f}},PIGMENT,6,0xd9821d);
            geo::tube(m,{{tip,.0019f},{tip-Y*.004f-Z*.0045f,0}},HAIR,5);
        }
    }
    return m;
}
Mesh fan(){
    Mesh m;
    for(int i=-6;i<=6;i++){
        float t=i/6.f;
        feather(m,{.028f*t,.018f,-.135f},{.081f*t,.004f+.012f*t*t,-.298f+.018f*t*t},
                 .013f,.006f,0,.99f-.07f*fabsf(t));
    }
    return m;
}

Mesh remiges(bool hand){
    Mesh m;
    Rng rng(rootSeed+645+hand);
    // A soft leading edge encloses the bones and flight muscles.
    auto front=[&](float t){
        if(hand)return wrist+V3{-.055f+.285f*t,.001f-.034f*t,.004f-.054f*t*t};
        return V3{.034f+.334f*t,.023f+.036f*t+.009f*sinf(t*PI),.021f+.051f*t-.014f*sinf(t*PI)};
    };
    loft(m,20,22,[&](float a,float t){
        float weight=hand?(.84f-.772f*t)*(.44f+.56f*ease(0,.27f,t)):1-.35f*t;
        return front(t)+V3{0,sinf(a)*(.018f+.0066f*cosf(a))*weight,-cosf(a)*.084f*weight};
    },[](V3,float a,float){return sinf(a)<0?0xfff7e9:0x94a7c3;},PIGMENT);
    int count=hand?10:15;
    for(int i=0;i<count;i++){
        float t=i/float(count-1);
        V3 root=front(t),tip;
        if(hand){
            tip={.302f+.446f*powf(t,.944f),.013f-.049f*t,-.150f+.156f*powf(t,1.54f)};
        }else{
            tip={.033f+.347f*t,-.007f+.017f*t,-.162f-.026f*sinf(PI*t)};
        }
        feather(m,root,tip,hand?.0304f:.0198f,.017f,hand?i+1:1,rng.range(.89f,.982f));
        for(float side:{1.f,-1.f}){
            V3 start=root+V3{0,side*(hand?.011f:.014f),.029f};
            auto finish=mix(root,tip,rng.range(.614f,.697f))+Y*(side*.011f);
            feather(m,start,finish,hand?.024f:.020f,side*.010f,side>0?1:0,.99f);
            V3 a=start-Y*.003f*side+Z*.002f;
            feather(m,a,mix(a,finish,.594f)+Y*(side*.011f),hand?.021f:.019f,side*.011f,side>0?1:0,rng.range(.88f,.979f));
        }
    }
    return m;
}

struct Air {
    Affine body;
    float stroke,drive,recovery,tail;
    Affine wing(float s,float part)const{
        auto f=body*scale({s,1,1})*about(elbow,rotZ(stroke)*rotX(.061f*drive));
        if(part)f=f*about(wrist,rotZ(part*(-.191f-.41f*drive-.156f*recovery))*
                          rotY(part*.242f*recovery)*rotX(part*-.19f*drive));
        return f;
    }
};
// A wide turn off the harbour mouth and a tighter one over the inner
// basin. Climb into the northwesterly drift and bank with acceleration.
// Each loop is one continuous cycle. Whole numbers of strokes and
// rests bring all the poses and the tangents together at the seam.
struct Flight{
    bool outer;
    int i;
    V3 centre() const{return outer?V3{0,25,335}:V3{-11,24,228};}
    float period() const{return outer?64.8f:50.4f;}
    float offset() const{return (i*.079f)+(outer?.121f:.208f);}
    V3 route(float a)const{
        float u=a-offset();
        float r=outer?82+2.81f*i:59+3.067f*i;
        float swell=sinf(3*u+.54f*i);
        constexpr V3 breeze{-.47f,0,-.88f};
        return V3{(outer?-1:1)*r*sinf(u),-1.17f*i+1.489f*swell+.62f*cosf(5*u-.24f*i),
                 (outer?1:-1)*r*(outer?.987f:.743f)*cosf(u)}+breeze*(2.45f*swell);
    }
    Air pose(float a)const{
        auto v=route(a+.001f)-route(a-.001f);
        float yaw=atan2f(v.x,v.z),tilt=atan2f(-v.y,sqrtf(v.x*v.x+v.z*v.z));
        float gain=ease(-.41f,.521f,sinf((outer?16:13)*a+1.42f*i-.916f)+.24f*sinf(7*a));
        float beat=(outer?174:143)*a+i*1.721f+.43f*sinf(11*a+.76f*i);
        float push=cosf(beat)*gain;
        float fold=gain*ease(-.499f,.922f,cosf(beat-.59f));
        float bank=.118f+.073f*sinf(4*a+.56f*i);
        float stroke=.108f+gain*(.082f+.644f*sinf(beat)-.057f*sinf(beat*2));
        auto frame=translate(route(a)-Y*(.016f*gain*sinf(beat-.21f)))*
            rotY(yaw)*rotX(tilt-.028f+.024f*push)*rotZ(bank);
        return {frame,stroke,push,fold,.047f*push+.089f*sinf(12*a-.61f)};
    }
};
void gulls(World& w){
    PathPose bird{w,{}};
    auto centre=bird.mesh(gull,gullBody()),tail=bird.mesh(gull,fan());
    auto cover=bird.mesh(gull,alula());
    auto arm=bird.mesh(gull,remiges(false)),hand=bird.mesh(gull,remiges(true));
    for(bool outer:{true,false})for(int i=0;i<(outer?5:4);i++){
        Flight path{outer,i};
        int keys=outer?2592:2016;
        bird.f=translate(path.centre());
        auto animate=[&](MeshId mesh,auto pose){
            bird.moving(mesh,[&](float a){return pose(path.pose(a));},keys,1.f/path.period(),0);
        };
        animate(centre,[](Air a){return a.body;});
        animate(tail,[](Air a){return a.body*about({0,0,-.139f},rotX(a.tail));});
        for(float s:{-1.f,1.f})for(float part:{0.f,.5f,1.f})
            animate(part<.2f?arm:part>.8f?hand:cover,[&](Air a){return a.wing(s,part);});
        if(!outer||i)continue;
        auto track=[&](std::string name,V3 eye,V3 aim,float fov,float time){
            float angle=TAU*time/path.period();
            auto frame=bird.f*path.pose(angle).body;
            Camera c;
            c.eye=point(frame,eye);c.target=point(frame,aim);c.vfov=fov;c.lighting=1;
            c.velocity=c.targetVelocity=(path.route(angle+.001f)-path.route(angle-.001f))*
                                           (TAU/(.002f*path.period()));
            w.s.addCamera("animals-"+name,c);
        };
        track("gull-face",{1.026f,.424f,1.817f},{0,0,0},30,0);
        track("gull-oblique",{-.515f,1.751f,-.412f},{0,0,0},47,0);
        track("gull-join",{-.584f,.731f,.373f},{-.313f,.041f,-.021f},42,0);
        track("gull-detail",{.392f,.16f,.451f},{0,.047f,.186f},26,0);
        track("plumage-face",{.062f,1.124f,.429f},{.003f,0,.022f},65,0);
        track("plumage-oblique",{.574f,-1.263f,.41f},{0,.016f,-.006f},67,0);
        track("plumage-join",{.157f,-.39f,-.466f},{0,-.042f,-.143f},35,0);
        track("plumage-detail",{.674f,.621f,-.263f},{.553f,.009f,-.041f},43,0);
        for(int frame:{3,6,9,12,18,23,31,44,58,72}){
            track("wing"+std::to_string(frame),{1.213f,.604f,1.655f},{0,.114f,.024f},43,frame/30.f);
        }
    }
}
void build(World& w){
    auto start=w.s.tris.size(), placements=size_t(w.s.placementCount());
    std::vector<Anchor> sites;
    for(auto& a:w.anchors)if(a.tag=="donkey")sites.push_back(a);
    donkey(w,sites);
    for(auto& path:w.paths)if(path.tag=="farm-road"){goats(w);break;}
    gulls(w);
    if(survey())std::cerr<<"Animals unique tris "<<w.s.tris.size()-start<<" placements "<<w.s.placementCount()-placements<<'\n';
    for(int i:{0,108,215,504,575,576,648,719,1656,1764})
        w.s.addCamera("animals-f"+std::to_string(i),sampleFilm(i));
}
const WorldModule module{"animals",99,build};
} // namespace
} // namespace polis
