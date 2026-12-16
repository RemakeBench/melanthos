// Melanthos. Oil, shade and orchard trees.
// All crowns grow from the same handful of forms below. The last order
// of wood is a borrowed mesh, pivoted *at* the growing tip of its parent.
#include "world.hpp"
#include "geom.hpp"
#include "terrain.hpp"
#include "houses.hpp"
#include "cameras.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace polis {
namespace {
using geo::Rng;
using geo::Knot;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1},wind{-.47f,0,-.88f};
constexpr uint64_t seed=0x4f4c45415f4145ULL;
constexpr float golden=2.39996323f;
V3 radial(float a) { return X*cosf(a)+Z*sinf(a); }
V3 side(V3 n) { return normalize(cross(n,fabsf(n.z)>.95f?X:Z)); }
float width(V3 p) { return hypotf(p.x,p.z); }
V3 floorAt(float x,float z) { return {x,ground(x,z),z}; }
Tint shade(Tint t,float q) { return tint(untint(t)*q); }
Affine upright(V3 p,V3 dir,float spin=0) {
    V3 y=normalize(dir),x=side(y);
    return Affine{x,y,cross(x,y),p}*rotY(spin);
}
enum Species { olive,pine,cypress,fig,plane,nSpecies };
enum Form { crop,slope,precinct,workshop,crest,spire,plume,umbrella,garden,fountain,nForms };
struct Habit {
    const char *name;
    Species species;
    float height,spread;
};
constexpr Habit forms[]={
    {"grove",olive,5.5f,2.65f}, {"wild",olive,4.3f,2.36f},
    {"sacred",olive,7,2.71f}, {"potter",olive,5.68f,2.6f},
    {"hillside",olive,5.6f,3.1f}, {"spire",cypress,11.9f,1.15f},
    {"column",cypress,13.8f,1.65f}, {"pine",pine,10.45f,4.32f},
    {"fig",fig,4.85f,1.48f}, {"plane",plane,9.52f,4.28f}
};
std::string label(Form f) { return std::string("vegetation.")+forms[f].name; }

// Longitudinal furrows on the bark follow the gradually turning cross
// section. Transport the frame between bends to avoid a seam. At a crotch
// the younger growth starts inside the parent and flares at its collar.
void wood(Mesh& m,Rng& r,const std::vector<Knot>& path,int sides,float grain,Tint bark) {
    struct Sample { V3 p,n; };
    std::vector<Sample> ring(sides),last;
    std::vector<float> phase(sides),tone(sides);
    float turn=0;
    for(int i=0;i<sides;i++) {
        phase[i]=r.range(-.82f,.66f);
        tone[i]=r.range(.78f,1.19f);
    }
    V3 u{};
    for(int j=0;j<int(path.size());j++) {
        bool first=!j,end=j==int(path.size())-1;
        V3 p=path[j].p;
        V3 n=normalize((first?V3{}:normalize(p-path[j-1].p))+
                       (end?V3{}:normalize(path[j+1].p-p)));
        u=first?side(n):normalize(u-n*dot(n,u));
        V3 v=cross(n,u);
        turn+=grain*r.range(-.084f,.19f);
        float rr=path[j].radius;
        for(int i=0;i<sides;i++) {
            float a=i*TAU/sides,b=turn+a;
            V3 normal=u*cosf(b)+v*sinf(b);
            float wave=.52f*sinf(3*a+.37f*j)+.35f*cosf(7*a-.11f*j)+
                       .71f*phase[i]+r.range(-.17f,.17f);
            ring[i]={p+normal*(rr*(1+wave*grain)),normal};
        }
        for(int i=0;i<sides;i++) {
            int k=(i+1)%sides;
            auto a=ring[i],b=ring[k];
            if(first) m.tri(p,b.p,a.p,BARK,bark);
            else {
                auto c=last[i],d=last[k];
                Tint t=shade(bark,tone[i]*r.range(.92f,1.08f));
                V3 nn=normalize(cross(d.p-c.p,a.p-c.p))*(.19f+grain*2.37f);
                m.smooth(c.p,d.p,a.p,c.n+nn,d.n+nn,a.n+nn,BARK,t);
                m.smooth(a.p,d.p,b.p,a.n+nn,d.n+nn,b.n+nn,BARK,t);
                if(end) m.tri(p,a.p,b.p,BARK,t);
            }
            if(!first&&sides>=25&&rr>.079f&&r.chance(.27f)) {
                // Torn short bark plates. Both ends buried under the rind.
                V3 c=last[i].p,d=last[k].p,h=cross(d-c,a.p-c);
                V3 q=mix(mix(c,d,.45f),mix(a.p,b.p,.61f),r.range(.32f,.69f))+
                     normalize(h)*r.range(.003f,.014f);
                Tint t=shade(bark,r.range(.57f,1.14f));
                V3 lo=mix(c,d,.43f)-last[i].n*.003f,hi=mix(a.p,b.p,.54f)-a.n*.003f;
                V3 l=mix(a.p,c,.49f)-a.n*.003f,rt=mix(b.p,d,.51f)-b.n*.003f;
                m.tri(lo,rt,q,BARK,t); m.tri(rt,hi,q,BARK,t);
                m.tri(hi,l,q,BARK,shade(t,.74f)); m.tri(l,lo,q,BARK,shade(t,.65f));
            }
        }
        last=ring;
    }
}

// Overgrown cuts. Raised lips of bark surround drying heartwood.
void scar(Mesh& m,Rng& r,V3 p,V3 dir,float length,float radius,Tint bark) {
    float phi=r.range(0,TAU);
    Affine a=upright(p,dir,phi)*scale({radius,length,radius*r.range(.78f,1.16f)});
    Rng knot(uint64_t(phi*3819));
    constexpr int n=23;
    std::array<V3,n> rim{},last{};
    constexpr float height[]={-.1f,.53f,.71f,.82f,.951f,1,.97f,.934f,.919f,.914f,.918f,.912f};
    constexpr float span[]={1.61f,1.39f,1.24f,1.15f,.993f,.81f,.743f,.69f,.562f,.473f,.301f,.218f};
    for(int j=0;j<12;j++) {
        for(int i=0;i<n;i++) {
            float alpha=i*TAU/n,b=height[j];
            float wobble=1+.105f*sinf(3*alpha+phi)+.064f*sinf(7*alpha)+knot.range(-.048f,.048f);
            float where=.076f*cosf(alpha+phi)+.049f*sinf(3*alpha);
            b+=where*span[j]+knot.range(-.015f,.015f);
            V3 v=radial(alpha)*span[j]*wobble;
            if(i==3&&j>7) v*=.46f;
            rim[i]=point(a,v+X*(b*b*.12f)+Y*b);
        }
        for(int i=0;i<n;i++) {
            int k=(i+1)%n;
            Tint c=shade(bark,knot.range(.66f,1.16f));
            if(!j) m.tri(p,rim[i],rim[k],BARK,c);
            else if(j<=7) m.quad(last[i],rim[i],rim[k],last[k],BARK,c);
            else m.quad(last[i],rim[i],rim[k],last[k],WOOD,shade(
                (i==2||i==3)?0x4f331d:(j%2?0x9d8167:0x967349),knot.range(.81f,1.04f)));
            if(j==11) m.tri(point(a,{.11f,.91f,0}),rim[k],rim[i],BARK,0x623d25);
        }
        last=rim;
    }
}

// For long, undulating scaffold branches carry the ridges right through
// the changes of direction. Interpolate the cambium rather than laying
// separate diameters on top of one another at a visible bend.
void seam(Mesh& m,std::vector<Knot> knots,Tint bark,int around=57) {
    auto sample=[&](int a,int b,int c,int d,float t) {
        auto curve=[&](auto A,auto B,auto C,auto D) {
            auto u=C-A,v=D-B;
            return mix(B,C,t*t*(3-2*t))+(u*(1-t)-v*t)*(.5f*t*(1-t));
        };
        return Knot{curve(knots[a].p,knots[b].p,knots[c].p,knots[d].p),
                    curve(knots[a].radius,knots[b].radius,knots[c].radius,knots[d].radius)};
    };
    int steps=int(knots.size()-1)*8;
    std::vector<Knot> path;
    for(int i=0;i<steps;i++) {
        int j=i/8;
        path.push_back(sample(std::max(0,j-1),j,j+1,std::min(j+2,steps/8),(i%8)*.125f));
    }
    path.push_back(knots.back());
    std::vector<V3> ring((steps+1)*around),rad(ring.size());
    V3 u{};
    for(int j=0;j<=steps;j++) {
        V3 n=normalize(path[std::min(j+1,steps)].p-path[std::max(j-1,0)].p);
        u=j?normalize(u-n*dot(n,u)):side(n);
        V3 v=cross(n,u);
        float t=float(j)/steps;
        for(int i=0;i<around;i++) {
            float a=i*TAU/around;
            float b=a+.36f*t+.051f*sinf(t*11);
            float flute=.077f*sinf(3*a+t*4)+.084f*cosf(6*a-t*2)+.051f*sinf(13*a+t*5);
            float split=saturate(.5f+.49f*sinf(18*a+t*1.79f)+.14f*sinf(3*t+a*8));
            float rough=.023f*sinf(37*a+11*t)+.019f*cosf(25*a-23*t)+.016f*sinf(45*t+a*4);
            int k=j*around+i;
            rad[k]=u*cosf(b)+v*sinf(b);
            ring[k]=path[j].p+rad[k]*(path[j].radius*(1+flute+rough-.082f*split*split*split));
        }
    }
    for(int i=0;i<around;i++) {
        int next=(i+1)%around;
        m.tri(path[0].p,ring[next],ring[i],BARK,bark);
        m.tri(path[steps].p,ring[steps*around+i],ring[steps*around+next],BARK,bark);
        for(int j=0;j<steps;j++) {
            int a=j*around+i,b=j*around+next,c=a+around,d=b+around;
            Tint t=shade(bark,.83f+.123f*sinf(3.73f*i+.031f*j)+.093f*cosf(1.676f*i-.078f*j));
            V3 n=normalize(cross(ring[b]-ring[a],ring[c]-ring[a]));
            m.smooth(ring[a],ring[b],ring[c],rad[a]+n,rad[b]+n,rad[c]+n,BARK,t);
            m.smooth(ring[c],ring[b],ring[d],rad[c]+n,rad[b]+n,rad[d]+n,BARK,t);
        }
    }
}

