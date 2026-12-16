// Melanthos. The west half of the port is a cut into the shore, the
// cargo berth a pile-borne extension of the eastern arm.
#include "architecture.hpp"
#include "cameras.hpp"
#include "geom.hpp"
#include "props.hpp"
#include "terrain.hpp"
#include "world.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace polis {
namespace {
using namespace geo;
using Label = std::string_view;
using Item = props::Item;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr uint32_t seed=0x57a7e005;
constexpr float deck=1.50f, pitch=.085f, angle=PI/12;
const Affine bank=translate({-130,.05f,150})*rotY(angle);
const Affine down=bank*Affine{X,Y,Z-Y*pitch,{}};
constexpr Label quay="harbour.quay", stair="harbour.steps", arms="harbour.moles",
    toe="harbour.armour", ways="harbour.slip", hall="harbour.shed",
    cover="harbour.roof", berth="harbour.berth", pile="harbour.piles",
    tie="harbour.bollard", coil="harbour.coil", shade="harbour.awning",
    net="harbour.net", hang="harbour.mending", freight="harbour.freight",
    crate="harbour.crates", bale="harbour.bales", basket="harbour.baskets";

Tint fade(Tint t,float v) { return tint(untint(t)*v); }
V3 at(float x,float z) { return {x,deck,z}; }
float rail(float x) { return 226+(145-x)*24.f/102; }
V3 way(float s,float y,float t) { return point(down,{s,y,t}); }
Affine grain(V3 a,V3 b,V3 up=Y) {
    V3 y=normalize(b-a);
    if(fabsf(dot(y,up))>.999f) up=Z;
    V3 x=normalize(cross(y,up));
    return {x,y,cross(x,y),(a+b)*.5f};
}
template<class F>
void divisions(Rng& rng,float a,float b,float step,F f) {
    int n=std::max(1,int(std::round((b-a)/step)));
    float c=a;
    for(int i=0;i<n;i++) {
        float d=i+1==n?b:mix(a,b,(i+rng.range(.80f,1.20f))/n);
        f(c,d); c=d;
    }
}

// A dressed stone has level beds. Along each arris the chisel can take a
// deeper bite. Salt breaks the thin lip at one corner and exposes the
// darker section beneath it. The largest variation is on the sea face.
Mesh dressing(uint32_t id,bool paving) {
    Mesh m; Rng rng(id);
    constexpr int spans=11,count=spans*4;
    std::array<V3,count> ring[6];
    const float height=paving?.18f:.53f;
    const V3 tangent[]={X,Z,-X,-Z};
    float notch=rng.range(.4f,3.8f), sideLoss=rng.range(.5f,3.7f);
    float corners[4];
    for(float& a:corners) a=rng.range(.010f,.049f);
    for(int i=0;i<count;i++) {
        int d=i/spans;
        V3 u=tangent[d],v=tangent[(d+3)%4];
        float t=(i%spans)/float(spans-1);
        if(i%spans && i%spans+1!=spans) t+=rng.range(-.033f,.033f);
        float s=mix(-.50f+corners[d],.50f-corners[(d+1)%4],t);
        float a=saturate(1-10*fabsf(notch-(d+t)));
        float c=saturate(1-7*fabsf(sideLoss-(d+t)));
        V3 p=u*s+v*(.50f-rng.range(0,.005f));
        float scuff=rng.range(.008f,.021f)+rng.range(.018f,.075f)*a, spall=rng.range(.012f,.042f)*c;
        ring[0][i]=p*.97f;
        ring[1][i]=p+Y*rng.range(.009f,.031f)-v*(spall*.5f);
        ring[2][i]=p+Y*height*rng.range(.33f,.58f)-v*(spall+rng.range(-.003f,.005f));
        ring[3][i]=p+Y*(height-scuff)-v*rng.range(0,.004f);
        ring[4][i]=p*(1-scuff*.86f)+Y*(height-scuff*.26f);
        ring[5][i]=p*(1-scuff*1.85f)+Y*height;
    }
    for(int i=0;i<count;i++) {
        int k=(i+1)%count;
        m.tri({},ring[0][i],ring[0][k],LIMESTONE);
        for(int j=0;j<5;j++) {
            auto a=ring[j],b=ring[j+1];
            Tint t=fade(j==0?0xbaa997:j<3?0xe2dcd7:WHITE,rng.range(j==2?.91f:.85f,1));
            auto normal=[&](int q,int h){
                int l=(q+count-1)%count,r=(q+1)%count;
                V3 v=ring[std::min(5,h+1)][q]-ring[std::max(0,h-1)][q];
                V3 u=ring[h][r]-ring[h][l];
                return normalize(cross(v,u));
            };
            auto tri=[&](V3 p,V3 q,V3 r,V3 u,V3 v,V3 w){
                V3 n=normalize(cross(q-p,r-p));
                auto soft=[&](V3 d){ return dot(n,d)<.45f?n:normalize(d+n*.34f); };
                m.smooth(p,q,r,soft(u),soft(v),soft(w),LIMESTONE,t);
            };
            V3 n0=normal(i,j),n1=normal(i,j+1),n2=normal(k,j+1),n3=normal(k,j);
            tri(a[i],b[i],b[k],n0,n1,n2);
            tri(a[i],b[k],a[k],n0,n2,n3);
        }
        m.tri(Y*height,ring[5][k],ring[5][i],LIMESTONE);
    }
    return m;
}

// Exposed armour stone. Square-edged bedding blocks weather fastest on
// their corners. Two oblique fracture planes bound the intact portions.
Mesh breaker(uint32_t id) {
    Rng rng(id); Mesh m;
    constexpr int n=32,h=18;
    V3 p[h][n],normal[h][n];
    float phase=rng.range(0,TAU), tilt=rng.range(-.24f,.23f), skew=rng.range(-.32f,.36f);
    float angle=rng.range(0,TAU), r0=rng.range(.55f,.84f), r1=rng.range(.65f,.97f);
    V3 shear{cosf(angle),.26f,sinf(angle)},cut{-sinf(angle),-.47f,cosf(angle)};
    for(int i=0;i<n;i++) {
        float a=TAU*i/n;
        V3 rim{cosf(a),0,sinf(a)};
        rim*=.89f/(.29f+.71f*maxcomp(absv(rim)));
        rim*=1+.08f*sinf(3*a+phase)+.055f*cosf(7*a-phase);
        for(int j=0;j<h;j++) {
            float t=saturate((j-2.f)/(h-5)), b=2*t-1;
            float end=j==0||j==h-1?.134f:j==1||j==h-2?.586f:1.f;
            float f=(1-.34f*powf(fabsf(b),4.7f)+.054f*sinf(14.5f*t+3*a+phase))*end;
            V3 u=rim*f+Y*(.81f*b+tilt*rim.x*f+.052f*cosf(3*a+2*t)*end+.063f*(1-end)*b)+X*(skew*b);
            u-=shear*std::max(0.f,dot(u,shear)-r0);
            u-=cut*std::max(0.f,dot(u,cut)-r1);
            float loss=rng.range(-.021f,.023f)*end;
            p[j][i]=u+rim*loss+Y*(end*rng.range(-.023f,.023f));
        }
    }
    for(int j=0;j<h;j++) for(int i=0;i<n;i++)
        normal[j][i]=normalize(cross(p[std::min(j+1,h-1)][i]-p[std::max(j-1,0)][i],
                          p[j][(i+1)%n]-p[j][(i+n-1)%n]));
    V3 south{},north{};
    for(int i=0;i<n;i++) {south+=p[0][i]/n; north+=p[h-1][i]/n;}
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        m.smooth(south,p[0][i],p[0][k],-Y,normal[0][i],normal[0][k],CRAG);
        m.smooth(north,p[h-1][k],p[h-1][i],Y,normal[h-1][k],normal[h-1][i],CRAG);
        for(int j=1;j<h;j++) {
            auto tri=[&](V3 a,V3 b,V3 c,V3 u,V3 v,V3 w){
                V3 t=normalize(cross(b-a,c-a));
                auto soften=[&](V3 e){return dot(t,e)>.51f?normalize(e+t*.37f):t;};
                m.smooth(a,b,c,soften(u),soften(v),soften(w),CRAG,fade(WHITE,rng.range(.88f,1)));
            };
            tri(p[j-1][i],p[j][i],p[j][k],normal[j-1][i],normal[j][i],normal[j][k]);
            tri(p[j-1][i],p[j][k],p[j-1][k],normal[j-1][i],normal[j][k],normal[j-1][k]);
        }
    }
    return m;
}

// Spalls knocked off larger stones have no turned or centred symmetry.
// A common contour is sheared on the bedding planes with irregular facets.
Mesh fragment(uint32_t id) {
    Mesh m; Rng rng(id);
    int n=8+rng.index(6);
    std::array<V3,16> row[6];
    float skew=rng.range(-.29f,.25f),tilt=rng.range(-.23f,.21f);
    for(int i=0;i<n;i++) {
        float a=TAU*(i+rng.range(-.29f,.29f))/n;
        V3 v=V3{cosf(a),0,sinf(a)}*rng.range(.80f,1.04f);
        for(int j=0;j<6;j++) {
            float y=(j-2.5f)*.34f;
            float f=j==0?.56f:j==5?.40f:j==4?.85f:.97f;
            row[j][i]=v*(f*rng.range(.86f,1.13f))+Y*(y+rng.range(-.13f,.13f)+tilt*v.x)+X*(y*skew);
        }
    }
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        m.tri(-Y*.93f,row[0][i],row[0][k],CRAG);
        for(int j=0;j<5;j++) m.quad(row[j][i],row[j+1][i],row[j+1][k],row[j][k],CRAG,
                                           fade(WHITE,rng.range(j<3?.66f:.81f,1)));
        m.tri(Y*.89f,row[5][k],row[5][i],CRAG);
    }
    return m;
}

