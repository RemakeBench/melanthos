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
        Finish eye=metal?Finish{MARBLE,0xc19d7d}:Finish{MARBLE,0xfff8e5};
        V3 origin{s*30,100,metal?69.1f:67.6f};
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
            cord(h,metal&&v>1.5f?shade:skin,lid,9);
        }
        model(h,hair,{{{12*s,111,85},.6f},{{21*s,116,84},2.75f},{{34*s,118,77.1f},2.42f},
            {{46*s,116,67.75f},1.9f},{{52*s,113,60},.25f}},Y,12,4);
        if(metal) {
            model(h,shade,{{{13*s,101,73},.28f},{{22*s,105,76},1.1f},
                {{31*s,105.4f,75},.93f},{{41*s,104,68},.64f},{{45*s,101,65},.18f}},Y,8,3);
            for(int j=0;j<6;++j) {
                float d=3.63f*j;
                V3 brow{s*(18+d),115+.18f*d,85-.56f*d};
                model(h,hair,{{brow,.57f},{brow+V3{s*3,2,-.9f},.59f},
                    {brow+V3{s*6,3,-3},.19f}},Y,7);
            }
        }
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
            float l=style==patriarch?55:17;
            V3 p{53*x,29+35*powf(fabsf(x),4),26+63*z};
            V3 q{44*x,-5-l*(z+.3f*sq(sinf(6*a))),61+34*z};
            float wave=sinf(i*2.373f);
            V3 curl=q+V3{wave*5,8*wave,4*wave};
            model(h,hair,{{p,4},{p+V3{5*x+6*wave,-10,4},8.3f},
                {mix(p,q,.47f)+V3{9*x,-1,12},8.7f},{mix(p,curl,.73f)+V3{-3*wave,2,7},7.7f},
                {curl,7.4f},{curl+V3{4*wave,-6,6},6.4f},
                {curl+V3{7,-4,13},4.8f},{curl+V3{4,3,14},2.1f}},X,11,3);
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

enum Gesture { open, cup, grasp, pointUp, drape, bough, pinch, brace };

// Follow the cast through a knuckle into the flattened pad. The plate of
// the nail, its raised lateral folds, cuticle and transverse creases are
// chased in this same surface. No secondary body terminates at the nail.
constexpr Finish handGold{GOLD,0x84969f};
void chasedDigit(Mesh& h,std::span<const Cut> spine,V3 outward,bool thumb,Finish f) {
    auto outline=[](float a,float t) {
        if(cosf(a)<.28f) return 3.f;
        float x=sinf(a),y=(t-.784f-.014f*x+.013f*x*x)/.132f;
        return powf(powf(fabsf(x)/(.605f-.041f*y),3.13f)+powf(fabsf(y),2.63f),.34f);
    };
    carve(h,thumb?104:44,thumb?109:58,[&](float a,float t){
        Cut p=spline(spine,t);
        V3 tangent=normalize(spline(spine,t+.003f).p-spline(spine,t-.003f).p);
        V3 width=normalize(cross(tangent,outward)),normal=cross(width,tangent);
        float x=sinf(a),z=cosf(a),dist=outline(a,t);
        float half=p.w*x, depth=p.d*z;
        if(thumb) {
            // Flatten the thenar eminence into the hollow of the hand.
            // Widen only the web on the side toward the index finger.
            V3 dir=width*x+normal*z;
            float web=bell((t-.188f)/.116f)*ramp(1.68f*dir.z)*ramp(1.063f+dir.y);
            half+=x*.008f*web;
            depth+=z*.004f*web;
        }
        // Roll the lateral ridges against a broad, shallow convex nail.
        float plate=p.d*(.985f-.248f*x*x)+.00027f;
        depth=mix(depth,plate,ramp((.995f-dist)*7.6f));
        float lip=1-.974f*ramp((t-.678f)/.184f);
        depth+=lip*(.00041f*bell((dist-1.181f)/.132f)-.00081f*bell((dist-1.021f)/.092f));
        depth+=.00029f*bell((dist-.971f)/.167f)*ramp((t-.81f)/.046f);
        float fold=t-.462f+.047f*sq(x)-.013f*x;
        depth+=ramp(z*2.4f)*(.00055f*bell((fold+.039f)/.024f)-.00087f*bell(fold/.013f)
            -.00049f*bell((fold-.045f-.02f*x)/.012f)+.00018f*sinf(12*x)*bell(fold/.111f));
        depth+=ramp(-z*1.8f)*(.0012f*bell((fold+.027f)/.031f)-.00062f*bell((t-.772f)/.116f));
        half+=x*(.00042f*bell((t-.529f)/.058f)+.00063f*bell((t-.839f)/.101f));
        return p.p+normal*depth+width*half;
    },[&](float a,float t){
        float d=outline(a,t);
        if(f.m!=GOLD) return f;
        // A narrow groove takes patina. The nail's burnish fades into
        // the same material on either side of it.
        float bright=1+.126f*bell(d/.94f)+.085f*bell((t-.813f)/.206f);
        bright+=.335f*bell((d-.934f)/.119f)*ramp((t-.839f)/.064f);
        bright-=.313f*(1-ramp((t-.695f)/.159f))*bell((d-1.012f)/.111f);
        bright-=.257f*bell((t-.462f+.047f*sq(sinf(a))-.013f*sinf(a))/.019f)*ramp(cosf(a));
        return Finish{GOLD,tint(untint(f.c)*bright)};
    });
}