// Thick waxy olive blade with a lenticular cross section. The two halves
// taper into each other at the margins. Paler felt underneath, darker
// adaxial midrib, slight revolute edge and torsion along the rachis.
void blade(Mesh& m,Rng& r,V3 foot,V3 d,V3 normal,float len,Tint top,Tint back) {
    float roll=r.range(-.59f,.58f),bow=r.range(-.081f,.107f);
    V3 x=normalize(cross(d,normal)),n=cross(x,d);
    float w=len*r.range(.098f,.151f);
    V3 left=foot,right=foot,mid=foot,under=foot,ln=n,rn=n,cn=n;
    for(int j=0;j<5;j++) {
        constexpr float t[]={.153f,.396f,.659f,.855f,1};
        constexpr float span[]={.50f,.911f,1,.663f,0};
        float a=t[j],b=span[j];
        V3 xx=x*cosf(roll*a)+n*sinf(roll*a),nn=cross(xx,d);
        V3 front=normalize(nn-d*(bow*(1.5f-3*a)));
        V3 centre=foot+(d*a+n*(bow*1.5f*(a-a*a)))*len;
        V3 l=centre-(xx+nn*.16f)*(b*w),h=centre+(xx-nn*.16f)*(b*w);
        V3 un=centre-nn*(.00049f*b);
        V3 nl=normalize(front-xx*.35f),nr=normalize(front+xx*.35f);
        if(j>0) {
            m.smooth(left,mid,l,ln,cn,nl,LEAF,top);
            m.smooth(mid,right,h,cn,rn,nr,LEAF,shade(top,.92f));
            m.smooth(left,l,under,-ln,-nl,-cn,LEAF,back);
            m.smooth(under,h,right,-cn,-nr,-rn,LEAF,back);
        }
        if(j<4) {
            m.smooth(l,mid,centre,nl,cn,front,LEAF,top);
            m.smooth(h,centre,mid,nr,front,cn,LEAF,shade(top,.92f));
            m.smooth(l,un,under,-nl,-front,-cn,LEAF,back);
            m.smooth(h,under,un,-nr,-cn,-front,LEAF,back);
        }
        left=l;right=h;mid=centre;under=un;ln=nl;rn=nr;cn=front;
    }
}

// Pedicels hang from the leaf axils. The stone fruit retains a dark
// stigma at its tip, the fig a contracted neck and open eye at the base.
V3 fruit(Mesh& m,Rng& r,V3 p,V3 d,Species s) {
    bool large=s!=olive;
    V3 axis=normalize(d*.31f-Y),end=p+axis*(large?(s==fig?.021f:.106f):r.range(.014f,.031f));
    geo::tube(m,{{p,large?.0022f:.0012f},{end,large?.0017f:.00085f}},BARK,4,0xafad58);
    Mesh f;
    if(s==olive) {
        Tint t=r.chance(.87f)?(r.chance(.5f)?0x423e0b:0x2f3609):0x241827;
        geo::lathe(f,{},{{-.0008f,.0018f},{.0021f,.0063f},{.008f,.0091f},{.015f,.0097f},
                         {.022f,.0081f},{.0266f,.005f},{.0277f,.001f}},PIGMENT,10,shade(t,r.range(.75f,1.3f)));
        geo::lathe(f,{},{{.0274f,.0012f},{.0281f,.0008f}},BARK,6,0x472a1a);
    } else if(s==fig) {
        Tint t=r.chance(.68f)?0x382232:0x858328;
        geo::lathe(f,{},{{-.002f,.004f},{.003f,.005f},{.017f,.012f},{.029f,.022f},
                          {.039f,.024f},{.051f,.018f},{.055f,.008f},{.054f,.003f}},PIGMENT,13,t);
        geo::lathe(f,{},{{.052f,.0045f},{.055f,.003f}},BARK,10,0xa65737);
    } else {
        geo::ellipsoid(f,Y*.013f,V3(.016f),BARK,10,6,0xc18d58);
        for(int i=0;i<28;i++) {
            V3 a=normalize(radial(i*golden)+Y*r.range(-1.25f,1.25f));
            geo::tube(f,{{Y*.013f+a*.014f,.0028f},{Y*.013f+a*.019f,.0004f}},BARK,4,0xc89e49);
        }
    }
    geo::append(m,f,upright(end,axis)*scale(r.range(.86f,1.16f)));
    return end+axis*(large?.023f:.014f);
}

struct Sprig {
    MeshId id;
    V3 detail;      // Hanging crop, tuft or seed cone
    V3 tip;
    float reach;
    std::array<float,18> rings{};
    size_t start=0,finish=0;
};
V3 oliveTwig(Mesh& m,Rng& r,V3 a,V3 dir,float len) {
    int nodes=8+r.index(5);
    V3 d=normalize(dir);
    Affine twist=upright(a,d,r.range(0,PI));
    std::vector<Knot> path{{a,.0023f}};
    V3 crop{};
    for(int i=0;i<nodes;i++) {
        d=normalize(d+Y*r.range(-.061f,.099f)+radial(r.range(0,TAU))*.063f);
        a+=d*(len/nodes);
        float age=float(i)/nodes;
        path.push_back({a,mix(.0021f,.00068f,age)});
        float phi=(PI*.5f+r.range(-.127f,.127f))*i;
        V3 normal=vector(twist,radial(phi));
        for(float sign:{-1.f,1.f}) {
            V3 leaf=normalize(d*r.range(.27f+age*.34f,1.22f+age*.5f)+normal*sign);
            V3 petiole=a+leaf*r.range(.004f,.007f);
            geo::tube(m,{{a,.00089f},{petiole,.00057f}},BARK,3,0xbbba6b);
            V3 n=normalize(Y+normal*.43f+radial(r.range(0,TAU))*.72f);
            float light=r.range(.84f,1.14f)*(1+.13f*age);
            blade(m,r,petiole,leaf,n,r.range(.069f,.103f)*(1-age*.105f),
                  shade(0xbec4aa,light),shade(0xe6cbff,light));
            if(i>0&&i<6&&r.chance(.056f)) crop=fruit(m,r,a,leaf,olive);
        }
    }
    geo::tube(m,path,BARK,4,0xb2a469);
    return crop;
}
V3 oliveSpray(Mesh& m,Rng& r) {
    V3 p{},dir=normalize(Y+radial(r.range(0,TAU))*.37f),focus{};
    std::vector<Knot> spine{{-dir*.017f,.014f}};
    float angle=r.range(0,TAU);
    for(int i=0;i<6;i++) {
        p+=dir*r.range(.066f,.123f);
        spine.push_back({p,mix(.012f,.0034f,i*.2f)});
        V3 lateral=normalize(radial(angle)+dir*r.range(.29f,.94f));
        V3 side=p+lateral*r.range(.09f,.21f);
        geo::tube(m,{{p,.0055f},{mix(p,side,.52f)+Y*.016f,.0046f},{side,.0033f}},BARK,5,0xb29f76);
        int forks=i==5?4:3;
        for(int j=0;j<forks;j++) {
            V3 d=normalize(lateral*.77f+dir*.42f+radial(angle+j*golden+.31f)*.83f);
            V3 f=oliveTwig(m,r,side,d,r.range(.198f,.353f));
            if(f.y>focus.y) focus=f;
        }
        angle+=golden+r.range(-.35f,.29f);
        dir=normalize(dir+radial(angle)*r.range(.12f,.39f));
    }
    geo::tube(m,spine,BARK,6,0xaf9e85);
    oliveTwig(m,r,p,dir,.304f);
    return focus;
}