// Planks and baulks. Run the grain up +Y. A tapering radial split at
// either saw cut opens only on the windward face. Narrow undercut sides
// carry a little tar. Top surfaces remain at the specified tread level.
Mesh board(uint32_t id,float span) {
    Mesh m; Rng rng(id);
    constexpr int n=20;
    std::array<V3,n> row[9];
    const float station[]={0,.003f,.019f,.083f,.42f,.82f,.93f,.998f,1};
    const V3 tangent[]={X,Z,-X,-Z};
    for(int d=0;d<4;d++) {
        V3 u=tangent[d],v=tangent[(d+3)%4];
        float loc=rng.range(-.064f,.064f),extent=rng.range(.078f,.31f);
        bool head=rng.chance(.5f);
        for(int j=0;j<9;j++) {
            int i=d*5;
            float q=station[j],b=rng.range(.003f,.011f)+(j==2&&d==1?.009f:0.f);
            float check=saturate(1-(head?1-q:q)/extent);
            float w=.00065f+.0034f*check;
            float cut=(j==0||j==8)?.005f:0;
            V3 a=Y*((q-.5f)*span)+v*(.125f-cut);
            V3 p=a+u*(loc+rng.range(-.0012f,.0012f));
            row[j][i]=a-u*(.125f-b-cut);
            row[j][i+1]=p-u*w;
            row[j][i+2]=p-v*(check*.024f);
            row[j][i+3]=p+u*w;
            row[j][i+4]=a+u*(.125f-b-cut);
        }
    }
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        m.tri(-Y*(span*.5f),row[0][i],row[0][k],WOOD,0xcac0b4);
        for(int j=0;j<8;j++) {
            bool deep=(i%5==1||i%5==2) && length(row[j][i]-row[j][k])>.006f;
            m.quad(row[j][i],row[j+1][i],row[j+1][k],row[j][k],WOOD,
                   deep?0x6e5745:i%5==4?0xe2d8ce:WHITE);
        }
        m.tri(Y*(span*.5f),row[8][k],row[8][i],WOOD,0xbca693);
    }
    return m;
}

struct Port {
    World& w; Scene& s; arch::Kit roofs; props::Kit goods;
    MeshId rock[23],stone[16],flag[16],wood[13],peg,quarry[25];
    Port(World& v) : w(v),s(v.s),roofs(s),goods(s) {
        Rng g(seed);
        for(auto& id:rock) id=s.addMesh(toe,fragment(g.next()));
        for(auto& id:stone) id=s.addMesh(arms,dressing(g.next(),false));
        for(auto& id:flag) id=s.addMesh(quay,dressing(g.next(),true));
        for(auto& id:wood) id=s.addMesh(pile,board(g.next(),3.4f));
        for(auto& id:quarry) id=s.addMesh(toe,breaker(g.next()));
        Mesh pin;
        lathe(pin,{},{{-.125f,.014f},{.10f,.016f},{.114f,.018f},{.125f,.015f}},
              DARK_WOOD,10);
        slab(pin,{-.0021f,.103f,.013f},{.0021f,.103f,.013f},{.0021f,.131f,.013f},
                 {-.0021f,.126f,.013f},.026f,WOOD,.0007f);
        peg=s.addMesh(pile,std::move(pin));
    }
    void put(MeshId id,Label name,Affine pose,Tint t=WHITE,Mat mat=INHERIT,Motion motion={}) {
        s.place(id,pose,mat,t,motion,name);
    }
    void install(Mesh m,Label name,Affine pose={}) {
        put(s.addMesh(name,std::move(m)),name,pose);
    }
    void pin(Label name,V3 a,V3 b,float r=.016f) {
        put(peg,name,grain(a,b)*scale({r/.016f,length(b-a)*4,r/.016f}));
    }
    void beamAt(Rng& g,Label name,V3 a,V3 b,float width,float h,
                Mat mat=WOOD,V3 up=Y,Tint t=WHITE) {
        put(wood[g.index(13)],name,grain(a,b,up)*scale({width*4,length(b-a)/3.4f,h*4}),
            fade(t,g.range(.65f,1)),mat);
    }
    void lay(Rng& g,Label name,Affine pose,float width,float height,float depth,
             Mat mat=LIMESTONE,Tint tone=WHITE) {
        bool thin=height<.27f;
        MeshId id=(thin?flag:stone)[g.index(16)];
        float f=g.range(.76f,1);
        Tint color=tint(untint(tone)*V3{f,f*g.range(.93f,1.04f),f*g.range(.88f,1.04f)});
        put(id,name,pose*scale({width,height/(thin?.18f:.53f),depth}),color,mat);
    }
    void chips(Rng& g,Label name,V3 p,int count,float length,float width,float size) {
        for(int i=0;i<count;i++) {
            float r=size*g.range(.14f,1);
            V3 a=p+X*g.range(-length,length)+Z*g.range(-width,width)+Y*(r*.084f);
            put(rock[g.index(23)],name,translate(a)*rotY(g.range(0,TAU))*scale({r,r*.27f,r*g.range(.4f,1)}),
                fade(WHITE,g.range(.55f,1)),g.chance(.14f)?TERRACOTTA:LIMESTONE);
        }
    }
    void apron();
    void moles(int sign);
    void slips();
    void pier();
    void posts();
    void awnings();
    void nets();
    void cargo();
    void access();
    void inspection();
};

void Port::apron() {
    // The projecting coping covers the buried break in slope at Z150.
    // The entire paving is cut back on both diagonals of the shipshed.
    Rng g(seed+10);
    for(int sign:{-1,1}) {
        auto edge=[&](float z) {
            return -130.f+((sign<0?-.27f:37.47f)+(z-150)*sinf(angle))/cosf(angle);
        };
        Mesh fit;
        float z=136;
        for(int j=0;j<18;j++) {
            float back=j==17?150:j==16?149.16f:136+.773f*(j+1)+g.range(-.079f,.079f);
            float far=sign*150.f, lip=edge((z+back)*.5f), shoulder=lip+sign*g.range(.9f,1.55f);
            float h=j==17?.39f:.18f;
            // A deeper bed returns the cut into the sloped rock at each side.
            if(sign>0)
                slab(fit,{edge(z),deck,z},{edge(back),deck,back},{shoulder,deck,back},{shoulder,deck,z},
                     2.55f,LIMESTONE,.018f,0xd9c7b2);
            else
                slab(fit,{edge(z),deck,z},{shoulder,deck,z},{shoulder,deck,back},{edge(back),deck,back},
                     2.15f,LIMESTONE,.018f,0xd9c7b2);
            float a=std::min(shoulder,far), b=std::max(shoulder,far);
            divisions(g,a,b,j==17?1.52f:1.26f,[&](float l,float r){
                lay(g,quay,translate({(l+r)*.5f,deck-h,(z+back)*.5f}),r-l-.006f,h,back-z-.005f);
            });
            block(fit,{lip+sign*1.72f,-.37f,(z+back)*.5f},{2.69f,3.45f,back-z},
                  CRAG,.01f);
            z=back;
        }
        if(!fit.tris.empty()) install(std::move(fit),quay);
        // Return the exposed western foot down to the toe of the slip cut.
        float a=std::min(150.f*sign,edge(150)), b=std::max(150.f*sign,edge(150));
        Mesh core;
        block(core,{(a+b)*.5f,-1.935f,148.65f},{b-a,6.06f,2.20f},CRAG);
        install(std::move(core),quay);
        float levels[]={-4.96f,-3.94f,-3.f,-2.21f,-1.34f,-.54f,.16f,.65f,1.11f};
        for(int j=0;j<8;j++) divisions(g,a,b,1.54f,[&](float l,float r){
            float z=150.24f+g.range(-.023f,.028f)+.039f*(7-j);
            lay(g,quay,translate({(l+r)*.5f,levels[j],z-.56f}),
                r-l-.006f,levels[j+1]-levels[j],1.12f,j<6?WET_ROCK:LIMESTONE,j==6?0x9f9887:WHITE);
        });
    }
    // Broad treads laid between projecting cheeks. Two courses continue
    // below water so a tender can beach alongside the bottom stair.
    for(float x:{-10.f,62.f}) {
        Mesh m; Path walk{"steps",{at(x,149.79f)},2.92f};
        for(int i=-1;i<=1;i++) lay(g,stair,translate({x+1.022f*i,1.109f,150.14f}),1.015f,.391f,.276f);
        for(int i=1;i<=11;i++) {
            float y=deck-.163f*i, z=150.28f+.33f*(i-.5f);
            block(m,{x,.5f*(y-5.3f)-.15f,z},{3.07f,5.f+y,.35f},WET_ROCK,.019f);
            divisions(g,-1.53f,1.53f,1.31f,[&](float l,float r){
                lay(g,stair,translate({x+.5f*(l+r),y-.31f,z}),r-l-.005f,.31f,.33f,i>=8?WET_ROCK:LIMESTONE);
            });
            if(y>.1f) walk.points.push_back({x,y,z});
        }
        for(int sign:{-1,1}) for(int j=0;j<4;j++) {
            float top=j<1?deck+.24f:deck+.24f-.42f*j;
            float z=150.5f+j*.98f;
            float cx=x+sign*1.815f;
            for(int k=0;k<10;k++) {
                float y=top-.57f*(k+1);
                lay(g,stair,translate({cx,y,z}),.57f,.57f,.974f,y<0?WET_ROCK:LIMESTONE);
            }
            lay(g,stair,translate({cx,top,z}),.61f,.16f,.978f);
        }
        install(std::move(m),stair);
        w.paths.push_back(std::move(walk));
    }
    for(int i=0;i<125;i++)
        chips(g,quay,at(g.range(-84,148),g.chance(.65f)?g.range(136.3f,141.f):g.range(145.5f,148.8f)),
              12,.64f,.22f,g.range(.012f,.046f));
}

