// Melanthos. Oil, shade and orchard trees.
// All crowns grow from the same handful of forms below. The last order
// of wood is a borrowed mesh, pivoted *at* the growing tip of its parent.
#include "world.hpp"
#include "geom.hpp"
#include "terrain.hpp"
#include "houses.hpp"
#include "cameras.hpp"
#include "gpu/daylight.hpp"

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
constexpr float ledgeX=-224.29f,ledgeY=67.750046f,ledgeZ=-116.88f;
constexpr float ledgeWidth=1.572f,ledgeHeight=1.338f;
// Vertical survey of the lower face adjoining a narrow fracture.
// Coordinates in metres relative to its foot, columns every 30 cm
// from -0.30 m. Extend its gradient into the crevice on the west.
float ledgeFall(V3 p) {
    constexpr float elevations[][7]={
        {68.40f,68.58f,68.79f,68.93f,69.13f,69.05f,68.75f},
        {68.19f,68.39f,68.55f,68.71f,68.89f,69.02f,69.09f},
        {68.05f,68.26f,68.46f,68.60f,68.79f,68.92f,69.01f},
        {67.92f,68.12f,68.32f,68.48f,68.62f,68.78f,68.90f},
        {67.70f,67.98f,68.18f,68.27f,68.48f,68.63f,68.83f},
        {67.53f,67.75f,68.04f,68.17f,68.29f,68.45f,68.68f},
        {67.39f,67.60f,67.86f,68.10f,68.14f,68.25f,68.45f},
        {67.39f,67.51f,67.70f,67.94f,68.09f,68.14f,68.30f},
        {67.26f,67.47f,67.61f,67.77f,67.98f,68.14f,68.25f},
        {67.14f,67.32f,67.50f,67.65f,67.83f,68.02f,68.17f},
        {66.95f,67.15f,67.34f,67.46f,67.61f,67.80f,68.01f}};
    float u=1+p.x*ledgeWidth/.3f,v=5+p.z*ledgeWidth/.3f;
    int i=std::clamp(int(u),0,5),j=std::clamp(int(v),0,9);
    auto row=[&](int n){return mix(elevations[n][i],elevations[n][i+1],u-i);};
    return (mix(row(j),row(j+1),v-j)-ledgeY)/ledgeHeight;
}
Tint shade(Tint t,float q) { return tint(untint(t)*q); }
Affine upright(V3 p,V3 dir,float spin=0) {
    V3 y=normalize(dir),x=side(y);
    return Affine{x,y,cross(x,y),p}*rotY(spin);
}
enum Species { olive,pine,cypress,fig,plane,nSpecies };
enum Form { crop,slope,precinct,workshop,crest,spire,plume,umbrella,garden,fountain,courtOil,lane,spur,nForms };
bool exposed(Form f) { return f==slope||f==crest||f==spur; }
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
    {"fig",fig,4.85f,1.48f}, {"plane",plane,9.52f,4.28f},
    {"court",olive,9.62f,2.5f}, {"lane",olive,10.39f,2.5f},
    {"spur",olive,6.0f,3.90f}
};
std::string label(Form f) { return std::string("vegetation.")+forms[f].name; }

// Longitudinal furrows on the bark follow the gradually turning cross
// section. Transport the frame between bends to avoid a seam. At a crotch
// the younger growth starts inside the parent and flares at its collar.
enum class Layer { branch, root, trunk };
void wood(Mesh& m,Rng& r,const std::vector<Knot>& path,int sides,float grain,Tint bark,
          Layer layer=Layer::branch,int rootCount=0) {
    struct Sample { V3 p,n; Tint color; };
    const int count=int(path.size());
    const bool bole=layer==Layer::trunk;
    const bool broad=layer==Layer::root||sides>=16;
    std::vector<Sample> surface(count*sides);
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
        if(bole) n=normalize(mix(n,Y,.78f));
        u=first?side(n):normalize(u-n*dot(n,u));
        V3 v=cross(n,u);
        turn+=grain*r.range(-.084f,.19f);
        auto ring=surface.data()+j*sides;
        auto last=first?ring:ring-sides;
        float rr=path[j].radius;
        float t=j/float(count-1);
        for(int i=0;i<sides;i++) {
            float a=i*TAU/sides,b=turn+a+(bole?1.02f*t+.08f*sinf(t*9):.06f*t);
            V3 normal=u*cosf(b)+v*sinf(b);
            float wave=.47f*sinf(3*a+.21f*j)+.36f*cosf(7*a-.11f*j)+
                       .36f*phase[i]+r.range(-.098f,.098f);
            float radius=rr*(1+wave*grain);
            if(bole) {
                float hollow=.5f+.5f*sinf(9*a+3.7f*t+.63f*sinf(3*a+2*t));
                float cord=powf(.5f+.5f*sinf(6*a-2.15f*t+sin(3*a+9*t)),2);
                float taper=1-.29f*saturate((t-.85f)*6.66f);
                radius*=taper*(1+.161f*cord-.139f*powf(hollow,5)+.044f*cosf(18*a-t*7));
                // The axial folds of the wood widen over each buttress
                // and continue below the soil. No flat cut at grade.
                float base=saturate(1-(j-1)*.213f);
                float swell=.5f+.5f*cosf(rootCount*b+.37f*sinf(3*a)-.4f);
                radius*=j==0?.46f:1+base*base*(.047f+.314f*swell*swell);
            } else if(layer==Layer::root) {
                radius*=1+.096f*sinf(5*a-.42f*j)+.051f*cosf(9*a+.57f*j);
                normal.y*=.81f+.069f*sinf(a-3*t);
            } else if(sides>=11) {
                radius*=1+.024f*sinf(5*a+2.71f*t)+.039f*sinf(8*a-t*3.673f);
                if(j>0&&j<count-1)
                    radius*=.66f+.17f*(path[j-1].radius+path[j+1].radius)/rr;
            }
            ring[i]={p+normal*radius,normal,bark};
        }
        for(int i=0;i<sides;i++) {
            int k=(i+1)%sides;
            auto a=ring[i],b=ring[k];
            if(!first)
                ring[i].color=shade(bark,(.47f+.53f*tone[i])*r.range(.92f,1.08f));
            if(!first&&sides>=25&&rr>.079f&&r.chance(.27f)) {
                // Torn short bark plates. Both ends buried under the rind.
                V3 c=last[i].p,d=last[k].p,h=cross(d-c,a.p-c);
                V3 q=mix(mix(c,d,.45f),mix(a.p,b.p,.61f),r.range(.32f,.69f))+
                     normalize(h)*r.range(.002f,.007f);
                Tint t=shade(bark,r.range(.57f,1.14f));
                V3 lo=mix(c,d,.43f)-last[i].n*.003f,hi=mix(a.p,b.p,.54f)-a.n*.003f;
                V3 l=mix(a.p,c,.49f)-a.n*.003f,rt=mix(b.p,d,.51f)-b.n*.003f;
                m.tri(lo,rt,q,BARK,t); m.tri(rt,hi,q,BARK,t);
                m.tri(hi,l,q,BARK,shade(t,.74f)); m.tri(l,lo,q,BARK,shade(t,.65f));
            }
        }
    }
    // Transport normals along the ridges. A centred difference gives
    // each shoulder its own continuous turn, even at the first fork.
    for(int j=0;j<count;j++) for(int i=0;i<sides;i++) {
        auto row=surface.data()+j*sides;
        V3 across=row[(i+1)%sides].p-row[(i+sides-1)%sides].p;
        V3 up=surface[std::min(j+1,count-1)*sides+i].p-
              surface[std::max(j-1,0)*sides+i].p;
        V3 local=normalize(cross(across,up));
        row[i].n=normalize(local+row[i].n*(broad?.56f:1.29f));
    }
    auto quad=[&](Sample a,Sample b,Sample c,Sample d,Tint tint) {
        m.smooth(a.p,b.p,c.p,a.n,b.n,c.n,BARK,tint);
        m.smooth(c.p,b.p,d.p,c.n,b.n,d.n,BARK,tint);
    };
    auto between=[](Sample a,Sample b) {
        float len=length(a.p-b.p);
        V3 dn=a.n-b.n,delta=b.p-a.p;
        V3 mid=(a.p+b.p)*.5f+(b.n*dot(delta,b.n)-a.n*dot(delta,a.n))*.097f;
        return Sample{mid,normalize(a.n+b.n+dn*(.014f*len)),a.color};
    };
    for(int j=1;j<count;j++) for(int i=0;i<sides;i++) {
        int k=(i+1)%sides;
        auto row=surface.data()+j*sides;
        auto a=row[i-sides],b=row[k-sides],c=row[i],d=row[k];
        if(j==1) {
            if(bole) {
                auto mid=between(a,b);
                m.tri(path.front().p,b.p,mid.p,BARK,bark);
                m.tri(path.front().p,mid.p,a.p,BARK,bark);
            } else m.tri(path.front().p,b.p,a.p,BARK,bark);
        }
        if(j==count-1) {
            V3 tip=path.back().p;
            if(bole) tip+=Y*(path.back().radius*.61f);
            V3 crown=normalize(cross(c.p-tip,d.p-tip));
            if(bole) {
                auto mid=between(c,d);
                m.smooth(tip,c.p,mid.p,crown,c.n,mid.n,BARK,c.color);
                m.smooth(tip,mid.p,d.p,crown,mid.n,d.n,BARK,c.color);
            } else m.smooth(tip,c.p,d.p,crown,c.n,d.n,BARK,c.color);
        }
        if(!broad) { quad(a,b,c,d,c.color);continue; }
        auto e=between(a,c),f=between(b,d);
        if(bole) {
            auto g=between(a,b),h=between(c,d),m=between(e,f);
            quad(a,g,e,m,c.color); quad(g,b,m,f,c.color);
            quad(e,m,c,h,c.color); quad(m,f,h,d,c.color);
        } else {
            quad(a,b,e,f,c.color); quad(e,f,c,d,c.color);
        }
    }
}

// Overgrown cuts. Raised lips of bark surround drying heartwood.
void scar(Mesh& m,Rng& r,V3 p,V3 dir,float length,float radius,Tint bark) {
    float phi=r.range(0,TAU);
    Affine a=upright(p,dir,phi)*scale({radius,length,radius*r.range(.78f,1.16f)});
    Rng knot(uint64_t(phi*3819));
    constexpr int n=41;
    std::array<V3,n> rim{},last{},normals{},old{};
    constexpr float height[]={-.1f,.53f,.71f,.82f,.951f,1,.97f,.934f,.919f,.914f,.918f,.912f};
    constexpr float span[]={1.61f,1.39f,1.24f,1.15f,.993f,.81f,.743f,.69f,.562f,.473f,.301f,.218f};
    for(int j=0;j<12;j++) {
        for(int i=0;i<n;i++) {
            float alpha=i*TAU/n,b=height[j];
            float wobble=1+.103f*sinf(3*alpha+phi)+.052f*sinf(7*alpha)+knot.range(-.014f,.014f);
            float where=.042f*cosf(alpha+phi)+.025f*sinf(3*alpha);
            b+=where*span[j]+knot.range(-.005f,.005f);
            V3 v=radial(alpha)*span[j]*wobble;
            if(i==3&&j>7) v*=.76f;
            rim[i]=point(a,v+X*(b*b*.12f)+Y*b);
            int lo=std::max(j-1,0),hi=std::min(j+1,11);
            normals[i]=normalize(vector(upright({},dir,phi),
                radial(alpha)*((height[hi]-height[lo])*length)+Y*((span[lo]-span[hi])*radius)));
        }
        for(int i=0;i<n;i++) {
            int k=(i+1)%n;
            Tint c=shade(bark,knot.range(.66f,1.16f));
            if(!j) m.tri(p,rim[i],rim[k],BARK,c);
            else {
                Mat mat=j<=7?BARK:WOOD;
                if(j>7) c=shade((i==2||i==3)?0x4f331d:(j%2?0x9d8167:0x967349),knot.range(.91f,1.04f));
                m.smooth(last[i],rim[i],rim[k],old[i],normals[i],normals[k],mat,c);
                m.smooth(last[i],rim[k],last[k],old[i],normals[k],old[k],mat,c);
            }
            if(j==11) m.tri(point(a,{.09f,.907f,.041f}),rim[k],rim[i],BARK,0x774f32);
        }
        last=rim;
        old=normals;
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
            float b=a+1.01f*t+.094f*sinf(t*12);
            float flute=.095f*sinf(3*a+t*6)+.089f*cosf(6*a-t*3)+.057f*sinf(13*a+t*9);
            float split=saturate(.5f+.49f*sinf(18*a+t*4.79f)+.17f*sinf(24*t+a*8));
            float rough=.028f*sinf(37*a+31*t)+.023f*cosf(25*a-43*t)+.031f*sinf(61*t+a*4);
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
            Tint t=shade(bark,.94f+.11f*sinf(3.73f*i+.201f*j)+.074f*cosf(1.676f*i-.178f*j));
            V3 n=normalize(cross(ring[b]-ring[a],ring[c]-ring[a]));
            m.smooth(ring[a],ring[b],ring[c],rad[a]+n,rad[b]+n,rad[c]+n,BARK,t);
            m.smooth(ring[c],ring[b],ring[d],rad[c]+n,rad[b]+n,rad[d]+n,BARK,t);
        }
    }
}

// Thick waxy olive blade with a lenticular cross section. The two halves
// taper into each other at the margins. Paler felt underneath, darker
// adaxial midrib, slight revolute edge and torsion along the rachis.
void blade(Mesh& m,Rng& r,V3 foot,V3 d,V3 normal,float len,Tint top,Tint back,bool dry=false) {
    float roll=r.range(-.89f,.88f),bow=r.range(-.081f,.107f);
    V3 x=normalize(cross(d,normal)),n=cross(x,d);
    float w=len*r.range(.104f,.161f);
    {
        // A weathered olive blade curls at the edge and arches gently
        // across the midvein. The tip often droops away from the fruit.
        constexpr std::array<float,12> transverse{-1,-.842f,-.039f,0,.039f,.842f,1,.921f,.037f,0,-.037f,-.921f};
        std::array<V3,12> last{},old{};
        constexpr float breadth[]={0,.301f,.541f,.727f,.876f,.965f,1,.962f,.867f,.734f,.534f,.292f,0};
        float curl=.152f+.119f*roll,drop=(dry?.113f:.077f)+.088f*sinf(roll*5.3f);
        float sweep=.157f*sinf(roll*4+bow*11);
        for(int j=0;j<=12;j++) {
            float t=j/12.f,b=breadth[j],theta=roll*(t*t*.99f+.24f*t)+sweep*sinf(t*4);
            V3 across=x*cosf(theta)+n*sinf(theta),out=cross(across,d);
            V3 c=foot+len*(d*t+n*(bow*(2.67f*t*(1-t))-drop*t*t*t)+x*(roll*.047f*t*t+sweep*t*(1-t)));
            V3 face=normalize(out-d*(bow*(2.67f-5.34f*t)-3*drop*t*t));
            std::array<V3,12> p{},ns{};
            for(int i=0;i<12;i++) {
                float u=transverse[i];
                float e=u*u;
                float ripple=.034f*sinf(13*t+u*3+roll*11)*e;
                float bend=w*b*(.097f*e+ripple+curl*e*e);
                float rib=i==3?-.00014f*(1-t):i==9?.00064f-.0002f*t:i>6?.00042f:0;
                float notch=.024f*sinf(12*t+roll*7+u*2)*e;
                p[i]=c+across*(u*w*b*(1+.047f*roll*u+notch))-out*(bend+rib*b);
                float slope=.194f+4*curl*e+2*ripple;
                if(i==0||i==6) slope+=.71f;
                if(i==8||i==10) slope-=1.3f;
                ns[i]=normalize(face+across*(u*slope));
            }
            if(j) for(int i=0;i<12;i++) {
                int k=(i+1)%12;
                float l=i>=6?-1:1;
                float blue=.952f+.045f*sinf(t*3+roll*5.2f+.24f*i);
                Tint colour=i>=6?shade(back,blue):shade(top,.96f+.081f*sinf(t*3+i*.632f));
                if(i==8||i==9||i==2||i==3)
                    colour=tint(mix(untint(colour),V3(.96f,.87f,.68f),.19f*(1-.54f*t)));
                if(j>1) m.smooth(last[i],last[k],p[k],old[i]*l,old[k]*l,ns[k]*l,LEAF,colour);
                if(j<12) m.smooth(last[i],p[k],p[i],old[i]*l,ns[k]*l,ns[i]*l,LEAF,colour);
            }
            old=ns;last=p;
        }
    }
}

// Pedicels hang from the leaf axils. The stone fruit retains a dark
// stigma at its tip, the fig a contracted neck and open eye at the base.
V3 fruit(Mesh& m,Rng& r,V3 p,V3 d,Species s,bool dry=false,float side=1) {
    bool large=s!=olive;
    V3 axis=normalize(d*.31f-Y),end=p+axis*(large?(s==fig?.021f:.106f):r.range(.014f,.031f));
    if(s==olive) {
        // A short branching pedicel ends in four calyx lobes.
        V3 lateral=normalize(cross(Y,d))*side;
        V3 knee=p+normalize(d-Y*.21f)*(dry?.012f:.005f);
        V3 fork=knee+lateral*(dry?.0106f:.0057f)+normalize(d-Y*.61f)*(dry?.0081f:.0041f);
        axis=normalize(axis+lateral*(dry?.279f:.176f));
        end=fork+axis*(length(end-p)+.003f);
        std::vector<Knot> stalk{{knee,.00101f},{mix(knee,fork,.62f)+Y*.0018f,.00091f},
            {fork,.00084f},{mix(fork,end,.47f)+lateral*.0019f,.00072f},{end-axis*.0021f,.0011f},{end,.0024f}};
        if(side>0||!dry) stalk.insert(stalk.begin(),{p,.00131f});
        geo::tube(m,stalk,BARK,11,0xd0b968);
        Affine cup=upright(end,axis);
        // Overlapping calyx tissue wraps the blade of each persistent
        // sepal into the shallow concavity beneath the stem.
        geo::tube(m,{{end-axis*.0037f,.00091f},{end-axis*.0017f,.00144f},
                     {end-axis*.00032f,.00235f},{end+axis*.00068f,.00314f},
                     {end+axis*.00149f,.00272f}},BARK,13,0x95873c);
        for(int i=0;i<4;i++) {
            V3 u=radial(i*PI*.5f);
            V3 a=point(cup,u*.0021f+Y*.00018f),b=point(cup,u*.00441f+Y*.00118f);
            geo::tube(m,{{end-axis*.00087f,.00114f},{a,.00139f},
                       {mix(a,b,.66f)-axis*.00016f,.00091f},{b,.00048f},
                       {b+axis*.0011f+vector(cup,u)*.00046f,.00023f}},BARK,7,0xb99e4c);
        }
    } else geo::tube(m,{{p,large?.0022f:.0012f},{end,large?.0017f:.00085f}},BARK,4,0xafad58);
    Mesh f;
    if(s==olive) {
        Tint t=r.chance(.79f)?(r.chance(.5f)?0x7a7716:0x545e13):0x241827;
        Tint hue=shade(t,r.range(.75f,1.3f));
        {
            // The oil olive has a broad shoulder and a small asymmetric
            // beak. Its skin remains continuous around the stylar scar.
            constexpr int n=32;
            std::array<V3,n> prior{},old{};
            for(int j=0;j<=19;j++) {
                float a=PI*j/19,t=.5f-.5f*cosf(a);
                V3 centre=Y*(.028f*t+.00097f*expf(-t*54))+X*(.00146f*t*t);
                std::array<V3,n> edge{},norm{};
                for(int i=0;i<n;i++) {
                    V3 u=radial(i*TAU/n);
                    edge[i]=centre+u*(.00992f*sinf(a)*(1.113f-.227f*t));
                    norm[i]=normalize(u*(1.42f*sinf(a)*(1-1.75f*expf(-t*54)))-Y*(cosf(a)-.113f*sinf(a)*sinf(a)));
                }
                if(j) for(int i=0;i<n;i++) {
                    int k=(i+1)%n;
                    Tint c=shade(hue,.93f+.23f*sinf(a*.88f)+.033f*sinf(.39f*i+j*.16f));
                    c=tint(mix(untint(c),V3(.37f,.305f,.099f),.39f*expf(-t*12)));
                    if(j<19) f.smooth(prior[i],edge[i],edge[k],old[i],norm[i],norm[k],PIGMENT,c);
                    if(j>1) f.smooth(prior[i],edge[k],prior[k],old[i],norm[k],old[k],PIGMENT,c);
                }
                old=norm;prior=edge;
            }
            geo::lathe(f,X*.00146f,{{.0275f,.0012f},{.0282f,.00093f},{.02863f,.00034f}},BARK,11,0x472a1a);
        }
    } else if(s==fig) {
        Tint t=r.chance(.68f)?0x573249:0xaaa742;
        constexpr float widths[]={.0022f,.0044f,.0051f,.0061f,.008f,.011f,.015f,.0183f,.0213f,
                                   .023f,.024f,.0246f,.0243f,.0231f,.0208f,.0173f,.0124f,.008f,.003f};
        constexpr float levels[]={-.002f,0.f,.003f,.006f,.010f,.014f,.018f,.021f,.025f,
                                   .029f,.033f,.037f,.041f,.045f,.049f,.052f,.054f,.055f,.054f};
        constexpr int n=26;
        std::array<V3,n> last{},ring{},old{},ns{};
        for(int i=0;i<int(std::size(widths));i++) {
            int lo=std::max(i-1,0),hi=std::min(i+1,int(std::size(widths))-1);
            for(int j=0;j<n;j++) {
                float a=TAU*j/n+.01f*i;
                float rib=1+.022f*sinf(a*7)+.027f*sinf(a*3+.08f*i);
                ring[j]=radial(a)*(widths[i]*rib)+Y*levels[i]+X*(levels[i]*levels[i]*1.12f);
                ns[j]=normalize(radial(a)*(levels[hi]-levels[lo])+Y*(widths[lo]-widths[hi]));
            }
            for(int j=0;j<n;j++) {
                int k=(j+1)%n;
                Tint color=shade(t,1+.116f*sinf(j*1.66f)+.27f*saturate(1-.104f*i));
                if(i) {
                    f.smooth(last[j],ring[j],ring[k],old[j],ns[j],ns[k],PIGMENT,color);
                    f.smooth(last[j],ring[k],last[k],old[j],ns[k],old[k],PIGMENT,color);
                } else f.tri(Y*levels[0],ring[j],ring[k],PIGMENT,color);
                if(i==hi) f.tri({.003f,.053f,0},ring[k],ring[j],PIGMENT,0xb87746);
            }
            last=ring;old=ns;
        }
        for(int i=0;i<6;i++) {
            V3 h=radial(golden*i);
            geo::ellipsoid(f,{.00335f+h.x*.0026f,.0545f,h.z*.0026f},V3(.0013f),BARK,6,4,0xcb824a);
        }
    } else {
        geo::ellipsoid(f,Y*.013f,V3(.016f),BARK,19,12,0xc18d58);
        for(int i=0;i<119;i++) {
            float v=(i+.5f)/119*2-1;
            V3 a=radial(i*golden)*sqrtf(1-v*v)+Y*v;
            V3 tip=Y*.013f+a*r.range(.0167f,.0181f);
            geo::ellipsoid(f,tip,V3(r.range(.0013f,.0026f)),BARK,5,3,
                           shade(0xffdb75,r.range(.56f,1.16f)));
            geo::tube(f,{{tip,.00073f},{tip+a*.0021f,.00025f}},BARK,4,0xe7ac49);
        }
    }
    geo::append(m,f,upright(end,axis)*scale(r.range(.86f,1.16f)));
    return end+axis*(large?.023f:dry?.0101f:.014f);
}