// Short, curved needles taper from a shared sheath. The ridge along
// each needle meets the lower facet on its two outside edges.
void needle(Mesh& m,V3 p,V3 d,V3 bend,float len,float size,Tint color) {
    V3 x=normalize(cross(d,bend))*size,n=normalize(cross(x,d))*size;
    V3 q=p+d*(len*.55f)+bend*.18f,t=p+d*len+bend;
    V3 a=p-x,b=p+x,c=q-x*.82f,e=q+x*.82f,f=q+n*.87f;
    m.tri(a,b,f,LEAF,color); m.tri(a,f,c,LEAF,color); m.tri(b,e,f,LEAF,color);
    m.tri(c,f,t,LEAF,color); m.tri(f,e,t,LEAF,color);
    m.tri(a,c,b,LEAF,color);m.tri(b,c,e,LEAF,color);m.tri(e,c,t,LEAF,color);
}
void cone(Mesh& m,Rng& r,V3 p,V3 d,bool stone) {
    Mesh f;
    geo::lathe(f,{},{{-.008f,.007f},{.008f,.029f},{.032f,.037f},{.077f,.032f},{.104f,.008f}},
               BARK,13,0x88613e);
    for(int i=0;i<38;i++) {
        float t=i/38.f,rr=.017f+.024f*sinf((.087f+t)*2.86f);
        float a=golden*i+r.range(-.08f,.07f);
        V3 stem=Y*(.01f+t*.091f)+radial(a)*rr;
        V3 u=radial(a+PI*.5f)*.013f,v=Y*.012f;
        V3 raised=stem+radial(a)*.005f;
        Tint col=shade(0xcca47f,r.range(.67f,1.f));
        for(V3 dir:{u,v,-u,-v}) {
            V3 b=stem+dir,c=stem+cross(radial(a),dir);
            f.tri(raised,b,c,BARK,col);
            f.tri(stem-radial(a)*.021f,c,b,BARK,shade(col,.46f));
        }
    }
    geo::append(m,f,upright(p,d)*scale(stone?r.range(.79f,1.09f):r.range(.232f,.315f)));
}
V3 pineSpray(Mesh& m,Rng& r) {
    V3 p{},dir=normalize(Y+radial(r.range(0,TAU))*.34f),focus{};
    std::vector<Knot> path{{-dir*.023f,.022f}};
    float angle=r.range(0,TAU);
    for(int i=0;i<5;i++) {
        p+=dir*r.range(.12f,.161f);
        path.push_back({p,.018f-.0024f*i});
        angle+=golden+r.range(-.38f,.47f);
        V3 d=normalize(radial(angle)+dir*r.range(.22f,1.25f));
        V3 q=p+d*r.range(.178f,.332f);
        geo::tube(m,{{p,.011f},{mix(p,q,.44f)-Y*.026f,.009f},{q,.006f}},BARK,6,0xac8047);
        for(int j=0;j<4;j++) {
            V3 candle=normalize(d+Y*.59f+radial(j*golden+angle)*.97f);
            float len=r.range(.21f,.331f);
            V3 top=q+candle*len;
            geo::tube(m,{{q,.0051f},{top,.0037f}},BARK,5,0xad8669);
            Affine twig=upright(q,candle,r.range(0,PI));
            for(int k=0;k<39;k++) {
                float a=k*golden,t=k/39.f;
                V3 u=vector(twig,radial(a+r.range(-.11f,.11f)));
                V3 node=mix(q,top,t),shoot=normalize(u+candle*(t*1.4f+r.range(-.35f,.49f)));
                V3 left=normalize(cross(candle,shoot));
                V3 bend=candle*.024f+u*.039f;
                V3 foot=node+shoot*.016f;
                geo::tube(m,{{node,.0018f},{foot,.0016f}},BARK,3,0xbda158);
                for(float sign:{-1.f,1.f}) {
                    V3 d2=normalize(shoot+left*(sign*r.range(.056f,.22f)));
                    Tint c=r.chance(.016f)?0xbe772a:shade(0x769253,r.range(.69f,1.31f)*(.87f+.24f*t));
                    needle(m,foot,d2,bend,r.range(.123f,.184f),.00131f,c);
                }
            }
        }
        if(i==2||r.chance(.123f)) {
            V3 s=normalize(d-Y*.91f);
            V3 b=mix(mix(p,q,.44f)-Y*.026f,q,.31f);
            cone(m,r,b,s,true);
            focus=b+s*.049f;
        }
        dir=normalize(dir*.96f+radial(angle)*.13f);
    }
    geo::tube(m,path,BARK,7,0x976548);
    return focus;
}

// A cypress shoot holds ranks of flattened secondary branchlets. Keels
// of imbricate scale growth break into progressively smaller paired tips.
void scales(Mesh& m,Rng& r,V3 p,V3 d,float len,Tint tint) {
    V3 bend=radial(r.range(0,TAU))*.014f;
    V3 t=p+d*len+bend;
    needle(m,p,d,bend,len,.0045f,tint);
    V3 v=normalize(cross(d,bend));
    for(int k=0;k<5;k++) {
        float a=k*.16f;
        V3 s=mix(p,t,a)-bend*(a-a*a);
        for(float sign:{-1.f,1.f}) {
            V3 u=normalize(d+v*(sign*r.range(.28f,.54f)));
            needle(m,s,u,bend*.31f,len*(.29f-a*.16f),.0026f,shade(tint,r.range(.84f,1.22f)));
        }
    }
}
V3 cypressSpray(Mesh& m,Rng& r) {
    V3 p{},tip{};
    std::vector<Knot> spine{{-Y*.021f,.014f}};
    float a=r.range(0,TAU);
    V3 axis=normalize(Y+radial(a)*.12f);
    for(int j=0;j<10;j++) {
        p+=axis*r.range(.062f,.10f);
        spine.push_back({p,.012f-.00091f*j});
        a+=golden+r.range(-.35f,.42f);
        V3 d=normalize(Y*(.77f+j*.16f)+radial(a));
        V3 end=p+d*r.range(.26f,.41f);
        geo::tube(m,{{p,.0048f},{end,.0023f}},BARK,5,0x72522b);
        for(int k=0;k<9;k++) {
            float b=golden*k+a;
            V3 base=mix(p,end,(k+1)/10.f);
            V3 tangent=normalize(d+radial(b)*r.range(.61f,1.17f));
            V3 top=base+tangent*r.range(.142f,.237f);
            geo::tube(m,{{base,.0027f},{top,.0011f}},LEAF,4,0x273b20);
            Tint t=shade(0x303e2d,r.range(.76f,1.26f)*(1+.028f*j));
            for(int l=0;l<6;l++) {
                V3 q=mix(base,top,(l+1)/6.f);
                scales(m,r,q,normalize(tangent+radial(b+l*golden)*.54f),r.range(.071f,.143f),t);
            }
            if((j==6&&k==7)||r.chance(.046f)) {
                cone(m,r,base,tangent,false);
                tip=base+tangent*.013f;
            }
        }
    }
    geo::tube(m,spine,BARK,6,0x735944);
    return tip;
}

void palmate(Mesh& m,Rng& r,V3 p,V3 dir,Species s) {
    float len=r.range(.132f,.223f);
    float fold=r.range(.18f,.46f),cup=r.range(-.15f,.06f);
    V3 d=normalize(dir),x=normalize(cross(d,Y)),n=cross(x,d);
    bool toothed=s==plane;
    Tint t=shade(toothed?0x72944b:0x84a53f,r.range(.65f,1.22f));
    // Five diverging lobes with asymmetric notches and a single point
    // at the petiole, in clockwise plan order around the midrib.
    constexpr float profile[][2]={
        {-.23f,-.072f},{-.36f,-.01f},{-.55f,.14f},{-.45f,.19f},
        {-.354f,.26f},{-.563f,.41f},{-.716f,.68f},{-.445f,.67f},
        {-.192f,.53f},{-.19f,.79f},{0,1.06f},{.148f,.849f},
        {.197f,.57f},{.447f,.72f},{.682f,.734f},{.52f,.49f},
        {.37f,.31f},{.507f,.243f},{.572f,.146f},{.38f,-.019f},{.22f,-.043f},
        {0,0}
    };
    V3 centre=p+(d*.31f+n*.058f)*len;
    V3 gauge=n*.00078f;
    constexpr int count=std::size(profile);
    std::array<V3,count> outline{};
    for(int i=0;i<count;i++) {
        auto& a=profile[i];
        float u=a[0]*r.range(.91f,1.09f),v=a[1];
        if(!toothed) {
            u*=.89f;
            if(fabsf(u)<.24f&&v>.82f) v=.894f;
        }
        outline[i]=p+(x*u+d*v+n*(cup*v*v-fold*u*u+r.range(-.061f,.06f)))*len;
    }
    outline.back()=p;
    V3 last=p,mid=mix(p,centre,.57f);
    for(int j=0;j<count*2;j++) {
        int i=j/2;
        V3 a=outline[(i+count-2)%count],b=outline[(i+count-1)%count],c=outline[i],e=outline[(i+1)%count];
        V3 edge=(j%2)?c:mix(b,c,.5f)+((c-a)-(e-b))*(toothed?.021f:.076f);
        V3 inner=mix(centre,edge,.61f)+n*(len*(.033f+.023f*sinf(j*.74f)));
        if(j==2*count-1) inner=mix(p,centre,.57f);
        V3 norm=normalize(cross(edge-centre,last-centre));
        if(dot(norm,n)<0) norm=-norm;
        V3 half=normalize(norm+n);
        m.smooth(centre,inner,mid,n,half,half,LEAF,t);
        m.smooth(mid,inner,last,half,half,norm,LEAF,t);
        m.smooth(inner,edge,last,half,norm,norm,LEAF,t);
        Tint pale=shade(t,1.27f);
        m.smooth(centre-gauge,mid-gauge,inner-gauge,-n,-half,-half,LEAF,pale);
        m.smooth(mid-gauge,last,inner-gauge,-half,-norm,-half,LEAF,pale);
        m.smooth(inner-gauge,last,edge,-half,-norm,-norm,LEAF,pale);
        if(j%2&&i%4==2)
            geo::tube(m,{{centre,.0013f},{inner,.00087f},{edge,.00021f}},LEAF,4,0xb1bb81);
        last=edge;
        mid=inner;
    }
    geo::tube(m,{{p,.0017f},{centre,.0015f}},LEAF,5,0xb8af5b);
}