void Port::moles(int sign) {
    Rng g(seed+20+sign);
    V3 knee{145.f*sign,0,sign<0?240.f:226.f},nose=sign<0?V3{-38,0,267}:V3{43,0,250};
    V3 direction=normalize(nose-knee);
    float mitre=fabsf(direction.x)/(1+direction.z);
    for(int reach:{0,1}) {
        V3 axis=reach?direction:Z;
        Affine pose{cross(Y,axis)*float(sign),Y,axis,reach?knee:V3{145.f*sign,0,150}};
        float L=reach?length(nose-knee):knee.z-150;
        auto start=[&](float x) { return reach?-mitre*x:0.f; };
        auto end=[&](float x) { return reach?L:L+mitre*x; };
        Mesh bedding;
        // Continuous packed core under the paving. Angled end cuts meet
        // on the mitre even at the outermost corner of the head.
        auto wedge=[&](float l,float r,float da,float db,float y,float h,Mat mat,float cut=.02f) {
            slab(bedding,{l,y,start(l)+da},{l,y,end(l)-db},{r,y,end(r)-db},{r,y,start(r)+da},
                 h,mat,cut);
        };
        wedge(-4.25f,4.25f,0,reach?.55f:0,1.207f,14.5f,WET_ROCK);
        for(int j=0;j<10;j++) {
            float l=-4.50f+.90f*j,r=l+.90f;
            float a=std::max(start(l),start(r))+1.18f,b=std::min(end(l),end(r))-1.16f;
            slab(bedding,{l,deck,start(l)},{l,deck,a},{r,deck,a},{r,deck,start(r)},.30f,LIMESTONE,.022f);
            slab(bedding,{l,deck,b},{l,deck,end(l)},{r,deck,end(r)},{r,deck,b},.30f,LIMESTONE,.025f);
            divisions(g,a,b,g.range(1.27f,1.65f),[&](float p,float q){
                lay(g,arms,pose*translate({(l+r)*.5f,1.20f,(p+q)*.5f}),.894f,.30f,q-p-.006f);
            });
        }
        for(int side:{-1,1}) {
            for(int j=0;j<15;j++) {
                float top=j<3?1.2f-.54f*j:-.42f-(j-3)*.91f;
                float h=j<3?.54f:.91f;
                float x=side*(4.02f+.04f*j);
                float a=start(x)-.1f,b=end(x)+(reach?-.94f:.10f);
                divisions(g,a,b,j>2?1.88f:1.46f,[&](float p,float q){
                    lay(g,arms,pose*translate({x+g.range(-.028f,.028f),top-h,(q+p)*.5f}),
                        .99f,h,q-p-.008f,j<2?LIMESTONE:WET_ROCK,j==1?0xb1aa9b:WHITE);
                });
            }
            // The exposed side has a battered slope of irregular stone.
            // On the basin side it only starts well below the waterline.
            float a=start(4.5f*side),b=end(4.5f*side);
            for(int j=0;j<11;j++) {
                float x=side*(4.84f+.26f*j);
                float y=-.28f-j*.76f-(side<0?1.17f:0);
                Mesh core;
                block(core,{x-side*.44f,(y-13)*.5f,(a+b)*.5f},{1.14f,y+13,b-a},WET_ROCK,.065f);
                install(std::move(core),toe,pose);
                divisions(g,a,b,.77f+.07f*j,[&](float p,float q){
                    if(y<-2 && ground(point(pose,{x,0,p}).x,point(pose,{x,0,p}).z)>y+1) return;
                    float bulge=(side<0?.55f:1.f)*(.7f+.35f*sinf(.55f*p)+.28f*cosf(1.3f*p));
                    V3 c{x+g.range(-.065f,.14f),y+g.range(-.32f,.12f),(p+q)*.5f};
                    float r=(.74f+g.range(-.18f,.18f))*std::max(.77f,bulge);
                    put(j<2?quarry[g.index(25)]:rock[g.index(23)],toe,pose*translate(c)*rotY(g.range(-.62f,.65f))*rotZ(g.range(-.54f,.54f))
                        *scale({r*1.17f,r*1.05f,(q-p)*.98f}),
                        fade(WHITE,g.range(.61f,1)),j==0&&side>0&&g.chance(.55f)?CRAG:WET_ROCK);
                    if(j==0 && side>0) for(int k=0;k<3;k++) {
                        V3 c2=c+V3{g.range(.25f,.88f),g.range(-.46f,-.06f),g.range(-.6f,.6f)};
                        float t=g.range(.24f,.68f);
                        put(quarry[g.index(25)],toe,pose*translate(c2)*rotY(g.range(0,TAU))*scale({t,t*.9f,t*1.14f}),
                            fade(WHITE,g.range(.58f,1)),WET_ROCK);
                    }
                });
            }
        }
        // Seaward wash wall. Step up around the elbow and towards the head.
        float a=start(3.95f),b=end(3.95f);
        // Runs of fallen blocks thicken the toe of the wall. Build this
        // layer from the seabed upward so that every crown has a footing.
        Rng sea(seed+887+sign+reach*17);
        for(float t=a;t<b;t+=sea.range(.71f,1.28f)) {
            float run=1.1f+.5f*cosf(.23f*t)+.42f*sinf(.38f*t);
            int col=1+int(1.82f*run);
            float swell=(t<a+5||t>b-9)?.57f:0;
            for(int k=0;k<col;k++) {
                float x=5.15f+.75f*k;
                V3 base=point(pose,{x,0,t});
                float crest=1.04f-.35f*k+.24f*sinf(.46f*t)+sea.range(-.32f,.39f)+swell;
                float floor=std::max(ground(base.x,base.z),-1.2f-k*.95f);
                for(float y=crest;y>floor-.12f;) {
                    float r=sea.range(.61f,1.21f);
                    float big=(k==0?.22f:0)+r;
                    V3 centre{x+sea.range(-.27f,.32f),y-.78f*big,t+sea.range(-.32f,.32f)};
                    Tint tone=fade(WHITE,sea.range(.69f,1));
                    Mat mat=y<.31f?WET_ROCK:sea.chance(.39f)?CRAG:LIMESTONE;
                    put(quarry[sea.index(25)],toe,pose*translate(centre)*rotY(sea.range(0,TAU))
                        *rotZ(sea.range(-.64f,.61f))*scale({r*1.05f,big,r*1.16f}),tone,mat);
                    y-=1.14f*big;
                }
            }
        }
        for(int j=0;j<3;j++) {
            float u=j==2?(reach?b-10.6f:b-12.f):a;
            if(j==1&&!reach) u=a+2.8f;
            divisions(g,u,b,1.33f,[&](float p,float q) {
                if(j==1 && p>u+5 && q<b-14 && sinf(p*.42f+sign)>.68f) return;
                float offset=g.range(-.043f,.048f);
                lay(g,arms,pose*translate({3.91f+offset,deck+.43f*j,(p+q)*.5f}),
                    1.11f-.113f*j,.43f,q-p-.008f);
                if(j==2)
                    lay(g,arms,pose*translate({3.91f+offset,2.79f,(p+q)*.5f}),
                        1.08f,g.range(.169f,.241f),q-p-.006f);
            });
        }
        // Timber ladders would rot here. Let the inner face down into
        // the water on short stone flights, away from the mooring leads.
        float landing=reach?21.f:sign<0?37.f:51.f;
        Path stairPath{"steps",{point(pose,{-4.23f,deck,landing})},1.64f};
        for(int i=0;i<11;i++) {
            float x=-4.664f-.328f*i,y=deck-.159f*(i+1);
            block(bedding,{x,(y-11.33f)*.5f,landing},{.328f,10.68f+y,2.64f},WET_ROCK,.034f);
            lay(g,stair,pose*translate({x,y-.331f,landing}),.33f,.331f,1.878f,i<7?LIMESTONE:WET_ROCK);
            if(i<9) stairPath.points.push_back(point(pose,{x,y,landing}));
            for(int q:{-1,1}) {
                lay(g,stair,pose*translate({x,y-.335f,landing+1.136f*q}),.327f,.615f,.387f,
                    i<8?LIMESTONE:WET_ROCK);
            }
        }
        w.paths.push_back(std::move(stairPath));
        if(reach) {
            for(int i=0;i<5;i++)
                lay(g,arms,pose*translate({3.91f,2.36f,a+.69f+i*1.38f}),.88f,.454f,1.371f);
            for(int i=0;i<3;i++)
                lay(g,arms,pose*translate({3.91f,2.79f,a+1+i*1.92f}),1.053f,.21f,1.909f);
        }
        if(reach) {
            for(int j=0;j<15;j++) {
                float top=j<3?1.2f-.54f*j:-.42f-(j-3)*.91f;
                float h=j<3?.54f:.91f;
                divisions(g,-4.54f,4.54f,1.43f,[&](float p,float q){
                    lay(g,arms,pose*translate({(p+q)*.5f,top-h,L-.48f+.045f*j}),
                        q-p-.008f,h,1,j<2?LIMESTONE:WET_ROCK,j==1?0xb1aa9b:WHITE);
                });
            }
            for(int j=0;j<3;j++) divisions(g,-4.4f,3.4f,1.25f,[&](float p,float q) {
                lay(g,arms,pose*translate({(p+q)*.5f,deck+.43f*j,L-.58f}),q-p-.004f,.43f,1.10f-.126f*j);
            });
            // White seamark secured in a packed stone socket.
            lay(g,arms,pose*translate({.25f,2.79f,L-.58f}),1.86f,.39f,.97f);
            lay(g,arms,pose*translate({.25f,3.18f,L-.58f}),1.61f,.39f,.92f);
            lay(g,arms,pose*translate({.25f,3.57f,L-.58f}),1.74f,.16f,.985f);
            lay(g,arms,pose*translate({.25f,3.73f,L-.58f}),.73f,.18f,.71f);
            for(int side:{-1,1})
                lay(g,arms,pose*translate({.25f+1.32f*side,2.79f,L-.58f}),.77f,.43f,.943f);
            Mesh mark;
            lathe(mark,{},{{0,.27f},{.065f,.27f},{.08f,.245f},{.13f,.23f},{.16f,.20f},
                  {1.21f,.161f},{1.236f,.19f},{1.26f,.21f},{1.316f,.21f},{1.35f,.183f},
                  {1.39f,.123f},{1.396f,.028f}},LIMESTONE,14);
            lathe(mark,{},{{.83f,.184f},{.84f,.19f},{1.04f,.18f},{1.05f,.167f}},RED_PAINT,14);
            install(std::move(mark),arms,pose*translate({.25f,3.91f,L-.58f}));
            for(int k=0;k<9;k++) for(int i=-6;i<=6;i++) {
                float r=g.range(.58f,1);
                put(quarry[g.index(25)],toe,pose*translate({i*.68f,-.19f-.72f*k,L+.47f+.29f*k})
                     *rotY(g.range(-.66f,.66f))*scale({r,r*.87f,r*1.4f}),
                     fade(WHITE,g.range(.63f,1)),k==0&&g.chance(.43f)?CRAG:WET_ROCK);
            }
        }
        install(std::move(bedding),arms,pose);
        for(int i=0;i<40;i++)
            chips(g,arms,point(pose,{g.range(2.6f,3.3f),deck,g.range(2,L-2)}),11,.18f,.46f,.046f);
        w.paths.push_back({"quay",{point(pose,{0,deck,0}),point(pose,{0,deck,reach?L-3:L})},3.9f});
    }
}

