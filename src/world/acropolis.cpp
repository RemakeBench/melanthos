#include "world.hpp"
#include "geom.hpp"
#include "architecture.hpp"
#include "props.hpp"
#include "terrain.hpp"
#include "cameras.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace polis {
namespace {
using namespace geo;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr uint64_t quarry=0x504f525441ull;
constexpr auto stair="acropolis.stair",bend="acropolis.turns",entry="acropolis.approach",
    court="acropolis.court",rampart="acropolis.curtain",porch="acropolis.porch",
    gate="acropolis.gateway",leaves="acropolis.leaves",altar="acropolis.altar",
    tripod="acropolis.tripod",jar="acropolis.krater";
Tint pale(float a,float warm=1) {return tint({a,a*warm,a*warm*warm});}
float sq(float a){ return a*a; }

// Four families of stone. The top is a bedding plane. Around it the
// individual losses in the arris vary independently of joint width.
enum Cut { Flag, Step, Masonry, Coping };
Mesh quarried(Rng& g,Cut k){
    Mesh m;
    float w=k==Step?.76f:.58f,d=k==Flag?.42f:k==Step?.157f:.303f;
    float h=k==Flag?.174f:k==Step?.224f:k==Masonry?.503f:.203f;
    float b=(k==Flag?.039f:k==Step?.014f:k==Masonry?.042f:.018f)*g.range(.77f,1.17f);
    constexpr int n=8, count=4*n;
    std::array<V3,count> loop[5];
    Tint scar[count];
    int notch=g.index(count);
    for(int i=0;i<4;i++){
        auto u=i==0?X:i==1?Z:i==2?-X:-Z;
        auto v=i==0?-Z:i==1?X:i==2?Z:-X;
        float a=i%2?d:w,r=i%2?w:d;
        float chip=g.range(1.24f,2.19f)*b;
        float start=std::min(.24f*a,chip*g.range(.82f,1.81f));
        float end=std::min(.24f*a,chip*g.range(.77f,1.28f));
        for(int j=0;j<n;j++){
            int t=i*n+j;
            float l=mix(-a+start,a-end,(j+(j && j<n-1?g.range(-.21f,.21f):0))/(n-1.f));
            float loss=g.range(.56f,1.35f)*b;
            if(t==notch)loss*=2.62f;
            if(k==Step && i==2)loss*=1.22f-.44f*sq(l/a);
            loss=std::min({loss,h*.41f,r*.29f});
            float drift=g.range(0,b*.42f);
            if(j==0 || j==n-1){
                float maxCut=.86f*(j?end:start);
                drift=std::min(drift,.21f*maxCut);
                loss=std::min(loss,maxCut-drift);
            }
            if(k==Masonry)drift-=b*(1-sq(l/a))*g.range(.06f,.41f);
            V3 edge=u*l+v*(r-drift);
            loop[0][t]=edge-v*(b*.58f)-Y*h;
            loop[1][t]=edge-Y*(h-b*.49f);
            loop[2][t]=edge-Y*(loss*.94f);
            loop[3][t]=edge-v*(loss*.29f)-Y*(loss*.28f);
            loop[4][t]=edge-v*loss;
            scar[t]=pale(g.range(.68f,.98f),g.range(.93f,1.04f));
        }
    }
    for(int j=0;j<count;j++){
        int next=(j+1)%count;
        m.tri(-Y*h,loop[0][j],loop[0][next],LIMESTONE,0xcdb9a0);
        for(int k=0;k<4;k++)m.quad(loop[k][j],loop[k+1][j],loop[k+1][next],loop[k][next],
            LIMESTONE,k==1?WHITE:scar[j]);
        m.tri({},loop[4][next],loop[4][j],LIMESTONE);
    }
    Mesh norm;
    append(norm,m,scale({.5f/w,1/h,.5f/d}));
    return norm;
}

// Sparse tufts grow out of the thin layer of fines just below the joints.
Mesh tuft(Rng& g){
    Mesh m;
    for(int i=0;i<23;i++){
        float a=g.range(0,TAU);
        V3 v{cosf(a),0,sinf(a)},u=cross(Y,v);
        float h=g.range(.056f,.195f), r=g.range(.045f,.141f);
        float w=g.range(.0028f,.0065f);
        V3 p=v*g.range(.012f,.032f)-Y*.04f;
        auto tip=p+v*r+Y*h;
        auto mid=mix(p,tip,.69f)+Y*(.45f*r);
        auto c=g.chance(.59f)?0xe3bb66:0xd8d0aa;
        sheet(m,2,3,{p-u*w,p+u*w,mid-u*w,mid+u*w,tip-u*(.1f*w),tip+u*(.1f*w)},.0006f,GRASS,c);
        if(i%9==0) {
            tube(m,{{p,.0019f},{mid,.0014f},{tip,.0012f},{tip+.021f*Y,.0003f}},GRASS,4,c);
            for(int t=0;t<6;t++){
                auto b=tip+Y*(.004f*t);
                post(m,b,b+Y*.009f+u*(t%2?.004f:-.004f),.0026f,.0005f,GRASS,4,.0003f,c);
            }
        }
    }
    for(int i=0;i<22;i++){
        float r=g.range(.008f,.041f);
        ashlar(m,{g.range(-.11f,.11f),-.014f,g.range(-.03f,.03f)},
               {r,r*.91f,r*g.range(.56f,1.42f)},SOIL,g.next(),r*.14f,pale(g.range(.42f,1)));
    }
    return m;
}

// Two inclined fracture planes cross a run of beds. Spalled ends,
// short opening cracks and a flaking shoulder break up each profile.
Mesh spall(Rng& g,Mat mat,Tint tint0){
    Mesh m;
    constexpr int n=13;
    V3 ring[5][n];
    float dy=g.range(-.23f,.32f),dz=g.range(-.22f,.27f);
    for(int i=0;i<n;i++){
        float a=(i+g.range(-.26f,.26f))*TAU/n;
        float r=g.range(.78f,1.14f);
        float x=cosf(a)*r,z=sinf(a)*r;
        float lift=.64f+dy*x+dz*z;
        V3 p{x,0,z};
        float loss=g.range(0,.23f);
        ring[0][i]=p*g.range(.37f,.8f)-.77f*Y;
        ring[1][i]=p*g.range(.81f,.98f)+Y*(-.46f+dy*x+dz*z);
        ring[2][i]=p*g.range(.91f,1.11f)+Y*(lift-.46f-loss);
        ring[3][i]=p*g.range(.69f,1.03f)+Y*(lift-loss);
        ring[4][i]=p*g.range(.36f,.62f)+Y*(lift+.11f-.4f*loss);
    }
    for(int j=0;j<n;j++){
        int k=(j+1)%n;
        auto c=tint(untint(tint0)*g.range(.69f,1.15f));
        m.tri(-.77f*Y,ring[0][j],ring[0][k],mat,c);
        for(int i=0;i<4;i++){
            m.quad(ring[i][j],ring[i+1][j],ring[i+1][k],ring[i][k],mat,
                g.chance(.12f)?tint(untint(c)*.57f):c);
        }
        m.tri(.821f*Y,ring[4][k],ring[4][j],mat,c);
    }
    return m;
}

// A bench of native limestone left behind when the slope was hewn.
// Sheeting joints dip towards the sea. Two sets of vertical cracks
// open along the bedding. A few narrow flutes continue over the break.
Mesh bedrock(Rng& g){
    constexpr int n=56,h=26;
    V3 p[h+1][n],normal[h+1][n]{};
    float phase=g.range(-PI,PI),slope=g.range(-.31f,.25f);
    float joint=g.range(-.54f,.53f),tilt=g.range(.14f,.57f);
    for(int i=0;i<=h;i++){
        float y=-1+2.f*i/h;
        for(int j=0;j<n;j++){
            float a=j*TAU/n;
            float x=cosf(a),z=sinf(a);
            float r=1/powf(sq(sq(x))+sq(sq(z)),.25f);
            x*=r;z*=r;
            float q=.066f*sinf(6*x+3*z+phase)+.023f*sinf(11*y+6*x-2*z);
            float crack=fabsf(x+tilt*y+q-joint);
            float bed=fabsf(y-.16f*x+.11f*z-.33f*joint);
            float cut=.14f*saturate(1-11*crack)+.149f*sq(saturate(1-7*bed));
            float taper=1-.24f*sq(saturate((y-.61f)*2.56f))-.11f*sq(saturate((-y-.63f)*2.7f));
            float flute=.035f*sinf(19*x+12*z-3*y+phase);
            float front=.939f+q+flute-cut+g.range(-.026f,.026f);
            p[i][j]={x*taper*front,y+slope*x-.084f*z+.42f*q,z*taper*front};
        }
    }
    for(int i=0;i<h;i++)for(int j=0;j<n;j++){
        int k=(j+1)%n;
        V3 a=p[i+1][j]-p[i][k],b=p[i+1][k]-p[i][j];
        V3 v=normalize(cross(a,b));
        normal[i][j]+=v;normal[i+1][j]+=v;normal[i+1][k]+=v;normal[i][k]+=v;
    }
    Mesh m;
    for(int i=0;i<h;i++)for(int j=0;j<n;j++){
        int k=(j+1)%n;
        auto triangle=[&](V3 a,V3 b,V3 c,V3 n0,V3 n1,V3 n2){
            V3 face=normalize(cross(b-a,c-a));
            auto blend=[&](V3 u){return normalize(face*.36f+normalize(u)*.64f);};
            m.smooth(a,b,c,blend(n0),blend(n1),blend(n2),CRAG);
        };
        triangle(p[i][j],p[i+1][j],p[i+1][k],normal[i][j],normal[i+1][j],normal[i+1][k]);
        triangle(p[i][j],p[i+1][k],p[i][k],normal[i][j],normal[i+1][k],normal[i][k]);
        if(i==0)m.tri(-Y,p[0][j],p[0][k],CRAG);
        if(i==h-1)m.tri(Y,p[h][k],p[h][j],CRAG);
    }
    return m;
}

// Wall plants spring from wet joints in the rubble. Short branches
// turn back toward the light above a tangle of fallen dry stems.
Mesh wallHerb(Rng& g){
    Mesh m;
    for(int i=0;i<24;i++){
        float theta=i*2.39996f;
        V3 u=rotY(theta).z,v=cross(Y,u);
        V3 root{0,-.091f,0};
        float h=g.range(.174f,.48f);
        V3 knee=h*.37f*Y+u*g.range(.046f,.214f);
        V3 end=h*Y+u*g.range(.216f,.46f);
        tube(m,{{root,.015f},{knee,.009f},{end,.005f}},BARK,5);
        for(int j:{-1,0,1}){
            V3 p=mix(knee,end,j?.68f:1);
            V3 tip=p+Y*g.range(.054f,.212f)+v*(j*.138f)+u*.073f;
            tube(m,{{p,.0056f},{tip,.0022f}},BARK,4);
            for(int k=0;k<10;k++){
                auto stem=mix(p,tip,.1f+.1f*k);
                float a=g.range(-.3f,.3f)+k*2.58f;
                V3 forward=rotY(a).x;
                V3 across=rotY(a).z*g.range(.011f,.024f);
                V3 half=stem+.041f*forward+Y*g.range(.018f,.036f);
                V3 point=half+.044f*forward+g.range(-.019f,.034f)*Y;
                V3 s=across+.01f*Y;
                sheet(m,2,3,{stem-s*.18f,stem+s*.18f,half-s,half+s,point-s*.06f,point+s*.06f},
                    .00072f,LEAF,g.chance(.27f)?0xb37337:0xb19781);
            }
        }
    }
    return m;
}

struct Yard {
    World& w;
    arch::Kit kit;
    props::Kit ware;
    Rng g{quarry};
    std::array<std::array<MeshId,16>,4> stone;
    std::array<MeshId,4> herbs;
    std::array<MeshId,6> scrub;
    std::array<MeshId,17> stones;
    std::array<MeshId,14> beds;
    MeshId shaft,motif;
    explicit Yard(World& w):w(w),kit(w.s),ware(w.s){
        for(auto k:{Flag,Step,Masonry,Coping})for(auto& id:stone[k])
            id=w.s.addMesh("acropolis.quarry",quarried(g,k));
        for(auto& id:herbs)id=w.s.addMesh("acropolis.tuft",tuft(g));
        Rng grove(22892);
        for(auto& id:scrub)id=w.s.addMesh("acropolis.wallherb",wallHerb(grove));
        for(auto& id:stones)id=w.s.addMesh("acropolis.scree",spall(grove,CRAG,WHITE));
        for(auto& id:beds)id=w.s.addMesh("acropolis.scarp",bedrock(grove));
    }
    void put(const char* label,Mesh m,Affine pose){
        if(!m.tris.empty())w.s.place(w.s.addMesh(label,std::move(m)),pose);
    }
    void repeat(MeshId id,const char* label,Affine pose,Tint t=WHITE,Mat mat=INHERIT){
        w.s.place(id,pose,mat,t,{},label);
    }
    void cut(Cut k,const char* name,Affine f,V3 top,V3 size,Tint t,float slope=0){
        if(name==bend && (k==Flag || k==Step)){
            V3 p=point(f,top);
            // The chalky worn track turns across the landings into the next
            // flight, then east across the head walk to the gateway.
            float lane=fabsf(fabsf(p.x-48)-8.13f);
            if(k==Step)lane=fabsf(remainderf(p.z+21.13f,4.f));
            else if(p.z<-43)lane=std::min(lane,std::min(fabsf(p.z+44.44f),fabsf(p.x-48)));
            float polish=saturate(1.34f-1.09f*lane+.17f*sinf(2.7f*p.z+p.x));
            top.y-=.0055f*polish;
            t=tint(untint(t)*mix(V3(.75f,.717f,.666f),V3(1.16f,1.125f,1.074f),polish));
        }
        Affine a{X+Y*slope,Y,Z,top};
        auto variant=g.index(16);
        auto id=stone[k][variant];
        // Wear exposes the finer white aggregate on some nosings.
        bool clean=k==Step && (name==stair || name==bend || name==entry) && variant%3==0;
        if(clean)t=tint(untint(t)*V3(.916f,.853f,.783f));
        repeat(id,name,f*a*scale(size),t,clean?MARBLE:INHERIT);
    }
    // A single row in a local setting-out frame. Shear each stone to
    // rake its bed and top surface while keeping the end joints plumb.
    void row(const char* name,Affine f,Cut k,float a,float b,float y,float z,
             float deep,float h,float fall=0,float mean=1.32f,float tone=1){
        float t=a;
        while(t+.001f<b){
            float run=g.range(.67f,1.39f)*mean;
            if(t+run>b-.48f*mean)run=b-t;
            float x=t+.5f*run;
            float d=g.range(.979f,1);
            float stain=g.range(.69f,.99f)*tone;
            if(k==Step) stain=g.range(.83f,1.f)*tone;
            if(k==Masonry && g.chance(.125f))stain*=g.range(.67f,.91f);
            cut(k,name,f,{x,y+(x-a)*fall,z},{run-.004f,h,deep*d},
                pale(stain,g.range(.915f,1.053f)),fall);
            t+=run;
        }
    }
    void wall(const char* name,Affine f,float a,float b,float z,float top,float bottom,float depth){
        float y=top;
        while(y>bottom){
            float h=std::min(y-bottom+.13f,g.range(.38f,.57f));
            row(name,f,Masonry,a,b,y,z,depth,h,0,2.63f*h);
            y-=h;
        }
    }
    // Buried packed stone, stopped behind the cut stone faces.
    void fill(const char* name,Affine f,V3 lo,V3 hi,Mat mat=CRAG){
        Mesh m;
        block(m,{},hi-lo,mat,.012f,0xb7a293);
        put(name,std::move(m),f*translate(.5f*(lo+hi)));
    }
    void lamp(const char* name,Affine f,float h);
    void cover(const char* name,Affine f,float halfWidth,float halfLength,float inner,float height,bool shrine=false,bool closed=false);
    void offering(const char* name,Affine f);
};

// A thin bed and flags of irregular outline. Leave the thickest growth
// along the wall feet and in the lee of the temple. No green centreline
// along the route to the porch or round the altar.
void pavement(Yard& y,const char* name,float x0,float x1,float z0,float z1,float level){
    bool precinct=name==court;
    y.fill(name,{}, {x0,level-.19f,z0},{x1,level-.033f,z1},SOIL);
    auto& g=y.g;
    Rng wear(quarry+int(x0*67)-int(z0*379));
    float z=z0;
    while(z<z1-.004f){
        float d=precinct?g.range(.574f,1.282f):g.range(.69f,1.14f);
        if(z+d>z1-.49f)d=z1-z;
        float x=x0;
        while(x<x1-.002f){
            float r=precinct?g.range(.663f,2.162f):g.range(.82f,1.87f);
            if(x+r>x1-.59f)r=x1-x;
            V3 p{x+.5f*r,level,z+d*.5f};
            auto intersects=[&](float a,float b,float c,float e){
                return x+r>a && x<b && z+d>c && z<e;
            };
            bool clear=!precinct || intersects(45.9f,50.1f,-75,-48)
               || intersects(48,100,-75,summitRecess) || intersects(98,122,-92,-89)
               || intersects(46,99,-102,-80) || intersects(108,112,-80.5f,-77)
               || intersects(99,102,-78,-75) || intersects(108,112,-85,-83)
               || intersects(27,40,-83,-73) || intersects(91,101,-121,-110);
            float soil=saturate(.39f+.29f*sinf(.41f*x+.067f*z)
                 +.32f*sinf(.56f*z-.36f*x)+.21f*sinf(.17f*x+.28f*z));
            float brightness=precinct?g.range(.822f,1.031f)-.145f*soil:g.range(.68f,1);
            if(g.chance(precinct?.073f:.22f))brightness*=g.range(.62f,.9f);
            bool broken=!clear && wear.chance(sq(soil)*.74f);
            if(broken)p.y-=wear.range(.004f,.017f);
            float seam=broken?.031f:.008f;
            if(precinct && d>1.03f && r>1.343f && wear.chance(.56f)){
                float split=d*wear.range(.388f,.61f);
                y.cut(Flag,name,{},p-.5f*(d-split)*Z,{r-seam,.163f,split-seam},
                    pale(.94f*brightness,g.range(.912f,1.048f)));
                y.cut(Flag,name,{},p+.5f*split*Z,{r-seam,.163f,d-split-seam},
                    pale(brightness,g.range(.903f,1.058f)));
            }else y.cut(Flag,name,{},p,{r-seam,.163f,d-seam},
                pale(brightness,precinct?g.range(.918f,1.061f):g.range(.87f,1.118f)));
            bool sheltered=x<30 || x>132 || z<-111 || (x>46 && x<99 && z<-77 && z>-106);
            if(!clear && (broken || wear.chance(sheltered?.51f:.32f*soil))){
                float h=wear.range(.414f,broken?1.37f:sheltered?1.27f:1.12f);
                bool crossJoint=wear.chance(.47f);
                V3 along=crossJoint?Z:X;
                V3 root=V3{x,level,z}+along*((crossJoint?d:r)*wear.range(.09f,.64f));
                int count=broken?1+wear.index(5):1;
                for(int i=0;i<count;i++){
                    y.repeat(y.herbs[wear.index(4)],name,translate(root+along*(i*wear.range(.049f,.118f)))*
                        rotY(wear.range(-.69f,.69f)+(crossJoint?PI*.5f:0))*scale(h),
                        pale(wear.range(.63f,.99f)));
                    h*=.79f;
                }
                for(int j=0;j<6;j++){
                    float r=wear.range(.008f,.063f);
                    V3 at=root+V3{wear.range(-.256f,.256f),-.016f,wear.range(-.054f,.054f)};
                    y.repeat(y.stones[wear.index(17)],name,translate(at)*rotY(wear.range(-.34f,.34f))*scale({r,r*.644f,r*.81f}),
                            pale(wear.range(.36f,.88f)),LIMESTONE);
                }
            }
            x+=r;
        }
        z+=d;
    }
}

void coping(Yard& y,const char* name,Affine f,float a,float b,float z,float base,
            float d=.54f,float slope=0){
    y.row(name,f,Masonry,a,b,base+.39f,z,d,.50f,slope);
    bool climb=name==bend && slope!=0;
    y.row(name,f,Masonry,a,b,base+.764f,z,d-.047f,.374f,slope,1.06f,climb?1.19f:1);
    // A brighter dense cap with a projecting drip on the valley side.
    // The inner face keeps the surveyed line of the procession.
    y.row(name,f,Coping,a,b,base+.94f,z+(climb?.049f:0),d+(climb?.172f:.074f),
          .176f,slope,1.44f,climb?1.214f:1.05f);
}
void pier(Yard& y,const char* name,V3 p,float size=.71f){
    for(int i=0;i<5;i++){
        float h=i==0?.265f:i==4?.151f:.246f;
        float d=size*(i==0?1:i==4?1.058f:i==3?.96f:.875f);
        p.y+=h;
        y.cut(i==4?Coping:Masonry,name,{},p,{d,h,d},pale(y.g.range(.84f,.98f)));
    }
}

// Embed each battered spur into the retaining face. Deep footings
// step back at offsets, leaving small pockets for blown soil. A
// longitudinal stone gutter falls beside the coping to a projecting
// chute at each landing. It throws the discharge clear of the face.
void pocket(Yard& y,const char* name,Affine f,float spread,Rng& g){
    float a=spread;
    for(int i=0;i<8;i++){
        float r=g.range(.15f,.44f)*a;
        V3 p{g.range(-a,a)*.53f,.094f*r,g.range(-.19f,.19f)*a};
        y.repeat(y.stones[g.index(17)],name,f*translate(p)*rotY(g.range(-2,2))*scale({r,r*.51f,r*.63f}),
            pale(g.range(.62f,.9f)));
    }
    float h=a*g.range(.65f,1.34f);
    y.repeat(y.scrub[g.index(6)],name,f*rotY(g.range(0,PI))*scale({1.45f*h,h,h}),
             pale(g.range(.62f,.95f)));
}
// The stair faces descend in level courses. Each deeper course steps
// out a little further than the one above it. Long headers stitch the
// rubble heart to the skin. A broad, broken ledge carries the toe.
void revetment(Yard& y,const char* name,Affine f,Rng& g,float l,float h,float depth,
               float rise,float inward,float reach,float turn=0){
    float rake=g.range(.029f,.037f);
    float ledge=g.range(1.91f,3.26f);
    int n=0;
    for(float y0=h-.81f;y0>h-depth;){
        float down=h-y0;
        bool bearing=down>=ledge;
        if(bearing)ledge+=g.range(2.87f,5.32f);
        float t=bearing?.264f:g.range(.343f,.598f);
        float x=rise?std::max(0.f,(y0+.793f)/rise):0.f;
        float start=x;
        if(inward)x=std::max(x,(-y0-t*.2f-turn)/inward-.63f);
        for(;x+.1f<l;){
            float w=g.range(.654f,1.984f)*(down>5?1.23f:1.f);
            if(x+w+.53f>l)w=l-x;
            float separation=down-(rise?std::max(0.f,h-(x+.48f*w)*rise):0);
            float out=reach*(.076f+rake*separation+g.range(-.031f,.061f)+(bearing?.118f:0));
            float z=std::min(.587f*reach,out);
            float back=(n%4==1 || g.chance(.21f))?.734f:.261f;
            float warm=g.range(.925f,1.02f);
            float tone=g.range(.653f,.995f)*(bearing?.85f:1);
            if(rise && x==start && start>.04f){
                float heel=std::max(x-t/rise,0.f);
                Mesh s;
                slab(s,{heel,y0-t,z},{x+w-.005f,y0-t,z},{x+w-.005f,y0,z},
                     {x,y0,z},back+z,LIMESTONE,.023f,pale(tone,warm));
                y.put(name,std::move(s),f);
            }else y.cut(bearing?Coping:Masonry,name,f,{x+.5f*w,y0,(z-back)*.5f},
                {w-.008f,t+.009f,back+z},pale(tone,warm));
            if(bearing && g.chance(.24f) && z>.27f)
                pocket(y,name,f*translate({x+.41f*w,y0,z-.079f}),g.range(.354f,.67f),g);
            x+=w;
        }
        y0-=t;n++;
    }
}
// Cut the foot of the revetment back into a continuous mass of rock.
// Large inclined sheets carry broad stone saddles. Broken strata fan
// out below them. On the inner face keep a full walking lane clear.
void shoulder(Yard& y,const char* name,Affine f,Rng& g,float l,float h,float depth,
              float rise,float inward,float reach,float turn=0){
    float phase=g.range(0,TAU);
    float shear=g.range(-.21f,.22f);
    float x=rise||inward?2.f:0;
    for(;x<l;){
        float w=std::min(l-x,g.range(1.42f,3.8f));
        if(l-x-w<.86f)w=l-x;
        float centre=x+w*.5f;
        float crown=rise?std::min(h,centre*rise):h;
        float floor=std::max(h-depth,inward?-centre*inward-turn:h-depth);
        float a=.5f+.21f*sinf(.61f*centre+phase)+g.range(-.093f,.161f);
        float high=std::min(crown-1.41f,mix(floor,crown,a));
        if(high<floor+.52f){x+=w;continue;}
        float tilt=shear*(high-floor)*.26f;
        float end=high;
        bool first=true;
        while(end>floor-.14f){
            float b=std::min(g.range(1.4f,4.41f),end-floor+1.11f);
            float off=tilt*(end-high)/std::max(1.f,high-floor);
            float thick=reach*(g.range(.531f,.701f)+.105f*saturate((high-end)/4.82f));
            V3 p{centre+off,end-b*.51f,.12f*reach};
            Affine face{X-Y*.13f,Y+X*shear-Z*.071f,Z+Y*.18f,p};
            auto pose=f*face*scale({w*g.range(.61f,.81f),.627f*b,thick});
            y.repeat(y.beds[g.index(14)],name,pose,pale(g.range(.73f,.964f),.973f));
            if(first){
                y.cut(Masonry,name,f,{centre,end+.18f,.048f*reach},
                    {w*.918f,.51f,reach*.774f},pale(g.range(.59f,.792f)));
                first=false;
            }
            // Riblets and loose flakes gather along exposed fracture
            // planes. All of them penetrate the rock behind.
            int count=2+int(w*b*2.6f);
            for(int i=0;i<count;i++){
                float dx=w*g.range(-.532f,.54f),dy=b*g.range(-.52f,.45f);
                float r=g.range(.089f,.37f);
                V3 toe{p.x+dx+shear*dy,p.y+dy-.13f*dx,thick*g.range(.48f,.94f)};
                Affine chip{X-Y*.184f,Y+X*shear-Z*.06f,Z+Y*.21f,toe};
                auto at=f*chip*scale({r*g.range(.553f,1.64f),r*g.range(.69f,2.34f),
                        std::min(.285f,r)*reach});
                y.repeat(y.beds[g.index(14)],name,at,pale(g.range(.586f,.94f),.99f));
                if(i%13==0 && r>.18f)
                    pocket(y,name,f*translate(toe+Y*(.47f*r)),g.range(.35f,.85f),g);
            }
            end-=b*.845f;
        }
        x+=w;
    }
}
void band(Yard& y,const char* name,Affine f,float l,float slope,float mouth=-1){
    // The lower frieze of projecting headers casts a stronger shadow
    // than the upper cap. A course of dark, harder stone fronts it.
    y.row(name,f,Masonry,0,l,-.473f,-.008f,.26f,.389f,slope,1.62f,.767f);
    y.row(name,f,Coping,0,l,-.281f,.057f,.486f,.192f,slope,1.93f,.647f);
    y.row(name,f,Coping,0,l,-.133f,.138f,.475f,.149f,slope,1.45f,1.07f);
    if(mouth>0){
        y.row(name,f,Coping,0,mouth-.238f,.022f,.302f,.122f,.156f,slope,1.81f,1.08f);
        y.row(name,f,Coping,mouth+.238f,l,.022f,.302f,.122f,.156f,slope,1.81f,1.08f);
    }else if(name==bend)y.row(name,f,Coping,0,l,.022f,.168f,.394f,.156f,slope,1.81f,1.08f);
    else y.row(name,f,Coping,0,l,.022f,.302f,.122f,.156f,slope,1.81f,1.08f);
}
// Lintelled through opening. The inside arris meets the flags just
// below the finished surface. The projecting part narrows to a lip.
void drainCoping(Yard& y,const char* name,Affine f,float a,float b,float z,float d,float x){
    y.row(name,f,Masonry,a,x-.288f,.39f,z,d,.5f);
    y.row(name,f,Masonry,x+.288f,b,.39f,z,d,.5f);
    y.cut(Masonry,name,f,{x,.39f,z},{.574f,.104f,d+.122f},pale(.79f));
    // A shallower upper course between the taller gateway end piers.
    float h=(name==bend && b>12)?.254f:.374f;
    y.cut(Masonry,name,f,{x,.39f+h,z},{1.165f,h,d-.036f},pale(.89f));
    y.row(name,f,Masonry,a,x-.582f,.39f+h,z,d-.047f,h);
    y.row(name,f,Masonry,x+.582f,b,.39f+h,z,d-.047f,h);
    y.row(name,f,Coping,a,b,.566f+h,z,d+.074f,.176f,0,1.44f,1.05f);
    if(name==bend){
        // Rain carries lime grit round both jambs. The middle stays
        // scoured. Embed the small stones in the paving instead of
        // laying a uniform line along every joint.
        Rng flow(37521+int(f.p.y));
        for(int j=0;j<66;j++){
            float u=sq(flow.unit());
            float v=(j%2?1.f:-1.f)*flow.range(.142f,.278f)*(1+u);
            float r=flow.range(.007f,.029f)*(1-.58f*u);
            auto p=f*translate({x+v,-.005f,z-d*.5f-.015f-.52f*u});
            y.repeat(y.stones[flow.index(17)],bend,p*rotY(flow.range(-.8f,.8f))*scale({r,r*.53f,1.42f*r}),
                     pale(flow.range(.39f,.86f),.911f),j%3?CRAG:SOIL);
        }
    }
}
void outlet(Yard& y,const char* name,Affine f,float l,float back){
    Mesh m;
    float head=name==bend && back<.55f?.017f:-.011f;
    auto bottom=[&](float z){return mix(head,-.12f,(z+back)/(l+back));};
    slab(m,{-.291f,bottom(-back),-back},{-.26f,bottom(l),l},{.26f,bottom(l),l},
            {.291f,bottom(-back),-back},.149f,LIMESTONE,.015f,0x94846c);
    for(int s:{-1,1}){
        float x=.225f*s;
        beam(m,{x,.114f,-back},{x,.001f,l},.118f,.305f,LIMESTONE,.015f,0xe7dace);
        ashlar(m,{x,.264f,-.19f},{.129f,.069f,.914f},LIMESTONE,s+7,.008f,0x9a8e80);
    }
    // Crusts trapped at the edge of the darker eroded channel.
    Rng worn(5847);
    for(int i=0;i<46;i++){
        float x=worn.range(.088f,.169f)*(i%2?-1:1);
        float z=worn.range(.034f-back,l-.023f);
        float h=bottom(z);
        append(m,spall(worn,LIMESTONE,worn.chance(.63f)?0x876e56:0xdebca2),
               translate({x,h,z})*scale({.021f,.006f,.043f}));
    }
    for(int i=0;i<3;i++)
        ashlar(m,{0,-.27f-.136f*i,.255f-.084f*i},{.471f,.152f,.863f-.177f*i},LIMESTONE,
                48+i,.026f,pale(.75f-.064f*i));
    // The projecting end of the monolithic trough is cut down on
    // both sides of a central groove. A narrow neck below the rim
    // breaks the return film so most of the runoff falls clear.
    for(int side:{-1,1}){
        float x=side*.157f;
        beam(m,{x,-.17f,l-.037f},{x*.797f,-.202f,l+.135f},.113f,.142f,
             LIMESTONE,.017f,0xb69974);
    }
    slab(m,{-.143f,-.113f,l-.021f},{-.098f,-.177f,l+.146f},{.098f,-.177f,l+.146f},
            {.143f,-.113f,l-.021f},.134f,LIMESTONE,.009f,0x675540);
    // Carbonate fringes along the underside and staining where
    // the shorter drips reach the projecting stones below.
    for(int j=0;j<53;j++){
        float x=worn.range(-.193f,.193f);
        float r=worn.range(.008f,.028f);
        float z=l+(fabsf(x)<.094f?.109f:.059f)-r;
        float h=fabsf(x)<.094f?-.292f:-.255f;
        append(m,spall(worn,LIMESTONE,worn.chance(.54f)?0xc09e66:0x7a664a),
              translate({x,h,z})*scale({r,r*worn.range(.6f,1.96f),r*1.97f}));
    }
    // Thin scales of ochre and chalk follow the face of each
    // supporting tooth. A long stain catches the wall just below.
    for(int j=0;j<3;j++){
        float d=.6865f-.1725f*j;
        for(int i=0;i<9;i++){
            float x=worn.range(-.157f,.157f)-.012f*j;
            float r=worn.range(.006f,.042f);
            std::array<V3,14> trace;
            float length=worn.range(.072f,.123f);
            for(int k=0;k<7;k++){
                float t=k/6.f;
                auto p=V3{x+.007f*sinf(i+11*t),-.21f-.136f*j-length*t,d+.001f+.0006f*i};
                V3 edge=r*X*(.98f-t*.82f)*worn.range(.55f,1.21f);
                trace[2*k]=p+edge;
                trace[2*k+1]=p-edge;
            }
            sheet(m,2,7,trace,.013f,LIMESTONE,worn.chance(.78f)?0x706045:0xc6ad84);
        }
    }
    y.put(name,std::move(m),f);
}
// At the highest east return an oblique rock joint takes a long bite
// out of the toe. Lay headers across the fracture and advance the
// corner on eleven corbel courses. A 235 mm advance on a diagonal
// joint is less than half the bed height. Tie the tail of each deep
// block all the way back to the solid courses under the north half.
void cutwater(Yard& y,Affine f){
    Rng g(12602);
    Mesh m;
    for(int row=0;row<35;row++){
        float top=-.095f-row*.485f;
        // Corbel the first half metre over the springing. The deeper
        // courses gradually return to the diagonal face of the pier.
        constexpr float rake[]={.124f,.325f,.701f,1.074f,1.368f,1.673f,1.971f,
                                2.115f,2.374f,2.588f,2.788f,2.973f,3.08f};
        float notch=rake[std::min(12,row)];
        float end=3.5f-notch;
        // Two square shoulders and a splay. Change the direction of
        // the tail joints between courses. Both bond into the back.
        float set=g.range(.018f,.069f)+.097f*saturate((row-11)/17.f);
        if(row==1 || row==7)set+=.056f;
        auto bed=[&](V3 a,V3 b,V3 c,V3 d,bool key){
            Tint stone=pale(g.range(.676f,.974f)*(key?.944f:1),g.range(.91f,1.05f));
            slab(m,a,b,c,d,.488f,LIMESTONE,.036f,stone);
        };
        float drift=row%2?.302f:0;
        int n=std::max(1,int(end*.72f+.52f));
        for(int i=0;i<n;i++){
            float u=float(i)/n,v=float(i+1)/n;
            bed({end*u,top,set},{end*v,top,set},
                {(end-drift)*v,top,-3.33f},{(end-drift)*u,top,-3.33f},false);
        }
        int leaves=1+int(notch*1.15f+(row%2?.83f:0));
        float u=0;
        for(int i=0;i<leaves;i++){
            float v=i+1==leaves?1:(i+1+g.range(-.216f,.216f))/leaves;
            V3 nose{end,top,set},tail{end-drift,top,-3.33f};
            V3 point{3.5f+set,top,-notch},heel{3.5f+set,top,-3.33f};
            bed(mix(nose,point,u),mix(nose,point,v),mix(tail,heel,v),mix(tail,heel,u),true);
            u=v;
        }
    }
    y.put(bend,std::move(m),f);
}

// The visible native rock is continuous between the foothold and
// the upper quarry cut. Cleavage planes are oblique to both the
// masonry beds and the steps. Preserve a straight cut at foot level,
// a coarser, deeper overhang well above the traveller's head.
void ledge(Yard& y,Affine f,int index){
    const float start[]={5.3f,3.7f,8.41f,5.7f,3.1f,4.73f,6.9f};
    const float stop[]={13.43f,16.37f,16.21f,14.06f,13.03f,16.27f,13.27f};
    const float phase[]={4.3f,.6f,2.9f,1.1f,5.7f,4.9f,-1.6f};
    float a=start[index],b=stop[index],angle=phase[index];
    Rng g(index+42443);
    auto base=[&](float x){return index?-std::min(13.f,x)*7/13:0;};
    auto height=[&](float x){
        float shape=.66f+.132f*sinf(.81f*x+angle)+.091f*sinf(x*1.81f-2*angle);
        float high=index==6?0:std::min(x,13.f)*7/13;
        float ceiling=high-base(x)-1.19f;
        return std::max(.45f,std::min(ceiling,ceiling*shape+.565f+.29f*sinf(4.7f*x)));
    };
    auto face=[&](float x,float v){
        float h=height(x)*v;
        float t=base(x)+h;
        float ripple=.061f*sinf(3.14f*x+4*t)+.023f*sinf(7.8f*x-13*t)+.014f*sinf(13*x+15*t);
        float q=t-.153f*x+ripple+.296f*sinf(.49f*x+angle);
        float p=x+.189f*t+ripple;
        float tilt=sin(2.84f*q+angle);
        float pitch=.18f*tilt-.17f*sq(saturate(1-5*fabsf(tilt)));
        float joint=.157f*sq(saturate(1-7*fabsf(sinf(1.427f*p+angle))));
        float fine=.041f*sinf(8*x+7*t)+.072f*sinf(7*p-1.3f*q)+.018f*sinf(27*q);
        float turn=saturate(std::min(x-a,b-x)*1.47f)+.124f*sinf(2.8f*t);
        float edge=saturate(std::min(turn,6.87f-6.55f*v));
        float brash=.317f+.162f*sinf(.529f*p+angle)+.157f*sinf(.914f*q+angle);
        float jut=.543f+(.55f+brash)*saturate((h-2.48f)*.97f);
        if(!index)jut*=.72f;
        float d=(jut+pitch-joint+fine)*edge;
        d=std::min(d,-.038f+.134f*saturate(h-1.19f)+ripple*.51f+saturate(h-2.75f)*1.419f);
        return V3{x,t,d};
    };
    Mesh m;
    constexpr int u=98,v=88;
    auto at=[&](int i,int j){return face(mix(a,b,float(i)/u),float(j)/v);};
    // The concealed run is embedded in the rubble backing.
    for(int i=0;i<u;i++)for(int j=0;j<v;j++){
        V3 p=at(i,j),q=at(i+1,j),r=at(i+1,j+1),s=at(i,j+1);
        float band=p.y-.153f*p.x;
        Tint hue=pale(.798f+.083f*sinf(5.6f*band)+g.range(-.086f,.094f),.992f);
        m.quad(p,q,r,s,CRAG,hue);
        auto join=[&](V3 l,V3 r){
            V3 a=l,b=r;
            a.z=b.z=-.26f;
            m.quad(l,a,b,r,CRAG,0x9e907b);
        };
        if(!i)join(s,p);
        if(i+1==u)join(q,r);
        if(!j)join(p,q);
        if(j+1==v)join(r,s);
    }
    for(int i=0;i<200;i++){
        float x=g.range(a+.36f,b-.36f);
        V3 p=face(x,g.range(.136f,.998f));
        float r=g.range(.043f,.375f);
        if(p.y<base(x)+3)r=std::min(r,.064f);
        Affine fissure{X+.17f*Y,Y-.18f*X,Z-.19f*Y,p-Z*.097f};
        y.repeat(y.stones[g.index(17)],bend,f*fissure*scale({1.6f*r,.92f*r,r}),
                 pale(g.range(.597f,.939f)));
    }
    // Woody stems creep along ledges, then drop in broken curtains.
    // Stop the longest branches clear of the lower steps.
    const int shoots[]={1,5,3,3,4,4,2};
    int roots=shoots[index];
    for(int i=0;i<roots;i++){
        float x=mix(a,b,(i+g.range(.35f,.72f))/roots);
        if(!index)x=10.74f;
        V3 root=face(x,g.range(.66f,.994f));
        float fall=std::min(root.y-base(x)-3.34f,g.range(1.42f,3.56f));
        if(fall<.17f)continue;
        float size=std::min(fall+.48f,g.range(1.26f,2.23f));
        if(index==4 && x>10.43f)size*=.57f;
        if(index==2 || (index==5 && x<11))size*=.741f;
        if(index==3 && x>9.47f)size*=1.18f;
        V3 anchor=root-.29f*Z;
        for(int n=0;n<3;n++){
            float sign=n-1;
            V3 knee=anchor+V3{.37f*sign,.18f,.58f};
            V3 tip=knee+V3{sign*g.range(.32f,1.08f),-fall*g.range(.48f,.91f),.26f};
            tube(m,{{anchor,.081f},{knee,.041f},{tip,.012f}},BARK,7);
            for(int j=0;j<4;j++){
                float v=j*.327f;
                V3 p=mix(knee,tip,v);
                float r=size*mix(1,.47f,v)*g.range(.68f,1.284f);
                y.repeat(y.scrub[g.index(6)],bend,f*translate(p)*rotX(.72f+v)*rotY(g.range(-3,3))*
                         scale({r,r*.821f,r}),pale(g.range(.81f,1.01f),1.061f));
            }
        }
    }
    y.put(bend,std::move(m),f);
}

// Soil and a little water collect where the rock steps around the
// shade porch. Plant the same fissures as the small shrubs further
// up the ascent, but here the roots find much deeper pockets.
void clumps(Yard& y){
    Rng g(40721);
    for(int sign:{-1,1}){
        for(float z:{-12.03f,-9.72f,-7.1f,-5.65f}){
            float x=48+sign*g.range(6.85f,8.93f);
            float h=ground(x,z);
            if(h>39.21f)continue;
            float size=g.range(1.46f,2.41f);
            float across=std::min(fabsf(x-48)-5.74f,11.16f-fabsf(x-48))/(size*1.72f);
            auto pose=translate({x,h-.215f,z})*scale({across,1,1})*rotY(g.range(0,3));
            pocket(y,bend,pose,size,g);
            Mesh roots;
            for(int i=0;i<7;i++){
                float a=i*2.3999f;
                V3 root{0,-.52f,0},knee=Y*(.45f*size)+rotY(a).x*.43f;
                V3 end=Y*(size*g.range(.469f,1.384f))+rotY(a).x*(size*g.range(.28f,.67f));
                tube(roots,{{root,.131f},{knee,.057f},{end,.021f}},BARK,8);
                for(float u:{.58f,.96f}){
                    auto branch=pose*translate(mix(knee,end,u))*rotY(g.range(-PI,PI))*rotX(.41f);
                    y.repeat(y.scrub[g.index(6)],bend,branch*scale(size*g.range(.62f,1.19f)),
                        pale(g.range(.75f,1.12f),1.09f));
                }
            }
            y.put(bend,std::move(roots),pose);
        }
    }
}

// A branch from each descending gutter follows the far edge of the
// landing. The inside corner is formed from mitred stones, the outside
// lip from taller checks. All heights are relative to the landing.
void collect(Yard& y,Affine f,int index){
    Mesh m;
    Rng g(916641+index);
    std::vector<V3> line{{0,.205f,.48f},{.75f,.193f,.48f},{1.67f,.178f,.48f},
        {2.34f,.167f,.48f},{2.628f,.159f,.768f}};
    if(index>1){
        line.insert(line.end(),{{2.628f,.136f,1.73f},{2.628f,.115f,2.81f},
            {2.628f,.099f,3.75f},{2.628f,.079f,4.87f},{2.628f,.059f,5.83f},
            {2.628f,.047f,6.57f},{2.325f,.041f,6.873f},{1.738f,.028f,6.873f},
            {1.47f,.024f,7.141f},{1.47f,.017f,7.49f}});
    }else{
        // On the porch the short run discharges into the rubble
        // below the paving through a slotted catch basin.
        line.push_back({2.628f,.104f,1.924f});
        for(int i=0;i<2;i++)ashlar(m,{2.628f+(i?.21f:-.21f),.068f,2.17f},
            {.105f,.201f,.56f},LIMESTONE,i+65,.014f,0xd3bc94);
        for(int i=0;i<5;i++)ashlar(m,{2.628f,.086f,1.976f+.105f*i},
            {.348f,.115f,.067f},LIMESTONE,i+84,.009f,0xbfa980);
        ashlar(m,{2.628f,.012f,2.17f},{.41f,.07f,.56f},CRAG,417,.003f,0x34281f);
    }
    int n=int(line.size());
    auto normal=[&](int i){return normalize(cross(Y,line[i+1]-line[i]));};
    auto edge=[&](int i){
        V3 a=normal(std::max(0,i-1)),b=normal(std::min(n-2,i));
        return (a+b)/(1+dot(a,b));
    };
    for(int i=0;i<n-1;i++){
        V3 a=line[i],b=line[i+1],u=edge(i),v=edge(i+1);
        float wide=i==n-2 && index>1?.224f:.198f;
        auto bank=[&](float lo,float hi,float height,float depth,Tint colour){
            V3 up=Y*height;
            slab(m,a+up+hi*u,a+up+lo*u,b+up+lo*v,b+up+hi*v,depth,LIMESTONE,.009f,colour);
        };
        bank(-wide,wide,0,.262f,pale(g.range(.44f,.602f),.94f));
        for(int sign:{-1,1}){
            bank(sign<0?-wide:.106f,sign<0?-.106f:wide,.117f,.182f,
                 pale(g.range(.71f,.95f),.95f));
            for(int j=0;j<5;j++){
                float r=g.range(.006f,.022f),off=g.range(.067f,.11f)*sign;
                V3 p=mix(a+off*u,b+off*v,g.range(.13f,.92f))-.004f*Y;
                y.repeat(y.stones[g.index(17)],bend,f*translate(p)*scale({r,r*.51f,r*1.21f}),
                    pale(g.range(.35f,.66f),.87f));
            }
        }
    }
    y.put(bend,std::move(m),f);
}

// The footing is cut in level seats alongside the descending flight.
// The small upstand closes the sawn ends of the treads and separates
// the chalk scree from the walking surface. Water runs in the gap
// behind it. Keep the seat continuous across the return.
void tieCourse(Yard& y,Affine f,int index){
    Rng g(6112+index);
    // Long inclined copings are held by alternating short keys. The
    // face below is level-bedded. Trim each last stone to meet the
    // underside of the cap and overlap the bedding joint below it.
    Rng a(118128+index);
    auto span=[&](float start,float finish,float base,float fall){
        auto line=[&](float x){return base+fall*(x-start);};
        auto course=[&](Cut k,float high,float thick,float front,float length,float light){
            for(float l=start;l+.01f<finish;){
                float r=l+length*a.range(.56f,1.29f);
                if(r>finish-.42f)r=finish;
                float x=.5f*(l+r);
                float z=front+a.range(-.029f,.016f);
                Affine p{X+Y*fall,Y,Z,{x,line(x)+high,z-.241f}};
                y.repeat(y.stone[k][a.index(16)],bend,f*p*scale({r-l-.004f,thick,.482f}),
                    pale(light*a.range(.8f,1.03f),a.range(.934f,1.05f)));
                l=r;
            }
        };
        // Fine stone packing beds the long rising course and stops
        // short of its drip edge.
        Affine bed{X+fall*Y,Y,Z,{start,base,0}};
        y.fill(bend,f*bed,{0,.77f,.084f},{finish-start,.941f,.296f});
        course(Coping,.967f,.171f,.357f,1.37f,1.045f);
        course(Masonry,.342f,.811f,.316f,1.58f,.784f);
        // A second chain of stretchers slopes with the capstones.
        // The narrow lower drip throws water into the open cut.
        y.fill(bend,f*bed,{0,.283f,.02f},{finish-start,.803f,.223f});
        course(Masonry,.798f,.465f,.282f,1.28f,.965f);
        course(Coping,.409f,.079f,.346f,1.53f,.718f);
    };
    span(0,13,0,index?-7.f/13:0);
    if(index!=6)span(13,15.871f,index?-7:0,0);
    auto header=[&](float x,float h,float l){
        // The high backing keys into the cut. Behind a low continuous
        // kerb the darker invert pitches down to the flat landing.
        float slope=index && x<13 ? -7.f/13 : 0;
        auto stone=[&](Cut k,float z,float height,float width,float deep,float shade,float fall=0){
            Affine run{X+Y*fall,Y,Z,{x+l*.5f,h+height+fall*l*.5f,z}};
            y.repeat(y.stone[k][g.index(16)],bend,f*run*scale({l-.002f,deep,width}),
                     pale(shade*g.range(.81f,1),g.range(.91f,1.052f)));
        };
        // The old three headers consumed nine draws per station.
        // Preserve the approved gutter, sediment and tufts exactly.
        for(int i=0;i<9;i++)g.next();
        Rng flakes(16172+index*8392+int(211*x));
        for(int n=0;n<4;n++){
            float r=flakes.range(.012f,.044f);
            float dx=l*flakes.range(.08f,.9f);
            V3 p{x+dx,h+.962f+slope*dx,flakes.range(.156f,.249f)};
            y.repeat(y.stones[flakes.index(17)],bend,f*translate(p)*rotY(flakes.range(-.51f,.51f))*
                scale({1.45f*r,.383f*r,.812f*r}),pale(flakes.range(.551f,.82f)));
        }
        if(index && x>=13)return;
        stone(Coping,.51f,.205f,.355f,.425f,.578f,slope);
        stone(Coping,.647f,.316f,.119f,.431f,.982f,slope);
        for(int j=0,n=g.index(7);j<n;j++){
            float u=g.range(.037f,l-.037f),r=g.range(.006f,.028f);
            V3 p{x+u,h+.201f+slope*u,g.chance(.68f)?.377f:.567f};
            y.repeat(y.stones[g.index(17)],bend,f*translate(p)*rotY(g.range(-1,1))*scale({r*1.5f,r*.61f,r}),
                     pale(g.range(.37f,.84f)));
        }
        if(g.chance(.21f)){
            float u=g.range(.08f,.56f);
            auto p=f*translate({x+u,h+.181f+slope*u,.364f});
            y.repeat(y.herbs[g.index(4)],bend,p*rotY(g.range(-1,1))*scale(g.range(.48f,1.23f)));
        }
    };
    for(int i=0;i<20;i++)header(i*.65f,index?-.35f*i:0,.65f);
    if(index!=6)for(int i=0;i<3;i++)header(13+i*.957f,index?-7:0,.957f);
    if(index){
        // Terminate both side lips on a single keyed heel. The straight
        // channel meets the narrower invert in the level return here.
        auto toe=f*translate({13,-7,0});
        Mesh cheeks;
        auto rim=[&](float x,float d){
            return V3{x,.329f-.53846f*std::min(0.f,x),.48f+d};
        };
        for(auto segment:{std::pair{-.166f,0.f},std::pair{0.f,.191f}}){
            float l=segment.first,r=segment.second;
            slab(cheeks,rim(l,.107f),rim(l,.247f),rim(r,.247f),rim(r,.107f),
                .163f,LIMESTONE,.012f,0xe1d2b2);
        }
        y.put(bend,std::move(cheeks),toe);
        collect(y,toe,index);
    }
}

// Horizontal seats are dressed into a steeply dipping natural
// bed. Each face terminates at the actual surveyed ground with a
// short buried heel. The top cut ends with a rough projecting lip.
// Local +X follows the side of the stair and +Z faces outwards.
void bench(Yard& y,const char* label,Affine f,Rng& g,float x0,float x1,
           float seat,float reach,float depth,float scaleRock){
    float phase=g.range(-3,3),salt=g.range(.43f,1.83f);
    float thick=std::max(.28f,depth);
    int columns=std::max(7,int((x1-x0)*12/scaleRock));
    int rows=std::min(79,std::max(7,int(8*thick/scaleRock)));
    float heel=-.083f;
    Mesh m;
    auto pointOnBed=[&](int i,int j){
        float u=float(i)/columns,v=float(j)/rows;
        float x=mix(x0,x1,u);
        float span=.094f*scaleRock;
        float cap=std::min(1.f,6*v);
        float h=seat-v*thick;
        float seam=2.39f*x+phase+.32f*h+.074f*sinf(4.8f*h)+.24f*sinf(.95f*x-1.51f*h);
        float p=(1.42f+salt*.28f)*h-.65f*x+phase+.143f*sinf(4.64f*x+1.31f*h)+.16f*sinf(4*h);
        float split=sq(saturate(1-3.6f*fabsf(sinf(seam))));
        float grain=.47f*sinf(2.43f*seam+2.39f*p)+.28f*sinf(12*x+4*h+p)+.21f*sinf(22*x+15*h+seam);
        float band=std::min(.88f,sinf(2*p))-.78f*sq(saturate(1-3*fabsf(sinf(p))));
        float d=reach+span*(.16f*v+.43f*grain-cap*(1.416f*split-.77f*band+.61f*sinf(.65f*p-.87f*seam)));
        float rough=(i && i<columns)?.022f*scaleRock*sinf(4*seam+17*p):0;
        return V3{x+rough,h+span*.33f*grain*std::min(cap,5*(1-v)),d};
    };
    float value=g.range(.78f,.91f);
    auto colour=[&](V3 p){
        float vein=sinf(2.79f*p.y-1.17f*p.x+phase+.231f*sinf(6*p.y+2*p.x));
        return pale(value+.068f*vein+.042f*sinf(13*p.y+12*p.x+salt),.979f);
    };
    auto back=[&](V3 p){return V3{p.x,p.y,heel};};
    for(int i=0;i<columns;i++)for(int j=0;j<rows;j++){
        V3 a=pointOnBed(i,j),b=pointOnBed(i+1,j);
        V3 c=pointOnBed(i+1,j+1),d=pointOnBed(i,j+1);
        if((i+3*j)%5<2){
            m.tri(a,d,c,CRAG,colour(a));
            m.tri(a,c,b,CRAG,colour(b));
        }else{
            m.tri(a,d,b,CRAG,colour(a));
            m.tri(d,c,b,CRAG,colour(d));
        }
        m.quad(back(a),back(b),back(c),back(d),CRAG,0x73695c);
        if(!i)m.quad(a,back(a),back(d),d,CRAG,colour(a));
        if(i+1==columns)m.quad(c,back(c),back(b),b,CRAG,colour(c));
        if(!j)m.quad(a,b,back(b),back(a),CRAG,0xded4c1);
        if(j+1==rows)m.quad(c,d,back(d),back(c),CRAG,0x998976);
    }
    y.put(label,std::move(m),f);
    for(int i=0;i<columns*2;i++){
        float r=scaleRock*g.range(.009f,.043f);
        float u=g.range(.09f,.91f);
        int a=int(columns*u);
        auto p=mix(pointOnBed(a,0),pointOnBed(a+1,0),u*columns-a);
        p.z-=g.range(.021f,.084f)*scaleRock;
        y.repeat(y.stones[g.index(17)],label,f*translate(p)*rotY(g.range(-.4f,.4f))*
            scale({1.39f*r,.44f*r,.921f*r}),pale(g.range(.52f,.88f),.95f));
    }
}

// A quarry step is at once the head of the native rock and the bed
// of the lowest course. The local +X direction runs into the hill,
// +Z out of the wall. Zero marks the old line of the upper parapet.
struct QuarryStep { float start; int rows; };
void foundation(Yard& y,Affine f,int index,float length,float drop,
                std::initializer_list<QuarryStep> contour){
    bool diagonal=index==6;
    float top=diagonal?-6.397f:-.589f;
    float pitch=diagonal?.485f:.445f;
    std::vector<QuarryStep> landing(contour);
    int count=int(landing.size());
    landing.push_back({length,0});
    Rng g(1951037+29*index);
    float phase=g.range(0,TAU);
    float slope=g.range(.156f,.271f);
    const float back=-.171f;
    Mesh rock;
    auto row=[&](int i){return top-pitch*i;};
    auto smooth=[](float a){
        float u=saturate(a);
        return u*u*(3-2*u);
    };

    // Dress a narrow level margin outside the last through stone.
    // The next two hands of width shed rain towards the natural edge.
    // Joints pass obliquely across each riser. The undercut flank
    // becomes increasingly rough below the chisel line.
    for(int i=0;i<count;i++){
        float l=landing[i].start,r=landing[i+1].start;
        int n=landing[i].rows;
        float high=row(n);
        float foot=std::min(-drop-.89f,high-2.85f);
        for(int j=0;j<8;j++){
            auto q=point(f,{mix(l,r,j/7.f),0,.741f});
            foot=std::min(foot,ground(q.x,q.z)-f.p.y-.336f);
        }
        auto lip=[&](float x){
            float s=x+phase;
            return .927f+.074f*sinf(3.94f*s)+.055f*sinf(6.19f*s)+
                .024f*sinf(13.38f*s)+.013f*sinf(34*x-.83f*phase);
        };
        auto body=[&](float x,float h){
            float d=high-h;
            // Both faces meet under the lower shelf. At each cut
            // return carry the grain uninterrupted across the riser.
            if(i)d-=std::max(0.f,high-row(landing[i-1].rows))*smooth(1-(x-l)/.61f);
            if(i+1<count)d-=std::max(0.f,high-row(landing[i+1].rows))*smooth(1-(r-x)/.61f);
            float rain=.13f*sinf(2.8f*x-2.77f*h+phase)+.047f*sinf(7.37f*x+3.47f*h);
            float strike=x+slope*h+.11f*sinf(x-2.67f*h)+.43f*rain;
            float dip=h-.259f*x+rain+.15f*sinf(1.93f*x+phase);
            float fissure=.321f*sq(saturate(1-3.93f*fabsf(sinf(1.55f*strike+phase))));
            float seam=.18f*sq(saturate(1-3.08f*fabsf(sinf(2.17f*dip+phase))));
            float split=.13f*sinf(3.06f*strike+2.09f*dip)+.039f*sinf(11.19f*strike-5.02f*dip)+
                .026f*sinf(19.37f*dip+6.79f*strike);
            float width=1.713f+.338f*sinf(1.216f*strike+phase)+.438f*sinf(.817f*dip)
                +.221f*sinf(2.34f*dip-.883f*strike)-fissure-seam+split;
            // The low shoulder extends towards the adjoining bank.
            // Its projecting edges disappear beneath the neighbouring
            // ledges. At the cut corner stay behind the temple ray.
            if(index==3 || index==1)width+=.47f;
            if(index==5)width+=.165f;
            float z=mix(lip(x),std::max(.779f,width),smooth((d-.151f)/1.514f));
            z+=smooth((d-.117f)/.29f)*(.113f*sinf(5.34f*strike+phase)
                +.088f*sinf(6.07f*dip-3.16f*strike)+.039f*sinf(19.5f*strike+phase)
                -.086f*sq(saturate(1-2.21f*fabsf(d-.31f)))+.156f*clamp(
                    2.41f*sinf(4.47f*dip+phase),-.42f,.66f));
            if(diagonal){
                z=std::min(z,1.059f+.048f*sinf(3.47f*strike));
                // The preceding landing passes the foot of this
                // spur. Cut back to the wall behind its gutter.
                float wall=.422f+.622f*x+.031f*sinf(2.615f*dip+phase);
                z=mix(z,std::min(z,wall),smooth((-h-10.11f)/1.15f));
            }
            if(index==4)z=std::min(z,1.394f+.092f*x+.083f*sinf(2.01f*dip));
            // The broad heel at the western corners comes round the
            // end of the wall, leaving the upper course ends visible.
            float heel=(index&1)?smooth(1-x/2.97f)*smooth((d-.13f)/2.41f):0;
            float returnEnd=x-heel*(.895f+.37f*sinf(h+phase)+.51f*split);
            return V3{returnEnd,h,z};
        };
        auto rockTint=[&](V3 p){
            float b=p.y-.21f*p.x;
            return pale(.793f+.095f*sinf(4.4f*b+phase)+.041f*sinf(14.31f*b+6.9f*p.x),.964f);
        };
        int across=std::max(16,int(ceilf((r-l)*18)));
        int down=std::min(138,int(ceilf((high-foot)*12)));
        auto sample=[&](float x,int j){
            float t=float(j)/down;
            return body(x,mix(high-.11f,foot,t));
        };
        // A worn chisel line leads into the chipped nose. Subdivide
        // the plane of the shelf itself so the edge has no long fans.
        auto rim=[&](float x,int j){
            float z=lip(x),t=sinf(x*11.23f+phase)+.31f*sinf(x*41.2f);
            switch(j){
                case 0:return V3{x,high,back};
                case 1:return V3{x,high,.588f};
                case 2:return V3{x,high-.013f+.007f*t,z-.116f};
                case 3:return V3{x,high-.045f+.018f*t,z-.022f};
                default:return sample(x,0);
            }
        };
        auto front=[&](float x,int j){return j<4?rim(x,j):sample(x,j-4);};
        auto rear=[&](float x,int j){
            auto p=front(x,j);
            return V3{x,p.y,back};
        };
        auto face=[&](V3 a,V3 b,V3 c,V3 d,Tint tint){
            if(length2(cross(b-a,c-a))>1e-13f)rock.tri(a,b,c,CRAG,tint);
            if(length2(cross(c-a,d-a))>1e-13f)rock.tri(a,c,d,CRAG,tint);
        };
        for(int k=0;k<across;k++){
            float x=mix(l,r,float(k)/across),end=mix(l,r,float(k+1)/across);
            for(int j=0;j<4+down;j++){
                V3 a=front(x,j),b=front(x,j+1),c=front(end,j+1),d=front(end,j);
                Tint col=j<2?pale(.984f+.04f*sinf(3.1f*x),.968f):rockTint(a);
                face(a,b,c,d,col);
                if(j>0)face(rear(end,j),rear(end,j+1),rear(x,j+1),rear(x,j),0xa29989);
                if(j==3+down)face(b,rear(x,j+1),rear(end,j+1),c,0x837464);
            }
        }
        // The two exposed cheeks turn into the packed heart below
        // the masonry. Continue splitting and bedding around their
        // corners, avoiding a planar triangle swept to the heel.
        for(int side:{-1,1}){
            bool end=side<0?i==0:i==count-1;
            float x=side<0?l:r;
            constexpr int pieces=25;
            auto fold=[&](int j,int m){
                float u=float(m)/pieces;
                auto p=mix(rear(x,j),front(x,j),u);
                if(!end || !m || m==pieces)return p;
                float ds=high-p.y;
                float w=smooth((ds-.095f)/.672f)*sinf(PI*u);
                float strike=2.31f*p.z+.65f*p.y+phase;
                float dip=3.64f*p.y-.91f*p.z+.14f*sinf(7.82f*p.z+phase);
                float part=.167f*sq(saturate(1-2.35f*fabsf(sinf(dip))));
                float flute=.088f*sinf(4.91f*strike+1.04f*dip)+
                    .042f*sinf(6.19f*strike-3.17f*dip)+.031f*sinf(15.18f*strike);
                float breadth=(index&1)?.444f:.271f;
                if(diagonal && side<0)w*=smooth((p.y+11.26f)/1.15f);
                p.x+=side*w*(breadth+.157f*sinf(strike)+.171f*sinf(dip)-part+flute);
                return p;
            };
            for(int j=1;j<down+4;j++)for(int m=0;m<pieces;m++){
                auto a=fold(j,m),b=fold(j+1,m),c=fold(j+1,m+1),d=fold(j,m+1);
                auto hue=rockTint({a.z,a.y,0});
                if(side<0)face(a,b,c,d,hue);
                else face(a,d,c,b,hue);
            }
        }
        // Water, grit and the occasional thorn collect along the
        // exposed part of the bed. Leave the broadest arris clear.
        for(int k=0;k<int((r-l)*24);k++){
            float x=g.range(l+.059f,r-.059f),z=g.range(.604f,lip(x)-.095f);
            float size=.012f+.068f*sq(g.unit());
            auto p=f*translate({x,high-.009f,z})*rotY(g.range(-.741f,.651f));
            y.repeat(y.stones[g.index(17)],bend,p*scale({1.48f*size,size*.461f,.96f*size}),
                pale(g.range(.551f,.902f),.938f));
            if(k%17==0 && z>.715f)y.repeat(y.herbs[g.index(4)],bend,p*scale(g.range(.91f,1.63f)));
        }
        if(!diagonal && index!=4 && i==count-2 && (index%2 || index==0)){
            auto root=f*translate({.53f*l+.47f*r,high-.047f,.716f});
            pocket(y,bend,root,g.range(.512f,.869f),g);
        }
    }
    y.put(bend,std::move(rock),f);

    // Long lower stretchers run right up to the vertical quarry cut.
    // Place the wider damp-stained headers on the same shelf plane.
    // A through joint is broken everywhere except at the rock itself.
    auto run=[&](float l,float r,float h,float thick,float out,Cut cut,float tone,bool first){
        while(l<r-.005f){
            float end=l+g.range(.760f,first?1.561f:2.014f);
            if(end>r-.411f)end=r;
            float ext=out+g.range(-.022f,.024f);
            V3 p{.5f*(l+end),h,.5f*ext-.142f};
            y.repeat(y.stone[cut][g.index(16)],bend,f*translate(p)*scale({end-l-.003f,thick,ext+.284f}),
                 pale(tone*g.range(.804f,1.036f),g.range(.942f,1.021f)));
            l=end;
        }
    };
    for(int j=0;j<18;j++)for(int i=0;i<count;){
        if(landing[i].rows<=j){i++;continue;}
        float l=landing[i].start;
        bool bed=landing[i].rows==j+1;
        while(landing[i].rows>j && (landing[i].rows==j+1)==bed)i++;
        float r=landing[i].start;
        float front=bed?.589f:.327f+.023f*j;
        run(l,r,row(j),pitch+.002f,front,bed?Coping:Masonry,bed?.781f:.994f,bed);
    }
    if(!diagonal){
        run(0,length,-.382f,.212f,.448f,Coping,1.064f,false);
        run(0,length,-.14f,.246f,.312f,Masonry,.773f,false);
        run(0,length,.007f,.154f,.349f,Coping,1.065f,false);
    }
}
void buttress(Yard& y,Affine f,int index,float length,float drop){
    auto build=[&](std::initializer_list<QuarryStep> profile){
        foundation(y,f,index,length,drop,profile);
    };
    switch(index){
        case 0:build({{0,9},{1.78f,7},{3.34f,8},{5.04f,6},{6.78f,4}});break;
        case 1:build({{0,10},{2.19f,8},{4.06f,6},{5.89f,4}});break;
        case 2:build({{0,10},{1.42f,8},{3.51f,6},{5.14f,7},{6.29f,5}});break;
        case 3:build({{0,9},{1.23f,7},{2.83f,5},{4.65f,7},{6.38f,5}});break;
        case 4:build({{0,16},{1.26f,12},{2.29f,9},{3.39f,6}});break;
        case 5:build({{0,8},{1.34f,6},{2.43f,4}});break;
    }
}
void diagonalBed(Yard& y,Affine ret){
    Affine cut=ret*translate({.579f,0,-.161f})*rotY(.25f*PI);
    foundation(y,cut,6,4.331f,14.43f,{{0,7},{1.37f,6},{2.72f,4}});
}
void trussing(Yard& y){
    Rng g(524013);
    constexpr float k=7.f/13;
    for(int i=0;i<6;i++){
        float s=i%2?-1:1;
        Affine f{{s,0,0},Y,Z,{48-s*6.5f,42+7.f*i,-19-4.f*i}};
        Affine ret=f*translate({13,7,0});
        float depth=i?14.47f:7.33f;
        // At the upper eastern landing the natural face dies back
        // before the end of the stair. Show the bonded corner here
        // and keep the notch to the south of the temple open.
        bool east=i==4;
        Affine front=f*scale({east?.812f:1,1,.398f});
        Affine natural=f*translate({0,0,-.143f})*scale({east?.718f:.958f,1,.134f});
        revetment(y,bend,front,g,16.46f,7,depth,k,i?k:0,.79f);
        shoulder(y,bend,natural,g,16.44f,7,depth,k,i?k:0,i?.911f:.70f);
        tieCourse(y,f,i);
        ledge(y,f,i);
        // Fold the crag round the outer return and into bare earth.
        Affine side{-Z,Y,X*s,point(ret,{3.5f,0,0})};
        float w=i==5?4:8;
        Affine flank=east?side*translate({3.24f,0,0})*scale({.595f,1,1}):side;
        Affine crag=east?side*translate({4.42f,0,0})*scale({.4475f,1,.795f}):side;
        revetment(y,bend,flank*scale({1,1,.32f}),g,w,0,depth,0,0,1.331f);
        shoulder(y,bend,crag*translate({0,0,-.36f})*scale({1,1,.193f}),g,w,0,depth+.31f,0,0,1.434f);
        buttress(y,east?side*translate({3.29f,0,0}):side,i,east?4.71f:w,depth);
        if(east)diagonalBed(y,ret);
        // Return the moulding behind the channel's back wall where
        // the two opposing slopes converge at the first step.
        band(y,bend,f*scale({1,1,.636f}),13,k);
        band(y,bend,ret,3.46f,0,1.47f);
        outlet(y,bend,ret*translate({1.47f,0,0}),1.08f,.524f);
    }
    // Project the apron over the last change of direction.
    Affine head=translate({41.5f,84,-43});
    revetment(y,bend,head*scale({1,1,.55f}),g,13.47f,0,7.5f,0,k,.83f);
    shoulder(y,bend,head*translate({0,0,-.143f})*scale({.941f,1,.134f}),g,13.45f,0,7.5f,0,k,.874f);
    tieCourse(y,head,6);
    ledge(y,head,6);
    band(y,bend,head*scale({1,1,.627f}),13.47f,0,11.045f);
    outlet(y,bend,head*translate({11.045f,0,0}),1.03f,.58f);
    // The lower flanks overlap a ragged rock shoulder. Outcrops die
    // away under the toe. Keep the outermost edges in the reservation.
    for(float s:{-1,1}){
        for(int i=0;i<4;i++){
            float level=21+5.25f*i,z=26-10.15f*i;
            Affine f{-Z,Y,X*s,{48+s*5.617f,level,z}};
            float depth=std::max(5.36f,level+5.25f-ground(f.p.x,z)+1);
            float l=i==3?8.55f:10.15f;
            revetment(y,stair,f,g,l,5.25f,depth,5.25f/8.55f,0,1.47f);
            shoulder(y,stair,f,g,l,5.25f,depth,5.25f/8.55f,0,1.97f);
            band(y,stair,f,8.55f,5.25f/8.55f);
            if(i<3){
                Affine rest=f*translate({8.55f,5.25f,0});
                band(y,stair,rest,1.6f,0,.787f);
                outlet(y,stair,rest*translate({.787f,0,0}),1.26f,.623f);
            }
            for(int j=0;j<117;j++){
                float x=g.range(0,i==3?8.4f:10.1f);
                float d=g.range(.59f,3.075f);
                V3 p=point(f,{x,0,d});
                float floor=ground(p.x,p.z);
                float diff=std::min(5.25f,x*5.25f/8.55f)+level-floor;
                float a=g.range(.21f,1.511f);
                float h=std::min(a*g.range(.72f,1.94f),std::max(.17f,diff*(1-d*.21f)*g.range(.34f,.93f)));
                float depth=std::min({a*.836f,d*.71f,(4.3f-d)*.741f});
                V3 size{a,h,depth};
                Affine face=f*translate({x,floor-level-.039f,d})*scale(size);
                y.repeat(y.stones[g.index(17)],stair,face,pale(g.range(.59f,.97f)));
                if(j%7==0 && h>.23f){
                    auto f1=f*translate({x,floor-level+h*.626f,d});
                    y.repeat(y.scrub[g.index(6)],stair,f1*rotY(g.range(0,PI))*scale(g.range(.51f,1.83f)));
                }
            }
        }
    }
}

// Heel of the procession. The square comes round the west cheek
// of the first flight. Step its plinth into the bank instead of
// leaving a vertical cut down to the compacted bed. The made
// ground feathers out into the open soil at both ends.
void apron(Yard& y){
    Rng g(151835);
    for(int sign:{-1,1}){
        float x=48+sign*5.614f;
        auto grade=[](float l){
            return 15+.5f*clamp(l,0,6)+.5f*clamp(l-8,0,6);
        };
        auto width=[&](float l){
            if(sign==1)return .392f+.18f*saturate(l*.3f);
            return .286f+saturate((l-2.02f)*1.22f)*(1.36f+.49f*sinf(2.21f*l)+.61f*sinf(.76f*l));
        };
        auto surface=[&](float l,float t){
            float d=mix(-.139f,width(l),t),z=42-l;
            float q=x+d*sign;
            float bank=ground(q,z);
            float lip=std::max(bank,grade(l)-.76f-.43f*saturate(l*.32f));
            float top=mix(lip,bank,t*t);
            float fine=.113f*sinf(7*l+11*t)+.059f*sinf(37*l-13*t)+.052f*sinf(39*t+12*l);
            float lift=(.057f+.45f*fine)*saturate(2*(1-t));
            top+=lift-.19f*sq(saturate((t-.81f)*5.3f));
            float rebate=grade(.5f*floorf(l*2))-.733f;
            top=mix(std::min(rebate,top),top,saturate((d-.514f)*2.25f));
            top=mix(bank-.073f,top,std::min(saturate(l*4),saturate(16-l)));
            return V3{q,top,z};
        };
        Mesh mound;
        constexpr int n=180,m=20;
        auto edge=[&](int i,int j){return surface(i*16.f/n,float(j)/m);};
        for(int i=0;i<n;i++)for(int j=0;j<m;j++){
            V3 a=edge(i,j),b=edge(i+1,j),c=edge(i+1,j+1),d=edge(i,j+1);
            if(sign==1)std::swap(b,d);
            mound.quad(a,b,c,d,SOIL,pale(g.range(.77f,.965f),.962f));
        }
        y.put(entry,std::move(mound),{});
        Rng key(216562+sign);
        Affine bank{-Z,Y,X*float(sign),{x,0,42}};
        for(int i=0;i<32;i++){
            float l=.25f+i*.5f;
            float h=grade(.5f*i)-.153f;
            float seat=h-.465f;
            float below=seat-.286f;
            for(int j=0;j<=3;j++)
                below=std::min(below,ground(x+sign*.47f,42-l-.25f+j/6.f)-.111f);
            bench(y,entry,bank,key,l-.25f,l+.25f,seat,key.range(.43f,.464f),seat-below,.53f);
            // A level bearing below each skew stretcher. Deep pieces
            // enter the bank on the uphill side of the quarried step.
            float foot=.5f*i,z=key.range(.301f,.386f);
            float delta=grade(foot+.5f)-grade(foot);
            Mesh s;
            slab(s,{foot,seat,z},{foot+.5f,seat,z},{foot+.5f,h-.313f+delta,z},
                    {foot,h-.313f,z},.612f,LIMESTONE,.016f,pale(key.range(.57f,.798f)));
            y.put(entry,std::move(s),bank);
            for(int j=0;j<5;j++){
                float r=key.range(.035f,.126f);
                auto p=bank*translate({l+key.range(-.181f,.184f),seat-.023f,z+.051f});
                y.repeat(y.stones[key.index(17)],entry,p*rotY(key.range(-.54f,.47f))*
                    scale({1.56f*r,.65f*r,r}),pale(key.range(.61f,.995f)));
            }
            if(i>4 && i<29 && (sign==-1 || i%6>2)){
                float size=key.range(.148f,.352f);
                Affine face{X+.32f*Y,Y-X*.381f,Z,{l,seat-size*key.range(.39f,.97f),.399f}};
                y.repeat(y.beds[key.index(14)],entry,bank*face*scale({size*1.48f,size,.84f*size}),
                    pale(key.range(.63f,.96f)));
            }
        }
        // Two staggered chains lock a dozen short seats under each
        // run. Hold the riser changes at the two ends of the landings.
        for(float start:{0,6,8,14}){
            float end=start+(start==0||start==8?6:2);
            float slope=(grade(end)-grade(start))/(end-start);
            Affine packing{X+slope*Y,Y,Z,{start,grade(start),0}};
            y.fill(entry,bank*packing,{0,-.346f,.034f},{end-start,-.131f,.284f});
            for(int row=0;row<2;row++){
                for(float a=start;a<end-.01f;){
                    float b=a+key.range(.81f,1.84f);
                    if(b>end-.39f)b=end;
                    float l=.5f*(a+b),h=grade(l)-(row?.11f:.30f);
                    float reach=key.range(-.027f,.017f)+(row?.384f:.306f);
                    Affine p{X+Y*slope,Y,Z,{l,h,reach-.291f}};
                    y.repeat(y.stone[row?Coping:Masonry][key.index(16)],entry,bank*p*
                        scale({b-a-.004f,row?.193f:.171f,.582f}),
                        pale(key.range(.764f,1.018f)*(row?1:.91f)));
                    a=b;
                }
            }
        }
        for(int j=0;j<(sign==1?421:1372);j++){
            float l=g.range(.169f,15.877f),t=g.range(.04f,.943f);
            V3 p=surface(l,t);
            float a=std::min(g.range(.031f,.136f)*sq(g.unit())+.006f,.18f*width(l));
            V3 r{.841f*a,a*g.range(.31f,.66f),1.21f*a};
            if(fabsf(p.x-x)<.47f+1.5f*a)continue;
            auto pose=translate(p-Y*r.y*.14f)*rotY(g.range(-1,1))*scale(r);
            y.repeat(y.stones[g.index(17)],entry,pose,pale(g.range(.53f,.916f),.948f));
            if(g.chance(.125f)){
                float h=g.range(.62f,1.82f);
                y.repeat(y.herbs[g.index(4)],entry,translate(p-Y*.02f)*rotY(g.range(-3,3))*scale(h));
            }
            if(l>2.56f && g.chance(sign==1?.027f:.021f) && fabsf(p.x-x)>.913f){
                auto pose=translate(p-Y*.024f)*rotY(g.range(-2,2));
                y.repeat(y.scrub[g.index(6)],entry,pose*scale(g.range(.28f,.653f)),pale(g.range(.64f,1)));
            }
        }
    }
    // Gravel carried over the outermost edge of the flags. Leave
    // the elbow of the path and the handoff to the square clean.
    for(int i=0;i<708;i++){
        float x=g.range(34.77f,53.77f);
        float z=g.chance(.43f)?44:40;
        if(z<42 && x>42)continue;
        float r=.007f+.045f*sq(g.unit());
        V3 p{x,14.998f,z+sq(g.unit())*.279f*(z==44?-1:1)};
        y.repeat(y.stones[g.index(17)],entry,translate(p)*rotY(g.range(-3,3))*scale({r,.39f*r,.71f*r}),
            pale(g.range(.36f,.76f)),g.chance(.64f)?SOIL:LIMESTONE);
        if(g.chance(.047f))
            y.repeat(y.herbs[g.index(4)],entry,translate({x,14.966f,z})*scale(g.range(.55f,1.55f)));
    }
}

// Foot of a flight at local X=0. A single incline of packed rubble
// under stepped headers. The exposed wall remains level-bedded below
// its sloping top course. Cut one skew stone where each bed runs out.
void flight(Yard& y,Path& path,const char* name,Affine f,int steps,float rise,float going,
            float width,float bed,bool traverse=false){
    float h=steps*rise,l=steps*going,k=rise/going,b=.5f*width;
    Mesh m;
    float t=traverse?.31f:.062f;
    slab(m,{0,bed,b-t},{l,bed,b-t},{l,h-.03f,b-t},{0,-.03f,b-t},width-2*t,CRAG,.011f,0xc7b3a7);
    y.put(name,std::move(m),f);
    for(int i=0;i<steps;i++){
        // Standing edge, middle line of wear and back joint at the next toe.
        float x=(i+.5f)*going,v=rise*(i+1);
        Affine across{Z,Y,-X,{x,v,0}};
        // Stop the tread beneath the outer guard. A projecting toe
        // would otherwise show through the joint below the coping.
        if(traverse)across=across*translate({-.102f,0,0})*scale({.949f,1,1});
        y.row(name,f*across,Step,-b,b,0,0,going+.016f,rise+.087f,0,traverse?1.51f:1.79f);
        // A shallow bed of compacted chips closes the joints of
        // the individual transverse slabs above the inclined fill.
        if(traverse)y.fill(name,f*across,{-b+.04f,-.208f,-.16f},{b-.04f,-.012f,.159f});
        V3 p=point(f,{x,v,0});
        if(ground(p.x,p.z)>p.y-.025f)throw std::runtime_error("sacred stair bed too high");
        path.points.push_back(p);
    }
    for(int side:{1,-1}){
        if(side<0 && traverse) continue;
        float edge=traverse?b-.246f:b+.307f,d=traverse?.50f:.63f;
        Affine outer=f*scale({1,1,float(side)});
        Mesh skews;
        int n=steps/2;
        for(int i=0;i<n;i++){
            float lo=h*(n-i-1)/n-.107f,hi=h*(n-i)/n-.107f;
            float x0=l*(n-i-1)/n,x1=l*(n-i)/n;
            float x2=std::min(l,x1+y.g.range(.69f,1.25f));
            if(x1>l-.01f) {
                // Last short triangular joint closes against the return pad.
                slab(skews,{x0,lo,edge+.5f*d},{l,lo,edge+.5f*d},
                     {l,hi,edge+.5f*d},{l-.07f,hi,edge+.5f*d},d,LIMESTONE,.012f);
            }else{
                slab(skews,{x0,lo,edge+.5f*d},{x2,lo,edge+.5f*d},
                     {x2,hi,edge+.5f*d},{x1,hi,edge+.5f*d},d,LIMESTONE,.016f,
                     pale(y.g.range(.71f,.94f)));
            }
            if(x2<l-.16f)y.row(name,outer,Masonry,x2,l,hi,edge,d,hi-lo);
            else if(x2<l-.001f)y.cut(Masonry,name,outer,{(x2+l)*.5f,hi,edge},{l-x2,hi-lo,d},0xd4cbc1);
        }
        y.put(name,std::move(skews),outer);
        y.wall(name,outer,0,l,edge,-.107f,bed,d);
        coping(y,name,outer,0,l,edge,0,d,k);
    }
}

// Both sides of the broad lower stairs. Stretcher courses enter the
// sloping cheeks at each end. Wide coping stones overhang the face.
void crossRest(Yard& y,Path& route,const char* name,float level,float z,float depth,float bottom){
    pavement(y,name,43,53,z-depth,z,level);
    y.fill(name,{}, {43.04f,bottom,z-depth},{52.96f,level-.104f,z});
    Affine base=translate({48,level,z})*rotY(PI*.5f);
    for(int s:{-1,1}){
        if(name==stair){
            y.wall(name,base,0,depth,s*5.307f,-.102f,bottom-level,.63f);
            drainCoping(y,name,base,0,depth,s*5.307f,.63f,.787f);
        }else{
            y.wall(name,base,0,depth,s*5.307f,0,bottom-level,.63f);
            coping(y,name,base,0,depth,s*5.307f,0,.63f);
            pier(y,name,{48+5.307f*s,level,z-depth*.43f},.778f);
        }
    }
    route.points.push_back({48,level,z-depth*.5f});
}

void ascent(Yard& y){
    auto& w=y.w;
    w.occupy(34,26,54,44);
    w.occupy(38,-48,58,26);
    // Give pedestrians a body's width around the first cheek. The
    // survey corner (48,42) itself is the toe of the first rise.
    Path p{"steps",{{34,15,42},{40,15,42},{41.8f,15,43},{48,15,43},{48,15,42}},1.10f};
    pavement(y,entry,34,42,40,44,15);
    pavement(y,entry,42,54,42,44,15);
    for(int i=0;i<2;i++){
        float level=15+3*i,z=42-8*i;
        flight(y,p,entry,translate({48,level,z})*rotY(PI*.5f),20,.15f,.30f,10,14-level);
        crossRest(y,p,entry,level+3,z-6,2,14);
        for(int s:{-1,1})if(!i)pier(y,entry,{48+s*5.307f,level,z-.24f},.79f);
    }
    for(int i=0;i<4;i++){
        float level=21+5.25f*i,z=26-10.15f*i;
        flight(y,p,stair,translate({48,level,z})*rotY(PI*.5f),30,.175f,.285f,10,
               std::min(-3.2f,ground(48,z)-level-1.2f));
        if(i<3)crossRest(y,p,stair,level+5.25f,z-8.55f,1.6f,ground(48,z-8.55f)-1);
    }
    // At the bottom turn, the landing opens to the west beside the
    // last pair of columns. Continue the cheeks round both corners.
    y.fill(porch,{}, {38.3f,34,-19},{57.7f,41.92f,-13.32f});
    pavement(y,porch,38,58,-19,-13,42);
    for(int s:{-1,1}){
        float a=s==-1?38:53.61f,b=s==-1?42.39f:58;
        y.wall(porch,{},a,b,-13.286f,41.91f,33,.57f);
        coping(y,porch,{},a,b,-13.286f,42,.57f);
        float x=48+s*9.71f;
        Affine f=translate({x,42,-13.57f})*rotY(PI*.5f);
        y.wall(porch,f,0,5.43f,0,-.07f,-10,.57f);
        coping(y,porch,f,0,5.43f,0,0,.57f);
        pier(y,porch,{x,42,-13.286f});
        pier(y,stair,{48+5.3f*s,42,-13.286f});
    }
    y.cover(porch,translate({48,42,-15.98f}),4.14f,1.86f,1.52f,3.97f);
    for(int s:{-1,1})y.lamp(porch,translate({48+s*2.96f,42,-15.14f}),1.13f);
    p.points.insert(p.points.end(),{{48,42,-16.91f},{40,42,-16.91f}});

    // One eastward flight, one westward flight, repeated three times.
    // The entire 3.5 m outer return is level between neighbouring runs.
    for(int i=0;i<6;i++){
        float sign=i%2?-1:1,level=42+7*i,z=-21-4*i;
        Affine f{{sign,0,0},Y,Z,{48-sign*6.5f,level,z}};
        p.points.push_back(point(f,{-1.67f,0,0}));
        flight(y,p,bend,f,40,.175f,.325f,4,-15.42f,true);
        p.points.push_back(point(f,{14.67f,7,0}));
    }
    for(int i=0;i<=6;i++){
        float sign=i%2?1:-1,level=42+7*i;
        float a=i==0?-19:-15-4*i,b=i==6?-43:-23-4*i;
        float x0=48+6.5f*sign,x1=x0+3.5f*sign;
        Affine f{{sign,0,0},Y,Z,{x0,level,a}};
        float splay=i==5?3.265f:0;
        y.fill(bend,f,{0,-16,b-a},{3.23f,-.14f,-.23f-.9f*splay});
        if(i==5)cutwater(y,f);
        pavement(y,bend,std::min(x0,x1),std::max(x0,x1),b,i?a-.49f:a,level);
        Affine side=f*translate({3.215f,0,0})*rotY(PI*.5f);
        Affine flank=side*translate({splay,0,0})*scale({1-splay/(a-b),1,1});
        y.wall(bend,flank,0,a-b,0,-.098f,-16,.57f);
        coping(y,bend,side,0,a-b,0,0,.57f);
        if(i){
            y.wall(bend,f,0,2.93f,-.246f-splay,-.098f,-16,.5f);
            drainCoping(y,bend,f,0,2.93f,-.246f,.5f,1.47f);
        }else {
            // Hidden cheek under the opening into the shade porch.
            y.wall(bend,f,0,2.95f,-.18f,-.098f,-8,.34f);
        }
        pier(y,bend,{x1-sign*.293f,level,a-.264f});
        if(i<6)pier(y,bend,{x1-sign*.293f,level,b+.23f});
    }
    // The top cross-walk only extends to X55. The low cut in the rock
    // continues east. Face the stop end down to the return below.
    pavement(y,bend,38,41.5f,-48,-43,84);
    pavement(y,bend,41.5f,55,-48,-43.551f,84);
    y.fill(bend,{}, {38.29f,68,-48},{54.78f,83.86f,-43.34f});
    for(int x:{38,55}){
        Affine f=translate({x==38?38.288f:54.712f,84,-43})*rotY(PI*.5f);
        y.wall(bend,f,0,5,0,-.09f,-16,.57f);
        coping(y,bend,f,0,5,0,0,.57f);
        pier(y,bend,{f.p.x,84,-43.26f});
    }
    y.wall(bend,{},41.5f,54.48f,-43.28f,83.892f,68,.56f);
    drainCoping(y,bend,translate({41.5f,84,-43}),0,12.98f,-.28f,.56f,11.045f);
    pier(y,bend,{41.69f,84,-43.28f});
    // Cross the clear strip on the seaward side of the outer shafts.
    p.points.insert(p.points.end(),{{39.85f,84,-44.38f},{48,84,-44.38f},{48,84,-48},
        {48,84,-55},{48,84,-68},{60,84,-72},{98,84,-72}});
    w.paths.push_back(std::move(p));
    for(auto q:{V3{46.33f,18,35.04f},V3{49.6f,21,26.71f},V3{49.13f,26.25f,16.68f},
        V3{50.24f,26.25f,16.31f},V3{44.9f,36.75f,-3.61f},V3{45.2f,42,-16.1f},
        V3{55.87f,49,-23.05f},V3{39.39f,56,-26.53f},V3{56.31f,63,-30.65f}})
        w.anchors.push_back({"person",q,q.x<41?PI*.5f:q.x>54?-PI*.5f:PI-.23f});
}

// The outer face lies on the survey line. Back from it a second skin
// retains a raised wall walk. Corner courses alternate full headers.
void curtain(Yard& y,V3 base,float yaw,float l,bool leftCorner,bool rightCorner,bool access=false){
    Affine f=translate(base)*rotY(yaw);
    constexpr float w=2.38f;
    auto interval=[&](int k){
        return std::pair<float,float>{leftCorner && (k&1)?w:0,l-(rightCorner && (k&1)?w:0)};
    };
    y.fill(rampart,f,{.3f,-.8f,-w+.49f},{l-.3f,1.02f,-.66f});
    for(int i=0;i<7;i++){
        auto [a,b]=interval(i);
        float y0=.998f-i*.476f;
        bool through=(i%3==1);
        y.row(rampart,f,Masonry,a,b,y0,through?-.5f*w:-.392f,through?w:.81f,.476f,0,1.45f);
        if(!through)y.row(rampart,f,Masonry,a,b,y0,-w+.312f,.64f,.476f);
    }
    auto [a,b]=interval(7);
    y.row(rampart,f,Coping,a,b,1.161f,-w*.5f,w+.042f,.163f,0,1.16f);
    // Rubbed breastwork and spaced high merlons. A header closes
    // the unbonded reveal at either end of a gate or set-back.
    float lo=leftCorner?.61f:0,hi=rightCorner?l-.61f:l;
    coping(y,rampart,f,lo,hi,-.307f,1.161f,.61f);
    int n=std::max(1,int((hi-lo)/2.21f+.5f));
    float q=(hi-lo)/n;
    for(int i=0;i<n;i++){
        float c=lo+(i+y.g.range(.433f,.568f))*q;
        float d=std::min(q*.7f,y.g.range(1.144f,1.508f));
        float h=y.g.range(.354f,.451f);
        if(y.g.chance(.283f)){
            float joint=y.g.range(-.22f,.22f);
            for(int s:{1,-1}){
                float w=.5f*d+s*joint;
                y.cut(Masonry,rampart,f,{c+s*(d-w)*.5f,2.101f+h,-.307f},
                    {w-.006f,h,.59f},pale(y.g.range(.67f,.9f)));
            }
        }else y.cut(Masonry,rampart,f,{c,2.101f+h,-.307f},{d,h,.592f},pale(y.g.range(.73f,.97f)));
        y.cut(Coping,rampart,f,{c,2.235f+h,-.307f},{d+.069f,.134f,.656f},pale(y.g.range(.8f,.99f)));
    }
    for(int i=0;i<2;i++){
        bool corner=i?rightCorner:leftCorner;
        float x=i?l-.305f:.305f;
        if(corner && !i)continue;
        if(corner){
            pier(y,rampart,point(f,{x,1.161f,-.307f}),.74f);
        }else {
            Affine end=f*translate({x,0,-.61f})*rotY(.5f*PI);
            coping(y,rampart,end,0,w-.61f,0,1.161f,.61f);
            y.wall(rampart,end,0,w-.61f,0,.998f,-.37f,.61f);
        }
    }
    if(access){
        // The last step lands flush with the rear edge of the walk.
        float x=l*.42f;
        for(int i=0;i<7;i++){
            float h=1.161f*(i+1)/7;
            y.row(rampart,f,Step,x-1.15f,x+1.15f,h,-w-(6.5f-i)*.324f,.32f,h+.029f);
        }
        for(int s:{-1,1}){
            Affine side=f*translate({x+s*1.317f,0,-w-7*.324f})*rotY(-PI*.5f);
            for(int i=0;i<7;i++){
                float h=1.161f*(i+1)/7;
                y.cut(Masonry,rampart,side,{(i+.5f)*.324f,h,0},{.322f,h+.031f,.328f},pale(y.g.range(.75f,.98f)));
            }
            y.row(rampart,side,Coping,0,2.268f,.231f,0,.43f,.241f,1.161f/2.268f);
        }
    }
}
void precinct(Yard& y){
    y.w.occupy(22,-126,140,-48);
    pavement(y,court,22,140,-126,summitRecess,84);
    pavement(y,court,22,55,summitRecess,-48,84);
    pavement(y,court,104,140,summitRecess,-48,84);
    curtain(y,{140,84,-126},PI,118,true,true,true);
    curtain(y,{22,84,-126},-PI*.5f,78,true,true,true);
    curtain(y,{140,84,-48},PI*.5f,78,true,true,true);
    curtain(y,{22,84,-48},0,20.45f,true,false);
    curtain(y,{104,84,-48},0,36,false,true,true);
    auto inset=[&](V3 p,float yaw,float length){
        Affine f=translate(p)*rotY(yaw);
        // A continuous lime-and-grit bed closes daylight through the
        // staggered joints. The coping projects past it on both sides.
        y.fill(rampart,f,{.036f,-1,-.804f},{length-.036f,.95f,-.122f},LIMESTONE);
        y.wall(rampart,f,0,length,-.564f,.062f,-10,1.136f);
        y.row(rampart,f,Masonry,0,length,.49f,-.475f,.95f,.428f);
        y.row(rampart,f,Masonry,0,length,.81f,-.455f,.91f,.32f);
        y.row(rampart,f,Coping,0,length,1,-.455f,1.016f,.19f);
    };
    inset({55,84,-48},PI*.5f,-48-summitRecess);
    inset({53.97f,84,summitRecess},0,51.06f);
    inset({104,84,summitRecess},-PI*.5f,-48-summitRecess);
    // Soil sealed behind a low perimeter, set above the flags.
    for(V3 c:{V3{115,84,-57},V3{133,84,-63.6f},
            V3{134,84,-102},V3{128,84,-119},V3{108,84,-117},
            V3{81,84,-118},V3{44,84,-118},V3{29,84,-105},
            V3{30,84,-69},V3{27,84,-54},V3{36,84,-54}}){
        Affine frame=translate(c);
        for(int i=0;i<4;i++){
            Affine f=frame*rotY(.5f*PI*i);
            y.row(court,f,Coping,-1.28f,1.02f,.192f,1.15f,.26f,.236f,0,.83f);
        }
        y.fill(court,frame,{-1.04f,-.088f,-1.04f},{1.04f,.119f,1.04f},SOIL);
        y.w.anchors.push_back({"tree",c+.119f*Y,0});
        for(int i=0;i<14;i++){
            float r=y.g.range(.5f,1.36f);
            V3 root{y.g.range(-1,1),.119f,y.g.range(-1,1)};
            y.repeat(y.herbs[y.g.index(4)],court,frame*translate(root)*rotY(y.g.range(-PI,PI))*scale(r));
        }
    }
    for(auto p:{V3{57,84,-73},V3{58.1f,84,-72.4f},V3{71,84,-76.1f},V3{73.1f,84,-76.4f},
            V3{90,84,-76},V3{107.1f,84,-81.1f},V3{105.9f,84,-81.6f},
            V3{101,84,-89.5f},V3{102.3f,84,-89.78f},V3{42,84,-70},V3{44.2f,84,-75}})
        y.w.anchors.push_back({"person",p,p.x>100?-1.24f:PI-.34f});
}

void Yard::lamp(const char* name,Affine f,float h){
    Mesh stand;
    ashlar(stand,{0,.083f,0},{.68f,.166f,.68f},LIMESTONE,g.next(),.018f);
    lathe(stand,{},{{.155f,.29f},{.17f,.3f},{.218f,.297f},{.25f,.27f},{.26f,.223f},
        {.29f,.209f},{.324f,.207f},{h-.229f,.176f},{h-.214f,.191f},{h-.201f,.203f},
        {h-.181f,.203f},{h-.164f,.185f},{h-.153f,.202f},{h-.106f,.285f},{h-.07f,.29f}},MARBLE);
    ashlar(stand,{0,h-.041f,0},{.584f,.082f,.584f},MARBLE,g.next(),.008f);
    put(name,std::move(stand),f);
    w.anchors.push_back({"lamp",point(f,Y*h),0});
}

// Drums have shallow interlocking beds. A recessed taper on each
// channel keeps the bright arris sharp at grazing angles.
Mesh doric(){
    Mesh m;
    constexpr int ribs=18,n=6;
    auto fluted=[](float y,float r,int i,int j){
        float u=j/float(n),a=(i+u)*TAU/ribs;
        float loss=.054f*(4*u*(1-u));
        V3 e{cosf(a),0,sinf(a)},v{-sinf(a),0,cosf(a)};
        return std::pair{e*(r*(1-loss))+Y*y,normalize(e+v*((.216f-.432f*u)*ribs/TAU)+.018f*Y)};
    };
    auto radius=[](float h){return .497f-.088f*h/5.04f+.026f*sinf(h*PI/5.04f);};
    for(int d=0;d<6;d++){
        float a=.84f*d,b=a+.84f;
        float ys[]={a,a+.008f,mix(a,b,.54f),b-.007f,b};
        float cut[]={.009f,0,0,0,.008f};
        for(int i=0;i<ribs;i++)for(int j=0;j<n;j++){
            auto facet=[&](int k,int q){return fluted(ys[k],radius(ys[k])-cut[k],i,j+q);};
            for(int k=0;k<4;k++){
                auto [p,u]=facet(k,0); auto [q,v]=facet(k+1,0);
                auto [r,o]=facet(k+1,1); auto [s,t]=facet(k,1);
                auto c=pale(.988f-.024f*((i%3)+d%3));
                if(k==0 || k==3)m.quad(p,q,r,s,MARBLE,0xcebfb0);
                else {
                    m.smooth(p,q,r,u,v,o,MARBLE,c);
                    m.smooth(p,r,s,u,o,t,MARBLE,c);
                }
            }
            m.tri(Y*a,facet(0,0).first,facet(0,1).first,MARBLE);
            m.tri(Y*b,facet(4,1).first,facet(4,0).first,MARBLE);
        }
    }
    lathe(m,{},{{5.033f,.375f},{5.045f,.417f},{5.058f,.416f},{5.072f,.397f},{5.107f,.397f},
        {5.11f,.424f},{5.129f,.434f},{5.136f,.42f},{5.148f,.441f},{5.165f,.441f},{5.17f,.433f},
        {5.183f,.455f},{5.197f,.455f},{5.205f,.441f},{5.245f,.499f},{5.304f,.56f},{5.356f,.597f},
        {5.397f,.607f},{5.42f,.592f},{5.43f,.569f}},MARBLE,72);
    ashlar(m,{0,5.53f,0},{1.238f,.214f,1.238f},MARBLE,927,.011f);
    block(m,{0,5.643f,0},{1.239f,.025f,1.239f},MARBLE,.004f);
    return m;
}

Mesh ornament(){
    Mesh m;
    for(int i=0;i<3;i++){
        float x=(i-1)*.136f;
        block(m,{x,.238f,.004f},{.091f,.482f,.068f},BLUE_PAINT,.008f,0xdecce4);
        for(int s:{-1,1})beam(m,{x+s*.045f,.012f,.014f},{x+s*.045f,.46f,.014f},
            .024f,.02f,BLUE_PAINT,.002f,0x94b8e2);
    }
    block(m,{0,.483f,.009f},{.424f,.057f,.088f},BLUE_PAINT,.007f);
    block(m,{0,-.071f,.008f},{.452f,.044f,.072f},RED_PAINT,.004f);
    for(int i=0;i<6;i++){
        V3 a{(i-2.5f)*.071f,-.092f,.018f};
        post(m,a-Y*.056f,a,.023f,.019f,MARBLE,10,.002f);
    }
    return m;
}

// A four-column front. The longer lintels are directly above the
// passages. Continue the architrave round the side on close bearings.
void Yard::cover(const char* name,Affine f,float a,float d,float inner,float h,bool shrine,bool closed){
    float k=h/5.6555f,th=.84f*k;
    for(int side:{1,-1}){
        if(!shrine || side>0)for(float x:{-a,-inner,inner,a}){
            if(shrine && !closed && fabsf(x)==a)continue;
            repeat(shaft,name,f*translate({x,0,side*d})*scale(k),pale(g.range(.79f,.96f),.976f));
        }
        if(!shrine && name==porch)
            repeat(shaft,name,f*translate({side*a,0,0})*scale(k),pale(.863f,.964f));
    }
    // Gable and flank members meet over the corner blocks.
    for(int i=0;i<4;i++){
        float width=i%2?d:a,depth=i%2?a:d;
        Affine frame=f*rotY(PI*.5f*i)*translate({0,h,depth});
        Mesh beams;
        float limit=width+(i%2?-1:1)*th*.5f;
        std::vector<float> joint{-limit};
        if(i%2==0)joint.insert(joint.end(),{-inner,inner});
        else joint.push_back(0);
        joint.push_back(limit);
        for(size_t j=1;j<joint.size();j++){
            float l=joint[j-1],r=joint[j];
            ashlar(beams,{.5f*(l+r),.22f*k,0},{r-l,.441f*k,th},MARBLE,g.next(),.012f*k,
                    pale(g.range(.84f,.96f),.974f));
        }
        block(beams,{0,.466f*k,0},{2*limit,.052f*k,th+.068f*k},MARBLE,.005f*k);
        int bays=std::max(2,int(std::round(2*width/(1.61f*k))));
        if(!(i%2))bays=6;
        for(int j=0;j<bays;j++){
            float l=mix(-width,width,float(j)/bays),r=mix(-width,width,float(j+1)/bays);
            if(!j)l=-limit;
            if(j==bays-1)r=limit;
            ashlar(beams,{.5f*(l+r),.739f*k,0},{r-l,.5f*k,th*.98f},MARBLE,g.next(),.01f*k,
                pale(g.range(.71f,.87f),.92f));
        }
        for(int j=0;j<=bays;j++){
            float x=mix(-width-.152f*k,width+.152f*k,float(j)/bays);
            repeat(motif,name,frame*translate({x,.49f*k,.499f*th})*scale(k));
        }
        float end=width+(i%2?-1:1)*(.5f*th+.119f*k);
        block(beams,{0,1.02f*k,0},{2*limit,.064f*k,th+.097f*k},MARBLE,.009f*k);
        block(beams,{0,1.095f*k,0},{2*end,.09f*k,th+.238f*k},MARBLE,.01f*k);
        block(beams,{0,1.151f*k,.5f*th},{2*end,.024f*k,.197f*k},RED_PAINT,.003f*k);
        block(beams,{0,1.185f*k,0},{2*end,.055f*k,th+.276f*k},MARBLE,.006f*k);
        put(name,std::move(beams),frame);
    }
    float base=h+1.212f*k;
    float width=2*a+th,length=2*d+th;
    arch::Roof roof{length,width,shrine?.29f:.246f,.44f*k,false,shrine?OCHRE:RED_PAINT};
    roof.seed=g.next();
    roof.tile=name==porch?0xffebd1:0xfff3dc;
    kit.roof(f*translate(Y*base)*rotY(PI*.5f),name,roof);
    Mesh tympanum;
    float span=.5f*width;
    for(int side:{-1,1}){
        V3 apex{0,.136f+span*roof.pitch,.066f};
        V3 edge{side*span,.136f,.066f};
        beam(tympanum,apex,edge,.185f,.105f,MARBLE,.009f);
        beam(tympanum,apex-.061f*Y,edge-.061f*Y,.14f,.021f,BLUE_PAINT,.002f);
    }
    // Pressed rosette fixed through its central boss at the gable.
    float r=.138f*span*roof.pitch;
    V3 c{0,.146f+.39f*span*roof.pitch,0};
    post(tympanum,c-.044f*Z,c+.048f*Z,1.81f*r,1.74f*r,BLUE_PAINT,44,.004f);
    for(int i=0;i<12;i++){
        float theta=i*PI/6;
        Mesh petal;
        ellipsoid(petal,{0,.98f*r,.053f},{.206f*r,.642f*r,.037f},MARBLE,12,7,0xeecd8b);
        append(tympanum,petal,translate(c)*rotZ(theta));
    }
    ellipsoid(tympanum,c+.05f*Z,{.46f*r,.46f*r,.058f},GOLD,18,9,0x9c845a);
    auto id=w.s.addMesh(name,std::move(tympanum));
    for(int s:{-1,1})repeat(id,name,f*translate({0,base,s*.5f*length})*scale({1,1,float(s)}));
}

// Bronze strips let into the meeting stiles continue round the ends of
// two ledged leaves. The socket in the threshold and the top gudgeon
// share the actual rotation line, behind the thick jamb.
void doors(Yard& y,Affine f){
    constexpr float h=5.152f,w=1.776f;
    Mesh m;
    for(int j=0;j<9;j++){
        float x=w*(j+.5f)/9-.058f;
        ashlar(m,{x,h*.5f,0},{w/9-.001f,h,.113f},WOOD,y.g.next(),.004f,
            pale(y.g.range(.69f,.94f),y.g.range(.85f,1)));
    }
    for(float x:{.025f,w-.151f}){
        ashlar(m,{x,h*.5f,.067f},{.168f,h,.059f},WOOD,y.g.next(),.008f,0xcdab84);
        block(m,{x,h*.5f,.104f},{.104f,h-.029f,.018f},BRONZE,.003f);
    }
    for(float b:{.187f,1.618f,3.454f,h-.194f}){
        Mesh batten;
        ashlar(batten,{},{.174f,w-.092f,.079f},WOOD,y.g.next(),.007f,0xd4ba96);
        for(float z:{-.087f,.079f})append(m,batten,translate({.5f*w-.058f,b,z})*rotZ(PI*.5f));
        block(m,{w*.5f-.058f,b,.122f},{w-.023f,.088f,.012f},BRONZE,.003f,0xc9c7b0);
        for(int i=0;i<9;i++){
            V3 p{w*(i+.5f)/9-.058f,b,0};
            post(m,p-.159f*Z,p+.134f*Z,.012f,.016f,BRONZE,10,.002f);
            ellipsoid(m,p+.133f*Z,{.031f,.031f,.018f},BRONZE,12,6);
            ellipsoid(m,p-.155f*Z,{.021f,.021f,.011f},BRONZE,12,6);
        }
    }
    // Braced back. Tenons retained by the peened strap pins.
    for(int i=0;i<3;i++){
        float a=i==0?.187f:i==1?1.618f:3.454f,b=i==0?1.618f:i==1?3.454f:h-.194f;
        beam(m,{.07f,a+.063f,-.096f},{w-.19f,b-.063f,-.096f},.117f,.077f,WOOD,.007f,0xcdb8a8,Z);
    }
    for(float sign:{-1,1}){
        float lo=sign<0?0:h;
        post(m,{0,lo,0},{0,lo+sign*.142f,0},.053f,.044f,BRONZE,20,.003f);
        lathe(m,{0,lo,0},{{-.021f,.071f},{-.01f,.094f},{.01f,.094f},{.023f,.073f}},BRONZE,24);
        for(float z:{-.066f,.066f}){
            block(m,{.176f,lo-sign*.048f,z},{.452f,.082f,.021f},BRONZE,.004f);
            for(int j=0;j<3;j++)ellipsoid(m,{.094f+j*.118f,lo-sign*.048f,z*1.145f},
                {.017f,.017f,.009f},BRONZE,10,5);
        }
    }
    V3 lock{w-.344f,1.285f,.063f};
    post(m,lock-Z*.02f,lock+Z*.014f,.156f,.148f,BRONZE,32,.005f);
    for(int i=0;i<12;i++){
        auto p=lock+V3{.124f*cosf(i*PI/6),.124f*sinf(i*PI/6),.017f};
        ellipsoid(m,p,{.012f,.012f,.009f},BRONZE,10,4,0xffe4c9);
    }
    tube(m,{{lock+Y*.032f,.014f},{lock+Y*.025f+Z*.068f,.014f},{lock+Z*.078f,.014f},
        {lock-Y*.026f+Z*.069f,.014f},{lock-Y*.034f,.014f}},BRONZE);
    std::vector<Knot> ring;
    for(int j=0;j<28;j++){
        float a=j*TAU/28;
        ring.push_back({lock+V3{.112f*sinf(a),.112f*cosf(a)-.119f,.048f-.015f*cosf(a)},.013f});
    }
    ring.push_back(ring.front());
    tube(m,ring,BRONZE,10);
    block(m,{w-.226f,1.9f,-.07f},{.277f,.291f,.03f},BRONZE,.007f);
    tube(m,{{{w-.226f,2.006f,-.062f},.022f},{{w-.226f,2.006f,-.248f},.022f},
        {{w-.226f,1.79f,-.248f},.022f},{{w-.226f,1.79f,-.062f},.022f}},BRONZE);
    MeshId panel=y.w.s.addMesh(leaves,std::move(m));
    for(int side:{1,-1}){
        V3 axis{side*1.73f,.047f,-.767f};
        y.repeat(panel,leaves,f*translate(axis)*rotY(-side*PI*.5f)*scale({-float(side),1,1}));
        Mesh seat;
        for(float v:{.012f,5.236f}){
            lathe(seat,{0,v,0},{{-.027f,.138f},{.005f,.138f},{.016f,.114f},
                   {.018f,.079f},{.012f,.058f},{-.03f,.057f}},BRONZE,32);
        }
        y.put(leaves,std::move(seat),f*translate({axis.x,0,axis.z}));
    }
}

void propylaia(Yard& y){
    Affine f=translate({48,84,-48});
    y.cover(gate,f*translate({0,0,-.69f}),5.08f,2.92f,1.94f,5.6555f);
    for(float s:{-1,1}){
        Affine side=f*scale({s,1,1});
        // The paired jambs are monoliths under a deep, projecting head.
        y.wall(gate,side,2.37f,5.56f,-.402f,5.655f,-.482f,.802f);
        Mesh jamb;
        ashlar(jamb,{2.099f,2.615f,-.42f},{.562f,5.23f,.936f},MARBLE,y.g.next(),.023f,0xeee2d9);
        block(jamb,{1.872f,2.61f,.092f},{.178f,5.22f,.116f},MARBLE,.011f);
        block(jamb,{2.121f,2.61f,.075f},{.337f,5.22f,.082f},MARBLE,.01f,0xdfc9b6);
        ashlar(jamb,{2.098f,.174f,-.135f},{.671f,.348f,.645f},MARBLE,y.g.next(),.015f);
        y.put(gate,std::move(jamb),side);
        y.lamp(gate,side*translate({3.085f,0,1.05f}),1.302f);
    }
    Mesh lintel;
    ashlar(lintel,{0,5.438f,-.453f},{5.121f,.435f,1.103f},MARBLE,271,.016f);
    block(lintel,{0,5.554f,.128f},{5.337f,.201f,.105f},MARBLE,.013f);
    block(lintel,{0,5.42f,.099f},{5.215f,.057f,.066f},RED_PAINT,.007f);
    // Bronze jamb stops. They sit in front of the swinging heel.
    for(float s:{-1,1})block(lintel,{s*1.787f,2.614f,-.498f},{.11f,5.182f,.165f},BRONZE,.01f);
    y.put(gate,std::move(lintel),f);
    doors(y,f);
}

// Dedications in the small shrines. A hammered cauldron held below
// its lip in a three-legged stand, and a fluted krater with two
// separate raised handles. Both mouths have a continuous inside wall.
void Yard::offering(const char* name,Affine f){
    Mesh m;
    bool legs=name==tripod;
    float plinth=legs?.378f:.709f;
    ashlar(m,{0,.08f,0},{1.72f,.16f,1.522f},LIMESTONE,g.next(),.016f);
    ashlar(m,{0,(plinth+.052f)*.5f,0},{1.39f,plinth-.266f,1.23f},MARBLE,g.next(),.012f);
    ashlar(m,{0,plinth-.054f,0},{1.493f,.108f,1.339f},MARBLE,g.next(),.009f);
    put(name,std::move(m),f);
    auto at=f*translate(Y*plinth);
    Mesh v;
    if(legs){
        lathe(v,{},{{.655f,.142f},{.678f,.23f},{.724f,.312f},{.811f,.398f},{.917f,.468f},
            {1.005f,.502f},{1.085f,.51f},{1.162f,.502f},{1.221f,.477f},{1.242f,.489f},
            {1.266f,.519f},{1.29f,.529f},{1.306f,.526f},{1.311f,.508f},{1.287f,.49f},
            {1.239f,.46f},{1.213f,.457f},{1.086f,.488f},{1.012f,.48f},{.928f,.448f},
            {.83f,.377f},{.759f,.307f},{.705f,.224f},{.683f,.121f}},BRONZE,72);
        lathe(v,{},{{1.081f,.508f},{1.09f,.525f},{1.105f,.533f},{1.134f,.533f},
            {1.153f,.523f},{1.162f,.493f},{1.081f,.502f}},BRONZE,72,0xbfa889);
        for(int j=0;j<3;j++){
            Mesh leg;
            lathe(leg,{0,0,.566f},{{0,.077f},{.009f,.08f},{.018f,.071f},{.023f,.045f},
                {.107f,.037f},{.119f,.044f},{.141f,.044f},{.149f,.031f}},BRONZE);
            tube(leg,{{{0,.12f,.566f},.03f},{{0,.45f,.564f},.026f},{{0,.82f,.545f},.035f},
                {{0,1.109f,.545f},.045f},{{0,1.24f,.542f},.027f}},BRONZE,12);
            for(int i:{1,-1})tube(leg,{{{0,.52f,.556f},.019f},{{i*.079f,.88f,.501f},.021f},
                {{i*.141f,1.11f,.507f},.028f}},BRONZE,10);
            for(float x:{-.146f,0.f,.146f}){
                float z=x==0?.55f:.513f;
                V3 p{x,1.115f,z};
                post(leg,p-Z*.041f,p+Z*.048f,.014f,.019f,BRONZE,12,.002f);
                ellipsoid(leg,p+Z*.049f,{.027f,.027f,.018f},BRONZE,14,6);
            }
            std::vector<Knot> grip;
            for(int i=0;i<33;i++){
                float a=TAU*i/33;
                grip.push_back({{.168f*sinf(a),1.396f+.168f*cosf(a),.541f},.015f});
            }
            grip.push_back(grip.front());
            tube(leg,grip,BRONZE,10);
            append(v,leg,rotY(.32f+j*TAU/3));
        }
    }else {
        lathe(v,{},{{0,.287f},{.018f,.301f},{.032f,.297f},{.042f,.256f},{.061f,.224f},
            {.099f,.178f},{.122f,.137f},{.201f,.131f},{.219f,.178f},{.231f,.178f},{.24f,.159f},
            {.272f,.228f},{.322f,.31f},{.446f,.405f},{.57f,.461f},{.711f,.498f},{.856f,.523f},
            {.894f,.518f},{.936f,.464f},{.976f,.432f},{1.06f,.416f},{1.125f,.432f},{1.177f,.483f},
            {1.192f,.527f},{1.218f,.543f},{1.236f,.54f},{1.24f,.514f},{1.157f,.424f},
            {1.069f,.399f},{.971f,.409f},{.845f,.498f},{.72f,.477f},{.583f,.438f},
            {.467f,.39f},{.356f,.298f},{.296f,.206f}},BRONZE,80,0xcfbe9e);
        for(int i=0;i<44;i++){
            Mesh rib;
            tube(rib,{{{0,.27f,.221f},.008f},{{0,.323f,.31f},.015f},{{0,.445f,.404f},.018f},
                {{0,.57f,.46f},.019f},{{0,.714f,.498f},.019f},{{0,.836f,.525f},.013f},
                {{0,.87f,.52f},.002f}},BRONZE,8);
            append(v,rib,rotY(i*TAU/44));
        }
        for(int side:{-1,1}){
            Mesh loop;
            for(int i:{-1,1}){
                float z=.082f*i;
                tube(loop,{{{.487f,.711f,z},.033f},{{.582f,.741f,z},.039f},
                    {{.647f,.798f,z},.031f},{{.679f,.893f,z},.029f},{{.68f,.972f,z},.027f},
                    {{.641f,1.053f,z},.029f},{{.577f,1.097f,z},.026f},
                    {{.488f,1.117f,z},.024f},{{.414f,1.11f,z},.042f}},BRONZE,14);
                ellipsoid(loop,{.48f,.718f,z},{.043f,.081f,.054f},BRONZE,18,9);
                // Hammered strap ends follow the curve of the shoulder
                // and neck. Peen two exposed pins through each leaf.
                for(int q:{0,1}){
                    float x=q?.418f:.485f,h=q?1.11f:.719f;
                    float r=q?.049f:.059f;
                    V3 p{x,h,z};
                    ellipsoid(loop,p,{.03f,r*1.67f,r},BRONZE,18,10,0xc59a5b);
                    for(int s:{-1,1}){
                        V3 rivet=p+Y*(s*1.023f*r);
                        post(loop,rivet-X*.024f,rivet+X*.031f,.008f,.010f,BRONZE,10,.001f);
                        ellipsoid(loop,rivet+X*.031f,{.009f,.014f,.014f},BRONZE,12,6,0xffdfad);
                    }
                }
            }
            for(float h:{.82f,.954f,1.02f}){
                float x=h==.954f?.68f:.66f;
                post(loop,{x,h,-.095f},{x,h,.095f},.023f,.023f,BRONZE,12,.004f);
            }
            append(v,loop,rotY(side<0?PI:0));
        }
    }
    put(name,std::move(v),at);
}

void shrine(Yard& y,bool west){
    const char* name=west?"acropolis.west":"acropolis.north";
    Affine f=west?translate({33,84,-78})*rotY(.5f*PI):translate({96,84,-116});
    float a=west?2.85f:2.483f,d=west?3.672f:2.526f,h=west?3.93f:3.251f;
    float wall=.84f*h/5.6555f;
    float width=a+.5f*wall,depth=d+.5f*wall;
    for(int i=0;i<3;i++){
        float w=width+.913f-.337f*i,z=depth+.913f-.337f*i;
        int n=std::max(2,int(2*z/.756f));
        float q=2*z/n;
        for(int j=0;j<n;j++)y.row(name,f,Step,-w,w,.173f*(i+1),-z+(j+.5f)*q,q,.188f,0,1.58f);
    }
    f=f*translate({0,.519f,0});
    y.cover(name,f,a,d,west?1.011f:.896f,h,true,west);
    float front=west?1.298f:depth;
    for(int s:{1,-1}){
        auto side=f*translate({s*a,0,front})*rotY(.5f*PI);
        y.wall(name,side,0,front+depth,0,h,-.04f,wall);
        y.fill(name,side,{.036f,-.01f,-.166f},{front+depth-.052f,h-.034f,.166f},LIMESTONE);
        Mesh mould;
        block(mould,{.5f*(front+depth),.231f,0},{front+depth,.462f,wall+.091f},MARBLE,.018f,0xd0b6a0);
        block(mould,{.5f*(front+depth),.505f,0},{front+depth,.086f,wall+.125f},MARBLE,.008f);
        block(mould,{.5f*(front+depth),h-.183f,0},{front+depth,.24f,wall+.062f},
              west?RED_PAINT:BLUE_PAINT,.011f,0xb5968a);
        block(mould,{.5f*(front+depth),h-.031f,0},{front+depth,.063f,wall+.16f},MARBLE,.008f);
        for(int i=0;i<7;i++){
            float l=(front+depth)*(i+.5f)/7;
            for(int sign:{1,-1})ellipsoid(mould,{l,h-.183f,sign*(wall*.5f+.029f)},
                {.073f,.073f,.021f},MARBLE,12,7,0xe1be76);
        }
        y.put(name,std::move(mould),side);
        if(west){
            Affine sideWall=f*scale({float(s),1,1});
            y.wall(name,sideWall,1.268f,a-wall*.5f,front-.22f,3.091f,-.09f,.44f);
            y.fill(name,sideWall,{1.284f,0,front-.34f},{a,3.19f,front-.09f},LIMESTONE);
        }
    }
    y.wall(name,f,-a+wall*.5f,a-wall*.5f,-d,h,-.17f,wall);
    y.fill(name,f,{-a,0,-d-.14f},{a,h-.021f,-d+.14f},LIMESTONE);
    if(west){
        y.wall(name,f,-a+wall*.5f,a-wall*.5f,front-.22f,h,3.132f,.44f);
        y.fill(name,f,{-a,3.097f,front-.341f},{a,h-.038f,front-.092f},LIMESTONE);
        y.kit.door(f*translate({0,0,front}),name,{2.536f,3.096f,.44f,PI*.5f,PI*.5f,false,391});
    }
    float back=west?-2.063f:-1.122f;
    y.offering(west?tripod:jar,f*translate(Z*back));
    for(int s:{-1,1})y.lamp(name,f*translate({s*1.44f,0,back+.03f}),.972f);
    y.ware.place(props::Item::Bowl,f*translate({-.437f,0,back+1.015f}),name,43);
    y.ware.place(props::Item::Jug,f*translate({.436f,0,back+1.06f})*rotY(-.79f),name,24);
    y.w.anchors.push_back({"person",point(f,{.36f,-.519f,depth+1.78f}),west?-PI*.5f:PI});
}

// Split olive billets expose a broad cleft and a rounded bark side.
// The core carries separate, lifting scales. Narrow gaps between the
// scales show the darker checks and a few last hot seams.
Mesh billet(Rng& g,float l,float r){
    Mesh m;
    constexpr int n=22,t=23;
    V3 ring[t+1][n];
    float phase=g.range(-PI,PI);
    auto shape=[&](float u,float a,float radius){
        float height=cosf(a),side=sinf(a);
        float section=.91f+.044f*sinf(5*a+phase)+.033f*sinf(8*u+7*a);
        float y=std::max(-.32f+.036f*sinf(9*a),height);
        if(height<-.32f)y-=.062f*(1-side*side);
        return V3{u*l,r*(.074f*sinf(4*u)+radius*y*section),
            r*(.083f*sinf(5*u+phase)+radius*side*section)};
    };
    for(int j=0;j<=t;j++)for(int i=0;i<n;i++){
        float a=TAU*i/n;
        float u=(j+g.range(j==0?-.47f:-.16f,j==t?.83f:.16f))/t;
        ring[j][i]=shape(u,a,g.range(.91f,.99f));
    }
    for(int i=0;i<n;i++){
        int k=(i+1)%n;
        for(int j=0;j<t;j++){
            Tint ember=j<4 && g.chance(.18f)?0xad2403:0x211618;
            m.quad(ring[j][i],ring[j][k],ring[j+1][k],ring[j+1][i],CRAG,ember);
        }
        for(int j:{0,t}){
        V3 p{l*j/t,0,0},a=ring[j][i],b=ring[j][k];
            if(!j)std::swap(a,b);
            for(int band=0;band<6;band++){
                float lo=band/6.f,hi=(band+1)/6.f;
                Tint ash=j?tint(V3(.694f,.493f,.317f)*g.range(.44f,.95f)):
                        pale(.106f+.048f*sinf(2*band+phase+i*.41f));
                auto grain=[&](V3 edge,float v){
                    V3 q=mix(p,edge,v);
                    float tick=.092f*sinf(155*q.y+phase)+.096f*sinf(347*q.z+phase);
                    q.x+=r*(j?1:-1)*tick*sinf(v*PI);
                    return q;
                };
                if(!band)m.tri(p,grain(a,hi),grain(b,hi),CRAG,ash);
                else m.quad(grain(a,lo),grain(a,hi),grain(b,hi),grain(b,lo),CRAG,ash);
            }
        }
    }
    // Curl and break the outer scales across checks of different
    // widths. The more friable flakes carry a powdery grey deposit.
    Rng scales(uint32_t((phase+4)*104850));
    for(int i=0;i<54;i++){
        bool burnt=scales.chance(.61f);
        float a=scales.range(-1.64f,1.64f),rho=scales.range(.26f,.87f);
        float l0=burnt?0:1,s=burnt?-1:1;
        V3 p=shape(l0,a,rho);
        V3 e=p+s*X*scales.range(.002f,.013f)+Y*.0013f;
        float w=scales.range(.00092f,.0031f);
        Tint c=burnt?0x302629:0x9e673d;
        if(burnt && scales.chance(.15f))c=0xb2380b;
        tube(m,{{p-s*X*.021f,1.27f*w},{p,w},{e,.27f*w}},CRAG,5,c);
    }
    for(int i=-6;i<6;i++){
        float a=i*PI/12;
        float u=g.range(0,.035f);
        while(u<.971f){
            float v=std::min(1.f,u+g.range(.063f,.264f));
            float ar=a+g.range(.185f,.251f);
            float skew=g.range(-.014f,.013f);
            float radius=g.range(1.021f,1.104f);
            bool ashy=g.chance(.213f+.42f*sq(sinf(10*u+phase)));
            float grey=ashy?g.range(.123f,.461f):v>.793f?g.range(.056f,.117f):.046f;
            Tint edge=g.chance(.047f)?0x712205:0x211e21;
            Tint end=g.chance(.047f)?0x732005:0x211819;
            constexpr int width=4,span=6;
            V3 surface[span+1][width+1],core[span+1][width+1];
            for(int j=0;j<=span;j++)for(int k=0;k<=width;k++){
                float across=k/float(width),along=j/float(span);
                float t=mix(u,v,along)+skew*across+scales.range(-.006f,.006f);
                float angle=mix(a,ar,across)+.052f*sinf(21*t+phase)+scales.range(-.023f,.023f);
                float wear=scales.range(-.041f,.038f);
                if(!k || k==width || !j || j==span)wear-=scales.range(.028f,.103f);
                surface[j][k]=shape(t,angle,radius+wear);
                core[j][k]=shape(t,angle,.853f);
            }
            for(int j=0;j<span;j++)for(int k=0;k<width;k++){
                float cover=grey*scales.range(.64f,1.35f);
                if(ashy)cover*=.73f+.37f*sinf(2*j+phase)+.21f*k/float(width);
                Tint c=pale(cover,ashy?1.104f:.851f);
                m.quad(surface[j][k],surface[j][k+1],surface[j+1][k+1],surface[j+1][k],CRAG,c);
                m.quad(core[j][k],core[j+1][k],core[j+1][k+1],core[j][k+1],CRAG,0x0f0c0a);
                if(!j)m.quad(surface[j][k+1],surface[j][k],core[j][k],core[j][k+1],CRAG,end);
                if(j==span-1)m.quad(surface[j+1][k],surface[j+1][k+1],core[j+1][k+1],core[j+1][k],CRAG,end);
                if(!k)m.quad(surface[j][k],surface[j+1][k],core[j+1][k],core[j][k],CRAG,edge);
                if(k==width-1)m.quad(surface[j+1][k+1],surface[j][k+1],core[j][k+1],core[j+1][k+1],CRAG,edge);
            }
            u=v+g.range(.004f,.021f);
        }
    }
    return m;
}

// Blackening is deepest below the rim and on exposed corners. Old
// washes overlap under a windblown powder layer, leaving patches and
// irregular tails where rainwater ran down the front orthostate.
void burnt(Yard& y){
    Mesh m;
    Rng g(60881);
    Affine base=translate({110,84,-79});
    auto stain=[&](V3 p){
        float zeta=1.133f-p.y;
        float grain=g.range(-.047f,.044f);
        float x=p.x+.057f*sinf(7*p.y+4*p.z)+.025f*sinf(28*p.x+5*p.y);
        float wave=.12f*sinf(6*x+1.7f*p.z)+.06f*sinf(11*x-4*zeta)+.041f*sinf(23*x+8*zeta)
                  +.029f*sinf(49*x-17*zeta)+.016f*sinf(97*x+29*zeta);
        float fall=std::max(.037f,zeta+wave*.71f);
        float dark=.91f*expf(-sq(5.1f*fall)-sq(1.02f*x));
        dark+=.69f*expf(-sq((fall-.2f)*1.96f)-sq(1.51f*x+.26f));
        dark+=.25f*expf(-sq(2.6f*fall)-sq(5*x-2.5f));
        dark+=.24f*expf(-sq((zeta-.91f)*7.6f)-sq(1.8f*x+.261f));
        dark+=.14f*expf(-sq(p.y*7));
        dark*=1+.09f*sinf(21*x-9*zeta)+.08f*sinf(48*x+zeta*2)+.046f*sinf(133*p.x);
        // Old grease has penetrated even where the surface soot
        // has washed off. A few deep cracks run through the wash.
        float edge=fabsf(p.z)>.6f?x:p.z;
        float dust=.5f+.211f*sinf(19*edge+4*p.y)+.173f*sinf(38*p.z-28*p.x+31*p.y)
                    +.083f*sinf(91*edge-114*p.y)+grain;
        float soot=saturate(1.23f-.83f*dust);
        float d=std::min(fabsf(x+.427f),fabsf(x-.168f));
        dark+=.69f*expf(-sq(7.4f*d)-sq(2.27f*(fall-.49f)))*soot;
        dark+=.56f*expf(-sq(3.25f*(x+.17f))-sq(5.4f*(fall-.839f)))*soot;
        dark+=.34f*expf(-sq(15*(p.y-.122f))+wave)*dust;
        if(p.y>1.044f)dark+=.56f*soot;
        float factor=clamp(1-dark+grain-.17f*dust,.025f,.963f);
        return pale(factor,.753f+.238f*factor);
    };
    // Follow each edge with a band of independent losses. Outside
    // corners retain a narrow chisel draft beside coarser pitting.
    // Near the fire entire chips are missing through the top arris.
    auto course=[&](float bottom,float top,float w,float d,float bevel,float x=0,float z=0){
        int nx=std::max(9,int(w*98)),nz=std::max(9,int(d*98));
        int n=(nx+nz)*2,rows=6+int((top-bottom)*86);
        bool hot=top>1.01f;
        float salt=g.range(-3,3);
        auto perimeter=[&](int j,int k){
            int a=j%(nx+nz);
            int s=j<(nx+nz)?1:-1;
            float u=std::min(1.f,float(a)/nx),v=std::max(0.f,float(a-nx)/nz);
            float rx=s*(2*u-1),rz=s*(2*v-1);
            if(k>rows){
                float lip=std::min(.369f*std::min(w,d),.084f);
                return V3{x+rx*(w*.5f-lip),top,z+rz*(d*.5f-lip)};
            }
            float l=mix(bottom,top,float(k)/rows);
            float across=w*.5f*rx+x+d*.51f*rz+z;
            float fracture=.011f*sinf(27*across+12*l)+.006f*sinf(52*across-33*l);
            float burn=.386f+.28f*sinf(13*across+salt+16*l)+.17f*sinf(46*across+43*l)
                      +.154f*sinf(104*across-71*l)+.081f*sinf(236*across+124*l);
            float pit=sq(saturate(burn+fracture*5));
            float corner=sq(saturate((std::min(fabsf(rx),fabsf(rz))-.826f)*5.75f));
            float channel=saturate(1-81*fabsf(across+.104f+fracture+.24f*l));
            float low=sq(saturate(1-1.1f*(l-bottom)/bevel));
            float high=saturate(1-.51f*(top-l)/bevel);
            float depth=(hot?.052f:.028f)*pit+.016f*corner+.038f*channel;
            float cut=bevel*(low*.63f+high*high)+depth*(.066f+high*.68f+low*.51f);
            cut=std::min(cut,.308f*std::min(w,d));
            if(hot && top>1.1f){
                float drop=.025f*pit+.016f*channel;
                drop+=.048f*sq(saturate(1-9*fabsf(across-.38f+fracture)));
                drop+=.039f*saturate(1-14*fabsf(across+.02f+fracture));
                drop+=.047f*saturate(1-8*fabsf(across-1.26f+fracture));
                l-=std::min(.054f,drop)*sq(float(k)/rows);
            }
            return V3{x+rx*(w*.5f-cut),l,z+rz*(d*.5f-cut)};
        };
        auto tri=[&](V3 a,V3 b,V3 c){ m.tri(a,b,c,LIMESTONE,stain((a+b+c)/3)); };
        for(int i=0;i<n;i++){
            int j=(i+1)%n;
            V3 a=perimeter(i,0),b=perimeter(j,0);
            tri({x,bottom,z},a,b);
            for(int k=1;k<=rows+1;k++){
                V3 c=perimeter(i,k),d=perimeter(j,k);
                tri(a,c,d);tri(a,d,b);
                a=c;b=d;
            }
            m.tri({x,top,z},b,a,LIMESTONE,hot?0x443436:0xb6a392);
        }
    };
    for(int i=0;i<3;i++)course(-.019f,.166f,.777f,1.568f,.017f,(i-1)*.778f);
    course(.166f,.229f,2.248f,1.481f,.012f);
    course(.229f,.905f,2.171f,1.394f,.013f);
    course(.905f,.949f,2.233f,1.441f,.007f);
    course(.949f,1.075f,2.364f,1.574f,.021f);
    // Bed of wood ash confined by a low fire rim.
    for(int s:{-1,1}){
        course(1.067f,1.14f,2.317f,.122f,.011f,0,.709f*s);
        course(1.067f,1.142f,.122f,1.294f,.009f,s*1.104f);
    }
    // A shallow mound carries the burned ends near the centre of
    // the fire. Its height at the ember anchor is 85.190 m.
    auto ash=[&](float x,float z){
        float r=sq(x/.901f)+sq(z/.546f);
        float drift=.008f*sinf(22*x-7*z)+.005f*sinf(54*z+24*x)+.002f*sinf(75*x-52*z);
        return 1.072f+.118f*sq(saturate(1-.63f*r))+drift;
    };
    constexpr int nx=100,nz=74;
    auto top=[&](int i,int j){
        float x=i*2.08f/nx-1.04f,z=j*1.293f/nz-.6465f;
        return V3{x,ash(x,z),z};
    };
    for(int i=0;i<nx;i++)for(int j=0;j<nz;j++){
        V3 a=top(i,j),b=top(i,j+1),c=top(i+1,j+1),d=top(i+1,j);
        float ripple=sinf(19*a.x-8*a.z)+.45f*sinf(47*a.x+17*a.z);
        float shade=g.range(.132f,.339f)+.094f*sinf(11*a.x+7*a.z)+.372f*sq(saturate(ripple));
        m.quad(a,b,c,d,CRAG,pale(shade,1.033f));
        auto border=[&](V3 p,V3 q){
            m.quad(q,p,p-Y*.072f,q-Y*.072f,CRAG,0x514733);
        };
        if(!i)border(a,b);
        if(!j)border(d,a);
        if(i==nx-1)border(c,d);
        if(j==nz-1)border(b,c);
    }
    for(int i=0;i<901;i++){
        float a=g.range(-PI,PI),b=g.range(.137f,1);
        float x=.985f*b*cosf(a),z=.62f*b*sinf(a);
        float r=g.range(.005f,.04f);
        Tint c=g.chance(.472f)?pale(g.range(.334f,.972f),1.04f):0x171318;
        append(m,spall(g,CRAG,c),translate({x,ash(x,z)-.002f,z})
            *rotY(g.range(0,TAU))*scale({r,r*g.range(.108f,.33f),r*.51f}));
    }
    // One bundle collapsed across the back of the fire. A few short
    // splits rest on the two larger half-rounds. The burnt ends stop
    // either side of the live embers. Heights here are relative to
    // the raked ash, measured up to the split heart of each piece.
    struct Stick {V3 p,q;float radius,roll;};
    constexpr Stick fuel[]={
        {{-.182f,.027f,-.044f},{-.737f,.019f,.118f},.078f,.33f},
        {{-.236f,.029f,.096f},{-.698f,.018f,.237f},.063f,-.41f},
        {{-.088f,.016f,.203f},{-.473f,.011f,.293f},.045f,-.21f},
        {{-.258f,.061f,-.082f},{-.56f,.077f,.254f},.047f,-.86f},
        {{-.171f,.074f,.151f},{-.697f,.078f,.123f},.056f,.126f},
        {{-.433f,.108f,.057f},{-.793f,.023f,-.112f},.049f,-1.34f},
        {{-.145f,.05f,-.145f},{-.721f,.023f,-.269f},.052f,.77f},
        {{-.218f,.021f,-.222f},{-.272f,.02f,-.452f},.051f,1.8f},
        {{.294f,.019f,-.223f},{-.427f,.074f,-.304f},.078f,-.395f},
        {{.07f,.045f,-.192f},{.441f,.024f,-.422f},.067f,-.792f},
        {{.162f,.027f,-.068f},{.781f,.032f,.115f},.085f,.592f},
        {{.161f,.019f,.086f},{.69f,.026f,.251f},.061f,1.02f},
        {{.2f,.073f,-.137f},{.628f,.024f,-.239f},.05f,.13f},
        {{.319f,.08f,-.142f},{.378f,.068f,.212f},.05f,-.87f},
        {{.267f,.09f,.089f},{.698f,.06f,.248f},.041f,1.12f},
        {{.123f,.012f,.219f},{.373f,.019f,.395f},.037f,-.57f},
        {{.16f,.013f,.289f},{.056f,.012f,.492f},.029f,.367f}
    };
    for(auto [p,q,r,roll]:fuel){
        p.y+=ash(p.x,p.z);
        q.y+=ash(q.x,q.z);
        V3 u=normalize(q-p),v=normalize(cross(u,Y));
        Affine f{u,cross(v,u),v,p};
        append(m,billet(g,length(q-p),r),f*rotX(roll));
    }
    // Ash has settled behind the leaning outer edges of the pile.
    for(int i=0;i<611;i++){
        float x=g.range(-.833f,.849f),z=g.range(-.511f,.46f);
        if(sq(x/.49f)+sq(z/.233f)<1)continue;
        float r=g.range(.005f,.037f);
        float snow=.54f+.37f*sinf(24*x-6*z)+g.range(-.19f,.19f);
        Tint c=pale(snow,1.035f);
        append(m,spall(g,CRAG,c),translate({x,ash(x,z),z})*rotY(g.range(-1,1))*
                scale({r,r*g.range(.17f,.57f),.66f*r}));
    }
    for(int i=0;i<192;i++){
        float x=g.range(-.93f,.724f),z=.79f+sq(g.unit())*g.range(.17f,.54f);
        float r=g.range(.003f,.025f);
        Tint c=g.chance(.31f)?0x7b7371:0x211718;
        append(m,spall(g,CRAG,c),translate({x,.04f*r,z})*rotY(g.range(-PI,PI))*scale({r*1.24f,r*.28f,r*.49f}));
    }
    y.put(altar,std::move(m),base);
    y.w.anchors.push_back({"hearth",{110,85.18f,-79},0});
}

void inspect(World& w){
    struct View {V3 eye,target;float fov;};
    auto inspect=[&](std::string object,View face,View oblique,View join,View detail){
        const char* end[]={"face","oblique","join","detail"};
        int i=0;
        for(auto v:{face,oblique,join,detail})
            w.view("acropolis-"+object+"-"+end[i++],v.eye,v.target,v.fov);
    };
    inspect("approach",{{47,27,58},{46,17.6f,35},42},{{26,27,44},{46,17,35},38},
        {{30,16.6f,42.2f},{37,15,42},35},{{45.1f,15.94f,42.64f},{43.25f,15.62f,40.89f},37});
    inspect("stair",{{48,27,63},{48,29.4f,7},42},{{12,47,31},{48,30,7},46},
        {{40,28,18},{42.2f,25.9f,16.3f},48},{{47,29.25f,14.01f},{47.65f,28.21f,12.46f},32});
    inspect("turns",{{48,72,27},{48,63,-32},53},{{11,80,-1},{48,63,-30},52},
        {{54.7f,67.1f,-26},{54.2f,62.9f,-31.4f},47},{{39.9f,58.35f,-26.58f},{38.44f,57,-23.43f},40});
    inspect("porch",{{48,43.9f,2},{48,44.6f,-16},29},{{35,48,-6},{48,44,-16},32},
        {{40.2f,43.78f,-14.32f},{44,42,-14.1f},35},{{44.6f,46.32f,-11.86f},{43.9f,46.06f,-14.1f},38});
    inspect("court",{{118,100,-61},{82,84,-74},38},{{39,92,-65},{86,84,-70},22},
        {{115.7f,86.1f,-59.7f},{115,84,-57},46},{{107.6f,84.8f,-75},{106.5f,84,-76.2f},36});
    inspect("curtain",{{160,95,-12},{118,80,-49},26},{{10,119,-42},{67,83,-81},51},
        {{129,90,-62},{125,85,-49},22},{{129,86.89f,-50.9f},{128.22f,85.82f,-48.37f},34});
    inspect("gateway",{{48,86.49f,-27},{48,88.57f,-48},34},{{33,90,-32},{48,88,-48},37},
        {{48,86.7f,-57},{43.67f,85.05f,-51.5f},37},{{47,90.18f,-42.41f},{46.1f,89.95f,-45.64f},31});
    inspect("leaves",{{48,86.53f,-54.31f},{48,86.4f,-48.76f},57},{{48.8f,86.13f,-47.6f},{46.28f,86.29f,-49.65f},65},
        {{47.4f,84.56f,-49.42f},{46.3f,84.14f,-48.77f},30},{{47.21f,85.43f,-50.52f},{46.36f,85.29f,-50.18f},35});
    inspect("west",{{46,86.6f,-78},{33,87.2f,-78},49},{{43,91,-68},{33,86.4f,-78},41},
        {{38.7f,85.96f,-79.2f},{37.21f,84.33f,-79.69f},42},{{36.01f,86.12f,-77.47f},{34.34f,85.91f,-78.57f},66});
    inspect("north",{{96,86.6f,-105.12f},{96,86.87f,-116},46},{{89,89,-108.1f},{96,86.2f,-116},44},
        {{99.77f,86.5f,-111.98f},{98.4f,84.87f,-113.5f},46},{{94.4f,88.4f,-111.83f},{93.59f,88.13f,-113.48f},38});
    inspect("tripod",{{34.23f,85.71f,-78},{30.89f,85.49f,-78},44},{{32.6f,86.4f,-76.21f},{30.87f,85.61f,-78},56},
        {{31.95f,85.21f,-77.31f},{31.46f,84.95f,-78.17f},32},{{32.13f,86.63f,-78.52f},{31.43f,86.23f,-78.167f},47});
    inspect("krater",{{96,85.97f,-114},{96,85.61f,-117.14f},46},{{97.6f,86.23f,-115.31f},{96,85.58f,-117.22f},57},
        {{96.9f,85.7f,-115.01f},{96,85.24f,-116.57f},38},{{97.12f,86.34f,-116.64f},{96.51f,86.14f,-117.066f},41});
    inspect("altar",{{110.34f,85.59f,-75.33f},{110,84.61f,-79},33},{{112.75f,86.63f,-76.41f},{110,84.76f,-79},36},
        {{111.3f,84.69f,-77.07f},{110.63f,84.21f,-78.26f},33},{{110.63f,85.62f,-77.91f},{110.23f,85.13f,-78.97f},24});
    inspect("circuit",{{78,88.6f,-33},{79,82.8f,-62},25},{{148,103,-137},{109,84,-123},28},
        {{62,89,-51},{54.4f,84,-56},44},{{101.3f,86.9f,summitRecess+2.9f},{104.35f,84.36f,summitRecess+.87f},33});
    inspect("eaves",{{48,92,-41.7f},{48,92.1f,-45.4f},41},{{55.8f,96.1f,-41},{49.1f,91,-48},35},
        {{47.6f,87.32f,-47},{43.01f,90.76f,-46.45f},39},{{54.4f,91.74f,-44.58f},{53.86f,91.04f,-45.7f},37});
    inspect("shade",{{46.55f,44.1f,-13.23f},{45.01f,43,-15.11f},43},{{51.9f,86.39f,-45.14f},{51.011f,85.09f,-47},43},
        {{33.56f,85.8f,-78.74f},{32,84.62f,-78},33},{{95.1f,85.71f,-114.98f},{95.64f,84.66f,-116.12f},32});
    inspect("gutters",{{48,76,-29},{44,73,-35},47},{{61,71,-21},{51,67,-31},43},
        {{56.6f,63.69f,-24.77f},{56,63.06f,-27},41},{{55.98f,63.33f,-25.39f},{55.97f,63.044f,-26.67f},46});
    inspect("water",{{55.77f,26.77f,16.71f},{53.65f,26.29f,16.66f},35},{{54.97f,26.97f,17.3f},{54.15f,26.28f,16.66f},47},
        {{52.11f,26.86f,16.44f},{53.14f,26.36f,16.66f},43},{{55.34f,26.38f,16.66f},{53.93f,26.37f,16.66f},24});
    inspect("flank",{{67,31,9},{53.51f,28.77f,11},43},{{64,42,-9},{53.43f,35,1},47},
        {{57,32.9f,9.7f},{53.64f,30.21f,9.33f},44},{{55.28f,26.8f,18.57f},{54.25f,26.05f,16.79f},35});
    w.view("acropolis-olive-study",{123,88.1f,-57},{96,90.4f,-80},32.2f);
    w.view("acropolis-flame",{111.52f,85.91f,-77.82f},{110,85.24f,-79},29);
    w.view("acropolis-centre",{110.206f,85.796f,-78.495f},{110.052f,85.202f,-78.999f},38);
    w.view("acropolis-rim",{109.423f,85.39f,-77.812f},{109.81f,85.076f,-78.283f},37);
    w.view("acropolis-fuel",{109.812f,87.15f,-78.528f},{110,85.2f,-78.971f},45);
    w.view("acropolis-street",{31.16f,15.451f,41.64f},{34.45f,15,42},24);
    w.view("acropolis-procession",{98,85.67f,-71.4f},{73,85.13f,-71},50);
    w.view("acropolis-crest",{76,105,-36},{77,82,-70},39);
    w.view("acropolis-market",{-10,16.65f,81.5f},{85,90,-80},14);
    for(int index:{3,8}){
        auto camera=*w.s.findCamera(std::to_string(index));
        camera.target={48,61,-30};
        camera.vfov=index==8?13:24;
        camera.focus=length(camera.target-camera.eye);
        w.s.addCamera("acropolis-lens-"+std::to_string(index),camera);
    }
    w.view("acropolis-beds",{42.72f,72.3f,-32.88f},{48.7f,72.7f,-37.1f},52);
    w.view("acropolis-oblique",{7.3f,35.2f,43.4f},{48,61,-31},28);
    w.view("acropolis-seats",{43.47f,59,-27.27f},{40.4f,57.78f,-29},57);
    w.view("acropolis-splay",{64,66,-27},{56.8f,71.5f,-36.8f},53);
    w.view("acropolis-saddle",{57.61f,67.748f,-32.951f},{56.58f,67.31f,-35.732f},49);
    w.view("acropolis-stitch",{58.54f,68.053f,-34.842f},{56.826f,67.44f,-36.221f},47);
    w.view("acropolis-diagonal",{60.41f,69.318f,-31.428f},{56.897f,70.542f,-36.449f},57);
    w.view("acropolis-ties",{56.237f,64.71f,-33.184f},{56.479f,67.812f,-35.86f},62);
    w.view("acropolis-rim-day",{54.716f,16.629f,38.235f},{54.012f,16.178f,38.426f},44);
    w.view("acropolis-bank-day",{55.636f,17.66f,39.321f},{53.712f,16.034f,38.561f},46);
    w.view("acropolis-beds-day",{55.021f,17.819f,38.618f},{53.941f,16.737f,37.148f},47);
    w.view("acropolis-side-day",{54.68f,16.656f,38.02f},{54.051f,16.262f,38.101f},43);
    w.view("acropolis-gully",{56.246f,65.84f,-23.28f},{56,62.915f,-27.401f},29);
    w.view("acropolis-toe",{40.9f,15.87f,41.29f},{42.24f,15.3f,40.07f},43);
    w.view("acropolis-foot",{35,19.7f,37},{42.19f,16,36.79f},48);
    w.view("acropolis-cut",{57.77f,65,-32.1f},{56.9f,66,-36.91f},66);
    w.view("acropolis-crevice",{41.46f,59.14f,-28.6f},{44,58.1f,-30.52f},53);
    for(int i=0;i<6;i++){
        float sign=i%2?-1:1,level=49+7*i,z=-21-4*i,end=48+6.5f*sign;
        auto id=std::to_string(i);
        w.view("acropolis-arrive-"+id,{end-sign*2.24f,level+.498f,z+.495f},
            {end+sign*.84f,level-.04f,z-.89f},54);
        w.view("acropolis-return-"+id,{end+sign*2.38f,level+2.64f,z-.73f},
            {end-sign*1.13f,level+.07f,z-2.41f},58);
        w.view("acropolis-invert-"+id,{48-sign*.9f,level-1.91f,z+.48f},
            {48+sign*.68f,level-3.04f,z-1.396f},54);
        w.view("acropolis-elbow-"+id,{end+sign*1.63f,level+1.54f,z-4.89f},
            {end-sign*.659f,level+.25f,z-2.265f},56);
    }
    w.view("acropolis-footing",{40.1f,16.31f,42.15f},{42.35f,15.45f,39.87f},43);
    w.view("acropolis-batter",{40.96f,17.835f,39.38f},{42.32f,16.46f,38.618f},45);
    w.view("acropolis-bed-face",{39.51f,16.77f,38.85f},{42.21f,16.08f,38.48f},52,7);
    w.view("acropolis-bed-oblique",{40.53f,17.08f,40.02f},{42.21f,16.21f,38.11f},48,7);
    w.view("acropolis-bed-join",{41.17f,16.11f,38.77f},{42.02f,16.164f,38.49f},48,7);
    w.view("acropolis-bed-detail",{41.63f,16.373f,38.32f},{42.016f,16.197f,38.08f},51,7);
    w.view("acropolis-run-face",{52.74f,68.36f,-30.75f},{56.51f,63.14f,-30.9f},55);
    w.view("acropolis-run-oblique",{55.929f,64.39f,-33.74f},{56.41f,63.12f,-28.32f},55);
    w.view("acropolis-run-join",{56.61f,63.99f,-28.49f},{56.145f,63.071f,-27.929f},58);
    w.view("acropolis-run-detail",{55.895f,63.217f,-28.07f},{56.013f,63.123f,-26.7f},39);
    w.view("acropolis-inlet",{54.047f,64.83f,-32.37f},{55.598f,63.011f,-34.428f},58);
    w.view("acropolis-throat",{56.012f,63.421f,-26.084f},{55.99f,63.018f,-27.36f},45);
    w.view("acropolis-lip",{56.824f,62.775f,-25.236f},{55.99f,62.798f,-26.012f},39);
    w.view("acropolis-underside",{57.061f,62.089f,-25.54f},{55.94f,62.781f,-26.552f},46);
    w.view("acropolis-seam",{44.938f,59.002f,-29.123f},{44.56f,58.31f,-30.727f},43);
    inspect("ledge",{{62.17f,60.12f,-29.76f},{58.57f,59.12f,-29.86f},52},
        {{60.44f,60.96f,-26.47f},{58.56f,59.11f,-29.09f},45},
        {{59.18f,60.28f,-30.03f},{58.53f,58.96f,-29.41f},49},
        {{59.56f,60.45f,-29.86f},{58.61f,59.78f,-30.67f},42});
    inspect("spring",{{62.42f,73.35f,-37.72f},{58.28f,72.68f,-39.88f},62},
        {{59.27f,73.71f,-40.45f},{58.37f,72.43f,-41.28f},50},
        {{35.89f,82.25f,-39.86f},{37.55f,80.77f,-40.52f},53},
        {{36.66f,82.34f,-40.45f},{37.46f,81.58f,-41.64f},49});
    inspect("outfall",{{41.79f,57.21f,-29.3f},{41.37f,56.39f,-30.57f},50},
        {{40.36f,56.97f,-29.78f},{41.97f,56.51f,-30.52f},49},
        {{42.16f,57.1f,-30.13f},{41.42f,56.36f,-30.51f},48},
        {{41.07f,56.65f,-30.57f},{42.33f,56.82f,-30.5f},45});
    w.view("acropolis-front",{46.72f,61.122f,-29.15f},{48.75f,60.493f,-30.68f},46);
    w.view("acropolis-pocket",{42.26f,57.52f,-29.36f},{43.067f,57.392f,-30.66f},46);
    w.view("acropolis-rake",{53.75f,63.149f,-29.94f},{49.35f,61.139f,-30.44f},46);
    for(int i=0;i<6;i++){
        float sign=i%2?-1:1,level=49+7*i,z=-19-4*i;
        float end=48+10*sign;
        w.view("acropolis-abut-"+std::to_string(i),{end+sign*7.64f,level-2.384f,z+1.93f},
            {end+sign*.17f,level-3.91f,z-3.46f},58,i%2?7:1);
        w.view("acropolis-heel-"+std::to_string(i),{end+sign*1.58f,level-3.83f,z-4.04f},
            {end+sign*.48f,level-4.14f,z-5.452f},55,i%2?7:1);
    }
    w.view("acropolis-pass",{39.14f,85.69f,-40.1f},{45.74f,84.85f,-45.4f},56);
    w.view("acropolis-top-reverse",{48.64f,86.1f,-45.46f},{40.59f,84.2f,-43.63f},46);
    w.view("acropolis-gate-turn",{43.25f,85.61f,-43.96f},{48.1f,85.47f,-46.59f},54);
    w.view("acropolis-enter",{47.36f,85.49f,-44.29f},{48.28f,85.44f,-49.16f},66);
    w.view("acropolis-leave",{48.29f,85.54f,-50.67f},{47.25f,84.71f,-43.73f},56);
    w.view("acropolis-pivot",{43.91f,86.86f,-44.76f},{40.51f,84.14f,-42.53f},57);
    w.view("acropolis-top-drain",{51.81f,84.898f,-44.39f},{52.512f,84.171f,-43.535f},45);
    w.view("acropolis-rill",{44.1f,58.44f,-29.57f},{44.76f,57.978f,-30.65f},35);
    w.view("acropolis-walk-head",{83,90,-106},{90.3f,85,-122.6f},25);
    w.view("acropolis-walk-foot",{115,87.6f,-56},{119,84.68f,-51.15f},31);
    w.view("acropolis-walk-end",{123.2f,87.3f,-55.2f},{119,85.54f,-49.39f},29);
    for(int n:{1008,1038,1063,1064,1065,1066,1067,1068,1080,1102,1113,1127,1151,1152,1220,1259,1260})
        w.s.addCamera("acropolis-film-"+std::to_string(n),sampleFilm(n));
}
void buildAcropolis(World& w){
    Yard y(w);
    y.shaft=w.s.addMesh("acropolis.order",doric());
    y.motif=w.s.addMesh("acropolis.triglyph",ornament());
    ascent(y);
    trussing(y);
    apron(y);
    clumps(y);
    precinct(y);
    propylaia(y);
    shrine(y,true);
    shrine(y,false);
    burnt(y);
    inspect(w);
}
const WorldModule module{"acropolis",30,buildAcropolis};
} // namespace
} // namespace polis