struct Sprig {
    MeshId id;
    V3 detail;      // Hanging crop, tuft or seed cone
    V3 cushion,visor;
    V3 tip;
    float reach;
    std::array<float,18> rings{};
    size_t start=0,finish=0;
    struct Bound { V3 p; float radius; size_t stop; };
    std::vector<Bound> groups;
};
// Half-moon cushion and the three dark points of the old vascular bundles
// just under a node where a leaf fell last season.
void abscission(Mesh& m,V3 node,V3 d,V3 out,float size) {
    V3 rim=normalize(out-d*dot(d,out)),side=cross(rim,d);
    V3 c=node+(rim*.842f-d*.87f)*size;
    std::vector<Knot> lip;
    for(int i=0;i<=7;i++) {
        float f=(i/7.f-.5f)*2;
        lip.push_back({c+(side*f*.577f+d*(.36f*f*f-.336f))*size,size*(.16f-.063f*f*f)});
        if(i>0) {
            auto t=lip[i].p;
            m.tri(c+d*size*.12f+rim*size*.18f,lip[i-1].p,t,BARK,0xf2d977);
        }
    }
    geo::tube(m,lip,BARK,5,0xce9942);
    for(float a:{-.29f,0.f,.29f})
        geo::ellipsoid(m,c+(rim*.179f+side*a-d*.061f)*size,V3(.097f*size),BARK,5,3,0x583620);
}
V3 oliveTwig(Mesh& m,Rng& r,V3 a,V3 dir,float len,bool dry=false) {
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
            {
                V3 join=mix(a,petiole,.536f)+d*.00046f;
                geo::tube(m,{{a,.00107f},{join,.00074f},{petiole,.00044f}},BARK,6,0xbbba6b);
                if(i==1&&sign<0) {
                    // Resting bud tucked between the stalk and shoot.
                    // Opposed scales meet along the axial seam.
                    V3 axis=normalize(d+leaf*.724f),side=normalize(cross(d,leaf));
                    V3 q=a+d*.0062f+leaf*.0026f;
                    for(float dir:{-1.f,1.f}) {
                        V3 edge=side*dir*.00073f;
                        geo::tube(m,{{join,.00113f},{mix(join,q,.48f)+edge,.00136f},
                            {mix(join,q,.83f)+edge*.56f,.00084f},{q+axis*.00073f,.00011f}},
                            LEAF,8,dir<0?0xb8c676:0x899e41);
                    }
                }
            }
            V3 n=normalize(Y+normal*.43f+radial(r.range(0,TAU))*.72f);
            float light=r.range(.84f,1.14f)*(1+.13f*age);
            blade(m,r,petiole,leaf,n,r.range(.069f,.103f)*(1-age*.105f),
                  shade(dry?0xc7ebee:0xd8eee9,light),shade(dry?0xf0d4e6:0xffbdff,.96f+.08f*light),dry);
            if(i>0&&i<6&&r.chance(.108f)) {
                crop=fruit(m,r,a,leaf,olive,dry);
                if(r.chance(.43f)) fruit(m,r,dry?a:petiole,dry?leaf:normal*sign,olive,dry,-1);
            }
        }
    }
    geo::tube(m,path,BARK,8,0xb2a469);
    return crop;
}
V3 oliveSpray(Mesh& m,Rng& r,V3& cushion,V3& visor,bool dry=false) {
    V3 p{},dir=normalize(Y+radial(r.range(0,TAU))*.37f),focus{};
    std::vector<Knot> spine{{-dir*.017f,.014f}};
    float angle=r.range(0,TAU);
    for(int i=0;i<6;i++) {
        p+=dir*r.range(.066f,.123f);
        spine.push_back({p,mix(.012f,.0034f,i*.2f)});
        V3 lateral=normalize(radial(angle)+dir*r.range(.29f,.94f));
        if(i<3) abscission(m,p,dir,-lateral,.012f-.00172f*i);
        if(i==1) {
            visor=normalize(dir*dot(dir,lateral)-lateral);
            cushion=p+visor*.0105f-dir*.009f;
        }
        V3 side=p+lateral*r.range(.09f,.21f);
        geo::tube(m,{{p,.0055f},{mix(p,side,.52f)+Y*.016f,.0046f},{side,.0033f}},BARK,5,0xb29f76);
        int forks=i==5?4:3;
        for(int j=0;j<forks;j++) {
            V3 d=normalize(lateral*.77f+dir*.42f+radial(angle+j*golden+.31f)*.83f);
            V3 f=oliveTwig(m,r,side,d,r.range(.198f,.353f),dry);
            if(f.y>focus.y) focus=f;
        }
        angle+=golden+r.range(-.35f,.29f);
        dir=normalize(dir+radial(angle)*r.range(.12f,.39f));
    }
    geo::tube(m,spine,BARK,6,0xaf9e85);
    oliveTwig(m,r,p,dir,.304f,dry);
    return focus;
}

// Four keeled sections twist as a pair of needles separates above the
// sheath. Each section is convex on the sun side and nearly flat inside.
void needle(Mesh& m,V3 p,V3 d,V3 bend,float len,float size,Tint color) {
    V3 x=normalize(cross(d,bend)),t=normalize(bend-d*dot(bend,d));
    constexpr int sides=4;
    std::array<V3,sides> last{},old{};
    for(int j=0;j<5;j++) {
        float h=j*.219f;
        V3 centre=p+d*(len*h)+bend*(h*h);
        V3 n=normalize(t-d*(h*.27f));
        std::array<V3,sides> ring{},norm{};
        for(int i=0;i<sides;i++) {
            float a=i*TAU/sides+h*.371f;
            norm[i]=x*cosf(a)+n*sinf(a);
            ring[i]=centre+norm[i]*size*((i==3?.41f:1.f)-.32f*h*h);
        }
        for(int i=0;i<sides;i++) {
            int k=(i+1)%sides;
            if(!j) m.tri(p,ring[i],ring[k],LEAF,color);
            else {
                m.smooth(last[i],ring[i],ring[k],old[i],norm[i],norm[k],LEAF,color);
                m.smooth(last[i],ring[k],last[k],old[i],norm[k],old[k],LEAF,color);
            }
            if(j==4) m.smooth(p+d*len+bend,ring[k],ring[i],norm[i]+norm[k],norm[k],norm[i],LEAF,color);
        }
        old=norm;last=ring;
    }
}
// Woody scales grow out of the rachis. On a stone pine a spoon-shaped
// base carries a thickened outer end. Cypress scales have wider, nearly
// hexagonal shields. Both retain the umbo of the first year's growth.
void shield(Mesh& f,Rng& r,V3 root,V3 cap,V3 radialDir,float width,float length,bool stone) {
    V3 outward=normalize(cap-root),u=cross(radialDir,Y),v=cross(outward,u);
    float bias=r.range(-.21f,.22f);
    Tint colour=shade(stone?0xdbaa73:0xc0905d,r.range(.68f,1.15f));
    constexpr int count=24;
    std::array<V3,count> lower{},old{};
    float projection=width*r.range(.156f,.28f);
    for(int j=0;j<=8;j++) {
        constexpr float size[]{.29f,.71f,.938f,1,.959f,.80f,.398f,.215f,.097f};
        constexpr float depth[]{0,.47f,.793f,.9f,.968f,1,1.026f,1.066f,1.116f};
        V3 centre=mix(root,cap,depth[j]);
        if(stone) centre-=Y*length*.29f*sinf(depth[j]*PI);
        if(j>=6) centre+=u*(bias*width*.29f)+v*length*.109f;
        std::array<V3,count> ring{},norm{};
        for(int i=0;i<count;i++) {
            float a=TAU*i/count+bias;
            float x=cosf(a),y=sinf(a);
            float k=size[j]*(.977f+.029f*cosf(6*a)+.022f*sinf(3*a+4*bias));
            if(stone) k*=1+.123f*y;
            ring[i]=centre+(u*(x*width)+v*(y*length))*k-
                    outward*(projection*k*x*x*.58f);
            V3 edge=normalize(u*x+v*y);
            norm[i]=normalize(edge+outward*(j<3?-.26f:j==3?.15f:j==4?1.05f:j>=7?.735f:3.87f));
        }
        for(int i=0;i<count;i++) {
            int k=(i+1)%count;
            if(j==0) f.tri(root,ring[k],ring[i],BARK,shade(colour,.44f));
            else {
                float luma=j>=7?.634f:j==6?.855f:j==5?1.1f:j==4?.968f:j==3?.801f:.53f;
                Tint c=shade(colour,luma*(1+.135f*sinf(1.57f*i)));
                f.smooth(lower[i],lower[k],ring[k],old[i],old[k],norm[k],BARK,c);
                f.smooth(lower[i],ring[k],ring[i],old[i],norm[k],norm[i],BARK,c);
                if(j==8) f.tri(ring[i],ring[k],centre+outward*projection*.37f,BARK,shade(colour,.75f));
            }
        }
        lower=ring;old=norm;
    }
}
V3 cone(Mesh& m,Rng& r,V3 p,V3 d,bool stone) {
    Mesh f;
    if(stone) {
        geo::lathe(f,{},{{-.004f,.005f},{.012f,.007f},{.019f,.012f},{.03f,.021f},
                  {.051f,.027f},{.092f,.021f},{.124f,.009f},{.131f,.004f}},BARK,18,0x794a29);
        for(int i=0;i<55;i++) {
            float t=(i+.5f)/55,theta=acosf(1-2*t);
            float k=sinf(theta);
            V3 dir=radial(i*golden+r.range(-.027f,.037f));
            V3 cap=dir*(.047f*k*(1.13f-.34f*t))+Y*(.019f+.114f*t);
            V3 socket=dir*(.011f*k)+Y*(.026f+.078f*t);
            shield(f,r,socket,cap,dir,.0128f+.0038f*k,.0147f+.0023f*k,true);
        }
    } else {
        geo::lathe(f,{},{{-.004f,.0019f},{.004f,.0024f},{.008f,.006f},
                  {.018f,.01f},{.028f,.006f},{.031f,.002f}},BARK,14,0x93644a);
        for(int i=0;i<12;i++) {
            float t=(i+.5f)/12;
            V3 dir=radial(i*golden+r.range(-.061f,.053f));
            V3 delta=dir*sqrtf(1-(2*t-1)*(2*t-1))+Y*(2*t-1);
            V3 core=Y*.0185f;
            shield(f,r,core+delta*.003f,core+delta*.0149f,dir,.0081f,.0089f,false);
        }
    }
    float size=r.range(.832f,1.086f);
    geo::append(m,f,upright(p,d)*scale(size));
    return p+d*((stone?.076f:.0185f)*size);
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
        V3 elbow=mix(p,q,.44f)-Y*.026f;
        geo::tube(m,{{p,.0131f},{mix(p,elbow,.22f),.011f},{elbow,.009f},{q,.0071f}},BARK,9,0xac8047);
        if(i==2||r.chance(.072f)) {
            V3 start=mix(elbow,q,.341f);
            V3 s=normalize(d*.31f-Y*.763f+radial(angle+PI*.5f)*.57f);
            V3 seat=start+s*.053f;
            geo::tube(m,{{start,.0072f},{mix(start,seat,.63f)+Y*.005f,.005f},{seat,.0061f}},BARK,9,0x9a7657);
            focus=cone(m,r,seat,s,true);
        }
        for(int j=0;j<4;j++) {
            V3 candle=normalize(d+Y*.59f+radial(j*golden+angle)*.97f);
            float len=r.range(.21f,.331f);
            V3 top=q+candle*len;
            geo::tube(m,{{q,.0051f},{top,.0037f}},BARK,5,0xad8669);
            Affine twig=upright(q,candle,r.range(0,PI));
            for(int k=0;k<39;k++) {
                float t=(k+.12f*sinf(2.135f*k))/39.f;
                float a=k*golden+.48f*sinf(k*.742f+j*1.4f);
                V3 u=vector(twig,radial(a+r.range(-.11f,.11f)));
                V3 node=mix(q,top,t),shoot=normalize(u+candle*(t*1.97f+r.range(.147f,.89f)));
                V3 left=normalize(cross(candle,shoot));
                V3 bend=candle*.029f+u*.017f-Y*(.029f*(1-t))+left*(.016f*sinf(a*2.27f));
                V3 foot=node+shoot*(.013f+.0042f*cosf(a));
                geo::tube(m,{{node,.0022f},{mix(node,foot,.69f),.00169f},{foot,.00203f},
                           {foot+shoot*.0021f,.00168f}},BARK,6,0xc89859);
                for(float sign:{-1.f,1.f}) {
                    V3 d2=normalize(shoot+left*(sign*r.range(.04f,.131f)));
                    Tint c=r.chance(.016f)?0xbe772a:shade(0x769253,r.range(.69f,1.31f)*(.87f+.24f*t));
                    needle(m,foot+left*(sign*.00051f),d2,bend,r.range(.099f,.163f),.00119f,c);
                }
            }
        }
        dir=normalize(dir*.96f+radial(angle)*.13f);
    }
    geo::tube(m,path,BARK,10,0x976548);
    return focus;
}

// A cypress shoot holds ranks of flattened secondary branchlets. Keels
// of imbricate scale growth break into progressively smaller paired tips.
void scales(Mesh& m,Rng& r,V3 p,V3 d,float len,Tint tint) {
    V3 bend=radial(r.range(0,TAU))*.023f;
    V3 u=normalize(cross(d,bend)),v=cross(d,u);
    auto axis=[&](float h){return p+d*(len*h)+bend*(h*h);};
    geo::tube(m,{{p,.0022f},{axis(.31f),.00186f},{axis(.58f),.00132f},
                 {axis(.84f),.00112f},{axis(1),.00041f}},LEAF,4,tint);
    for(int k=0;k<7;k++) {
        float a=k*.137f;
        V3 s=axis(a);
        float spin=k*(PI*.5f+.091f);
        V3 face=u*cosf(spin)+v*sinf(spin);
        for(float sign:{-1.f,1.f}) {
            V3 out=face*sign,side=cross(d,out);
            float w=(.00291f-.00114f*a)*r.range(.93f,1.22f);
            float run=.181f-.042f*a;
            V3 shoulder=axis(a+run*.49f)+out*w*.89f;
            V3 tip=axis(a+run)+out*w*r.range(.85f,2.37f);
            V3 L=shoulder-side*w,R=shoulder+side*w;
            V3 keel=shoulder+out*w*.78f;
            V3 top=axis(a+run*.76f)+out*w*1.37f;
            V3 inner=shoulder-out*w*.51f;
            Tint c=shade(tint,r.range(.85f,1.27f));
            V3 left=normalize(out-side*.82f),right=normalize(out+side*.82f);
            V3 mid=mix(s,keel,.45f)+out*w*.16f;
            m.smooth(s,L,mid,out,left,out,LEAF,c);
            m.smooth(mid,L,keel,out,left,out,LEAF,c);
            m.smooth(s,mid,R,out,out,right,LEAF,c);
            m.smooth(mid,keel,R,out,out,right,LEAF,c);
            m.smooth(L,top,keel,left,out,out,LEAF,c);
            m.smooth(keel,top,R,out,out,right,LEAF,c);
            V3 l=mix(L,tip,.5f)-side*w*.103f+out*w*.139f;
            V3 h=mix(R,tip,.5f)+side*w*.103f+out*w*.139f;
            m.smooth(L,l,top,left,left,out,LEAF,c);
            m.smooth(l,tip,top,left,out,out,LEAF,c);
            m.smooth(R,top,h,right,out,right,LEAF,c);
            m.smooth(h,top,tip,right,out,out,LEAF,c);
            m.tri(s,inner,L,LEAF,c);m.tri(s,R,inner,LEAF,c);
            m.smooth(L,inner,l,left,-out,left,LEAF,c);
            m.smooth(l,inner,tip,left,-out,out,LEAF,c);
            m.smooth(inner,R,h,-out,right,right,LEAF,c);
            m.smooth(inner,h,tip,-out,right,out,LEAF,c);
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
        V3 elbow=mix(p,end,.43f)-Y*.028f;
        geo::tube(m,{{p,.0073f},{mix(p,elbow,.43f),.0056f},{elbow,.0037f},{end,.0023f}},BARK,8,0x92724b);
        for(int k=0;k<9;k++) {
            float b=golden*k+a;
            float f=(k+1)/10.f;
            V3 base=f<.43f?mix(p,elbow,f/.43f):mix(elbow,end,(f-.43f)/.57f);
            V3 tangent=normalize(d+radial(b)*r.range(.61f,1.17f));
            V3 top=base+tangent*r.range(.142f,.237f);
            geo::tube(m,{{base,.0027f},{top,.0011f}},LEAF,4,0x273b20);
            Tint t=shade(0x556a41,r.range(.76f,1.26f)*(1+.028f*j));
            for(int l=0;l<6;l++) {
                V3 q=mix(base,top,(l+1)/6.f);
                scales(m,r,q,normalize(tangent+radial(b+l*golden)*.54f),r.range(.071f,.143f),t);
            }
            if((j==6&&k==7)||r.chance(.046f)) {
                V3 dir=normalize(radial(b)*1.13f-Y*.37f);
                V3 seat=base+dir*.039f;
                geo::tube(m,{{base,.0033f},{seat,.0022f}},BARK,7,0x8d7048);
                tip=cone(m,r,seat,dir,false);
            }
        }
    }
    geo::tube(m,spine,BARK,6,0x735944);
    return tip;
}

void palmate(Mesh& m,Rng& r,V3 p,V3 dir,Species s) {
    float len=r.range(.132f,.223f)*(s==fig?1.16f:1);
    float fold=r.range(.113f,.292f),cup=r.range(-.21f,.06f);
    V3 d=normalize(dir),x=normalize(cross(d,Y)),n=cross(x,d);
    bool toothed=s==plane;
    Tint t=shade(toothed?0xb7e794:0xc4ec99,r.range(.75f,1.22f));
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
        float u=a[0]*r.range(.944f,1.041f),v=a[1];
        if(!toothed) {
            u*=1.051f;
            if(fabsf(u)<.24f&&v>.82f) v=.97f-.48f*fabsf(u);
            if(fabsf(u)>.57f) u*=.92f;
            if(i==8||i==12) v-=.123f;
        }
        outline[i]=p+(x*u+d*v+n*(cup*v*v-fold*u*u+r.range(-.029f,.036f)))*len;
    }
    outline.back()=p;
    if(!toothed) {
        auto angular=outline;
        for(int i=0;i<count-1;i++)
            outline[i]=angular[i]*.68f+(angular[(i+count-1)%count]+angular[i+1])*.16f;
    }
    V3 last=p,mid=mix(p,centre,.57f);
    int steps=toothed?3:4;
    for(int j=0;j<count*steps;j++) {
        int i=j/steps;
        V3 a=outline[(i+count-2)%count],b=outline[(i+count-1)%count],c=outline[i],e=outline[(i+1)%count];
        float ratio=(1+j%steps)/float(steps);
        V3 edge=mix(b,c,ratio*ratio*(3-2*ratio))+
                ((c-a)*(1-ratio)-(e-b)*ratio)*(ratio*(1-ratio)*(toothed?.18f:.655f));
        V3 inner=mix(centre,edge,.61f)+n*(len*(.031f+.014f*sinf((i+ratio)*1.48f)));
        if(j==steps*count-1) inner=mix(p,centre,.57f);
        V3 norm=normalize(cross(edge-centre,last-centre));
        if(dot(norm,n)<0) norm=-norm;
        V3 half=normalize(norm+n);
        m.smooth(centre,inner,mid,n,half,half,LEAF,t);
        m.smooth(mid,inner,last,half,half,norm,LEAF,t);
        m.smooth(inner,edge,last,half,norm,norm,LEAF,t);
        Tint pale=tint(mix(untint(t),toothed?V3(.91f,.95f,.768f):V3(.82f,.86f,.974f),.536f));
        m.smooth(centre-gauge,mid-gauge,inner-gauge,-n,-half,-half,LEAF,pale);
        m.smooth(mid-gauge,last,inner-gauge,-half,-norm,-half,LEAF,pale);
        m.smooth(inner-gauge,last,edge,-half,-norm,-norm,LEAF,pale);
        m.quad(last,edge,edge-gauge,last-gauge,LEAF,pale);
        if(j%steps==steps-1&&i%4==2)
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
        abscission(m,p,d,-dir,.018f-.0019f*j);
        V3 top=p+dir*r.range(.213f,.384f);
        V3 elbow=mix(p,top,.55f)-Y*.018f;
        if(s==plane) {
            // Swollen axil rooted in the parent shoot. The petioles
            // leave along this same axis, including the lowered elbow.
            V3 bend=mix(p,elbow,.21f);
            geo::tube(m,{{p-d*.004f,.0138f},{mix(p,bend,.58f),.0111f},
                {bend,.0087f},{elbow,.007f},{top,.0043f}},BARK,11,0xb7ad71);
        } else geo::tube(m,{{p,.0097f},{elbow,.007f},{top,.005f}},BARK,7,0xb4b0a1);
        for(int i=0;i<8;i++) {
            float t=.31f+.69f*i/7.f;
            V3 node=t<.55f?mix(p,elbow,t/.55f):mix(elbow,top,(t-.55f)/.45f);
            V3 d2=normalize(radial(i*golden+angle)+dir*.58f+Y*r.range(.05f,.62f));
            V3 petiole=node+d2*r.range(.063f,.115f);
            if(s==plane) {
                V3 base=mix(node,petiole,.163f)+dir*.0043f;
                geo::tube(m,{{node,.0048f},{base,.0032f},{mix(base,petiole,.61f),.0023f},
                              {petiole,.0022f}},LEAF,8,0xc8c863);
            } else geo::tube(m,{{node,.0028f},{petiole,.0023f}},LEAF,5,0xcbac53);
            palmate(m,r,petiole,d2-Y*.43f,s);
            if((j==count-1&&i==5)||r.chance(.12f))
                focus=fruit(m,r,node,d2,s);
        }
    }
    if(s==plane) {
        spine.front()={-Y*.009f,.0097f};
        spine.insert(spine.begin()+1,{{},.0152f});
        spine.insert(spine.begin()+2,{spine[2].p*.25f,.0186f});
    }
    geo::tube(m,spine,BARK,s==plane?12:7,0xada899);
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
    struct Root { V3 reach; MeshId id; };
    std::vector<Root> roots;
};