// Each way falls 85 mm per metre of horizontal run. Transform every
// bearing plane by the same shear so stone piers stand plumb. The two
// rail seats and king plank have precisely the same upper running plane.
void Port::slips() {
    Rng g(seed+30);
    for(int i=0;i<6;i++) {
        float s0=i*6.2f,mid=s0+3.1f;
        w.anchors.push_back({"slip",way(mid,0,0),angle});
        // Dressed strips on packed rock over buried transverse sleepers.
        Mesh core;
        block(core,{0,-2.71f,-13.5f},{6.2f,4.60f,57.f},CRAG,.016f);
        install(std::move(core),ways,down*translate({mid,0,0}));
        for(int j=0;j<6;j++) divisions(g,-42,15,1.56f,[&](float p,float q){
            float x=s0+6.2f*(j+.5f)/6;
            lay(g,ways,down*translate({x,-.675f,(p+q)*.5f}),1.029f,.31f,q-p-.005f,
                q>-.86f?WET_ROCK:LIMESTONE,q<-.86f&&q>-3?0x958c77:WHITE);
        });
        for(int j=0;j<=70;j++) {
            float t=-41+j*.8f;
            beamAt(g,ways,way(mid-2.36f,-.264f,t),way(mid+2.36f,-.264f,t),
                   .265f,.211f,t>-4?DARK_WOOD:WOOD);
            for(float dx:{-1.95f,0.f,1.95f}) {
                for(int side:{-1,1}) {
                    float u=mid+dx+side*((dx==0?.25f:.17f)+.054f);
                    // Oak dogs and wedged vertical pins stay below the sliding face.
                    lay(g,ways,down*translate({u,-.18f,t}),.114f,.126f,.165f,WOOD,0x997550);
                    pin(ways,way(u,-.29f,t),way(u,-.043f,t),.014f);
                }
            }
        }
        for(int j=0;j<14;j++) for(float dx:{0.f,-1.95f,1.95f}) {
            float p=-41+4*j,q=p+4;
            auto plane=down*translate({mid+dx,-.082f,(p+q)*.5f});
            put(wood[g.index(13)],ways,plane*Affine{X*(dx==0?2.f:1.36f),Z*((q-p-.003f)/3.4f),-Y*.656f,{}},
                fade(WHITE,g.range(.68f,.98f)),q>=0?DARK_WOOD:WOOD);
        }
        // Stop block shouldered into two of the sleepers, a timber buffer
        // against the last masonry course and two copper-headed cross pins.
        beamAt(g,ways,way(mid-1.3f,.131f,-40.74f),way(mid+1.3f,.131f,-40.74f),.438f,.339f,DARK_WOOD);
        for(int side:{-1,1}) {
            float u=mid+.88f*side;
            beamAt(g,ways,way(u,-.36f,-41.18f),way(u,.55f,-41.18f),.29f,.48f);
            pin(ways,way(u,.161f,-41.48f),way(u,.161f,-40.5f),.027f);
        }
        // Rear wall retains both the hillside and the end bearing.
        for(int row=0;row<11;row++)
            divisions(g,s0+.27f,s0+5.93f,1.31f,[&](float x,float y){
                lay(g,hall,down*translate({(x+y)*.5f,-.43f+row*.58f,-41.77f}),
                    y-x-.006f,.58f,.63f);
            });
        arch::Roof roof;
        roof.length=42; roof.depth=5.96f; roof.pitch=.326f;
        roof.overhang=.063f; roof.verge=.33f; roof.seed=g.next();
        roof.gable=INHERIT;
        roof.wall=fade(WHITE,g.range(.88f,1));
        roof.tile=tint({g.range(.85f,1),g.range(.76f,.95f),g.range(.67f,.94f)});
        roofs.roof(down*translate({mid,5.95f,-21})*rotY(PI*.5f),cover,roof);
        // Outboard gable string, sloping fascia and ventilating louvres.
        Mesh trim;
        ashlar(trim,{0,5.984f,.025f},{5.94f,.15f,.21f},LIMESTONE,g.next(),.016f);
        // Leave a real opening to circulate air between the louvres.
        for(int sign:{-1,1}) {
            Mesh half;
            slab(half,{.252f,6.038f,.008f},{2.842f,6.038f,.008f},
                  {2.842f,6.124f,.008f},{.252f,6.975f,.008f},.079f,PLASTER,.007f,roof.wall);
            append(trim,half,scale({float(sign),1,1}));
        }
        block(trim,{0,6.135f,-.034f},{.507f,.193f,.079f},PLASTER,.006f,roof.wall);
        block(trim,{0,6.836f,-.034f},{.507f,.283f,.079f},PLASTER,.006f,roof.wall);
        for(float x:{-2.798f,2.798f}) {
            ashlar(trim,{x,5.696f,0},{.458f,.104f,.32f},LIMESTONE,g.next(),.010f);
            beam(trim,{x,6.067f,.035f},{0,6.973f,.035f},.105f,.090f,LIMESTONE,.01f);
            beam(trim,{x,6.002f,.056f},{0,6.899f,.056f},.076f,.035f,RED_PAINT,.003f,0xa06a52);
        }
        for(int j=0;j<4;j++)
            beam(trim,{-.22f,6.28f+j*.101f,.047f},{.22f,6.28f+j*.101f,.047f},
                .086f,.057f,WOOD,.006f,0x927968,{0,1,.5f});
        for(int side:{-1,1}) block(trim,{side*.265f,6.438f,.055f},{.066f,.52f,.096f},WOOD,.008f);
        block(trim,{0,6.705f,.049f},{.678f,.082f,.10f},WOOD,.008f);
        block(trim,{0,6.193f,.063f},{.702f,.074f,.128f},LIMESTONE,.011f);
        install(std::move(trim),cover,down*translate({mid,0,0}));
    }
    // Each shared line carries the two opposing wall plates on one beam.
    // The principal roof frames are on the same 13 centres as these piers.
    for(int line=0;line<7;line++) {
        float x=line*6.2f;
        bool outer=line==0 || line==6;
        for(int j=0;j<=13;j++) {
            float t=-.1f-41.8f*j/13.f;
            for(int k=0;k<10;k++) {
                float h=k==0?.96f:.56f;
                float y=k==0?-.51f:.45f+.56f*(k-1);
                float d=k==0?.54f:.467f;
                lay(g,hall,down*translate({x,y,t}),d,h,k%2?.61f:.67f);
            }
            for(int k=0;k<3;k++)
                lay(g,hall,down*translate({x,5.49f+.081f*k,t}),.49f+.031f*k,.081f,.77f+.15f*k);
            if(j==13) continue;
            float t2=t-41.8f/13.f;
            beamAt(g,hall,way(x,5.827f,t+.09f),way(x,5.827f,t2-.09f),.534f,.25f,DARK_WOOD);
            pin(hall,way(x-.293f,5.81f,t),way(x+.293f,5.81f,t),.029f);
            if(outer) {
                // Ventilate the covered slips through the open strip
                // below the eaves. Raise the sill with the road behind.
                V3 soil=way(x+(line?1.f:-1.f)*1.16f,0,(t+t2)*.5f);
                int n=std::clamp(5+int((ground(soil.x,soil.z)-soil.y)*.74f),4,10);
                if(j%4==3) n=10;
                for(int k=0;k<n;k++) {
                    float y=-.54f+k*.626f;
                    divisions(g,t2+.296f,t-.296f,1.11f,[&](float l,float r){
                        lay(g,hall,down*translate({x,y,.5f*(l+r)}),.405f,.626f,r-l-.004f);
                    });
                }
                if(n<10) {
                    float ledge=-.54f+n*.626f;
                    lay(g,hall,down*translate({x,ledge,(t+t2)*.5f}),.488f,.147f,t-t2-.585f);
                    for(float offset:{.86f,1.60f,2.34f}) {
                        beamAt(g,hall,way(x,ledge+.132f,t-offset),way(x,5.736f,t-offset),
                               .139f,.166f,DARK_WOOD);
                    }
                }
            }
        }
        // A runnel between roofs receives the rain and discharges past
        // the projecting front wall. Channel segments lap downhill.
        if(!outer) for(int j=0;j<56;j++) {
            float t=-42.f+.76f*j;
            Mesh gutter;
            slab(gutter,{-.113f,.159f,0},{-.113f,.159f,.767f},{.113f,.159f,.767f},{.113f,.159f,0},
                 .038f,TERRACOTTA,.004f);
            for(int side:{-1,1}) block(gutter,{.10f*side,.223f,.38f},{.04f,.157f,.773f},TERRACOTTA,.008f);
            install(std::move(gutter),cover,down*translate({x,5.95f,t}));
        }
    }
    // A low kerb and retaining spine protect both loading walks until
    // the retaining edge dives out of sight beside the flooded portion.
    for(float x:{0.f,37.2f}) for(int k=0;k<4;k++) {
        divisions(g,-42,14,1.26f,[&](float l,float r) {
            float y=-1.89f+k*.458f;
            lay(g,ways,down*translate({x,y,(l+r)*.5f}),.53f,.458f,r-l-.006f,
                r>-.25f||k<2?WET_ROCK:LIMESTONE);
        });
    }
}

// Repeated unloading wears a shallow hollow in a flag. The edges do not
// follow courses all the way across the deck. Reworked blocks fit the
// adjacent bedding lines with individual shifts, bruises and flake scars.
Mesh paver(Rng& g,float x,float z,float width,float depth,int row) {
    constexpr int n=48;
    Mesh m;
    V3 ring[9][n];
    auto contour=[&](float dx,float dz) {
        float X0=x+dx,Z0=z+dz;
        float ex=saturate((14.25f-fabsf(X0-126.25f))*3.8f);
        float ez=saturate((3-fabsf(Z0-167))*3.8f);
        return V3{dx+ex*(.091f*sinf(3.1f*Z0+X0)+.047f*cosf(X0*4+1.44f*Z0)),0,
                  dz+ez*(.083f*cosf(X0*1.77f+Z0*2)+.057f*sinf(3.46f*X0-Z0))};
    };
    V3 c=contour(0,0);
    float cut[4],notch[4],roughed[4];
    for(int j=0;j<4;j++) {
        cut[j]=g.range(.041f,.146f);
        notch[j]=g.range(.16f,.71f);
        roughed[j]=g.range(.014f,.057f);
    }
    float y=g.range(.0001f,.0025f);
    float step=row==9?g.range(.001f,.092f):0.f;
    for(int i=0;i<n;i++) {
        int side=i/12;
        float v=(i%12)/11.f;
        if(i%12!=0&&i%12!=11) v+=g.range(-.026f,.026f);
        float u=mix(cut[side],1.f-cut[(side+1)%4],v);
        float x0=side==0?u:side==1?1:side==2?1-u:0;
        float z0=side==3?1-u:side==0?0:side==1?u:1;
        V3 p=contour(width*(x0-.5f),depth*(z0-.5f));
        p.z-=step*z0;
        V3 radial=normalize(p-c);
        float loss=roughed[side]*saturate(1.f-7.f*fabsf(notch[side]-u));
        float rim=g.range(.009f,.024f)+loss;
        float s=g.range(.004f,.011f);
        p-=radial*(s+loss*.21f);
        rim=clamp(rim,.003f,.163f*length(p-c));
        ring[0][i]=p-radial*.013f-Y*.182f;
        ring[1][i]=p-Y*.158f;
        ring[2][i]=p-radial*g.range(-.001f,.006f)-Y*(.081f+loss);
        ring[3][i]=p+Y*(y-rim);
        ring[4][i]=p-radial*(rim*.45f)+Y*(y-rim*.26f);
        ring[5][i]=p-radial*rim+Y*(y+g.range(-.003f,.003f));
        for(int r=6;r<9;r++) {
            float f=.20f+(r-6)*.31f;
            ring[r][i]=mix(p,c,f)+Y*(y+g.range(-.001f,.001f)-f*.001f);
        }
    }
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        m.tri(c-Y*.182f,ring[0][i],ring[0][k],LIMESTONE);
        for(int j=0;j<8;j++) {
            auto normal=[&](int a,int b) {
                V3 q=ring[std::min(8,b+1)][a]-ring[std::max(0,b-1)][a];
                return normalize(cross(q,ring[b][(a+1)%n]-ring[b][(a+n-1)%n]));
            };
            auto tri=[&](V3 p,V3 q,V3 r,V3 u,V3 v,V3 w) {
                V3 d=normalize(cross(q-p,r-p));
                auto blend=[&](V3 h) {return dot(d,h)>.58f?normalize(d*.18f+h):d;};
                Tint t=j<2?0xa09584:j==3?0xd6cebc:j>5?0xfaf9f4:0xf4ebdf;
                m.smooth(p,q,r,blend(u),blend(v),blend(w),LIMESTONE,t);
            };
            V3 a=normal(i,j),b=normal(i,j+1),d=normal(k,j+1),e=normal(k,j);
            tri(ring[j][i],ring[j+1][i],ring[j+1][k],a,b,d);
            tri(ring[j][i],ring[j+1][k],ring[j][k],a,d,e);
        }
        m.smooth(c+Y*(y-.001f),ring[8][k],ring[8][i],Y,Y,Y,LIMESTONE,0xfaf9f4);
    }
    return m;
}