// +Z runs from the wrist to the fingertips, +Y is the palm side. The
// little finger bends first, the index is left free to mark the cadence.
Mesh hand(const Drapery& d,Gesture act,float side) {
    bool rich=d.bronze;
    Mesh h;
    int n=rich?20:9,k=rich?3:1;
    // Thin areas of burnished gilding are retained on projecting fingers.
    Finish f=rich&&act==cup?handGold:rich?polished:d.skin();
    float pad=act==cup?.0068f:0.f;
    // The extensor tendons rise out of the back of the hand in low relief,
    // merging into the knuckles. Fan across the hand from a narrow wrist.
    const Cut metacarpals[]={{{0,0,-.023f},.026f,.016f},{{0,0,0},.029f,.019f},
        {{-.002f,.0004f+.45f*pad,.025f},.034f,.0185f},{{-.002f,.001f+pad,.054f},.04f,.0165f},
        {{.002f,.001f+pad,.078f},.042f,.014f},{{.003f,.001f+pad,.09f},.035f,.0095f},
        {{.003f,.002f+pad,.094f},.029f,.004f}};
    // For the offering this surface continues directly from the forearm.
    if(!(rich&&act==cup)) carve(h,rich?84:22,rich?25:11,[&](float a,float t){
        Cut section=spline(metacarpals,t);
        float x=sinf(a), y=cosf(a);
        float rise=.0014f*(1-cosf(12.7f*x))*bell((t-.59f)/.226f)*ramp(1.7f*y);
        float flesh=.008f*bell((t-.537f)/.256f)*ramp(1.58f*x);
        float tendon=.0017f*bell((t-.617f)/.211f)*ramp(y)*cosf(13*x+.51f);
        return section.p+V3{(section.w+flesh)*x,-section.d*y-rise-tendon,0};
    },solid(f));
    if(!(rich&&act==cup)) model(h,f,{{{.008f,.007f,.002f},.013f},{{.018f,.012f,.03f},.022f,.013f},
        {{.021f,.011f,.048f},.02f,.011f},{{.023f,.006f,.06f},.013f}},X,n,k+1);
    bool clasp=act==bough||act==pinch;
    bool closed=act==grasp||act==drape||clasp;
    for(int i=0;i<4;++i) {
        float l[]={.072f,.082f,.076f,.06f},r[]={.0097f,.01f,.009f,.0082f};
        float x=.031f-i*.0197f;
        float bend=act==cup?.18f:act==open?.25f+.081f*i:closed?.84f:!i?.08f:1.03f;
        float spread=closed?0:(act==open?.17f:act==cup?.183f:act==brace?.239f:.113f)*(1.65f-i);
        float roll=act==cup?.02f*i:closed?.47f:.027f*i;
        V3 base{x,-.001f+pad,.082f-(i>1?.004f*(i-1):0)};
        auto axis=[=](float a){return normalize(V3{spread,sinf(a),cosf(a)});};
        V3 a=base+axis(roll)*(.45f*l[i]);
        V3 b=a+axis(roll+bend)*(.32f*l[i]);
        V3 v=axis(roll+2*bend),c=b+v*(.23f*l[i]);
        if(act==brace) {
            a.y=.007f+.001f*i;b.y=.0132f;c.y=.0159f+.00053f*i;
            c.x+=.003f*sinf(i*4);
            v=normalize(c-b);
        }
        if(act==cup) {
            // Finger pads cradle the underside of the phiale.
            a.y=.0089f+.0017f*i;
            b.y=.0118f+.0001f*i;
            c.y=.0182f+.0006f*i;
            if(i==0) {a.x+=.003f;b.x+=.006f;c.x+=.014f;c.y=.0225f;}
            if(i==1) {b.y-=.001f;c.z+=.006f;c.y=.0205f;}
            if(i==2) {b.y-=.0025f;c.y-=.003f;}
            if(i==3) {a.y-=.007f;b.y-=.007f;c.z-=.004f;c.y-=.01f;}
            v=normalize(c-b);
        }
        float g=r[i];
        if(clasp) {
            // Bring each finger over the stem at a slightly different
            // angle, then round it back beneath the opposing thumb.
            float z=.109f,w=.0012f*i,y=.026f;
            V3 p{x,y,z};
            float curl=.0023f*i;
            model(h,f,{{base-.014f*Z,g},{base,g*1.06f},
                {p+V3{.001f,-.022f,.004f-w},g*.974f},
                {p+V3{-.001f,-.013f,.016f},g*1.016f},
                {p+V3{-.003f,.002f,.0189f-w*.39f},g*.84f},
                {p+V3{-.005f,.014f-curl*.4f,.015f},g*.858f},
                {p+V3{-.007f,.017f,.004f+curl},g*.787f},
                {p+V3{-.008f,.017f,-.004f+curl},g*.58f},
                {p+V3{-.008f,.016f,-.007f+curl},g*.211f}},X,rich?22:14,rich?4:2);
            continue;
        }
        if(act==cup&&rich) {
            // Rise into the flutes with the near finger. The long finger
            // takes the weight further forward. The outer pair drop away
            // and return in a half curl with a clear space between them.
            const V3 proximal[]={{.047f,.004f,.11f},{.016f,.008f,.119f},
                {-.012f,-.001f,.116f},{-.035f,-.009f,.098f}};
            const V3 distal[]={{.068f,.011f,.13f},{.023f,.012f,.15f},
                {-.018f,-.003f,.14f},{-.041f,-.019f,.117f}};
            const V3 padTip[]={{.076f,.029f,.143f},{.028f,.022f,.175f},
                {-.024f,.004f,.156f},{-.044f,-.016f,.132f}};
            a=proximal[i]; b=distal[i]; c=padTip[i]; v=normalize(c-b);
            g*=i==3?.94f:.993f;
            const Cut finger[]={{base-Z*.023f-X*x*.28f,g*.59f},{base-Z*.011f-X*x*.148f,g*.811f},
                {base,g*1.066f},{mix(base,a,.53f),g*.914f},{a,g*.943f},
                {mix(a,b,.53f)-Y*.001f,g*.813f},{b,g*.881f},
                {mix(b,c,.26f),g*.814f},{mix(b,c,.463f),g*.803f},
                {mix(b,c,.676f),g*.836f,g*.769f},{mix(b,c,.913f),g*.797f,g*.727f},
                {c+v*.0022f,g*.548f,g*.513f},{c+v*.0041f,g*.136f}};
            chasedDigit(h,finger,normalize(X*(1.16f-i*.353f)-Y),false,f);
            continue;
        }
        model(h,f,{{base-Z*.018f,1.04f*g},{base,1.08f*g},
            {mix(base,a,.44f),g*.953f},{mix(base,a,.81f),g*.916f},{a,g*1.01f},
            {mix(a,b,.28f),g*.886f},{mix(a,b,.78f),g*.82f},
            {b,g*.878f},{mix(b,c,.34f),g*.723f},{mix(b,c,.72f),g*.838f,g*.781f},
            {c,g*.628f,g*.58f},{c+v*.003f,g*.216f}},X,n,k);
        if(rich) {
            V3 back=normalize(cross(X,v));
            model(h,cast,{{c-v*.011f+back*(g*.584f),.0029f,.00075f},
                {c-v*.007f+back*(g*.702f),.0045f,.00123f},
                {c-v*.002f+back*(g*.536f),.0035f,.00075f}},X,10);
        }
    }
    V3 b=closed?V3{.037f,.042f,.061f}:V3{.054f,.025f,.056f};
    V3 c=closed?V3{.021f,.053f,.079f}:V3{.058f,.035f,.08f};
    V3 e=closed?V3{.005f,.049f,.097f}:V3{.055f,.041f,.098f};
    if(act==cup&&rich) {
        // The pad bears against the outside of the petal while the tip
        // curls upward in front of it. The first joint is flexed back.
        const Cut thumb[]={
            {{.019f,.001f,.012f},.009f,.007f},{{.031f,.002f,.019f},.017f,.012f},
            {{.045f,.003f,.026f},.0165f,.014f},{{.059f,.005f,.031f},.015f,.013f},
            {{.071f,.009f,.033f},.0138f,.012f},{{.082f,.0128f,.035f},.0137f,.0129f},
            {{.091f,.0177f,.039f},.0131f,.0122f},{{.098f,.0227f,.043f},.0116f,.0107f},
            {{.103f,.0272f,.047f},.0119f,.0106f},{{.107f,.0317f,.051f},.0119f,.0104f},
            {{.11f,.0361f,.055f},.0112f,.0098f},{{.112f,.039f,.058f},.0095f,.0086f},
            {{.113f,.041f,.06f},.006f,.0055f},{{.1137f,.042f,.061f},.0017f,.0016f}};
        chasedDigit(h,thumb,normalize(V3{.864f,-.361f,-.531f}),true,f);
    } else if(clasp) {
        model(h,f,{{{.018f,.004f,.022f},.011f},{{.029f,.01f,.039f},.017f},
            {{.041f,.021f,.053f},.014f},{{.041f,.039f,.066f},.012f},
            {{.03f,.051f,.081f},.0127f},{{.019f,.053f,.093f},.011f},
            {{.006f,.055f,.104f},.0108f},{{-.004f,.056f,.108f},.0092f},
            {{-.011f,.054f,.11f},.0058f},{{-.013f,.052f,.11f},.002f}},X,rich?25:14,4);
    } else {
        if(act==cup) {
            b={.056f,.008f,.039f}; c={.078f,.016f,.054f}; e={.099f,.0295f,.07f};
            model(h,f,{{{.012f,.009f,.013f},.009f},{{.03f,.01f,.037f},.017f,.011f},
                {{.051f,.011f,.048f},.012f,.008f},{{.067f,.015f,.054f},.007f,.006f}},X,n,k);
        }
        if(act==brace) {
            b={.052f,.008f,.041f};c={.067f,.011f,.056f};e={.079f,.014f,.077f};
        }
        model(h,f,{{{.022f,.004f,.012f},.011f},{{.03f,.009f,.031f},.017f},
            {b,.013f},{mix(b,c,.42f),.0115f},{c,.0129f},{mix(c,e,.37f),.0105f},{mix(c,e,.69f),.0113f},
            {e,.008f},{e+.004f*normalize(e-c),.003f}},X,n,k+1);
    }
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
    // Resolve the outside of the elbow explicitly. Ulnar and radial
    // profiles separate at the elbow and spiral towards the palm.
    const Cut armAxis[]={
        {shoulder-a*.053f-X*(side*.024f),.029f,.04f},
        {shoulder-a*.031f-X*(side*.014f),.049f*sex,.052f*sex},
        {shoulder+a*.019f-X*(side*.003f),.058f*sex,.064f*sex},
        {mix(shoulder,elbow,.286f),.046f*sex,.057f*sex},
        {mix(shoulder,elbow,.469f)-away*.006f,.042f*sex,.052f*sex},
        {mix(shoulder,elbow,.645f)-away*.003f,.038f*sex,.046f*sex},
        {elbow-.061f*a,.032f*sex,.038f*sex},
        {elbow-.029f*a+.006f*b,.036f*sex,.033f*sex},
        {elbow+.023f*b-.009f*a,.036f*sex,.034f*sex},
        {mix(elbow,wrist,.27f),.035f*sex,.041f*sex},
        {mix(elbow,wrist,.466f),.034f*sex,.0355f*sex},
        {mix(elbow,wrist,.658f),.029f*sex,.026f*sex},
        {mix(elbow,wrist,.817f),.025f*sex,.02f*sex},
        {wrist-normalize(mix(b,handPose.z,.27f))*.022f,.0264f,.0186f},
        {wrist,.0278f,.0189f},
        {wrist+handPose.z*.015f,.025f,.014f}};
    bool serving=act==cup&&d.bronze;
    std::vector<Cut> limb(std::begin(armAxis),std::end(armAxis));
    if(serving) {
        // Continue the oval section beyond the bracelet into the heel of
        // the hand. The metacarpals spread and rise into the central boss.
        limb.pop_back();
        const Cut heel[]={{{-.001f,.001f,.016f},.031f,.0187f},
            {{-.003f,.0022f,.034f},.036f,.0183f},{{-.003f,.0046f,.051f},.039f,.0174f},
            {{-.002f,.0066f,.066f},.042f,.0169f},{{-.002f,.0078f,.078f},.041f,.0156f},
            {{-.003f,.009f,.088f},.037f,.0114f},{{-.003f,.01f,.095f},.029f,.005f}};
        for(auto& cut:heel) limb.push_back({point(handPose,cut.p),cut.w,cut.d});
    }
    V3 normal=normalize(cross(b,a));
    if(length2(normal)<.1f) normal=handPose.x;
    V3 wide=signNZ(dot(handPose.x,normal))*handPose.x;
    carve(m,serving?104:d.bronze?54:28,serving?189:d.bronze?90:45,[&](float u,float q0) {
        Cut p=spline(limb,q0);
        float delta=serving?.002f:.008f,t=q0*(limb.size()-1)/15.f;
        V3 tangent=normalize(spline(limb,q0+delta).p-spline(limb,q0-delta).p);
        V3 edge=normalize(cross(mix(normal,wide,ramp((t-.532f)*2.76f)),tangent));
        V3 axis=normalize(cross(tangent,edge));
        float x=sinf(u), z=cosf(u),outer=dot(axis*x+edge*z,away);
        float ridge=.006f*bell((t-.16f)/.098f)*ramp(x*side+.45f);
        ridge+=.0065f*bell((t-.306f)/.073f)*ramp(-outer*1.6f);
        ridge+=.0037f*bell((t-.25f)/.097f)*ramp(outer);
        ridge+=.009f*bell((t-.498f)/.055f)*ramp(outer);
        ridge-=.004f*bell((t-.503f)/.018f)*ramp(-outer);
        ridge+=.006f*bell((t-.615f)/.087f)*bell((x+.41f*side)/.54f);
        ridge+=.0037f*bell((t-.884f)/.04f)*ramp(x*side);
        ridge+=(serving?.00039f:.0015f)*cosf(9*u+t*5)*bell((t-.81f)/.14f);
        if(serving) {
            ridge+=.009f*bell((t-1.082f)/.132f)*ramp(-1.3f*x)*bell(z/.81f);
            ridge+=.0031f*bell((t-1.174f)/.104f)*ramp(1.6f*z)*ramp(1.7f*x);
            ridge+=.0011f*bell((t-1.189f)/.133f)*ramp(1.8f*z)*cosf(13*x+.59f);
            ridge+=.00047f*bell((t-.973f-.012f*x)/.016f)*ramp(-1.8f*z);
        }
        if(act==brace) ridge+=.011f*bell((t-.528f)/.105f)+.003f*bell((t-.673f)/.13f);
        V3 q=p.p+axis*((p.w+ridge)*x)+edge*((p.d+ridge)*z);
        if(act==brace) q.y=std::max(.0005f,q.y);
        return q;
    },[&](float,float t){
        if(serving&&t*21.f>11.84f) return handGold;
        return d.skin();
    });
    if(d.bronze) {
        for(int i=0;i<2;++i) {
            V3 u=normalize(cross(b,fabsf(b.y)>.77f?Z:Y));
            fillet(m,i?d.pin():shade,wrist-b*(.063f-.01f*i),b,u,.0291f,.0036f,
                serving?92:42,serving?24:8);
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
    V3 shin=normalize(cross(b,ridge));
    // The medial head of the calf reaches lower. The tibial crest
    // continues below the kneecap and recedes at the ankle tendons.
    const Cut profile[]={{hip,.083f},{hip+.095f*a,.096f,.101f},
        {mix(hip,knee,.55f),.078f,.084f},{knee-.106f*a,.064f,.076f},
        {knee-.061f*a+shin*(.005f*s),.054f,.065f},
        {knee-.031f*a+shin*(.003f*s),.052f,.057f},
        {knee+ridge*.003f,.051f,.052f},{knee+b*.042f-ridge*.005f,.047f,.052f},
        {mix(knee,ankle,.178f)-.012f*ridge,.046f,.054f},
        {mix(knee,ankle,.292f)-.017f*ridge,.049f,.058f},
        {mix(knee,ankle,.422f)-.021f*ridge-shin*(s*.003f),.05f,.061f},
        {mix(knee,ankle,.591f)-.015f*ridge,.041f,.051f},
        {mix(knee,ankle,.743f)-.009f*ridge,.032f,.042f},
        {ankle-.054f*b,.026f,.034f},{ankle-.022f*b,.027f,.032f},
        {ankle,.028f,.033f},{ankle-.035f*Y,.026f}};
    carve(m,d.bronze?44:20,d.bronze?80:32,[&](float u,float t){
        Cut h=spline(profile,t);
        V3 along=normalize(spline(profile,t+.01f).p-spline(profile,t-.01f).p);
        V3 width=normalize(cross(along,ridge)),depth=normalize(cross(width,along));
        float x=sinf(u),z=cosf(u),in=x*s;
        float patella=.012f*bell((t-.358f)/.046f)*ramp(z*2)*bell(x/.541f);
        float vastus=.008f*bell((t-.28f)/.063f)*ramp(2*in)*ramp(z+.5f);
        float calf=.009f*bell((t-.598f-.044f*in)/.084f)*ramp(-z+.18f)*bell((fabsf(x)-.58f)/.421f);
        float tibia=.0057f*bell((t-.604f)/.204f)*ramp(z)*bell((x-.2f*s)/.263f);
        float ankleBone=.006f*bell((t-.906f+.026f*in)/.037f)*ramp(fabsf(x)*2-1);
        float achilles=.006f*bell((t-.81f)/.109f)*ramp(-z)*bell(x/.386f);
        float amount=patella+vastus+calf+tibia+ankleBone+achilles;
        return h.p+width*((h.w+amount)*x)+depth*((h.d+amount)*z);
    },solid(d.skin()));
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
        float w=mix(.17f,.086f,u)+.553f*fabsf(q.x-p.x)+.031f*(1-t);
        float r=mix(.136f,.098f,u)+.241f*fabsf(q.z-p.z)+.019f*(1-t);
        float waist=ramp((y-hip.y+.038f)/.166f);
        w-=.039f*waist;
        r-=.031f*waist;
        // Differentiate compressed and stretched cloth. A few deep cut
        // troughs diverge from the girdle, then splay over the bent knee.
        float phi=a+.14f*sinf(2*a+t*2+d.seed)+.057f*cosf(a*4+t*2)+wind*t;
        float flex=ramp(z*2)*bell((x-.59f)/.44f)*bell((y-.504f)/.232f);
        float fold=.009f*sinf(5*phi+t+d.seed);
        int cuts=shortDress?9:11;
        for(int i=0;i<cuts;++i) {
            float v=TAU*i/cuts,offset=sinf(1.7f*i+d.seed);
            float line=v+.157f*offset+.23f*t*sinf(v*3+d.seed)+.44f*wind*t;
            float dist=2*sinf((phi-line)*.5f);
            float size=(.095f+.028f*offset)*(1.1f-.25f*t);
            float cut=.013f*bell((dist+.104f)/(.027f+size))-.032f*bell(dist/size);
            float opening=.93f+.31f*cosf(3.2f*i+d.seed);
            fold+=cut*opening;
            if(i%3!=0) {
                float angle=wind*4+offset;
                float fork=dist-.214f*t-.234f*angle*t*(1-t);
                fold-=.014f*bell(fork/(.68f*size))*bell((t-.71f)/.282f);
            }
        }
        fold=fold*(1-.89f*flex)+.015f*flex+.006f*sinf(29*t+3*x+d.seed)*bell((t-.82f)/.14f);
        fold+=.009f*bell((t-.49f)/.24f)*ramp(z)*sinf(18*t+3.1f*x+d.seed);
        // Folds under tension run away from the advancing knee. They
        // fan to the edge across one thigh, then die under the girdle.
        float crease=t-.434f-.22f*x+.052f*sinf(d.seed);
        crease+=.137f*x*x;
        float side=ramp(1-1.69f*x)*ramp(z*2.1f);
        fold+=side*(.018f*bell(crease/.057f)-.019f*bell((crease-.063f)/.046f)
            +.014f*bell((crease-.149f-.08f*x)/.071f));
        float trail=wind*sq(1-t);
        float shift=.517f*(q.z-p.z)*x;
        float lifted=(shortDress?.077f:.054f)*sq(1-t)*sq(.5f+.5f*sinf(a+d.seed));
        if(!shortDress) lifted+=.087f*sq(1-t)*sq(x)*ramp(3.7f*wind*x+.42f);
        return V3{c.x+(w+fold)*x+trail,y+lifted+.166f*fabsf(trail)*(1+x*signNZ(wind)),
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
        float phi=a+.193f*sinf(2*a+3*t+d.seed)+.065f*sinf(4*a)*k;
        float patch=bell((u-1.29f+.015f*x)/.093f)*ramp(z*3);
        float chest=(d.woman?.041f:.021f)*patch*bell((fabsf(x)-.43f)/.379f);
        chest-=.008f*bell(x/.16f)*patch;
        float pinch=bell((u-1.113f)/.079f);
        float rise=61*u-3.1f*x+4*x*x+1.8f*d.seed;
        float r=.0045f*sinf(9*phi+4*t)*(1-.88f*patch)+.002f*sinf(5*a+7*t);
        r+=pinch*(.007f*cosf(rise)+.0034f*cosf(2*rise)+.0042f*sinf(12*phi));
        float high=sin(1.95f*d.seed);
        float drape=104*u-9*x*x+high*x*6+1.14f*d.seed;
        r+=.0061f*(sinf(drape)+.31f*cosf(2*drape))*ramp(z*2)*bell((u-1.363f)/.084f);
        // Narrow ridges beside each brooch open out over the chest.
        float pin=bell((u-1.33f)/.156f)*ramp(1.98f*z);
        for(float side:{-1.f,1.f}) {
            float v=x*side-.79f+(1.437f-u)*(1.95f-.94f*high*side);
            r+=pin*(.0095f*bell(v/.114f)-.0122f*bell((v-.129f)/.098f));
            v-=.247f+.316f*(1.34f-u);
            r+=pin*(.009f*bell(v/.09f)-.0095f*bell((v-.098f)/.096f));
        }
        r+=.007f*bell((u-1.248f-.094f*x*high)/.152f)*ramp(z)*cosf(8*x-9*u);
        r+=.005f*cosf(12*phi)*ramp(-z)*k;
        float shift=.019f*sinf(d.seed*4)*bell((u-1.15f)/.11f);
        return c.p+V3{x*(c.w+r+(d.woman?-.009f:.022f)*k)+shift,
            -x*.013f*k-ramp((t-.74f)/.26f)*(.066f*sq(z)*ramp(1.7f*z)-.012f),
            z*(c.d+r)+chest-.008f*bell((u-1.212f)/.025f)*ramp(z)};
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

// A second length of wool slung over the back comes up over the shoulder,
// bunches at the brooch and spreads in a scalloped diagonal to the belt.
// Actual thickness is retained around the free selvedge.
void shoulderFold(Mesh& m,const Drapery& d,Affine chest,float side,bool seated) {
    const Cut fall[]={
        {{-.055f,.941f,.011f},.05f,.017f},{{-.093f,1.006f,.067f},.076f,.027f},
        {{-.096f,1.094f,.119f},.098f,.027f},{{-.017f,1.202f,.151f},.128f,.025f},
        {{.074f,1.289f,.153f},.102f,.024f},{{.126f,1.37f,.109f},.083f,.021f},
        {{.154f,1.447f,.032f},.061f,.016f},{{.137f,1.454f,-.039f},.068f,.019f},
        {{.094f,1.344f,-.112f},.104f,.025f},{{-.029f,1.198f,-.133f},.133f,.031f},
        {{-.115f,1.039f,-.077f},.082f,.026f},{{-.111f,.956f,-.015f},.043f,.024f}};
    Mesh cloth;
    carve(cloth,52,54,[&](float a,float t) {
        Cut h=spline(fall,t);
        float x=sinf(a),z=cosf(a);
        V3 down=normalize(spline(fall,t+.004f).p-spline(fall,t-.004f).p);
        V3 front=normalize(cross(X,down)),wide=normalize(cross(down,front));
        float gather=bell((t-.34f)/.235f);
        float line=x+.124f*cosf(7*t)+gather*(.342f*t+.18f)*x*x;
        float pleat=.012f*cosf(10*line+1.98f*t)+.005f*cosf(19*line-2*t+d.seed);
        float shift=(seated?.021f:0)*bell((t-.086f)/.092f);
        V3 v=h.p+wide*(x*h.w)+front*((h.d+pleat)*z+shift);
        v+=V3{-.02f,.022f,-.047f}*sq(x)*gather;
        return v;
    },[&](float a,float t){
        if(fabsf(sinf(a))>.935f) return d.edge;
        if(fabsf(sinf(a))>.815f&&cosf(t*204)>.125f) return d.cloth;
        return d.sash;
    });
    append(m,cloth,chest*scale({side,1,1}));
}

// Himation caught high on one shoulder, passing under the other arm
// and falling in nested hanging arcs across the thighs.
void wrap(Mesh& m,const Drapery& d,float side,float drop) {
    auto mantle=[=](float a,float t) {
        float x=sinf(a),z=cosf(a),u=x*side;
        float top=1.234f+.234f*u+.011f*z;
        float bottom=drop+.275f*u+.12f*sq(u)-.039f*z;
        float y=mix(bottom,top,t)+.064f*sq(x)*sinf(PI*t);
        float k=ramp((y-1.14f)/.292f);
        float notch=bell((y-1.063f)/.12f);
        float r=.008f*cosf(a*8+t*4)+.006f*cosf(12*a+t*4)*ramp(-z);
        for(int j=0;j<5;++j) {
            float line=.053f+.156f*j+.064f*sinf(j*4+.76f)+u*(.092f+.022f*j)+.051f*x*x;
            float dist=t-line;
            r+=(.008f*bell((dist+.041f)/.049f)-.024f*bell(dist/.022f))*(.74f+.27f*cosf(a+j*2.43f));
        }
        float pinch=u+.11f-.91f*t;
        r+=(.015f*bell((pinch+.106f)/.108f)-.014f*bell(pinch/.058f))*ramp(1.6f*z);
        r-=.007f*bell((u-.37f)/.193f)*ramp(-z);
        r=r*(1-.57f*k)-.041f*ramp((t-.955f)*22);
        return V3{x*(.221f-.054f*notch-.056f*k+r)-.002f*side*(1-t),
            y+.012f*cosf(2*a+d.seed)*(1-t)-.025f*ramp((t-.955f)*22),
            z*(.166f-.037f*notch-.029f*k+r)+.039f*(1-t)+.042f*k*ramp(z)};
    };
    int n=d.bronze?172:82;
    carve(m,n,d.bronze?88:39,mantle,[=](float,float t) {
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
    },[](float a,float t){
        if(fabsf(t-.464f)<.031f||fabsf(t-.391f)<.01f) return gilt;
        // Thin gold leaf remains on the convex ribs, darkening to the
        // original alloy at the root of each recess. Keep the rim intact.
        if(t<.369f) {
            float rubbed=.5f+.5f*cosf(24*a);
            if(rubbed<.083f&&t>.18f&&t<.343f) return cast;
            float taper=ramp((t-.146f)*8.01f);
            float wear=.855f+.285f*rubbed+.072f*sinf(3*a);
            return Finish{GOLD,tint(V3{.54f,.457f,.452f}*(wear*(.65f+.35f*taper)))};
        }
        return t<.69f?polished:cast;
    });
    for(int i=0;i<48;++i) {
        float a=TAU*i/48;
        leaf(bowl,polished,dir(a)*.139f+Y*.01f,dir(a)*.1495f+Y*.022f,
            normalize(dir(a)-Y),.0045f,.0017f,6);
    }
    fillet(bowl,gilt,Y*.022f,Y,X,.1492f,.0018f,120);
    append(m,bowl,translate(p)*scale(radius/.16f)*rotX(.015f));
}
void spray(Mesh& m,Affine grip,float height,int count) {
    V3 inHand=point(grip,{0,.026f,.109f});
    auto stem=[&](float t) {
        V3 run=inHand+V3{.081f*t+.042f*sq(t)+.028f*sinf(t*8),height*t,.046f*t+.026f*sinf(11*t)};
        return mix(inHand+grip.x*(t*height),run,ramp((fabsf(t)-.066f)/.249f));
    };
    carve(m,28,93,[&](float a,float u){
        float t=mix(-.228f,1.01f,u);
        V3 along=normalize(stem(t+.004f)-stem(t-.004f)),wide=normalize(cross(along,Z));
        float r=.0108f-.0084f*t+.00146f*bell((t+.138f)/.039f);
        r*=1+.065f*cosf(5*a-3*t)+.04f*cosf(7*a+4*t);
        return stem(t)+(wide*sinf(a)+cross(wide,along)*cosf(a))*r;
    },[](float,float u){return u<.139f||u>.302f?cast:polished;});
    for(int i=0;i<count;++i) {
        float u=(i+.5f)/count,t=.185f+.739f*u;
        V3 p=stem(t),d=dir(i*2.4f);
        V3 v=(.17f-.077f*u)*d+(.11f+.047f*u)*Y;
        V3 b=p+v*.343f-Y*.018f;
        model(m,cast,{{p,.005f},{b,.0033f},{mix(b,p+v,.56f)+X*.012f,.003f},{p+v,.0018f}},X,10);
        for(int j=0;j<5;++j) {
            float a=j*.25f,twist=.68f*sinf(i*7+j*1.9f);
            V3 q=mix(b,p+v,a)+X*.0117f*sinf(a*PI);
            V3 axis=normalize(d+(1.12f+twist)*Y+(j%2?1.f:-1.f)*cross(d,Y)*1.14f);
            V3 wide=normalize(cross(axis,Z+X*twist)),up=cross(wide,axis);
            auto blade=[&](float angle,float k) {
                float x=sinf(angle),z=cosf(angle),bulge=powf(sinf(k*3.128f)+.011f,.711f);
                float roll=twist*(k-.4f)*1.84f;
                float w=x*.013f*bulge;
                float h=bulge*(.0018f*z+.006f*sq(x)+.0023f*bell(x/.217f));
                return q+axis*((.109f+.023f*twist)*k)+wide*(w*cosf(roll)-h*sinf(roll))
                    +up*(w*sinf(roll)+h*cosf(roll)+.019f*bulge)+.012f*Y*sq(k);
            };
            carve(m,12,11,blade,[&](float angle,float) {
                return cosf(angle)>.947f?polished:cosf(angle)<0?shade:cast;
            });
            if(j==0||(j==2&&i%2)) {
                V3 foot=q+V3{twist*.017f,-.018f,.004f};
                model(m,cast,{{q,.002f},{foot,.0022f}},X,7);
                model(m,shade,{{foot,.005f},{foot-.006f*Y,.01f},
                    {foot-.018f*Y+d*.002f,.011f},{foot-.028f*Y+d*.006f,.004f}},X,12,3);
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
    V3 l{-.107f,.493f,.049f}, r{.073f,.471f,.118f},
        a{-.106f,0,.033f}, b{.137f,0,-.106f};
    V3 hip=hips-X*.052f;
    Affine turn=translate(hip)*rotY(.235f)*rotZ(-.112f)*rotX(.035f)*translate(-hips);
    leg(m,d,hip-X*.067f,l,a,-.21f,-1);
    leg(m,d,hip+X*.067f,r,b,.39f,1);
    skirt(m,d,hip,l,r,a,b,.098f);
    bodice(m,d,turn);
    Mesh mantle;
    wrap(mantle,d,1,.418f);
    append(m,mantle,translate(-.026f*X)*rotY(.179f));
    arm(m,d,-1,point(turn,clavicle(-1)),{-.274f,1.077f,.169f},bearing,cup);
    arm(m,d,1,point(turn,clavicle(1)),{.261f,1.056f,-.077f},
        palm({.18f,.869f,.112f},{-.534f,-.234f,.848f},-Z),drape);
    t.put("sculpture.libation",std::move(m),pose);
    t.head("sculpture.libation",pose*turn,knot,true,-.536f,.133f,.046f);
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
    t.view("libation-wrist",pose,{.524f,1.025f,.665f},{-.204f,1.113f,.393f},21);
    t.view("libation-profile",pose*bearing,{-.597f,-.039f,.094f},{-.009f,.012f,.075f},19,10);
    t.view("libation-inside",pose*bearing,{-.231f,.531f,.416f},{0,.062f,.092f},32,10);
    t.view("libation-elbow",pose,{-.835f,1.05f,-.67f},{-.225f,1.2f,.23f},39);
    t.view("libation-stance",pose,{-1.572f,.862f,2.56f},{-.058f,.881f,.05f},36);
    t.view("libation-robe",pose,{.593f,.772f,1.519f},{-.051f,.745f,.093f},47);
    for(int frame:{1259,1260,1291,1295,1296})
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
    hip=hips+V3{.065f,-.021f,.013f};
    l={-.086f,.454f,.124f};r={.114f,.484f,.061f};
    a={-.172f,0,-.081f};b={.117f,0,.071f};
    turn=translate(hip)*rotY(-.308f)*rotZ(.164f)*rotX(-.094f)*translate(-hips);
    leg(second,youth,hip-X*.064f,l,a,-.634f,-1);
    leg(second,youth,hip+X*.064f,r,b,.139f,1);
    skirt(second,youth,hip,l,r,a,b,.516f,-.058f);
    bodice(second,youth,turn);
    V3 grip{.342f,1.267f,.357f};
    Affine branch=palm(grip,{.338f,.224f,1},-X);
    arm(second,youth,1,point(turn,clavicle(1)),{.243f,1.124f,.142f},branch,bough);
    arm(second,youth,-1,point(turn,clavicle(-1)),{-.337f,1.086f,-.035f},
        palm({-.194f,1.208f,.164f},{.839f,.409f,.37f},-Z),open);
    t.put("sculpture.spray",std::move(second),pose);
    t.head("sculpture.spray",pose*turn,cropped,true,.667f,.041f,-.11f);
    Mesh branchwork;
    spray(branchwork,branch,.748f,10);
    t.put("sculpture.spray.olive",std::move(branchwork),pose);
    t.view("spray-face",pose,{-.73f,.54f,4.86f},{0,.688f,0},40);
    t.view("spray-oblique",pose,{3.66f,.83f,-1.52f},{0,.64f,.097f},46);
    t.view("spray-join",pose,{.519f,.422f,.994f},{0,.052f,0},36);
    t.view("spray-detail",pose,{-.25f,1.572f,1.591f},{.123f,1.602f,.274f},57);
    t.view("spray-grip",pose,{-.358f,1.305f,.766f},{.366f,1.291f,.443f},25);
    t.view("spray-thumb",pose,{-.138f,1.286f,.757f},{.35f,1.29f,.452f},16.5f);
    t.view("spray-knuckle",pose,{.871f,1.482f,.729f},{.362f,1.294f,.459f},18);
    t.view("spray-tip",pose,{.011f,1.747f,1.105f},{.474f,1.816f,.48f},38);
    t.view("libation-carving",translate(offering),{.494f,-.229f,.35f},{.046f,-.024f,.059f},17);
    t.view("spray-hips",pose,{.664f,.616f,1.338f},{0,.567f,.043f},46);
    t.view("spray-stance",pose,{1.554f,1.052f,2.728f},{.094f,.942f,.058f},39);
    t.view("spray-breast",pose,{-.439f,1.302f,1.388f},{.021f,1.311f,.07f},39);
    t.view("spray-step",pose,{-.688f,.337f,.996f},{-.041f,.355f,.043f},39);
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

// Trace the warp from hem to waist. Two guides follow the front of the
// shin and kneecap and the back of the calf and loaded seat respectively.
// Between the knees the wool hangs free. Over the thigh it is pulled taut.
void sittingWool(Mesh& m,const Drapery& d,float slant) {
    const Cut outside[]={
        {{0,.064f,.453f},.232f},{{0,.108f,.447f},.219f},
        {{0,.203f,.428f},.198f},{{0,.295f,.412f},.184f},
        {{0,.393f,.41f},.185f},{{0,.454f,.424f},.19f},
        {{0,.511f,.412f},.204f},{{0,.545f,.377f},.212f},
        {{0,.558f,.334f},.205f},{{0,.562f,.278f},.201f},
        {{0,.571f,.217f},.196f},{{0,.594f,.154f},.185f},
        {{0,.641f,.119f},.166f},{{0,.672f,.098f},.136f}};
    const Cut inside[]={
        {{0,.068f,.137f},.228f},{{0,.108f,.158f},.219f},
        {{0,.204f,.196f},.197f},{{0,.308f,.211f},.187f},
        {{0,.361f,.223f},.183f},{{0,.399f,.211f},.179f},
        {{0,.425f,.164f},.171f},{{0,.421f,.099f},.168f},
        {{0,.421f,.013f},.184f},{{0,.434f,-.077f},.183f},
        {{0,.466f,-.122f},.169f},{{0,.516f,-.139f},.169f},
        {{0,.593f,-.129f},.156f},{{0,.663f,-.095f},.119f}};
    const float handed=slant>0?1.f:-1.f;
    auto edge=[=](float a,float t) {
        float x=sinf(a),z=cosf(a);
        return t-.78f+.093f*handed*x+.039f*z*z-.061f*sinf(2*a+d.seed)*z;
    };
    auto get=[&](float a,float t) {
        Cut f=spline(outside,t),b=spline(inside,t);
        float x=sinf(a),z=cosf(a),across=ramp(.5f+z*.5f);
        float lift=sin(d.seed*3.1f);
        float seat=ramp((t-.317f)*3.94f);
        float turn=ramp((t-.368f)*3.54f)*(1-ramp((t-.807f)*5.01f));
        float tilt=slant*x*(1.27f-.91f*seat);
        float knee=bell((fabsf(x)-.578f-.071f*lift)/.286f)*bell((t-.543f-.039f*handed*x)/.178f);
        float cleft=bell((x-.124f*lift-.066f*cosf(7*t))/.234f);
        V3 centre=mix(b.p,f.p,across);
        centre.x=x*mix(b.w,f.w,across)+slant*seat*(-.43f-.19f*z);
        centre.z+=tilt*(1-.47f*seat)+.016f*lift*ramp(2*t);
        centre.y+=.018f*x*handed*turn*across;
        float angle=a+.069f*sinf(d.seed+6*t)+.088f*cosf(3*a+.41f*d.seed)+.107f*x*t;
        float flute=.009f*cosf(13*angle)+.006f*cosf(23*angle+.731f)+.008f*sinf(8*angle);
        for(float sign:{1.f,-1.f}) {
            float fold=x-.55f*sign-.072f*lift+(.171f*sign+.061f*sinf(d.seed+2*a))*ramp(2*t);
            flute+=ramp(2*z)*(.023f*bell((fold+.102f)/.117f)-.021f*bell(fold/.079f));
        }
        float bend=ramp(1.68f*z)*ramp((.607f-t)*4);
        float relief=flute*(1-.861f*seat)-.061f*cleft*bend;
        relief+=ramp(2*z)*(.037f*knee-.048f*cleft*turn);
        relief+=.009f*cosf(33*t-4.8f*x*x+3.6f*handed*x)*bend*bell(x/.417f);
        // Side creases converge behind the knee and turn over the lap.
        float v=edge(a,t);
        float hem=.019f*bell((v+.009f)/.032f)-.017f*bell((v+.045f)/.021f);
        float pulled=v+.13f-.073f*x*handed-.098f*x*x;
        hem+=.013f*bell(pulled/.034f)-.011f*bell((pulled+.03f)/.014f);
        float tucked=v-.112f+.116f*x*handed;
        hem+=.012f*bell(tucked/.032f)-.014f*bell((tucked+.036f)/.021f);
        relief+=hem*ramp(1.63f+2.6f*z)*(1-.59f*knee);
        float fan=t-.464f+.045f*x*handed+.083f*sin(a+d.seed)*z;
        relief+=bell(fan/.174f)*sq(x)*(.012f*cosf(33*fan)+.0045f*cosf(67*fan));
        centre.x+=x*relief;
        centre.y+=relief*z*turn+.013f*sinf(3*a+1.7f*d.seed)*bell(t/.15f);
        centre.z+=relief*z*(1-turn*.95f);
        return centre;
    };
    carve(m,142,107,get,[&](float a,float t){
        if(t<.022f||fabsf(t-.054f)<.012f) return d.edge;
        if(t<.045f) return cosf(29*a)>-.41f?linen:d.edge;
        if(fabsf(edge(a,t))<.011f) return d.edge;
        return d.sash;
    });
}

void foldedLap(Mesh& m,const Drapery& d,float slant,bool listener) {
    if(listener) {
        sittingWool(m,d,slant);
        return;
    }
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
        float phi=a+.143f*sinf(2*a+3*t+d.seed)+.062f*cosf(3*a+d.seed);
        float fold=(.012f*cosf(10*phi)+.007f*sinf(21*phi+3*t)+.009f*cosf(a*5))*(1-.76f*k);
        float swag=.026f*sinf(28*t-6*x*x+2.29f*x+d.seed)*ramp(1.82f*z)*bell(x/.54f);
        float bend=.066f*ramp(2*z)*bell(x/.406f)*bell((t-.473f)/.472f);
        float knee=.067f*ramp(2*z)*bell((fabsf(x)-.612f)/.32f)*bell((t-.517f)/.195f);
        float front=ramp(2*z)*bell((t-.211f)/.271f);
        float slit=x-.094f*sinf(5*t+d.seed);
        fold+=front*(.021f*bell((slit+.152f)/.091f)-.023f*bell(slit/.077f));
        for(float s:{-1.f,1.f}) {
            float u=x*s-.615f-.051f*sinf(t*8);
            fold+=front*(.024f*bell((u-.188f)/.079f)-.016f*bell((u-.097f)/.088f));
            fold+=front*(.012f*bell((u+.214f)/.061f)-.018f*bell((u+.314f)/.067f));
        }
        float load=.76f*slant*x*bell((t-.61f)/.19f);
        return h.p+V3{(h.w+fold)*x+load,.015f*sinf(a*3+1)*(1-t)+slope+swag*k-bend*k+knee*k+load,
            (h.d+fold)*z+slope*1.74f+swag*(1-k)-bend+knee*(1-.34f*k)};
    };
    carve(m,120,54,get,[&](float a,float t){
        if(t<.061f||t>.893f) return d.edge;
        if(t<.096f&&cosf(24*a)>0) return linen;
        return d.sash;
    });
    if(listener) return;
    // A second length over the thighs. The back of the cloth rests on
    // the chair while its front edge falls obliquely across both knees.
    const Cut thighs[]={{{0,.421f,.148f},.212f,.227f},
        {{0,.455f,.138f},.217f,.264f},{{0,.515f,.122f},.212f,.271f},
        {{0,.607f,.073f},.191f,.229f},{{0,.665f,0},.172f,.142f}};
    carve(m,84,19,[&](float a,float t){
        Cut c=spline(thighs,t);
        float x=sinf(a),z=cosf(a);
        float fold=.006f*sinf(a*11+3*t)+.014f*sinf(22*t+5*x+2*x*x);
        float gather=ramp(1.4f*z)*(.026f*bell((fabsf(x)-.51f)/.32f)-.041f*bell(x/.416f));
        float bunch=.018f*cosf(29*t-5*x+2*x*x+d.seed)*ramp(z*2);
        return c.p+V3{(c.w+fold)*x,(slant*2.62f*x+gather+.022f*x*x+bunch)*(1-t),
            z*(c.d+fold)+gather+slant*x+bunch};
    },[&](float a,float t){
        if(t<.067f) return d.edge;
        if(t<.133f&&cosf(a*24)>-.243f) return linen;
        return d.sash;
    });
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
    float shift=.062f*sinf(2.61f*d.seed);
    V3 k{-.091f-stride*.6f+shift*.59f,.49f+lift,.081f+shift},
       j{.096f+stride*.52f+shift*.44f,.481f+shift*.53f,.184f-shift*.56f};
    V3 hip=hips+V3{shift,lift,0};
    bool chorus=g.label=="sculpture.west.chorus";
    float angle=chorus?(wind<0?.34f:-.385f):.285f*cosf(2.34f*d.seed);
    Affine chest=translate(hip)*rotZ(lean+shift*.74f)*rotY(angle)*rotX(chorus?.141f:shift)*translate(-hips);
    leg(m,d,hip-X*.07f,k,a,-.34f,-1); leg(m,d,hip+X*.07f,j,b,.23f,1);
    skirt(m,d,hip,k,j,a,b,hem,wind);
    bodice(m,d,chest);
    if(hair==curls||d.seed>3.21f) shoulderFold(m,d,chest,wind>0?-1:1,false);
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
    bool listener=g.label=="sculpture.east.elder"||!g.east;
    foldedLap(m,d,asym,listener);
    float bow=listener?(g.east?.295f:d.woman?-.072f:.253f):high?.154f:.088f+.13f*sinf(d.seed*4);
    float twist=listener?(g.east?.153f:d.woman?-.361f:.294f):-.262f*cosf(1.91f*d.seed);
    Affine torso=translate(hip)*rotZ(lean)*rotY(twist)*rotX(bow)*translate(-hips);
    bodice(m,d,torso);
    if(high||!d.woman||d.seed<.47f) shoulderFold(m,d,torso,high?-1:1,true);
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
    Limb l{{-.331f,.766f,.121f},{-.488f,.918f,.229f},{-.944f,.33f,.27f},Y};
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

void animal(const Group& g,float x,float hand,float size,bool ox,bool turn,V3 graspPoint={}) {
    Mesh m;
    Finish stone=ox?Finish{MARBLE,0xffdfb0}:bare;
    Affine pose=translate({x,.047f,0})*scale({hand*size,size,size});
    // Pelvis, back, withers and brisket form one continuous hide.
    // The ribcage narrows under the hollow in front of the haunch.
    float s=ox?1.f:turn?.692f:.767f;
    V3 poll=ox?V3{.715f,1.069f,.074f}:turn?V3{.833f,.739f,.211f}:V3{.561f,1.397f,.114f};
    V3 nape=ox?V3{.513f,.969f,.026f}:turn?V3{.545f,.91f,.094f}:V3{.426f,1.076f,.042f};
    const Cut hide[]={
        {{-.681f,.821f,0},.078f,.071f},{{-.628f,.852f,0},.219f,.16f},
        {{-.491f,.88f,0},.284f,.213f},{{-.365f,.863f,0},.278f,.201f},
        {{-.247f,.831f,0},.258f,.19f},{{-.078f,.788f,0},.303f,.25f},
        {{.104f,.79f,0},.352f,.262f},{{.229f,.838f,0},.369f,.245f},
        {{.321f,.87f,0},.356f,.231f},{mix(V3{.321f,.87f,0},nape,.56f),.326f,.226f},
        {nape,ox?.307f:.242f,.19f},{mix(nape,poll,.44f)+Y*.014f,.202f,.161f},
        {mix(nape,poll,.815f),.168f,.131f},{poll,.129f,.111f}};
    carve(m,64,82,[&](float a,float t) {
        Cut h=spline(hide,t);
        float y=sinf(a),z=-cosf(a),u=h.p.x;
        float flank=.042f*bell((u+.47f-.091f*y)/.136f);
        flank+=.053f*bell((u-.321f+.106f*y)/.118f);
        flank-=.026f*bell((u-.139f+.119f*y)/.067f);
        flank+=.006f*cosf(49*u-3*y)*bell((u+.087f)/.172f);
        float n=ramp((t-.46f)/.37f);
        V3 axis=normalize(mix(X,normalize(spline(hide,t+.014f).p-spline(hide,t-.014f).p),n));
        V3 up=normalize(cross(Z,axis)),outside=cross(axis,up);
        float crest=.019f*bell((u-.264f)/.178f)*bell(z/.25f)*ramp(y);
        float skin=.012f*sin(46*t+5*y)*n*bell((y+.169f)/.73f);
        float arch=!ox?.071f*bell((u+.217f)/.232f)*ramp(-y):0;
        return h.p+up*(y*h.w*s+crest+arch)+outside*z*s*(h.d+flank*bell((y-.03f)/.67f)+skin);
    },solid(stone));
    if(ox) {
        // Hanging dewlap and strata of compressed skin above it.
        model(m,stone,{{{.342f,.621f,0},.092f},{{.506f,.548f,.013f},.052f,.101f},
            {{.579f,.597f,-.01f},.054f,.114f},{{.611f,.681f,.024f},.048f,.149f},
            {{.68f,.766f,.008f},.05f,.123f},{{.711f,.943f,.034f},.091f,.124f}},Z,28,4);
        for(float side:{-1.f,1.f}) {
            for(int j=0;j<3;++j) {
                V3 u=X*(.031f*j)+Y*(.067f*j)-Z*(.001f*side*j);
                model(m,stone,{{u+V3{.387f,.741f,.162f*side},.025f},
                    {u+V3{.452f,.712f,.144f*side},.042f,.055f},
                    {u+V3{.559f,.719f,.101f*side},.035f,.041f},
                    {u+V3{.634f,.731f,.067f*side},.012f}},Z,15,3);
            }
        }
    }
    for(float b:{-1.f,1.f}) {
        for(int kind=0;kind<2;++kind) {
            bool front=kind==1, raised=front&&b>0&&!turn;
            float t=turn?-b:b;
            V3 p{front?.338f:-.494f,.822f,.147f*b*s};
            V3 joint{front?.285f-.088f*t:-.533f-.115f*t,.361f,.148f*b*s};
            V3 hoof{front?.303f-.158f*t:-.452f-.192f*t,.081f,.152f*b*s};
            if(front&&b<0&&!turn) {
                joint={.238f,.354f,-.143f*s};hoof={.198f,.081f,-.128f*s};
            }
            if(raised) {
                joint=ox?V3{.646f,.515f,.18f}:V3{.576f,.536f,.141f};
                hoof=ox?V3{.487f,.263f,.207f}:V3{.376f,.29f,.168f};
            }
            if(turn&&front&&b>0) {joint.x+=.084f;hoof.x+=.119f;}
            // Elbow folds back, stifle comes forward. The bony point of
            // the hock lies behind the tendon of the hind cannon bone.
            V3 bend=front?mix(p,joint,.51f)-X*(.084f*s):mix(p,joint,.55f)+X*.138f;
            V3 heel=mix(joint,hoof,.751f)-X*(raised?.019f:.029f);
            V3 anchor=p+V3{front?-.116f:.016f,.254f*s,-.086f*b*s};
            V3 approach=mix(bend,joint,.708f),leave=mix(joint,heel,.382f);
            V3 apex=joint+X*(front?.017f:-.026f);
            auto hinge=[&](float u) {return mix(mix(approach,apex,u),mix(apex,leave,u),u);};
            // The broad end of the shoulder blade disappears beneath
            // the ribs. Roll each tendon over the joint on a continuous
            // arc into the narrower shank and the low yielding fetlock.
            const Cut leg[]={
                {anchor,.059f,.091f},{mix(anchor,p,.57f),.111f,.141f},
                {p,.122f,front?.171f:.203f},{mix(p,bend,.48f),.115f,front?.134f:.169f},
                {bend,.090f,front?.094f:.111f},{mix(bend,joint,.424f),.067f,.081f},
                {approach,.052f,.062f},{hinge(.334f),.054f,.061f},
                {hinge(.563f),.053f,.056f},{hinge(.8f),.044f,.049f},{leave,.039f,.044f},
                {mix(leave,heel,.546f),.034f,.042f},{heel,.044f,.05f},
                {mix(heel,hoof,.54f),.041f,.042f},{hoof,.046f,.051f},
                {hoof-Y*.026f,.047f,.053f}};
            carve(m,32,57,[&](float a,float t) {
                Cut c=spline(leg,t);
                V3 axis=normalize(spline(leg,t+.011f).p-spline(leg,t-.011f).p);
                V3 edge=normalize(cross(Z,axis)),along=cross(axis,edge);
                float x=sinf(a),y=cosf(a);
                float lean=x*b;
                float load=bell((t-.217f)/.141f);
                float relief=.019f*load*bell((y+.426f-t*.9f)/.421f)*ramp(2*lean);
                relief-=.011f*load*bell((y-.29f-t*.64f)/.177f)*ramp(2*lean);
                relief+=.009f*bell((t-.481f)/.071f)*ramp(front?y:-y);
                relief+=.006f*bell((t-.683f)/.151f)*bell((fabsf(x)-.64f)/.191f);
                relief+=.008f*bell((t-.792f)/.055f)*ramp(-y+.25f);
                return c.p+s*(along*x*(c.w+relief)+edge*y*(c.d+relief));
            },solid(stone));
            Mesh cloven;
            for(float side:{-1.f,1.f}) {
                const Cut horn[]={{{.021f,-.081f,0},.073f,.029f},{{.02f,-.078f,0},.078f,.034f},
                    {{.016f,-.067f,0},.075f,.034f},{{.007f,-.039f,0},.063f,.032f},
                    {{.001f,-.021f,0},.053f,.029f},{{0,-.012f,0},.054f,.031f},
                    {{-.005f,.002f,0},.05f,.029f},{{-.007f,.014f,0},.042f,.023f}};
                carve(cloven,24,18,[&](float a,float t) {
                    Cut c=spline(horn,t);
                    float x=sinf(a),z=cosf(a);
                    float width=c.d*(1-.202f*x);
                    return c.p+V3{c.w*x,-.011f*t*x,
                        side*(.032f-.012f*t+.008f*x*(1-t))+width*z};
                },[&](float,float t){return t>.704f?stone:t<.201f?Finish{MARBLE,0x724d3c}:Finish{MARBLE,0xac7044};});
                model(cloven,earth,{{{-.032f,.043f,.022f*side},.012f},{{-.055f,.015f,.034f*side},.004f}},Z,8);
            }
            append(m,cloven,translate(hoof)*rotY(-b*.225f)*rotZ(raised?-.901f:0)*scale({s,1,s}));
        }
    }
    // A stock of laurel left in the same marble eases the bending
    // load at the ankles. The fork and cut branches enter the belly.
    V3 trunk{turn?.034f:-.064f,0,-.012f};
    V3 fork=trunk+V3{.047f,.309f,.032f};
    float support=ox?.559f:.666f;
    Finish bark{MARBLE,0xc09d6f};
    model(m,bark,{{trunk,.114f,.095f},{trunk+Y*.038f,.108f,.092f},
        {trunk+V3{-.018f,.136f,.01f},.072f,.069f},{fork,.059f,.068f},
        {{.025f,support-.102f,0},.085f,.081f},{{.087f,support,0},.091f,.078f}},X,18,4);
    for(float side:{-1.f,1.f}) {
        V3 root=fork+V3{.068f*side,.083f,.027f};
        V3 tip={.179f*side,support+.063f,.021f};
        model(m,bark,{{fork-.091f*Y,.038f},{root,.041f},{mix(root,tip,.61f),.033f},{tip,.052f}},Z,14,4);
        for(int i=0;i<4;++i) {
            V3 u=trunk+Y*(.083f*i+.008f)+X*(.017f*i)+Z*.036f;
            V3 v=u+V3{(.094f+.024f*sinf(i*4))*side,.113f-.017f*i,.061f};
            leaf(m,Finish{MARBLE,0x8c9e86},u,v,Z,.037f,.024f);
        }
    }
    if(ox) {
        model(m,stone,{{{-.531f,1.043f,0},.066f},{{-.679f,1.011f,.016f},.042f},
            {{-.756f,.864f,.024f},.024f},{{-.755f,.672f,.123f},.021f},
            {{-.786f,.506f,.174f},.016f},{{-.854f,.412f,.187f},.019f}},Z,16,4);
        for(int i=0;i<6;++i) {
            float j=i*.2f;
            model(m,earth,{{{-.814f,.454f,.183f},.013f},{{-.892f,.376f,.171f+.029f*j},.019f,.035f},
                {{-.983f,.324f+j*.049f,.168f+.039f*j},.018f,.023f},
                {{-1.07f+j*.034f,.196f+j*.113f,.153f+.042f*j},.003f}},Z,10,3);
        }
    } else {
        V3 tip=turn?V3{-.787f,1.032f,-.038f}:V3{-.751f,1.13f,.076f};
        leaf(m,stone,{-.499f,.859f,0},tip,Z,.074f,.039f);
        leaf(m,linen,{-.597f,.898f,.03f},tip+Z*.008f,Z,.042f,.036f);
    }
    Mesh head;
    model(head,stone,{{{-.08f,-.042f,0},.081f,.076f},{{-.033f,-.056f,0},.16f,.153f},
        {{.071f,-.082f,0},.147f,.168f},{{.151f,-.137f,0},.109f,.121f},
        {{.194f,-.193f,0},.091f,.088f},{{.238f,-.226f,0},.094f,.068f}},Z,20,3);
    if(ox) boss(head,earth,{.231f,-.216f,0},{.082f,.068f,.11f},18);
    else model(head,stone,{{{.124f,-.128f,0},.102f,.089f},
        {{.207f,-.175f,0},.087f,.095f},{{.273f,-.216f,0},.075f,.067f},
        {{.317f,-.239f,0},.067f,.041f}},Z,18);
    for(float side:{-1.f,1.f}) {
        V3 brow{.103f,-.035f,.135f*side};
        boss(head,earth,brow,{.042f,.024f,.013f});
        boss(head,black,brow+Z*(.011f*side),{.024f,.015f,.012f});
        model(head,stone,{{brow+V3{-.038f,-.002f,0},.004f},{brow+V3{-.021f,-.019f,.008f*side},.007f},
            {brow+V3{.013f,-.018f,.009f*side},.008f},{brow+V3{.041f,-.001f,-.014f*side},.006f}},Z,11,3);
        model(head,stone,{{brow+V3{-.049f,.016f,0},.011f},{brow+V3{-.021f,.029f,.011f*side},.017f},
            {brow+V3{.043f,.01f,-.018f*side},.008f}},Z,9);
        boss(head,black,{.286f,-.201f,.069f*side},{.012f,.017f,.012f});
        model(head,stone,{{{.042f,-.002f,.111f*side},.014f},
            {{.124f,-.024f,.116f*side},.024f},{{.197f,-.12f,.093f*side},.017f},
            {{.262f,-.182f,.075f*side},.012f}},Y,12);
        model(head,earth,{{{.027f,-.101f,.133f*side},.006f},
            {{.083f,-.078f,.152f*side},.009f},{{.142f,-.071f,.121f*side},.004f}},Y,10);
        if(ox) leaf(head,stone,{-.044f,-.028f,.111f*side},{-.194f,.027f,.304f*side},Y,.063f,.042f);
        if(ox) model(head,earth,{{{.013f,.008f,.096f*side},.047f},
            {{0,.063f,.186f*side},.045f},{{-.023f,.118f,.249f*side},.031f},
            {{.01f,.19f,.265f*side},.017f},{{.066f,.227f,.258f*side},.002f}},X,12,3);
    }
    model(head,earth,{{{.217f,-.255f,-.09f},.005f},{{.284f,-.267f,0},.007f},
        {{.217f,-.255f,.09f},.005f}},Y,8,4);
    if(!ox) {
        model(head,Finish{MARBLE,0x834c2a},{{{.306f,-.22f,-.069f},.017f},
            {{.312f,-.229f,0},.035f},{{.306f,-.22f,.069f},.017f}},X,14,3);
        // Broad ears and paired tines distinguish the two deer even
        // against the shadow under the cornice.
        for(float side:{-1.f,1.f}) {
            V3 earRoot{-.039f,-.008f,.098f*side};
            V3 earTip=turn?V3{-.156f,.224f,.263f*side}:V3{-.253f,.167f,.268f*side};
            V3 mid=mix(earRoot,earTip,.55f);
            model(head,stone,{{earRoot,.028f},
                {mix(earRoot,earTip,.27f),.047f,.036f},{mid,.072f,.034f},
                {mix(mid,earTip,.57f),.05f,.021f},{earTip,.006f}},X,17,4);
            model(head,earth,{{mix(earRoot,mid,.43f)+Z*.021f*side,.011f},
                {mid+Z*.029f*side,.044f,.015f},
                {mix(mid,earTip,.86f)+Z*.008f*side,.004f}},X,14,3);
            if(turn) continue;
            V3 root{.038f,.033f,.089f*side};
            model(head,earth,{{root,.026f},{root+V3{0,.109f,.037f*side},.024f},
                {root+V3{-.063f,.291f,.063f*side},.02f},{root+V3{-.151f,.407f,.086f*side},.004f}},Z,8);
            model(head,earth,{{root+V3{-.03f,.211f,.051f*side},.018f},
                {root+V3{.063f,.267f,.059f*side},.012f},
                {root+V3{.088f,.378f,.061f*side},.004f}},Z,8);
        }
    }
    Affine front=translate(poll)*rotY(turn?-.354f:ox?-.35f:-.491f)*rotZ(ox?.116f:turn?-.637f:.328f)*scale(ox?1.f:.725f);
    if(ox) {
        Mesh tack;
        fillet(tack,minium,{},X,Y,.106f,.013f,42);
        append(head,tack,translate({.163f,-.151f,0})*rotZ(-.809f)*scale({1,1.08f,1}));
        for(float side:{-1.f,1.f}) {
            model(head,minium,{{{-.049f,.056f,.102f*side},.013f},{{.005f,-.029f,.154f*side},.015f},
                {{.091f,-.123f,.148f*side},.013f},{{.171f,-.153f,.105f*side},.012f}},X,12);
            fillet(head,gilt,{.165f,-.151f,.113f*side},Z,Y,.032f,.007f,24);
        }
        V3 rein=point(front,{.192f,-.142f,.12f}),grip=point(inverse(pose),graspPoint);
        model(m,minium,{{rein,.011f},{mix(rein,grip,.25f)-Y*.037f,.01f},
            {mix(rein,grip,.63f)-Y*.049f,.01f},{grip,.01f},{grip+V3{.069f,.009f,.018f},.01f},
            {grip+V3{.112f,-.097f,.044f},.01f},{grip+V3{.082f,-.263f,.041f},.009f},
            {grip+V3{.041f,-.365f,.091f},.015f}},Z,12,4);
        Mesh collar;
        fillet(collar,minium,{},X,Y,.217f,.019f,36);
        append(m,collar,translate({.533f,.942f,.035f})*rotZ(.538f)*scale({1,1.17f,.958f}));
        rosette(m,gilt,{.534f,.923f,.248f},Z,.061f);
        for(float u:{0.f,.043f})
            model(m,minium,{{{.532f,.919f,.24f},.014f},{{.49f+u,.732f,.236f},.016f,.007f},
                {{.423f+u,.578f,.217f},.016f,.006f}},X,8);
    }
    append(m,head,front);
    float half=(ox?1.09f:.70f)*size;
    g.shoe(x-half,x+half,0,.708f,.047f);
    g.make(std::move(m),pose);
}

// A band of moving water takes the weight of elbow, mantle and feet.
// A low, flat bed fits the sill, hollowing out behind the breakers. The
// wider lip curls back over its own concave face like a cut acanthus.
void tide(const Group& g,float x,float size,float side,float phase) {
    Mesh m;
    constexpr Finish hollow{MARBLE,0x76979e}, shallows{MARBLE,0xacbec3};
    const float first=x+.844f*size;
    float left=x-1.115f*size, right=9.635f+.036f*sinf(phase);
    auto width=[&](float u) {
        return .441f-.18f*ramp((u-first+.184f)*1.184f)-.064f*ramp((u-8.934f)*1.5f);
    };
    auto reeding=[&](float u) {
        return .01f*sinf(8*u+phase)+.008f*sinf(16*u-phase)+.004f*sinf(27*u);
    };
    carve(m,56,227,[&](float a,float t){
        float u=mix(left,right,t);
        auto shape=[](float z){return copysignf(powf(fabsf(z),.314f),z);};
        float y=shape(cosf(a)),z=shape(sinf(a));
        float swell=ramp(11*(fabsf(z)-.883f));
        float along=ramp(3*(u-first+.188f));
        float current=reeding(u+z*.16f+.031f*y);
        // The upper edges pick up over the flat trough, then subside
        // towards the centre of the bed beneath the planted elbow.
        float h=.039f+along*(.041f+.011f*sinf(12*u+phase)+current);
        h+=swell*(.031f+current+.017f*sinf(13*u-3*y))*
            (1-.82f*bell((u-x+.922f*size)/.157f));
        h+=.048f*bell((u-x+.377f)/.224f)*ramp(1.4f-2*z);
        float w=width(u)+reeding(u-.034f*y)+.007f*sinf(9*y-6*u);
        return V3{u,h*(.5f+.5f*y),z*w+.013f};
    },[&](float a,float t) {
        float edge=cosf(a)+.14f*sinf(t*21);
        return edge>.68f&&fabsf(sinf(a))>.57f?linen:edge<-.43f?hollow:shallows;
    });
    g.make(std::move(m),scale({side,1,1}));
    m=Mesh{};

    // Unequal heads break inwards. The section is broad across the bed
    // and narrows at its throat, then thins to an overhanging edge.
    const Cut curl[]={
        {{.561f,.066f,0},.954f,.392f},{{.529f,.219f,0},1,.329f},
        {{.493f,.419f,0},.975f,.256f},{{.432f,.616f,0},.934f,.191f},
        {{.329f,.764f,0},.91f,.149f},{{.203f,.841f,0},.865f,.13f},
        {{.117f,.844f,0},.791f,.108f},{{.043f,.766f,0},.706f,.092f},
        {{.019f,.633f,0},.637f,.068f},{{.061f,.517f,0},.553f,.051f},
        {{.138f,.48f,0},.425f,.025f},{{.17f,.52f,0},.326f,.005f}};
    float split=first+(.429f+.057f*cosf(phase))*(right-first);
    float lip2=split+(.582f+.097f*sinf(phase))*(right-split);
    const float breaks[]={first,split,lip2,right};
    for(int i=0;i<3;i++) {
        float a0=breaks[i],w=breaks[i+1]-a0;
        float bend=phase+4.11f*i;
        float h=(.297f-.084f*i)*(.984f+.091f*sinf(bend));
        float span=width(a0+w*.5f)*.961f;
        auto tip=[&](float a) {
            return .631f+.063f*sinf(4*a+bend)+.026f*sinf(11*a-.4f*bend);
        };
        carve(m,84,64,[&](float a,float t){
            Cut c=spline(curl,t);
            V3 tangent=normalize(spline(curl,t+.005f).p-spline(curl,t-.005f).p);
            V3 normal=cross(Z,tangent);
            float z=sinf(a),v=cosf(a);
            float angle=a+.24f*sinf(3*t+bend)+.125f*sin(5*a+t);
            float flutes=.021f*sinf(13*angle)+.011f*sinf(23*angle+.58f);
            float groove=.026f*bell((t-tip(a))/.079f)-.019f*bell((t-tip(a)+.093f)/.049f);
            V3 p=c.p+normal*v*(c.d+(.68f*flutes+groove)*ramp((1-t)*6));
            float lap=ramp(t*1.96f);
            float roll=.113f*z*sinf(bend)+.038f*sinf(5*z+bend);
            float height=p.y*(1-.232f*z*z+.087f*z*cosf(bend));
            height+=(.097f*sinf(8*z+bend)+.053f*sinf(14*z+.44f*bend))*ramp((t-.47f)*2.51f);
            float dx=p.x+lap*(.094f*z*z+roll+.031f*sinf(9*z+4*t));
            float fold=.046f*bell((z-.894f+.113f*sinf(7*t+bend))/.104f)*sinf(29*t+bend);
            float depth=span*(z*(c.w+flutes+fold)+.112f*sinf(3*t+bend)*lap);
            return V3{a0+w*dx,std::max(.02f,.037f+h*height),depth+.013f};
        },[&](float a,float t) {
            float front=t-tip(a);
            return front>0?linen:front>-.074f?shallows:cosf(a)>.18f?hollow:shallows;
        });
    }
    g.make(std::move(m),scale({side,1,1}));
}

void reclining(const Group& g,float side,bool rear,float size) {
    bool maiden=rear==g.east;
    Finish mantle=g.east?(maiden?earth:Finish{MARBLE,0xc0d7da}):
        (maiden?Finish{MARBLE,0xe08e62}:Finish{MARBLE,0xe5cb91});
    Drapery d{false,linen,mantle,rear?blue:minium,rear?1.9f:.4f,maiden};
    float x=side*(rear?7.412f:7.29f);
    Affine pose=translate({x,.038f,rear?-.023f:.045f})*scale({size*side,size,size});
    tide(g,fabsf(x),size,side,side+(g.east?.51f:3.93f));
    Mesh m;
    V3 hip{0,.196f,0};
    float twist=g.east?(rear?.25f:.038f):(rear?-.171f:-.304f);
    Affine chest=translate(hip)*rotX(rear?.193f:-.12f)*rotZ(rear?.886f:1.031f)*rotY(twist)*translate(-hips);
    bodice(m,d,chest);
    if(!maiden||!g.east) shoulderFold(m,d,chest,rear?1:-1,false);
    V3 elbow{rear?-.601f:-.62f,.041f,maiden?.099f:.064f};
    float swing=maiden?.123f:.183f;
    Limb prop{elbow,elbow+V3{maiden?-.193f:-.159f,-.014f,swing},
        {maiden?-.851f:-.634f,-.026f,maiden?.467f:.711f},-Y,brace};
    Limb free=rear?
        Limb{{-.016f,.545f,.12f},{.177f,.415f,.18f},{.671f,-.754f,.151f},-Z}:
        Limb{{-.142f,.388f,.229f},{-.33f,.408f,.302f},{-.986f,.181f,-.197f},-Z};
    if(!g.east&&rear)
        free=Limb{{-.182f,.576f,.178f},{-.336f,.721f,.174f},{-.762f,.603f,.118f},X};
    if(g.east&&!rear)
        free=Limb{{-.131f,.418f,.199f},{.083f,.312f,.264f},{.861f,-.427f,-.19f},-Z};
    gesture(m,d,chest,prop,free);
    for(float s:{-1.f,1.f}) {
        bool near=s>0;
        V3 k{near?.342f:.408f,near?(rear?.387f:.241f):.124f,s*.115f};
        V3 p{near?(rear?.642f:.724f):.83f,0,s*.106f};
        leg(m,d,hip+s*.064f*Z,k,p,near?1.25f:1.71f,s);
    }
    // Drapery wraps both thighs. Deep oblique grooves gather at the hip.
    const Cut sidecloth[]={{{-.213f,.152f,0},.052f,.132f},{{-.139f,.189f,0},.172f,.176f},
        {{.041f,.187f,0},.184f,.201f},{{.276f,.209f,.012f},.178f,.207f},
        {{.388f,.216f,.019f},.153f,.204f},{{.57f,.136f,.031f},.095f,.171f},
        {{.647f,.121f,.047f},.081f,.155f}};
    auto border=[&](float a,float t) {
        float y=-sinf(a),z=cosf(a);
        return t-.384f+.071f*cosf(a+twist*3)+(.157f+.047f*side)*y
            +.042f*z*z+.026f*sinf(3*a+side);
    };
    // Keep the woven stripe on one pair of rows even where it turns
    // steeply beneath the hand, with more cloth in the hollow of the knee.
    carve(m,154,112,[&](float a,float row){
        float drift=std::clamp(-border(a,.384f),-.192f,.211f);
        float t=row+drift*ramp(row/.384f)*ramp((.932f-row)/.548f);
        Cut c=spline(sidecloth,t);
        float z=cosf(a),phase=twist*6+.32f*side;
        float r=.005f*sinf(35*t+5*z+phase)+.004f*cosf(16*t-4*a);
        float uplift=bell((t-.613f)/.167f);
        float rise=(rear?.142f:.047f)*uplift*ramp(.9f*z+.33f);
        for(int i=0;i<6;++i) {
            float v=.136f+i*.142f+.027f*sinf(phase+i*3.5f);
            float u=t-v-.049f*cosf(a+phase)-(.151f-.079f*v)*sinf(a)+.061f*z*z;
            r+=.012f*bell((u-.028f)/.035f)-.022f*bell(u/.025f);
        }
        r*=1-.67f*ramp(2.3f*z)*uplift;
        float lip=t-.384f-drift;
        r+=.021f*bell(lip/.054f)-.015f*bell((lip-.045f)/.023f);
        // Pinch and release two oblique runs at the raised knee.
        float fan=sinf(a)+.49f+.76f*(t-.57f)+.26f*cosf(t*6+side);
        float tail=ramp((t-.28f)*3.6f)*ramp(2*z);
        for(float path:{fan,fan-.31f,fan-.79f+.31f*t}) {
            r+=tail*(.011f*bell((path-.121f)/.133f)-.014f*bell(path/.107f));
        }
        float fall=rear?.061f:.021f;
        float dip=fall*ramp(z*3.04f)*bell((t-.701f)/.206f)*ramp(1.6f*sinf(a));
        V3 q=c.p+V3{.029f*sinf(2*a),-(c.w+r)*sinf(a)+rise-dip-.037f*ramp(-z),(c.d+r)*z};
        q.y=std::max(.002f,q.y);
        return q;
    },[&](float a,float t){
        if(fabsf(t-.384f)<.01f||t>.954f) return d.edge;
        if(t>.914f&&sinf(18*a)>.26f) return d.edge;
        return d.sash;
    });
    // Rolled himation carries the pelvis. Its front edge bunches
    // against the lower length and turns back under the forearm.
    const Cut roll[]={{{-.551f,.032f,-.017f},.058f,.029f},
        {{-.411f,.044f,.023f},.109f,.051f},{{-.281f,.072f,.036f},.162f,.075f},
        {{-.12f,.094f,.007f},.16f,.086f},{{-.018f,.119f,0},.117f,.056f}};
    carve(m,40,32,[&](float a,float t){
        Cut p=spline(roll,t);
        float u=t+.065f*sinf(2*a)+.044f*cosf(a+twist*3);
        float r=(.009f*sinf(22*u+d.seed)+.007f*cosf(38*u))*sinf(t*PI);
        V3 q=p.p+V3{.033f*cosf(a),-(p.d+r)*sinf(a),(p.w+r)*cosf(a)};
        q.y=std::max(.002f,q.y);
        return q;
    },[&](float,float t){return t<.152f||fabsf(t-.223f)<.016f?d.edge:d.sash;});
    g.t.head(g.label,g.base()*pose*chest,maiden?knot:beard,false,rear?-.433f:.247f,maiden?.118f:-.176f,rear?-.63f:-.711f);
    g.make(std::move(m),pose);

}

void east(Studio& t) {
    enthroned(t);
    Group lead{t,true,"sculpture.east.procession"};
    Affine marshal=translate({-3.532f,.057f,.114f})*rotY(-.66f)*scale(.963f);
    Limb halter{{-.308f,1.167f,.163f},{-.391f,1.084f,.384f},{-.462f,-.313f,.81f},-Y,grasp};
    animal(lead,-5.188f,1,1.005f,true,false,point(marshal,halter.hold()));
    lead.shoe(-4.072f,-2.938f,.021f,.986f);
    body(lead,marshal,
         {false,linen,earth,minium,2.71f,false},curls,-.519f,.208f,
         halter,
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
        {{-.251f,.741f,.143f},{-.139f,.586f,.306f},{.111f,-.236f,.9f},-Y},
        {{.281f,.741f,.117f},{.174f,.891f,.289f},{-.421f,.853f,.276f},-Z},false,.151f);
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
    for(float s:{-1.f,1.f}) {
        std::string half=side+(s>0?"r-":"l-");
        auto frame=[&](std::string name,float x,float h,float wide,float axis){
            t.view(half+name,a,{s*(x+axis),h+.219f,3.28f},{s*x,h,.051f},wide,light);
        };
        frame("surf",7.617f,.454f,23,-.991f);
        frame("shore",7.101f,.515f,19,.623f);
        frame("edge",7.64f,.436f,21,.07f);
        t.view(half+"crest",a,{s*8.926f,.311f,1.171f},{s*8.989f,.158f,.061f},34,light);
        t.view(half+"foam",a,{s*7.855f,.421f,1.365f},{s*8.734f,.156f,.04f},28,light);
        t.view(half+"bank",a,{s*6.639f,.218f,1.402f},{s*6.722f,.222f,.215f},23,light);
        t.view(half+"cloth",a,{s*7.871f,.518f,1.426f},{s*7.482f,.334f,.16f},29,light);
        t.view(half+"support",a,{s*6.297f,.544f,1.321f},{s*6.921f,.34f,.115f},31,light);
        frame("outer",east?5.196f:5.719f,.739f,east?30:24,.628f);
        frame("mid",east?3.462f:3.111f,1.021f,37,-.867f);
        frame("inner",east?1.922f:1.623f,1.236f,43,.643f);
        if(!east) frame("seat",4.37f,.854f,31,-1.296f);
    }
    if(east) {
        t.view(side+"elder",a,{3.369f,1.091f,2.007f},{5.132f,.798f,.032f},36,9);
        t.view(side+"sit",a,{4.239f,1.043f,1.036f},{5.021f,.529f,.14f},27);
        t.view(side+"chair",a,{5.486f,.678f,1.214f},{5.156f,.541f,.015f},34);
        t.view(side+"crown",a,{-1.174f,1.828f,3.473f},{-1.339f,1.871f,0},34.9f);
        t.view(side+"bull",a,{-3.224f,.976f,2.996f},{-4.84f,.721f,0},34.4f);
        t.view(side+"hooves",a,{-4.255f,.537f,1.731f},{-5.162f,.422f,.041f},33);
        t.view(side+"rein",a,{-4.864f,1.387f,1.524f},{-4.21f,1.054f,.164f},32);
        t.view(side+"king",a,{1.347f,2.036f,2.958f},{.035f,2.051f,.017f},29,9);
        t.view(side+"lap",a,{-.841f,1.363f,2.421f},{0,.818f,.157f},39);
        t.view(side+"gesture",a,{3.001f,1.277f,2.461f},{2.167f,1.466f,.154f},33,9);
    } else {
        for(float s:{-1.f,1.f}) {
            float x=s<0?4.518f:4.317f;
            t.view(side+(s>0?"r-chair":"l-chair"),a,{s*(x+.446f),.756f,1.207f},
                {s*(x-.097f),.59f,.065f},37,light);
            t.view(side+(s>0?"r-sit":"l-sit"),a,{s*(x-.946f),1.017f,1.161f},
                {s*(x-.238f),.601f,.176f},32,light);
        }
        t.view(side+"strings",a,{.574f,1.717f,2.242f},{.169f,1.951f,.314f},39,light);
        t.view(side+"veil",a,{2.331f,1.162f,3.212f},{2.351f,1.446f,.087f},35,light);
        t.view(side+"heel",a,{6.503f,.474f,1.487f},{5.758f,.337f,.019f},27,light);
        t.view(side+"hind",a,{-4.767f,.849f,1.289f},{-5.604f,.478f,.047f},28,light);
        t.view(side+"pleat",a,{-2.642f,.783f,1.914f},{-1.593f,.576f,.013f},34,light);
        t.view(side+"arms",a,{-2.46f,1.802f,2.041f},{-2.014f,1.797f,.19f},41,light);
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
    // A gathered end passes through each grip. Turn its narrow coloured
    // border outward beyond the index finger, then let the corner fall.
    for(float s:{-1.f,1.f}) {
        V3 base=s<0?a:c;
        model(m,linen,{{base+V3{-.009f*s,-.024f,0},.014f,.009f},
            {base,.011f,.01f},{base+Y*.054f,.011f,.013f},
            {base+V3{.011f*s,.074f,.004f},.022f,.014f},
            {base+V3{.047f*s,.066f,.008f},.031f,.013f},
            {base+V3{.077f*s,.022f,.012f},.024f,.006f}},Z,14,3);
        cord(m,blue,{{base+V3{0,.059f,.012f},.003f},
            {base+V3{.012f*s,.075f,.025f},.004f},{base+V3{.048f*s,.067f,.039f},.004f},
            {base+V3{.078f*s,.022f,.034f},.004f}},7);
    }
    g.make(std::move(m));
}

void procession(Studio& t) {
    Group near{t,false,"sculpture.west.dance"};
    near.shoe(-2.249f,-.848f,0,1.15f);
    near.shoe(.856f,2.316f,0,1.143f);
    Affine a=translate({-1.51f,.057f,-.052f})*rotY(.307f)*scale(1.339f);
    Limb veil1{{-.437f,1.295f,.123f},{-.547f,1.487f,.224f},{-.319f,.73f,.602f},X,pinch};
    body(near,a,{false,Finish{MARBLE,0xffe7bd},earth,blue,2.687f},braids,.625f,-.059f,veil1,
        {{.334f,1.298f,.111f},{.482f,1.461f,.245f},{.555f,.751f,.245f},-Z},
        .184f,.132f,-.113f,.138f,-.053f);
    Affine b=translate({1.583f,.057f,-.055f})*rotY(-.353f)*scale(1.325f);
    Limb veil2{{.374f,1.161f,.122f},{.555f,1.023f,.189f},{.725f,-.33f,.628f},-X,pinch};
    body(near,b,{false,linen,earth,minium,.73f},knot,-.663f,-.036f,
        {{-.313f,1.504f,.084f},{-.399f,1.724f,.127f},{-.621f,.796f,.239f},-X},veil2,
        .128f,.097f,.109f,-.177f,-.042f);
    Group outer{t,false,"sculpture.west.chorus"};
    outer.shoe(-3.715f,-2.26f,0,1.08f);
    outer.shoe(2.324f,3.628f,0,1.11f);
    Affine c=translate({-3.117f,.057f,-.156f})*rotY(.228f)*scale(1.128f);
    Limb lift{{.284f,1.189f,.129f},{.334f,1.299f,.359f},{.374f,.26f,.897f},-X,pinch};
    body(outer,c,{false,linen,blue,earth,.977f,false},curls,.533f,-.079f,
        {{-.284f,1.164f,.095f},{-.491f,1.114f,.229f},{-.827f,-.44f,.253f},-Y},lift,
        .49f,.082f,-.105f,-.165f,-.028f);
    Affine d=translate({3.063f,.057f,-.053f})*rotY(-.209f)*scale(1.114f);
    Limb catchHem{{-.345f,1.268f,.12f},{-.375f,1.467f,.269f},{-.491f,.78f,.231f},X,pinch};
    body(outer,d,{false,Finish{MARBLE,0xf5d68d},linen,blue,3.33f},braids,-.63f,-.054f,catchHem,
        {{.217f,1.122f,.139f},{.05f,1.214f,.257f},{-.721f,.611f,.194f},-Z},.091f,.066f,.092f,.194f,-.022f);
    veil(near,point(c,lift.hold()),{-2.461f,1.657f,.378f},point(a,veil1.hold()),.189f);
    veil(near,point(b,veil2.hold()),{2.576f,1.47f,.365f},point(d,catchHem.hold()),.207f);
    for(float s:{-1.f,1.f}) {
        V3 hand=s<0?point(c,lift.hold()):point(b,veil2.hold());
        std::string name=s<0?"west-l-":"west-r-";
        t.view(name+"gather",near.base(),hand+V3{-.463f*s,.338f,.922f},hand,26,7);
        t.view(name+"fold",near.base(),hand+V3{.664f*s,-.173f,.967f},hand,24,7);
    }
}
void west(Studio& t) {
    song(t);
    procession(t);
    Group flanks{t,false,"sculpture.west.listeners"};
    flanks.shoe(-5.011f,-3.726f,0,1.039f);
    sitting(flanks,translate({-4.542f,.057f,-.1f})*rotY(.835f)*scale(1.144f),
        {false,linen,Finish{MARBLE,0xb8bbc5},blue,2.05f,false},beard,.185f,-.074f,
        {{-.207f,.732f,.221f},{-.142f,.951f,.274f},{.572f,.821f,-.076f},X},
        {{.278f,.747f,.127f},{.158f,.606f,.304f},{-.422f,-.173f,.869f},-Y},false,-.141f);
    flanks.shoe(3.64f,4.966f,0,1.131f);
    sitting(flanks,translate({4.368f,.057f,-.042f})*rotY(-.746f)*scale(1.174f),
        {false,linen,Finish{MARBLE,0xf7d59e},minium,.391f},knot,-.033f,-.067f,
        {{-.348f,.789f,-.012f},{-.255f,.931f,.181f},{.208f,.886f,.246f},X},
        {{.231f,.802f,.126f},{.07f,.915f,.239f},{-.704f,.634f,-.139f},-Z},false,.146f);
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