V3 broadSpray(Mesh& m,Rng& r,Species s) {
    V3 p{},focus{},d=normalize(Y+radial(r.range(0,TAU))*.37f);
    float angle=r.range(0,TAU);
    int count=s==fig?4:7;
    std::vector<Knot> spine{{-Y*.017f,.021f}};
    for(int j=0;j<count;j++) {
        p+=d*r.range(.08f,.12f);
        spine.push_back({p,.018f-.0019f*j});
        angle+=golden+r.range(-.42f,.28f);
        V3 dir=normalize(radial(angle)+Y*r.range(.09f,.78f));
        V3 top=p+dir*r.range(.213f,.384f);
        geo::tube(m,{{p,.0097f},{mix(p,top,.55f)-Y*.018f,.007f},{top,.005f}},BARK,7,0xb4b0a1);
        for(int i=0;i<8;i++) {
            float t=.31f+.69f*i/7.f;
            V3 elbow=mix(p,top,.55f)-Y*.018f;
            V3 node=t<.55f?mix(p,elbow,t/.55f):mix(elbow,top,(t-.55f)/.45f);
            V3 d2=normalize(radial(i*golden+angle)+dir*.58f+Y*r.range(.05f,.62f));
            V3 petiole=node+d2*r.range(.063f,.115f);
            geo::tube(m,{{node,.0028f},{petiole,.0023f}},LEAF,5,0xcbac53);
            palmate(m,r,petiole,d2-Y*.43f,s);
            if((j==count-1&&i==5)||r.chance(.12f))
                focus=fruit(m,r,node,d2,s);
        }
    }
    geo::tube(m,spine,BARK,7,0xada899);
    return focus;
}

// A lateral shoot occupies a socket at the last permanent fork. Wind
// rotates the complete annual growth about this point, including fruit.
struct Socket {
    V3 p,axis;
    float size;
};
struct Stock {
    MeshId id;
    std::vector<Socket> buds;
    V3 cut,cutDir;
};