// The return carries flags over a lime bed on close-set oak. Longitudinal
// joists end at the transoms and the inner transom keys into the mole.
void Port::pier() {
    Rng g(seed+40);
    Mesh trunk;
    lathe(trunk,{},{{0,.207f},{.1f,.223f},{.88f,.192f},{1.57f,.197f},{2.57f,.185f},{4,.194f}},
          DARK_WOOD,19);
    MeshId log=s.addMesh(pile,std::move(trunk));
    Mesh growth;
    for(int i=0;i<387;i++) {
        float a=g.range(0,TAU),h=g.range(-.32f,.244f),r=g.range(.006f,.032f);
        if(h>.18f+.04f*sinf(5*a)) continue;
        V3 n{cosf(a),0,sinf(a)},p=n*.191f+Y*h;
        post(growth,p-n*.011f,p+n*(r*.85f),r,r*.59f,WET_ROCK,7,.002f,0x95a478);
        post(growth,p+n*(r*.71f),p+n*(r*.99f),r*.49f,r*.32f,
             g.chance(.42f)?LIMESTONE:WET_ROCK,7,.001f,0xbcc8c1);
    }
    MeshId wash=s.addMesh(pile,std::move(growth));
    constexpr float stride=2.762f;
    for(int j=0;j<=10;j++) {
        float x=112.43f+j*stride;
        for(float z:{164.35f,166.94f,169.55f}) {
            float y=ground(x,z)-.72f;
            put(log,pile,translate({x,y,z})*scale({1,(.651f-y)/4,1}));
            put(wash,pile,translate({x,0,z})*rotY(g.range(0,TAU)));
            beamAt(g,pile,{x,.546f,z-.239f},{x,.546f,z+.239f},.446f,.151f,DARK_WOOD);
            pin(pile,{x-.249f,.553f,z},{x+.249f,.553f,z},.028f);
            // Side fishplates bring the shoulders of the split tie together.
            for(float side:{-1.f,1.f}) {
                float u=x+.192f*side;
                beamAt(g,pile,{u,.387f,z},{u,.876f,z},.065f,.19f,DARK_WOOD);
            }
            pin(pile,{x-.249f,.77f,z},{x+.249f,.77f,z},.024f);
            if(j<10 && z!=166.94f) {
                float k=z+(z>168?.201f:-.201f);
                V3 a{x,.416f,k},b{x+stride,-1.24f,k};
                if(j%2==1) std::swap(a.y,b.y);
                beamAt(g,pile,a,b,.128f,.18f,DARK_WOOD);
                for(V3 p:{a,b}) {
                    V3 seaward=z>168?Z:-Z;
                    pin(pile,p-seaward*.375f,p+seaward*.13f,.022f);
                }
            }
        }
        beamAt(g,pile,{x,.77f,164.02f},{x,.77f,169.948f},.341f,.303f);
        if(j==10) continue;
        for(int i=0;i<9;i++) {
            float z=164.20f+.70f*i;
            float a=j==0?112.01f:x,b=j==9?140.50f:x+stride;
            beamAt(g,pile,{a,1.032f,z},{b,1.032f,z},.178f,.226f);
            pin(pile,{x,.82f,z},{x,1.167f,z},.018f);
        }
    }
    constexpr int count=117;
    for(int j=0;j<count;j++) {
        float x=112.f+(j+.5f)*28.5f/count;
        beamAt(g,berth,{x,1.207f,164.004f},{x,1.207f,169.996f},28.5f/count-.002f,.126f);
        for(float z:{164.2f,169.8f}) pin(berth,{x,.99f,z},{x,1.278f,z},.014f);
    }
    Mesh bed;
    block(bed,{126.25f,1.297f,167},{28.485f,.056f,5.984f},SAND,.018f,0xb5a69a);
    block(bed,{126.25f,1.396f,166.953f},{28.377f,.145f,5.793f},SAND,.021f,0x7f7662);
    install(std::move(bed),berth);
    float a=164;
    for(int j=0;j<10;j++) {
        float b=j==9?170:164+(j+1)*.584f+g.range(-.074f,.081f);
        divisions(g,112,140.5f,j==9?1.085f:g.range(.624f,.93f),[&](float l,float r){
            float x=.5f*(l+r),z=.5f*(a+b);
            auto id=s.addMesh(berth,paver(g,x,z,r-l,b-a,j));
            Tint tone=g.chance(.18f)?0xd0d7dc:g.chance(.21f)?0xc5ad91:WHITE;
            put(id,berth,translate(at(x,z)),fade(tone,g.range(.62f,1)));
        });
        a=b;
    }
    // Handle scuffs and spalls swept to the outside of the two lanes.
    for(int i=0;i<58;i++) {
        float z=i%3==0?169.84f:i%3==1?168.07f:165.75f;
        chips(g,berth,at(g.range(112.35f,139.93f),z),g.index(26)+5,.34f,.108f,g.range(.008f,.029f));
    }
    // Leavings sweep into low, wind-scoured pockets beside the stools,
    // along the coping, and against the wedges at the foot of each bitt.
    for(int i=0;i<162;i++) {
        float x=g.range(112.35f,140.12f);
        float z=g.range(164.46f,169.74f);
        if(i%4==0) z=g.range(169.68f,169.81f);
        if(i%4==1) { x=g.range(128.06f,133.59f); z=g.range(168.66f,169.28f); }
        if(i%4==2) z=g.range(167.93f,168.22f);
        if(x>122.73f&&x<125.36f&&z>168.58f) continue;
        float radius=g.range(.057f,.265f);
        for(int j=0;j<7;j++) {
            float r=radius*g.range(.17f,.78f);
            V3 p=at(x+g.range(-radius,radius),z+g.range(-.067f,.067f))-Y*.003f;
            put(rock[g.index(23)],berth,translate(p)*rotY(g.range(-.79f,.79f))*scale({r,g.range(.007f,.014f),r*.53f}),
                fade(WHITE,g.range(.51f,.92f)),g.chance(.28f)?SOIL:SAND);
        }
        chips(g,berth,at(x,z),g.index(35)+9,radius*1.45f,radius*.67f,g.range(.007f,.034f));
    }
    for(int i=0;i<8;i++) {
        float a=g.range(.13f,TAU);
        V3 p=at(133,169.6f)+V3{cosf(a),0,sinf(a)}*.219f;
        chips(g,berth,p,33,.068f,.045f,.037f);
    }
}

// Three individually laid hawsers share one transported frame. Sample
// the lay by arc length, including the bends where the coils lie slack.
void twisted(Mesh& m,const std::vector<V3>& path,float radius,int turns=9) {
    int n=path.size();
    float advance=0;
    V3 u{},prev{};
    std::array<std::vector<Knot>,3> strands;
    for(int i=0;i<n;i++) {
        V3 a=path[i], b=i+1<n?path[i+1]:path[i];
        V3 d=normalize(b-path[std::max(0,i-1)]);
        if(i==0) u=normalize(cross(d,fabsf(d.y)<.90f?Y:Z));
        else u=normalize(u-d*dot(d,u));
        int steps=i==n-1?1:std::max(1,int(std::ceil(length(b-a)*turns*9)));
        for(int j=0;j<steps;j++) {
            V3 p=mix(a,b,float(j)/steps);
            if(i||j) advance+=length(p-prev);
            prev=p;
            for(int k=0;k<3;k++) {
                float t=TAU*(advance*turns+k/3.f);
                V3 r=(u*cosf(t)+cross(d,u)*sinf(t))*(radius*.469f);
                strands[k].push_back({p+r,radius*.546f});
            }
        }
    }
    for(int j=0;j<3;j++) tube(m,strands[j],ROPE,7,j==0?0xe6cea6:j==1?0xf3e7db:0xb9b09e);
}

