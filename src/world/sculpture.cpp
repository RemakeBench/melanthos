// The dedication of the garland and the dance of the islanders.
// In each tympanum X runs to the viewer's right, Z towards the light.
#include "world.hpp"
#include "temple.hpp"
#include "cameras.hpp"
#include "geom.hpp"

#include <algorithm>
#include <array>
#include <vector>
#include <cmath>
#include <map>
#include <stdexcept>

namespace polis {
namespace {
using namespace geo;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
struct Finish { Mat m; Tint c=WHITE; };
constexpr Finish bare{MARBLE,0xffedd3}, linen{MARBLE}, earth{MARBLE,0xeaaa66},
    minium{RED_PAINT,0xe5aa94}, blue{BLUE_PAINT}, gilt{GOLD,0xe6dbbf},
    cast{BRONZE,0x89abc2}, polished{BRONZE,0xf8f9ff}, shade{BRONZE,0x556f89},
    black{PIGMENT,0x110c0a}, bronzeHair{BRONZE,0x597981};
float sq(float t) {return t*t;}
float bell(float t) {return expf(-sq(t));}
float ramp(float t) { t=saturate(t); return t*t*(3-2*t); }
V3 dir(float a) {return {sinf(a),0,cosf(a)};}

// A closed set of hoops. Sample the sculpted relief first, including any
// twists, then compute the shading normal from the actual neighbouring cuts.
template<class Shape, class Paint>
void carve(Mesh& m,int n,int rows,Shape shape,Paint paint,bool cycle=false) {
    struct Node { V3 p,v; };
    int nr=rows+!cycle;
    std::vector<Node> data(n*nr);
    auto get=[&](int i,int j)->Node&{
        int k=cycle?(j+nr)%nr:std::clamp(j,0,rows);
        return data[n*k+(i+n)%n];
    };
    for(int j=0;j<nr;++j)
        for(int i=0;i<n;++i) get(i,j).p=shape(TAU*i/n,float(j)/rows);
    for(int j=0;j<nr;++j) for(int i=0;i<n;++i) {
        auto& v=get(i,j);
        v.v=normalize(cross(get(i+1,j).p-get(i-1,j).p,get(i,j+1).p-get(i,j-1).p));
    }
    for(int j=0;j<rows;++j) for(int i=0;i<n;++i) {
        auto &a=get(i,j),&b=get(i+1,j),&c=get(i+1,j+1),&d=get(i,j+1);
        Finish s=paint(TAU*(i+.5f)/n,(j+.5f)/rows);
        m.smooth(a.p,b.p,c.p,a.v,b.v,c.v,s.m,s.c);
        m.smooth(a.p,c.p,d.p,a.v,c.v,d.v,s.m,s.c);
    }
    if(!cycle) for(int j:{0,rows}) {
        V3 p{};
        for(int i=0;i<n;++i) p+=get(i,j).p/n;
        for(int i=0;i<n;++i) {
            Finish s=paint(TAU*(i+.5f)/n,float(j)/rows);
            V3 a=get(i,j).p,b=get(i+1,j).p;
            m.tri(p,j?b:a,j?a:b,s.m,s.c);
        }
    }
}
auto solid(Finish f) {return [f](float,float){return f;};}

struct Cut {
    V3 p;
    float w,d;
    Cut(V3 p,float w,float d=0):p(p),w(w),d(d==0?w:d){}
};
Cut spline(std::span<const Cut> keys,float t) {
    int n=int(keys.size())-1;
    float f=saturate(t)*n;
    int i=std::min(int(f),n-1);
    float u=f-i;
    auto a=keys[std::max(0,i-1)], b=keys[i], c=keys[i+1], d=keys[std::min(n,i+2)];
    auto eval=[=](auto a,auto b,auto c,auto d){
        return b+((c-a)+((a*2-b*5+c*4-d)+((b-c)*3+d-a)*u)*u)*(.5f*u);
    };
    return {eval(a.p,b.p,c.p,d.p),eval(a.w,b.w,c.w,d.w),eval(a.d,b.d,c.d,d.d)};
}
// Vary both diameters along a cubic spine. Transport the broad axis
// through the elbow, heel or curl to keep the ridge on its outside.
void model(Mesh& m,Finish f,std::initializer_list<Cut> keys,V3 axis=X,int n=12,int steps=2) {
    struct Hoop {V3 p,w,d;};
    int rows=(int(keys.size())-1)*steps;
    std::vector<Hoop> hoops;
    for(int i=0;i<=rows;++i) {
        float t=float(i)/rows;
        Cut h=spline(keys,t);
        V3 along=normalize(spline(keys,t+.01f).p-spline(keys,t-.01f).p);
        V3 front=cross(axis,along);
        if(length2(front)<1e-6f) front=cross(fabsf(along.z)>.81f?Y:Z,along);
        front=normalize(front);
        axis=normalize(cross(along,front));
        hoops.push_back({h.p,h.w*axis,h.d*front});
    }
    carve(m,n,rows,[&](float a,float t){
        auto& h=hoops[int(t*rows+.5f)];
        return h.p+h.w*sinf(a)+h.d*cosf(a);
    },solid(f));
}
void boss(Mesh& m,Finish f,V3 p,V3 r,int n=12) {ellipsoid(m,p,r,f.m,n,n/2,f.c);}
void cord(Mesh& m,Finish f,const std::vector<Knot>& points,int n=7) {
    tube(m,points,f.m,n,f.c);
}
void fillet(Mesh& m,Finish f,V3 p,V3 axis,V3 left,float r,float g,int n=28,int sides=8) {
    V3 u=normalize(left),v=cross(normalize(axis),u);
    carve(m,sides,n,[=](float a,float t){
        return p+(u*cosf(TAU*t)+v*sinf(TAU*t))*(r+g*cosf(a))-axis*(g*sinf(a));
    },solid(f),true);
}
void leaf(Mesh& m,Finish f,V3 base,V3 tip,V3 face,float w,float arch,int n=7) {
    V3 v=normalize(tip-base), a=normalize(cross(v,face)), b=cross(a,v);
    // Lenticular section, with a folded edge and raised midrib.
    carve(m,8,n,[=](float u,float t) {
        float h=sinf(.012f+3.117f*powf(t,.84f));
        return mix(base,tip,t)+a*(w*h*sinf(u))+b*(arch*h*h+w*(.18f*cosf(u)-.41f*fabsf(sinf(u)))*h);
    },solid(f));
}
void rosette(Mesh& m,Finish f,V3 p,V3 normal,float r,int count=8) {
    V3 a=normalize(cross(normal,fabsf(normal.y)>.92f?X:Y)),b=cross(normal,a);
    fillet(m,f,p,normal,a,r*.93f,r*.085f);
    for(int i=0;i<count;++i) {
        V3 d=cosf(TAU*i/count)*a+sinf(TAU*i/count)*b;
        leaf(m,f,p,p+d*(r*.9f),normal,.21f*r,.16f*r,5);
    }
    boss(m,f,p+normal*(.1f*r),V3(.23f*r));
}

enum Hair { knot, curls, patriarch, braids, cropped, beard };
struct Drapery {
    bool bronze=false;
    Finish cloth=linen, sash=earth, edge=blue;
    float seed=0;
    bool woman=true;
    Finish skin() const {return bronze?Finish{BRONZE,0xb2ceda}:bare;}
    Finish pin() const {return bronze?polished:gilt;}
    Finish recess() const {return bronze?shade:Finish{MARBLE,0xb0794b};}
};

// The face is a single continuous relief from the chin over lips, alae,
// bridge and brows, ending under the parted hair. Dimensions in mm here.
// Local origin at the base of the chin, with the neck piercing the jaw.
Mesh portrait(Hair style,bool metal) {
    bool longhair=style==knot||style==braids;
    bool bearded=style==patriarch||style==beard;
    Finish skin=metal?Finish{BRONZE,0xbad9e6}:bare;
    Finish hair=metal?bronzeHair:bearded?Finish{MARBLE,0xb97540}:Finish{MARBLE,longhair?0xd99a64u:0xc08350u};
    Finish accent=metal?polished:gilt;
    Mesh h;
    const Cut skull[]={
        {{0,1,65},14,13},{{0,5,59},26,24},{{0,13,46},40,39},{{0,24,28},50,54},
        {{0,39,15},58,65},{{0,58,7},64,72},{{0,78,0},70,80},{{0,95,-2},71,80},
        {{0,113,-4},70,85},{{0,129,-6},70,88},{{0,156,-10},74,89},
        {{0,176,-12},71,85},{{0,201,-14},56,68},{{0,217,-14},33,43},{{0,222,-13},10,10}
    };
    auto face=[&](float x,float y){
        float d=fabsf(x);
        float eye=bell((d-32)/18);
        float z=7*bell((d-38)/23)*bell((y-79)/18); // malar plane
        z+=5.8f*bell((d-32)/24)*bell((y-115+.008f*sq(d-27))/7);
        z-=10.2f*eye*bell((y-101)/9);
        z+=bell(x/(8+.025f*(120-y)))*(7*bell((y-106)/25)+14*bell((y-83)/20)+20*bell((y-69)/8));
        z+=11*bell((d-11)/5)*bell((y-65)/5);
        z+=3*bell((d-4)/2)*bell((y-55)/7);
        z+=6*bell(x/24)*bell((y-41)/18);
        z+=6*bell(x/18)*bell((y-45-2*bell((d-5)/4))/2.8f);
        z+=7*bell(x/15)*bell((y-37)/3.8f);
        z-=3.8f*bell(x/19)*bell((y-41-.8f*bell(x/6))/1.65f);
        z-=3*bell((y-28)/5)*bell(x/14);
        return z;
    };
    int cols=metal?112:92;
    carve(h,cols,metal?92:76,[&](float a,float t) {
        Cut c=spline(skull,t);
        float b=a<PI?a:a-TAU;
        a=b-.46f*sinf(b);
        float x=c.w*sinf(a),z=c.p.z+c.d*cosf(a);
        z+=ramp(cosf(a)*2)*face(x,c.p.y);
        return V3{x,c.p.y,z};
    },solid(skin));

    for(float s:{-1.f,1.f}) {
        // Almond-shaped eye. A smooth lenticular inlay held by raised lids.
        Finish eye=metal?Finish{MARBLE,0x93836a}:Finish{MARBLE,0xfff8e5};
        V3 origin{s*30,100,67.6f};
        auto optic=[=](float u,float v){
            return origin+V3{s*u*15,1.35f*u+v*(4.7f-.7f*u*u),6.25f-4.65f*u-4.5f*u*u-1.7f*v*v};
        };
        Mesh oval;
        boss(oval,eye,{},{15,5.8f,6.1f},24);
        append(h,oval,translate(origin)*rotY(s*.29f)*rotZ(s*.07f));
        boss(h,metal?Finish{BRONZE,0x444139}:Finish{MARBLE,0x986944},
             origin+V3{-.55f*s,-.1f,5.55f},{4.7f,4.8f,1.53f},18);
        boss(h,black,origin+V3{-.6f*s,.15f,6.74f},{2.2f,2.3f,1},14);
        for(float v:{-1.f,1.f,1.83f}) {
            std::vector<Knot> lid;
            for(int i=0;i<=12;++i) {
                float u=i/6.f-1, curve=powf(std::max(0.f,1-u*u),.74f);
                V3 q=optic(u,0);
                q.y+=curve*v*(v>0?6.f:4.3f);
                q.z-=fabsf(v)>1.2f?1.85f:.15f;
                lid.push_back({q,1.44f+(v>1.5f?.3f:1.63f)*curve});
            }
            cord(h,skin,lid,9);
        }
        model(h,hair,{{{12*s,111,85},.6f},{{21*s,116,84},2.75f},{{34*s,118,77.1f},2.42f},
            {{46*s,116,67.75f},1.9f},{{52*s,113,60},.25f}},Y,8);
        boss(h,metal?shade:Finish{MARBLE,0x8f583c},{9*s,63,90.1f},{3.1f,1.52f,2.63f});
        boss(h,skin,{s*69,82,-7},{8,24,12});
        model(h,skin,{{{s*69,80,0},2},{{s*72,98,2},3},{{s*76,103,-7},3.8f},
            {{s*77,92,-18},4},{{s*78,74,-14},3.8f},{{s*73,63,-7},3}},X,8,3);
        if(longhair) {
            boss(h,accent,{s*75,62,-3},{4,4,4});
            fillet(h,accent,{s*76,53,-3},X,Y,8,1.6f,18);
            boss(h,accent,{s*76,43,-3},{3.6f,5.4f,3.6f});
        }
    }
    model(h,metal?Finish{BRONZE,0xad7777}:Finish{MARBLE,0xd18468},
        {{{-19,42,83},.25f},{{-8,41,87},1.21f},{{0,42,88},1.52f},{{8,41,87},1.21f},{{19,42,83},.25f}},Y,8);
    // Forehead, side locks, hair drawn back over the ear and coiled chignon.
    auto cap=[=](float a,float t) {
        float c=cosf(a),s=sinf(a);
        float line=106+57*c-9*bell((fabsf(s)-.91f)/.2f)-7*bell(s/.24f);
        float v=clamp((line-131)/100,-.52f,.52f),b=mix(asinf(v),1.555f,t);
        float height=line+(231-line)*(sinf(b)-v)/(1-v),k=cosf(b);
        float lobes=3.2f*sinf(21*a+1.9f*sinf(t*5)) + 1.7f*cosf(43*a-t*9)+3.4f*cosf(7*a+t*3);
        float w=(84+lobes)*k;
        return V3{w*s,height+.49f*lobes*k,(100+lobes)*c*k-15};
    };
    carve(h,105,21,cap,solid(hair));
    for(float s:{-1.f,1.f}) {
        for(int i=0;i<11;++i) {
            float u=i/10.f;
            float a=.13f+1.48f*u;
            V3 q=cap(a*s,0);
            V3 p=cap((a+.6f)*s,.28f);
            V3 l=cap((a+.39f)*s,.078f);
            V3 b=cap((a+.38f)*s,.0f);
            float w=longhair?9.1f:11.f;
            model(h,hair,{{p,w*.31f},{mix(p,q,.53f)+V3{6*s,6,7},w*.9f},
                {q+V3{3*s,-1,5},w},{b+V3{5*s,-6,1},w*.83f},{l,w*.3f}},X,8,2);
        }
        if(longhair) {
            model(h,hair,{{{s*71,140,24},9},{{s*77,117,23},10},{{s*70,93,18},7},
                {{s*68,79,23},4},{{s*64,72,20},1.6f}},X,8);
        }
    }
    if(longhair) {
        V3 centre{0,style==knot?108.f:88.f,-125};
        carve(h,70,20,[&](float a,float t){
            float b=(t-.5f)*3.101f,k=cosf(b)*(1+.09f*sinf(13*a+4*b)+.038f*cosf(20*a-4*b));
            return centre+V3{52*k*sinf(a),53*k*cosf(a),-50*sinf(b)};
        },solid(hair));
        fillet(h,accent,centre+Z*21,Z,Y,45,3.8f);
    }
    if(bearded) {
        boss(h,hair,{0,17,58},{54,43,37});
        for(int i=0;i<19;++i) {
            float a=(i-9)*.166f, x=sinf(a),z=cosf(a);
            float l=style==patriarch?37:11;
            V3 p{53*x,29+35*powf(fabsf(x),4),26+63*z};
            V3 q{44*x,-5-l*(z+.3f*sq(sinf(6*a))),61+34*z};
            model(h,hair,{{p,4},{p+V3{5*x,-10,4},8.3f},
                {mix(p,q,.57f)+V3{9*x,-1,10},8.7f},{q+V3{2,0,4},6.3f},{q+V3{-3,3,-4},2}},X,8);
        }
        for(float s:{-1.f,1.f})
            model(h,hair,{{{0,52,88},4},{{11*s,52,91},6},{{23*s,43,87},6},
                {{28*s,34,86},5},{{34*s,34,83},2}},Y,8);
    }
    std::vector<Knot> band;
    for(int i=0;i<=52;++i) {
        float a=TAU*(i%52)/52;
        V3 v=dir(a)*V3{85,0,96}+V3{0,136+43*cosf(a),-17};
        band.push_back({v,4});
        if((style==patriarch||style==cropped)&&i<52&&i%2==0)
            leaf(h,accent,v,v+18*dir(a+PI*.5f)+Y*(17+8*sinf(a*13)),dir(a),6,3,5);
    }
    cord(h,accent,band,8);
    Mesh out;
    append(out,h,scale(V3{longhair?.000974f:.00104f,.001f,.001f}));
    return out;
}

enum Gesture { open, cup, grasp, pointUp, drape };

// +Z runs from the wrist to the fingertips, +Y is the palm side. The
// little finger bends first, the index is left free to mark the cadence.
Mesh hand(const Drapery& d,Gesture act,float side) {
    bool rich=d.bronze;
    Mesh h;
    int n=rich?20:9,k=rich?3:1;
    Finish f=rich?polished:d.skin();
    float pad=act==cup?.0052f:0.f;
    // The extensor tendons rise out of the back of the hand in low relief,
    // merging into the knuckles. Fan across the hand from a narrow wrist.
    const Cut metacarpals[]={{{0,0,-.023f},.026f,.016f},{{0,0,0},.029f,.019f},
        {{-.002f,.0004f+.45f*pad,.025f},.034f,.0185f},{{-.002f,.001f+pad,.054f},.04f,.0165f},
        {{.002f,.001f+pad,.078f},.042f,.014f},{{.003f,.001f+pad,.09f},.035f,.0095f}};
    carve(h,rich?84:22,rich?25:11,[&](float a,float t){
        Cut section=spline(metacarpals,t);
        float x=sinf(a), y=cosf(a);
        float rise=.0014f*(1-cosf(12.7f*x))*bell((t-.66f)/.236f)*ramp(1.7f*y);
        float flesh=.009f*bell((t-.537f)/.256f)*ramp(1.58f*x);
        return section.p+V3{(section.w+flesh)*x,-section.d*y-rise,0};
    },solid(f));
    model(h,f,{{{.008f,.007f,.002f},.013f},{{.018f,.012f,.03f},.022f,.013f},
        {{.021f,.011f,.048f},.02f,.011f},{{.023f,.006f,.06f},.013f}},X,n,k+1);
    bool closed=act==grasp||act==drape;
    for(int i=0;i<4;++i) {
        float l[]={.072f,.082f,.076f,.06f},r[]={.0097f,.01f,.009f,.0082f};
        float x=.031f-i*.0197f;
        float bend=act==cup?.18f:act==open?.25f+.081f*i:closed?.84f:!i?.08f:1.03f;
        float spread=closed?0:(act==open?.135f:.113f)*(1.65f-i);
        float roll=act==cup?.02f*i:closed?.47f:.027f*i;
        V3 base{x,-.001f+pad,.082f-(i>1?.004f*(i-1):0)};
        auto axis=[=](float a){return normalize(V3{spread,sinf(a),cosf(a)});};
        V3 a=base+axis(roll)*(.45f*l[i]);
        V3 b=a+axis(roll+bend)*(.32f*l[i]);
        V3 v=axis(roll+2*bend),c=b+v*(.23f*l[i]);
        if(act==cup) {
            // Finger pads cradle the underside of the phiale.
            a.y=.0092f+.0007f*i;
            b.y=.0101f+.00088f*i;
            c.y=.019f+.0011f*i;
            c.z-=.0028f;
            if(i==3) {c.z-=.0035f;c.y-=.0035f;}
            v=normalize(c-b);
        }
        float g=r[i];
        model(h,f,{{base-Z*.015f,1.08f*g},{base,1.06f*g},
            {mix(base,a,.66f),g*.91f},{a,g*.98f},{mix(a,b,.53f),g*.8f},
            {b,g*.84f},{mix(b,c,.54f),g*.75f},{c-v*.002f,g*.68f},{c+v*.003f,g*.23f}},X,n,k);
        if(rich) {
            V3 back=normalize(cross(X,v));
            model(h,cast,{{c-v*.012f+back*(g*.71f),.0029f,.00065f},
                {c-v*.007f+back*(g*.735f),.0045f,.0011f},
                {c-v*.002f+back*(g*.66f),.0035f,.00045f}},X,10);
        }
    }
    V3 b=closed?V3{.037f,.042f,.061f}:V3{.054f,.025f,.056f};
    V3 c=closed?V3{.021f,.053f,.079f}:V3{.058f,.035f,.08f};
    V3 e=closed?V3{.005f,.049f,.097f}:V3{.055f,.041f,.098f};
    if(act==cup) {
        b={.057f,.012f,.043f}; c={.074f,.0155f,.063f}; e={.089f,.0205f,.079f};
        model(h,f,{{{.012f,.009f,.013f},.009f},{{.03f,.01f,.037f},.017f,.011f},
            {{.051f,.011f,.048f},.012f,.008f},{{.067f,.015f,.054f},.007f,.006f}},X,n,k);
        if(rich) {
            V3 back=normalize(cross(e-c,Y));
            model(h,cast,{{mix(c,e,.46f)-back*.0097f,.0032f,.0011f},
                {mix(c,e,.7f)-back*.0105f,.0054f,.0014f},{e-back*.0076f,.0044f,.0011f}},Y,10);
        }
    }
    model(h,f,{{{.022f,.004f,.012f},.011f},{{.03f,.009f,.031f},.017f},
        {b,.013f},{mix(b,c,.42f),.0115f},{c,.0119f},{mix(c,e,.62f),.0104f},
        {e,.008f},{e+.004f*normalize(e-c),.003f}},X,n,k+1);
    Mesh out;
    append(out,h,scale({side,1,1}));
    return out;
}
Affine palm(V3 wrist,V3 toward,V3 inward) {
    V3 z=normalize(toward),x=normalize(cross(inward,z));
    return {x,cross(z,x),z,wrist};
}

void arm(Mesh& m,const Drapery& d,float side,V3 shoulder,V3 elbow,Affine handPose,Gesture act) {
    V3 wrist=handPose.p;
    V3 a=normalize(elbow-shoulder),b=normalize(wrist-elbow);
    V3 away=normalize(a-b);
    float sex=d.woman?1:1.13f;
    // Continuous deltoid, triceps, olecranon, flexor mass and ulna.
    model(m,d.skin(),{{shoulder-a*.051f,.035f,.038f},
        {shoulder-a*.024f,.058f*sex,.062f*sex},{shoulder+a*.022f,.061f*sex,.066f*sex},
        {mix(shoulder,elbow,.28f),.053f*sex,.055f*sex},
        {mix(shoulder,elbow,.48f)-away*.004f,.046f*sex,.053f*sex},
        {mix(shoulder,elbow,.69f),.041f*sex,.046f*sex},
        {elbow-.042f*a,.037f*sex,.039f*sex},{elbow,.037f*sex,.037f*sex},
        {elbow+.046f*b,.04f*sex,.043f*sex},{mix(elbow,wrist,.37f),.039f*sex,.041f*sex},
        {mix(elbow,wrist,.61f),.031f*sex,.033f*sex},
        {mix(elbow,wrist,.84f),.026f*sex,.023f*sex},{wrist,.0275f,.021f},
        {wrist+handPose.z*.019f,.024f,.016f}},normalize(cross(a,b)),d.bronze?38:21,d.bronze?4:2);
    if(d.bronze) {
        for(int i=0;i<2;++i) {
            V3 u=normalize(cross(b,fabsf(b.y)>.77f?Z:Y));
            fillet(m,i?d.pin():shade,wrist-b*(.052f-.009f*i),b,u,.0306f,.0047f,42);
        }
    }
    append(m,hand(d,act,side),handPose);
}

void sandal(Mesh& body,const Drapery& d,V3 p,float yaw,float side) {
    Mesh f;
    Finish sole=d.bronze?shade:Finish{MARBLE,0xb08050};
    const Cut last[]={{{0,.014f,-.05f},.012f,.0035f},{{0,.015f,-.036f},.031f,.0074f},
        {{0,.012f,0},.036f,.009f},{{0,.012f,.081f},.034f,.01f},{{0,.012f,.138f},.048f,.01f},
        {{-.008f,.014f,.177f},.048f,.011f},{{-.019f,.015f,.207f},.028f,.008f},{{-.022f,.015f,.215f},.009f,.006f}};
    carve(f,18,20,[&](float a,float t){
        Cut c=spline(last,t);
        auto shape=[](float x){return copysignf(powf(fabsf(x),.36f),x);};
        return c.p+X*(shape(sinf(a))*c.w)-Y*(shape(cosf(a))*c.d+.0027f);
    },solid(sole));
    model(f,d.skin(),{{{0,.037f,-.035f},.017f},{{0,.045f,-.021f},.029f,.035f},
        {{0,.052f,.019f},.033f,.041f},{{0,.049f,.055f},.035f,.032f},
        {{-.002f,.037f,.096f},.038f,.023f},{{-.002f,.033f,.133f},.046f,.019f},
        {{-.002f,.029f,.162f},.039f,.014f}},X,18);
    for(int i=0;i<5;++i) {
        float x=-.033f+i*.0172f,r=.0117f-.00108f*i;
        model(f,d.skin(),{{{x,.03f,.143f},r},{{x,.029f,.164f},r},
            {{x-.005f,.028f,.194f-i*.006f},r*.87f},{{x-.006f,.028f,.202f-i*.006f},r*.44f}},X,9,1);
    }
    for(float s:{-1.f,1.f}) {
        model(f,sole,{{{.043f*s,.012f,.122f},.007f},{{.043f*s,.039f,.117f},.009f,.0035f},
            {{.018f*s,.062f,.103f},.009f,.0035f},{{-.027f*s,.087f,.054f},.008f,.004f},
            {{-.033f*s,.065f,-.018f},.005f}},Z,8);
    }
    model(f,sole,{{{-.021f,.019f,.167f},.005f},{{-.02f,.05f,.136f},.005f},
        {{0,.072f,.086f},.007f}},X,8);
    boss(f,d.pin(),{0,.073f,.084f},V3(.0083f));
    append(body,f,translate(p)*rotY(yaw)*scale({side,1,1}));
}

void leg(Mesh& m,const Drapery& d,V3 hip,V3 knee,V3 foot,float yaw,float s) {
    V3 ankle=foot+.082f*Y;
    V3 a=normalize(knee-hip),b=normalize(ankle-knee),ridge=dir(yaw);
    model(m,d.skin(),{{hip,.083f},{hip+.095f*a,.096f,.101f},{mix(hip,knee,.55f),.078f,.084f},
        {knee-.064f*a,.055f,.064f},{knee+ridge*.008f,.049f,.056f},
        {knee+b*.055f,.043f,.05f},{mix(knee,ankle,.36f)-.012f*ridge,.053f,.063f},
        {mix(knee,ankle,.62f)-.009f*ridge,.044f,.05f},{ankle-.052f*b,.026f,.034f},
        {ankle,.033f,.034f},{ankle-.035f*Y,.026f}},X,18,2);
    sandal(m,d,foot,yaw,s);
}

// Long chiton and shorter working dress. Folds bunch up at the girdle,
// split at the hips, deflect around the advancing knee and gain amplitude
// again where the free edge pools over the sandal.
void skirt(Mesh& m,const Drapery& d,V3 hip,V3 knee1,V3 knee2,V3 toe1,V3 toe2,float hem,float wind=0) {
    bool shortDress=hem>.25f;
    int rows=d.bronze?54:36,cols=d.bronze?184:112;
    auto cloth=[&](float a,float t){
        float x=sinf(a),z=cosf(a),h=sinf(3*a+d.seed);
        float y=mix(hem,hip.y+.141f,t)+(shortDress?.038f:.021f)*(1-t)*(h+.58f*cosf(7*a));
        float u=ramp((hip.y-y)/.42f),v=ramp((.55f-y)/.46f);
        V3 p=mix(mix(hip,knee1,u),toe1,v),q=mix(mix(hip,knee2,u),toe2,v);
        V3 c=(p+q)*.5f;
        float w=mix(.171f,.105f,u)+.58f*fabsf(q.x-p.x)+.027f*(1-t);
        float r=mix(.14f,.115f,u)+.29f*fabsf(q.z-p.z)+.02f*(1-t);
        float waist=ramp((y-hip.y+.038f)/.166f);
        w-=.039f*waist;
        r-=.031f*waist;
        float phi=a+.09f*sinf(2*a+t*3+d.seed)+.042f*cosf(a*4+t*3)+.51f*wind*t;
        float pressure=1-.69f*bell((y-.508f)/.19f)*ramp(z)*(.6f+.4f*x);
        float fold=(.012f*cosf(13*phi)+.007f*sinf(18*a+.72f*cosf(t*4+5*a))+
            .0057f*cosf(8*a-2*t+d.seed)+.0044f*sinf(27*phi))*(1.4f-t*.79f)*pressure;
        fold+=.009f*sinf(33*t+a*3)*bell((t-.83f)/.112f);
        float trail=wind*sq(1-t);
        float shift=.48f*(q.z-p.z)*x;
        return V3{c.x+(w+fold)*x+trail,y+.22f*fabsf(trail)*(1+x*signNZ(wind)),
            c.z+(r+fold)*z+shift+.02f*v};
    };
    carve(m,cols,rows,cloth,[=](float a,float t){
        if(t<.092f&&t>.043f) return d.edge;
        if(t<.035f) return d.sash;
        if(!d.bronze&&t<.133f&&cosf(20*a)>.24f) return d.edge;
        return d.cloth;
    });
    std::vector<Knot> selvedge;
    for(int i=0;i<=cols;++i) selvedge.push_back({cloth(TAU*(i%cols)/cols,0),.0046f});
    cord(m,d.sash,selvedge);
}

// Coordinates of the torso refer to a 1.73 m standing figure. A hinge
// through the hips lets the chest move independently above a seated lap.
constexpr V3 hips{0,.915f,0};
V3 clavicle(float s) { return {s*.183f,1.404f-s*.013f,.006f}; }
void bodice(Mesh& m,const Drapery& d,Affine a) {
    Mesh b;
    const Cut chest[]={{{0,.915f,0},.143f,.114f},{{0,.99f,0},.147f,.114f},
        {{.006f,1.06f,.002f},.132f,.11f},{{.008f,1.084f,.001f},.153f,.135f},
        {{.01f,1.128f,0},.158f,.139f},{{.007f,1.19f,-.004f},.151f,.116f},
        {{0,1.251f,0},.171f,.125f},{{0,1.318f,.007f},.168f,.133f},
        {{0,1.376f,0},.177f,.113f},{{0,1.422f,-.004f},.198f,.081f},
        {{0,1.451f,-.009f},.178f,.056f},{{0,1.454f,-.014f},.089f,.04f}};
    int cols=d.bronze?150:85;
    auto torso=[&](float a,float t) {
        Cut c=spline(chest,t);
        float x=sinf(a),z=cosf(a),u=c.p.y, k=ramp((u-1.1f)*3.5f);
        float phi=a+.093f*sinf(2*a+6*t+d.seed)+.085f*sinf(4*a)*k;
        float cloth=.008f*sinf(14*phi)+.0038f*sinf(24*phi+3*t)+.005f*cosf(8*a+t*5);
        float patch=bell((u-1.282f)/.072f)*ramp(z*3);
        float chest=(d.woman?.037f:.014f)*patch*bell((fabsf(x)-.42f)/.44f);
        float pleats=.009f*sinf(96*u-3*x+d.seed)*bell((u-1.108f)/.067f);
        float cowl=.007f*sinf(86*u-6*x*x)*k*ramp(1.15f*z)*bell(x/.56f);
        float r=cloth*(1-.72f*patch)+pleats+cowl;
        return c.p+V3{x*(c.w+r+(d.woman?0:.02f)*k),
            -x*.013f*k-ramp((t-.74f)/.26f)*(.068f*sq(z)*ramp(1.7f*z)-.012f),
            z*(c.d+r)+chest};
    };
    carve(b,cols,d.bronze?65:37,torso,[&](float,float t){
        return t>.945f?d.edge:d.cloth;
    });
    model(b,d.skin(),{{{0,1.364f,0},.108f,.077f},{{0,1.42f,-.008f},.09f,.066f},
        {{0,1.47f,-.009f},.054f,.052f},{{0,1.52f,-.005f},.055f,.055f},
        {{0,1.566f,0},.058f,.055f}},X,28,3);
    for(float s:{-1.f,1.f}) {
        model(b,d.skin(),{{{.044f*s,1.53f,-.013f},.013f},{{.049f*s,1.489f,.009f},.015f},
            {{.078f*s,1.446f,.022f},.014f},{{.142f*s,1.418f,0},.018f}},X,9);
        V3 p=clavicle(s)+V3{-.035f*s,.047f,.046f};
        boss(b,d.edge,p,{.034f,.016f,.034f});
        rosette(b,d.pin(),p+V3{0,.011f,.013f},normalize(Y+Z),.027f);
    }
    carve(b,80,6,[&](float a,float t) {
        float r=.005f*sinf(PI*t)+.003f*cosf(4*PI*t);
        return V3{.004f+(.151f+r)*sinf(a),1.025f+.036f*t+.008f*sinf(a-.9f),(.124f+r)*cosf(a)};
    },[&](float,float t){return t<.25f||t>.75f?d.pin():d.sash;});
    append(m,b,a);
}

// Himation caught high on one shoulder, passing under the other arm
// and falling in nested hanging arcs across the thighs.
void wrap(Mesh& m,const Drapery& d,float side,float drop) {
    auto mantle=[=](float a,float t) {
        float x=sinf(a),z=cosf(a),u=x*side;
        float top=1.227f+.234f*u+.013f*z;
        float bottom=drop+.23f*u+.12f*sq(u)-.071f*z;
        float y=mix(bottom,top,t)+.082f*sq(x)*sinf(PI*t);
        float k=ramp((y-1.14f)/.292f);
        float notch=bell((y-1.063f)/.12f);
        float wave=23*t-3.6f*u-2.84f*sq(x)+1.74f*sinf(5*t+a);
        float r=.011f*sinf(wave)-.0066f*cosf(2*wave)+.006f*sinf(3*a+17*t);
        r+=.0033f*cosf(a*12+t*4);
        r=r*(1-.57f*k)-.045f*ramp((t-.955f)*22);
        return V3{x*(.26f-.064f*notch-.109f*k+r)-.007f*side*(1-t),
            y+.012f*cosf(2*a+d.seed)*(1-t)-.025f*ramp((t-.955f)*22),
            z*(.209f-.063f*notch-.064f*k+r)+.044f*(1-t)+.055f*k*ramp(z)};
    };
    int n=d.bronze?172:82;
    carve(m,n,d.bronze?54:32,mantle,[=](float,float t) {
        return t<.029f||t>.938f?d.edge:d.sash;
    });
    for(float t:{0.f,.949f}) {
        std::vector<Knot> edge;
        for(int i=0;i<=n;++i) edge.push_back({mantle(TAU*(i%n)/n,t),.006f});
        cord(m,d.edge,edge);
    }
}

// A shallow libation bowl raised from sheet bronze. The central conical
// dimple is continuous with the underside. Fluting dies away just before
// the rolled mouth and the narrow gilded string below it.
void phiale(Mesh& m,V3 p,float radius) {
    const Cut rim[]={{{0,-.008f,0},.002f},{{0,-.009f,0},.01f},{{0,-.016f,0},.019f},
        {{0,-.035f,0},.03f},{{0,-.04f,0},.043f},{{0,-.036f,0},.067f},{{0,-.026f,0},.092f},
        {{0,-.011f,0},.115f},{{0,.012f,0},.141f},{{0,.021f,0},.149f},
        {{0,.025f,0},.1495f},{{0,.032f,0},.152f},{{0,.036f,0},.158f},
        {{0,.04f,0},.16f},{{0,.043f,0},.159f},{{0,.044f,0},.154f},
        {{0,.04f,0},.15f},{{0,.034f,0},.149f},{{0,.025f,0},.145f},
        {{0,.014f,0},.137f},{{0,-.008f,0},.112f},{{0,-.021f,0},.09f},
        {{0,-.031f,0},.066f},{{0,-.034f,0},.044f},{{0,-.031f,0},.034f},
        {{0,-.011f,0},.024f},{{0,-.004f,0},.014f},{{0,-.002f,0},.002f}};
    Mesh bowl;
    carve(bowl,256,81,[&](float a,float t) {
        Cut h=spline(rim,t);
        float petal=.0047f*sq(.5f+.5f*cosf(24*a))*bell((h.w-.095f)/.043f)*ramp((.149f-h.w)*110);
        return h.p+dir(a)*(h.w+.72f*petal)-Y*petal;
    },[](float,float t){
        if(fabsf(t-.464f)<.031f||fabsf(t-.391f)<.01f) return gilt;
        return t>.33f&&t<.69f?polished:cast;
    });
    for(int i=0;i<48;++i) {
        float a=TAU*i/48;
        leaf(bowl,polished,dir(a)*.139f+Y*.01f,dir(a)*.1495f+Y*.022f,
            normalize(dir(a)-Y),.0045f,.0017f,6);
    }
    fillet(bowl,gilt,Y*.022f,Y,X,.1492f,.0018f,120);
    append(m,bowl,translate(p)*scale(radius/.16f)*rotX(.015f));
}
void spray(Mesh& m,V3 inHand,float height,int count) {
    auto stem=[&](float t) {
        return inHand+V3{.058f*t+.034f*sq(t),height*t,.049f*t+.014f*sinf(6*t)};
    };
    std::vector<Knot> axis;
    for(int i=-5;i<=19;++i) axis.push_back({stem(i/19.f),.012f-.009f*i/19});
    cord(m,cast,axis,10);
    for(int i=0;i<count;++i) {
        float u=(i+.5f)/count,t=.24f+.69f*u;
        V3 p=stem(t),d=dir(i*2.4f);
        V3 v=(.154f-.094f*u)*d+(.135f+.056f*u)*Y;
        V3 b=p+v*.34f-Y*.015f;
        model(m,cast,{{p,.004f},{b,.0032f},{p+v,.002f}},X,8);
        for(int j=0;j<5;++j) {
            V3 q=mix(b,p+v,j*.25f);
            V3 end=q+normalize(d+1.2f*Y+(j%2?1.f:-1.f)*cross(d,Y)*.96f)*.102f;
            leaf(m,(i+j)%5?cast:polished,q,end,normalize(Z+d*.56f+X*(.4f*sinf(i+j))),.012f,.008f);
            if(!j&&i%2) {
                model(m,shade,{{q,.002f},{q-Y*.016f,.002f}},X,7);
                boss(m,shade,q-Y*.026f,{.009f,.015f,.009f});
            }
        }
    }
}

void checkGable(std::string_view label,Affine pose,std::span<const Tri> triangles) {
    // The clearance test includes the carved profile of every face, not
    // just its bounding box. The raking soffit limits X as well as Y.
    float ceiling=1,back=1,front=1,low=1;
    for(const auto& tri:triangles) for(V3 v:{tri.a,tri.a+tri.e1,tri.a+tri.e2}) {
        V3 p=point(pose,v);
        ceiling=std::min(ceiling,temple::soffit(p.x)-p.y);
        low=std::min(low,p.y);
        back=std::min(back,p.z+temple::depth*.5f);
        front=std::min(front,temple::depth*.5f-p.z);
    }
    if(std::min({ceiling,back,front,low})<-.002f)
        throw std::logic_error(std::string(label)+" exceeds the clear pediment section");
}

struct Studio {
    World& w;
    struct Bust {MeshId id;size_t start,count;};
    std::map<std::pair<Hair,bool>,Bust> faces;
    void put(std::string_view label,Mesh&& m,Affine pose) {
        w.s.place(w.s.addMesh(label,std::move(m)),pose);
    }
    void head(std::string_view label,Affine base,Hair hair,bool metal,float yaw,float nod,float cant) {
        auto key=std::make_pair(hair,metal);
        if(!faces.contains(key)) {
            size_t start=w.s.tris.size();
            MeshId id=w.s.addMesh("portrait",portrait(hair,metal));
            faces.emplace(key,Bust{id,start,w.s.tris.size()-start});
        }
        Affine pos=base*translate({0,1.524f,-.003f})*rotY(yaw)*rotZ(cant)*rotX(nod)*translate({0,-.036f,0});
        auto& b=faces.at(key);
        if(!metal) checkGable(label,inverse(temple::pediment(label.starts_with("sculpture.east")))*pos,
            std::span<const Tri>(w.s.tris).subspan(b.start,b.count));
        w.s.place(b.id,pos,INHERIT,WHITE,{},label);
    }
    void view(std::string name,Affine base,V3 eye,V3 focus,float f,int light=1) {
        w.view("sculpture-"+name,point(base,eye),point(base,focus),f,light);
    }
};

void pedestal(Studio& t,Affine place,bool first,float h) {
    Mesh m;
    float w=first?.744f:.816f;
    ashlar(m,{0,.051f,0},{w+.25f,.132f,w+.22f},LIMESTONE,771,.014f,0xd2be9d);
    block(m,{0,.144f,0},{w+.125f,.054f,w+.11f},MARBLE,.01f);
    block(m,{0,.179f,0},{w+.065f,.016f,w+.05f},MARBLE,.004f,0xbb9980);
    ashlar(m,{0,(.187f+h-.16f)*.5f,0},{w,h-.347f,w-.016f},MARBLE,first?887:888,.011f,0xe5d8c5);
    block(m,{0,h-.145f,0},{w+.043f,.03f,w+.025f},MARBLE,.006f);
    block(m,{0,h-.104f,0},{w+.112f,.052f,w+.095f},MARBLE,.008f);
    block(m,{0,h-.071f,.01f},{w-.072f,.014f,w-.11f},BRONZE,.004f,shade.c);
    block(m,{0,h-.036f,.01f},{w-.105f,.056f,w-.145f},BRONZE,.008f,cast.c);
    block(m,{0,h-.004f,.01f},{w-.122f,.008f,w-.16f},BRONZE,.003f,shade.c);
    // Bronze plate seated into a rebate under the feet. Buried portions
    // of four cast tenons are left continuous with the visible heads.
    for(float x:{-1.f,1.f}) for(float z:{-1.f,1.f}) {
        V3 p{x*(w*.5f-.097f),h,.01f+z*(w*.5f-.12f)};
        post(m,p-.139f*Y,p+Y*.0035f,.012f,.016f,BRONZE,14,.003f,polished.c);
    }
    t.put(first?"sculpture.libation.base":"sculpture.spray.base",std::move(m),place);
    auto p=place.p;
    t.w.occupy(p.x-.8f,p.z-.8f,p.x+.8f,p.z+.8f);
}

constexpr V3 offering{101,86.1f,-76};
void offerings(Studio& t) {
    constexpr float h=.925f;
    V3 wrist{-.207f,1.117f,.425f};
    Affine bearing=translate(wrist)*rotY(.098f);
    V3 middle=point(bearing,{0,.058f,.092f});
    Affine pose=translate(offering)*rotY(2.285f)*translate(-middle);
    pedestal(t,pose*translate(-Y*h),true,h);
    Mesh m;
    Drapery d{true,cast,Finish{BRONZE,0x7c9ab7},shade,.42f};
    V3 l{-.094f,.493f,.025f}, r{.109f,.513f,.101f},
        a{-.115f,0,.004f}, b{.127f,0,-.085f};
    leg(m,d,hips-X*.067f,l,a,-.21f,-1);
    leg(m,d,hips+X*.067f,r,b,.39f,1);
    skirt(m,d,hips,l,r,a,b,.098f);
    bodice(m,d,{});
    wrap(m,d,1,.433f);
    arm(m,d,-1,clavicle(-1),{-.26f,1.115f,.119f},bearing,cup);
    arm(m,d,1,clavicle(1),{.243f,1.096f,-.047f},palm({.198f,.889f,.113f},{-.64f,.38f,.62f},-Z),drape);
    t.put("sculpture.libation",std::move(m),pose);
    t.head("sculpture.libation",pose,knot,true,-.315f,.113f,-.041f);
    Mesh vessel;
    phiale(vessel,middle,.16f);
    t.put("sculpture.libation.phiale",std::move(vessel),pose);
    t.view("libation-face",pose,{-.65f,.72f,4.61f},{0,.402f,.064f},36);
    t.view("libation-oblique",pose,{-3.79f,.46f,1.32f},{0,.412f,.103f},41);
    t.view("libation-join",pose,{-.471f,.376f,.974f},{0,.002f,0},31);
    t.view("libation-detail",pose,{-.965f,1.255f,.895f},{-.21f,1.159f,.453f},18);
    t.view("libation-portrait",pose,{-.94f,1.584f,1.031f},{0,1.366f,.1f},35);
    t.view("libation-under",pose,{-.643f,.852f,.646f},{-.201f,1.125f,.47f},25);
    t.view("libation-reverse",pose,{1.17f,1.17f,-1.39f},{0,1.071f,0},49);
    for(int frame:{1260,1295})
        t.w.s.addCamera("sculpture-libation-"+std::to_string(frame),sampleFilm(frame));
    Camera close{{103.46f,85.94f,-74.30f},{100.96f,86.095f,-75.95f}};
    close.aperture=.016f;close.focus=3;close.vfov=6.44f;close.lighting=10;
    t.w.s.addCamera("sculpture-libation-macro",close);

    constexpr float high=.832f;
    Affine base=translate({110,84,-84})*rotY(-.26f);
    pedestal(t,base,false,high);
    pose=base*translate(Y*high)*scale(1.048f);
    Drapery youth{true,Finish{BRONZE,0x99b4b9},shade,polished,4.14f,false};
    Mesh second;
    l={-.125f,.515f,.089f};r={.095f,.498f,.02f};
    a={-.155f,0,-.102f};b={.117f,0,.071f};
    leg(second,youth,hips-X*.064f,l,a,-.46f,-1);
    leg(second,youth,hips+X*.064f,r,b,.223f,1);
    skirt(second,youth,hips,l,r,a,b,.562f);
    bodice(second,youth,{});
    V3 grip{.255f,1.278f,.261f};
    Affine branch=palm(grip,{0,.047f,1},-X);
    arm(second,youth,1,clavicle(1),{.293f,1.122f,.047f},branch,grasp);
    arm(second,youth,-1,clavicle(-1),{-.261f,1.119f,-.01f},
        palm({-.137f,1.24f,.158f},{.956f,.26f,.193f},-Z),open);
    t.put("sculpture.spray",std::move(second),pose);
    t.head("sculpture.spray",pose,cropped,true,.373f,-.029f,.074f);
    Mesh branchwork;
    spray(branchwork,point(branch,{0,.023f,.109f}),.76f,10);
    t.put("sculpture.spray.olive",std::move(branchwork),pose);
    t.view("spray-face",pose,{-.73f,.54f,4.86f},{0,.688f,0},40);
    t.view("spray-oblique",pose,{3.66f,.83f,-1.52f},{0,.64f,.097f},46);
    t.view("spray-join",pose,{.519f,.422f,.994f},{0,.052f,0},36);
    t.view("spray-detail",pose,{-.25f,1.572f,1.591f},{.123f,1.602f,.274f},57);
    t.view("spray-grip",pose,{-.358f,1.305f,.766f},{.226f,1.291f,.313f},25);
    t.view("spray-reverse",pose,{-1.169f,.828f,-1.728f},{0,.993f,.043f},49);
}


// Stone seats retain a turned profile, tenons, a framed back, foot rail
// and shoulder-high crests. Set the haunches into a carved cushion.
void seat(Mesh& m,bool high) {
    float width=high?.276f:.215f,front=.177f;
    Finish f=high?earth:linen;
    for(float s:{-1.f,1.f}) {
        for(float z:{-.159f,front}) {
            V3 p{width*s,0,z};
            lathe(m,p,{{0,.039f},{.009f,.043f},{.029f,.044f},{.036f,.035f},
                {.044f,.036f},{.06f,.029f},{.273f,.037f},{.29f,.046f},{.324f,.046f},{.341f,.037f}},
                f.m,14,f.c);
            for(float y:{.046f,.289f})fillet(m,high?gilt:earth,p+y*Y,Y,X,.036f,.006f,14,6);
            if(high||z<0) {
                float h=z<0?(high?1.028f:.735f):.694f;
                post(m,p+Y*.389f,p+h*Y,.034f,.024f,f.m,12,.004f,f.c);
                if(high) {
                    lathe(m,p+Y*h,{{-.021f,.029f},{-.004f,.036f},{.003f,.036f},
                        {.011f,.022f},{.031f,.031f},{.052f,.019f},{.065f,.002f}},GOLD,12);
                }
            }
        }
        beam(m,{s*width,.134f,-.16f},{s*width,.134f,front},.031f,.041f,MARBLE,.005f);
        if(high) {
            beam(m,{s*width,.65f,-.179f},{s*width,.65f,.222f},.072f,.053f,MARBLE,.008f);
            leaf(m,gilt,{s*width,.532f,.204f},{s*width,.632f,.231f},Z,.023f,.014f);
        }
    }
    beam(m,{-width,.147f,-.16f},{width,.147f,-.16f},.04f,.034f,MARBLE,.005f);
    block(m,{0,.361f,.008f},{2*width+.084f,.075f,.447f},MARBLE,.007f,0xe6ceaf);
    block(m,{0,.410f,.009f},{2*width+.058f,.045f,.425f},high?RED_PAINT:MARBLE,.016f);
    float h=high?.955f:.669f;
    block(m,{0,h,-.163f},{2*width+.041f,.113f,.053f},MARBLE,.011f);
    if(high) {
        block(m,{0,h-.269f,-.168f},{2*width-.031f,.451f,.036f},RED_PAINT,.005f);
        for(float s:{-1.f,1.f}) rosette(m,gilt,{s*(width-.049f),h,-.135f},Z,.041f);
    }
}

void foldedLap(Mesh& m,const Drapery& d,float slant) {
    // Continuous hem, shins, knees and lap. The cloth passes round the
    // seat and hollows between the two knees in low radial swags.
    const Cut knees[]={{{0,.071f,.281f},.236f,.175f},{{0,.094f,.279f},.239f,.177f},
        {{0,.192f,.293f},.213f,.149f},{{0,.348f,.304f},.192f,.119f},
        {{0,.459f,.31f},.201f,.122f},{{0,.513f,.259f},.204f,.159f},
        {{0,.556f,.166f},.192f,.196f},{{0,.601f,.051f},.178f,.204f},
        {{0,.643f,.013f},.173f,.158f},{{0,.675f,.011f},.159f,.134f}};
    auto get=[&](float a,float t) {
        Cut h=spline(knees,t);
        float x=sinf(a),z=cosf(a),k=ramp((t-.39f)/.20f), slope=slant*x*(1-t);
        float phi=a+.076f*sinf(2*a+3*t);
        float fold=(.012f*cosf(12*phi)+.008f*sinf(21*phi+3*t)+.009f*cosf(a*5))*(1-.58f*k);
        float swag=.013f*sinf(31*t-5*x*x+1.29f*x)*ramp(1.82f*z)*bell(x/.63f);
        float bend=.026f*ramp(2*z)*bell(x/.4f)*bell((t-.55f)/.4f);
        return h.p+V3{(h.w+fold)*x,.015f*sinf(a*3+1)*(1-t)+slope+swag*k-bend*k,
            (h.d+fold)*z+slope+swag*(1-k)-bend};
    };
    carve(m,120,54,get,[&](float a,float t){
        if(t<.061f||t>.893f) return d.edge;
        if(t<.096f&&cosf(24*a)>0) return linen;
        return d.sash;
    });
    // A second length over the thighs. The back of the cloth rests on
    // the chair while its front edge falls obliquely across both knees.
    const Cut thighs[]={{{0,.421f,.148f},.212f,.227f},
        {{0,.455f,.138f},.217f,.264f},{{0,.515f,.122f},.212f,.271f},
        {{0,.607f,.073f},.191f,.229f},{{0,.665f,0},.172f,.142f}};
    carve(m,84,19,[&](float a,float t){
        Cut c=spline(thighs,t);
        float fold=.009f*sinf(a*11+3*t)+.007f*sinf(26*t+4*sinf(a));
        return c.p+V3{(c.w+fold)*sinf(a),.042f*sinf(a)*(1-t),cosf(a)*(c.d+fold)};
    },[&](float,float t){return t<.07f?d.edge:d.sash;});
}

struct Group {
    Studio& t;
    bool east;
    std::string label;
    Affine base() const {return temple::pediment(east);}
    void make(Mesh&& m,Affine pose={}) const {
        checkGable(label,pose,m.tris);
        t.put(label,std::move(m),base()*pose);
    }
    // Individual marble bedding slabs with clipped corners, eased front
    // arris and small variations in dressing. Contact plane at y=0.
    void shoe(float l,float r,float z,float depth,float h=.057f) const {
        Mesh m;
        ashlar(m,{(l+r)*.5f,.5f*h,z},{r-l,h,depth},MARBLE,
            unsigned(511+floorf((l+11)*113)),.012f,0xe0cdbb);
        make(std::move(m));
    }
};

// A single local hand instruction is usable on a bent or turned torso.
// Keeping its finger frame explicit puts the grip exactly on the object.
struct Limb {
    V3 elbow;
    Affine hand;
    Gesture use;
    Limb(V3 e,V3 w,V3 z,V3 y,Gesture g=open):elbow(e),hand(palm(w,z,y)),use(g){}
    V3 hold() const {return point(hand,{0,.026f,.109f});}
};
void gesture(Mesh& m,const Drapery& d,Affine chest,const Limb& left,const Limb& right) {
    arm(m,d,-1,point(chest,clavicle(-1)),left.elbow,left.hand,left.use);
    arm(m,d,1,point(chest,clavicle(1)),right.elbow,right.hand,right.use);
}
void body(const Group& g,Affine pose,const Drapery& d,Hair hair,float yaw,float pitch,
          const Limb& l,const Limb& r,float hem,float stride,float wind,float lean,float lift=0) {
    Mesh m;
    V3 a{-.105f-stride,0,-.08f},b{.106f+stride,0,.113f};
    V3 k{-.106f-stride*.6f,.49f,.059f},j{.096f+stride*.7f,.508f,.152f};
    V3 hip=hips+V3{stride*.19f,lift,0};
    Affine chest=translate(hip)*rotZ(lean)*translate(-hips);
    leg(m,d,hip-X*.07f,k,a,-.34f,-1); leg(m,d,hip+X*.07f,j,b,.23f,1);
    skirt(m,d,hip,k,j,a,b,hem,wind);
    bodice(m,d,chest);
    gesture(m,d,chest,l,r);
    g.t.head(g.label,g.base()*pose*chest,hair,false,yaw,pitch,-.068f);
    g.make(std::move(m),pose);
}

void sitting(const Group& g,Affine pose,const Drapery& d,Hair hair,float yaw,float pitch,
             const Limb& l,const Limb& r,bool high,float lean) {
    Mesh m;
    seat(m,high);
    V3 hip{0,.536f,0};
    float asym=lean>0?.032f:-.025f;
    for(float s:{-1.f,1.f}) {
        // The knees and lap are carved in the body of the mantle.
        // Only the ankles emerge below its lower edge.
        V3 p{s*.122f,0,.319f+s*asym};
        model(m,d.skin(),{{p+V3{0,.042f,0},.026f},{p+V3{0,.08f,0},.034f},
            {p+V3{0,.145f,-.026f},.03f},{p+V3{-.009f*s,.238f,-.036f},.045f}},X,14);
        sandal(m,d,p,.123f*s,s);
    }
    foldedLap(m,d,asym);
    Affine torso=translate(hip)*rotZ(lean)*rotX(.055f)*translate(-hips);
    bodice(m,d,torso);
    gesture(m,d,torso,l,r);
    g.t.head(g.label,g.base()*pose*torso,hair,false,yaw,pitch,.018f);
    g.make(std::move(m),pose);
}

void wing(Mesh& m,V3 root,V3 top,float curv) {
    // Short curved coverts protect the split quills of the long flight
    // feathers. Sweep all three rows back from a common upper ridge.
    V3 u=top-root;
    model(m,linen,{{root,.073f},{root+.23f*u+Y*.095f,.123f,.071f},
        {root+.52f*u+Y*.134f,.074f,.063f},{root+.89f*u+Y*.047f,.024f,.028f},
        {top,.008f}},Z,14,3);
    for(int row=0;row<3;++row) for(int j=0;j<11;++j) {
        float k=j/10.f, q=(1-.64f*k)*(1-.225f*row);
        V3 a=root+u*(.42f*q)+Y*(.082f-.095f*k)+Z*(row*.035f);
        V3 b=root+u*q+Y*((.07f-.75f*k)*(1-.31f*row))+Z*(curv*k+.04f*row);
        V3 p=mix(a,b,.53f)+Y*.033f;
        float width=row?.046f:.065f;
        model(m,row==1?Finish{MARBLE,0xcad2d3}:linen,
            {{a,width*.49f,.024f},{p,width,.023f},{mix(p,b,.7f),width*.58f,.012f},{b,.004f,.003f}},
            Y,10,2);
        model(m,row==1?earth:linen,{{a,.008f},{p+Z*.022f,.006f},{b-Z*.001f,.001f}},Z,6,2);
    }
}

void wreath(Mesh& m,V3 p,float r) {
    fillet(m,gilt,p,Z,X,r,.016f,54);
    for(int i=0;i<26;++i) {
        float a=TAU*i/26;
        V3 d=X*cosf(a)+Y*sinf(a),q=p+r*d,e=cross(Z,d);
        float s=i<13?1.f:-1.f;
        for(float b:{-1.f,1.f}) {
            leaf(m,b<0?gilt:earth,q,q+d*(b*.069f)+e*(s*.098f)+Z*.026f,Z,.025f,.021f,6);
        }
        if(i%2==0) boss(m,gilt,q+.019f*Z,V3(.019f),8);
    }
}
void enthroned(Studio& studio) {
    Group central{studio,true,"sculpture.east.throne"};
    central.shoe(-.846f,.867f,0,1.19f);
    Affine pose=translate({0,.057f,-.224f})*scale({1.88f,1.964f,1.416f});
    Drapery priest{false,linen,minium,earth,3.3f,false};
    Limb l{{-.318f,.803f,.095f},{-.467f,.951f,.239f},{-1,.18f,.27f},Y};
    Limb r{{.31f,.796f,.138f},{.408f,.965f,.322f},{.13f,.06f,1},-X,grasp};
    sitting(central,pose,priest,patriarch,-.446f,.092f,l,r,true,.045f);
    Mesh staff;
    V3 mark=r.hold();
    mark.y=0;
    lathe(staff,mark,{{0,.03f},{.018f,.032f},{.034f,.019f},{1.163f,.017f},{1.19f,.024f},
        {1.21f,.025f},{1.22f,.017f},{1.26f,.037f},{1.274f,.032f},{1.295f,.013f}},GOLD,16);
    for(float s:{-1.f,1.f}) for(float b:{-1.f,1.f}) {
        V3 p=mark+Y*1.263f;
        leaf(staff,gilt,p,p+V3{.056f*s,.079f,.034f*b},normalize(Z*b+X*s),.025f,.011f);
    }
    central.make(std::move(staff),pose);

    Group victory{studio,true,"sculpture.east.victory"};
    victory.shoe(-2.93f,-.854f,-.036f,1.12f);
    pose=translate({-2.15f,.057f,-.143f})*rotY(.616f)*scale(1.258f);
    Drapery messenger{false,linen,earth,blue,1.6f};
    Limb gift{{.392f,1.237f,.163f},{.486f,1.36f,.406f},{.42f,.26f,1},Y,grasp};
    body(victory,pose,messenger,braids,.491f,-.088f,
         {{-.332f,1.158f,.051f},{-.559f,1.091f,.124f},{-.88f,-.32f,.18f},Y},
         gift,.132f,.113f,-.162f,-.183f,-.038f);
    Mesh prize;
    V3 meet=point(pose,gift.hold());
    wreath(prize,meet+V3{.159f,.213f,0},.266f);
    wing(prize,{-2.206f,1.669f,-.298f},{-3.386f,1.875f,-.459f},.042f);
    wing(prize,{-2.048f,1.708f,-.272f},{-2.713f,2.019f,-.358f},.01f);
    victory.make(std::move(prize));
}

void animal(const Group& g,float x,float hand,float size,bool ox,bool turn) {
    Mesh m;
    Finish stone=ox?Finish{MARBLE,0xffdfb0}:bare;
    // Breast and flank have different heights and sections. Hide the
    // shoulder and pelvic joints well inside the rib cage.
    float s=ox?1.f:.702f;
    model(m,stone,{{{-.639f,.837f,0},.108f,.086f},
        {{-.562f,.828f,0},.264f*s,.201f*s},{{-.372f,.814f,0},.305f*s,.222f*s},
        {{-.192f,.774f,0},.301f*s,.219f*s},{{.082f,.795f,0},.32f*s,.255f*s},
        {{.32f,.823f,0},.339f*s,.237f*s},{{.468f,.801f,0},.263f*s,.169f*s},
        {{.553f,.821f,0},.172f*s,.108f*s}},Y,26,3);
    V3 shoulder{.374f,.786f,0}, poll{.69f,ox?1.088f:turn?1.337f:1.377f,.066f};
    model(m,stone,{{shoulder,.18f*s,.239f*s},{{.473f,.949f,.014f},.198f*s,.26f*s},
        {{.547f,ox?1.023f:1.197f,.029f},.154f*s,.202f*s},{poll,.134f*s,.148f*s}},Z,22,3);
    if(ox) {
        model(m,stone,{{{.374f,.679f,0},.09f},{{.532f,.607f,0},.066f,.114f},
            {{.615f,.738f,0},.056f,.122f},{{.68f,.929f,0},.081f,.123f}},Z,14);
    }
    for(float b:{-1.f,1.f}) {
        for(int kind=0;kind<2;++kind) {
            bool front=kind==1, raised=front&&b>0;
            float t=turn?-b:b;
            V3 p{front?.322f:-.448f,.839f,.127f*b*s};
            V3 q{front?.357f+.076f*t:-.514f-.093f*t,.384f,.136f*b*s};
            V3 hoof{front?.352f-.113f*t:-.45f-.196f*t,.072f,.132f*b*s};
            if(raised) { q={.55f,.491f,.166f}; hoof={.428f,.213f,.187f}; }
            model(m,stone,{{p+Y*.119f,.063f*s,.081f*s},{p,.109f*s,.158f*s},
                {mix(p,q,.433f)+X*(front?-.012f:.102f),.098f*s,.123f*s},
                {mix(p,q,.695f),.056f*s,.069f*s},{q,.049f*s,.065f*s},
                {mix(q,hoof,.21f),.037f*s,.043f*s},{mix(q,hoof,.71f),.032f*s,.041f*s},
                {hoof+Y*.041f,.043f*s,.049f*s},{hoof,.032f*s,.036f*s}},Z,15,3);
            Mesh cloven;
            for(float side:{-1.f,1.f})
                model(cloven,earth,{{{.015f,-.071f,.024f*side},.024f,.062f},
                    {{.014f,-.051f,.022f*side},.027f,.06f},
                    {{0,-.017f,.02f*side},.022f,.044f},{{0,.013f,.012f*side},.019f,.032f}},Z,10);
            append(m,cloven,translate(hoof)*rotZ(raised?-.694f:0)*scale({s,1,s}));
        }
    }
    if(ox) {
        model(m,stone,{{{-.546f,1.003f,0},.049f},{{-.707f,.942f,.016f},.033f},
            {{-.781f,.657f,.044f},.02f},{{-.886f,.522f,.017f},.019f},
            {{-1.014f,.565f,.028f},.019f}},Z,10,4);
        model(m,earth,{{{-.998f,.557f,.022f},.024f},{{-1.076f,.609f,.053f},.039f,.06f},
            {{-1.091f,.744f,.065f},.006f}},Z,12);
    } else {
        leaf(m,stone,{-.499f,.859f,0},{-.785f,1.031f,.04f},Z,.074f,.039f);
    }
    Mesh head;
    model(head,stone,{{{-.08f,-.042f,0},.081f,.076f},{{-.033f,-.056f,0},.16f,.153f},
        {{.071f,-.082f,0},.147f,.168f},{{.151f,-.137f,0},.109f,.121f},
        {{.194f,-.193f,0},.091f,.088f},{{.238f,-.226f,0},.094f,.068f}},Z,20,3);
    boss(head,ox?earth:Finish{MARBLE,0xce905c},{.231f,-.216f,0},{.082f,.068f,.11f},18);
    for(float side:{-1.f,1.f}) {
        V3 brow{.103f,-.035f,.135f*side};
        boss(head,earth,brow,{.043f,.026f,.014f});
        boss(head,black,brow+Z*(.01f*side),{.024f,.017f,.011f});
        model(head,stone,{{brow+V3{-.049f,.016f,0},.011f},{brow+V3{-.021f,.029f,.011f*side},.017f},
            {brow+V3{.043f,.01f,-.018f*side},.008f}},Z,9);
        boss(head,black,{.286f,-.201f,.069f*side},{.012f,.017f,.012f});
        leaf(head,stone,{-.044f,-.028f,.111f*side},{-.194f,.027f,.304f*side},Y,.063f,.042f);
        if(ox) model(head,earth,{{{.013f,.008f,.096f*side},.047f},
            {{0,.063f,.186f*side},.045f},{{-.023f,.118f,.249f*side},.031f},
            {{.01f,.19f,.265f*side},.017f},{{.066f,.227f,.258f*side},.002f}},X,12,3);
    }
    model(head,earth,{{{.217f,-.255f,-.09f},.005f},{{.284f,-.267f,0},.007f},
        {{.217f,-.255f,.09f},.005f}},Y,8,4);
    if(!ox) {
        // Broad ears and paired tines distinguish the two deer even
        // against the shadow under the cornice.
        for(float side:{-1.f,1.f}) {
            leaf(head,stone,{-.044f,-.021f,.091f*side},{-.276f,.172f,.199f*side},Z,.069f,.039f);
            if(turn) continue;
            V3 root{.038f,.033f,.089f*side};
            model(head,earth,{{root,.026f},{root+V3{0,.109f,.037f*side},.024f},
                {root+V3{-.063f,.291f,.063f*side},.02f},{root+V3{-.151f,.407f,.086f*side},.004f}},Z,8);
            model(head,earth,{{root+V3{-.03f,.211f,.051f*side},.018f},
                {root+V3{.063f,.267f,.059f*side},.012f},
                {root+V3{.088f,.378f,.061f*side},.004f}},Z,8);
        }
    }
    append(m,head,translate(poll)*rotY(turn?-.103f:-.38f)*rotZ(ox?.104f:turn?.215f:.382f)*scale(ox?1.f:.725f));
    if(ox) {
        Mesh collar;
        fillet(collar,minium,{},X,Y,.217f,.019f,36);
        append(m,collar,translate({.533f,.942f,.035f})*rotZ(.538f)*scale({1,1.17f,.958f}));
        rosette(m,gilt,{.534f,.923f,.248f},Z,.061f);
        for(float u:{0.f,.043f})
            model(m,minium,{{{.532f,.919f,.24f},.014f},{{.49f+u,.732f,.236f},.016f,.007f},
                {{.423f+u,.578f,.217f},.016f,.006f}},X,8);
    }
    float half=(ox?1.09f:.70f)*size;
    g.shoe(x-half,x+half,0,.708f,.047f);
    g.make(std::move(m),translate({x,.047f,0})*scale({hand*size,size,size}));
}

void reclining(const Group& g,float side,bool rear,float size) {
    bool maiden=rear==g.east;
    Drapery d{false,linen,maiden?earth:Finish{MARBLE,0xc0d7da},rear?blue:minium,rear?1.9f:.4f,maiden};
    float x=side*(rear?7.412f:7.29f);
    Affine pose=translate({x,.038f,rear?-.023f:.045f})*scale({size*side,size,size});
    g.shoe(x-1.133f*size,x+1.133f*size,.011f,.805f,.038f);
    Mesh m;
    V3 hip{0,.196f,0};
    Affine chest=translate(hip)*rotX(.094f)*rotZ(rear?.895f:1.013f)*translate(-hips);
    bodice(m,d,chest);
    Limb prop{{-.639f,.061f,.073f},{-.864f,.043f,.207f},{-.82f,-.02f,.41f},-Y};
    Limb free=rear?
        Limb{{.018f,.555f,.143f},{.218f,.39f,.223f},{.63f,-.74f,.06f},-Z}:
        Limb{{-.134f,.466f,.24f},{-.352f,.427f,.329f},{-1,.12f,-.32f},-Z};
    gesture(m,d,chest,prop,free);
    for(float s:{-1.f,1.f}) {
        bool near=s>0;
        V3 k{near?.356f:.392f,near?.331f:.129f,s*.115f};
        V3 p{near?.727f:.803f,0,s*.106f};
        leg(m,d,hip+s*.064f*Z,k,p,near?1.25f:1.71f,s);
    }
    // Drapery wraps both thighs. Deep oblique grooves gather at the hip.
    const Cut sidecloth[]={{{-.213f,.152f,0},.052f,.132f},{{-.139f,.189f,0},.172f,.176f},
        {{.041f,.187f,0},.184f,.201f},{{.276f,.209f,.012f},.178f,.207f},
        {{.388f,.216f,.019f},.153f,.204f},{{.57f,.136f,.031f},.095f,.171f},
        {{.647f,.121f,.047f},.081f,.155f}};
    carve(m,56,39,[&](float a,float t){
        Cut c=spline(sidecloth,t);
        float z=cosf(a),r=.011f*sinf(49*t+4*z)+.008f*cosf(27*t-4*a);
        V3 q=c.p+V3{.032f*sinf(2*a),-(c.w+r)*sinf(a)+.083f*z*bell((t-.57f)/.21f),(c.d+r)*z};
        q.y=std::max(.002f,q.y);
        return q;
    },[&](float,float t){return t>.932f||t<.105f?d.edge:d.sash;});
    model(m,d.sash,{{{-.381f,.073f,0},.081f,.065f},{{-.292f,.083f,0},.149f,.079f},
        {{-.078f,.099f,0},.175f,.097f}},Z,18);
    g.t.head(g.label,g.base()*pose*chest,maiden?knot:beard,false,-.478f,.088f,-.563f);
    g.make(std::move(m),pose);

    Mesh end;
    for(int i=0;i<6;++i) {
        float u=i*.16f,h=.257f*(1-u),z=.073f*sinf(i*1.7f);
        V3 p{8.539f+u*1.054f,.029f,z};
        float w=.96f-u*.73f;
        model(end,linen,{{p,.059f*w},{p+Y*(h*.185f),.081f*w},
            {p+V3{.039f*w,h*.46f,0},.066f*w},{p+V3{.031f*w,h*.74f,0},.043f*w},
            {p+V3{-.033f*w,h*.83f,0},.026f*w},{p+V3{-.063f*w,h*.641f,0},.009f*w}},Z,9,2);
    }
    ashlar(end,{8.984f,.021f,0},{1.126f,.042f,.363f},MARBLE,1034,.007f);
    g.make(std::move(end),scale({side,1,1}));
}

void east(Studio& t) {
    enthroned(t);
    Group lead{t,true,"sculpture.east.procession"};
    animal(lead,-5.188f,1,1.005f,true,false);
    lead.shoe(-4.072f,-2.938f,.021f,.986f);
    body(lead,translate({-3.532f,.057f,.114f})*rotY(-.66f)*scale(.963f),
         {false,linen,earth,minium,2.71f,false},curls,-.519f,.208f,
         {{-.242f,1.166f,.219f},{-.296f,1.163f,.461f},{-.47f,-.41f,.81f},-Y},
         {{.384f,1.124f,.092f},{.43f,.881f,.16f},{-.559f,-.81f,.11f},-X},
         .558f,.052f,0,.057f);
    Group libation{t,true,"sculpture.east.offering"};
    libation.shoe(.874f,2.844f,-.001f,1.137f);
    Limb bearer{{-.239f,.704f,.15f},{-.235f,.773f,.421f},Z,Y,cup};
    Affine pose=translate({2.086f,.057f,-.158f})*rotY(-.561f)*scale({1.554f,1.591f,1.268f});
    sitting(libation,pose,{false,linen,earth,blue,1.04f},knot,-.444f,-.078f,bearer,
        {{.296f,.74f,.108f},{.226f,.628f,.318f},{-.564f,-.313f,.623f},-Y},false,-.09f);
    Mesh bowl;
    phiale(bowl,point(bearer.hand,{0,.058f,.092f}),.159f);
    libation.make(std::move(bowl),pose);
    libation.shoe(2.853f,4.235f,.015f,.975f);
    body(libation,translate({3.534f,.057f,.012f})*rotY(-.279f)*scale(1.041f),
        {false,Finish{MARBLE,0xffdfb0},linen,minium,3.05f},braids,-.607f,-.097f,
        {{-.409f,1.201f,.058f},{-.503f,1.403f,.169f},{-.44f,.79f,.28f},X},
        {{.283f,1.117f,-.019f},{.153f,1.161f,.204f},{-.867f,.417f,.2f},-Z},.138f,.051f,.088f,.106f);
    Group quiet{t,true,"sculpture.east.elder"};
    quiet.shoe(4.249f,6.16f,.01f,.989f);
    sitting(quiet,translate({5.311f,.057f,-.056f})*rotY(-1.02f)*scale(1.035f),
        {false,linen,Finish{MARBLE,0xf9b076},minium,3.1f,false},beard,-.273f,.034f,
        {{-.234f,.72f,.191f},{-.134f,.636f,.398f},{-.18f,-.56f,.896f},-Y},
        {{.327f,.759f,.136f},{.191f,.879f,.32f},{-.41f,.84f,.24f},-Z},false,.171f);
    reclining({t,true,"sculpture.east.shore"},1,false,.993f);
    reclining({t,true,"sculpture.east.shore"},-1,true,.946f);
}

void galleries(Studio& t,bool east) {
    Affine a=temple::pediment(east);
    std::string side=east?"east-":"west-";
    int light=east?1:7;
    t.view(side+"face",a,{0,2.2f,19.6f},{0,1.319f,0},32.1f,light);
    t.view(side+"oblique",a,{-11.01f,1.78f,12.265f},{-2.91f,1.246f,0},31.7f,light);
    t.view(side+"join",a,{1.661f,1.27f,3.21f},{.721f,.332f,.184f},23.1f,light);
    t.view(side+"detail",a,{-.412f,1.573f,5.642f},{-.271f,1.479f,0},33.1f,light);
    t.view(side+"left",a,{-6.461f,1.358f,5.719f},{-5.849f,.834f,0},43.7f,light);
    t.view(side+"right",a,{6.231f,1.473f,6.33f},{5.507f,.837f,0},41.1f,light);
    if(east) {
        t.view(side+"crown",a,{-1.174f,1.828f,3.473f},{-1.339f,1.871f,0},34.9f);
        t.view(side+"bull",a,{-3.224f,.976f,2.996f},{-4.84f,.721f,0},34.4f);
    } else {
        t.view(side+"strings",a,{.574f,1.717f,2.242f},{.169f,1.951f,.314f},39,light);
        t.view(side+"veil",a,{2.331f,1.162f,3.212f},{2.351f,1.446f,.087f},35,light);
    }
}


// On the opposite face two answering groups turn towards a lyrist.
// The strings pass over a raised bridge to a loop on the soundbox and
// the carved arms end in points above the bound crosspiece.
void lyre(Mesh& m) {
    constexpr Finish shell{MARBLE,0xb36d3f};
    const Cut bowl[]={{{0,-.012f,0},.028f,.017f},{{0,.006f,0},.114f,.041f},
        {{0,.057f,0},.164f,.063f},{{0,.131f,0},.192f,.074f},
        {{0,.185f,0},.185f,.069f},{{0,.209f,0},.173f,.05f}};
    carve(m,48,16,[&](float a,float t){
        Cut c=spline(bowl,t);
        return c.p+V3{c.w*sinf(a),0,c.d*cosf(a)};
    },[&](float a,float t){return t>.92f||t<.093f?gilt:cosf(a)>.1f?earth:shell;});
    for(float s:{-1.f,1.f}) {
        model(m,shell,{{{s*.132f,.074f,0},.033f},{{s*.184f,.16f,.008f},.031f},
            {{s*.209f,.244f,.031f},.026f},{{s*.198f,.342f,.048f},.021f},
            {{s*.161f,.454f,.059f},.018f},{{s*.153f,.551f,.073f},.015f},
            {{s*.194f,.62f,.093f},.004f}},Z,13,3);
        rosette(m,gilt,{s*.145f,.145f,.049f},Z,.036f);
        for(float y:{.235f,.253f,.27f})
            fillet(m,gilt,{s*.209f,y,.032f},Y,X,.026f,.004f,17,6);
    }
    post(m,{-.213f,.519f,.069f},{.213f,.519f,.069f},.016f,.016f,BRONZE,13,.003f);
    block(m,{0,.174f,.074f},{.197f,.018f,.035f},GOLD,.003f);
    block(m,{0,.054f,.061f},{.118f,.023f,.026f},BRONZE,.004f);
    for(int i=-3;i<=3;++i) {
        float x=i*.034f;
        cord(m,gilt,{{{x*.45f,.059f,.067f},.0028f},{{x*.839f,.173f,.09f},.0028f},
            {{x,.518f,.087f},.0028f}},6);
        post(m,{x,.495f,.068f},{x,.554f,.062f},.006f,.009f,BRONZE,8,.001f);
        fillet(m,gilt,{x,.519f,.069f},X,Y,.018f,.005f,12,6);
    }
}

void song(Studio& t) {
    Group song{t,false,"sculpture.west.lyre"};
    song.shoe(-.837f,.842f,0,1.194f);
    Affine pose=translate({.055f,.057f,-.151f})*rotY(.102f)*scale(1.568f);
    Limb pluck{{-.321f,1.228f,.204f},{-.115f,1.145f,.362f},{.98f,.12f,-.162f},-Z,pointUp};
    Limb grip{{.345f,1.183f,.109f},{.32f,1.098f,.232f},{-.135f,.414f,.894f},-X,grasp};
    body(song,pose,{false,linen,minium,blue,1.2f,false},cropped,-.343f,.137f,pluck,grip,
        .116f,.044f,-.036f,-.041f);
    Mesh instrument;
    lyre(instrument);
    song.make(std::move(instrument),pose*translate(grip.hold()-V3{.209f,.267f,.032f}));
}

void veil(const Group& g,V3 a,V3 b,V3 c,float sag) {
    Mesh m;
    // Sewn edge twists up towards the second hand, under a long, open
    // curve. Local cross sections narrow to a pinch at both grips.
    carve(m,42,47,[=](float u,float t) {
        V3 p=mix(mix(a,b,t),mix(b,c,t),t);
        float d=sinf(PI*t), k=sinf(u),r=.014f+d*.137f;
        p.y-=sag*d;
        V3 v=normalize(mix(b-a,c-b,t)*2-Y*(PI*sag*cosf(PI*t)));
        V3 normal=normalize(cross(Z,v));
        V3 forward=cross(normal,v);
        float wave=(.011f*cosf(4*PI*k+2*t)+.01f*sinf(6*k-5*t))*d;
        return p+normal*(k*r)+forward*(.009f*cosf(u)+wave+.029f*d*k);
    },[](float a,float){return fabsf(sinf(a))>.94f?blue:linen;});
    g.make(std::move(m));
}

void procession(Studio& t) {
    Group near{t,false,"sculpture.west.dance"};
    near.shoe(-2.249f,-.848f,0,1.15f);
    near.shoe(.856f,2.316f,0,1.143f);
    Affine a=translate({-1.51f,.057f,-.052f})*rotY(.307f)*scale(1.339f);
    Limb veil1{{-.466f,1.303f,.148f},{-.597f,1.519f,.199f},{-.356f,.148f,1},X,grasp};
    body(near,a,{false,Finish{MARBLE,0xffe7bd},earth,blue,2.687f},braids,.625f,-.059f,veil1,
        {{.334f,1.298f,.111f},{.482f,1.461f,.245f},{.555f,.751f,.245f},-Z},
        .184f,.132f,-.113f,.138f,-.053f);
    Affine b=translate({1.583f,.057f,-.055f})*rotY(-.353f)*scale(1.325f);
    Limb veil2{{.396f,1.158f,.142f},{.602f,1.041f,.168f},{.528f,-.208f,.803f},-X,grasp};
    body(near,b,{false,linen,earth,minium,.73f},knot,-.663f,-.036f,
        {{-.349f,1.495f,.085f},{-.371f,1.736f,.14f},{-.596f,.652f,.103f},-X},veil2,
        .128f,.097f,.109f,-.177f,-.042f);
    Group outer{t,false,"sculpture.west.chorus"};
    outer.shoe(-3.715f,-2.26f,0,1.08f);
    outer.shoe(2.324f,3.628f,0,1.11f);
    Affine c=translate({-3.117f,.057f,-.156f})*rotY(.228f)*scale(1.128f);
    Limb lift{{.32f,1.182f,.179f},{.43f,1.234f,.417f},{.319f,.436f,.969f},-X,grasp};
    body(outer,c,{false,linen,blue,earth,.977f,false},curls,.533f,-.079f,
        {{-.335f,1.151f,.085f},{-.544f,1.116f,.201f},{-.834f,-.514f,.13f},-Y},lift,
        .541f,.059f,-.078f,.064f);
    Affine d=translate({3.063f,.057f,-.053f})*rotY(-.209f)*scale(1.114f);
    Limb catchHem{{-.345f,1.268f,.12f},{-.375f,1.467f,.269f},{-.491f,.78f,.231f},X,grasp};
    body(outer,d,{false,Finish{MARBLE,0xf5d68d},linen,blue,3.33f},braids,-.63f,-.054f,catchHem,
        {{.203f,1.164f,.163f},{.031f,1.212f,.281f},{-.761f,.613f,.083f},-Z},.075f,.039f,.037f,.113f);
    veil(near,point(c,lift.hold()),{-2.728f,1.56f,.448f},point(a,veil1.hold()),.147f);
    veil(near,point(b,veil2.hold()),{2.576f,1.47f,.365f},point(d,catchHem.hold()),.207f);
}
void west(Studio& t) {
    song(t);
    procession(t);
    Group flanks{t,false,"sculpture.west.listeners"};
    flanks.shoe(-5.011f,-3.726f,0,1.039f);
    sitting(flanks,translate({-4.542f,.057f,-.1f})*rotY(.835f)*scale(1.144f),
        {false,linen,Finish{MARBLE,0xb8bbc5},blue,2.05f,false},beard,.185f,-.074f,
        {{-.272f,.78f,.177f},{-.215f,1.02f,.242f},{.347f,.824f,-.332f},X},
        {{.241f,.752f,.115f},{.181f,.603f,.326f},{-.624f,-.348f,.651f},-Y},false,-.08f);
    flanks.shoe(3.64f,4.966f,0,1.131f);
    sitting(flanks,translate({4.368f,.057f,-.042f})*rotY(-.746f)*scale(1.174f),
        {false,linen,Finish{MARBLE,0xf7d59e},minium,.391f},knot,-.033f,-.067f,
        {{-.312f,.791f,.098f},{-.259f,.921f,.342f},{-.037f,.989f,.05f},X},
        {{.337f,.841f,.127f},{.126f,.966f,.255f},{-.096f,.97f,.15f},-X},false,.084f);
    Group deer{t,false,"sculpture.west.deer"};
    animal(deer,-5.777f,1,.682f,false,true);
    animal(deer,5.737f,-1,.692f,false,false);
    reclining({t,false,"sculpture.west.shore"},1,true,.892f);
    reclining({t,false,"sculpture.west.shore"},-1,false,.889f);
}

void sculpture(World& w) {
    Studio t{w,{}};
    offerings(t);
    east(t);
    west(t);
    galleries(t,true);
    galleries(t,false);
}
const WorldModule module{"sculpture",36,sculpture};
} // namespace
} // namespace polis