struct Arbor {
    Form form;
    Rng r;
    Species s;
    Stock tree{};
    Mesh m;
    Tint bark;
    V3 fork;
    Arbor(Form f,int id):form(f),r(seed+f*7291+id*2341),s(forms[f].species) {
        constexpr Tint woods[]={0xcfe4ff,0xd4956e,0xab8e73,0xd2dedf,0xc2bbaa};
        bark=woods[s];
    }
    V3 crook(float spread) {
        return (radial(r.range(0,TAU))+Y*r.range(-.72f,.75f))*spread;
    }
    void bud(V3 p,V3 d,float scale) {
        tree.buds.push_back({p,normalize(d),scale*r.range(.82f,1.14f)});
    }
    void spine(V3 a,V3 b,float base,float end,int cuts,float rough,V3 bow={}) {
        std::vector<Knot> knots;
        for(int i=0;i<=cuts;i++) {
            float t=float(i)/cuts;
            float swell=i==1?1.12f:i==0?1.24f:1;
            float pulse=4*t*(1-t);
            V3 bend=bow+crook(rough);
            knots.push_back({mix(a,b,t)+bend*pulse,mix(base,end,t)*swell*r.range(.92f,1.14f)});
        }
        wood(m,r,knots,base>.16f?32:base>.093f?16:base>.035f?11:7,
             base>.09f?.135f:.064f,bark);
    }
    void heart(float radius,float h,V3 lean) {
        // Spiral ridges in the bole fork into swollen roots and continue
        // up to the pollard. Roots dive more steeply beyond the flare.
        int count=s==olive?9:7;
        for(int i=0;i<count;i++) {
            V3 d=radial((i+r.range(-.19f,.17f))*TAU/count);
            float size=radius*r.range(.89f,1.17f);
            float spread=.85f+.32f*sinf(i*17.6f);
            V3 stub=Y*(.232f+.054f*cosf(17.3f*i))+d*(radius*.42f);
            V3 j=Y*radius*.29f+d*radius*1.036f;
            V3 v=d*(1.71f*size*spread)+crook(size*.22f)-Y*radius*.054f;
            V3 tip=d*(2.09f*size*spread)-Y*(size*2.8f);
            auto foot=mix(v,tip,.42f)+crook(size*.16f);
            wood(m,r,{{stub,radius*.39f},{mix(stub,j,.56f)+d*.014f,radius*.38f},
                {j,radius*.36f},{mix(j,v,.5f)+crook(size*.069f),radius*.291f},
                {v,radius*.166f},{foot,radius*.096f},{tip,radius*.061f}},12,.174f,bark);
        }
        fork=Y*h+lean;
        std::vector<Knot> knots{{-Y*.78f,radius*1.44f},{-Y*.11f,radius*1.39f},{Y*.121f,radius*1.25f}};
        V3 barkCord=crook(radius*.39f);
        V3 a=crook(radius*.163f);
        int n=13;
        for(int i=1;i<=n;i++) {
            float t=i/float(n);
            V3 p=mix(Y*.121f,fork,t)+(barkCord+a*sinf(TAU*t)+crook(.017f))*(4*t*(1-t));
            float rr=radius*(1.16f-.58f*t+.041f*sinf(t*10)+.302f*t*t*t);
            knots.push_back({p,rr});
        }
        wood(m,r,knots,52,s==olive?.162f:.089f,bark);
        // Long twisting strands lie in the rough grain. Shorter scales
        // peel away over the cambium at the edges of the furrows.
        Rng ridges(seed+form*57+int(radius*3151));
        for(int j=0;j<23;j++) {
            std::vector<Knot> ridge;
            float a=j*TAU/23;
            for(int i=2;i<int(knots.size());i++) {
                float t=float(i)/knots.size();
                float alpha=a+.67f*t+.081f*sinf(j+6.6f*t);
                V3 p=knots[i].p+radial(alpha)*knots[i].radius*(.985f+ridges.range(-.032f,.023f));
                float w=radius*ridges.range(.027f,.064f);
                if(i==2||i==int(knots.size())-1) p-=radial(alpha)*radius*.28f;
                ridge.push_back({p,w});
            }
            wood(m,ridges,ridge,5,.15f,shade(bark,ridges.range(.46f,1.23f)));
        }
        if(s==olive||s==plane) for(int j=0;j<7;j++) {
            std::vector<Knot> cord;
            for(int i=2;i<int(knots.size())-1;i++) {
                float t=float(i)/(knots.size()-1);
                float a=TAU*j/7+t*1.34f+sinf(t*4+j)*.31f;
                V3 p=knots[i].p+radial(a)*knots[i].radius*(.73f+.29f*sinf(PI*t));
                cord.push_back({p,radius*(.089f+.039f*sinf(t*14+j))});
            }
            wood(m,r,cord,10,.14f,shade(bark,r.range(.75f,1.19f)));
        }
        for(int j=0;j<3;j++) {
            int i=5+2*j+r.index(5);
            V3 d=normalize(radial(2.58f*j+1.17f)+Y*r.range(.19f,1.13f));
            float len=radius*r.range(1.25f,2.01f);
            scar(m,r,knots[i].p,d,len,radius*r.range(.23f,.47f),bark);
            if(!j) { tree.cut=knots[i].p+d*len; tree.cutDir=d; }
        }
    }
    // Grow from the branch elbow through three to seven irregular orders
    // of twig forks. Set spread from the growth habit and available light.
    void crown(V3 a,V3 end,float radius,float size,int fingers,float lift=0) {
        V3 d=normalize(end-a),u=side(d),v=cross(d,u);
        V3 elbow=mix(a,end,.50f)+crook(size*.21f)-Y*(size*.06f);
        spine(a,elbow,radius,radius*.73f,6,size*.05f);
        spine(elbow,end,radius*.79f,radius*.34f,5,size*.047f);
        if(r.chance(.57f)) {
            V3 broken=normalize(u+Y*.34f);
            scar(m,r,elbow,broken,radius*1.76f,radius*.35f,bark);
        }
        float phi=r.range(0,TAU);
        for(int j=0;j<fingers;j++) {
            phi+=golden+r.range(-.49f,.41f);
            V3 ray=u*cosf(phi)+v*sinf(phi);
            V3 stem=j%3==1?elbow:end;
            V3 seek=j==0?d:normalize(d*r.range(.02f,1.17f)+ray+Y*lift);
            V3 tip=stem+seek*size*r.range(.27f,.62f);
            spine(stem,tip,radius*.31f,.0145f,4,size*.031f);
            bud(tip,seek*.64f+Y*lift+crook(.21f),size*.96f);
            for(int k=0;k<(s==fig?1:2);k++) {
                V3 q=normalize(radial(r.range(0,TAU))+seek*.46f+Y*r.range(-.29f,.76f));
                V3 p=tip+q*r.range(.123f,.33f)*size;
                spine(tip,p,.018f,.011f,3,.017f);
                bud(p,q+Y*lift,size*r.range(.77f,1.13f));
            }
        }
    }
    void openBowl(bool small) {
        // Pruned olives are lower in the centre. In open ground the limbs
        // spread wider and hang closer to the rocks.
        float h=small?1.15f:1.53f;
        heart(small?.242f:.372f,h,crook(.167f));
        int n=small?6:7;
        float turn=r.range(0,TAU);
        for(int i=0;i<n;i++) {
            float phi=turn+i*TAU/n+r.range(-.18f,.19f);
            float reach=r.range(1.13f,1.58f)*(small?.88f:1);
            float rise=r.range(.94f,1.87f)*(small?.87f:1);
            V3 end=radial(phi)*reach+Y*(rise+h);
            crown(fork,end,r.range(.106f,.178f),small?.89f:1,small?5:6,.46f);
        }
        for(int j=0;j<2;j++)
            crown(fork,radial(turn+j*2.77f)*.71f+Y*(small?3.32f:4.18f),
                  small?.113f:.137f,.97f,4,.68f);
    }
    void sacred() {
        heart(.416f,1.92f,{-.18f,0,.127f});
        // The valued crop is kept on several long leaders. The two high
        // north branches grow over the open flags at the eastern end.
        for(V3 end:std::array<V3,7>{{{-1.48f,3.35f,.37f},{-.88f,4.32f,1.18f},
                {.78f,4.21f,1.21f},{1.46f,3.2f,.24f},{-.92f,5.69f,.21f},
                {.53f,5.98f,-.21f},{.92f,5.76f,-1.38f}}})
            crown(fork,end,.163f,1,6,.19f);
        crown(fork,{.42f,2.64f,-1.63f},.161f,.92f,6,.15f);
        crown(fork,{1.23f,6.13f,-1.84f},.146f,.85f,4,.29f);
        crown(fork,{1.23f,6.07f,-1.52f},.121f,.91f,4,.19f);
        crown(fork,{1.39f,3.14f,-1.42f},.112f,.99f,4,.087f);
    }
    void terrace() {
        heart(.393f,1.55f,{.153f,0,.39f});
        for(V3 end:std::array<V3,6>{{{-1.45f,3.31f,.43f},{-.97f,4.31f,1.12f},
                    {-.68f,3.63f,-1.45f},{.84f,2.51f,-.92f},
                    {-.13f,4.61f,-.41f},{.86f,4.72f,.42f}}})
            crown(fork,end,.159f,.95f,6,.39f);
        V3 knee{1.53f,2.91f,1.22f},elbow{1.726f,4.29f,1.452f};
        spine(fork,knee,.234f,.169f,9,.077f,{.145f,-.114f,.061f});
        scar(m,r,knee,X+Y*.73f,.224f,.071f,bark);
        crown(knee,{1.94f,2.81f,2.18f},.098f,.83f,3,.28f);
        // An exposed, wind-pruned limb sweeps nearly level along the
        // terrace before its live tips turn upward again.
        V3 knuckle{2.28f,4.87f,1.94f},joint{2.77f,5.01f,2.346f},last{3.16f,5.11f,2.86f};
        seam(m,{{knee,.183f},{{1.76f,3.57f,1.24f},.159f},{elbow,.127f},
                {{1.89f,4.58f,1.65f},.154f},{{2.15f,4.667f,1.77f},.129f},
                {knuckle,.083f},{{2.47f,4.95f,2.12f},.075f},{joint,.063f},
                {{2.961f,5.08f,2.511f},.048f},{last,.027f}},bark,85);
        crown(elbow,{1.41f,5.12f,1.59f},.111f,.81f,3,.78f);
        V3 first{2.41f,5.32f,2.21f},second{2.81f,5.28f,2.32f};
        seam(m,{{knuckle,.046f},{{2.31f,5.08f,2.04f},.036f},{first,.023f}},bark,36);
        seam(m,{{joint,.029f},{{2.72f,5.16f,2.33f},.021f},{second,.017f}},bark,28);
        crown(first,{2.44f,5.77f,2.44f},.029f,.74f,4,.37f);
        crown(second,{2.97f,5.79f,2.27f},.027f,.79f,4,.27f);
        V3 near{2.17f,4.92f,2.33f};
        seam(m,{{knuckle,.03f},{{2.21f,4.93f,2.18f},.019f},{near,.012f}},bark,31);
        bud(near,{.15f,-.19f,.76f},.81f);
        bud(near,{-.22f,.17f,.78f},.78f);
        bud(near,{.28f,.33f,.52f},.86f);
        for(V3 d:{V3{.12f,-.09f,.31f},V3{.26f,.07f,.04f},V3{-.09f,.23f,.25f}}) {
            spine(last,last+d,.027f,.012f,7,.013f);
            bud(last+d,d,.83f);
            bud(last+d,d+Y*.16f,.66f);
        }
    }
    void potter() {
        heart(.218f,2.24f,{-.42f,0,-.07f});
        for(V3 end:std::array<V3,5>{{{.32f,3.64f,-.45f},{.29f,4,.41f},
                       {-.68f,4.73f,-.21f},{-.62f,3.61f,.47f},{-1.16f,3.69f,-.44f}}})
            crown(fork,end,.088f,.69f,5,.56f);
        V3 bend{-1.29f,3.45f,-.23f};
        spine(fork,bend,.128f,.101f,9,.046f,{.10f,.032f,.08f});
        crown(bend,{-1.98f,4.53f,-.24f},.092f,.75f,5,.69f);
        crown(bend,{-1.87f,3.34f,-.52f},.081f,.62f,4,.43f);
        V3 lead{-2.79f,4.933f,-.18f};
        seam(m,{{{-1.98f,4.53f,-.24f},.048f},{{-2.37f,4.76f,-.29f},.034f},
                {{-2.54f,4.77f,-.25f},.025f},{lead,.017f}},bark,27);
        for(int i=0;i<8;i++) {
            V3 d=normalize(radial(i*golden)*.77f+Y*.63f);
            V3 tip=lead+d*.133f;
            spine(lead,tip,.013f,.007f,3,.009f);
            bud(tip,d,.601f);
        }
        for(int i=0;i<6;i++) {
            V3 d=normalize(-X*.44f+Y*.25f+radial(i*golden)*.61f);
            V3 tip=bend+d*.199f;
            spine(bend,tip,.018f,.011f,3,.012f);
            bud(tip,d,.592f);
        }
    }
    void compact() {
        heart(.154f,1.84f,{.114f,0,.127f});
        for(int i=0;i<5;i++) {
            V3 end=radial(i*golden)*r.range(.25f,.42f)+Y*r.range(2.59f,3.81f);
            crown(fork,end,.081f,.612f,3,.79f);
        }
    }
    void tall(bool narrow) {
        float h=forms[form].height;
        float rr=narrow?.179f:.245f;
        heart(rr,1.28f,crook(.092f));
        V3 d=crook(.31f);
        std::vector<Knot> leader{{fork,rr}};
        float phi=r.range(0,TAU);
        int n=narrow?19:22;
        for(int i=0;i<n;i++) {
            float t=i/float(n);
            float height=1.39f+t*(h-1.72f);
            V3 start=Y*height+d*t*t+crook(.025f)+fork-Y*fork.y;
            float size=rr*(1-t*.93f);
            leader.push_back({start,size});
            float span=(narrow?.758f:1.176f)*powf(1-t,.57f)*(1+.14f*sinf(t*7.4f));
            for(int j=0;j<6;j++) {
                phi+=golden+r.range(-.38f,.36f);
                float reach=span*r.range(.67f,1.11f);
                V3 radialDir=radial(phi);
                V3 tip=start+radialDir*reach+Y*r.range(.21f,.66f);
                float radius=std::min(size*.52f,.039f);
                spine(start,tip,radius,radius*.43f,4,.024f,-Y*.057f);
                bud(tip,radialDir*r.range(-.14f,.36f)+Y,(narrow?1.062f:1.26f)*(t>.86f?.74f:1));
            }
        }
        wood(m,r,leader,17,.079f,bark);
        bud(leader.back().p,Y,.998f);
    }
    void canopy(bool resin) {
        float h=resin?4.21f:2.48f;
        heart(resin?.351f:.472f,h,crook(.26f));
        int n=resin?10:8;
        float turn=r.range(0,TAU);
        for(int i=0;i<n;i++) {
            float phi=turn+i*TAU/n+r.range(-.19f,.21f);
            float span=r.range(2.79f,resin?4.19f:3.22f);
            V3 d=radial(phi),knee=fork+d*r.range(.79f,1.62f)+Y*r.range(1.52f,2.37f);
            float y=resin?8.67f-.396f*(span-2):r.range(5.37f,7.62f);
            V3 takeoff=fork-Y*(.28f*(i%3));
            spine(takeoff,knee,.161f,.138f,8,.066f,-Y*.21f);
            crown(knee,d*span+Y*(y+r.range(-.53f,.41f)),.142f,resin?1.27f:1.32f,5,.82f);
        }
        for(int i=0;i<3;i++)
            crown(fork,radial(turn+i*golden)*1.15f+Y*(resin?9.19f:8.25f),
                  .142f,1.12f,5,.72f);
    }
    Stock grow(Scene& scene) {
        switch(form) {
        case crop: case slope: openBowl(form==slope);break;
        case precinct: sacred();break;
        case workshop: potter();break;
        case crest: terrace();break;
        case garden: compact();break;
        case spire: case plume: tall(form==spire);break;
        case umbrella: case fountain: canopy(form==umbrella);break;
        default: break;
        }
        tree.id=scene.addMesh(label(form),std::move(m));
        return std::move(tree);
    }
};