// A cleft through the end grain exposes checks down the face. The large
// pin prevents loaded turns from jumping the head of the post.
Mesh madeFast() {
    Mesh m; Rng g(seed+51);
    constexpr int N=92;
    float section[]={-.35f,.00f,.07f,.19f,.28f,.44f,.51f,.575f,.656f,.671f};
    std::array<V3,N> rows[10];
    for(int i=0;i<N;i++) {
        float a=TAU*i/N;
        float crack=i%23==1?.032f:i%15==2?.014f:g.range(0,.0035f);
        float length=g.range(.17f,.50f),out=g.range(-.002f,.003f);
        for(int j=0;j<10;j++) {
            float h=section[j],q=saturate(1-(.67f-h)/length);
            float radius=(j<3?.167f:j<7?.155f:.16f)+out-q*crack;
            if(j==9) radius-=g.range(.004f,.019f);
            rows[j][i]=V3{cosf(a),0,sinf(a)}*radius+Y*(h+saturate((h-.58f)*10)*g.range(-.009f,.006f));
        }
    }
    for(int i=0;i<N;i++) {
        int k=(i+1)%N;
        m.tri({0,-.35f,0},rows[0][i],rows[0][k],WOOD);
        for(int j=0;j<9;j++) {
            bool crack=length(rows[j+1][i]-rows[j+1][k])>.020f;
            m.quad(rows[j][i],rows[j+1][i],rows[j+1][k],rows[j][k],WOOD,
                  crack?0x533c2c:j<2?0x51453c:j>=4&&j<7?0x938370:0xafa593);
        }
        m.tri({0,.671f,0},rows[9][k],rows[9][i],WOOD,0xcab691);
    }
    for(int i=0;i<12;i++) {
        float a=g.range(0,TAU);
        V3 u{cosf(a),0,sinf(a)};
        tube(m,{{u*.026f+Y*.672f,.0008f},{u*.079f+Y*.672f,.0011f},
                {u*.124f+Y*.672f,.0022f}},DARK_WOOD,5);
    }
    post(m,{-.229f,.554f,0},{.24f,.554f,0},.029f,.035f,DARK_WOOD,13,.005f);
    // Lead centre is exactly 0.185 out from the axis, 0.410 above deck.
    std::vector<V3> turns;
    for(int i=0;i<=125;i++) {
        float t=TAU*i/40;
        turns.push_back({.185f*sinf(t),.410f-.057f*i/40,.185f*cosf(t)});
    }
    turns.insert(turns.end(),{{.201f,.218f,.05f},{.231f,.157f,.013f},
                 {.254f,.104f,-.019f},{.342f,.031f,-.084f},{.48f,.026f,-.113f}});
    twisted(m,turns,.026f,7);
    return m;
}

void Port::posts() {
    Rng g(seed+52);
    MeshId grip=s.addMesh(tie,madeFast());
    Mesh fall;
    std::vector<V3> line;
    line.push_back({.48f,.026f,-.113f});
    line.push_back({.59f,.028f,-.143f});
    line.push_back({.73f,.029f,-.203f});
    for(int i=0;i<=180;i++) {
        float a=TAU*i/38.f,r=.35f-i*.00138f;
        line.push_back({.939f+r*sinf(a-.42f),.026f+.002f*cosf(4*a),
                        -.53f+r*cosf(a-.42f)*.84f});
    }
    line.insert(line.end(),{{.84f,.066f,-.547f},{.844f,.091f,-.478f},
                           {.942f,.079f,-.42f},{1.214f,.072f,-.404f},{1.33f,.029f,-.351f}});
    twisted(fall,line,.025f,8);
    MeshId tail=s.addMesh(coil,std::move(fall));
    auto add=[&](float x,float z,bool reversed=false,bool dusk=false) {
        V3 p=at(x,z);
        V3 front=dusk?-Z:Z;
        w.anchors.push_back({"bollard",p+front*.185f+Y*.41f,dusk?PI:0});
        Affine pose{reversed?-X:X,Y,front,p};
        Tint t=fade(WHITE,g.range(.76f,.99f));
        put(grip,tie,pose,t); put(tail,coil,pose,t);
        for(float s:{-1.f,1.f}) {
            beamAt(g,tie,p+X*(s*.165f)+Y*.028f-Z*.145f,
                   p+X*(s*.165f)+Y*.028f+Z*.145f,.067f,.066f,DARK_WOOD);
            pin(tie,p+X*(s*.165f)-Y*.183f,p+X*(s*.165f)+Y*.078f,.014f);
        }
    };
    add(133,169.6f); add(112.65f,169.6f);
    for(float x:{-76,-64,-46,-35,-18,-5,14,26,41,52,72,83,95,106,121,134})
        add(x,149.60f,g.chance(.5f));
    for(float x:{45,50,59,67}) add(x,rail(x)-4.105f,x>58,true);
}

// Three horizontal turns and a pair of diagonal frappings bite into
// a notched standard. The corner lines pass over this knot.
void binding(Mesh& m,V3 p,float radius=.066f) {
    std::vector<Knot> path;
    for(int j=0;j<=84;j++) {
        float a=TAU*j/24.f;
        path.push_back({p+V3{radius*cosf(a),-.028f+j*.00071f,radius*sinf(a)},.009f});
    }
    tube(m,path,ROPE,6);
    for(int j=0;j<2;j++) {
        std::vector<Knot> cross;
        for(int i=0;i<=26;i++) {
            float a=TAU*i/26;
            cross.push_back({p+V3{.055f*cosf(a),.076f*cosf(a),radius*1.32f*sinf(a)+.016f*j},.009f});
        }
        tube(m,cross,ROPE,6,0xceba99);
    }
}
constexpr float hp=2.67f;
constexpr float hpole(float z) { return hp+.121f*(2.78f-z); }
V3 clothPoint(float u,float v) {
    float z=2.78f*v,x=4.8f*u-2.4f;
    float U=sinf(PI*u),V=sinf(PI*v);
    float catenary=.325f*U*(.69f+.44f*V)+.134f*V;
    float fold=.035f*sinf(52*u+1.9f*V-3*v)*(.42f+.63f*V)*U+
               .023f*cosf(35*v+8*u)*V+.029f*sinf(31*u+8*v)*V;
    return {x+.129f*V*(1-2*u),hpole(z)-catenary+fold,z+.071f*U*(1-2*v)};
}

void Port::awnings() {
    Rng g(seed+60);
    Mesh poles,cloth,hem;
    for(int side:{-1,1}) {
        float x=side*2.4f;
        for(float z:{0.f,2.78f}) {
            // Oak standards keyed into stone sockets, with a tether hole
            // just beneath the crossed lintels. Feet are kept above splash.
            V3 p{x,0,z}; float h=hpole(z);
            ashlar(poles,p+Y*.071f,{.327f,.142f,.343f},LIMESTONE,g.next(),.013f);
            ashlar(poles,p+Y*.19f,{.245f,.106f,.252f},LIMESTONE,g.next(),.010f);
            post(poles,p+Y*.18f,p+Y*(h+.171f),.082f,.058f,WOOD,16,.007f,0xad9581);
            post(poles,p+Y*.235f,p+Y*.297f,.101f,.093f,DARK_WOOD,14,.005f);
            V3 top=p+Y*h;
            binding(poles,top+Y*.06f);
            beam(poles,top-X*(.52f*side)+Y*.077f,top-Y*.456f,.056f,.075f,WOOD,.01f);
            post(poles,top-Y*.39f-Z*.096f,top-Y*.39f+Z*.096f,.013f,.014f,DARK_WOOD,8,.002f);
            for(int j=0;j<5;j++) {
                float u=side>0?1-j*.013f:j*.013f;
                rope(poles,top+Y*.019f,clothPoint(u,z>1?1:0),.006f,.006f,ROPE,6);
            }
        }
        post(poles,{x,hpole(-.21f)+.015f,-.21f},{x,hpole(3.f)+.015f,3.f},
             .041f,.046f,WOOD,14,.009f,0xc1a68b);
    }
    for(float z:{0.f,2.78f}) {
        post(poles,{-2.58f,hpole(z)+.093f,z},{2.58f,hpole(z)+.093f,z},
             .05f,.046f,WOOD,15,.007f,0xae9a81);
        for(int i=1;i<9;i++) {
            V3 p=clothPoint(i/9.f,z>1?1:0);
            std::vector<Knot> stitches;
            for(int q=0;q<=22;q++) {
                float a=TAU*q/22.f;
                V3 b{p.x+.013f*cosf(a),hpole(z)+.093f+.057f*cosf(a),z+.057f*sinf(a)};
                stitches.push_back({b,.006f});
            }
            tube(poles,stitches,ROPE,6);
            for(int k:{-1,1}) rope(poles,stitches[11].p,p+X*(k*.019f),.005f,.008f,ROPE,8,5);
        }
    }
    // Only the loose valance pivots. Its straight sewn edge lies on
    // the lower bearer. All lashings and the tensioned cloth stay fixed.
    for(int j=0;j<8;j++) {
        std::vector<V3> strip;
        for(int k=0;k<=28;k++) for(int i=0;i<=10;i++)
            strip.push_back(clothPoint((10*j+i)/80.f,k/28.f));
        sheet(cloth,11,29,strip,.0036f,SAIL,fade(WHITE,g.range(.78f,.98f)));
        std::vector<Knot> seam;
        for(int k=0;k<=28;k++) seam.push_back({strip[k*11],.0054f});
        tube(cloth,seam,SAIL,6,0xb1a797);
    }
    for(int j=0;j<2;j++) {
        std::vector<Knot> seam;
        for(int i=0;i<=80;i++) seam.push_back({clothPoint(i/80.f,float(j)),.009f});
        tube(cloth,seam,ROPE,7,0xceba95);
    }
    std::vector<V3> valance;
    for(int t=0;t<=8;t++) for(int j=0;j<=120;j++) {
        float u=j/120.f,v=t/8.f;
        float y=(.245f+.051f*sinf(22*u)+.024f*cosf(72*u))*v+v*v*g.range(-.014f,.013f);
        float z=(.054f*cosf(97*u)+.021f*sinf(47*u+2*v))*v;
        valance.push_back({mix(-2.36f,2.36f,u),-y,z-.043f*v*v});
    }
    sheet(hem,121,9,valance,.004f,SAIL);
    std::vector<Knot> bindingLine;
    for(int j=0;j<=120;j++) {
        V3 p=valance[j+121*8];
        bindingLine.push_back({p,.007f});
        if(g.chance(.5f)) {
            float v=g.range(.027f,.132f);
            tube(hem,{{p,.0037f},{p-Y*(v*.65f)-Z*.012f,.0025f},
                      {p-Y*v-Z*g.range(.01f,.073f)-X*.01f,.0014f}},SAIL,5);
        }
    }
    tube(hem,bindingLine,SAIL,6,0xc77f46);
    auto frame=s.addMesh(shade,std::move(poles));
    auto panels=s.addMesh(shade,std::move(cloth)), flap=s.addMesh(shade,std::move(hem));
    auto place=[&](float x,float z,float width,float depth,float h,Tint color) {
        Affine atSite=translate(at(x,z))*scale({width/4.8f,h/hp,depth/2.78f});
        put(frame,shade,atSite,fade(WHITE,g.range(.78f,1)));
        put(panels,shade,atSite,color);
        Motion wave;
        wave.axis=X; wave.angle=.207f; wave.phase=g.range(.0f,TAU); wave.hz=g.range(.43f,.75f);
        put(flap,shade,atSite*translate({0,hp+.089f,2.812f})*rotX(.18f),color,INHERIT,wave);
    };
    place(116.35f,164.27f,5.28f,1.61f,2.58f,0xe8d7b8);
    place(129.26f,164.28f,4.67f,2.71f,2.49f,0xf6edd8);
    place(136.45f,164.24f,4.78f,2.91f,2.63f,0xe9dccb);
    int k=0;
    for(float x:{-78,-68,-54,-48,-26,-20,6,12,30,44,63,69,78,92,110,116,131}) {
        Tint color=k%5==1?0x985542:k%3==0?0xb68751:k%4==2?0x88989b:0xe1ceaa;
        float z=(k%3==1)?144.8f:g.range(136.5f,137.6f);
        place(x,z,g.range(4.43f,5.12f),g.range(2.56f,3.25f),g.range(2.41f,2.86f),color);
        k++;
    }
}