// At a broad fork the swelling below one limb is the inside bend of the
// next. Trace ONE interface around the living wood, rather than a set
// of intersecting circular end caps. The rods describe pith and average
// girth. A slow twist and narrower ribs run continuously down each rod.
struct Cambium {
    std::vector<std::vector<Knot>> rods;
    // Wind tears out the heart of a limb. The remaining living sheath is
    // continuous with the bole, but is absent inside the exposed split.
    struct Hollow { Affine inv; float depth,radius; V3 up{}; float stretch=0; };
    std::vector<Hollow> hollows;
    void add(std::vector<Knot> rod) { rods.emplace_back(std::move(rod)); }
    void grow(Mesh& mesh,Tint bark,float pitch,float grain,bool weathered,bool knotted=false) const {
        if(rods.empty()) return;
        V3 lo{100},hi{-100};
        for(auto& rod:rods) for(auto k:rod) {
            V3 r(k.radius*1.58f+pitch*5);
            lo=minv(lo,k.p-r);hi=maxv(hi,k.p+r);
        }
        V3 dims=(hi-lo)/pitch;
        const int nx=int(dims.x)+2,ny=int(dims.y)+2,nz=int(dims.z)+2,nxy=nx*ny;
        struct Sample { float d=100; int vertex=-1; };
        std::vector<Sample> grid(nx*ny*nz);
        auto pos=[&](int i){return lo+V3(float(i%nx),float(i/nx%ny),float(i/nxy))*pitch;};
        int order=0;
        for(auto& rod:rods) {
            V3 u{};
            float distance=0;
            // First compute the distance to this sweep alone. This keeps
            // consecutive samples on the same axis from forming beads.
            std::vector<std::pair<int,float>> values;
            for(int i=1;i<int(rod.size());i++) {
                auto a=rod[i-1],b=rod[i];
                float len=length(b.p-a.p);
                if(len<1e-5f) continue;
                V3 axis=(b.p-a.p)/len;
                u=i==1?side(axis):normalize(u-axis*dot(axis,u));
                V3 v=cross(axis,u);
                float r=std::max(a.radius,b.radius);
                V3 pad(r*1.36f+pitch*2.41f);
                V3 start=(minv(a.p,b.p)-pad-lo)/pitch,stop=(maxv(a.p,b.p)+pad-lo)/pitch;
                for(int z=int(start.z);z<=stop.z;z++) for(int y=int(start.y);y<=stop.y;y++)
                    for(int x=int(start.x);x<=stop.x;x++) {
                        int n=x+y*nx+z*nxy;
                        V3 delta=lo+V3(float(x),float(y),float(z))*pitch-a.p;
                        float t=clamp(dot(axis,delta),0,len);
                        float range=length(delta-axis*t);
                        float width=mix(a.radius,b.radius,t/len);
                        float d=range-width;
                        if(d>pitch*2.4f+width*.26f) continue;
                        if(d>-.33f*width-pitch) {
                            float s=distance+t;
                            float angle=atan2f(dot(delta,v),dot(delta,u))+s*(weathered?.198f:.576f)+order*golden;
                            if(weathered&&pitch<.01f)
                                angle+=.107f*sinf(s*13.34f+order)+.053f*sinf(angle*7+s*24.31f);
                            if(knotted) {
                                float twist=.47f*cosf(2.3f*s+order)+.17f*sinf(5.9f*s-.44f*order);
                                angle+=twist+.131f*sinf(3*angle+3.7f*s+.47f*sin(4*angle-4*s));
                            }
                            float ridge=.5f+.5f*sinf(8*angle+2.1f*s+.75f*cosf(3*angle+s));
                            float cleft=.5f+.5f*cosf(17*angle-3.7f*s+.82f*sinf(6*angle+s));
                            float detail=.5f+.5f*sinf(29*angle+4.3f*s+1.4f*cosf(3*angle-s*3));
                            float swell=.071f*cosf(3*angle+2.4f*s)+.083f*ridge*ridge
                                -.084f*cleft*cleft*cleft-.038f*detail*detail;
                            if(weathered) {
                                // Lengthwise furrows break and rejoin. They
                                // turn with the pith through an angled elbow.
                                float tilt=angle+.117f*sinf(2.1f*angle-2.32f*s);
                                float rip=.5f+.5f*sinf(21*tilt+.27f*cosf(5.11f*s+4*angle));
                                float rind=.5f+.5f*cosf(35*angle-7.1f*s+.43f*sinf(6*angle+8.1f*s));
                                swell=.83f*swell+.022f*rind-.061f*rip*rip*rip;
                                if(pitch<.01f) swell+=.025f*cosf(8*angle+s*57)+.021f*sinf(34*angle-51*s);
                                if(knotted) {
                                    float seam=sinf(4*angle+3.3f*s+.63f*sinf(7*angle-8.4f*s));
                                    float fissure=saturate(1-fabsf(seam)*4.72f);
                                    float rise=saturate(sinf(2*angle+7.1f*s)+.19f);
                                    swell=.83f*swell-.091f*rise*fissure+.039f*seam*rise;
                                }
                            }
                            d-=grain*width*swell;
                        }
                        values.emplace_back(n,d);
                    }
                distance+=len;
            }
            std::sort(values.begin(),values.end());
            int previous=-1;
            for(auto [i,d]:values) {
                if(i==previous) continue;
                previous=i;
                auto& old=grid[i].d;
                float roll=order<9?.047f:.059f;
                if(weathered) roll=std::min(roll,pitch*3.3f);
                if(knotted&&pitch>.01f) roll*=1.39f;
                float h=saturate(1-fabsf(d-old)/roll);
                old=std::min(d,old)-.25f*roll*h*h;
            }
            order++;
        }
        for(auto& cavity:hollows) {
            for(int i=0;i<int(grid.size());i++) {
                if(grid[i].d>pitch*1.74f) continue;
                V3 p=point(cavity.inv,pos(i));
                float z=p.y-cavity.depth;
                if(z< -2.68f || z>2.24f) continue;
                float edge=1.14f+.168f*z-width(p-X*.065f-Z*.082f);
                if(cavity.stretch>0) {
                    float up=dot(p,cavity.up);
                    float side=dot(p,cross(cavity.up,Y))-.116f*up-.054f*sinf(3.1f*up);
                    // Follow the fault in the long fibres. The two lips
                    // retreat at different rates into the older wood.
                    edge=1.16f+.137f*z-hypotf(up/cavity.stretch,side*1.13f);
                    edge+=.146f*sinf(up*3.7f+.8f*side)*saturate(1+up);
                }
                float cleft=std::min({edge,z+2.47f,2.09f-z});
                grid[i].d=std::max(grid[i].d,cavity.radius*cleft);
            }
        }
        // Surface nets. Average the edge crossings of a cut cell and
        // use its trilinear gradient as the common vertex normal.
        struct Point { V3 p,n; };
        std::vector<Point> points;
        constexpr int edges[][2]={{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},
                                  {4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};
        int offset[]={0,1,nx,nx+1,nxy,nxy+1,nxy+nx,nxy+nx+1};
        for(int i=0;i<int(grid.size())-offset[7];i++) {
            int mask=0;
            for(int k=0;k<8;k++) if(grid[i+offset[k]].d<0) mask|=1<<k;
            if(mask==0||mask==255) continue;
            int count=0;
            V3 mean{},normal{};
            for(auto [a,b]:edges) {
                int j=i+offset[a],k=i+offset[b];
                float u=grid[j].d,v=grid[k].d;
                V3 d=pos(k)-pos(j);
                normal+=d*(v-u);
                if((u<0)==(v<0)) continue;
                mean+=pos(j)+d*(u/(u-v));
                count++;
            }
            grid[i].vertex=int(points.size());
            points.push_back({mean/float(count),normalize(normal)});
            // z, y and x neighbours have all been visited.
            for(int j=0;j<3;j++) {
                int a=offset[1<<j],b=offset[1<<((j+1)%3)],c=offset[1<<((j+2)%3)];
                if((grid[i].d<0)==(grid[i+a].d<0)) continue;
                if(grid[i].d>0) std::swap(b,c);
                auto A=points[grid[i].vertex],B=points[grid[i-b].vertex];
                auto C=points[grid[i-b-c].vertex],D=points[grid[i-c].vertex];
                float relief=dot(A.n,B.n)+dot(A.n,D.n);
                Tint color=shade(bark,weathered?.629f+.171f*relief:.846f+.12f*relief);
                if(knotted) {
                    V3 q=A.p;
                    float t=dot(q,{17.2f,5.4f,8.67f})+.76f*cosf(4.3f*q.z+7*q.y);
                    float dry=.5f+.5f*sinf(t+1.91f*cosf(6*q.x-3*q.y));
                    float rind=.75f+.17f*sinf(t*2.7f-11*q.z)+.24f*dry;
                    color=shade(color,rind*(.923f+.09f*saturate(.5f+dot(A.n,Y))));
                }
                mesh.smooth(A.p,B.p,C.p,A.n,B.n,C.n,BARK,color);
                mesh.smooth(A.p,C.p,D.p,A.n,C.n,D.n,BARK,color);
            }
        }
    }
};

struct Arbor {
    Form form;
    Rng r;
    Species s;
    Stock tree{};
    Mesh m;
    std::vector<Mesh> feet;
    Cambium cambium;
    // Local sections through the actual hillside and ledge meshes. The
    // compacted bed follows those sections rather than a single tangent.
    static constexpr int cells=73,mid=cells/2;
    static constexpr float spacing=.042f;
    std::vector<float> section;
    void surveySeat(const Scene& scene) {
        V3 bed=form==spur?V3{ledgeX,ledgeY,ledgeZ}:floorAt(-264.84f,-165.21f);
        float h=form==spur?ledgeHeight:(126.38f-bed.y)/4.93f;
        float span=form==spur?ledgeWidth:1.f;
        section.assign(cells*cells,-12.f);
        auto cast=[&](V3 a,V3 b,V3 c) {
            auto cell=[](float f){return std::clamp(int(f/spacing+mid),0,cells-1);};
            V3 lo=minv(a,minv(b,c)),hi=maxv(a,maxv(b,c));
            V3 u=b-a,v=c-a;
            float det=u.x*v.z-u.z*v.x;
            if(fabsf(det)<1.e-8f) return;
            for(int j=cell(lo.z);j<=cell(hi.z);j++) for(int i=cell(lo.x);i<=cell(hi.x);i++) {
                float x=(i-mid)*spacing-a.x,z=(j-mid)*spacing-a.z;
                float s=(x*v.z-z*v.x)/det,t=(z*u.x-x*u.z)/det;
                if(s<0||t<0||s+t>1) continue;
                auto& y=section[i+cells*j];
                float height=a.y+u.y*s+v.y*t;
                if(height<1.43f) y=std::max(y,height);
            }
        };
        for(unsigned i=0;i<scene.placementCount();i++) {
            if(!scene.label(i).starts_with("terrain.")) continue;
            auto inst=scene.placementInstance(i);
            auto a=scale({1/span,1/h,1/span})*translate(-bed)*scene.placementPose(i);
            auto inspect=[&](auto&& self,unsigned index)->void {
                auto& n=scene.blas[index];
                V3 centre=point(a,(n.lo+n.hi)*.5f),size=(n.hi-n.lo)*.5f;
                V3 half=maxv(a.x,-a.x)*size.x+maxv(a.y,-a.y)*size.y+maxv(a.z,-a.z)*size.z;
                if(fabsf(centre.x)>half.x+1.53f||fabsf(centre.z)>half.z+1.53f||
                   fabsf(centre.y)>half.y+1.65f) return;
                if(!n.count) {
                    self(self,n.first);self(self,n.first+1);
                    return;
                }
                for(unsigned k=n.first;k<n.first+n.count;k++) {
                    auto& tri=scene.tris[k];
                    V3 p=point(a,tri.a);
                    cast(p,p+vector(a,tri.e1),p+vector(a,tri.e2));
                }
            };
            inspect(inspect,inst.root);
        }
        int samples=0;
        for(int j=0;j<cells;j++) for(int i=0;i<cells;i++) {
            V3 p{(i-mid)*spacing,0,(j-mid)*spacing};
            float guide=form==spur?ledgeFall(p):(ground(bed.x+p.x,bed.z+p.z)-bed.y)/h;
            auto& y=section[i+cells*j];
            if(y< -2) y=guide;
            else ++samples;
            // Let the thin roots dive below an overhang and clasp the
            // rim. Don't pull a root all the way out to the next slab.
            y=clamp(y,guide-.26f,guide+.17f);
            y=clamp(y,-1.07f,1.16f);
        }
        if(std::getenv("POLIS_BOTANY"))
            std::fprintf(stderr,"Root grid %s at %.3f %.3f %.3f, %d of %d rock heights, centre %+.5f m\n",
                         forms[form].name,bed.x,bed.y,bed.z,samples,cells*cells,h*section[mid*cells+mid]);
        auto raw=section;
        for(int j=1;j<cells-1;j++) for(int i=1;i<cells-1;i++) {
            int k=i+cells*j;
            section[k]=(4*raw[k]+raw[k-1]+raw[k+1]+raw[k-cells]+raw[k+cells])*.125f;
        }
    }
    float level(V3 p) const {
        float u=clamp(mid+p.x/spacing,0,cells-1.001f),v=clamp(mid+p.z/spacing,0,cells-1.001f);
        int k=int(u)+cells*int(v);
        u-=int(u);v-=int(v);
        return mix(mix(section[k],section[k+1],u),mix(section[k+cells],section[k+cells+1],u),v);
    }
    bool resin() const { return s==pine||s==cypress; }
    bool living() const {
        return form==fountain||form==precinct||form==garden||form==workshop||
               exposed(form)||form==courtOil||form==lane||resin();
    }
    void seam(Mesh& target,std::vector<Knot> knots,Tint color,int around=57) {
        if(!living()||knots[0].radius<.063f) {
            polis::seam(target,std::move(knots),color,around);
            return;
        }
        cambium.add(std::move(knots));
    }
    Tint bark;
    V3 fork;
    int variant;
    Arbor(Form f,int id):form(f),r(seed+f*7291+id*2341),s(forms[f].species),variant(id) {
        constexpr Tint woods[]={0xcfe4ff,0xe3aa83,0xc1a181,0xd2dedf,0xc2bbaa};
        bark=f==fountain?0x87de87:exposed(f)||f==precinct||f==lane?0xf4d3a1:woods[s];
    }
    V3 crook(float spread) {
        return (radial(r.range(0,TAU))+Y*r.range(-.72f,.75f))*spread;
    }
    void bud(V3 p,V3 d,float scale) {
        tree.buds.push_back({p,normalize(d),scale*r.range(.82f,1.14f)});
    }
    void spine(V3 a,V3 b,float base,float end,int cuts,float rough,V3 bow={},V3 from={}) {
        std::vector<Knot> knots;
        for(int i=0;i<=cuts;i++) {
            float t=float(i)/cuts;
            float swell=i==1?1.132f:i==0?1.22f:1;
            float pulse=4*t*(1-t);
            V3 bend=bow+crook(rough*.74f);
            knots.push_back({mix(a,b,t)+bend*pulse,mix(base,end,t)*swell*r.range(.92f,1.14f)});
        }
        if(living()&&base>=.062f) {
            knots.front()={a,base};
            knots[1].radius=base*.991f;
            if(s==plane) {
                // A scaffold under load eases through the saddle left
                // by the previous season. Both ends follow their axes.
                V3 direction=normalize(b-a);
                V3 axis=length(from)>.01f?normalize(from):normalize(direction+Y*.54f);
                V3 start=axis*length(b-a),finish=normalize(direction+Y*.17f)*length(b-a);
                for(int j=1;j<cuts;j++) {
                    float t=j/float(cuts);
                    V3 centre=mix(a,b,t*t*(3-2*t))+(start*(1-t)-finish*t)*(t*(1-t));
                    knots[j].p=mix(centre,knots[j].p,.27f)+bow*(2.18f*t*(1-t));
                    knots[j].radius=mix(base,end,t)+base*.11f*sinf(PI*t);
                }
            }
            for(auto& k:knots) k.radius=std::max(k.radius,.027f);
            cambium.add(std::move(knots));
            return;
        }
        // Start every scaffold inside the swelling below its junction.
        // Each lateral can then climb out of a different face of the fork.
        if(length(from)>0) {
            // The lower part of the elbow runs up inside the other half.
            // Seat its narrow end in the incoming wood, then widen around
            // the bend. Keep the head and every growing tip in place.
            V3 incoming=normalize(from);
            knots[0].p=a-incoming*base*.86f;
            knots[0].radius=base*.39f;
            knots[1].p=mix(knots[1].p,a+incoming*base*.43f,.34f);
        } else if(length(a-fork)<.79f&&base>.06f) {
            V3 dir=normalize(b-a);
            knots[0].p-=Y*(base*.81f)+dir*base*.52f;
            knots[0].radius*=.54f;
            knots[1].p-=Y*(base*.34f);
            if(base>.09f) {
                Rng join(seed+uint64_t((b.x+12)*1473)+uint64_t((b.z+13)*945));
                V3 seat=mix(a,fork,.3f)-Y*(2.9f*base);
                V3 shoulder=mix(a,knots[1].p,.78f);
                std::vector<Knot> lip{{seat,base*.66f},{mix(seat,a,.53f),base*1.1f},
                    {a-Y*base*.31f,base*1.25f},{mix(a,shoulder,.43f),base*1.14f},
                    {shoulder,base*.827f},{mix(knots[1].p,knots[2].p,.25f),base*.488f}};
                wood(m,join,lip,23,.07f,shade(bark,.978f));
            }
        }
        wood(m,r,knots,base>.16f?32:base>.093f?16:base>.035f?11:7,
             base>.09f?.135f:.064f,bark);
    }
    // Exposed to salt and morning sun, the lower edge has rolled further
    // over the broken branch than the high edge. A pair of checks starts
    // down in the dark cleft and opens out on the weathered side.
    void callus(const Affine& base,float h,float phi) {
        constexpr int n=183,lip=23,total=lip+79;
        struct Sample { V3 p,n; Tint color; };
        std::vector<std::array<Sample,n>> grid(total+1);
        bool high=form==crest;
        V3 upright=normalize(V3{base.x.y,0,base.z.y});
        float stretch=high?1.573f:1.248f;
        V3 along=cross(upright,Y),across=upright;
        V3 pit=along*(high?-.064f:.118f)+across*(high?.134f:-.127f)+Y*(h-2.29f);
        auto check=[](float x,float width) {
            float t=saturate(1-fabsf(x)/width);
            return t*t*(3-2*t);
        };
        auto heartwood=[&](float x,float z,float t) {
            float seam=x-(high?-.018f:.139f)-.16f*z+.081f*sinf(4.73f*z+phi)-.017f*cosf(z*15+phi);
            float dry=check(seam,.145f+.044f*cosf(7*z))+.52f*check(seam,.056f);
            float splinter=x+.348f-.186f*z+.058f*sinf(6*z);
            float split=check(splinter,.049f)*saturate(.36f-z*4.7f)+
                check(x-.347f+.29f*z+.036f*cosf(9*z),.049f)*saturate(z*3+.74f);
            float arc=31*x+2.416f*sinf(z*3+.92f*x+phi)+.43f*sinf(z*8-17*x);
            float grain=.054f*cosf(arc)+.021f*cosf(3*arc+phi+z*5);
            float y=h-1.046f-.151f*cosf(6*x+.7f*z)+.134f*sinf(4*z-phi)+grain;
            y+=.096f*sinf(12*z+3*x)*saturate(x*4.3f)+.123f*sinf(9*x+phi);
            y-=.486f*dry+.308f*split+.743f*t*t;
            y+=high?-.118f*z:.226f*x;
            return std::pair{y,(1-.47f*dry-.35f*split)*(.93f+grain*1.53f)};
        };
        for(int i=0;i<n;i++) {
            float a=TAU*i/n;
            float right=dot(radial(a),along),up=dot(radial(a),upright);
            // Torn away on one side, healed along a pair of shoulders
            // only. The opening is taller on the hillside tree, with a
            // run of weather checks just inside the uphill lip.
            float side=high?saturate(-1.32f*right-.47f*up+.28f*sinf(4*a+phi)):
                            saturate(.22f+right-.67f*up+.473f*sinf(3*a+phi));
            float shape=.935f+.105f*sinf(3*a-.44f*phi)+.078f*cosf(5*a+phi)+
                .041f*sinf(11*a)+.033f*cosf(17*a+phi);
            float rise=.148f*sinf(3*a+phi)+.126f*cosf(2*a-phi)+.057f*sinf(7*a);
            float scar=check(right-(high?.13f:-.24f)+.078f*sinf(a*7+.6f*phi),.35f);
            float slip=check(sinf(4*a-.56f*phi),.229f)*(.51f+.46f*sinf(a+.53f));
            side*=1-.87f*scar;
            V3 mouth{};
            for(int j=0;j<=lip;j++) {
                float t=float(j)/lip;
                float bead=sinf(t*PI);
                float f=1.537f-.663f*t-.231f*side*t*t+.172f*scar*t;
                float split=scar*(.63f+.37f*t)+slip*bead;
                float rib=.5f+.5f*cosf(17*a+.54f*sinf(5*a)+2.6f*t);
                float fold=.5f+.5f*sinf(37*a+2*cosf(11*a+1.07f*t)+t*6);
                f+=.016f*fold-.019f*rib*rib*rib+.08f*side*bead;
                float y=h-1.274f-.68f*(1-t)*(1-t)+.292f*side*bead+.117f*side;
                y+=.22f*t+rise+bead*(.023f*fold-.029f*rib)-.41f*split;
                float arc=a+.114f*t+.031f*sinf(4*a+t*2)+.021f*sinf(a*5-6.45f*t);
                float thick=mix(1.f,shape,t);
                float v=f*thick*stretch*dot(radial(arc),upright);
                float x=f*thick*dot(radial(arc),along)*.894f+.116f*v+.054f*sinf(3.1f*v);
                V3 p=along*x+upright*v+Y*y;
                float tone=(.87f+.123f*bead+.073f*fold-.079f*rib)*(1-.21f*split);
                float dry=saturate((t-.861f+(.191f+.117f*scar)*(1-side))*4.17f);
                Tint rind=tint(mix(untint(bark),V3{.619f,.623f,.608f},dry));
                grid[j][i]={point(base,p),{},shade(rind,tone)};
                mouth=p;
            }
            for(int j=lip+1;j<=total;j++) {
                float t=float(j-lip)/(total-lip);
                V3 q=mix(mouth,pit,t);
                float x=dot(q,along),z=dot(q,across);
                auto [y,tone]=heartwood(x,z,t);
                float join=saturate(6*t);
                q.y=mix(q.y,y,join*join*(3-2*join));
                q.y=mix(q.y,pit.y,saturate((t-.841f)*6.3f));
                Tint colour=shade(0xa9c7ec,tone*(1.27f-.87f*t*t)*(.74f+.26f*join));
                grid[j][i]={point(base,q),{},colour};
            }
        }
        for(int j=0;j<=total;j++) for(int i=0;i<n;i++) {
            int b=std::min(total-1,j);
            V3 u=grid[b+1][i].p-grid[std::max(0,b-1)][i].p;
            V3 v=grid[b][(i+1)%n].p-grid[b][(i+n-1)%n].p;
            grid[j][i].n=normalize(cross(u,v));
        }
        for(int j=1;j<=total;j++) for(int i=0;i<n;i++) {
            int k=(i+1)%n;
            auto a=grid[j-1][i],b=grid[j][i],c=grid[j-1][k],d=grid[j][k];
            Mat mat=j<=lip?BARK:WOOD;
            m.smooth(a.p,b.p,c.p,a.n,b.n,c.n,mat,b.color);
            if(j<total) m.smooth(c.p,b.p,d.p,c.n,b.n,d.n,mat,b.color);
        }
        // The annual grain bends around the scar. Short fibres remain
        // attached in bundles where the hard wood broke with the limb.
        Rng g(seed+28431*form+uint64_t(phi*12941));
        Mesh grain;
        for(int i=0;i<11;i++) {
            float z=g.range(-.394f,.354f),x=g.range(.139f,.464f)*(i%2?1:-1)+z*.13f;
            float y=heartwood(x,z,.38f).first;
            V3 foot=along*x+across*z+Y*y;
            V3 slant=normalize(Y+across*g.range(-.41f,.77f)+along*x*.7f);
            float reach=g.range(.112f,.297f),s=g.range(.012f,.037f);
            for(int k=0;k<3;k++) {
                V3 q=foot+along*(k*s*.69f);
                V3 tip=q+slant*reach+across*(s*k*.67f)+Y*g.range(-.089f,.048f);
                geo::tube(grain,{{q-slant*.642f,s*.76f},{q,s*.93f},
                    {mix(q,tip,.52f)+along*(.011f*sinf(k*2+i)),s*.772f},
                    {mix(q,tip,.83f)-across*.009f,s*.551f},{tip,s*.276f},
                    {tip+Y*(s*.16f),s*.071f}},WOOD,11,shade(0xbcc9e3,g.range(.73f,1.132f)));
            }
        }
        geo::append(m,grain,base);
    }
    // The load peeled one side of a limb away along its fibres. The
    // opposite side snapped across the grain. Pin the old wood surface
    // to the rolled lip, tearing it into steps along the principal split.
    void torn(const std::array<V3,72>& mouth,const Affine& base,float h,float phi) {
        constexpr int count=72,depth=44;
        Rng wear(seed+uint64_t(phi*17211)+variant);
        V3 u=radial(phi+.231f),v=cross(u,Y);
        Affine inv=inverse(base);
        V3 centre{.072f,h-2.14f,.128f};
        std::array<V3,count> last=mouth;
        for(int j=1;j<=depth;j++) {
            float t=j/float(depth);
            std::array<V3,count> ring{};
            std::array<float,count> tone{};
            for(int i=0;i<count;i++) {
                V3 p=mix(point(inv,mouth[i]),centre,t);
                float x=dot(u,p),z=dot(v,p);
                float crack=x-.094f-.172f*z+.026f*sinf(7*z+phi);
                float pore=.5f+.5f*sinf(68*x+3.1f*cosf(z*4+x*7)+phi);
                float rip=.5f+.5f*sinf(18*x+.71f*sinf(z*6)+.78f*phi+.47f*sinf(14*x-3*z));
                float dry=saturate((fabsf(crack)-.037f)/.108f);
                float step=.129f*rip*rip+.053f*pore;
                float seat=h-.618f-.46f*t*t-.135f*cosf(6*x+phi)-.156f*sinf(4*z-phi);
                seat+=step-.45f*(1-dry)-.61f*saturate((t-.48f)*2.17f);
                if(form==crest) seat+=.247f*sinf(4*z+.63f)*saturate(x*5+.71f);
                seat+=.113f*sinf(10*z+phi)*saturate(x*4);
                seat-=.236f*saturate((.056f-fabsf(x-.326f-.218f*z))/.056f);
                float attach=saturate(5*t);
                p.y=mix(p.y,mix(seat+wear.range(-.011f,.011f),centre.y,saturate((t-.89f)*9.1f)),attach);
                tone[i]=(.32f+.68f*dry)*(.87f+.119f*pore+.173f*rip)*(1-.73f*t*t);
                ring[i]=point(base,p);
            }
            for(int i=0;i<count;i++) {
                int k=(i+1)%count;
                Tint woodTint=shade(0xc7925b,(tone[i]+tone[k])*.5f);
                m.tri(last[i],ring[i],last[k],WOOD,woodTint);
                if(j<depth) m.tri(last[k],ring[i],ring[k],WOOD,woodTint);
            }
            last=ring;
        }
        // A splinter is thick and sap stained below, with a torn pair
        // of unequal pale fibres at the free end. The buried heel goes
        // through the floor of the socket. Keep the split itself open.
        for(int i=0;i<(form==crest?26:34);i++) {
            float t=wear.range(-.54f,.48f);
            float x=(i%3?1.f:-1.f)*wear.range(.15f,.46f)+.075f+t*.18f;
            float z=t*(1-.69f*fabsf(x));
            float wide=wear.range(.016f,.061f),thick=wide*wear.range(.43f,.81f);
            float reach=wear.range(.173f,.53f)+.37f*fabsf(x)+.23f*sinf(10*x+phi);
            float top=h-.66f+reach;
            V3 end=u*x+v*z+Y*top;
            V3 axis=normalize(Y+u*(x*.379f)+v*wear.range(-.33f,.28f));
            std::array<V3,6> old{};
            float angle=wear.range(-.29f,.22f);
            for(int j=0;j<=6;j++) {
                float t=j/6.f;
                V3 q=end-axis*((1-t)*1.82f)+u*(.029f*sinf(4*t+phi));
                std::array<V3,6> ring;
                for(int k=0;k<6;k++) {
                    float a=k*TAU/6+angle;
                    float scale=(1.12f-.37f*t-.657f*t*t*t)*wear.range(.86f,1.18f);
                    V3 p=q+(u*(wide*cosf(a))+v*(thick*sinf(a)))*scale;
                    if(j==6) p-=Y*(wide*wear.range(.1f,2.9f));
                    ring[k]=point(base,p);
                }
                for(int k=0;k<6;k++) {
                    int b=(k+1)%6;
                    if(j) m.quad(old[k],ring[k],ring[b],old[b],WOOD,
                        shade(k==1||k==2?0xa96937:0xe6ae6d,(.42f+.53f*t)*wear.range(.83f,1.09f)));
                    if(j==6) m.tri(ring[k],ring[b],point(base,q),WOOD,0xdfa56e);
                }
                old=ring;
            }
        }
    }
    // Raised bark along the two torn sides of a living collar.
    void wound(V3 p,V3 dir,float depth,float radius,bool blown) {
        float phi=r.range(0,TAU);
        auto base=upright(p,dir,phi)*scale({radius,radius,radius*r.range(.77f,1.28f)});
        float h=depth/radius;
        bool oldKnot=exposed(form)&&radius>.054f;
        bool eroded=oldKnot&&(form==spur||form==crest);
        if(eroded) cambium.hollows.push_back({inverse(base),h,radius,
            normalize(V3{base.x.y,0,base.z.y}),form==crest?1.573f:1.248f});
        else if(oldKnot) cambium.hollows.push_back({inverse(base),h,radius});
        bool mature=form==fountain||form==precinct||form==lane||resin()||exposed(form);
        if(mature) {
            blown=true;
            // The ridge of living tissue below the cut joins the trunk
            // gradually. The rim turns back over this swollen shoulder.
            V3 below=p+dir*(depth-radius*1.697f);
            cambium.add({{p,radius*.62f},{below-Y*(radius*.28f),radius*1.128f},
                          {below+dir*(radius*.089f),radius*.887f}});
            if(exposed(form)) {
                V3 curl=normalize(cross(dir,Y));
                for(float sign:{-1.f,1.f}) {
                    V3 edge=dir*(depth-(eroded?1.391f:.69f)*radius)+curl*(sign*radius*.63f);
                    cambium.add({{p-Y*(radius*1.94f),radius*.68f},
                         {p+edge*.81f-Y*(radius*.74f),radius*(.61f+sign*.134f)},
                         {p+edge+Y*(sign*radius*.29f),radius*.41f},
                         {p+edge*.76f+Y*(radius*1.24f),radius*.36f}});
                }
            }
        }
        if(oldKnot&&(form==spur||form==crest)) {
            callus(base,h,phi);
            return;
        }
        constexpr int n=72;
        constexpr float radiusAt[]={1.42f,1.28f,1.16f,1.10f,.99f,.89f,.79f,.73f,
                                     .69f,.65f,.60f,.54f,.47f,.41f,.33f,.25f,.16f,.071f};
        constexpr float top[]={-1.35f,-.91f,-.55f,-.25f,-.064f,.014f,0,-.045f,
                               -.136f,-.197f,-.214f,-.238f,-.245f,-.247f,-.274f,-.288f,-.34f,-.38f};
        constexpr int levels=std::size(top);
        std::array<V3,n> last{},ring{},old{},norm{};
        bool oliveRim=mature&&s!=plane;
        auto check=[&](int j,int i) {
            return (i==24+(j>5)&&j>=3&&j<=9)||(i==49-(j>8)&&j>=6&&j<12)||
                   (i==62&&j>2&&j<7)||(i==11+(j>2)&&j>0&&j<6);
        };
        for(int j=0;j<levels;j++) {
            float f=radiusAt[j];
            for(int i=0;i<n;i++) {
                float a=TAU*i/n;
                float g=1+.095f*sinf(3*a+phi)+.046f*cosf(5*a-1.1f)+.036f*cosf(9*a+.7f);
                float yaw=a+.23f*(1-f)+.034f*sinf(4.7f*f+2*a);
                float rise=(.082f*sinf(6*a+phi)+.146f*cosf(3*a-.2f)+.081f*sinf(11*a+phi));
                if(blown) rise+=.043f*cosf(21*a-phi)+.084f*sinf(9*a);
                if(mature) {
                    g=1+(g-1)*.521f+.123f*cosf(2*a+phi);
                    rise=rise*.32f+.087f*cosf(a+phi);
                }
                if(oliveRim) {
                    g+=.083f*cosf(3*a-phi)+.046f*sinf(7*a+.069f*j);
                    rise+=.111f*cosf(2*a)+.054f*sinf(8*a+phi);
                    if(exposed(form)) {
                        g+=.133f*cosf(a-.362f)+.061f*sinf(5*a+.53f*phi);
                        rise=.63f*rise+.128f*sinf(2*a+phi)+.022f*cosf(7*a-.26f*j);
                    }
                }
                float split=(i==6||i==7||i==40||(j>11&&i==26))&&j>=8?.183f:0.f;
                if(blown) {
                    // Storm damage starts on the torn side only. Preserve
                    // the intact heart and irregular overgrowth opposite.
                    int lip=13+(j>11)+(j>13)-(j>15);
                    split=j>=8&&j<=15&&i==lip?.137f:j>8&&j<12&&i==43?.072f:0;
                    g+=.064f*cosf(a+.256f*phi)-.039f*cosf(2*a-phi);
                }
                V3 radialDir=radial(yaw);
                V3 v=radialDir*(f*g)+Y*(h+top[j]+rise*f*.81f-split+.011f*sinf(j*1.9f+phi));
                if(oliveRim) {
                    // The lower lip rolls in over the cut. A few checks
                    // open in the stretched shoulder on the other side.
                    float ridge=saturate(1-fabsf(j-5)*.235f);
                    float bulge=.051f*sinf(5*a+phi)+.084f*cosf(3*a);
                    v+=radialDir*(.124f*sinf(PI*f*.93f)+bulge*ridge)
                        +Y*((bulge-.066f)*ridge);
                    if(check(j,i)) v-=(Y*.093f+radialDir*.037f);
                } else if(mature) v+=radialDir*(.136f*saturate((f-.64f)*2.3f))+
                           Y*(.084f*cosf((j-5)*.62f)*saturate(1-.24f*fabsf(j-5)));
                if(exposed(form)) {
                    float inside=saturate((j-3.f)/6);
                    float lip=saturate(1-fabsf(j-6)*.222f);
                    float rolled=saturate(.4f+.63f*sinf(a+phi));
                    v-=Y*(.128f+.092f*inside+.213f*rolled*f);
                    if(oldKnot) {
                        v.y-=.144f+.278f*saturate((j-8)*.131f)+.556f*saturate((3-j)*.34f);
                        v.x+=.064f*(1-f);
                        v.z+=.082f*(1-f);
                        float side=saturate(.63f+.82f*sinf(a*2.1f-phi));
                        float split=saturate(1-fabsf(sinf(a*9+.74f*phi))*2.14f);
                        v+=Y*(side*(.078f*sinf(25*a+phi)-.245f*split));
                        v+=radialDir*(side*.036f*sinf(17*a+phi+.28f*j));
                    }
                    v+=radialDir*(.119f*lip*rolled+.37f*saturate((5.f-j)/5));
                    if(j<8) v+=Y*(.033f*sinf(a*9+.82f*j));
                }
                ring[i]=point(base,v+Z*(.153f*f*f));
                int b=std::max(0,j-1),e=std::min(levels-1,j+1);
                V3 tangent=radialDir*(top[e]-top[b])+Y*(radiusAt[b]-radiusAt[e]);
                norm[i]=normalize(vector(base,tangent));
            }
            for(int i=0;i<n;i++) {
                int k=(i+1)%n;
                if(!j) continue;
                Tint t=shade(bark,.913f+.079f*cosf(1.51f*i-.12f*j)+.219f*cosf(.72f*i+.03f*j));
                if(mature) t=shade(bark,.89f+.084f*sinf(i*.26f-j*.24f));
                if(exposed(form)) t=shade(bark,.727f+.066f*sinf(i*.166f-j*.37f));
                if(j>8) {
                    bool dark=(i>=5&&i<=7)||(i>=39&&i<=40)||(j>11&&(i==25||i==26));
                    if(blown) {
                        int lip=13+(j>11)+(j>13)-(j>15);
                        dark=(j<=15&&(i==lip||i==lip-1))||(j<12&&(i==43||i==42));
                    }
                    t=dark?0x351908:shade(blown?0x805639:0xc28e56,.915f+.135f*cosf(j*4.1f+i*.011f));
                    if(exposed(form)&&!dark) t=shade(0xb88659,
                        .763f+.133f*cosf(i*.741f+j*.39f)+.121f*sinf(j*3.19f+.51f*sinf(i*.42f)));
                }
                Mat mat=j>8?WOOD:BARK;
                if(oldKnot&&j<=7) {
                    float stress=.5f+.5f*sinf(i*1.47f+phi);
                    t=shade(bark,.634f+.297f*stress);
                    if(j==4 && stress>.66f) {
                        V3 start=mix(last[i],last[k],.51f);
                        V3 side=normalize(last[i]-last[k]);
                        V3 up=normalize(ring[i]-last[i]);
                        V3 out=norm[i];
                        V3 tip=start+(up*(.476f+.263f*stress)+out*(.026f+.086f*stress))*radius;
                        V3 mid=mix(start,tip,.57f)-out*(radius*.016f);
                        float w=length(last[i]-last[k])*.47f;
                        V3 thick=out*(radius*.027f);
                        V3 a=start-side*w-thick,b=start+side*w-thick;
                        V3 c=mid-side*w*.737f,d=mid+side*w*.921f;
                        V3 e=tip-side*w*.519f,f=tip+side*w*.24f-up*w;
                        m.quad(a,b,d,c,BARK,t);m.quad(c,d,f,e,BARK,t);
                        m.quad(b-thick,a-thick,c-thick,d-thick,WOOD,0xa76534);
                        m.quad(d-thick,c-thick,e-thick,f-thick,WOOD,0xc5824b);
                        for(auto pair:{std::pair{a,c},std::pair{c,e},std::pair{e,f},std::pair{f,d},std::pair{d,b}})
                            m.quad(pair.first,pair.second,pair.second-thick,pair.first-thick,BARK,shade(t,1.36f));
                    }
                }
                if(oliveRim&&(check(j,i)||check(j,k))) t=shade(t,.516f);
                m.smooth(last[i],ring[i],ring[k],old[i],norm[i],norm[k],mat,t);
                m.smooth(last[i],ring[k],last[k],old[i],norm[k],old[k],mat,t);
                if(j==levels-1) m.tri(point(base,Y*(h-(oldKnot?1.15f:exposed(form)?.639f:.419f))+
                    (oldKnot?V3{.064f,0,.082f}:V3{})),ring[k],ring[i],BARK,0x503426);
            }
            last=ring;
            old=norm;
            if(oldKnot&&j==8) {
                torn(ring,base,h,phi);
                break;
            }
        }
    }
    // An individual clod follows the grade transform of the root underneath
    // it. Its outer edge dives below grade and carries loose, angular grit.
    void heave(Mesh& bed,Rng g,V3 d,float radius) {
        V3 u=cross(d,Y);
        V3 centre=d*radius*g.range(1.17f,1.49f)+u*radius*g.range(-.25f,.24f);
        float span=radius*g.range(.62f,.99f),width=radius*g.range(.31f,.693f);
        float rise=radius*g.range(.158f,.376f);
        if(exposed(form)) {
            span*=1.46f;
            width*=1.59f;
            rise*=.613f;
        }
        if(form==precinct) span=std::min(span,.948f-length(centre));
        constexpr int n=27;
        std::array<V3,n> previous{};
        previous.fill(centre+Y*rise);
        for(int j=1;j<=6;j++) {
            float t=j/6.f;
            std::array<V3,n> ring;
            for(int i=0;i<n;i++) {
                float a=i*TAU/n;
                float extent=t*g.range(.901f,1.086f);
                V3 offset=(d*(cosf(a)*span)+u*(sinf(a)*width))*extent;
                float y=rise*(1-t*t*(exposed(form)?2.38f:1.8f)+g.range(-.115f,.106f));
                ring[i]=centre+offset+Y*y;
                if(j>2&&j<(exposed(form)?5:6)&&g.chance(.47f)) {
                    float r=radius*g.range(.013f,.073f);
                    geo::ellipsoid(bed,ring[i],{r*.81f,r*.684f,r},g.chance(.29f)?LIMESTONE:SOIL,
                                   6,3,shade(0xbb9e73,g.range(.51f,.92f)));
                }
            }
            for(int i=0;i<n;i++) {
                int k=(i+1)%n;
                Tint col=shade(exposed(form)?0xa69165:0xe7cfaf,g.range(.85f,1.05f)*(.78f+.22f*t));
                bed.tri(previous[i],ring[k],ring[i],SOIL,col);
                if(j>1) bed.tri(previous[i],previous[k],ring[k],SOIL,col);
            }
            previous=ring;
        }
    }
    // The ledge breaks uphill on the west. The crevice only admits a
    // short reach in that direction. The deeper fan runs along the dip.
    V3 intoRock(V3 p) const {
        if(form==spur&&p.x<-.148f) {
            float w=.192f+.092f*saturate(p.z*1.8f);
            p.x=-.148f-w*(1-expf((p.x+.148f)/w));
        }
        return p;
    }
    float loam(V3 q) const {
        float x=q.x,z=q.z;
        float dist=width(q);
        float shoulder=.088f+.019f*sinf(x*7+z*5)+.017f*sinf(z*13-x*6.4f);
        float along=x*.78f+z*.625f;
        float scour=saturate(.56f+.42f*sinf(9*along+7*z)+.29f*sinf(8*z-17*x));
        float apron=form==crest?saturate(.081f+1.46f*z):saturate(.63f-x+.37f*z);
        float edge=dist*(1+.153f*scour-.243f*apron+.069f*cosf(13*z-4*x));
        float bank=shoulder-.037f*dist-.166f*powf(edge,4.16f);
        float ridges=.011f*sinf(x*17+z*11)+.006f*cosf(z*31-x*8)+
            .006f*cosf(37*x+5*z+.56f*sinf(22*z));
        // Little shelves of trapped litter behind the downhill lips.
        if(form==spur) bank+=.056f*saturate(.36f-x*2.36f)*saturate(z+.54f);
        else bank+=apron*(.081f+.048f*cosf(7*x-4*z))*saturate(1.65f-dist);
        float rill=.5f+.5f*sinf(18*along+.67f*sinf(9*z));
        bank-=.047f*rill*rill*rill*scour;
        return bank+ridges;
    }
    float bank(V3 q) const {
        // Blend sharp corners across the packed earth only. Additional
        // cover at a slope break follows the adjacent high rock.
        float ground=level(q);
        float around=level(q+X*.054f)+level(q-X*.054f)+level(q+Z*.054f)+level(q-Z*.054f);
        return .484f*ground+.129f*around+loam(q);
    }
    // Shear webs between the stock and the slope. Each fluting divides
    // first along the dip of the stone, then to either side of a chip.
    // The lower margin of the web is embedded in the joint. Its broad
    // foot persists much farther from the trunk than the high ridge.
    void finger(Mesh& bed,Rng& g,V3 start,V3 trend,float len,float girth,float drift,
                int rank,float angle) {
        const int steps=rank==0?91:rank==1?55:31,around=rank==0?56:rank==1?37:21;
        V3 turn=cross(trend,Y);
        float reach=g.range(.62f,.86f);
        float peak=g.range(.24f,.56f),ridge=g.range(.82f,1.23f);
        float joint=g.range(.23f,.55f),roll=g.range(-.44f,.37f);
        float end=g.range(.63f,.84f);
        V3 fall=form==spur?V3{-.887f,0,.46f}:V3{.13f,0,.991f};
        float downhill=saturate(dot(trend,fall));
        auto ease=[](float a){a=saturate(a);return a*a*(3-2*a);};
        auto path=[&](float t) {
            float bend=drift*t+.068f*sinf(PI*t)*sinf(3.62f*t+angle);
            bend+=.037f*t*sinf(9.71f*t-2*angle)+.014f*t*sinf(18*t+angle);
            return start+len*(trend*t+turn*bend+fall*(.137f*t*t*downhill));
        };
        auto radius=[&](float t) {
            float nub=ease(1-fabsf(t-peak)*6.55f);
            float swell=.74f+.053f*cosf(13*t+angle)+.14f*nub;
            return girth*(.009f+.991f*powf(1-t,1.19f))*swell;
        };
        // The upper part grows in the shared cambium of the trunk.
        // Continue its paired shoulders along the fork. They vanish
        // below the thinner, folded surface at the shallow end.
        if(rank==0) {
            for(int k=-1;k<=1;k++) {
                std::vector<Knot> vein;
                V3 heel=start-trend*.107f+turn*(k*.072f);
                heel.y=.83f+.17f*downhill;
                vein.push_back({heel,.109f});
                for(int j=0;j<=14;j++) {
                    float t=j*(.655f/14);
                    float r=radius(t);
                    V3 p=intoRock(path(t)+turn*r*(.47f*k+.106f*sinf(16*t+angle)));
                    float ridge=.628f*powf(1-t,4.f)*(.68f+.25f*downhill);
                    float lift=.219f*(1-t)+ridge-.067f*fabsf(k);
                    p.y=bank(p)+lift-ease(t*1.89f)*(.18f+.042f*fabsf(k));
                    vein.push_back({p,r*(.61f-.079f*fabsf(k))});
                }
                cambium.add(std::move(vein));
            }
        }
        struct Sample { V3 p,n; };
        std::vector<std::array<Sample,56>> rings(steps);
        for(int j=0;j<steps;j++) {
            float t=j/float(steps-1);
            V3 q=path(t);
            V3 lateral=normalize(mix(turn,normalize(cross(path(t+.025f)-path(t-.025f),Y)),.46f));
            float r=radius(t),below=ease((t-end)/(1-end));
            float axis=roll*(1-t)+.16f*sinf(angle+5.69f*t)+.07f*sinf(15.3f*t-angle);
            float cusp=ease(1-fabsf(t-joint)*3.8f);
            float flare=rank==0?powf(saturate(1-t/reach),3.5f):0;
            float fibre=rank?.702f:.43f;
            float height=rank==0?.231f+.172f*downhill:.0f;
            for(int k=0;k<around;k++) {
                float a=TAU*k/around;
                float w=sinf(a),top=std::max(0.f,cosf(a)),rolloff=1-top;
                // A humped triangular crest runs into a thin sheet. A
                // furrow swings outward at the split to mark the socket.
                float line=a+.21f*sinf(t*5+angle)+.034f*cosf(23*t+2*a);
                float channel=saturate(1-5.8f*fabsf(sinf(3*line+angle*.57f)));
                float furrow=.5f+.5f*cosf(16*line+1.23f*cosf(t*11+4*a));
                float check=saturate(1-4.2f*fabsf(cosf(9*line+1.4f*sinf(17*t+a))));
                float raised=powf(top,1.713f+.475f*cosf(t*6+angle));
                float vein=(.874f+.081f*sinf(6*line+angle)+.131f*furrow-
                            .192f*channel*channel-.14f*check)*(1-.14f*cusp);
                float twist=.136f*sinf(11*t-3*a+angle)*top;
                float wing=1+.173f*sinf(a-angle)+.174f*cusp+.079f*cosf(3*a+2*t+angle);
                float x=(w*wing+axis*raised*.46f+twist*.74f)*r;
                V3 p=intoRock(q+lateral*x);
                float h=(flare*height+ridge*r*fibre)*raised*vein;
                float burl=.49f+.25f*cosf(63*t+3*a)+.22f*sinf(34*t+5*a);
                h+=.098f*r*top-.249f*r*rolloff-.004f;
                float seam=saturate(1-19*fabsf(w-.323f*sinf(8*t+angle)-.26f*cosf(t*9+angle)));
                h+=top*burl*(1-check)*(rank?.004f:.006f)-seam*r*.18f*top;
                if(rank) h+=.048f*r*top*ease(1-t);
                if(cosf(a)<0) h+=cosf(a)*(.017f+r*.48f);
                float sink=ease((width(p)-(form==crest?.863f:.794f))*4.76f);
                h-=.193f*below+.32f*sink;
                p.y=bank(p)+h;
                rings[j][k].p=p;
            }
        }
        auto cap=[&](int row){return (rings[row][0].p+rings[row][around/2].p)*.5f;};
        for(int j=0;j<steps;j++) for(int k=0;k<around;k++) {
            V3 a=rings[j][(k+1)%around].p-rings[j][(k+around-1)%around].p;
            V3 b=rings[std::min(j+1,steps-1)][k].p-rings[std::max(j-1,0)][k].p;
            rings[j][k].n=normalize(cross(a,b));
        }
        for(int j=1;j<steps;j++) for(int k=0;k<around;k++) {
            int i=(k+1)%around;
            auto a=rings[j-1][k],b=rings[j-1][i],c=rings[j][k],d=rings[j][i];
            float phase=k*TAU/around+.162f*sinf(.147f*j-angle)+.47f*angle;
            V3 q=a.p;
            float ray=.5f+.5f*cosf(11*phase+.073f*j+1.78f*cosf(4*phase));
            float field=dot(q,{17.2f,5.4f,8.67f})+.76f*cosf(4.3f*q.z+7*q.y);
            float flake=.5f+.5f*cosf(field*3.79f+sin(phase*3)+cosf(17*q.x-27*q.z));
            float patch=.5f+.5f*sinf(field+1.91f*cosf(6*q.x-3*q.y));
            float dry=saturate((a.p.y-bank(a.p))/.036f);
            float joint=saturate(1-3.4f*fabsf(sinf(7*phase+cosf(field*.9f))));
            float stain=(.546f+.24f*patch+.104f*ray+.213f*flake-.146f*joint);
            Tint t=shade(bark,stain*(.71f+.29f*dry)*(.77f+.23f*dot(a.n,b.n)));
            bed.smooth(a.p,b.p,c.p,a.n,b.n,c.n,BARK,t);
            bed.smooth(c.p,b.p,d.p,c.n,b.n,d.n,BARK,t);
            if(j==1) bed.tri(cap(0),b.p,a.p,BARK,t);
            if(j==steps-1) bed.smooth(cap(steps-1),c.p,d.p,trend,c.n,d.n,BARK,t);
        }
        // Narrow pieces of bark lifting off along the wet margin. Sink
        // both ends and close the edge where the flake is still attached.
        if(rank<2) {
            Rng scales(seed+uint64_t((angle+17)*926143));
            for(int i=0;i<(rank?5:21);i++) {
                int start=int(scales.range(.19f,.578f)*steps);
                int side=int(scales.range(-.136f,.149f)*around)+around;
                int depth=rank?7:14;
                Tint tone=shade(bark,scales.range(.61f,1.14f));
                V3 p{},q{},r{},s{};
                for(int j=0;j<=depth;j++) {
                    float t=float(j)/depth;
                    int k=side+int(1.57f*sinf(t*3.16f+2.74f*i));
                    auto a=rings[start+j][k%around],b=rings[start+j][(k+1)%around];
                    float edge=sinf(PI*t);
                    V3 u=a.p+a.n*(.0027f*edge-.0017f);
                    V3 v=mix(a.p,b.p,.13f+.719f*edge)+b.n*(.0056f*edge-.0022f);
                    V3 x=u-a.n*.004f,y=v-b.n*.006f;
                    if(j) {
                        bed.quad(p,q,v,u,BARK,tone);
                        bed.quad(s,r,x,y,BARK,shade(tone,.48f));
                        bed.quad(p,u,x,r,BARK,shade(tone,.59f));
                        bed.quad(v,q,s,y,BARK,shade(tone,.82f));
                    }
                    if(!j) bed.quad(u,x,y,v,BARK,tone);
                    if(j==depth) bed.quad(u,v,y,x,BARK,tone);
                    p=u;q=v;r=x;s=y;
                }
            }
        }
        if(rank==2) return;
        for(float sign:{-1.f,1.f}) {
            if(rank&&g.chance(.39f)) continue;
            float t=sign>0?joint:g.range(.248f,.497f);
            V3 d=normalize(trend+turn*(sign*g.range(.55f,1.32f))+fall*.31f);
            finger(bed,g,path(t),d,len*g.range(.431f,.62f),radius(t)*g.range(.72f,.93f),
                   sign*g.range(-.081f,.101f),rank+1,angle+g.range(1.48f,4.91f));
        }
    }
    // Humus collects where the upper face splits from the lens below.
    // Carry the bed across the whole flare. All pieces of scree extend
    // through its surface into the joint.
    void pocket(Mesh& bed,Rng g) {
        constexpr int n=341;
        std::array<V3,n> prior{};
        V3 centre=Y*bank({});
        prior.fill(centre);
        for(int j=1;j<=117;j++) {
            std::array<V3,n> ring;
            float t=j/117.f;
            for(int i=0;i<n;i++) {
                float a=i*TAU/n;
                V3 q=radial(a+g.range(-.0031f,.0031f))*(t*(1.241f+.045f*sinf(7*a)+g.range(-.003f,.003f)));
                if(form==spur&&q.x<-.183f) q.x=-.183f+(q.x+.183f)*.591f;
                float lip=saturate((t-.789f)*4.739f);
                q.y=bank(q)-.314f*lip*lip+g.range(-.003f,.004f);
                ring[i]=q;
                if(j<28||j>107||!g.chance(.071f)) continue;
                if(g.chance(.063f)) {
                    V3 d=radial(g.range(0,TAU));
                    blade(bed,g,q+Y*.003f,d,Y,g.range(.046f,.078f),0xaf8031,0xa78552,true);
                } else {
                    // Jagged shale plates, half-buried with an uneven
                    // fracture plane and a warmer core along one edge.
                    float r=.0061f+.061f*powf(g.unit(),3.84f);
                    Mat material=g.chance(.368f)?LIMESTONE:SOIL;
                    Tint tone=shade(material==SOIL?0x9a866e:0x675541,g.range(.61f,1.f));
                    auto centre=q+Y*r*g.range(.14f,.46f);
                    std::array<V3,9> shoulder{},heel{};
                    float turn=g.range(0,6.2f);
                    for(int l=0;l<9;l++) {
                        V3 v=radial(turn+TAU*l/9.f)*V3{1,0,.653f};
                        shoulder[l]=q+v*g.range(.71f,1.157f)*r;
                        shoulder[l].y=bank(shoulder[l])+r*g.range(-.14f,.087f)-.314f*lip*lip;
                        heel[l]=q+v*g.range(.69f,.94f)*r;
                        heel[l].y=bank(heel[l])-r*.817f-.314f*lip*lip;
                    }
                    for(int l=0;l<9;l++) {
                        int k=(l+1)%9;
                        bed.tri(centre,shoulder[k],shoulder[l],material,tone);
                        bed.quad(shoulder[l],shoulder[k],heel[k],heel[l],material,shade(tone,.774f));
                        bed.tri(q-Y*r,heel[l],heel[k],material,tone);
                    }
                }
            }
            for(int i=0;i<n;i++) {
                int k=(i+1)%n;
                Tint tint=shade(0x98836b,g.range(.82f,1.084f));
                bed.tri(prior[i],ring[k],ring[i],SOIL,tint);
                if(j>1) bed.tri(prior[i],prior[k],ring[k],SOIL,tint);
            }
            prior=ring;
        }
        // The centre of the pocket is packed deep into the open joint.
        // Taper beneath the bole and follow the slant of the fracture.
        for(int j=1;j<=12;j++) {
            std::array<V3,n> ring{};
            float t=j/12.f;
            for(int i=0;i<n;i++) {
                V3 edge=prior[i];
                V3 step=radial(i*TAU/n)*V3{.529f,0,.694f};
                V3 lower=step*(1-.71f*t*t)+V3{-.108f*t,-.134f-1.49f*t,.093f*t};
                ring[i]=mix(edge,lower,j<3?.52f:.94f)+radial(i*TAU/n)*g.range(-.042f,.042f);
            }
            for(int i=0;i<n;i++) {
                int k=(i+1)%n;
                Tint tone=shade(0x897046,g.range(.76f,1.11f));
                bed.quad(prior[i],prior[k],ring[k],ring[i],SOIL,tone);
                if(j==12) bed.tri({-.21f,-1.83f,.14f},ring[i],ring[k],SOIL,tone);
            }
            prior=ring;
        }
    }
    void heart(float radius,float h,V3 lean) {
        // Spiral ridges in the bole fork into swollen roots and continue
        // up to the pollard. Roots dive more steeply beyond the flare.
        int count=s==olive?9:7;
        for(int i=0;i<count;i++) {
            V3 d=radial((i+r.range(-.19f,.17f))*TAU/count);
            float size=radius*r.range(.89f,1.17f);
            float spread=2.14f+.32f*sinf(i*17.6f);
            V3 stub=Y*(radius*1.77f)+d*(radius*.39f);
            V3 j=Y*radius*.441f+d*radius*1.018f;
            V3 v=d*(size*spread)+crook(size*.161f)-Y*radius*.242f;
            V3 tip=d*((spread+.46f)*size)-Y*(size*1.14f);
            if(form==precinct||form==fountain||form==lane||resin()||exposed(form)) {
                V3 turn=cross(d,Y)*radius;
                j+=turn*(.263f*sinf(4.15f*i))+Y*(radius*.177f*cosf(2.681f*i));
                v+=turn*(.312f*cosf(4.23f*i));
                stub+=Y*(radius*.521f*sinf(i*2.815f));
                if(form==precinct) {
                    v*=std::min(1.f,.898f/length(v));
                    tip=v-Y*radius*1.36f+d*.053f;
                }
            }
            auto foot=mix(v,tip,.52f)+crook(size*.101f);
            if(exposed(form)) {
                V3 side=cross(d,Y)*size;
                V3 offset=side*sinf(4.61f*i+1.19f);
                j+=offset*.142f;
                v+=offset*.19f+Y*(radius*(.17f+.103f*cosf(i*3.1f)));
                foot=v+size*(d*.31f-Y*.41f)-offset*.163f;
                tip=foot+d*size*.217f-Y*size*.91f+offset*.266f;
            }
            feet.emplace_back();
            tree.roots.push_back({d*(size*spread),0});
            if(living()) {
                // The submerged buttress is part of the main surface.
                // Thin lateral roots follow the actual fall line from
                // there, disturbing the soil at the lip of the bed.
                V3 kink=crook(radius*.145f);
                if(form==spur||form==crest) {
                    // Keep the RNG of the existing trunk and its two
                    // leaders independent of the new root subdivisions.
                    // The six-ring root used 175 values and its four-ring
                    // side shoot (present on two toes in three) used 76.
                    for(int draw=0;draw<175+(i%3?76:0);draw++) r.next();
                    auto& bed=feet.back();
                    Rng local(seed+19761*i+701*form);
                    if(i==0) pocket(bed,local);
                    V3 u=cross(d,Y);
                    float flare=local.range(.91f,1.22f);
                    float bend=local.range(-.157f,.159f);
                    float fall=form==crest?saturate(d.z):saturate(.38f*d.z-.34f*d.x);
                    V3 start=d*(radius*.598f)+u*(size*bend);
                    float len=size*local.range(1.82f,2.369f)+.133f*fall;
                    // The flutings start inside the stock and reach the
                    // packed section at a gradual angle. The same crest
                    // line continues in the finer branching root.
                    finger(bed,local,start,d,len,size*flare*(.542f+.249f*fall),bend,0,local.range(0,TAU));
                    continue;
                }
                V3 heel=j+d*(radius*.42f)-Y*(radius*.42f);
                std::vector<Knot> toe{{stub,radius*.27f},
                    {mix(stub,j,.45f)+kink,radius*.351f},{j,radius*.381f},
                    {heel,radius*.249f},{mix(heel,v,.6f)-Y*radius*.17f,radius*.133f}};
                if(exposed(form)) {
                    toe[3].p+=cross(d,Y)*(size*.216f*sinf(i*2.2f))+Y*(size*.118f);
                    toe[4].p+=Y*(size*.096f);
                    toe.push_back({v-Y*(size*.221f),radius*.063f});
                    toe.push_back({foot-Y*(size*.23f),radius*.032f});
                }
                if(exposed(form)) {
                    // Only the shoulder is fixed to the upright mesh.
                    // The full taper below will be tilted to each slope.
                    toe.resize(4);
                    toe[2].p-=d*(size*.176f);
                    toe[3]={j-d*(size*.28f)-Y*(size*.551f),size*.09f};
                }
                cambium.add(std::move(toe));
                auto& bed=feet.back();
                V3 ridge=mix(j,v,.39f)+kink*.47f;
                if(form==precinct||form==fountain) ridge-=Y*radius*.117f;
                if(exposed(form)) {
                    Rng run(seed+15611*i+91*form+variant);
                    V3 side=cross(d,Y)*size;
                    V3 seam=mix(j,ridge,.66f)+side*(.144f*sinf(i*1.473f));
                    wood(bed,run,{{stub-d*(.217f*radius),radius*.12f},
                        {mix(stub,j,.71f),radius*.308f},{j,radius*.283f},
                        {seam,radius*.213f},{ridge,radius*.196f},{mix(ridge,v,.63f),radius*.112f},
                        {v,radius*.073f},{foot,radius*.035f},{tip,radius*.004f}},21,.194f,bark,Layer::root);
                    for(float sign:{-1.f,1.f}) {
                        V3 joint=mix(ridge,v,run.range(.28f,.69f));
                        V3 turn=joint+side*sign*run.range(.164f,.36f)+d*size*.117f;
                        wood(bed,run,{{joint,radius*.109f},{turn,radius*.083f},
                            {mix(turn,foot,.42f)+side*sign*.17f,radius*.047f},
                            {foot+side*sign*.24f,radius*.019f},
                            {tip+side*sign*.19f,radius*.003f}},10,.135f,bark,Layer::root);
                    }
                }
                wood(bed,r,{{j,radius*.173f},{ridge,radius*(form==precinct?.146f:.19f)},
                    {mix(ridge,v,.43f)+Y*.013f,radius*.145f},{v,radius*.096f},
                    {foot,radius*.071f},{tip,radius*.027f}},13,.157f,bark,Layer::root);
                V3 across=cross(d,Y);
                if(i%3!=0) {
                    V3 vein=mix(ridge,v,.5f)+across*size*(i%2?.59f:-.54f);
                    wood(bed,r,{{ridge,radius*.094f},{mix(ridge,vein,.57f)+Y*.021f,radius*.073f},
                         {vein,radius*.048f},{vein+d*size*.15f-Y*size*.47f,radius*.019f}},
                         8,.13f,bark,Layer::root);
                }
                Rng gravel(seed+int((i+size)*986));
                if(form==fountain||form==precinct||form==lane||form==courtOil||resin()||exposed(form))
                    heave(bed,gravel,d,radius);
                if(exposed(form)) {
                    // Smaller laterals wind back between ribs before
                    // entering narrow seams. End each below the grade.
                    for(float sign:{-1.f,1.f}) {
                        V3 p=mix(ridge,v,gravel.range(.15f,.53f));
                        V3 tip=p+(d*gravel.range(.49f,.761f)+across*sign*.42f)*size;
                        tip.y=gravel.range(.021f,.063f)*size;
                        V3 k=mix(p,tip,.57f)-d*(size*.144f);
                        V3 exit=tip+d*size*.226f-Y*size*.167f;
                        wood(bed,gravel,{{p,radius*.107f},{mix(p,k,.64f)-Y*size*.051f,radius*.075f},
                            {k,radius*.067f},{mix(k,tip,.42f)+Y*size*.031f,radius*.057f},
                            {tip,radius*.044f},{exit,radius*.027f},
                            {exit+across*sign*size*.27f-Y*size*.54f,radius*.009f}},
                            9,.123f,bark,Layer::root);
                    }
                }
                for(int l=0;l<16;l++) {
                    float z=gravel.range(-.31f,.36f)*size;
                    float w=gravel.range(.038f,.21f)*size;
                    V3 spot=d*size*gravel.range(1.04f,1.75f)+across*z-Y*w*.33f;
                    geo::ellipsoid(bed,spot,{w,w*gravel.range(.57f,1.06f),w*.75f},SOIL,7,4,
                        shade(0x977245,gravel.range(.59f,1.11f)));
                }
                // Short basal shoots grow between the raised roots where
                // the watered soil is open and the canopy shelters them.
                if((form==garden||form==courtOil||form==workshop)&&gravel.chance(.763f)) {
                    V3 foot=d*radius*1.643f+across*radius*.67f;
                    for(int k=0;k<5;k++) {
                        V3 dir=normalize(d*.48f+Y*gravel.range(.7f,1.37f)+radial(k*golden)*.43f);
                        V3 end=foot+dir*gravel.range(.105f,.217f);
                        geo::tube(bed,{{foot-Y*.041f,.0037f},{foot,.003f},{end,.0013f}},BARK,5,0xbbab58);
                        for(int j=0;j<12;j++) {
                            V3 pos=mix(foot,end,.181f+.074f*j);
                            V3 leaf=normalize(radial(j*golden)+dir*(.19f+j*.068f));
                            blade(bed,gravel,pos,leaf,normalize(Y-d*.24f),gravel.range(.054f,.089f),
                                  shade(0xc7ef6d,gravel.range(.67f,1.f)),0xcaeb88);
                        }
                    }
                }
                continue;
            }
            wood(feet.back(),r,{{stub,radius*.21f},{mix(stub,j,.58f)+d*(radius*.059f),radius*.346f},
                {j,radius*.357f},{mix(j,v,.57f)+crook(size*.137f),radius*.238f},
                {v,radius*.114f},{foot,radius*.084f},{tip,radius*.049f}},12,.165f,bark,Layer::root);
        }
        fork=Y*h+lean;
        std::vector<Knot> knots{{-Y*.78f,radius*1.44f},{-Y*.11f,radius*1.39f},{Y*.121f,radius*1.25f}};
        V3 barkCord=crook(radius*.39f);
        V3 a=crook(radius*.163f);
        int n=form==lane?28:13;
        for(int i=1;i<=n;i++) {
            float t=i/float(n);
            V3 p=mix(Y*.121f,fork,t)+(barkCord+a*sinf(TAU*t)+crook(.006f))*(4*t*(1-t));
            float rr=radius*(1.16f-.58f*t+.041f*sinf(t*10)+.302f*t*t*t);
            if(form==lane) {
                // A curved, relatively thin waist below the pruning head.
                p+=radial(variant*golden+.6f)*(.105f*sinf(t*TAU)*sinf(PI*t));
                float seek=saturate((t-.61f)*2.58f);
                p+=radial(variant*golden+1.42f)*(.124f*seek*sinf(PI*seek));
                rr*=1.071f-.32f*t;
            }
            knots.push_back({p,rr});
        }
        if(living()) {
            knots.front().radius=radius*.686f;
            if(form==spur) {
                // The axial root follows the westward dip into the grip
                // below the flare. The stronger downhill roots emerge on
                // the lower shelf and disappear again at its edge.
                knots.front()={{-.139f,-.821f,.072f},radius*.112f};
                knots.insert(knots.begin()+1,{{-.093f,-.674f,.051f},radius*.337f});
                knots.insert(knots.begin()+2,{{-.018f,-.39f,.031f},radius*.676f});
            }
            cambium.add(knots);
            if(exposed(form)) {
                // Short epicormic burls spread unequal lobes across the
                // grain. The compression ridge below the fork spirals
                // toward the larger surviving leader.
                for(int k=0;k<6;k++) {
                    int j=3+(k*5+variant*3)%10;
                    V3 u=radial(k*golden+.61f*variant);
                    float size=knots[j].radius;
                    V3 p=knots[j].p,side=cross(u,Y);
                    float t=.79f+.12f*cosf(1.69f*k);
                    V3 q=p+(u*t+side*.086f)*size;
                    cambium.add({{p-Y*(size*.917f)+u*size*.58f,size*.249f},
                        {q-Y*size*.25f,size*.367f},{q,size*.31f},{q+Y*size*.56f-u*size*.18f,size*.153f}});
                    cambium.add({{q+side*size*.091f,size*.213f},
                        {q+side*size*.256f+Y*size*.116f,size*.223f}});
                }
            }
            bool blown=exposed(form)||form==fountain||form==precinct||form==lane||resin();
            int count=blown?1:2;
            for(int j=0;j<count;j++) {
                int i=j?4+r.index(3):8+r.index(4);
                if(form==lane) i+=4*variant;
                if(resin()) i=4+(variant*5+(s==pine?1:3))%9;
                if(form==slope) i=6+(variant%3);
                if(form==crest) i=7;
                if(form==spur) i=10;
                V3 dir=normalize(radial(r.range(0,TAU))+Y*r.range(.06f,.42f));
                if(form==spur) dir=normalize(V3{.89f,.084f,.67f});
                if(form==crest) dir=normalize(V3{.38f,.137f,1.f});
                float size=knots[i].radius;
                float length=size*r.range(1.31f,1.45f);
                float breadth=size*r.range(.254f,.438f);
                if(exposed(form)) {
                    length=size*1.46f;
                    breadth=size*.38f;
                }
                wound(knots[i].p,dir,length,breadth,blown);
                if(!j) { tree.cut=knots[i].p+dir*length;tree.cutDir=dir; }
            }
            return;
        }
        wood(m,r,knots,52,s==olive?.11f:.067f,bark,Layer::trunk,count);
        // Long twisting strands lie in the rough grain. Shorter scales
        // peel away over the cambium at the edges of the furrows.
        Rng ridges(seed+form*57+int(radius*3151));
        for(int j=0;j<15;j++) {
            std::vector<Knot> ridge;
            float a=j*TAU/15;
            for(int i=2;i<int(knots.size());i++) {
                float t=float(i)/knots.size();
                float alpha=a-1.02f*t+.043f*sinf(j+6.6f*t);
                V3 p=knots[i].p+radial(alpha)*knots[i].radius*(.901f+ridges.range(-.013f,.021f));
                float w=radius*ridges.range(.043f,.083f);
                if(i==2||i>=int(knots.size())-2) p-=radial(alpha)*radius*.29f;
                ridge.push_back({p,w});
            }
            wood(m,ridges,ridge,5,.15f,shade(bark,ridges.range(.46f,1.23f)));
        }
        if(s==olive||s==plane) for(int j=0;j<7;j++) {
            std::vector<Knot> cord;
            for(int i=2;i<int(knots.size())-1;i++) {
                float t=float(i)/(knots.size()-1);
                float a=TAU*j/7-t*1.14f+sinf(t*4+j)*.22f;
                V3 p=knots[i].p+radial(a)*knots[i].radius*(.62f+.27f*sinf(PI*t));
                cord.push_back({p,radius*(.129f+.028f*sinf(t*14+j))});
            }
            wood(m,r,cord,10,.14f,shade(bark,r.range(.75f,1.19f)));
        }
        for(int j=0;j<3;j++) {
            int i=5+2*j+r.index(5);
            V3 d=normalize(radial(2.58f*j+1.17f)+Y*r.range(.16f,.64f));
            float len=radius*r.range(1.52f,1.96f);
            scar(m,r,knots[i].p,d,len,radius*r.range(.23f,.47f),bark);
            if(!j) { tree.cut=knots[i].p+d*len; tree.cutDir=d; }
        }
    }
    // Grow from the branch elbow through three to seven irregular orders
    // of twig forks. Set spread from the growth habit and available light.
    void crown(V3 a,V3 end,float radius,float size,int fingers,float lift=0) {
        V3 d=normalize(end-a),u=side(d),v=cross(d,u);
        V3 elbow=mix(a,end,.50f)+crook(size*.21f)-Y*(size*.06f);
        if(s==plane||s==fig) elbow+=crook(size*.136f);
        if(s==plane) elbow=mix(mix(a,end,.48f),elbow,.46f)-Y*(size*.073f);
        spine(a,elbow,radius,radius*.73f,6,size*.05f);
        spine(elbow,end,radius*.79f,radius*.34f,5,size*.047f,{},elbow-a);
        if(living()&&r.chance(form==slope?.086f:.231f)&&radius>.08f) {
            V3 dir=normalize(u+Y*r.range(.02f,.49f)+crook(.36f));
            wound(elbow,dir,radius*.962f,radius*.32f,exposed(form));
        } else if(!living()&&r.chance(.57f)) {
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
        float h=small?r.range(.78f,1.48f):1.53f;
        heart(small?r.range(.216f,.285f):.372f,h,crook(small?.268f:.167f));
        int n=small?6:7;
        float turn=r.range(0,TAU);
        for(int i=0;i<n;i++) {
            float phi=turn+i*TAU/n+r.range(-.18f,.19f);
            float reach=r.range(1.13f,1.58f)*(small?.88f:1);
            float rise=r.range(.94f,1.87f)*(small?.87f:1);
            V3 end=radial(phi)*reach+Y*(rise+h);
            V3 start=fork;
            if(small) {
                end+=wind*(.31f+.087f*sinf(turn))+radial(turn)*.27f;
                start-=Y*r.range(.025f,.43f);
                V3 d=radial(phi);
                start+=d*(.09f+.043f*cosf(4.78f*i));
                V3 fold=start+d*.119f;
                cambium.add({{start-d*.061f-Y*.37f,.119f},
                             {fold-Y*.142f,.152f},{fold,.152f},{mix(start,end,.17f),.083f}});
            }
            crown(start,end,r.range(.106f,.178f),small?.92f:1,small?5:6,.46f);
        }
        for(int j=0;j<2;j++)
            crown(fork,radial(turn+j*2.77f)*.71f+Y*(small?3.32f:4.18f),
                  small?.113f:.137f,.97f,4,.68f);
    }
    void yard() {
        // In the taller homes the lower boughs were cut for fuel. The
        // heads rise into unbroken light above the second storey.
        float forkAt=r.range(2.94f,3.48f);
        heart(.236f,forkAt,{.041f,0,.077f});
        float turn=r.range(0,TAU);
        V3 u=radial(turn),v=cross(u,Y);
        V3 crotch=Y*3.96f+u*.211f-v*.251f,shoulder=Y*4.68f+u*.087f-v*.36f;
        V3 elbow=Y*5.26f+u*.422f-v*.27f,knee=Y*5.51f-u*.624f+v*.16f;
        V3 high=Y*6.417f+u*.317f+v*.21f;
        cambium.add({{fork,.194f},{mix(fork,crotch,.61f)+v*.131f,.188f},{crotch,.209f},
            {shoulder,.16f},{elbow,.149f},{mix(elbow,high,.421f)-v*.16f,.124f},{high,.115f}});
        cambium.add({{fork,.172f},{fork+Y*.531f-u*.1f,.14f},{Y*4.175f-u*.49f+v*.11f,.142f},
            {Y*4.79f-u*.627f+v*.36f,.119f},{knee,.123f},{Y*6.143f-u*.762f,.098f}});
        V3 joint=Y*5.68f+v*.563f+u*.115f;
        cambium.add({{shoulder,.109f},{Y*5.13f+v*.386f-u*.068f,.087f},
                       {joint,.097f},{Y*6.29f+v*.802f,.075f}});
        crown(crotch,u*.643f-v*.74f+Y*4.51f,.078f,.491f,4,.21f);
        crown(knee,-u*.711f-v*.68f+Y*5.61f,.079f,.519f,4,.51f);
        crown(shoulder,-v*.83f+Y*5.93f,.078f,.617f,5,.42f);
        crown(joint,v*.68f+Y*6.27f,.063f,.561f,4,.21f);
        // Primary and secondary leaders have different apical heights.
        // Preserve open sky between their outskirts.
        // Pollarded trees on the seafront carry shorter strong leaders
        // beneath a spreading table, or a second year's taller growth.
        bool table=variant==0||variant==2;
        for(int i=0;i<(table?19:15);i++) {
            float a=turn+golden*i;
            V3 d=radial(a);
            V3 start=dot(d,-u)>.495f?Y*6.143f-u*.762f:dot(d,v)>.52f?Y*6.29f+v*.802f:high;
            bool inside=i%4==0;
            float spread=inside?r.range(.56f,1.09f):r.range(1.51f,2.01f);
            float h=inside?r.range(8.56f,9.19f):r.range(7.18f,8.18f);
            h=table?7.38f+(h-7.4f)*.42f+.24f*dot(d,u):h+.46f*dot(d,u);
            float light=dot(d,v);
            h+=light*(variant==3?.564f:.257f)+.231f*cosf(i*3.751f);
            spread*=1+.14f*light-.096f*sinf(i*2.71f);
            // Some courts keep two pollards low, others allow a single
            // leader to dominate the narrow space next to a parapet.
            float sweep=dot(d,radial(turn+variant*1.91f));
            if(variant==1) h+=1.82f*std::max(0.f,sweep)-.274f;
            if(variant==0) h=7.09f+(h-7.27f)*.65f+.53f*sweep;
            if(variant==2) h=7.78f+.69f*sweep+.74f*sinf(i*2.63f);
            if(variant==3) h=8.92f+1.36f*sweep-.88f*light;
            spread*=table?1.128f:.93f;
            float mass=r.range(.77f,1.02f)*(.97f+.157f*sweep);
            crown(start,d*spread+Y*std::max(6.73f,h),.084f,mass,6,.21f);
        }
    }
    void bySteps() {
        // A light-seeking leader in the thin cut between masonry and
        // steps. High pruning keeps the gallery of leaves above the eaves.
        constexpr float heads[]{4.92f,5.83f,5.69f,6.28f};
        constexpr float lean[]{.262f,.187f,.389f,.286f};
        V3 angle=radial(variant*golden+1.42f);
        heart(.238f-.009f*variant,heads[variant],angle*lean[variant]);
        float phi=r.range(0,TAU);
        V3 u=radial(phi),v=cross(u,Y);
        V3 offset=angle*(variant==1?.388f:variant==2?.242f:.478f);
        V3 seat=fork;
        fork+=offset+Y*(variant==2?.862f:.442f);
        cambium.add({{seat-Y*.22f,.115f},{seat,.143f},{mix(seat,fork,.42f)+v*.08f,.152f},{fork,.137f}});
        V3 elbow=fork+u*.684f+Y*.433f,high=elbow+Y*1.41f+v*.516f;
        V3 back=fork-u*.763f-v*.493f+Y*(1.17f+.22f*variant);
        V3 low=fork-Y*(.54f+.27f*variant);
        V3 e=fork+v*.812f-u*.096f+Y*.836f;
        cambium.add({{fork,.148f},{elbow,.143f},{elbow+Y*.524f+v*.441f,.121f},{high,.111f}});
        cambium.add({{fork-Y*.22f,.135f},{mix(fork,back,.51f)-u*.224f,.106f},{back,.099f}});
        cambium.add({{low,.088f},{fork+v*.19f,.105f},{mix(fork,e,.61f)+v*.17f,.087f},{e,.082f}});
        bool open=variant==0||variant==2;
        // The third, lower leader sheds smaller branches over the path.
        crown(e,e+v*.76f+Y*.52f,.086f,.795f,5,.25f);
        crown(elbow,elbow+u*.96f+Y*.47f,.082f,.856f,5,.23f);
        for(int i=0;i<(open?21:16);i++) {
            V3 d=radial(phi+i*golden+r.range(-.097f,.145f));
            float reach=i%4?r.range(1.85f,2.37f):r.range(.51f,1.27f);
            float h=i%4?r.range(1.53f,2.16f):r.range(2.51f,3.13f);
            h=fork.y+h*(open?.689f:variant==1?1.38f:.96f)+.571f*dot(d,u);
            if(open) h-=.484f*dot(d,v)+.143f;
            if(variant==3) h+=1.77f*std::max(0.f,dot(d,-v));
            if(variant==1) h+=.94f*dot(d,v);
            reach*=.97f+.148f*dot(d,v)+.063f*cosf(i*2.49f);
            V3 start=dot(d,v)>.685f?e:dot(d,u)>.061f?high:back;
            crown(start,d*reach+Y*h,.086f,r.range(.86f,1.079f),6,open?.136f:.36f);
        }
    }
    void sacred() {
        heart(.416f,1.92f,{-.18f,0,.127f});
        // The valued crop is kept on several long leaders. The two high
        // north branches grow over the open flags at the eastern end.
        V3 waist{-.43f,3.32f,-.34f},turn{.06f,4.01f,-.92f},joint{.13f,5.27f,-1.43f};
        seam(m,{{fork-Y*.34f,.211f},{fork,.237f},{{-.36f,2.38f,-.17f},.206f},
          {{-.29f,2.88f,-.26f},.171f},{waist,.209f},{turn,.152f},
          {{.041f,4.48f,-1.36f},.135f},{joint,.127f}},bark);
        V3 heel{-.13f,1.11f,.081f},knee{-.877f,2.01f,.11f};
        cambium.add({{heel,.219f},{{-.355f,1.58f,.189f},.187f},{{-.71f,1.71f,.096f},.21f},
                       {knee,.166f},{{-1.066f,2.36f,.115f},.147f}});
        crown(knee,{-1.64f,3.27f,.357f},.142f,.986f,6,.22f);
        crown({-.36f,2.38f,-.17f},{-.88f,4.32f,1.18f},.148f,.92f,6,.22f);
        crown({-.29f,2.88f,-.26f},{.78f,4.21f,1.21f},.157f,.92f,6,.22f);
        crown(fork-Y*.289f,{1.46f,3.2f,.24f},.163f,.96f,6,.22f);
        crown(waist,{-.95f,5.31f,.24f},.146f,.99f,6,.42f);
        crown(turn,{.89f,5.91f,.33f},.095f,.91f,6,.31f);
        crown(joint,{1.23f,6.13f,-1.84f},.098f,.89f,5,.21f);
        crown(joint,{-.32f,6.25f,-1.57f},.089f,.82f,4,.24f);
        crown(fork,{.42f,2.64f,-1.63f},.161f,.94f,6,.15f);
        crown({-.36f,2.38f,-.17f},{1.39f,3.14f,-1.42f},.112f,.96f,5,.087f);
        V3 hook{1.08f,6.17f,-2.25f};
        spine({1.23f,6.13f,-1.84f},hook,.049f,.019f,6,.023f);
        bud(hook,{.49f,-.34f,-.88f},.83f);
        bud(hook,{-.67f,.19f,-.58f},.78f);
    }
    void terrace() {
        heart(.393f,1.55f,{.153f,0,.39f});
        for(V3 end:std::array<V3,6>{{{-1.45f,3.31f,.43f},{-.97f,4.31f,1.12f},
                    {-.68f,3.63f,-1.45f},{.84f,2.51f,-.92f},
                    {-.13f,4.61f,-.41f},{.86f,4.72f,.42f}}})
            crown(fork,end,.159f,.95f,6,.39f);
        V3 knee{1.53f,2.91f,1.22f},elbow{1.726f,4.29f,1.452f};
        spine(fork,knee,.234f,.169f,9,.077f,{.145f,-.114f,.061f});
        wound(knee,normalize(X+Y*.73f),.216f,.077f,true);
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
        for(V3 eye:{V3{.29f,-.42f,.17f},V3{.46f,-.52f,.21f},V3{.41f,-.19f,-.31f}}) {
            V3 shoot=near+eye*.63f;
            spine(near,shoot,.011f,.006f,4,.009f);
            bud(shoot,eye,.924f);
        }
        for(V3 d:{V3{.12f,-.09f,.31f},V3{.26f,.07f,.04f},V3{-.09f,.23f,.25f}}) {
            spine(last,last+d,.027f,.012f,7,.013f);
            bud(last+d,d,.83f);
            bud(last+d,d+Y*.16f,.66f);
        }
    }
    void shoulder() {
        // This exposed stock leans into the uphill rock. The long east
        // arm has lost a lower branch and still bears on last year's wood.
        heart(.372f,1.67f,{-.167f,0,-.14f});
        for(V3 p:std::array<V3,6>{{{-.81f,3.82f,1.27f},{-1.28f,3.26f,-.37f},
            {-.53f,4.53f,-1.12f},{.61f,3.06f,-1.23f},{-.83f,4.62f,.41f},{.12f,4.77f,.89f}}})
            crown(fork,p,.152f,.84f,5,.35f);
        V3 crook{1.16f,3.46f,.135f},knee{1.715f,4.865f,-.032f};
        seam(m,{{fork,.268f},{{.22f,2.53f,-.136f},.253f},{{.97f,3.01f,-.014f},.214f},
                {crook,.192f},{{1.24f,3.91f,.133f},.185f},{{1.39f,4.17f,.12f},.161f},
                {{1.51f,4.56f,.011f},.193f},{knee,.148f}},bark);
        wound(crook,normalize(X-Z*.4f),.246f,.072f,true);
        crown(crook,{1.14f,4.66f,-.71f},.117f,.73f,4,.43f);
        crown(knee,{1.01f,5.23f,.24f},.108f,.68f,4,.29f);
        // New shoots climb from the old elbow then bend under their crop.
        V3 elbow{2.571f,5.36f,.14f},a{2.97f,5.468f,-.032f},b{3.239f,5.531f,.039f};
        // A second surface net resolves the much thinner branchlets,
        // keeping every axil continuous right out to the bearing shoots.
        Cambium arm;
        arm.add({{{1.578f,4.667f,-.009f},.107f},{knee,.151f},{{1.861f,4.992f,-.111f},.143f},
                {{1.994f,5.082f,-.11f},.132f},{{2.136f,5.154f,-.098f},.116f},
                {{2.34f,5.285f,.058f},.121f},{{2.49f,5.342f,.129f},.136f},
                {elbow,.135f},{{2.647f,5.369f,.11f},.109f},{{2.881f,5.413f,.031f},.094f},
                {a,.089f},{{3.088f,5.54f,-.032f},.056f},{b,.044f}});
        wound(elbow,normalize(-Z+Y*.32f),.15f,.039f,true);
        auto twig=[&](V3 p,V3 u,V3 v,float radius,V3 tip,float scale) {
            // The incoming tangent runs through the upper saddle into
            // thinner fruit wood. Swell below each secondary shoot.
            std::vector<Knot> rod;
            V3 mid=normalize(v-p);
            for(int j=0;j<=12;j++) {
                bool lower=j<=6;
                V3 a=lower?p:u,b=lower?u:v;
                float t=j/6.f-(lower?0:1);
                V3 in=lower?normalize(u-p+Y*.087f):mid;
                V3 out=lower?mid:normalize(v-u+tip*.115f);
                V3 q=mix(a,b,t*t*(3-2*t))+(in*(1-t)-out*t)*(length(b-a)*t*(1-t));
                float girth=lower?radius*(1-.31f*t+.064f*t*t):mix(radius*.754f,.009f,t);
                rod.push_back({q,girth*(1+.079f*sinf(1.35f*j))});
            }
            arm.add(std::move(rod));
            bud(u,normalize(u-p)+Y*.33f,scale*.73f);
            bud(v,tip,scale);
        };
        twig(knee,{2.08f,5.309f,-.49f},{2.185f,5.584f,-.51f},.047f,Y+X*.44f,.71f);
        twig(elbow,{2.52f,5.58f,.23f},{2.77f,5.69f,.45f},.055f,X+Y*.08f,.78f);
        twig(a,{2.98f,5.61f,-.18f},{3.11f,5.77f,-.253f},.052f,X-Y*.11f,.69f);
        twig(a,{3.11f,5.48f,.249f},{3.26f,5.40f,.33f},.037f,X+Z*.66f,.64f);
        twig(b,{3.41f,5.482f,.063f},{3.59f,5.349f,.06f},.038f,X-Y*.72f,.73f);
        twig(b,{3.43f,5.443f,-.17f},{3.58f,5.39f,-.25f},.026f,Z*.24f-Y*.66f+X,.67f);
        twig(b,{3.33f,5.63f,-.09f},{3.55f,5.76f,.11f},.033f,X,.71f);
        twig(elbow,{2.5f,5.532f,-.16f},{2.402f,5.687f,-.245f},.037f,-X+Y*.37f,.74f);
        twig(a,{3.01f,5.479f,.1f},{2.96f,5.394f,.38f},.027f,X+Y*.11f,.67f);
        twig({3.41f,5.482f,.063f},{3.62f,5.371f,.14f},{3.71f,5.318f,.21f},.017f,Y*-.73f-Z,.53f);
        twig({3.43f,5.443f,-.17f},{3.553f,5.469f,-.22f},{3.641f,5.458f,-.332f},.016f,-Z,.56f);
        for(auto& k:arm.rods.front()) k.radius*=1+.18f*saturate((k.radius-.044f)*12);
        arm.grow(m,bark,.0051f,1.26f,true,true);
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
        // The old bough has been trained northwest above the line.
        // Younger leaders spread in the sun, high over the clear opening.
        V3 shoulder{-2.22f,4.96f,.58f},joint{-3.45f,5.52f,.93f},tip{-4.67f,5.67f,1.11f};
        seam(m,{{bend,.085f},{{-1.54f,3.87f,.19f},.073f},
            {{-1.82f,4.56f,.31f},.063f},{shoulder,.067f},
            {{-2.79f,5.31f,.68f},.056f},{joint,.049f},{{-4.09f,5.51f,1.08f},.039f},
            {tip,.024f}},bark,37);
        for(int i=0;i<9;i++) {
            V3 base=i<3?shoulder:i<6?joint:tip;
            V3 d=normalize(radial(golden*i+.51f)+Y*r.range(.22f,.66f));
            V3 end=base+d*(i<6?.451f:.302f);
            spine(base,end,.029f,.016f,5,.018f);
            for(int j=0;j<4;j++) {
                V3 e=normalize(radial(j*golden)+d*.59f+Y*r.range(.02f,.66f));
                V3 shoot=end+e*.139f;
                spine(end,shoot,.011f,.006f,3,.011f);
                bud(shoot,e,.62f);
            }
        }
        // Short fruiting laterals under the eave and before the post.
        for(int i=0;i<9;i++) {
            V3 d=normalize(radial(i*golden)*.7f+V3{-.27f,-.21f,-.31f});
            V3 start{-1.87f,3.34f,-.52f};
            V3 end=start+d*.23f;
            spine(start,end,.016f,.009f,4,.012f);
            bud(end,d,.62f);
        }
        V3 heel{-2.86f,5.18f,1.22f},hook{-3.127f,5.003f,1.68f};
        seam(m,{{shoulder,.044f},{{-2.43f,5.15f,.95f},.038f},
            {heel,.029f},{{-3.12f,5.065f,1.45f},.021f},{hook,.014f}},bark,23);
        for(int i=0;i<13;i++) {
            V3 d=normalize(radial(i*golden)+Y*.44f);
            V3 start=i<7?hook:heel;
            V3 end=start+d*.11f;
            spine(start,end,.011f,.005f,4,.008f);
            bud(end,d,.552f);
        }
        // The fork divides round the wash post. A lower tassel hangs
        // towards the eaves, clear of the line. An upper fan catches
        // the light across the width of the stair, with spaces between.
        V3 tassel{-2.484f,4.085f,-.067f},lip{-2.666f,4.21f,.087f};
        seam(m,{{{-1.98f,4.53f,-.24f},.056f},{{-2.227f,4.34f,.11f},.039f},
            {tassel,.031f},{lip,.017f}},bark,29);
        V3 sweep{-3.73f,5.449f,.04f},west{-4.887f,5.57f,-.771f};
        seam(m,{{joint,.043f},{{-3.829f,5.44f,.403f},.035f},{sweep,.031f},
            {{-4.297f,5.59f,-.657f},.026f},{west,.013f}},bark,28);
        V3 drop{-3.301f,4.972f,1.963f};
        spine(hook,drop,.018f,.012f,5,.014f,Y*.054f);
        for(int i=0;i<30;i++) {
            int j=i%5;
            V3 start=j==0?tassel:j==1?lip:j==2?drop:j==3?sweep:west;
            V3 d=normalize(radial(golden*i)+Y*r.range(-.46f,.385f));
            V3 end=start+d*(j<3?.139f:.316f);
            spine(start,end,.013f,.007f,5,.016f);
            bud(end,d+Y*(j<3?-.14f:.13f),j<3?.527f:.754f);
        }
        // Fruit on the sunward side. Two long leaders over the inner
        // face of the parapet cast broken shade across the first flight.
        // Open the lip to the sea breeze and keep the heel behind the
        // wash post. Young wood trails down from the uppermost hoop.
        V3 crook{-1.104f,4.25f,-.79f},turn{-.777f,5.58f,-1.418f};
        V3 end{.373f,6.091f,-1.763f},east{.966f,4.874f,-1.21f};
        V3 heel2{-2.166f,4.781f,-1.25f},west2{-2.978f,5.54f,-1.353f};
        cambium.add({{bend,.088f},{crook,.081f},{turn,.073f},
            {{-.272f,5.68f,-1.625f},.054f},{end,.034f}});
        cambium.add({{crook,.074f},{heel2,.059f},{west2,.031f}});
        cambium.add({{{.32f,3.64f,-.45f},.066f},{{.532f,4.33f,-1.163f},.049f},{east,.029f}});
        for(auto [base,tip]:std::array<std::pair<V3,V3>,11>{
             {{crook,{-1.516f,4.371f,-1.762f}},{turn,{-1.19f,5.977f,-1.79f}},
              {turn,{-1.582f,5.723f,-.744f}},{end,{.374f,6.768f,-1.777f}},
              {end,{.874f,6.233f,-1.164f}},{east,{1.157f,5.307f,-.574f}},
              {east,{.674f,4.59f,-1.557f}},{west2,{-3.26f,5.306f,-1.351f}},
              {heel2,{-2.193f,4.268f,-1.538f}},{heel2,{-2.41f,4.54f,-.628f}},
              {turn,{-.473f,5.016f,-.251f}}}}) {
            spine(base,tip,.029f,.015f,5,.033f,this->crook(.068f));
            for(int j=0;j<6;j++) {
                V3 direction=normalize(radial(j*golden+tip.x)*.71f+Y*r.range(-.46f,.87f));
                V3 tip2=tip+direction*r.range(.13f,.31f);
                spine(tip,tip2,.014f,.008f,4,.017f);
                bud(tip2,direction,.895f);
            }
        }
        // Sunward overhang over the open stair landing, past the wash
        // line. Turn up at the end and put the crop on alternate sides
        // so that light falls between the groups of laden shoots.
        V3 sprout{-.19f,5.267f,1.354f},a{-.45f,5.571f,2.337f};
        V3 b{-.295f,5.69f,3.527f},c{-.771f,5.41f,4.655f},d{-.924f,5.747f,5.765f};
        cambium.add({{{.29f,4,.41f},.081f},{{-.074f,4.62f,1.16f},.074f},
                      {sprout,.073f},{a,.063f},{b,.053f},{c,.041f},{d,.023f}});
        for(auto [start,tip]:std::array<std::pair<V3,V3>,10>{{
            {sprout,{.564f,5.476f,1.84f}},{a,{.167f,5.373f,2.882f}},
            {a,{-1.284f,5.477f,2.731f}},{b,{.547f,5.758f,3.829f}},
            {b,{-1.177f,5.736f,3.529f}},{c,{-.095f,5.18f,4.437f}},
            {c,{-1.694f,5.32f,4.375f}},{c,{-.755f,5.117f,4.829f}},
            {d,{-.38f,5.486f,5.668f}},{d,{-1.684f,5.351f,5.721f}}}}) {
            spine(start,tip,.028f,.013f,6,.016f,Y*.081f);
            for(int i=0;i<6;i++) {
                V3 ray=normalize(radial(golden*i+tip.z)+Y*r.range(-.32f,.74f));
                V3 shoot=tip+ray*.218f;
                spine(tip,shoot,.014f,.007f,4,.01f);
                bud(shoot,ray,.717f);
            }
        }
        // Two unpruned shoots rise behind the wash post, leaving the
        // oldest, laden arms to hang low above the stair.
        for(auto [seat,head]:std::array<std::pair<V3,V3>,2>{{
              {turn,{-1.317f,6.591f,-1.173f}},{sprout,{-.639f,6.316f,1.161f}}}}) {
            V3 mid=mix(seat,head,.49f)+V3{.073f,.044f,-.106f};
            spine(seat,mid,.041f,.029f,6,.047f);
            spine(mid,head,.032f,.018f,6,.069f);
            for(int i=0;i<7;i++) {
                V3 from=i%2?mid:head;
                V3 d=normalize(radial(i*golden+seat.z)+Y*r.range(-.19f,.58f));
                V3 tip=from+d*r.range(.196f,.429f);
                spine(from,tip,.021f,.01f,4,.026f);
                bud(tip,d+Y*.19f,.815f);
            }
        }
    }
    void compact() {
        heart(.174f,r.range(.91f,1.26f),{.114f,0,.127f});
        V3 a=fork-X*.49f+Y*.441f;
        cambium.add({{fork,.123f},{mix(fork,a,.5f)-Y*.111f,.119f},{a,.101f}});
        float turn=r.range(0,TAU);
        for(int i=0;i<12;i++) {
            V3 d=radial(turn+i*golden);
            float reach=i%4?r.range(.68f,.87f):.36f;
            V3 end=d*reach+Y*(2.68f+dot(d,Z)*.54f+r.range(-.367f,.647f));
            V3 base=dot(d,-X)>.51f?a:fork-Y*r.range(.01f,.237f);
            crown(base,end,.079f,.67f,4,.146f);
        }
    }
    void tall(bool narrow) {
        float h=forms[form].height;
        float radius=narrow?.197f:.263f;
        heart(radius,r.range(1.12f,1.56f),radial(r.range(0,TAU))*.12f);
        V3 lean=radial(r.range(0,TAU))*r.range(.16f,.41f);
        V3 sway=radial(r.range(0,TAU))*.079f;
        std::vector<Knot> leader{{fork,radius*.841f}};
        float phi=r.range(0,TAU);
        float y=fork.y;
        int i=0;
        std::vector<Socket> second;
        Rng fans(seed+variant*533+727);
        // Successive years leave short and long intervals along the stem.
        // Split the laterals above the elbow to produce rising, layered fans.
        while(y<h-1.28f) {
            y+=r.range(.089f,.229f)*(narrow?1.17f:1.31f);
            float t=(y-fork.y)/(h-1.12f-fork.y);
            V3 start=fork+Y*(y-fork.y)+lean*(t*t)+sway*sinf(t*8.27f);
            float rr=radius*(.91f-.784f*t);
            leader.push_back({start,rr});
            phi+=golden+r.range(-.39f,.52f);
            V3 d=radial(phi),side=cross(Y,d);
            float taper=powf(std::max(.037f,1-t),narrow?.47f:.62f);
            float span=(narrow?.918f:1.34f)*taper*(1+.22f*sinf(t*6.1f+variant*.81f));
            float spread=span*r.range(.76f,1.13f);
            float rise=(narrow?1.21f:.91f)*(1.19f-.44f*t)*r.range(.64f,1.16f);
            V3 bend=side*r.range(-.142f,.145f);
            V3 knee=start+d*spread*.59f+Y*(rise*.259f)+bend*.43f;
            V3 elbow=start+d*spread*.89f+Y*(rise*.626f)+bend;
            V3 tip=start+d*spread+Y*rise+bend*.74f;
            float girth=std::min(rr*.57f,(narrow?.068f:.084f)*(1-.54f*t));
            std::vector<Knot> stem{{start,girth},{mix(start,knee,.57f)-Y*.032f,girth*.879f},
                {knee,girth*.804f},{mix(knee,elbow,.53f)+d*.024f,girth*.68f},{elbow,girth*.562f}};
            if(girth>.053f) cambium.add(stem);
            else wood(m,r,stem,11,.095f,bark);
            spine(elbow,tip,girth*.59f,.011f,4,.016f,d*.039f,elbow-knee);
            float size=(narrow?1.06f:1.174f)*(.98f-.34f*t*t);
            bud(tip,d*.15f+Y,size);
            for(float sign:{-1.f,1.f}) {
                V3 from=sign>0?knee:elbow;
                V3 dir=normalize(d*r.range(.18f,.661f)+side*sign*.741f+Y*r.range(.91f,1.86f));
                V3 end=from+dir*(.44f-.177f*t)+d*.065f;
                spine(from,end,std::max(.014f,girth*.47f),.009f,5,.013f,side*(sign*.051f));
                bud(end,dir*.786f+Y*.523f,size*r.range(.79f,1.046f));
            }
            if(i%3==1&&t<.77f) bud(knee,d*.47f+Y,size*.93f);
            if(narrow) {
                // Dark inner fans rise into the gaps between the longer
                // outer sprays. Alternate sides of the stem each year.
                V3 joint=stem[1].p;
                float hand=i%2?1.f:-1.f;
                V3 axis=normalize(Y+side*hand*fans.range(.49f,.81f)+d*.36f);
                V3 shoot=joint+axis*size*.349f;
                wood(m,fans,{{joint,girth*.574f},{mix(joint,shoot,.54f)-Y*.043f,girth*.36f},
                    {shoot,.0091f}},8,.114f,bark);
                second.push_back({shoot,normalize(axis+Y*.56f),size*fans.range(.773f,1.06f)});
                if(t<.36f||i%2==0) second.push_back({knee,normalize(Y+side*.354f*hand),size*.951f});
                if(t>.47f) {
                    V3 base=stem[3].p;
                    V3 up=normalize(Y+side*hand*.37f-d*.28f);
                    V3 a=base+up*.218f,b=a+up*(.278f-.12f*t)+d*.036f;
                    wood(m,fans,{{base,.021f},{a,.015f},{b,.008f}},9,.084f,bark);
                    second.push_back({a,normalize(Y+d*.25f-side*hand*.32f),size*.84f});
                    second.push_back({b,normalize(Y-d*.13f),size*.98f});
                }
            }
            ++i;
        }
        cambium.add(leader);
        if(narrow) {
            V3 last=leader.back().p;
            std::vector<Knot> flag{{last-Y*.052f,.018f},{last,.024f}};
            for(int k=0;k<6;k++) {
                V3 face=radial(phi+k*golden);
                V3 end=last+(Y+face*.093f)*(.121f+.036f*cosf(phi+k));
                float u=k/6.f;
                leader.push_back({end,.023f-.019f*u});
                flag.push_back(leader.back());
                second.push_back({end,normalize(Y+face*(.382f-.227f*u)),.91f-.531f*u});
                V3 side=cross(face,Y);
                for(float sign:{-1.f,1.f}) {
                    V3 d=normalize(Y+side*sign*.26f-face*.39f);
                    V3 height=end+d*(.143f-.058f*u);
                    wood(m,fans,{{end,.012f},{height,.0051f}},7,.069f,bark);
                    second.push_back({height,d,.795f-.363f*u});
                }
                last=end;
            }
            wood(m,fans,flag,11,.117f,bark);
            tree.buds.insert(tree.buds.end(),second.begin(),second.end());
        }
        bud(leader.back().p,normalize(Y+lean*.319f),narrow?.651f:1.208f);
    }
    void stonePine() {
        constexpr float levels[]{3.48f,4.51f,3.85f,4.97f};
        float h=levels[variant];
        V3 lean=radial(r.range(0,TAU))*r.range(.28f,.82f);
        heart(r.range(.331f,.423f),h,lean);
        float turn=r.range(0,TAU);
        V3 windward=radial(turn+.285f);
        V3 axis=fork+Y*1.14f+windward*.264f;
        V3 shoulder=axis+Y*1.28f-windward*.387f;
        cambium.add({{fork,.258f},{mix(fork,axis,.46f)+wind*.139f,.24f},{axis,.228f},
                {mix(axis,shoulder,.62f)+windward*.163f,.201f},{shoulder,.164f}});
        // A few surviving whorls lift pads of needles on separate long
        // stems. The lee side extends farther beyond the central leader.
        for(int i=0;i<8;i++) {
            float phi=turn+i*golden+r.range(-.182f,.286f);
            V3 d=radial(phi),across=cross(Y,d);
            float span=r.range(2.48f,3.78f)+.41f*dot(d,wind);
            float drop=r.range(.18f,.92f);
            V3 from=i<2?fork-(Y+lean/h)*drop:i<4?fork:i<7?axis:shoulder;
            V3 end=d*span+Y*(8.62f-.38f*(span-2)+r.range(-.42f,.393f))+lean*.62f;
            V3 knee=mix(from,end,.447f)+across*r.range(-.52f,.43f)+Y*r.range(-.28f,.33f);
            V3 off=across*r.range(-.31f,.27f);
            float rr=r.range(.133f,.192f);
            spine(from,knee,rr,rr*.765f,8,.033f,off-d*.212f);
            V3 leader=mix(knee,end,.56f)+d*.241f+off;
            spine(knee,leader,rr*.781f,.107f,7,.034f,d*.091f+Y*.135f);
            crown(leader,end,.103f,1.163f,6,.724f);
            float sign=i%2?-1.f:1.f;
            V3 secondary=mix(knee,end,.812f)+across*(sign*r.range(.69f,1.21f))-Y*.394f;
            crown(knee,secondary,.088f,1.017f,4,.691f);
        }
        for(int j=0;j<3;j++)
            crown(shoulder,radial(turn+j*golden)*r.range(.94f,1.78f)+Y*r.range(8.4f,9.13f),
                  .118f,1.115f,5,.579f);
    }
    void canopy() {
        heart(.472f,2.48f,crook(.26f));
        int n=8;
        float turn=r.range(0,TAU);
        for(int i=0;i<n;i++) {
            float phi=turn+i*TAU/n+r.range(-.19f,.21f);
            float span=r.range(2.79f,3.22f);
            V3 d=radial(phi),knee=fork+d*r.range(.79f,1.62f)+Y*r.range(1.52f,2.37f);
            float y=r.range(5.37f,7.62f);
            V3 takeoff=fork-Y*(.183f+.177f*cosf(2.29f*i));
            if(i==2||i==6) takeoff={-.59f,3.61f,.27f};
            if(i==5) takeoff={-.42f,4.44f,.04f};
            bool low=i==1||i==4||i==7;
            if(low) {
                takeoff-=Y*(.149f+.031f*i);
                y-=.916f;
                span+=.322f;
            }
            V3 end=d*span+Y*(y+r.range(-.53f,.41f));
            knee=mix(mix(takeoff,end,.39f),knee,.25f)+radial(phi+.98f)*.19f;
            float girth=(low?.176f:.141f)*(1+.146f*cosf(i*4.16f));
            spine(takeoff,knee,girth,girth*.774f,8,.046f,-Y*.11f+
                  radial(phi+PI*.5f)*(.277f*cosf(i*6.67f)));
            // The tension side carries a swollen band up one side of
            // the parent. Smaller channels overgrow it at the fork.
            V3 side=cross(d,Y);
            for(float hand:{-1.f,1.f}) {
                float k=girth*(hand>0?.59f:.43f);
                V3 a=takeoff+d*girth*.28f-Y*.331f;
                V3 b=takeoff+d*(girth*1.11f)+side*(girth*hand*.77f);
                V3 end=mix(takeoff,knee,.424f);
                V3 c=mix(b,end,.672f)+side*(hand*girth*.238f);
                cambium.add({{a,k*.54f},{mix(a,b,.55f)+side*(hand*.031f),k*.891f},
                    {b,k},{c,k*.742f},{end,k*.351f}});
            }
            crown(knee,end,girth*.792f,1.32f,5,.56f);
            if(low) crown(knee,mix(knee,end,.63f)+radial(phi+1.49f)*.616f-Y*.327f,
                           .081f,.879f,4,.217f);
        }
        V3 elbow{-.59f,3.61f,.27f},head{.38f,5.68f,-.33f};
        seam(m,{{fork-Y*.55f,.246f},{fork,.32f},{{-.37f,2.93f,.12f},.244f},{elbow,.235f},
                {{-.42f,4.44f,.04f},.18f},{head,.141f}},bark);
        crown(elbow,{-1.63f,6.81f,-.31f},.166f,1.44f,6,.67f);
        crown(head,{.38f,8.29f,.52f},.128f,1.44f,7,.61f);
        crown(head,{1.39f,7.73f,-1.63f},.131f,1.44f,6,.43f);
    }
    Stock grow(Scene& scene) {
        if(form==crest||form==spur) surveySeat(scene);
        switch(form) {
        case crop: case slope: openBowl(form==slope);break;
        case precinct: sacred();break;
        case workshop: potter();break;
        case crest: terrace();break;
        case spur: shoulder();break;
        case garden: compact();break;
        case spire: case plume: tall(form==spire);break;
        case umbrella: stonePine();break;
        case fountain: canopy();break;
        case courtOil: yard();break;
        case lane: bySteps();break;
        default: break;
        }
        cambium.grow(m,bark,form==umbrella?.026f:s==cypress?.019f:form==fountain?.022f:form==courtOil||form==lane?.024f:
                    form==crest?.0137f:form==slope?.016f:form==spur?.0137f:.015f,
                    s==plane?.857f:resin()?.942f:form==precinct?1.22f:exposed(form)?1.25f:1.24f,
                    exposed(form)||form==precinct||resin(),exposed(form));
        for(size_t i=0;i<feet.size();i++) tree.roots[i].id=scene.addMesh("vegetation.root",std::move(feet[i]));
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
    std::vector<Sprig> drySprays;
    std::array<std::vector<Stock>,nForms> bases;
    std::array<int,nForms> totals{};
    std::vector<Plot> trees;
    std::array<int,nForms> study{};
    std::array<V3,nForms> details{},eyes{};
    V3 cushion{},cushionEye{};
    std::array<V3,nForms> cuts{},cutDirs{};
    std::array<V3,nForms> pivots{},tips{};
    std::array<int,nForms> sprigCounts{};
    explicit Grove(World& w):w(w) { study.fill(-1); }
    // Reusable foliage meshes close to their individual attachment points.
    void nursery() {
        constexpr int batch[]={31,18,19,14,13};
        for(int k=0;k<=nSpecies;k++) {
            bool dry=k==nSpecies;
            Species s=dry?olive:Species(k);
            size_t tris=w.s.tris.size();
            for(int i=0;i<(dry?19:batch[k]);i++) {
                Rng rng(seed+k*47719+i);
                Mesh m;
                Sprig bud{};
                if(s==olive) bud.detail=oliveSpray(m,rng,bud.cushion,bud.visor,dry);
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
                // The BLAS stores nearby leaves together. During the
                // fit tests discard a group only when even its outer
                // bound cannot change the current limiting clearance.
                if(s==olive||s==fig||s==cypress) for(size_t j=bud.start;j<bud.finish;j+=56) {
                    auto stop=std::min(j+56,bud.finish);
                    V3 lo{100},hi{-100};
                    for(size_t i=j;i<stop;i++) {
                        const auto& t=w.s.tris[i];
                        for(auto p:{t.a,t.a+t.e1,t.a+t.e2}) {
                            lo=minv(lo,p);
                            hi=maxv(hi,p);
                        }
                    }
                    bud.groups.push_back({(hi+lo)*.5f,length(hi-lo)*.5f+.0003f,stop});
                }
                (dry?drySprays:sprigs[k]).push_back(std::move(bud));
            }
            if(survey) std::fprintf(stderr,"annual growth species=%d triangles=%zu\n",k,w.s.tris.size()-tris);
        }
        for(int i=0;i<nForms;i++) {
            constexpr int stems[]={6,6,1,1,1,4,3,4,4,2,4,4,1};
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
        float range=s==olive?.191f:s==pine?.182f:s==cypress?.079f:s==fig?.189f:.253f;
        float radius=s==olive?.010f:s==pine?.045f:s==cypress?.014f:s==fig?.013f:.017f;
        V3 best{};
        float score=1e6f;
        bool dry=exposed(form);
        if(dry) {range=form==spur?.132f:.107f;radius=.016f;}
        for(int i=0;i<(exposed(form)||s==pine||s==cypress?95:41);i++) {
            float a=i*golden+1.23f;
            V3 d=normalize(radial(a)+Y*(.71f*sinf(a*2.3f)-.29f));
            float cost=.053f*(1-dot(d,Z))+.035f*(1-dot(d,X));
            if(s==pine||s==cypress) cost+=.13f*fabsf(d.y+.24f);
            if(form==spur||form==slope) cost+=.177f*fabsf(d.y);
            if(cost>=score) continue;
            for(auto& q:shoots) {
                Affine rest=stem*q.pose*rotate(q.motion.axis,q.motion.angle*sinf(q.motion.phase));
                Affine inv=inverse(rest);
                V3 ray=vector(inv,d),eye=point(inv,p);
                if(length(eye)>q.bud->reach+length(ray)*range) continue;
                if(dry) {
                    // Check an opening wide enough for the fruit and stem,
                    // including oblique views through pairs of leaves.
                    size_t start=q.bud->start;
                    float span=.016f*std::max(length(inv.x),length(inv.y));
                    V3 x=normalize(cross(d,Y)),y=cross(x,d);
                    for(auto group:q.bud->groups) {
                        size_t begin=start;
                        start=group.stop;
                        V3 gap=group.p-eye;
                        float t=clamp(dot(gap,ray)/dot(ray,ray),0,range);
                        if(length(gap-ray*t)>group.radius+span) continue;
                        for(size_t k=begin;k<start;k++) {
                            auto& tri=w.s.tris[k];
                            V3 n=cross(ray,tri.e2);
                            float det=dot(n,tri.e1);
                            if(fabsf(det)<1.e-14f) continue;
                            for(int sample=0;sample<9;sample++) {
                                float theta=PI*.25f*sample;
                                V3 u=eye-tri.a;
                                if(sample) u+=vector(inv,x*cosf(theta)+y*sinf(theta))*.011f;
                                float t1=dot(u,n)/det;
                                if(t1<0||t1>1) continue;
                                V3 a=cross(u,tri.e1);
                                float t2=dot(ray,a)/det;
                                if(t2<0||t1+t2>1) continue;
                                float dist=dot(a,tri.e2)/det;
                                if(dist>radius&&dist<range) cost+=(sample?.31f:1.17f)*(1+dist/range);
                            }
                            if(cost>=score) break;
                        }
                        if(cost>=score) break;
                    }
                    if(cost>=score) break;
                    continue;
                }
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
    // Prune to the interlocking easements above the washing line. Evaluate
    // the swept extent of each triangle from its own pivot, including the
    // wind allowance. A shoot is shortened about its living attachment.
    static float prune(const Scene& scene,const Growth& shoot,const Affine& stem) {
        Affine a=stem*shoot.pose;
        float rotation=std::max({length(stem.x),length(stem.y),length(stem.z)})*
                       length(shoot.pose.x)*shoot.bud->reach*shoot.motion.angle;
        float fraction=1;
        auto allowed=[](float gap,float inward) {
            if(gap<0) return 0.f;
            return inward<=gap?1.f:gap/inward;
        };
        for(size_t k=shoot.bud->start;k<shoot.bud->finish;k++) {
            auto& tri=scene.tris[k];
            V3 v=vector(a,tri.a),u=v+vector(a,tri.e1),w=v+vector(a,tri.e2);
            V3 low=minv(v,minv(u,w))-V3(rotation),hi=maxv(v,maxv(u,w))+V3(rotation);
            auto left=[&](float x){return allowed(a.p.x-x,-low.x);};
            auto above=[&](float y){return allowed(a.p.y-y,-low.y);};
            auto north=[&](float z){return allowed(z-a.p.z,hi.z);};
            fraction=std::min({fraction,left(100.806f),allowed(107.225f-a.p.x,hi.x),
                north(19.743f),std::max(north(17.048f),above(24.866f)),
                allowed(a.p.z-14.06f,-low.z),
                std::max(above(25.053f),left(102.707f)),
                std::max(above(24.606f),left(103.307f)),
                std::max({north(15.763f),left(104.684f),above(24.986f)})});
        }
        return fraction;
    }
    // On the ledge, training cuts at the outer growth reserve a low
    // opening under the bough. Bound the arc of each tip about its pivot.
    static float spurGrowth(const Scene& scene,const Growth& shoot,const Affine& stem) {
        Affine a=shoot.pose;
        float swing=length(a.x)*shoot.bud->reach*shoot.motion.angle;
        float f=1;
        V3 view=normalize(V3{171,-95.5f,221});
        V3 east=normalize(cross(view,Y)),up=cross(east,view);
        float half=tanf(radians(43)*.5f);
        V3 offset=point(stem,a.p)-V3{-222,74.5f,-131};
        std::array<V3,3> limits{east-view*(half*1.79f),up-view*(half*.891f),
                                view*(half*.902f)-east};
        for(size_t k=shoot.bud->start;k<shoot.bud->finish;k++) {
            auto& t=scene.tris[k];
            V3 v=vector(a,t.a),u=v+vector(a,t.e1),w=v+vector(a,t.e2);
            V3 low=minv(v,minv(u,w))-V3(swing),hi=maxv(v,maxv(u,w))+V3(swing);
            auto allow=[](float gap,float need) {
                if(gap<0) return 0.f;
                return need<=gap?1.f:gap/need;
            };
            // The hanging outermost sprays tip toward the rising ground.
            // A gap on the seaward side separates them from the island.
            float permitted=0;
            for(auto n:limits) {
                V3 plane=n*V3{ledgeWidth,ledgeHeight,ledgeWidth};
                V3 minimum=minv(plane*low,plane*hi);
                float need=-(minimum.x+minimum.y+minimum.z);
                permitted=std::max(permitted,allow(dot(n,offset),need));
            }
            f=std::min({f,permitted,allow(4.185f-a.p.x,hi.x),allow(6.025f-a.p.y,hi.y),
                allow(2.696f-fabsf(a.p.z),std::max(-low.z,hi.z))});
        }
        return f;
    }
    void plant(int index) {
        auto [f,p,yaw,size,h,court,key,heightLimit]=trees[index];
        Species species=forms[f].species;
        // A column above the west shoulder also has a swept limit.
        // Keep the camera's working space clear at every wind phase.
        bool narrowCypress=species==cypress&&(court||hypotf(p.x+235.77f,p.z+160.19f)<5.f);
        float boundary=court?1.473f:1.139f;
        auto& cuttings=exposed(f)||f==precinct||f==lane?drySprays:sprigs[species];
        Rng rng(key);
        auto indexOfStem=rng.index(bases[f].size());
        // Narrower lanes at the potters' eaves need a higher first crotch.
        if(f==lane&&p.x>80) indexOfStem=3;
        if(f==lane&&p.x<0&&p.z>122&&p.z<126) indexOfStem=1;
        const Stock& tree=bases[f][indexOfStem];
        Affine heading=rotY(yaw);
        float variation=rng.range(.83f,1.02f);
        float drift=dot(p,wind)*(-.481f);
        float windSpeed=court?.53f:(p.y>55?1.14f:.93f);
        if(f==workshop) windSpeed=2.12f;
        else if(exposed(f)||f==fountain) windSpeed*=1.34f;
        if(f==lane) windSpeed*=1.46f;
        if(f==umbrella) windSpeed*=1.26f;
        float rush=.35f+.043f*sinf(.27f*drift);
        std::vector<Growth> shoots;
        shoots.reserve(tree.buds.size());
        float reach=0,allow=size;
        for(auto& bud:tree.buds) {
            const auto& spray=cuttings[rng.index(cuttings.size())];
            V3 d=normalize(bud.axis+radial(rng.range(0,TAU))*.15f);
            Affine pose=upright(bud.p,d,rng.range(0,TAU))*scale(bud.size);
            Motion motion;
            V3 dir=vector(heading,d);
            V3 localWind=wind+X*rng.range(-.17f,.18f);
            motion.axis=normalize(vector(inverse(heading*pose),cross(dir,localWind)));
            motion.angle=windSpeed*rng.range(.033f,.093f)*(species==cypress?1.286f:species==pine?1.516f:1);
            if(species==pine||species==cypress)
                motion.angle*=.78f+.58f*saturate(bud.p.y/forms[f].height);
            if(exposed(f)) {
                float high=saturate(bud.p.y/forms[f].height);
                motion.angle*=1.41f+.59f*high;
            }
            if(f==courtOil) motion.angle*=1.44f+.81f*saturate(bud.p.y-6.f);
            motion.phase=drift+dot(vector(heading,bud.p),wind)*(-.53f)+rng.range(-.62f,.63f);
            motion.hz=rng.chance(.75f)?rush:rng.range(.63f,.97f);
            if(species==pine||species==cypress) {
                // Lengthening candles lag the younger tips on shorter,
                // stiffer laterals, and sweep through smaller angles.
                float lengthFactor=saturate((bud.size-.711f)*1.84f);
                float delay=.142f+.349f*lengthFactor+.072f*dot(dir,localWind);
                motion.hz*=1.11f-.274f*lengthFactor;
                motion.phase-=TAU*motion.hz*delay;
                motion.angle*=.974f-.21f*lengthFactor;
            }
            V3 tint0={rng.range(.77f,1.01f),rng.range(.87f,1.03f),rng.range(.81f,1.06f)};
            Tint col=tint(tint0*(rng.range(.81f,1.15f)*variation));
            if(species==olive) col=tint(mix(untint(col),V3(1,1,1),.89f));
            if(species==plane||species==fig) col=tint(mix(untint(col),V3(.89f,1,.97f),.71f));
            shoots.push_back({&spray,pose,col,motion});
            if(f==courtOil||f==garden||f==lane||narrowCypress) {
                // Keep as much lateral reach as the irregular crowns allow.
                // Include every triangle and the full swept displacement of
                // its vertices, before deciding on a scale in plan.
                float swing=length(pose.x)*spray.reach*motion.angle;
                float swept=std::max(h,size)*swing;
                size_t block=0,next=spray.start;
                for(size_t k=spray.start;k<spray.finish;k++) {
                    if(k==next) {
                        const auto& group=spray.groups[block++];
                        next=group.stop;
                        V3 centre=point(pose,group.p);
                        float radius=group.radius*bud.size;
                        float upper=width(centre)+radius;
                        float y=h*(centre.y-radius)-swept;
                        float limit=narrowCypress?boundary:f==courtOil&&y<6.11f?1.483f:2.481f;
                        if(upper+swing<=reach&&(f==garden||allow*upper+swept<=limit)) {
                            k=next-1;
                            continue;
                        }
                    }
                    const auto& tri=w.s.tris[k];
                    V3 b=point(pose,tri.a),c=b+vector(pose,tri.e1),d=b+vector(pose,tri.e2);
                    float span=std::max({width(b),width(c),width(d)});
                    float r=span+swing;
                    if(f==lane||f==courtOil||narrowCypress) {
                        // Reserve a full all-axis wind excursion even when
                        // the trunk has been stretched to clear a roof.
                        float at=h*std::min({b.y,c.y,d.y})-swept;
                        float limit=narrowCypress?boundary:f==courtOil&&at<6.11f?1.483f:2.481f;
                        allow=std::min(allow,(limit-swept)/span);
                    }
                    reach=std::max(reach,r);
                }
            } else if(court||f==crop||f==precinct) {
                // Ring-wise swept bounds on each shoot, including maximum
                // angular displacement under the sea breeze.
                for(int i=0;i<18;i++) if(spray.rings[i]>0) {
                    float y=(i+.5f)*.1f-.4f;
                    float r=bud.size*(spray.rings[i]+.05f+motion.angle*spray.reach);
                    V3 origin=bud.p+pose.y*y;
                    float shell=width(origin)+r;
                    reach=std::max(reach,shell);
                }
            }
        }
        float xz=size;
        if(f==courtOil||f==lane||narrowCypress) xz=allow;
        else if(court) xz=std::min(xz,1.485f/reach);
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
            if(f==slope) dims.x=dims.z=std::min(size,dims.y);
        }
        Affine stem=translate(p)*heading*scale(dims);
        if(survey&&(species==pine||species==cypress)&&
            (hypotf(p.x+235.77f,p.z+160.19f)<22||fabsf(p.z+92.5f)<.41f))
            std::fprintf(stderr,"conifer %s %.3f %.3f %.3f size %.3f height %.3f stock %d\n",
                        forms[f].name,p.x,p.y,p.z,dims.x,dims.y,int(indexOfStem));
        Tint barkTint=tint(V3(rng.range(.859f,1.05f)));
        w.s.place(tree.id,stem,INHERIT,barkTint,{},label(f));
        bool onSlope=!court&&f!=workshop&&f!=precinct&&f!=crest&&f!=spur&&
                     std::abs(ground(p.x,p.z)-p.y)<.035f;
        for(auto& root:tree.roots) {
            Affine foot=stem;
            if(onSlope) {
                // Each root follows its own fall line. An affine tilt
                // anchored inside the bole leaves the attachment buried.
                V3 q=point(stem,root.reach);
                float dy=ground(q.x,q.z)-p.y;
                float steepness=clamp(dy/length(root.reach),-2.6f,1.6f);
                V3 tangent=normalize(root.reach)*steepness;
                foot.x.y=tangent.x;
                foot.z.y=tangent.z;
            }
            w.s.place(root.id,foot,INHERIT,barkTint,{},label(f));
        }
        V3 detail{};
        float score=-10000;
        float lead=-1e5f;
        V3 low{1e6f},high{-1e6f};
        float down=1000,mid=1000,rad=0,line=1000,highLine=1000,wash=1000;
        for(auto& q:shoots) {
            if(f==spur) {
                float fraction=spurGrowth(w.s,q,stem);
                if(fraction<.244f) continue;
                if(fraction<1) q.pose=q.pose*scale(fraction);
            }
            if(f==workshop) {
                float cut=prune(w.s,q,stem);
                if(cut<.001f) {
                    if(survey) std::fprintf(stderr,"workshop pruned socket %.4f %.4f %.4f\n",
                        q.pose.p.x,q.pose.p.y,q.pose.p.z);
                    continue;
                }
                if(cut<1) q.pose=q.pose*scale(cut);
            }
            auto a=stem*q.pose;
            if(survey&&(f==workshop||f==precinct||f==courtOil||f==lane||f==spur)) {
                // Bound every point of every triangle at maximum wind
                // deflection. The remote edge of the small court has two
                // easements, separated by the height of the laundry.
                float safe=maxcomp(dims)*length(q.pose.x)*q.bud->reach*q.motion.angle;
                size_t block=0,next=q.bud->start;
                for(size_t k=q.bud->start;k<q.bud->finish;k++) {
                    if((f==courtOil||f==lane)&&k==next) {
                        const auto& group=q.bud->groups[block++];
                        next=group.stop;
                        V3 centre=point(a,group.p);
                        float radius=group.radius*length(q.pose.x)*maxcomp(dims)+safe;
                        float y=centre.y-p.y-radius,r=width(centre-p)+radius;
                        if(y>down&&centre.y+radius<high.y&&r<rad&&(f==lane||y>6.1f||r<-mid)) {
                            k=next-1;
                            continue;
                        }
                    }
                    auto& tri=w.s.tris[k];
                    if(f==workshop) {
                        V3 b=point(a,tri.a),d=b+vector(a,tri.e1),e=b+vector(a,tri.e2);
                        V3 lo=minv(b,minv(d,e)),hi=maxv(b,maxv(d,e));
                        V3 above=lo-V3{103.78f,24.15f,16.62f};
                        V3 below=V3{102.45f,22.39f,16.02f}-hi;
                        wash=std::min(wash,length(maxv(V3(0),maxv(above,below)))-safe);
                    }
                    for(V3 b:{tri.a,tri.a+tri.e1,tri.a+tri.e2}) {
                        V3 v=point(a,b);
                        low=minv(low,v-V3(safe));
                        high=maxv(high,v+V3(safe));
                        if(f==courtOil||f==lane) {
                            down=std::min(down,v.y-safe-p.y);
                            if(v.y-safe-p.y<6.1f) mid=std::min(mid,-width(v-p)-safe);
                            rad=std::max(rad,width(v-p)+safe);
                            continue;
                        }
                        if(v.y-safe<24.6f) down=std::min(down,v.x-safe);
                        if(v.y-safe<25.05f) mid=std::min(mid,v.x-safe);
                        rad=std::max(rad,width(v-p)+safe);
                        V3 crossing{clamp(v.x,99.902f,104.098f),std::min(v.y,24.4f),16.35f};
                        line=std::min(line,length(v-crossing)-safe);
                        if(v.x-safe<102.7f||v.z+safe>17.05f)
                            highLine=std::min(highLine,length(v-crossing)-safe);
                    }
                }
            }
            w.s.place(q.bud->id,a,INHERIT,q.color,q.motion,label(f));
            sprigCounts[f]++;
            if(index==study[f]) {
                auto rest=a*rotate(q.motion.axis,q.motion.angle*sinf(q.motion.phase));
                V3 tip=point(a,q.bud->tip);
                float sway=dot(tip-p,V3{.82f,.52f,.24f})+q.motion.angle*length(tip-a.p)*3.17f;
                if(sway>lead) {
                    pivots[f]=a.p;
                    tips[f]=tip;
                    lead=sway;
                }
                V3 candidate=point(rest,q.bud->detail);
                float rank=dot(candidate-p,V3{.35f,.12f,1});
                if(exposed(f)) rank=dot(candidate-p,V3{.61f,.69f,1})+.27f*length(q.pose.x);
                if(rank>score) {
                    score=rank;
                    detail=candidate;
                    if(f==crest) {
                        cushion=point(rest,q.bud->cushion);
                        cushionEye=cushion+vector(rest,q.bud->visor*.039f);
                    }
                }
            }
        }
        if(index==study[f]) {
            details[f]=detail;
            eyes[f]=opening(f,detail,shoots,stem);
            cuts[f]=point(stem,tree.cut);
            cutDirs[f]=normalize(vector(stem,tree.cutDir));
        }
        if(survey&&(f==workshop||f==precinct))
            std::fprintf(stderr,"%s envelope %.3f..%.3f x %.3f..%.3f, low X %.3f, mid X %.3f, radius %.3f, line %.3f, added line %.3f\n",
                forms[f].name,low.x,high.x,low.z,high.z,down,mid,rad,line,highLine);
        if(survey&&f==workshop) std::fprintf(stderr,"wash box clearance %.4f\n",wash);
        if(survey&&f==courtOil)
            std::fprintf(stderr,"upper court %.3f %.3f %.3f radius %.4f lower %.4f base %.4f top %.4f\n",
                         p.x,p.y,p.z,rad,-mid,down,high.y-p.y);
        if(survey&&f==lane)
            std::fprintf(stderr,"lane tree %.3f %.3f %.3f radius %.4f base %.4f top %.4f stock %d\n",
                         p.x,p.y,p.z,rad,down,high.y-p.y,int(indexOfStem));
        if(survey&&f==spur)
            std::fprintf(stderr,"spur envelope X %.4f..%.4f Y %.4f..%.4f Z %.4f..%.4f\n",
                         low.x,high.x,low.y,high.y,low.z,high.z);
        totals[f]++;
        w.anchors.push_back({"tree-root",p,yaw});
        float rr=clamp(size*.55f,.351f,.6f);
        if(f==lane) rr=.362f;
        w.occupy(p.x-rr,p.z-rr,p.x+rr,p.z+rr);
        if(survey&&(index==study[f]||court))
            std::fprintf(stderr,"tree %s at %.3f %.3f %.3f, width %.3f height %.3f, crown limit %.3f, detail %.4f %.4f %.4f\n",
                         forms[f].name,p.x,p.y,p.z,xz,h,xz*reach,detail.x,detail.y,detail.z);
    }
    void add(Form f,V3 p,float yaw,float size,float height,bool court=false,bool inspect=false) {
        uint64_t id=seed+uint64_t((p.x+1750)*381)*47321+uint64_t((p.z+1750)*517)*53027;
        if(inspect||study[f]<0) study[f]=int(trees.size());
        trees.push_back({f,p,yaw,size,height,court,id});
        // Keep the rocky pocket below the last flight in low scrub.
        // The lowest ray to the temple passes less than four metres up.
        if(f==slope&&hypotf(p.x-62.6177f,p.z+42.6618f)<.75f) {
            trees.back().heightLimit=2.23f;
            if(survey) std::fprintf(stderr,"acropolis scrub %.4f %.4f %.4f height limit 2.23\n",p.x,p.y,p.z);
        }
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
                else if(fabsf(x+19.603f)<.2f&&fabsf(z+140.596f)<.2f)
                    add(garden,p,yaw,1.032f,1.097f,true,true);
                // Broad shade reaches over the low house fronts. Keep
                // the two lofts and the young fig and cypresses clear.
                else if(z>72&&!(x>86&&x<118)&&fabsf(x-172.01f)>.12f&&
                        fabsf(x+50.06f)>.073f&&fabsf(x+33.21f)>.1f&&
                        fabsf(x+173.79f)>.1f&&!(fabsf(x-19.86f)<.1f&&z>103&&z<105))
                    add(courtOil,p,yaw,1,rng.range(1.005f,1.274f),true);
                else if(!(x>86&&x<118)&&rng.chance(.217f))
                    add(rng.chance(.41f)?spire:plume,p,yaw,rng.range(.92f,1.04f),rng.range(.89f,1.14f),true);
                else if(!(x>86&&x<118)&&rng.chance(.887f)&&
                      // Porticos close to the planting ring and high lofts.
                      !(fabsf(x+60.41f)<.1f||fabsf(x+6.14f)<.1f||fabsf(x+150.78f)<.1f||
                        fabsf(x+191.88f)<.1f||fabsf(x-172.01f)<.1f))
                    add(courtOil,p,yaw,1,rng.range(1.049f,1.205f),true,
                        fabsf(x+120.39f)<.15f&&fabsf(z-59.97f)<.15f);
                else add(garden,p,yaw,rng.range(.91f,1.12f),rng.range(1.16f,1.75f),true);
            } else if(a.tag=="tree") {
                if(x>=22&&x<=140&&z<=-48) {
                    if(x==115) add(precinct,p,0,1,1);
                    else if(x==27||x==36||x==133||x==128||x==108)
                        add(x==36||x==128?plume:spire,p,yaw,.83f,rng.range(.57f,.77f));
                    else add(crop,p,yaw,.91f,rng.range(.77f,1.16f));
                } else if(x<-80) {
                    if(z<-50) add(crop,p,yaw,1.18f,1.63f);
                    else if(fabsf(x+94.72f)<.2f || fabsf(x+159.16f)<.2f) add(umbrella,p,yaw,1.09f,1.16f);
                    else if(fabsf(x+99.83f)<.2f) add(crop,p,yaw,1.14f,1.89f);
                    else if(fabsf(x+154.53f)<.2f) add(plume,p,yaw,1.08f,1.08f);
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
        if(rect(-242,-108,-230,-94)) return true;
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
            selfSown(rng,z<-57?crop:spire,-79.5f,z,z<-57?.538f:.93f,rng.range(1.19f,1.56f));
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
        struct Cypress { float x,yaw,height,limit; };
        for(auto [x,yaw,h,limit]:std::array<Cypress,8>{{
             {-147,-1.04644179f,1,9},{-151,-2.03365541f,.931848764f,0},
             {-156,2.80332327f,.910647273f,0},{-128,-1.82386327f,1,7},
             {-119,-1.44830775f,1,7.5f},{-88,3.07340431f,.919587493f,0},
             {-105,.266071528f,1.05899918f,0},{-111,-2.46911812f,1,8.6f}}}) {
            add(spire,floorAt(x,-92.5f),yaw,1.02f,h);
            trees.back().heightLimit=limit;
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
            Form f=z<-84&&x<-110?spire:(x>-104?crop:slope);
            add(f,p,rng.range(0,TAU),.961f,rng.range(1.01f,1.29f));
            if(f==crop) trees.back().heightLimit=6.25f;
            if(survey) std::fprintf(stderr,"theatre margin %.3f %.3f %.3f\n",p.x,p.y,p.z);
        }
        // Small banks of worked olives on unbuilt ledges between terraces.
        // Screen the long ranks of eaves, preserving landings and drains.
        Rng gardens(seed+15801);
        auto evergreen=[&](float x,float z,float size,float height) {
            if(!selfSown(gardens,crop,x,z,size,height,false,.704f)) return;
            if(survey) std::fprintf(stderr,"olive bank %.2f %.2f %.2f\n",x,trees.back().p.y,z);
        };
        for(float z:{17.f,22.f,25.85f,34.f,39.8f,55.f,61.4f,65.9f,74.3f,78.f}) {
            evergreen(-63.4f,z,1.04f,gardens.range(1.51f,1.92f));
            if(z>49) evergreen(37.47f,z,1.15f,gardens.range(1.48f,1.86f));
        }
        for(float z:{-143.f,-138.f,-117.f,-111.f,-101.f,-93.f,-83.f,-78.f,-61.f,-56.f,
                     -40.f,-36.1f,-28.f,-20.f}) {
            evergreen(-.84f,z,1.12f,gardens.range(1.33f,1.89f));
            evergreen(13.18f,z,1.33f,gardens.range(1.24f,1.82f));
            if(z<-50) evergreen(158.8f,z,1.37f,gardens.range(1.27f,1.73f));
        }
        for(int i=0;i<110;i++) {
            float x=gardens.range(-201,201),z=gardens.range(-149,137);
            if(x>-181&&x<-80&&z<-14&&z>-101) continue;
            evergreen(x,z,gardens.range(.87f,1.24f),gardens.range(1.21f,1.63f));
        }
        for(float x:{-169.f,-162.f,-148.f,-143.f,-119.f,-102.f,-93.1f,-86.3f})
            evergreen(x,-16.f,.715f,gardens.range(1.21f,1.59f));
        for(float z:{-43.f,-57.f,-61.f,-65.f,-78.f,-82.f,-86.f})
            evergreen(-79.5f,z,.537f,gardens.range(1.32f,1.71f));
        // Rounded skylines in the upper court and cuts. Spire roots in
        // the surveyed north group are fixed independently above.
        for(auto& t:trees) {
            if(t.court||t.form!=spire||t.p.z==-92.5f||t.p.x<-194||t.p.x>196||
               t.p.z>136||t.p.z< -147||t.p.y>62) continue;
            if(t.p.x>-61&&t.p.x<34&&t.p.z>14&&t.p.z<82) continue;
            if(t.p.x>=-173&&t.p.x<=-81&&t.p.z>=-91&&t.p.z<=-18) continue;
            if(t.p.x<-75 &&t.p.x>-82&&t.p.z< -20&&t.p.z> -65) continue;
            if(gardens.chance(.36f)) {
                t.form=crop;
                t.height=1.24f+.51f*t.size;
                t.size*=.576f;
            }
        }
    }
    void margins() {
        Rng rng(seed+551098);
        struct Break {float x,z,h;};
        for(auto [x,z,h]:std::array<Break,22>{{
            {-83.02f,97,1.25f},{-83.13f,109.2f,1.02f},{-83.18f,114.83f,1.23f},
            {-82.86f,118.49f,.91f},{-83.1f,132.77f,.97f},
            {-15.53f,91.5f,.907f},{-15.53f,117.24f,1.18f},{-15.53f,125,1.23f},
            {-4.47f,87.2f,1.27f},{-4.47f,91.32f,1.17f},{-4.47f,104.83f,1.26f},
            {-4.47f,118.7f,.96f},{-4.47f,131,1.07f},
            {85.49f,90,1.25f},{118.5f,120.82f,1.28f},{118.5f,127,1.23f},
            {59.5f,17,.71f},{59.5f,20.77f,1.08f},{59.5f,29,.85f},
            {59.5f,36.1f,.73f},{59.5f,39.94f,1.13f},{59.5f,43.3f,.89f}}}) {
            float width=h<.8f?.54f:.87f;
            add(lane,floorAt(x,z),rng.range(0,TAU),width,h,false,x<-82&&z>130);
        }
        for(auto [x,z,h]:std::array<Break,12>{{
                {-63.43f,18,1.82f},{-64.19f,22,1.36f},{-63.71f,27.16f,1.69f},
                {-64.41f,42.8f,1.31f},{-143,-92.32f,1.11f},{-139.52f,-92.5f,1.32f},
                {-124.2f,-92.5f,1.23f},{-116.34f,-92.47f,1.07f},
                {-107.9f,-92.42f,.972f},{-96.66f,-92.6f,1.13f},
                {-93.32f,-92.5f,.89f},{-84.43f,-92.6f,1.23f}}}) {
            add(slope,floorAt(x,z),rng.range(0,TAU),x<-70?.739f:1.17f,h);
            if(x<-70) trees.back().heightLimit=6.14f;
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

    // The shoulders of the cypress group follow the unused ledge by
    // the theatre. Move only the lateral trees after the old wood has
    // seeded, so their clearance tests cannot relocate entire stands.
    void pockets() {
        for(auto& t:trees) {
            if(t.form!=spire||t.p.z!=-92.5f||t.heightLimit>0) continue;
            if(t.p.x==-151) {
                t.p=floorAt(-152.48f,-92.19f);
                t.form=plume;
                t.heightLimit=9.1f;
            } else if(t.p.x==-156) {
                t.p=floorAt(-157.82f,-93.06f);
            } else if(t.p.x==-105) {
                t.p=floorAt(-103.28f,-92.77f);
                t.form=plume;
                t.heightLimit=8.53f;
            } else if(t.p.x==-88) {
                t.p=floorAt(-87.86f,-92.26f);
            }
        }
        Rng r(seed+3721);
        size_t old=trees.size();
        for(float x:{-63.7f,36.3f,-146.83f,-79.52f}) {
            float a=x<-120?98:x<-75?-86:53;
            float b=x<-120?132:x<-75?-21:81;
            for(float z=a;z<b;z+=r.range(2.19f,5.58f)) {
                float width=r.range(.639f,.794f);
                float h=r.range(.891f,1.175f);
                if(selfSown(r,spire,x,z,width,h)&&survey)
                    std::fprintf(stderr,"additional spire at %.3f %.3f %.3f\n",x,trees.back().p.y,z);
            }
        }
        size_t town=trees.size();
        // Broken groups at opposite ends of the cultivated slope. Leave
        // bare rock between them, and the old west pine a clear margin.
        for(auto [x,z]:std::array<std::pair<float,float>,7>{{
                {-262,69},{-231,-58},{-323,-61},{-390,42},
                {227,96},{268,83},{230,15}}}) {
            for(int k=0;k<14;k++) {
                V3 d=radial(r.range(0,TAU))*r.range(1,29);
                float size=r.range(.82f,1.23f);
                selfSown(r,umbrella,x+d.x,z+d.z,size,size*r.range(.87f,1.14f));
            }
        }
        if(survey) std::fprintf(stderr,"additional conifers in town %zu on hills %zu\n",town-old,trees.size()-town);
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
            case spur:
                view("face",p+V3{8.9f,5.45f,11.13f},centre+X*1.34f,43);
                view("oblique",p+V3{8.35f,13.11f,-4.53f},centre+X*1.71f,56);
                break;
            case lane:
                view("face",p+V3{-.75f,6.33f,20.66f},p+Y*5.85f,42);
                view("oblique",p+V3{-9.61f,13.53f,6.19f},p+Y*7.83f,52);
                break;
            case courtOil:
                view("face",p+V3{4.57f,10.33f,7.36f},p+Y*7.42f,51);
                view("oblique",p+V3{-4.23f,16.67f,-5.18f},p+Y*6.23f,47);
                break;
            case workshop:
                view("face",{100.35f,23.49f,15.18f},centre-X*.82f+Y*.87f,89);
                view("oblique",{103.1f,27.7f,18.18f},centre-X*.82f,65);
                break;
            case garden:
                view("face",p+V3{-2.71f,2.58f,.38f},centre,99);
                view("oblique",p+V3{-3.12f,5.81f,.33f},centre,62);
                break;
            case fountain:
                view("face",p+V3{7.48f,6.1f,-9.56f},centre,59);
                view("oblique",p+V3{-3.54f,11.12f,-15.34f},centre,47);
                break;
            case umbrella:
                view("face",p+V3{9.83f,6.33f,16.25f},centre+Y*.41f,49);
                view("oblique",p+V3{-11.71f,15.15f,10.65f},centre+Y*1.41f,47);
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
            V3 root=i==garden?V3{-.96f,.57f,.11f}:i==crest?V3{1.36f,.93f,1.77f}:
                i==fountain?V3{1.18f,1.03f,2.46f}:V3{.84f,.76f,1.86f};
            if(i==lane) root={.31f,.69f,1.88f};
            if(i==spur) root={.73f,1.02f,1.54f};
            view("join",p+root*t.size,p+Y*(i==garden?.22f:.41f)*t.size,54);
            constexpr float forkHeights[]{1.53f,1.15f,1.92f,2.24f,1.55f,1.28f,1.28f,4.21f,1.21f,2.48f,3.56f,5.64f,1.67f};
            V3 fork=p+Y*forkHeights[i]*t.height;
            V3 off=i==garden?V3{-1.24f,.43f,.19f}:i==workshop?V3{-1.87f,.19f,.41f}:V3{1.1f,.49f,2.14f};
            if(i==lane) {off={-.41f,.546f,2.31f};fork.y+=.56f;}
            if(i==umbrella) {
                fork.y=p.y+4.46f;
                off={1.84f,.51f,3.37f};
            }
            view("fork",fork+off*t.size,fork+Y*.211f,52);
            view("detail",eyes[i],details[i],42);
            if(forms[i].species==olive) {
                V3 aim=normalize(morningSun()+V3(-.168f,.126f,.079f));
                V3 target=details[i];
                view("sun",target-aim*(i==workshop?.062f:.135f),target,i==workshop?33:41);
                view("stem",target+normalize(eyes[i]-target)*.116f,target+Y*.012f,38);
                view("petiole",target-aim*.209f,target+Y*.018f,41);
                V3 stem=target+Y*.0091f;
                V3 eye=i==precinct?V3{-.007f,.0014f,-.043f}:i==workshop?V3{.012f,-.006f,-.056f}:aim*.058f;
                view("socket",target+eye,stem,49);
                view("cheek",target+V3{.079f,.015f,.019f},stem,41);
                view("cup",target+V3{-.038f,.009f,.026f},stem,46);
                view("hang",target+V3{.017f,-.037f,.029f},stem,41);
            }
            V3 centreShoot=mix(pivots[i],tips[i],.479f);
            float size=length(tips[i]-pivots[i]);
            if(size>.013f) {
                V3 dir=normalize(V3{.847f,.261f,.24f});
                view("pulse",centreShoot+dir*size*1.64f,centreShoot,51);
                view("sway",centreShoot+V3{.81f,.37f,-.69f}*size*1.39f,centreShoot,49);
                view("crest",tips[i]+dir*size*.829f,tips[i],41);
            }
            if(exposed(Form(i)))
                view("cut",cuts[i]+cutDirs[i]*(i==spur?.886f:i==crest?.781f:.534f)+Y*.086f,cuts[i],48);
            else
                view("cut",cuts[i]+cutDirs[i]*.61f+V3{.13f,.13f,.21f},cuts[i],42);
            if(exposed(Form(i))) {
                V3 cut=cuts[i],out=cutDirs[i],side=normalize(cross(out,Y));
                view("tear",cut+out*.55f+side*.29f+Y*.16f,cut-out*.068f,42);
                view("grain",cut+out*.496f-side*.22f-Y*.123f,cut-out*.075f,44);
                view("splinter",cut+out*.372f+side*.092f+Y*.061f,cut-out*.053f,36);
                view("bank",p+V3{.06f,.918f,1.286f}*t.size,p+Z*.412f+Y*.16f,54);
                view("grip",p+V3{1.571f,1.107f,.511f}*t.size,p+X*.331f+Y*.244f,48);
                view("ledge",p+V3{1.22f,1.46f,-1.05f}*t.size,p+Y*.28f,54);
                view("reverse",fork+V3{.861f,.48f,-1.032f}*t.size,fork+Y*.156f,62);
                view("rind",cuts[i]+cutDirs[i]*.68f+V3{-.22f,.23f,-.21f},cuts[i],39);
                view("gust",eyes[i]+(eyes[i]-details[i])*5.71f,details[i],51);
            }
            // Include the downhill side of the step. Short lenses expose
            // the soil between the ribs.
            if(i==spur) {
                view("clasp",p+V3{-.27f,-.074f,1.23f},p+V3{.02f,-.052f,.713f},53);
                view("fan",p+V3{1.437f,.607f,1.2f},p+V3{.79f,.396f,.43f},49);
                view("grit",p+V3{.77f,1.396f,-.74f},p+V3{.264f,.78f,-.685f},47);
                view("crack",p+V3{-.302f,.37f,.903f},p+V3{-.279f,-.154f,.681f},57);
                view("splay",p+V3{1.78f,1.856f,.227f},p+V3{.902f,.724f,.144f},33);
                view("rake",p+V3{.273f,.303f,1.904f},p+V3{.118f,-.12f,.878f},41);
            }
            if(i==crest) {
                view("clasp",p+V3{.862f,.047f,.812f},p+V3{.492f,-.156f,.321f},49);
                view("fan",p+V3{-.64f,.044f,.832f},p+V3{-.31f,-.116f,.501f},51);
                view("grit",p+V3{1.28f,.638f,-.592f},p+V3{.664f,.397f,-.46f},46);
                view("crack",p+V3{-.481f,.687f,.584f},p+V3{-.653f,.384f,.182f},57);
                view("splay",p+V3{1.224f,.23f,.724f},p+V3{.516f,-.265f,.412f},44);
                view("rake",p+V3{-.89f,-.139f,1.238f},p+V3{-.318f,-.257f,.514f},42);
            }
            if(i==umbrella||i==spire||i==plume) {
                V3 tip=tips[i],pivot=tip+(centreShoot-tip)/.521f;
                view("sheath",tip+V3{.21f,-.096f,.012f},mix(tip,pivot,.136f),49);
                view("tip",tip+V3{.071f,.013f,-.111f},tip,52);
                view("feather",tip+V3{.416f,-.387f,.179f},mix(tip,pivot,.17f),42);
                view("junction",fork+V3{-1.46f,-.26f,1.71f},fork+Y*.27f,46);
                view("foot",p+V3{-1.21f,.96f,-1.35f},p+Y*.279f,51);
                view("spray",eyes[i]+(eyes[i]-details[i])*2.34f,details[i],49);
            }
            if(i==fountain||i==lane||i==precinct||i==courtOil) {
                // The inner wall of this court leaves less space to
                // inspect the side of the bed away from the stairs.
                if(i==courtOil) view("roots",p+V3{-.790886f,.680808f,.593524f},p+Y*.185f,53);
                else view("roots",p+V3{-1.46f,.94f,-.63f},p+Y*.185f,49);
                view("rind",cuts[i]+cutDirs[i]*.71f+V3{-.36f,.17f,-.19f},cuts[i],44);
            }
        }
        w.view("vegetation-study1",{12,46,466},{-42,-29,0},32.7f);
        // Match the four absolute morning inspection lenses, including
        // the fixed 62 mm offset below the fruit at the workshop.
        w.view("vegetation-potter-day",{105.450134f,25.7614155f,19.7400875f},
               {105.326035f,25.6911488f,19.6130295f},42);
        w.view("vegetation-potter-back",{105.297409f,25.6396942f,19.5936165f},
               {105.326035f,25.6911488f,19.6130295f},33);
        w.view("vegetation-wild-back",{-238.538254f,27.7708588f,37.3410225f},
               {-238.475922f,27.8828964f,37.3832932f},41);
        w.view("vegetation-sacred-back",{115.650307f,88.8553543f,-54.7165642f},
               {115.712646f,88.967392f,-54.6742935f},41);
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
        w.view("vegetation-ridge",{-263.78f,126.81f,-164.84f},{-262.56f,126.29f,-163.27f},49,7);
        w.view("vegetation-west",{-224.53f,65.85f,-97.44f},{-237.55f,66.48f,-98.05f},62,7);
        w.view("vegetation-west-root",{-234.86f,61.7f,-97.99f},{-237.55f,60.53f,-98.05f},58,7);
        w.view("vegetation-shadow",{101,23.8f,11},{101,21.7f,13.8f},53,4);
        w.view("vegetation-lead",{101.33f,24.38f,16.5f},{103.73f,24.6f,15.27f},49,4);
        w.view("vegetation-post",{100.51f,26.91f,20.11f},{103.62f,24.52f,16.17f},53,4);
        w.view("vegetation-olive-projection",{123,88.1f,-57},{116.05f,90.31f,-59.1f},12,2);
        w.view("vegetation-cushion",cushionEye,cushion,41);
        w.view("vegetation-rim",{-222,74.5f,-131},{-219.18f,74.84f,-116.84f},10,7);
        w.view("vegetation-elbow",{-218.51f,75.46f,-118.95f},{-219.99f,75.07f,-116.79f},38,7);
        w.view("vegetation-spur-root",{-221.47f,70.28f,-117.42f},{-224.29f,68.06f,-116.88f},46);
        w.view("vegetation-fissure",{-224.29f,69.69f,-118.88f},{-224.44f,68.17f,-117.25f},54);
        w.view("vegetation-belly",{-225.29f,66.61f,-115.1479f},{-224.29f,67.92f,-116.88f},63);
        w.view("vegetation-underside",{-226.04f,65.693f,-113.849f},{-224.29f,67.97f,-116.88f},47);
        w.view("vegetation-bank",{-155.04f,46.56f,-93.13f},{-157.82f,45.73f,-93.06f},61);
        w.view("vegetation-market",{-10.85f,16.65f,81.1f},{85,92.5f,-80},8,3);
        w.view("vegetation-scree",{68.22f,75.67f,-33.37f},{62.6177f,70.83f,-42.6618f},44);
        w.view("vegetation-step-shade",{101.23f,23.535f,11.721f},{101.566f,20.12f,15.52f},38,4);
        w.view("vegetation-landing",{-10,10.43f,139.7f},{-10,8.97f,115.94f},55);
        w.view("vegetation-flank",{-18,31.85f,142.14f},{-10,6.9f,114.3f},46);
        w.view("vegetation-harbour",{-60.81f,27.98f,150.9f},{-89.12f,8.64f,109.2f},41);
        w.view("vegetation-east",{94.93f,34.65f,163.5f},{104.21f,7.71f,121.14f},38);
        w.view("vegetation-cross",{53.53f,27.22f,55.61f},{60.4f,24.f,29.05f},41);
        w.view("vegetation-cross-low",{56.34f,20.36f,48.13f},{60.81f,22.74f,23.12f},36);
        w.view("vegetation-gate",{-10,15.67f,170.77f},{-10,10.36f,111.38f},29);
        w.view("vegetation-lintel",{12.04f,11.79f,137.11f},{19.91f,8.397f,131.52f},42);
        w.view("vegetation-terraces",{-148.6f,57.51f,-44.26f},{-180.75f,47.76f,-67.12f},37);
        w.view("vegetation-wing",{-154.14f,42.71f,-41.74f},{-180.71f,35.62f,-18.69f},44);
        w.view("vegetation-forks",{-88.48f,13.49f,123.6f},{-83.15f,13.96f,114.11f},48);
        w.view("vegetation-foreshore",{-29.3f,29.73f,181.53f},{-69.97f,6.14f,112.03f},29);
        w.view("vegetation-prunings",{112.41f,85.21f,-58.79f},{115.01f,86.04f,-57.14f},45);
        w.view("vegetation-bifurcation",{-25.88f,17.64f,73.59f},{-22.94f,17.78f,74.12f},45);
        w.view("vegetation-steps",{106.67f,28.74f,13.24f},{104.64f,24.83f,17.17f},67,4);
        for(int frame:{108,192,432,504,575,576,698,864,990,1116,1152,1206,1259,1295,1296,1314,1512,1656,1764})
            w.s.addCamera("vegetation-f"+std::to_string(frame),sampleFilm(frame));
    }
    void build() {
        entrusted();
        terraces();
        V3 high=floorAt(-264.84f,-165.21f);
        add(crest,high,0,1,(126.38f-high.y)/4.93f);
        // Preserve the mature pine on the west spur, independent of
        // changes in slope acceptance among the surrounding seedlings.
        add(umbrella,floorAt(-237.553055f,-98.0540771f),.088361204f,.961561382f,1.10947323f);
        // Individual trees on a knot of rocky ground at the west gate.
        selfSownSite();
        town();
        woodland();
        margins();
        add(spur,{ledgeX,ledgeY,ledgeZ},0,ledgeWidth,ledgeHeight);
        pockets();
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