struct Plot {
    Form form;
    V3 p;
    float yaw,size,height;
    bool court;
    uint64_t seed;
    float heightLimit=0;
};
struct Growth {
    const Sprig *bud;
    Affine pose;
    Tint color;
    Motion motion;
};
struct Grove {
    World& w;
    bool survey=std::getenv("POLIS_BOTANY");
    std::array<std::vector<Sprig>,nSpecies> sprigs;
    std::array<std::vector<Stock>,nForms> bases;
    std::array<int,nForms> totals{};
    std::vector<Plot> trees;
    std::array<int,nForms> study{};
    std::array<V3,nForms> details{},eyes{};
    std::array<V3,nForms> cuts{},cutDirs{};
    std::array<int,nForms> sprigCounts{};
    explicit Grove(World& w):w(w) { study.fill(-1); }
    // Reusable foliage meshes close to their individual attachment points.
    void nursery() {
        constexpr int batch[]={31,18,19,14,13};
        for(int k=0;k<nSpecies;k++) {
            Species s=Species(k);
            size_t tris=w.s.tris.size();
            for(int i=0;i<batch[k];i++) {
                Rng rng(seed+k*47719+i);
                Mesh m;
                Sprig bud{};
                if(s==olive) bud.detail=oliveSpray(m,rng);
                if(s==pine) bud.detail=pineSpray(m,rng);
                if(s==cypress) bud.detail=cypressSpray(m,rng);
                if(s==fig||s==plane) bud.detail=broadSpray(m,rng,s);
                for(auto& t:m.tris) for(V3 p:{t.a,t.a+t.e1,t.a+t.e2}) {
                    bud.reach=std::max(bud.reach,length(p));
                    if(p.y>bud.tip.y) bud.tip=p;
                    int at=std::clamp(int((p.y+.4f)*10),0,17);
                    bud.rings[at]=std::max(bud.rings[at],width(p));
                }
                bud.start=w.s.tris.size();
                bud.id=w.s.addMesh("vegetation.annual",std::move(m));
                bud.finish=w.s.tris.size();
                sprigs[k].push_back(bud);
            }
            if(survey) std::fprintf(stderr,"annual growth species=%d triangles=%zu\n",k,w.s.tris.size()-tris);
        }
        for(int i=0;i<nForms;i++) {
            constexpr int stems[]={6,6,1,1,1,4,3,4,4,2};
            size_t tris=w.s.tris.size();
            for(int j=0;j<stems[i];j++) bases[i].push_back(Arbor(Form(i),j).grow(w.s));
            if(survey) std::fprintf(stderr,"bole %s, %zu triangles, %zu sockets\n",
                forms[i].name,w.s.tris.size()-tris,bases[i][0].buds.size());
        }
    }
    // Try several directions through the foliage to see the hanging
    // fruit. Only the fixed inspection camera uses this query.
    V3 opening(Form form,V3 p,const std::vector<Growth>& shoots,const Affine& stem) {
        Species s=forms[form].species;
        float range=s==olive?.248f:s==pine?.37f:s==cypress?.173f:.38f;
        float radius=s==olive?.018f:s==pine?.072f:s==cypress?.025f:.036f;
        V3 best{};
        float score=1e6f;
        for(int i=0;i<22;i++) {
            float a=i*golden+1.23f;
            V3 d=normalize(radial(a)+Y*(.71f*sinf(a*2.3f)-.29f));
            float cost=.053f*(1-dot(d,Z))+.035f*(1-dot(d,X));
            if(cost>=score) continue;
            for(auto& q:shoots) {
                Affine rest=stem*q.pose*rotate(q.motion.axis,q.motion.angle*sinf(q.motion.phase));
                Affine inv=inverse(rest);
                V3 ray=vector(inv,d),eye=point(inv,p);
                if(length(eye)>q.bud->reach+length(ray)*range) continue;
                for(size_t k=q.bud->start;k<q.bud->finish;k++) {
                    auto& tri=w.s.tris[k];
                    V3 n=cross(ray,tri.e2),u=eye-tri.a;
                    float det=dot(n,tri.e1);
                    if(fabsf(det)<1.e-14f) continue;
                    float t=dot(u,n)/det;
                    if(t<0||t>1) continue;
                    V3 q=cross(u,tri.e1);
                    float v=dot(ray,q)/det;
                    if(v<0||t+v>1) continue;
                    float dist=dot(q,tri.e2)/det;
                    if(dist>radius&&dist<range) cost+=1+(dist/range);
                    if(cost>=score) break;
                }
                if(cost>=score) break;
            }
            if(cost<score) {score=cost;best=p+d*range;}
        }
        return best;
    }
    void plant(int index) {
        auto [f,p,yaw,size,h,court,key,heightLimit]=trees[index];
        Species species=forms[f].species;
        auto& cuttings=sprigs[species];
        Rng rng(key);
        const Stock& tree=bases[f][rng.index(bases[f].size())];
        Affine heading=rotY(yaw);
        float variation=rng.range(.83f,1.02f);
        float drift=dot(p,wind)*(-.481f);
        float windSpeed=court?.53f:(p.y>55?1.14f:.93f);
        float rush=.35f+.043f*sinf(.27f*drift);
        std::vector<Growth> shoots;
        shoots.reserve(tree.buds.size());
        float reach=0;
        for(auto& bud:tree.buds) {
            const auto& spray=cuttings[rng.index(cuttings.size())];
            V3 d=normalize(bud.axis+radial(rng.range(0,TAU))*.15f);
            Affine pose=upright(bud.p,d,rng.range(0,TAU))*scale(bud.size);
            Motion motion;
            V3 dir=vector(heading,d);
            V3 localWind=wind+X*rng.range(-.17f,.18f);
            motion.axis=normalize(vector(inverse(heading*pose),cross(dir,localWind)));
            motion.angle=windSpeed*rng.range(.033f,.093f)*(species==cypress?.47f:1);
            motion.phase=drift+dot(vector(heading,bud.p),wind)*(-.53f)+rng.range(-.62f,.63f);
            motion.hz=rng.chance(.75f)?rush:rng.range(.63f,.97f);
            V3 tint0={rng.range(.77f,1.01f),rng.range(.87f,1.03f),rng.range(.81f,1.06f)};
            Tint col=tint(tint0*(rng.range(.81f,1.15f)*variation));
            if(species==olive) col=tint(mix(untint(col),V3(.99f,1,1),.61f));
            shoots.push_back({&spray,pose,col,motion});
            if(court||f==crop||f==precinct) {
                // Ring-wise swept bounds on each shoot, including maximum
                // angular displacement under the sea breeze.
                for(int i=0;i<18;i++) if(spray.rings[i]>0) {
                    float y=(i+.5f)*.1f-.4f;
                    float r=bud.size*(spray.rings[i]+.05f+motion.angle*spray.reach);
                    reach=std::max(reach,width(bud.p+pose.y*y)+r);
                }
            }
        }
        float xz=size;
        if(court) xz=std::min(xz,1.485f/reach);
        else if(f==crop) xz=std::min(xz,2.798f/reach);
        else if(f==precinct) xz=.974f;
        V3 dims{xz,h,xz};
        if(f==workshop) dims={.86f,.941f,.65f};
        if(heightLimit>0) {
            // Include every shoot's reach about its wind pivot. Scale the
            // whole tree about the root without changing the planting gap.
            float top=forms[f].height;
            for(const auto& q:shoots)
                top=std::max(top,q.pose.p.y+length(q.pose.x)*q.bud->reach);
            dims=V3(std::min(h,heightLimit/top));
        }
        Affine stem=translate(p)*heading*scale(dims);
        w.s.place(tree.id,stem,INHERIT,tint(V3(rng.range(.75f,1.03f))),{},label(f));
        V3 detail{};
        float score=-10000;
        V3 low{1e6f},high{-1e6f};
        float down=1000,rad=0,line=1000;
        for(auto& q:shoots) {
            auto a=stem*q.pose;
            if(survey&&(f==workshop||f==precinct)) {
                // Bound every point of every triangle at maximum wind
                // deflection. The remote edge of the small court has two
                // easements, separated by the height of the laundry.
                float safe=maxcomp(dims)*length(q.pose.x)*q.bud->reach*q.motion.angle;
                for(size_t k=q.bud->start;k<q.bud->finish;k++) {
                    auto& tri=w.s.tris[k];
                    for(V3 b:{tri.a,tri.a+tri.e1,tri.a+tri.e2}) {
                        V3 v=point(a,b);
                        low=minv(low,v-V3(safe));
                        high=maxv(high,v+V3(safe));
                        if(v.y-safe<24.6f) down=std::min(down,v.x-safe);
                        rad=std::max(rad,width(v-p)+safe);
                        V3 crossing{clamp(v.x,99.902f,104.098f),std::min(v.y,24.4f),16.35f};
                        line=std::min(line,length(v-crossing)-safe);
                    }
                }
            }
            w.s.place(q.bud->id,a,INHERIT,q.color,q.motion,label(f));
            if(index==study[f]) {
                auto rest=a*rotate(q.motion.axis,q.motion.angle*sinf(q.motion.phase));
                V3 candidate=point(rest,q.bud->detail);
                float rank=dot(candidate-p,V3{.35f,.12f,1});
                if(rank>score) { score=rank; detail=candidate; }
            }
        }
        if(index==study[f]) {
            details[f]=detail;
            eyes[f]=opening(f,detail,shoots,stem);
            cuts[f]=point(stem,tree.cut);
            cutDirs[f]=normalize(vector(stem,tree.cutDir));
        }
        if(survey&&(f==workshop||f==precinct))
            std::fprintf(stderr,"%s envelope %.3f..%.3f x %.3f..%.3f, low X %.3f, radius %.3f, line %.3f\n",
                forms[f].name,low.x,high.x,low.z,high.z,down,rad,line);
        totals[f]++;
        sprigCounts[f]+=int(tree.buds.size());
        w.anchors.push_back({"tree-root",p,yaw});
        float rr=clamp(size*.55f,.351f,.6f);
        w.occupy(p.x-rr,p.z-rr,p.x+rr,p.z+rr);
        if(survey&&(index==study[f]||court))
            std::fprintf(stderr,"tree %s at %.3f %.3f %.3f, width %.3f height %.3f, crown limit %.3f, detail %.4f %.4f %.4f\n",
                         forms[f].name,p.x,p.y,p.z,xz,h,xz*reach,detail.x,detail.y,detail.z);
    }
    void add(Form f,V3 p,float yaw,float size,float height,bool court=false,bool inspect=false) {
        uint64_t id=seed+uint64_t((p.x+1750)*381)*47321+uint64_t((p.z+1750)*517)*53027;
        if(inspect||study[f]<0) study[f]=int(trees.size());
        trees.push_back({f,p,yaw,size,height,court,id});
    }
    // The garden at the workshop is trained over the low parapet.
    // Elsewhere the annual growth is pruned to the width of the court.
    void entrusted() {
        for(const auto& a:w.anchors) {
            V3 p=a.p;
            float x=p.x,z=p.z;
            Rng rng(seed+uint64_t((x+350)*5271)*7357+uint64_t((z+714)*3817));
            float yaw=rng.range(0,TAU);
            if(a.tag=="tree-court") {
                if(fabsf(x-105.73f)<.1f&&fabsf(z-15.554f)<.1f)
                    add(workshop,p,0,1,1);
                else if(rng.chance(.565f)&&!(x>86&&x<118))
                    add(rng.chance(.67f)?spire:plume,p,yaw,rng.range(.92f,1.04f),rng.range(.94f,1.34f),true);
                else add(garden,p,yaw,rng.range(.91f,1.12f),rng.range(1.08f,1.56f),true);
            } else if(a.tag=="tree") {
                if(x>=22&&x<=140&&z<=-48) {
                    if(x==115) add(precinct,p,0,1,1);
                    else if(x==27||x==36||x==133||x==128||x==108)
                        add(x==36||x==128?plume:spire,p,yaw,.83f,rng.range(.57f,.77f));
                    else add(crop,p,yaw,.91f,rng.range(.77f,1.16f));
                } else if(x<-80) {
                    if(z<-50) add(slope,p,yaw,1.18f,1.26f);
                    else if(fabsf(x+94.72f)<.2f || fabsf(x+159.16f)<.2f) add(umbrella,p,yaw,1.09f,1.16f);
                    else if(fabsf(x+99.83f)<.2f || fabsf(x+154.53f)<.2f) add(plume,p,yaw,1.08f,1.08f);
                    else add(crop,p,yaw,.96f,rng.range(1.26f,1.43f));
                } else {
                    if(x==-23||x==-34||x==4)
                        add(fountain,p,yaw,.953f,rng.range(.95f,1.08f),false,x==-23);
                    else if(x==-51) add(spire,p,yaw,.9f,1);
                    else add(crop,p,yaw,.93f,.985f);
                }
            }
        }
    }
    void terraces() {
        int n=0;
        for(const auto& row:w.paths) {
            if(row.tag!="olive-row"||row.points.size()<2) continue;
            auto& path=row.points;
            Rng rng(seed+5671+n++);
            float a=path.front().x,b=path.back().x;
            float step=rng.range(5.978f,6.16f);
            int count=int((b-a)/step)+1;
            float first=a+(b-a-(count-1)*step)*rng.range(.26f,.72f);
            for(int k=0;k<count;k++) {
                float x=clamp(first+k*step+rng.range(-.181f,.18f),a,b);
                float u=(x-a)/(b-a)*(path.size()-1);
                int j=std::min(int(u),int(path.size())-2);
                float z=mix(path[j].z,path[j+1].z,u-j)+rng.range(-.36f,.32f);
                if(k>0&&k<count-1&&rng.chance(.038f)) continue;
                float scale=rng.range(.79f,1.02f);
                add(crop,floorAt(x,z),rng.range(0,TAU),scale,scale*rng.range(.87f,1.11f),
                    false,n==1&&k==count/2);
            }
        }
    }
    bool blocked(float x,float z,float radius) {
        auto rect=[&](float l,float a,float r,float b) {
            return x+radius>l&&x-radius<r&&z+radius>a&&z-radius<b;
        };
        if(x<-188&&x>-943&&fabsf(farmRoadZ(x)-z)<(3+radius)*1.24f) return true;
        if(rect(-269,-173,-250,-149)) return true;
        if(rect(-369,-43,-232,31)||rect(-567,-142,-449,-55)||rect(240,-6,372,74)||
           rect(260,-72,356,-7)||rect(-127,-255,-31,-182)||rect(-9,-267,110,-195)||
           rect(-366,-294,-250,-226)) return true;
        if(fabsf(x)>229||z<-172||z>162) return false;
        if(rect(-155,136,155,152)||rect(-146,97,-83,138)||rect(-16,82,-4,142)||
           rect(-173,-91,-81,-18)||rect(22,-126,140,-48)||rect(-60,14,34,82)||
           rect(38,-48,58,26)||rect(34,26,54,44)||rect(86,4,118,124)||
           rect(100,124,104,136)||rect(-220,45,216,51)) return true;
        for(const auto& lot:housing::plan) if(rect(lot.left,lot.north,lot.right,lot.south)) return true;
        // Preserve the wall stairs and tower approaches in partial worlds.
        V3 a{-194,0,142};
        for(V3 b:{V3{-211,0,-82},V3{-128,0,-157},V3{135,0,-163},V3{209,0,-95},V3{190,0,142}}) {
            V3 q=V3{x,0,z}-a,v=b-a;
            if(length(q-v*saturate(dot(q,v)/dot(v,v)))<6.25f+radius) return true;
            a=b;
        }
        return w.occupied(x-radius,z-radius,x+radius,z+radius);
    }
    bool free(float x,float z,float gap) {
        for(const auto& t:trees) {
            float reach=t.size*forms[t.form].spread;
            if(fabsf(t.p.x-x)>reach+gap) continue;
            float d2=(x-t.p.x)*(x-t.p.x)+(z-t.p.z)*(z-t.p.z);
            if(d2<(gap+reach*.81f)*(gap+reach*.81f)) return false;
        }
        return true;
    }
    bool selfSown(Rng& r,Form f,float x,float z,float size,float height,bool inspect=false,
                  float limit=.512f) {
        float rad=size*forms[f].spread;
        if(blocked(x,z,rad)||!free(x,z,rad*.66f)) return false;
        auto p=floorAt(x,z);
        if(p.y<1.16f||p.y>271) return false;
        for(V3 u:{X,-X,Z,-Z}) {
            V3 q=p+u*(size*.71f);
            if(fabsf(ground(q.x,q.z)-p.y)>size*limit) return false;
        }
        add(f,p,r.range(0,TAU),size,height,false,inspect);
        return true;
    }
    void town() {
        Rng rng(seed+47251);
        // Crown breaks between housing terraces and public space. Preserve
        // intervals wide enough for circulation beside the stoas and sheds.
        for(auto p:std::array<V3,14>{{{-65,0,35},{-64,0,38.1f},{-64,0,55},
                {37,0,55},{36.5f,0,58.8f},{37,0,71},{36,0,11.3f},{35.4f,0,5.5f},
                {-.9f,0,-11},{-1,0,-14.7f},{-.7f,0,-34},{-1.27f,0,-68},
                {-1,0,-74},{-1,0,-92}}})
            selfSown(rng,rng.chance(.5f)?plume:spire,p.x,p.z,.92f,rng.range(.71f,1.18f));
        for(int i=0;i<340;i++) {
            float x=rng.range(-3,166),z=rng.range(-44,-14);
            if(x>38&&x<58) continue;
            Form f=rng.chance(.26f)?spire:slope;
            float k=rng.range(.66f,1.11f);
            selfSown(rng,f,x,z,k,k*rng.range(.89f,1.12f));
        }
        for(int i=0;i<200;i++) {
            float x=rng.range(1,177),z=rng.range(-151,-121);
            Form f=rng.chance(.31f)?plume:slope;
            float k=rng.range(.76f,1.13f);
            selfSown(rng,f,x,z,k,k*rng.range(.86f,1.19f));
        }
        for(auto [x,z]:std::array<std::pair<float,float>,5>{{
                {88.71f,132.53f},{96,129.36f},{109.32f,131.5f},{114.33f,127.52f},{115.35f,132.41f}}})
            selfSown(rng,slope,x,z,1.11f,1.22f);
        for(int i=0;i<28;i++) {
            float x=rng.range(86,118),z=rng.range(125,135);
            if(x>98&&x<106) continue;
            float k=rng.range(.69f,1.12f);
            Form f=rng.chance(.12f)?spire:slope;
            selfSown(rng,f,x,z,k,k*rng.range(.92f,1.29f));
        }
        // Fringe beyond the paved grade, by the two landward ends of
        // the quay, and beside both east and west gables of the sheds.
        for(int i=0;i<66;i++) {
            float x=rng.range(151,182)*(i%2?-1:1),z=rng.range(135,147);
            float k=rng.range(.75f,1.08f);
            selfSown(rng,rng.chance(.061f)?plume:crop,x,z,k,k*rng.range(.87f,1.19f));
        }
        // Thin margins near the roofs leave room for the columnar growth
        // of cypress. Keep the ground slopes clear of the stepped links.
        for(float x:{-81.f,-91.f,-96.2f,-105.f,-109.f,-146.f,-157.5f,-163.f,-169.f})
            selfSown(rng,spire,x,rng.range(-16.32f,-15.72f),1,rng.range(.86f,1.23f));
        for(float z:{103.f,108.f,112.f,126.f,131.f})
            selfSown(rng,spire,-146.5f,z,.87f,rng.range(1.02f,1.34f));
        for(float z:{-45.5f,-51.f,-69.f,-73.f,-74.4f,-88.f})
            selfSown(rng,spire,-79.5f,z,.93f,rng.range(.91f,1.48f));
        for(int i=0;i<146;i++) {
            float x=rng.range(1,32),z=rng.range(-41,-14.2f);
            float k=rng.range(.78f,1.22f);
            selfSown(rng,rng.chance(.34f)?spire:slope,x,z,k,k*rng.range(1,1.18f));
        }
        for(int i=0;i<170;i++) {
            float z=rng.range(-94,133);
            float x=-211+(82+z)*(17.f/224.f)+rng.range(7.5f,12);
            float k=rng.range(.76f,1.02f);
            selfSown(rng,rng.chance(.32f)?plume:slope,x,z,k,k*rng.range(1,1.38f));
        }
        for(int i=0;i<97;i++) {
            float z=rng.range(-117,135);
            float x=209-(95+z)*(19.f/237.f)-rng.range(7.5f,12);
            float k=rng.range(.68f,1.06f);
            selfSown(rng,rng.chance(.32f)?spire:slope,x,z,k,k*rng.range(1,1.38f));
        }
        // Younger cypresses below the sightline across the theatre rim.
        for(float x:{-147.f,-151.f,-156.f,-128.f,-119.f,-88.f,-105.f,-111.f}) {
            if(selfSown(rng,spire,x,-92.5f,1.02f,rng.range(.83f,1.21f)))
                trees.back().heightLimit=x==-128?7.f:x==-119?7.5f:x==-111?8.6f:x==-147?9.f:0;
        }
        for(int i=0;i<88;i++) {
            float x=rng.range(-157,-118),z=rng.range(-135,-107);
            selfSown(rng,rng.chance(.24f)?spire:slope,x,z,.86f,rng.range(.92f,1.08f));
        }
        // With the theatre in place use its two unworked upper corners.
        // The outer passage, drain and the two camera paths remain clear.
        for(auto [x,z]:std::array<std::pair<float,float>,10>{{
                {-165.4f,-83.4f},{-159.4f,-84.3f},{-168.7f,-78.2f},{-169.2f,-72},
                {-168,-68.9f},{-89,-83},{-97.4f,-86.5f},{-88,-75},
                {-93.6f,-82.61f},{-102.9f,-87.3f}}}) {
            V3 p=floorAt(x,z);
            if(hypotf(x+127,z+45)<46||hypotf(x+155,z+87)<4.7f||!free(x,z,1.57f)) continue;
            bool viable=true;
            for(V3 offset:{X,-X,Z,-Z}) {
                V3 q=p+offset*.63f;
                if(fabsf(ground(q.x,q.z)-p.y)>.47f) viable=false;
            }
            if(!viable) continue;
            Form f=z<-84&&x<-110?spire:slope;
            add(f,p,rng.range(0,TAU),.961f,rng.range(.89f,1.18f));
            if(survey) std::fprintf(stderr,"theatre margin %.3f %.3f %.3f\n",p.x,p.y,p.z);
        }
    }
    void woodland() {
        Rng rng(seed+31527);
        // Group by parent, leaving the stoniest faces and the skyline
        // broken. Pine stands occupy broader pockets on the upper slopes.
        auto stand=[&](float x,float z,int attempts,float spread) {
            bool resin=rng.chance(.58f);
            bool narrow=!resin&&rng.chance(.31f);
            float vigor=rng.range(.82f,1.11f);
            for(int j=0;j<attempts;j++) {
                float phi=rng.range(0,TAU),distance=sqrtf(rng.unit())*spread;
                float X=x+cosf(phi)*distance,Z=z+sinf(phi)*distance;
                Form f=narrow?(rng.chance(.59f)?plume:spire):resin?umbrella:slope;
                if(rng.chance(.24f)) f=rng.chance(.72f)?slope:umbrella;
                float size=vigor*rng.range(.77f,1.17f);
                selfSown(rng,f,X,Z,size,size*rng.range(.77f,1.18f));
            }
        };
        for(int i=0;i<98;i++) {
            float x=rng.range(-465,461),z=rng.range(-422,215);
            if(fabsf(x)<213&&z>-154) continue;
            stand(x,z,8+rng.index(14),rng.range(12,37));
        }
        for(int i=0;i<55;i++) {
            float x=rng.range(-780,816),z=rng.range(-811,241);
            if(fabsf(x)<439&&z>-397) continue;
            stand(x,z,5+rng.index(13),rng.range(14,52));
        }
        // West-facing draws, planted in pockets across the grain of the
        // slope. Keep a belt of exposed limestone between stands.
        for(int i=0;i<68;i++) {
            float x=rng.range(-317,-216),z=rng.range(-218,114);
            stand(x,z,6+rng.index(9),rng.range(11,29));
        }
        for(int i=0;i<147;i++) {
            float x=rng.range(-399,-201),z=rng.range(-231,99);
            if(z>24&&x<-324) continue;
            int n=3+rng.index(8);
            for(int j=0;j<n;j++) {
                V3 u=radial(rng.range(0,TAU))*rng.range(1,23);
                float size=rng.range(.74f,1.41f);
                selfSown(rng,rng.chance(.07f)?umbrella:slope,x+u.x,z+u.z,
                         size,size*rng.range(.94f,1.22f),false,.681f);
            }
        }
    }