// Follow opposite diagonals across one shared lifted surface. At each
// diamond the two legs meet a raised knot. The weighted footrope curls
// in the dust while the corked headrope hangs in a catenary.
Mesh seine(bool drying) {
    Mesh m; Rng g(seed+70+drying);
    int nx=drying?58:41,ny=drying?22:20;
    auto pointAt=[&](float u,float v) {
        float U=sinf(PI*u),V=sinf(PI*v);
        if(drying)
            return V3{(u-.5f)*3.72f+.12f*V*(1-2*u),2.03f-1.422f*v-.354f*U,
                      .12f*V+.075f*sinf(32*u)*v+.034f*cosf(42*u+9*v)*V};
        float h=.356f*powf(fmaxf(U*V,0.f),.82f);
        float sag=.022f*sinf(22*u+13*v)*V+.013f*cosf(46*v+8*u)*U+.022f*cosf(53*u-8*v)*U;
        return V3{(u-.5f)*1.77f+.032f*sinf(15*v+21*u)+.08f*U*cosf(11*u)*V,
                  .011f+h+clamp(sag,-.15f*h,.19f*h),
                  (v-.5f)*.84f+.044f*cosf(31*u+6*v)*U+.056f*V*sinf(12*v+8*u)};
    };
    for(int j=0;j<=ny;j++) for(int i=0;i<=nx;i++) {
        if((i+j)%2) continue;
        V3 p=pointAt(float(i)/nx,float(j)/ny);
        float t=TAU*g.unit();
        V3 v=drying?Z:Y;
        ellipsoid(m,p,{.009f,.008f,.009f},ROPE,5,4,0x9e8463);
        for(int q:{-1,1}) if(i+q>=0&&i+q<=nx&&j<ny) {
            V3 b=pointAt(float(i+q)/nx,float(j+1)/ny);
            V3 c=pointAt((i+q*.5f)/nx,(j+.5f)/ny)+v*(.0034f*sinf(t));
            tube(m,{{p,.0048f},{c,.00355f},{b,.0044f}},ROPE,5,
                        fade(0xcebd9a,g.range(.66f,1)));
        }
    }
    for(int side=0;side<4;side++) {
        std::vector<Knot> border;
        int count=side<2?nx:ny;
        for(int i=0;i<=count;i++) {
            float u=i/float(count);
            V3 p=side<2?pointAt(u,float(side)):pointAt(float(side-2),u);
            border.push_back({p,side<2?.012f:.0082f});
            if(side==0 && i%7==3) {
                // Cylindrical bark floats retained by two short seizings.
                V3 dir=normalize(pointAt(u+.01f,0)-pointAt(u-.01f,0));
                float r=drying?.041f:.023f;
                if(!drying) p+=Y*.011f;
                V3 start=p-dir*(r*1.78f), end=p+dir*(r*1.75f);
                post(m,start,end,r,r*.89f,BARK,11,.008f,0xd0b98f);
                for(float a:{.22f,.79f}) {
                    V3 c=mix(start,end,a);
                    post(m,c-dir*.005f,c+dir*.005f,r*1.04f,r*1.05f,ROPE,11,.002f);
                }
            }
            if(side==1 && i%6==3) {
                V3 a=drying?p-Y*.075f:p+Z*.054f+Y*.013f;
                ellipsoid(m,a,{.021f,.024f,.033f},WET_ROCK,10,5);
                tube(m,{{p,.005f},{a+X*.021f,.005f},{a-Y*.018f,.005f},
                        {a-X*.021f,.005f},{p,.005f}},ROPE,5);
            }
        }
        tube(m,border,ROPE,7,0xbda986);
    }
    if(drying) {
        for(int side:{-1,1}) {
            V3 p=X*(side*1.88f);
            ashlar(m,p+Y*.112f,{.369f,.224f,.416f},LIMESTONE,g.next(),.026f);
            post(m,p+Y*.18f,p+Y*2.19f,.072f,.056f,WOOD,14,.008f);
            binding(m,p+Y*2.05f);
            for(int k:{-1,1})
                beam(m,p+Y*.82f,p+V3{0,.022f,.58f*k},.064f,.072f,WOOD,.006f);
            post(m,p+Y*.75f-X*.095f,p+Y*.75f+X*.094f,.015f,.015f,DARK_WOOD,9);
        }
    } else {
        // A thick coil of hemp beneath the wet meshes holds the bundle up.
        std::vector<Knot> turns;
        for(int i=0;i<=128;i++) {
            float a=TAU*i/32.f,r=.49f-.22f*(i/128.f);
            turns.push_back({{r*cosf(a),.045f+.221f*(i/128.f),.37f*r*sinf(a)},.043f});
        }
        tube(m,turns,ROPE,9,0x796149);
    }
    return m;
}

void Port::nets() {
    auto loose=s.addMesh(net,seine(false)), upright=s.addMesh(hang,seine(true));
    for(V3 p:{at(133.78f,168.235f),at(119.19f,169.15f),at(-71,148.58f),
              at(84.88f,148.21f),at(89.52f,147.97f),at(-34,146.68f)})
        put(loose,net,translate(p));
    for(V3 p:{at(-72.84f,146),at(-36.5f,145.6f),at(85.12f,146.35f),at(89.63f,146.45f)})
        put(upright,hang,translate(p));
}

void Port::cargo() {
    Rng g(seed+80);
    auto jar=[&](V3 p,float yaw) {
        goods.place(Item::Freight,translate(p)*rotY(yaw),freight,g.next());
    };
    auto box=[&](V3 p,float yaw) { goods.place(Item::Crate,translate(p)*rotY(yaw),crate,g.next()); };
    auto roll=[&](V3 p,float yaw) { goods.place(Item::Bale,translate(p)*rotY(yaw),bale,g.next()); };
    auto basketAt=[&](V3 p,float yaw) {
        goods.place(Item::Basket,translate(p)*rotY(yaw),basket,g.next());
    };
    // In the match cut the lens sees the lip between the handles.
    // Keep the first jar on its own reed foot directly on the stone.
    jar(at(132.5f,168.4f),1.303f);
    jar(at(132.29f,167.931f),2.32f);
    jar(at(131.912f,168.61f),1.08f);
    jar(at(131.85f,168.14f),.93f);
    jar(at(131.76f,167.66f),1.77f);
    jar(at(131.44f,168.48f),1.75f);
    basketAt(at(130.83f,168.48f),.36f);
    box(at(130.17f,168.13f),1.55f);
    box(at(129.54f,168.14f),1.39f);
    box(at(128.89f,168.16f),1.55f);
    basketAt(at(128.34f,168.55f),-.38f);
    basketAt(at(128.03f,168.01f),.05f);
    for(int j=0;j<4;j++) for(int i=0;i<2;i++) jar(at(127.53f+j*.48f,164.8f+i*.48f),g.range(.7f,1.7f));
    box(at(129.82f,164.91f),.04f);
    basketAt(at(130.28f,165.54f),-.6f);
    for(float x:{130.75f,131.41f}) for(int i=0;i<2;i++) roll(at(x,164.83f+.52f*i),g.range(-.04f,.04f));
    for(int j=0;j<5;j++) for(int i=0;i<2;i++)
        jar(at(134.7f+j*.51f,164.79f+i*.48f),g.range(0,TAU));
    for(float x:{114.5f,115.37f,116.26f,117.13f}) box(at(x,164.96f),g.range(-.14f,.12f));
    for(float x:{114.9f,115.58f,116.26f}) roll(at(x,165.59f),g.range(-.09f,.09f));
    for(float x:{117.77f,118.23f,118.70f}) jar(at(x,165.66f),g.range(0,TAU));
    for(float x:{-78,-68,-54,-48,-26,-20,6,12,30,44,63,69,78,92,110,116,131}) {
        bool front=x==-68||x==-26||x==12||x==63||x==92||x==131;
        float z=front?145.45f:138.13f;
        for(int j=0;j<3;j++) for(int i=0;i<2;i++)
            jar(at(x-1.72f+j*.48f,z+.49f*i),g.range(0,TAU));
        box(at(x+.071f,z),g.range(-.18f,.18f));
        box(at(x+.96f,z),g.range(-.14f,.14f));
        if(g.chance(.64f)) basketAt(at(x+.24f,z+.72f),g.range(-.7f,.7f));
        if(g.chance(.75f)) roll(at(x+.97f,z+.69f),g.range(-.16f,.16f));
    }
    for(float x:{-61,-42,-28,-4,18,27,40,49,74,97,112,121,136}) {
        float z=g.range(145.3f,146.89f);
        int rows=1+g.index(3);
        for(int j=0;j<rows;j++) for(int i=0;i<3;i++)
            jar(at(x+.49f*i+.09f*j,z+.48f*j),g.range(0,TAU));
        if(g.chance(.73f)) box(at(x+1.84f,z+.11f),g.range(-.25f,.17f));
    }
}

