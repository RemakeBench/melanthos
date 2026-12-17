// The muleteer steadies a load on the level ground between flights.  +Z points to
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
            V3 dir=normalize(cross(edge,n)+edge*(.26f*sinf(48*a.y+36*a.z)+rng.range(-.26f,.26f)));
            // Draw the lock with a curved crest crossing the next layer.
            // At the bearing surfaces the short undercoat is nearly flush.
            float volume=rng.range(.049f,.118f);
            V3 w=edge*std::min(.00139f,len*rng.range(.029f,.088f));
            V3 p=a-w-n*.00036f,r=a+w-n*.00036f;
            V3 elbow=a+(dir*.56f+n*volume)*len;
            V3 c=a+(dir+n*volume*rng.range(.4f,1.63f)+edge*rng.range(-.19f,.19f))*len;
            V3 b=elbow-w*.62f,d=elbow+w*.62f,e=elbow+n*length(w)*.48f;
            auto light=fade(tri.tint,rng.range(.91f,1.16f));
            m.smooth(p,b,e,n,n-edge*.17f,n,tri.mat,light);
            m.smooth(p,e,r,n,n,n,tri.mat,light);
            m.smooth(r,e,d,n,n,n+edge*.17f,tri.mat,light);
            m.smooth(b,c,e,n-edge*.17f,n,n,tri.mat,light);
            m.smooth(e,c,d,n,n,n+edge*.17f,tri.mat,light);
            m.smooth(p,r,d,-n,-n,-n,tri.mat,tri.tint);
            m.smooth(p,d,b,-n,-n,-n,tri.mat,tri.tint);
            m.smooth(b,d,c,-n,-n,-n,tri.mat,tri.tint);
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
        a=std::max(a,std::max(.688f-y+.025f*sq(dx/.1f),y-(front?1.161f:1.169f)));
        body=join(body,a,.049f);
    }
    if(goat)return body;
    float girth=.009f*bump(z-.137f,.053f)*(1-ease(.91f,1.01f,y));
    float bearing=(.006f*bump(z+.243f,.07f)+.009f*bump(z-.137f,.075f))*ease(1.01f,1.14f,y);
    return join(body+girth+bearing,neckField(p),.079f);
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
    hide(m,{-.32f,.56f,-.81f},{.32f,goat?1.31f:1.47f,goat?.701f:1.01f},goat?.0127f:.0105f,
         [&](V3 p){return torso(p,goat);},[&](V3 p){return pelt(p,goat);});
    hair(m,rng,goat?7150:8150,goat?.042f:.022f,[&](V3 p) {
        float r=bump(p.z+.48f,.237f),whorl=sin(18*p.z+13*p.y);
        float compression=goat?0.f:std::max(bump(p.z-.137f,.067f),
           ease(.32f,.265f,fabsf(p.z+.053f))*ease(.799f,.907f,p.y));
        return V3{.16f*signNZ(p.x)*r,-.61f-.34f*r-.25f*whorl,-.78f+.66f*r+.17f*whorl}*
            (1-.96f*compression);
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
    Rng rng(rootSeed+22);
    for(int j=0;j<(goat?2:1);j++){
        auto zone=[&](float a,float t) {
            float y=mix(-.007f,.081f,t),c=cosf(a),s=-sinf(a);
            auto h=read(wall,y);
            float toe=ease(.62f,.95f,s);
            float heel=ease(-.43f,-.99f,s);
            float cleft=heel*bump(c,.42f), bulbs=heel*bump(fabsf(c)-.39f,.33f);
            float breakage=bump(s+.22f,.072f)+.44f*bump(c-.522f,.14f)+.73f*bump(c+.14f,.08f);
            float ribs=.00016f*cosf(38*t+2.24f*s+.61f*cosf(6*a))+.00012f*cosf(37*a);
            float chip=ease(.136f,0,t)*breakage;
            float x=(h.y+ribs-.005f*chip)*c*(1-.092f*s+.014f*cosf(29*a));
            float z=h.x+s*(h.z+ribs)+.03f*cleft-.008f*bulbs-.015f*toe*powf(t,1.42f)-.005f*chip*s-.004f*toe*ease(.13f,0,t);
            y+=t*(.023f*s+.0023f*cosf(3*a))+.008f*chip+.014f*cleft+.014f*bulbs*t+.004f*toe*ease(.13f,0,t);
            if(goat)x=x*.422f+(j?1:-1)*(.022f+.007f*s);
            return V3{x,y,z};
        };
        loft(m,68,33,zone,[](V3,float a,float t){
            float dust=ease(.37f,.015f,t+.064f*cosf(11*a));
            return fade(blend(0x3f3733,0x928372,dust),
                .87f+.08f*sinf(37*a)+.041f*sinf(t*48-2.2f*sinf(a)));
        },FUR);
        for(int i=0;i<25;i++){
            float a=rng.range(0,TAU),d=rng.range(.06f,.36f);
            auto l=V3{cosf(a),0,-sinf(a)}*.00054f;
            geo::tube(m,{{zone(a,0)+l,.0009f},{zone(a+.013f,d*.52f)+l,.00088f},
                       {zone(a-.011f,d)+l,0}},FUR,5,i%4?0x2b211b:0xb7a889);
        }
    }
    // Paired elastic heels and the frog beneath the lifted foot.
    for(float s:{-1.f,1.f}){
        geo::tube(m,{{{s*.022f,.038f,-.033f},.018f},{{s*.020f,.037f,-.054f},.019f},
                    {{s*.017f,.042f,-.063f},.011f},{{s*.013f,.045f,-.068f},0}},FUR,16,0x41332a);
        if(!goat)geo::tube(m,{{{s*.017f,.002f,-.041f},.007f},{{s*.010f,.002f,-.013f},.009f},
                    {{s*.004f,.003f,.039f},.002f}},FUR,9,0x2b211d);
    }
    for(int i=0;i<173;i++){
        float a=i*2.398f, x=.036f*cosf(a),s=sinf(a);
        V3 p{x,.083f+.020f*s+.006f*cosf(5*a),.038f*s-.011f};
        geo::tube(m,{{p*.72f+Y*.037f,.0011f},{p,.0015f},{p+V3{x*.22f,rng.range(-.033f,-.009f),s*.013f-.006f},0}},
                  FUR,4,fade(0x443a30,rng.range(.59f,1.4f)));
    }
    return m;
}

// Leg pieces include both ends of the joint. Section centres follow
// the original bones. Reaching a planted foot changes knee and pastern
// flexion without sweeping the toe along the paving.
V3 bone(bool forelimb,float side,float y) {
    auto h=forelimb?read(fore,y):read(rear,y);
    return {axle(forelimb,side)*(1-.34f*ease(.51f,1.14f,y)),y,
            h.x+stance(forelimb,side)*ease(.885f,.106f,y)};
}
constexpr float jointY[]={.060f,.160f,.444f,.775f};
Mesh limb(bool front,bool goat,int part) {
    Mesh m;
    float lo[]={.026f,.125f,.402f},hi[]={.196f,.486f,.865f};
    Rng rng(rootSeed+part+front*6);
    loft(m,30,38,[&](float a,float v){
        float y=mix(lo[part],hi[part],v);
        auto s=front?read(fore,y):read(rear,y);
        float t=-sinf(a);
        float w=s.y*(1-.17f*bump(t+.50f,.24f)*ease(.56f,.21f,y));
        float mass=goat?.84f+.16f*ease(.49f,.80f,y):1;
        float roll=.42f+.58f*ease(0,.095f,std::min(v,1-v));
        auto p=bone(front,1,y);
        return p+V3{cosf(a)*w,0,t*s.z}*(mass*roll*(1+.021f*cosf(5*a)));
    },[&](V3 p,float,float){return pelt(p,goat);},FUR);
    hair(m,rng,7900,goat?.027f:.019f,[&](V3 p){return V3{0,-1,-.16f-.42f*bump(p.y-.18f,.079f)};});
    if(part==1){
        auto p=bone(front,1,.19f);
        for(int i=0;i<169;i++){
            float x=rng.range(-.030f,.030f),y=rng.range(-.013f,.024f);
            V3 r=p+V3{x,y,-.027f+.014f*sq(x/.03f)};
            geo::tube(m,{{r,.0012f},{r+V3{0,-.033f,-.015f},.002f},
                         {r+V3{x*.27f,-rng.range(.052f,.091f),-.023f},0}},FUR,4,
                         fade(0x362922,rng.range(.60f,1.41f)));
        }
    }
    return m;
}
Affine bridge(V3 a,V3 b){
    auto y=b-a;
    auto z=normalize(cross(X,y));
    return {cross(normalize(y),z),y,z,a};
}
struct Travel {
    float advance=0,lift=0,roll=0;
};
struct Walk {
    bool goat,stairs;
    float swing(float t)const{
        // One forward walk on the landing, then a pause before backing.
        float sec=t*(8.f/TAU);
        return std::min(sec,8-sec);
    }
    int order(float side,bool front)const{
        return front?(side<0?0:2):(side<0?3:1);
    }
    Travel leg(float t,float side,bool front)const{
        if(stairs){
            float u=(swing(t)-.592f-order(side,front)*.676f)/.624f;
            // Roll off the toe before the swing, extend the limb, then
            // lower from heel to toe before taking the weight.
            float h=sq(sinf(PI*saturate(u)));
            float angle=.62f*ease(-.22f,.28f,u)*ease(.631f,.27f,u)
                      -.219f*ease(.55f,.83f,u)*ease(1.19f,.76f,u);
            return {.338f*(ease(.031f,.945f,u)-.5f),.083f*h,angle};
        }
        float l=goat?.094f:.082f;
        float c=cosf(t+(front?.35f:-1.14f)+(side>0?PI:0));
        float u=ease(.832f,1,c);
        return {l*u,.073f*4*u*(1-u),.274f*4*u*(1-u)};
    }
    Affine back(float t)const{
        float sec=swing(t);
        float sway=stairs?sinf(PI*(sec-.47f)/1.352f):sinf(t);
        float tilt=stairs?cosf(PI*(sec-.31f)/.676f):cosf(2*t+.3f);
        float active=stairs?ease(.25f,.82f,sec)*ease(3.84f,3.16f,sec):.56f;
        float advance=stairs?.338f*(ease(.315f,3.56f,sec)-.5f):.025f*sinf(t);
        float drop=stairs?.025f:goat?.014f:.026f;
        float roll=stairs?.102f:goat?.065f:.098f;
        return translate({active*(goat?.036f:.049f)*sway,-.014f+active*drop*tilt+.004f*sinf(3*t),advance})*
             about({0,.956f,.02f},rotZ(-.009f-roll*active*sway)*rotX((goat?.024f:.044f)*active*tilt)*
             rotY(.024f*active*cosf(t*4-.26f)));
    }
};
bool survey();
void legs(PathPose& d,Walk g,float hz,float phase,Tint c,MeshId foot,float side,
          const MeshId limbId[2][3]){
    auto f=d.f;
    for(bool front:{false,true}){
        V3 p{axle(front,side),g.stairs?.0035f:0,(front?.410f:-.486f)+stance(front,side)};
        auto plant=[&](float z) {
            auto bed=f*translate(p+Z*z)*rotY(side*(g.goat?.096f:.066f));
            if(g.goat) {
                bed=bed*scale({.87f,1,.88f});
                bed.p.y=ground(bed.p.x,bed.p.z)-.0008f;
                auto ht=[](V3 q){return ground(q.x,q.z);};
                bed.x.y=(ht(bed.p+bed.x*.048f)-ht(bed.p-bed.x*.048f))/.096f;
                bed.z.y=(ht(bed.p+bed.z*.064f)-ht(bed.p-bed.z*.064f))/.128f;
            }
            return bed;
        };
        auto solePose=[&](Travel u){
            auto bed=inverse(f)*plant(u.advance);
            auto pivot=V3{0,-.007f,u.roll>0?.070f:-.052f};
            return translate(Y*u.lift)*bed*about(pivot,rotX(u.roll));
        };
        auto pins=[&](float t){
            auto u=g.leg(t,side,front);
            auto upper=point(g.back(t),bone(front,side,jointY[3]));
            auto h=solePose(u);
            V3 first=point(h,{0,.060f,-.008f});
            float compression=ease(.05f,-.028f,upper.y-.775f)*ease(.035f,.001f,u.lift);
            float angle=(front?.29f:.41f)+.71f*u.roll+.21f*compression+.062f*cosf(3*t)+1.07f*u.lift;
            V3 fetlock=first+V3{-.003f*side,.104f*cosf(angle),-.104f*sinf(angle)};
            V3 mid=mix(fetlock,upper,.462f);
            mid.z+=front?.032f+1.35f*u.lift+.021f*compression:-.063f-.91f*u.lift-.018f*compression;
            mid.x+=side*(.014f+.146f*u.lift);
            return std::array<V3,4>{first,fetlock,mid,upper};
        };
        auto footId=d.w.s.placementCount();
        d.moving(foot,[&](float t){return solePose(g.leg(t,side,front));},480,hz,phase,g.goat?0xc7ada3:WHITE);
        if(survey()){
            auto& scene=d.w.s;
            auto before=scene.time;
            float drift=0,reach=0,air=0;
            // Compare the lowest part of the actual horn against the
            // supporting plane through stance, toe-off and landing.
            // Use every low vertex in the placed BLAS, including the
            // heel bevel. On the verge this is a local tangent test.
            float deepest=100.f,highest=-100.f;
            std::vector<V3> rimPoints;
            auto lowPoints=[&](auto&& self,uint32_t node)->void{
                auto box=scene.blas[node];
                if(box.lo.y>.018f)return;
                if(!box.count){self(self,box.first);self(self,box.first+1);return;}
                for(unsigned i=0;i<box.count;i++){
                    auto& tri=scene.tris[box.first+i];
                    for(auto p:{tri.a,tri.a+tri.e1,tri.a+tri.e2})
                        if(p.y<.018f)rimPoints.push_back(p);
                }
            };
            lowPoints(lowPoints,scene.placementInstance(footId).root);
            std::sort(rimPoints.begin(),rimPoints.end(),[](V3 a,V3 b){
                return a.x!=b.x?a.x<b.x:a.z!=b.z?a.z<b.z:a.y<b.y;
            });
            rimPoints.erase(std::unique(rimPoints.begin(),rimPoints.end(),[](V3 a,V3 b){
                return a.x==b.x&&a.y==b.y&&a.z==b.z;
            }),rimPoints.end());
            int count=0;
            for(int frame=0;frame<FILM_FRAMES;frame++){
                scene.time=frame/float(FILM_FPS);
                float angle=fmodf(scene.time*TAU*hz+phase,TAU);
                auto u=g.leg(angle,side,front);
                auto leg=inverse(scene.placementInstance(footId).inv);
                auto base=plant(u.advance);
                auto rim=point(leg,{0,-.007f,.024f});
                auto expected=point(base,{0,-.007f,.024f});
                air=std::max(air,rim.y-expected.y);
                reach=std::max(reach,u.advance);
                if(u.lift>.00001f)continue;
                auto local=inverse(base)*leg;
                float penetration=1e5f;
                for(auto p:rimPoints)penetration=std::min(penetration,point(local,p).y);
                penetration=penetration*base.y.y+(g.stairs?.0035f:g.goat?-.0008f:0.f);
                deepest=std::min(deepest,penetration);
                highest=std::max(highest,penetration);
                if(fabsf(u.roll)>.00001f)continue;
                ++count;
                drift=std::max(drift,length(rim-expected));
            }
            scene.time=before;
            std::cerr<<(g.stairs?"landing":g.goat?"verge":"market")<<" x "<<p.x<<" z "<<p.z
                <<" samples on ground "<<count<<" max planted error mm "<<drift*1000
                <<" lift mm "<<air*1000<<" step mm "<<reach*(g.stairs?2000:1000)
                <<" low vertices "<<rimPoints.size()<<" bearing under roll mm "<<deepest*1000
                <<" to "<<highest*1000<<"\n";
        }
        for(int j=0;j<3;j++) {
            auto rest=inverse(bridge(bone(front,1,jointY[j]),bone(front,1,jointY[j+1])));
            d.moving(limbId[int(front)][j],[&](float t){
                auto v=pins(t);
                return bridge(v[j],v[j+1])*scale({side,1,1})*rest;
            },480,hz,phase,c);
        }
    }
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
        float k=1.035f+.164f*bump(z-.237f,.239f)+.061f*bump(z-.439f,.12f);
        float y=p.x+p.z*sinf(a)*k-.032f*bump(z-.309f,.232f);
        return V3{p.y*cosf(a)*k*(1-.22f*sinf(a)+.04f*cosf(7*a-z*4)),y,z};
    },[=](V3 p,float,float){
        auto c=blend(0x975f33,0xbe9058,ease(.38f,.04f,p.z));
        return blend(c,0xfcebb6,ease(-.071f,-.139f,p.y));
    },FUR);
    hair(m,rng,11500,.044f,[](V3 p){return V3{0,-.67f-.22f*cosf(60*p.x),-.72f};});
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
        geo::ellipsoid(iris,{}, {.013f,.012f,.022f},CERAMIC,24,12,0x22120d);
        geo::ellipsoid(iris,{.010f,0,0},{.0042f,.0091f,.0151f},CERAMIC,22,10,goat?0xd68231:0x582c11);
        geo::ellipsoid(iris,{.0131f,0,0},{.0017f,.0025f,.0135f},CERAMIC,20,10,0x040305);
        geo::append(m,iris,{u,w,v,e});
        for(float top:{-1.f,1.f}){
            Knots lid;
            for(int i=0;i<=22;i++){
                float t=i/11.f-1;
                auto center=e+v*(.028f*t)+w*(.012f*top*(1-sq(t))-.002f*t)+u*(.0095f-.016f*sq(t));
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
    hair(m,rng,28000,.020f,[](V3 p){return V3{-.62f*signNZ(p.x),.79f,.24f};});
    for(float s:{-1.f,1.f}){
        Knots ridge;
        for(int q=0;q<=24;q++){
            float t=q/24.f;
            auto p=read(cut,t);
            ridge.push_back({{p.y*s,t*(goat?.184f:.289f),p.x+.014f*sinf(PI*t)},.001f+.003f*sinf(PI*t)});
        }
        geo::tube(m,ridge,FUR,7,0x422d1d);
    }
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
constexpr V3 leadEye{.139f,-.044f,.291f};
// Three plies share a transported transverse frame. Reparameterise the
// static turns by arc length so the lay continues round a small eye.
void cable(Mesh& m,Points path,float radius=.008f){
    V3 x=normalize(cross(Y,path[1]-path[0]));
    std::array<Knots,3> strands;
    float len=0;
    for(size_t i=0;i<path.size();i++){
        auto tangent=normalize(path[std::min(i+1,path.size()-1)]-path[i?i-1:0]);
        x=normalize(x-tangent*dot(tangent,x));
        auto y=cross(tangent,x);
        if(i)len+=length(path[i]-path[i-1]);
        for(int j=0;j<3;j++){
            float a=TAU*(len/.052f+j/3.f);
            strands[j].push_back({path[i]+(x*cosf(a)+y*sinf(a))*radius*.48f,radius*.52f});
        }
    }
    for(auto& p:strands)geo::tube(m,p,ROPE,7,0xf5e3bd);
}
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
    cable(m,spline({leadEye,{.114f,-.035f,.287f},{.095f,-.025f,.283f},{.073f,-.018f,.284f},
         {.067f,-.032f,.285f},{.074f,-.044f,.287f},{.094f,-.047f,.29f},
         {.119f,-.047f,.289f},{.138f,-.045f,.290f}},6),.0068f);
    for(int i=0;i<10;i++){
        float u=i/9.f;
        loop(m,{.109f+.031f*u,-.041f-.003f*u,.289f+.002f*u},
             Y*(.0124f-.0041f*u),Z*(.0092f-.0008f*u),.00203f,ROPE,0xae714b,17);
    }
    return m;
}


constexpr float handYaw=-.33f;

const V3 alongGrip=rotY(handYaw).x;
constexpr float gripRun=.075f;

constexpr int leadParts=44;
using Drape=std::array<V3,leadParts+1>;
// Three points at the hand keep the last 27 mm horizontal in the sleeve.
// Resample the hanging span by length. Each link carries the same twist
// and keeps its share of the length as the head moves.
Drape reins(V3 start,V3 pinch,float lengthPaid){
    Drape p;
    float lo=0,hi=.41f;
    constexpr int n=96;
    V3 q[n+1];
    float len[n+1]={};
    for(int pass=0;pass<16;pass++){
        float sag=.5f*(lo+hi);
        for(int i=0;i<=n;i++){
            float v=i/float(n);
            V3 end=pinch-alongGrip*.033f;
            auto hung=[&](float u){return mix(start,end-alongGrip*.032f,u)-Y*(4*sag*u*(1-u));};
            q[i]=hung(v);
            if(v>.897f){
                float u=(v-.897f)/.103f;
                V3 a=hung(.897f),b=a+(end-alongGrip*.032f-start+Y*(4*sag*.794f))*(.103f/3);
                V3 c=end-alongGrip*.027f;
                q[i]=mix(mix(mix(a,b,u),mix(b,c,u),u),mix(mix(b,c,u),mix(c,end,u),u),u);
            }
            if(i)len[i]=len[i-1]+length(q[i]-q[i-1]);
        }
        if(len[n]+.033f>lengthPaid)hi=sag;else lo=sag;
    }
    int j=1;
    for(int i=0;i<=leadParts;i++){
        float target=(len[n]+.033f)*i/leadParts;
        while(j<n&&len[j]<target)j++;
        p[i]=target>=len[n]?pinch-alongGrip*(len[n]+.033f-target):
             mix(q[j-1],q[j],(target-len[j-1])/(len[j]-len[j-1]));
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
    cable(m,spline({pinch,grip,e-alongGrip*.021f,e,e+alongGrip*.043f-Y*.027f,e+alongGrip*.056f-Y*.114f,
        e+alongGrip*.022f-Y*.242f+f*.011f,e+alongGrip*.037f-Y*.363f+f*.031f,
        e+alongGrip*.030f-Y*.395f+f*.047f},24));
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
    for(int i=0;i<3;i++){
        loft(m,9,9,[=](float a,float t){
            float z=t*1.15f-.075f;
            float r=.00416f,theta=TAU*(i+z)/3.f;
            return V3{r*cosf(a)+.00384f*cosf(theta),r*sinf(a)+.00384f*sinf(theta),z};
        },solid(0xf5e3bd),ROPE);
    }
    return m;
}

// The wool pad lies against the actual barrel profile. A girth keeps
// the two curved trees square to the spine. Lashings on each horn lead
// to the slings that pass under the bottom of each loaded hamper.
V3 padding(float angle,float z,float depth=0){
    auto a=read(barrel,z);
    float c=cosf(angle),s=sinf(angle);
    float w=a.y*(1-.095f*c+.008f*cosf(36*z+2*c)*bump(z,.36f));
    float imprint=(.017f*bump(z+.243f,.067f)+.020f*bump(z-.137f,.069f))*ease(.301f,.553f,c);
    float loaded=depth-imprint;
    return {(w+loaded)*s,a.x+(a.z+loaded)*c,z};
}
constexpr float yokes[]={-.243f,.137f};
Mesh rig(){
    Mesh m;
    Rng rng(rootSeed+115);
    Points cloth;
    for(int i=0;i<=28;i++)for(int j=0;j<=42;j++){
        float a=-1.837f+3.674f*j/42,z=mix(-.327f,.220f,i/28.f);
        float roll=bump(fabsf(a)-1.064f,.134f);
        float l=.036f+.0037f*cosf(19*a+z*27)+.0029f*sinf(78*z+2*a)+.009f*roll;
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
        girth.push_back(padding(a,.137f,-.004f+.057f*ease(2.34f,1.07f,std::min(a,TAU-a))));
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
              {.309f,.856f,u},{.337f,.805f,u},{.381f,.786f,u},{.546f,.786f,u},
              {.626f,.798f,u},{.650f,.853f,u},{.661f,1.091f,u},{.671f,1.206f,u},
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
// Packed grain is broad at the floor and shoulders. Above the grain
// a few diagonal folds deepen into the ties. One frayed mouth falls
// over towards the shoulder, the other is turned down against the rim.
Mesh grain(bool tall){
    Mesh m;
    Rng rng(rootSeed+(tall?252:274));
    constexpr Section cloth[]={
        {0,{.104f,.143f,0}},{.05f,{.124f,.173f,.003f}},
        {.33f,{.139f,.189f,.005f}},{.63f,{.144f,.190f,.007f}},
        {.76f,{.129f,.168f,.012f}},{.87f,{.093f,.109f,.014f}},
        {.963f,{.051f,.057f,.009f}},{1,{.035f,.035f,.004f}},
        {1.053f,{.042f,.046f,.007f}},{1.16f,{.093f,.077f,.016f}}
    };
    float height=tall?.602f:.529f;
    auto centre=[&](float t){
        float u=ease(.62f,1,t),lip=ease(1,1.16f,t);
        return V3{.018f*u+.051f*lip,height*t-(tall?.035f:.108f)*lip,
                  (tall?.043f:-.056f)*u+(tall?-.086f:.071f)*lip};
    };
    auto shape=[&](float a,float t){
        auto sec=read(cloth,t);
        float phi=a+.128f*sinf(3*a+t*6)+.21f*cosf(a*2)+.41f*(t-1);
        float fold=sec.z*(.89f*sinf(8*phi)+.34f*sinf(13*phi+.733f)+.33f*cosf(4*phi));
        float dart=.006f*sinf(41*t+3*sinf(a*3))*bump(t-.75f,.216f);
        float lip=ease(1,1.16f,t);
        return centre(t)+V3{cosf(a)*(sec.x+fold+dart),
          .007f*sinf(5*a+t*7)*bump(t-.77f,.19f)+lip*(.034f*cosf(a-.6f)+.012f*sinf(a*5)),
          -sinf(a)*(sec.y+fold+dart)*(.97f-.43f*lip)};
    };
    loft(m,97,85,[&](float a,float t){return shape(a,1.16f*t);},
        [&](V3,float a,float t){
            auto color=tall?0xeeb967:0xf8d79f;
            return fade(color,rng.range(.85f,1.f)*(.95f+.05f*sinf(13*a+23*t)));
        },FABRIC,false);
    // The cloth turns in under the cord, closing the throat over
    // the grain. Gather its loose edge in short irregular pleats.
    loft(m,56,11,[&](float a,float v){
        auto edge=shape(a,1.018f);
        auto cap=centre(1.012f)+Y*(.008f*sinf(14*a)*bump(v-.43f,.48f)-.009f*v);
        return mix(edge,cap,.989f*v);
    },solid(0xb88b47),FABRIC);
    for(int j=0;j<3;j++)
        loop(m,centre(1)+Y*((j-1)*.006f),X*.041f,Z*.041f,.0039f,ROPE,0x8e571f);
    auto p=centre(1)+X*.041f;
    cord(m,{p+Z*.022f,p+Y*.012f,p+X*.013f,p-Y*.011f,p+Z*.011f,p+X*.039f-Y*.008f,
        p+X*.067f-Y*.054f,p+X*.086f-Y*.097f},.0034f,ROPE,0x8e571f);
    Knots edge;
    for(int i=0;i<=156;i++)edge.push_back({shape(TAU*i/156,1.16f),.0023f});
    geo::tube(m,edge,FABRIC,6,0xfdc891);
    return m;
}

void donkey(World& w,const std::vector<Anchor>& sites){
    if(sites.empty())return;
    PathPose d{w,{}};
    auto trunk=d.mesh(ass,body(false)),foot=d.mesh(ass,hoof(false)),crest=d.mesh(ass,mane(false));
    MeshId parts[2][3];
    for(int k=0;k<2;k++)for(int j=0;j<3;j++)parts[k][j]=d.mesh(ass,limb(k,false,j));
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
        float hz=steps?.125f:.175f,phase=steps?0.f:2.92f;
        Walk g{false,steps};
        auto chin=[&](float t){return g.back(t)*muzzle(t+(steps?-.462f:0));};
        d.moving(trunk,[&](float t){return g.back(t);},480,hz,phase,fur);
        for(float side:{1.f,-1.f}){
            legs(d,g,hz,phase,fur,foot,side,parts);
            for(bool front:{false,true})for(float mark:{-1.f,1.f}){
                V3 p{axle(front,side),steps?.0035f:0.f,(front?.410f:-.486f)+stance(front,side)};
                p.z+=steps?.169f*mark:.041f*(1+mark);
                sole(w.s,f*translate(p)*rotY(.066f*side),steps?"potters.stair":"agora.earth");
            }
            d.moving(ears,[&](float t){
                float v=.17f+.39f*bump(cosf(2*t+side),.36f)+.09f*sinf(t*3+side);
                return chin(t)*translate({side*.056f,.079f,-.071f})*rotZ(-side*v)*
                    rotX(-.78f+.193f*sinf(t+side))*rotY(side*(.56f+.73f*cosf(t+.7f*side)))*
                    scale({1,1+side*(steps?.051f:-.023f),1});
            },480,hz,phase,fur);
            auto mirror=scale({side,1,1});
            auto load=f*mirror*translate(hamper);
            auto first=w.s.placementCount();
            w.s.place(wicker,load,INHERIT,side<0?0xffdec6:WHITE);
            w.s.place(packing,load);
            w.s.place(slingId,f*mirror);
            if(steps)goods.place(props::Item::Jar,load*translate(Y*.007f)*rotY(.16f*side)*
                          scale({.84f,1.04f,.86f}),"animals.jars",side>0?55:37);
            else w.s.place(d.mesh("animals.sacks",grain(side>0)),load*translate(Y*.007f));
            // Pivot through both lashings. The basket, sling and cargo
            // share a pendulum arc, lagging the roll of the back.
            for(unsigned id=first;id<w.s.placementCount();id++){
                Affine rest=inverse(f)*inverse(w.s.placementInstance(id).inv);
                auto inv=inverse(rest);
                Cycle keys;
                for(int i=0;i<480;i++){
                    float t=TAU*i/480;
                    float drive=steps?sinf(PI*(g.swing(t)-1.04f)/1.352f):.71f*cosf(2*t-.412f);
                    float ang=side*(.062f+side*.011f)+drive*(.089f+side*.012f);
                    auto fall=about({side*.370f,1.247f,-.053f},rotZ(ang));
                    if(w.s.label(id)=="animals.sacks"){
                        Affine lean;
                        // Lateral slip and compression grow from zero
                        // at the basket floor to a maximum at the tie.
                        lean.y={.042f*side*drive, .977f+.021f*sinf(2*t-.09f),
                                .056f*sinf(t*2+.707f+side)};
                        keys.push_back(inv*g.back(t)*fall*rest*lean);
                        continue;
                    }
                    keys.push_back(inv*g.back(t)*fall*rest);
                }
                w.s.animate(id,keys,hz,phase);
            }
        }
        d.moving(saddle,[&](float t){return g.back(t);},480,hz,phase);
        d.moving(crest,[&](float t){return g.back(t)*nape;},480,hz,phase,fur);
        d.moving(head,chin,480,hz,phase,fur);
        auto headPlacement=w.s.placementCount();
        d.moving(bridleId,chin,480,hz,phase);
        d.moving(switchEnd,[&](float t){
            float arc=sinf(2*t+.72f)*(.19f+.39f*sq(sinf(t+.2f)))+.08f*sinf(5*t);
            return g.back(t)*translate({0,1.060f,-.648f})*
                      rotZ(arc)*rotX(.22f*sq(sinf(t*2))+.043f);
        },480,hz,phase,fur);
        auto firstSegment=w.s.placementCount();
        std::vector<Drape> curves;
        for(int i=0;i<480;i++){
            auto a=point(chin(TAU*i/480),leadEye);
            curves.push_back(reins(a,pinch,steps?.608f:.762f));
        }
        for(int i=0;i<leadParts;i++){
            Cycle keys;
            for(auto& k:curves)keys.push_back(align(k[i],k[i+1]));
            w.s.animate(w.s.place(cordId,f),keys,hz,phase);
        }
        d.place(line,tether(grip,pinch));
        surveyLead(w.s,headPlacement,firstSegment,point(f,pinch));
        if(steps){
            d.cam("balance",{-2.121f,.93f,-.489f},{0,.776f,.027f},46);
            d.cam("stride",{-1.546f,.367f,-.047f},{0,.331f,.003f},43);
            d.cam("four",{-1.31f,.267f,.418f},{-.087f,.180f,.379f},28);
            d.cam("trail",{-.785f,.201f,-1.163f},{.013f,.186f,-.446f},31);
            d.cam("fingers",grip+V3{.338f,-.054f,.438f},grip,22);
            d.cam("pair",{1.554f,1.069f,-2.554f},{.387f,.876f,.199f},42);
            d.cam("follow",{.177f,1.075f,-3.067f},{.376f,.85f,.203f},41);
            d.cam("cross",{-1.290f,.952f,2.871f},{.214f,.898f,.429f},46);
            d.cam("clasp",grip+V3{-.096f,.163f,.394f},grip-alongGrip*.042f,23);
            d.cam("pull",{.489f,1.37f,1.984f},{.328f,1.f,1.12f},39);
            d.cam("heel",{.61f,.116f,-.839f},{.13f,.159f,-.51f},41);
            d.cam("sling",{-.995f,.426f,-.243f},{-.392f,.879f,-.056f},33);
            d.cam("tree",{-.591f,1.59f,.353f},{-.254f,1.182f,.083f},33);
            d.cam("jars",{.489f,2.36f,-.684f},{.421f,1.097f,-.012f},32);
            d.cam("stair-face",{.05f,1.54f,-4.4f},{.28f,.82f,.14f},29);
            d.cam("stair-oblique",{1.69f,1.36f,-2.79f},{.238f,.841f,.199f},40);
            d.cam("stair-join",{.50f,.24f,-1.32f},{0,.164f,-.442f},29);
            d.cam("stair-detail",{1.37f,1.82f,-.73f},{.413f,1.073f,-.051f},39);
        } else {
            w.view("animals-knot",{-2.932f,16.154f,57.382f},{-2.986f,16.022f,57.735f},23);
            w.view("animals-knot-side",{-2.764f,16.01f,57.442f},{-2.981f,16.025f,57.740f},22);
            d.cam("earing",{.631f,1.519f,1.557f},{.081f,1.391f,.911f},48);
            d.cam("cinch",{-.561f,.434f,.571f},{-.181f,.773f,.143f},31);
            d.cam("coronet",{-.538f,.128f,.607f},{-.116f,.107f,.368f},34);
            d.cam("donkey-face",{-3.962f,1.048f,-.184f},{0,.858f,.366f},29);
            d.cam("donkey-oblique",{-2.636f,1.17f,3.068f},{.16f,.847f,.163f},35);
            d.cam("donkey-join",{-1.0f,.227f,1.029f},{0,.248f,.435f},28);
            d.cam("donkey-detail",{-.697f,1.393f,2.001f},{0,1.298f,.983f},43);
            d.cam("lead-face",{3.027f,1.065f,-2.342f},{.28f,.839f,.464f},33);
            d.cam("lead-oblique",{-1.41f,1.14f,4.76f},{.307f,.837f,.65f},32);
            d.cam("lead-join",grip+V3{-.207f,.16f,.464f},grip,22);
            d.cam("lead-detail",{.46f,1.204f,1.439f},{.12f,1.083f,1.069f},25);
            d.cam("grain",{.942f,1.808f,-.728f},{.474f,1.361f,-.061f},29);
            d.cam("bags",{.215f,1.871f,-1.53f},{0,1.251f,-.053f},32);
            d.cam("pack-face",{-1.616f,1.184f,-.053f},{0,.992f,-.052f},45);
            d.cam("pack-oblique",{1.214f,2.192f,-.497f},{0,1.073f,-.07f},43);
            d.cam("pack-join",{-.825f,.262f,-.07f},{-.233f,.738f,.09f},32);
            d.cam("pack-detail",{-.825f,1.655f,-.501f},{-.462f,1.285f,-.136f},34);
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
        float size=rng.range(.023f,.053f),bend=rng.range(.14f,.89f),tilt=rng.range(-.34f,.67f);
        Points leaf;
        float width=rng.range(.0086f,.0154f);
        Knots vein;
        for(int i=0;i<=9;i++){
            float q=i/9.f;
            float rotate=q*tilt+.32f*sinf(PI*q);
            V3 p=root+size*(q*v+Y*(.129f*q-bend*sq(q))+x*.24f*sinf(PI*q));
            for(int k=-3;k<=3;k++){
                float l=k/3.f;
                leaf.push_back(p+(.00018f+width*(1+.14f*cosf(29*q+l))*powf(fmaxf(0,sinf(PI*q)),.85f))*
                    (x*(l*cosf(rotate))+Y*(.32f*fabsf(l)+l*sinf(rotate))));
            }
            vein.push_back({p+Y*.00036f,.0005f-.00033f*q});
        }
        geo::sheet(m,7,10,leaf,.00054f,LEAF,fade(j%2?0xabbb43:0x7b9d24,rng.range(.49f,.94f)));
        geo::tube(m,vein,LEAF,5,0xdac17b);
    }
}
constexpr Label forage="animals.browse";
Mesh sprig(){
    Mesh m;
    Rng rng(rootSeed+362);
    // The exposed end breaks towards the lower lip, below the nares.
    leaves(m,{-.044f,-.026f,.430f},{-.256f,-.115f,.413f},rng);
    cord(m,{{.013f,-.023f,.448f},{-.042f,-.024f,.431f},{-.084f,-.031f,.421f}},.0028f,LEAF,0xebcd8e);
    return m;
}
Mesh herbage(){
    Mesh m;
    Rng rng(rootSeed+367);
    for(int i=0;i<14;i++){
        float a=rng.range(0,TAU),r=rng.range(.072f,.174f);
        V3 u{cosf(a),0,sinf(a)};
        leaves(m,u*.018f-Y*.027f,u*r+Y*rng.range(.048f,.113f),rng);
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
                if(q.x<rock.lo.x-.112f||q.z<rock.lo.z-.102f||
                   q.x>rock.hi.x+.112f||q.z>rock.hi.z+.102f)continue;
                rough+=6.1f*std::max(0.f,rock.hi.y-a.y-h[leg]-.007f);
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

// A long ruff crosses the shoulder crease. Its roots move half as far
// as the jaw above them and pass under the shorter hairs on the neck.
Mesh ruff(){
    Mesh m;
    Rng rng(rootSeed+338);
    loft(m,46,30,[&](float a,float t){
        float h=sinf(a);
        float r=.104f+.112f*sinf(.48f+PI*.84f*t);
        return V3{r*cosf(a)*(1-.11f*h),r*h*1.31f-.029f,-.238f+t*.587f};
    },[&](V3 p,float,float){
        return blend(0xcf9e61,0x956136,ease(-.17f,.22f,p.z));
    },FUR);
    hair(m,rng,13900,.041f,[](V3 p){return V3{.21f*signNZ(p.x),-.81f,-.47f};});
    return m;
}
void goats(World& w){
    PathPose d{w,{}};
    auto bodyId=d.mesh(caprine,body(true)),foot=d.mesh(caprine,hoof(true));
    auto neckId=d.mesh(caprine,mane(true)),skull=d.mesh(caprine,face(true));
    auto collar=d.mesh(caprine,ruff());
    MeshId parts[2][3];
    for(int k=0;k<2;k++)for(int j=0;j<3;j++)parts[k][j]=d.mesh(caprine,limb(k,true,j));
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
        Walk g{true,false};
        auto look=[&](float t){return g.back(t)*goatHead(t);};
        d.moving(bodyId,[&](float t){return g.back(t);},480,hz,start,c[j]);
        for(float side:{-1.f,1.f}) {
            legs(d,g,hz,start,c[j],foot,side,parts);
            d.moving(earId,[&](float t){
                return look(t)*translate({side*.085f,.046f,-.024f})*
                    rotZ(-side*(1.72f+.39f*bump(sinf(3*t+side),.41f)))*
                    rotY(side*.652f)*rotX(-.66f+.21f*cosf(t*4))*scale({1.08f,1.28f,1});
            },240,hz,start,c[j]);
        }
        d.moving(collar,[&](float t){
            return g.back(t)*translate(grazePivot)*rotX(.439f-.656f*ease(.19f,.936f,cosf(t)));
        },240,hz,start,c[j]);
        d.moving(neckId,[&](float t){return g.back(t)*browse(t)*scale({1,1,1.304f});},240,hz,start,c[j]);
        d.moving(skull,look,240,hz,start,c[j]);
        d.moving(horn,[&](float t){return look(t)*scale({1,1-j*.13f,1-j*.13f});},240,hz,start);
        d.moving(beard,[&](float t){
            return look(t)*about({0,-.05f,.295f},rotX(-.89f+.4f*ease(.19f,.936f,cosf(t))+.055f*cosf(8*t))*
                scale({1,1-.18f*j,1}));
        },240,hz,start,c[j]);
        d.moving(brush,[&](float t){return g.back(t)*translate({0,1.032f,-.656f})*
               rotZ(.35f*sinf(t*5)*sq(cosf(2*t)))*rotX(.18f*cosf(6*t));},240,hz,start,c[j]);
        constexpr V3 caught{-.044f,-.026f,.430f};
        auto bitten=[&](float t){return look(t)*about(caught,rotY(.147f*cosf(13*t))*
                       rotZ(-.18f+.35f*sinf(6*t))*rotX(.223f*sinf(9*t)));};
        d.moving(mouthful,bitten,240,hz,start);
        auto crop=point(f,point(goatHead(PI),{0,-.021f,.445f}));
        crop.y=groundHeight(crop);
        w.s.place(greens,translate(crop)*rotY(-.61f*j));
        // Pull the rooted stalk up to the lower lip before the tip
        // breaks off. The cut end springs back after the bite. Three
        // short side shoots bend with the stem carrying them.
        auto foot=crop-f.x*.307f-f.z*.031f;
        foot.y=groundHeight(foot)-.008f;
        auto base=point(inverse(f),foot);
        auto grip=[&](float t){return point(look(t),caught);};
        auto curve=[&](float t,float u){
            float contact=ease(1.324f,1.758f,t)*ease(5.418f,5.046f,t);
            auto sprout=base+V3{.176f,.262f,-.017f};
            sprout.x+=.039f*sinf(33*(t-5.046f))*bump(t-5.046f,.57f);
            auto reach=mix(sprout,grip(clamp(t,1.764f,5.046f)),contact);
            float tension=ease(.184f,.352f,reach.y-base.y);
            return mix(base,reach,u)+V3{-.039f,.129f,-.019f}*(sinf(PI*u)*(1-.83f*tension));
        };
        for(int i=0;i<6;i++){
            Mesh twig;
            Rng rng(rootSeed+611+i);
            geo::tube(twig,{{{0,-.002f,0},.007f-i*.00061f},{{0,.080f,0},.0065f-i*.00058f}},
                      GRASS,8,0xbfa755);
            if(i%2==1)leaves(twig,{0,.014f,0},{.089f,.073f,i==3?.066f:-.056f},rng);
            d.moving(d.mesh(forage,std::move(twig)),[&](float t){
                auto p=curve(t,i/6.f),q=curve(t,(i+1)/6.f);
                V3 axis=normalize(q-p),x=normalize(cross(axis,Z));
                return Affine{x,(q-p)/.078f,cross(x,axis),p};
            },480,hz,start);
        }
        if(j==0){
            d.cam("nibble",{-.602f,.268f,1.043f},{-.068f,.200f,.872f},36);
            d.cam("chew",{-.658f,1.196f,1.59f},{-.039f,1.274f,1.136f},44);
            auto p=V3{-223.17f,18.352f,47.27f};
            w.view("animals-lane",{-224.79f,19.537f,53.132f},p,43);
            w.view("animals-way",{-216.62f,20.493f,52.997f},p+Z*2,46);
            d.cam("goat-face",{-3.159f,1.002f,.226f},{0,.752f,.147f},35);
            d.cam("goat-oblique",{-4.618f,2.586f,3.067f},{.113f,.71f,-2.58f},38);
            d.cam("goat-join",{-.90f,.367f,.411f},{-.043f,.134f,.39f},38);
            d.cam("cloven",{.847f,.344f,.687f},{.048f,.131f,.449f},31);
            for(int fr:{53,57,60,63,67,73,83}){
                auto bite=grip(start+TAU*hz*(fr/30.f));
                d.cam("lip"+std::to_string(fr),bite+V3{-.441f,.099f,.295f},bite-X*.076f,37);
            }
            d.cam("goat-detail",{-1.062f,.546f,1.456f},{0,.514f,.837f},59);
            d.cam("browse-face",{-3.452f,1.126f,.763f},{0,.897f,.196f},40);
            d.cam("browse-oblique",{-1.204f,1.061f,1.918f},{0,.568f,.97f},48);
            d.cam("browse-join",{-.884f,.307f,1.413f},{-.044f,.224f,.889f},37);
            d.cam("browse-detail",{-.781f,.268f,.988f},{-.056f,.211f,.839f},30);
        } else if(j==1){
            d.cam("horn-face",{-2.63f,1.72f,1.32f},{0,.91f,.24f},47);
            d.cam("horn-oblique",{-1.404f,1.825f,1.56f},{0,1.421f,.991f},45);
            d.cam("horn-join",{-1.18f,1.526f,1.312f},{0,1.382f,1.001f},44);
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
    float station=length(a-b);
    float lean=(.21f+.41f*cosf(33*a.x+9*b.z))*(primary?1.71f:1);
    auto spine=[&](float t){
        return mix(a,b,t)+up*(arch*4*t*(1-t))-side*(lean*width*t*t);
    };
    loft(m,14,19,[&](float angle,float t) {
        float u=cosf(angle),v=sinf(angle);
        float w=width*(.032f+.968f*powf(std::max(0.f,sinf(PI*t)),primary?.47f:.36f));
        w*=1-.081f*sinf(37*t+33*a.x)*ease(.651f,1,t)*u;
        float skew=(1-.17f*u+.073f*t);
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
    Knots shaft;
    for(int j=0;j<=17;j++) {
        float t=j/17.f;
        float r=clamp(.0081f*station,.00063f,.00182f);
        shaft.push_back({spine(t)+up*(.00122f-.00053f*t),r*(.94f-.88f*t)});
    }
    geo::tube(m,shaft,FUR,5,pattern>4?0x827c7a:0xecdfcc);
}
// Several interleaved rows of the carpal fan turn through fractions
// of the wrist angle. Vanes overlap above and below the wrist pad.
constexpr V3 elbow{.057f,.024f,.032f}, wrist{.355f,.055f,.061f};
Mesh alula(float part){
    Mesh m;
    float k=part-.5f;
    for(float s:{1.f,-1.f})for(int i=-3;i<=3;i++){
        float side=float(i)/3;
        V3 root=wrist+V3{.009f*i+.113f*k,.006f*s+.002f*side,.009f-.012f*sq(side)};
        V3 tip=wrist+V3{.013f*i+.194f*k+.019f,-.023f+.011f*s-.012f*side+.005f*cosf(7*k+2*i),
                         -.132f+.066f*(k+side*.27f)+.017f*sq(side)+.009f*sinf(i*4)};
        feather(m,root,tip,.014f,.006f*s,s>0?1:0,.91f+.08f*side);
        feather(m,root+Y*(s*.005f)-X*.008f,mix(root,tip,.71f)+Y*(s*.007f),
                 .011f,.007f*s,s>0?1:0,.93f-.08f*side);
    }
    if(part==.5f){
        loft(m,28,21,[](float a,float t){
            float r=sqrtf(fmaxf(0,1-sq(1.97f*(t-.5f))));
            return wrist+V3{.072f*(2*t-1),.0121f*r*sinf(a),.002f-.042f*r*cosf(a)};
        },solid(0xc3cada),PIGMENT);
        for(int i=0;i<4;i++)
            feather(m,wrist+V3{-.047f+.009f*i,.004f,.032f},
                      wrist+V3{.066f+.009f*i,.010f,.048f-.020f*i},.014f,.012f,1,.73f);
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
    // Lay shingled breast feathers over the fine down. Roots follow
    // the breast sections, with a little space under each rounded lip.
    for(int i=0;i<163;i++){
        float a=2.407f*i,head=rng.range(-.115f,.129f);
        float len=rng.range(.026f,.047f),width=rng.range(.006f,.011f);
        loft(m,9,11,[&](float theta,float v){
            float z=head-v*len;
            auto h=read(back,z);
            float r=sqrtf(1-sq((v-.5f)*1.98f));
            float u=a+width*r*cosf(theta)/h.y;
            auto radius=-.004f+.008f*ease(0,.89f,v)+.00066f*r*sinf(theta);
            return V3{cosf(u)*(h.y+radius),h.x+sinf(u)*(h.z+radius),z};
        },solid(fade(sinf(a)>.48f?0xa3abc0:0xfffcf4,rng.range(.89f,.99f))),PIGMENT);
    }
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
    }
    return m;
}
// The tarsus swings forward on approach. Open webbing rotates
// independently at the ankle and planes against the sea before takeoff.
constexpr V3 hock{.030f,-.039f,-.091f}, toes{.036f,-.034f,-.166f};
Mesh footOfBird(bool leg){
    Mesh m;
    if(leg) {
        auto leg=spline({hock+Z*.036f,hock,hock-Y*.0006f-Z*.019f,
             mix(hock,toes,.52f)-X*.0007f,mix(hock,toes,.88f),toes},6);
        Knots bone;
        for(int j=0;j<int(leg.size());j++) {
            float u=float(j)/(leg.size()-1);
            float r=.0046f+.00184f*bump(u-.971f,.129f)+.0064f*ease(.37f,.015f,u);
            bone.push_back({leg[j],r+.00017f*cosf(104*u)});
        }
        geo::tube(m,bone,PIGMENT,14,0xe69424);
        for(int i=11;i<27;i+=2)
            loop(m,leg[i],X*.00466f,Y*.00466f,.00033f,PIGMENT,0xc67824,12);
    }else{
        V3 foot=toes;
        Points web;
        for(int i=0;i<=12;i++)for(int j=-8;j<=8;j++){
            float t=i/12.f,v=j*.125f;
            float scallop=sq(sinf(PI*v));
            web.push_back(foot+V3{v*(.0034f+.020f*t+.004f*sinf(t*PI)),-.0027f*sq(cosf(PI*v))*t-.006f*t+.003f*sinf(t*PI),
                          -t*(.057f-.009f*fabsf(v)-.011f*scallop+.003f*v)});
        }
        geo::sheet(m,17,13,web,.0014f,PIGMENT,0xf3b73d);
        for(int j=0;j<17;j+=8){
            V3 tip=web[204+j];
            geo::tube(m,{{foot,.0033f},{mix(foot,tip,.44f),.0026f},
                       {mix(foot,tip,.71f),.00228f},{tip,.00189f}},PIGMENT,8,0xd9821d);
            geo::tube(m,{{tip,.0019f},{tip-Y*.001f-Z*.003f,.0011f},{tip-Y*.004f-Z*.0045f,0}},HAIR,5);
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
        if(hand)return wrist+V3{-.034f+.268f*t,.002f-.027f*t-.009f*t*t,.002f-.082f*powf(t,1.76f)};
        return V3{.031f+.348f*t,.018f+.039f*t+.015f*sinf(t*PI),.024f+.036f*t-.031f*sinf(t*PI)};
    };
    loft(m,24,33,[&](float a,float t){
        float weight=hand?(.89f-.862f*t)*(.12f+.88f*ease(0,.166f,t)):(1.26f-.59f*t)*ease(1.056f,.851f,t);
        return front(t)+V3{0,sinf(a)*( .020f+.009f*cosf(a))*weight,-cosf(a)*.068f*weight};
    },[](V3,float a,float){return sinf(a)<0?0xfff7e9:0x94a7c3;},PIGMENT);
    // Several rows of short, arched median coverts cross the
    // leading edge of the arm, hiding the moving carpal seam.
    if(!hand)for(int i=0;i<21;i++){
        float t=i*.045f+.047f;
        V3 p=front(t);
        for(float s:{1.f,-1.f}){
            float depth=(1.26f-.59f*t)*s;
            auto root=p+V3{-.013f,.009f*depth,.035f};
            auto tip=p+V3{.038f+.008f*cosf(19*t),.024f*depth,-.044f+.014f*sinf(16*t+s)};
            feather(m,root,tip,.014f,s*.013f,s>0?1:0,rng.range(.87f,.96f));
        }
    }
    // Scapulars overlap the wing root and slide over the side of the
    // breast. Short contour feathers close the underarm below them.
    if(!hand)for(float s:{-1.f,1.f}){
        for(int i=0;i<9;i++){
            float t=i/8.f;
            float station=.024f+.379f*t;
            auto p=front(station)+V3{0,.009f*s,.023f+.005f*sinf(i*3.05f)};
            V3 tip={.041f+.184f*t,.008f-.008f*t+.021f*s,-.129f-.012f*t+.009f*sinf(i*2.25f)};
            feather(m,p,tip,.018f,.018f*s,s>0?1:0,rng.range(.88f,.99f));
            feather(m,p+Z*.008f,mix(p,tip,.713f+.074f*cosf(6*t))+Y*.008f*s,.016f,.019f*s,s>0?1:0,.93f);
        }
    }
    int count=hand?10:16;
    for(int i=0;i<count;i++){
        float t=i/float(count-1);
        V3 root=front(t),tip;
        if(hand){
            tip={.321f+.427f*powf(t,.86f),.01f-.057f*t,-.15f+.118f*powf(t,2.09f)};
        }else{
            tip={.008f+.354f*t,-.008f+.015f*t,-.164f+.019f*t-.033f*sinf(PI*t)};
        }
        tip.z+=rng.range(-.005f,.005f);
        feather(m,root,tip,hand?.0324f:.0198f,.011f,hand?i+1:1,rng.range(.832f,.97f));
        for(float side:{1.f,-1.f}){
            V3 start=root+V3{0,side*(hand?.009f*(1-t):.023f-.011f*t),.015f};
            auto finish=mix(root,tip,rng.range(.614f,.697f))+Y*(side*.011f);
            feather(m,start,finish,hand?.024f:.020f,side*.010f,side>0?1:0,.99f);
            auto a=start-Y*.003f*side+Z*.009f;
            feather(m,a,mix(a,finish,rng.range(.466f,.685f))+Y*(side*.009f),hand?.019f:.016f,
                    side*.009f,side>0?1:0,rng.range(.80f,.957f));
            auto small=start+Z*(.025f*(1-t))-Y*(side*.004f);
            auto end=mix(small,finish,rng.range(.29f,.51f))+Y*(side*.008f);
            feather(m,small,end+X*.009f,.0165f,side*.006f,side>0?1:0,rng.range(.83f,.997f));
        }
    }
    return m;
}

// In the open reach at Z 425 the seabed, breakwater shelter and
// boat wakes drop out of swellAt. Keep its gravity modes and harmonic
// here as a host-side height probe for the webbed feet and their wash.
float openSea(V3 p,float time){
    float h=0;
    auto wave=[&](float x,float z,float amp,float bias){
        h+=amp*sinf(x*p.x+z*p.z+bias-sqrtf(9.81f*sqrtf(x*x+z*z))*time);
    };
    wave(-.083f,-.157f,.071f,1.74f);
    wave( .125f,-.196f,.051f,4.19f);
    wave(-.152f,-.316f,.108f,1.37f);
    wave( .219f,-.427f,.081f,4.14f);
    wave(-.226f,-.381f,.046f,4.81f);
    wave(-.504f,-.516f,.052f,5.01f);
    wave( .892f,-.144f,.038f,2.53f);
    wave(-.035f,-1.22f,.037f,.571f);
    wave(-1.37f, .734f,.021f,3.99f);
    wave(-.707f,-2.02f,.019f,2.98f);
    wave( 2.27f,-1.68f,.013f,4.75f);
    wave(-3.93f,-1.62f,.009f,1.54f);
    wave( .903f,-5.87f,.006f,3.76f);
    h+=.805f*(h*h-.018f);
    wave(-1.08f,-3.91f,.0127f,3.46f);
    wave( 4.71f,-2.71f,.0093f,.77f);
    wave( .48f,-8.23f,.0062f,5.46f);
    return h;
}
struct Air {
    Affine body;
    float stroke,drive,recovery,tail,brake;
    Affine foot(float s,bool leg)const{
        auto f=body*scale({s,1,1})*about(hock,rotX(-1.873f*brake));
        return leg?f:f*about(toes,rotX(-.889f*brake+.124f*brake*drive));
    }
    Affine wing(float s,float part)const{
        auto f=body*scale({s,1,1})*about(elbow,rotZ(stroke)*rotX(.061f*drive-.088f*brake));
        float hinge=part*(1-part);
        if(part)f=f*about(wrist,rotZ(part*(-.191f-.507f*drive-.211f*recovery+.08f*brake)
                          +hinge*(.186f*stroke+.26f*drive))*
                          rotY(part*(.322f*recovery-.093f*brake)-.31f*hinge*drive)*
                          rotX(part*(-.149f*drive-.10f*brake)-hinge*.316f*recovery));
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
    // The outermost gull brakes into the swell, just dips its webs
    // south of the harbour mouth, then lifts from the same tangent.
    float arrival(float u)const{
        return outer&&i==4?ease(.167f,.022f,fabsf(sinf(.5f*u))*2):0;
    }
    V3 route(float a)const{
        float u=a-offset();
        float distance=fabsf(sinf(.5f*u))*2;
        bool alight=outer&&i==4;
        float r=outer?82+2.81f*i:59+3.067f*i;
        float curve=alight?u-.907f*sinf(u)*ease(.707f,.011f,distance):u;
        float swell=sinf(3*curve+.54f*i);
        constexpr V3 breeze{-.47f,0,-.88f};
        float y=-1.17f*i+1.489f*swell+.62f*cosf(5*curve-.24f*i);
        if(alight)y=mix(.119f-centre().y,y,ease(.020f,.801f,distance));
        return V3{(outer?-1:1)*r*sinf(curve),y,
                 (outer?1:-1)*r*(outer?.987f:.743f)*cosf(curve)}+breeze*(2.45f*swell);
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
        float brake=arrival(a-offset());
        float flare=ease(.33f,.97f,brake);
        auto frame=translate(route(a)-Y*(.016f*gain*sinf(beat-.21f)*(1-brake)))*
            rotY(yaw)*rotX(mix(tilt-.028f+.024f*push,-.181f,brake))*rotZ(bank*(1-brake));
        if(brake>0){
            auto contact=centre()+point(frame,{0,-.108f,-.047f});
            frame.p.y+=brake*openSea(contact,a*period()/TAU);
            frame.p.y+=.007f*brake*sinf(beat);
        }
        return {frame,mix(stroke,.785f+.369f*sinf(beat),flare),push*(1-brake)-.22f*brake*cosf(beat),fold*(1-flare),
            .047f*push+.089f*sinf(12*a-.61f)+.148f*brake,brake};
    }
};
// A little bow wave thrown outwards by each web. Along an arc in
// plan the cross-section turns over at its thin outer edge. The two
// lower crests behind it radiate away from earlier points of contact.
Mesh curl(){
    Mesh m;
    Points surface;
    Knots broken;
    for(int i=0;i<=42;i++){
        float t=i/42.f,a=mix(-.62f,1.47f,t);
        V3 ray{sinf(a),0,cosf(a)};
        auto p=ray*.033f-Z*(.132f*t*t);
        float h=sinf(t*PI)*(.025f+.006f*sinf(26*t)+.004f*cosf(39*t));
        for(int j=0;j<=12;j++){
            float v=j/12.f;
            float r=.007f*v+.012f*v*v-.009f*sinf(PI*v);
            surface.push_back(p+ray*r+Y*(-.010f+(h+.007f)*sinf(2.82f*v)));
        }
        if(i>7&&i<34)broken.push_back({surface.back(),.0017f+.0009f*sinf(42*t)});
    }
    geo::sheet(m,13,43,surface,.0012f,WATER);
    geo::tube(m,broken,WATER,7,0xe8fbff);
    return m;
}
void wash(PathPose& bird,Flight path){
    constexpr Label spray="animals.spray";
    auto lip=bird.mesh(spray,curl());
    Mesh drop;
    loft(drop,11,13,[](float a,float t){
        float r=.0033f*sqrtf(1-sq((t-.5f)*1.975f))*(1.32f-t*.64f);
        return V3{r*cosf(a),.0088f*(t-.5f),-r*sinf(a)};
    },solid(0xf2faff),WATER);
    auto bead=bird.mesh(spray,std::move(drop));
    auto web=[&](float side,float sec){
        auto f=path.pose(TAU*sec/path.period());
        return path.centre()+point(f.foot(side,false),toes-Z*.024f);
    };
    auto sea=[&](V3 p,float sec){
        p.y=openSea(p,sec);
        return p;
    };
    float centre=path.offset()*path.period()/TAU;
    Rng rng(rootSeed+838);
    for(float s:{1.f,-1.f}){
        for(int k=0;k<3;k++)bird.moving(lip,[&](float a){
            float t=a*path.period()/TAU,start=t-k*.126f;
            float u=clamp(start,centre-.407f,centre+.407f);
            auto p=web(s,u),q=sea(p,t);
            auto nose=web(s,u+.015f)-p;nose.y=0;
            auto z=normalize(nose),x=cross(Y,z)*s;
            float rise=ease(.026f,-.004f,p.y-openSea(p,u))*ease(.12f,.002f,fabsf(u-start));
            q+=x*(.027f*k);
            q=sea(q,t);
            x.y=(openSea(q+x*.055f,t)-openSea(q-x*.055f,t))/.11f;
            z.y=(q.y-openSea(q-z*.13f,t))/.13f;
            return Affine{x*(1+.47f*k),Y*(rise/(1+.8f*k)+.033f),z*(1+.09f*k),
                     q-path.centre()-Y*((1-rise)*.043f)};
        },2592,1/path.period(),0);
        // Each point of spray is born on the advancing web. Use short
        // independent ballistic arcs. Retire below the surface.
        for(int j=0;j<37;j++){
            float launch=centre+rng.range(-.328f,.318f);
            auto foot=web(s,launch);
            auto p=sea(foot,launch);
            if(foot.y>p.y+.009f)continue;
            auto axis=web(s,launch+.017f)-foot;
            axis.y=0;
            auto z=normalize(axis),x=cross(Y,z)*s;
            p+=x*rng.range(.008f,.026f)+z*rng.range(-.017f,.027f);
            float b=rng.range(.52f,1.41f);
            auto velocity=Y*b+x*rng.range(.11f,.531f)+z*rng.range(-.073f,.814f);
            float size=rng.range(.47f,1.14f);
            bird.moving(bead,[&](float a){
                float time=a*path.period()/TAU;
                float dt=time-launch;
                float life=2*b/9.81f;
                float u=clamp(dt,0,life);
                float f=ease(-.023f,.018f,dt)*ease(life+.034f,life-.032f,dt);
                V3 q=p+velocity*u-Y*(4.905f*u*u);
                q.y+=f*(openSea(q,launch+u)-p.y)-.117f*(1-f)-.82f*ease(.22f,.6f,fabsf(dt));
                float r=size*(.08f+.92f*f);
                return translate(q-path.centre())*rotZ(.22f-.56f*u)*scale({r,r*(1+fabsf(b-9.81f*u)),r});
            },2592,1/path.period(),0);
        }
        if(survey())for(int fr:{105,108,111,124,133,136,139,146,156,159,162}){
            auto p=web(s,fr/30.f);
            std::cerr<<"web "<<s<<" at "<<fr<<" water "<<openSea(p,fr/30.f)<<" clearance mm "
                     <<1000*(p.y-openSea(p,fr/30.f))<<"\n";
        }
    }
}
void gulls(World& w){
    PathPose bird{w,{}};
    auto centre=bird.mesh(gull,gullBody()),tail=bird.mesh(gull,fan());
    auto pads=bird.mesh(gull,footOfBird(false)),bones=bird.mesh(gull,footOfBird(true));
    auto inner=bird.mesh(gull,alula(.25f)),cover=bird.mesh(gull,alula(.5f)),outerRow=bird.mesh(gull,alula(.75f));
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
        for(float s:{-1.f,1.f}){
            animate(bones,[&](Air a){return a.foot(s,true);});
            animate(pads,[&](Air a){return a.foot(s,false);});
            for(float part:{0.f,.25f,.5f,.75f,1.f}){
                auto mesh=part==0?arm:part==1?hand:part<.4f?inner:part>.6f?outerRow:cover;
                animate(mesh,[&](Air a){return a.wing(s,part);});
            }
        }
        if(outer && i==4)wash(bird,path);
        if(survey() && outer && i==4) {
            float high=100.f,low=100.f;
            for(int n=0;n<1944;n++){
                auto a=path.pose(TAU*n/1944);
                for(float side:{-1.f,1.f}){
                    auto b=bird.f*a.foot(side,false);
                    low=std::min(low,point(b,toes).y);
                    high=std::min(high,point(bird.f*a.wing(side,1),{.748f,-.047f,-.032f}).y);
                }
            }
            std::cerr<<"Outer gull lowest ankle "<<low<<" m lowest wingtip "<<high<<" m above datum\n";
        }
        if(!outer||(i!=0&&i!=4))continue;
        auto track=[&](std::string name,V3 eye,V3 aim,float fov,float time){
            float angle=TAU*time/path.period();
            auto frame=bird.f*path.pose(angle).body;
            Camera c;
            c.eye=point(frame,eye);c.target=point(frame,aim);c.vfov=fov;c.lighting=1;
            c.velocity=c.targetVelocity=(path.route(angle+.001f)-path.route(angle-.001f))*
                                           (TAU/(.002f*path.period()));
            w.s.addCamera("animals-"+name,c);
        };
        if(i==4){
            for(int frame:{105,108,111,124,133,136,139,146,156,159,162,189}){
                auto name=std::to_string(frame);
                track("water"+name,{-1.728f,.507f,1.084f},{0,.19f,0},38,frame/30.f);
                track("touch"+name,{-.405f,.101f,.136f},{-.004f,-.099f,-.068f},26,frame/30.f);
            }
            continue;
        }
        track("gull-face",{1.026f,.424f,1.817f},{0,0,0},30,0);
        track("gull-oblique",{-.515f,1.751f,-.412f},{0,0,0},47,0);
        track("gull-join",{-.584f,.731f,.373f},{-.313f,.041f,-.021f},42,0);
        track("gull-detail",{.392f,.16f,.451f},{0,.047f,.186f},26,0);
        track("plumage-face",{.062f,1.124f,.429f},{.003f,0,.022f},65,0);
        track("plumage-oblique",{.574f,-1.263f,.41f},{0,.016f,-.006f},67,0);
        track("plumage-join",{.157f,-.39f,-.466f},{0,-.042f,-.143f},35,0);
        track("plumage-detail",{.674f,.621f,-.263f},{.553f,.009f,-.041f},43,0);
        for(int frame:{3,6,9,12,18,23,31,44,58,72}){
            track("wrist"+std::to_string(frame),{.502f,.617f,.368f},{.344f,.052f,-.018f},45,frame/30.f);
            track("axil"+std::to_string(frame),{.402f,-.671f,-.328f},{.336f,.057f,-.031f},43,frame/30.f);
            track("wing"+std::to_string(frame),{.774f,.204f,1.821f},{0,.081f,.024f},38,frame/30.f);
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
    for(int i:{0,108,215,504,540,575,576,648,719,1656,1764})
        w.s.addCamera("animals-f"+std::to_string(i),sampleFilm(i));
}
const WorldModule module{"animals",99,build};
} // namespace
} // namespace polis