    void inspections() {
        for(int i=0;i<nForms;i++) {
            if(study[i]<0) continue;
            auto& t=trees[study[i]];
            float h=forms[i].height*t.height;
            V3 p=t.p,centre=p+Y*h*.496f;
            auto view=[&](std::string name,V3 eye,V3 aim,float vfov) {
                w.view("vegetation-"+std::string(forms[i].name)+"-"+name,eye,aim,vfov);
            };
            auto standard=[&](){
                view("face",p+V3{.17f,.56f,1.86f}*h,centre,44);
                view("oblique",p+V3{1.53f,1.31f,-.71f}*h,centre,48);
            };
            switch(i) {
            case workshop:
                view("face",{100.35f,23.49f,15.18f},centre-X*.82f,72);
                view("oblique",{103.1f,27.7f,18.18f},centre-X*.82f,65);
                break;
            case garden:
                view("face",p+V3{-2.83f,2.55f,.38f},centre,99);
                view("oblique",p+V3{-3.12f,5.81f,.33f},centre,62);
                break;
            case fountain:
                view("face",p+V3{7.48f,6.1f,-9.56f},centre,59);
                view("oblique",p+V3{-3.54f,11.12f,-15.34f},centre,47);
                break;
            case umbrella:
                view("face",p+V3{10.23f,6.2f,17.46f},centre,39);
                view("oblique",p+V3{-13.71f,13.45f,13.65f},centre,42);
                break;
            case crest:
                view("face",p+V3{6.1f,5.3f,12.48f},centre,44);
                view("oblique",p+V3{11.19f,10.71f,.19f},centre,55);
                break;
            case plume:
                view("face",p+V3{-11.57f,7.68f,13.42f},centre,51);
                view("oblique",p+V3{-6.77f,18.4f,12.92f},centre,58);
                break;
            default: standard();
            }
            V3 root=i==garden?V3{-.96f,.57f,.11f}:V3{.84f,.61f,1.86f};
            view("join",p+root*t.size,p+Y*(i==garden?.22f:.41f)*t.size,54);
            view("detail",eyes[i],details[i],42);
            view("cut",cuts[i]+cutDirs[i]*.61f+V3{.13f,.13f,.21f},cuts[i],42);
        }
        w.view("vegetation-study1",{12,46,466},{-42,-29,0},32.7f);
        w.view("vegetation-study2",{123,88.1f,-57},{96,90.4f,-80},32.2f,2);
        w.view("vegetation-study5",{-141,48,-75.5f},{-121,35.5f,-41},41.5f,5);
        w.view("vegetation-study6",{138,3.17f,168.9f},{113,1.84f,175.6f},40.5f,6);
        w.view("vegetation-study7",{-262,126.5f,-166},{-139,25,68},52,7);
        w.view("vegetation-rows-face",{-324,78,84},{-293,31,-5},39);
        w.view("vegetation-rows-oblique",{-220,41,20},{-282,31,9},34);
        w.view("vegetation-hills",{-61,184,311},{-332,80,-145},38);
        w.view("vegetation-slope",{57,83,100},{77,47,-21},36);
        w.view("vegetation-town",{189,87,221},{0,18,30},32);
        w.view("vegetation-quay",{3,18,182},{112,7,126},24);
        w.view("vegetation-stoa",{-9,18,58},{-28,18,70},32);
        w.view("vegetation-theatre",{-187,79,-125},{-124,38,-49},33);
        for(int frame:{192,432,504,575,576,698,864,990,1116,1152,1206,1259,1295,1296,1512,1656,1764})
            w.s.addCamera("vegetation-f"+std::to_string(frame),sampleFilm(frame));
    }
    void build() {
        entrusted();
        terraces();
        V3 high=floorAt(-264.84f,-165.21f);
        add(crest,high,0,1,(126.38f-high.y)/4.93f);
        // Individual trees on a knot of rocky ground at the west gate.
        selfSownSite();
        town();
        woodland();
        nursery();
        for(int i=0;i<int(trees.size());i++) plant(i);
        if(survey) for(int i=0;i<nForms;i++)
            std::fprintf(stderr,"%s  trees %d  shoots %d\n",forms[i].name,totals[i],sprigCounts[i]);
        inspections();
    }
    void selfSownSite() {
        Rng r(seed+133);
        for(auto [x,z]:std::array<std::pair<float,float>,4>{{{-241,42},{-242,31},{-225,17},{-239,36}}}) {
            Form f=z==42?umbrella:z==31?spire:z==17?plume:slope;
            selfSown(r,f,x,z,1,1,true);
        }
    }
};
void plant(World& w) { Grove(w).build(); }
const WorldModule module{"vegetation",90,plant};
} // namespace
} // namespace polis