void Port::access() {
    w.occupy(-150,136,150,150);
    w.occupy(-145,99,-84,136);
    w.occupy(112,164,141,170);
    w.occupy(-150,150,-140,241); w.occupy(140,150,150,226);
    for(int sign:{-1,1}) {
        float a=sign<0?-145:145,b=sign<0?-38:43;
        float z=sign<0?240:226, end=sign<0?267:250;
        for(int i=0;i<12;i++) {
            float p=mix(a,b,i/12.f),q=mix(a,b,(i+1)/12.f);
            w.occupy(std::min(p,q)-3,mix(z,end,i/12.f)-5,std::max(p,q)+3,mix(z,end,(i+1)/12.f)+5);
        }
    }
    w.paths.push_back({"quay",{at(-85,142.30f),at(-10,142.30f),at(52,142.30f),at(145,142.30f)},2.6f});
    w.paths.push_back({"quay",{at(-10,136),at(-10,147)},5.8f});
    w.paths.push_back({"quay",{at(114.6f,167.4f),at(126.2f,167.4f)},1.24f});
    w.paths.push_back({"quay",{at(145,142.3f),at(145,150)},2.6f});
    w.paths.push_back({"quay",{at(-145,140.3f),at(-145,150)},2.6f});
    for(float x:{-58,-24,0,32,35,58,91,127}) w.anchors.push_back({"lamp",at(x,149),0});
    w.anchors.push_back({"lamp",at(114.8f,169),0});
    for(V3 p:{at(124,167.45f),at(120.7f,166.8f),at(116,168.9f)})
        w.anchors.push_back({"porter",p,p.x==124?PI:p.x<120?-.84f:1.71f});
    for(float x:{-74,-50,-23,10,24,38,56,81,105,119,132})
        w.anchors.push_back({"porter",at(x,143.02f),x>0?-PI*.5f:PI*.5f});
    for(float x:{-82,-57,-30,-15,2,21,37,55,67,81,101,116,130})
        w.anchors.push_back({"person",at(x,148.27f),x<40?-.61f:.57f});
    // Seaward clearance strip. The terrain interface is independent of
    // the order of scene selection, including a port-only inspection.
    for(float x=110;x<=130;x+=.5f) for(float z=173;z<=179;z+=.5f)
        if(ground(x,z)>-2.79f) throw std::logic_error("harbour: main berth changed");
}

void Port::inspection() {
    auto view=[&](std::string tag,V3 eye,V3 aim,float f) {
        w.view("harbour-"+tag,eye,aim,f);
    };
    view("quay-face",{-9,12,202},{-11,2,144},31);
    view("quay-oblique",{7,7,154},{-16,1,145},36);
    view("quay-join",{-13.45f,2.75f,143},{-11,1.5f,136},36);
    view("quay-detail",{1.06f,1.13f,152.89f},{.25f,.63f,150.17f},38);
    view("steps-face",{-10,3.4f,162},{-10,.91f,152},26);
    view("steps-oblique",{66.2f,2.62f,154.74f},{62,.8f,151.74f},35);
    view("steps-join",{-12,4,148},{-10.19f,.74f,151.06f},42);
    view("steps-detail",{-8.65f,.42f,154.82f},{-8.51f,.17f,152.78f},32);
    view("moles-face",{2,119,357},{0,0,213},45);
    view("moles-oblique",{-161,15,255},{-69,0,258},23);
    view("moles-join",{127,12,217},{145,1,226},34);
    view("moles-detail",{-29,5.47f,262},{-38,2.94f,267},34);
    view("moles-stair",{-117.2f,4.8f,233.74f},{-123.21f,.97f,239.36f},34);
    view("moles-arm",{-147,4.09f,269},{-116,1.31f,253},23);
    view("armour-face",{-74,4,285},{-75,0,262},26);
    view("armour-oblique",{77.7f,3.3f,248.84f},{52,0,253.07f},23);
    view("armour-join",{-70,3.04f,269},{-66,1.11f,264.73f},31);
    view("armour-detail",{56,2.88f,258.32f},{56,.67f,253.49f},29);
    auto local=[&](std::string tag,V3 a,V3 b,float f) {
        view(tag,point(bank,a),point(bank,b),f);
    };
    local("shed-face",{18,7,43},{18,4,-7},33);
    local("shed-oblique",{-16,18,20},{15,4,-19},41);
    local("shed-join",{14,4.6f,4},{12.4f,4,-1},46);
    local("shed-detail",{14.52f,6.23f,1.29f},{12.49f,5.73f,-.11f},38);
    local("roof-face",{21,11,16},{18,6,-2},36);
    local("roof-oblique",{41,22,9},{22,7,-15},39);
    local("roof-join",{31.8f,2.82f,.48f},{34.1f,6.78f,-3.5f},42);
    local("roof-detail",{9.87f,6.99f,2.73f},{9.27f,6.53f,-.12f},32);
    local("slip-face",{9.3f,3.03f,17},{9.3f,1.03f,-6},24);
    local("slip-oblique",{17.1f,4.03f,5.72f},{11.71f,.64f,-4},37);
    local("slip-join",{34.1f,4.75f,-35.1f},{34.1f,3.55f,-40.7f},32);
    local("slip-detail",{10.9f,1.45f,.76f},{9.38f,.07f,-.19f},35);
    local("slip-dry",{18.6f,2.15f,27},{18.6f,-.34f,4},31);
    local("slip-sleeper",{10,1.24f,12.49f},{9.26f,-.49f,8.52f},34);
    view("piles-dry",{114.7f,-1.48f,172.3f},{116,-.94f,169.3f},48);
    view("berth-bottom",{125.06f,-1.23f,178.46f},{116.4f,-.11f,169.88f},41);
    view("berth-face",{124,9.49f,193},{125,2,166},37);
    view("berth-oblique",{107,5,175.17f},{120,1.34f,166.52f},37);
    view("berth-join",{144,5.04f,170.8f},{140.3f,1.39f,168.77f},39);
    view("berth-detail",{122.89f,1.15f,171.35f},{123.64f,1.39f,169.82f},33);
    view("use-hawser",{134.39f,2.59f,169.16f},{132.90f,1.9f,169.77f},36);
    view("use-landing",{126.58f,2.49f,167.53f},{124.11f,1.51f,169.72f},33);
    view("use-pair",{52.8f,4.91f,248.69f},{48.58f,1.71f,243.37f},43);
    view("use-channel",{137.03f,4.17f,177.15f},{114.32f,.62f,170.64f},24);
    view("piles-face",{121,1.05f,177.92f},{121,.64f,169.8f},23);
    view("piles-oblique",{110.49f,.66f,171.59f},{115,.56f,169.1f},31);
    view("piles-join",{120.1f,.45f,168},{120.66f,.86f,169.57f},37);
    view("piles-detail",{121.08f,.37f,170.36f},{120.78f,.28f,169.62f},40);
    view("bollard-face",{135.92f,2.42f,172.6f},{133.04f,1.82f,169.59f},22);
    view("bollard-oblique",{131.48f,2.44f,170.2f},{133.06f,1.87f,169.55f},36);
    view("bollard-join",{134.01f,1.81f,170.55f},{133.02f,1.72f,169.62f},28);
    view("bollard-detail",{133.7f,2.29f,169.65f},{133.03f,1.99f,169.61f},35);
    view("coil-face",{133.51f,2.91f,170.53f},{133.77f,1.58f,169.21f},32);
    view("coil-oblique",{135.45f,2.19f,169.86f},{133.71f,1.57f,169.13f},28);
    view("coil-join",{133.34f,2.48f,170.03f},{133.45f,1.63f,169.43f},30);
    view("coil-detail",{134.44f,1.96f,169.23f},{134.09f,1.55f,169.03f},31);
    view("awning-face",{116.28f,3.4f,172.77f},{116.33f,2.98f,165.16f},36);
    view("awning-oblique",{132.06f,5.66f,169.26f},{129.05f,3.36f,165.4f},41);
    view("awning-join",{128.54f,3.84f,168.32f},{126.97f,3.94f,166.98f},33);
    view("awning-detail",{118.48f,4.18f,166.77f},{118.99f,4.12f,165.88f},31);
    view("awning-move",{129.3f,3.82f,169.91f},{129.37f,3.89f,167.11f},20);
    view("net-face",{135.71f,2.82f,170.56f},{133.75f,1.66f,168.34f},25);
    view("net-oblique",{132.76f,2.06f,169.04f},{133.89f,1.69f,168.19f},32);
    view("net-join",{133.73f,1.81f,169.19f},{133.81f,1.59f,168.58f},35);
    view("net-detail",{134.31f,2.02f,168.17f},{134.03f,1.54f,167.84f},30);
    view("mending-face",{85.15f,2.65f,151.39f},{85.16f,2.61f,146.3f},34);
    view("mending-oblique",{-33.11f,3.41f,148.1f},{-36.64f,2.56f,145.64f},39);
    view("mending-join",{84.5f,3.91f,147.44f},{83.26f,3.49f,146.4f},28);
    view("mending-detail",{89.73f,3.11f,147.14f},{89.68f,3.19f,146.48f},29);
    view("freight-face",{134.95f,2.6f,169.19f},{132.06f,1.91f,168.17f},27);
    view("freight-oblique",{131.1f,2.66f,170.75f},{132.08f,1.84f,168.2f},32);
    view("freight-join",{133.07f,1.81f,168.85f},{132.48f,1.68f,168.4f},33);
    view("freight-detail",{133.32f,2.52f,168.62f},{132.5f,2.18f,168.42f},26);
    view("crates-face",{128.95f,2.88f,170.64f},{129.48f,1.76f,168.02f},33);
    view("crates-oblique",{131.06f,2.44f,169.9f},{129.77f,1.71f,168.22f},28);
    view("crates-join",{130.76f,1.83f,168.95f},{130.12f,1.71f,168.19f},37);
    view("crates-detail",{129.29f,2.03f,168.99f},{129.01f,1.80f,168.48f},31);
    view("bales-face",{131.14f,2.75f,167.3f},{131.06f,1.69f,165.12f},33);
    view("bales-oblique",{129.61f,2.4f,166.6f},{131.06f,1.72f,165.06f},31);
    view("bales-join",{131.85f,1.72f,166.3f},{131.37f,1.63f,165.36f},32);
    view("bales-detail",{131.49f,2.03f,165.8f},{131.45f,1.75f,165.41f},37);
    view("baskets-face",{127.26f,2.63f,169.94f},{128.31f,1.67f,168.28f},27);
    view("baskets-oblique",{128.23f,2.2f,169.43f},{128.22f,1.65f,168.33f},33);
    view("baskets-join",{127.79f,1.62f,169.06f},{128.29f,1.55f,168.52f},28);
    view("baskets-detail",{128.77f,1.96f,168.92f},{128.39f,1.75f,168.59f},27);
    for(int f:{0,215,216,287,360,431,1296,1583,1584,1655,1656,1764})
        s.addCamera("harbour-frame-"+std::to_string(f),sampleFilm(f));
}
void makePort(World& w) {
    Port p(w);
    p.apron(); p.moles(-1); p.moles(1); p.slips(); p.pier(); p.posts();
    p.awnings(); p.nets(); p.cargo(); p.access(); p.inspection();
}
const WorldModule module{"harbour",60,makePort};
} // namespace
} // namespace polis
