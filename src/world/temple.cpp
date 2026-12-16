#include "temple.hpp"
#include "geom.hpp"
#include "world.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <map>
#include <tuple>

// Temple of the Crossing. All dimensions relative to the centre of the
// court paving below the shrine. In a facade frame +Z points outwards.
namespace polis::temple {
namespace {
using namespace geo;
constexpr float floorY=1.06f, capital=9.98f, taenia=11.03f, geison=12.45f;
constexpr float flank=9.85f, end=23.85f, bay=(end-.4f)/6, front=(flank-.4f)/2.5f;
constexpr float anta=19.54f, naos=5.670f, portal=15.65f;
constexpr V3 up{0,1,0};
constexpr Affine east{{0,0,-1},{0,1,0},{1,0,0},{}};
constexpr std::string_view baseLabel="temple.platform", orderLabel="temple.order",
    friezeLabel="temple.frieze", reliefLabel="temple.relief", gableLabel="temple.gable",
    plantLabel="temple.palmette", chamberLabel="temple.naos", doorLabel="temple.door",
    frameLabel="temple.frame", tileLabel="temple.tiles";

Tint warm(float a,float b=1) { return tint(V3{a,a*b,a*b*b}); }
struct Sanctuary {
    World& w;
    Scene& s;
    bool section;
    explicit Sanctuary(World& v,bool cut):w(v),s(v.s),section(cut){}
    void put(MeshId id,Affine pose={},Tint color=WHITE) {
        s.place(id,translate(centre)*pose,INHERIT,color);
    }
    void make(std::string_view name,Mesh&& m,Affine pose={},Tint color=WHITE) {
        put(s.addMesh(name,std::move(m)),pose,color);
    }
    void view(std::string_view name,V3 eye,V3 aim,float field,int light=1) {
        w.view(std::string("temple-")+std::string(name),eye+centre,aim+centre,field,light);
    }
};

// Continuous carved profiles. A run in X has a YZ cross section traced up
// the front (+Z), then back and down the inner face.
struct Section { float y,z; };
void mould(Mesh& m,float a,float b,float y,float z,std::initializer_list<Section> p,
           Mat mat,Tint color=WHITE) {
    auto pt=[&](float x,Section s) {return V3{x,y+s.y,z+s.z};};
    for (auto i=p.begin();i!=p.end();++i) {
        auto j=i+1==p.end()?p.begin():i+1;
        m.quad(pt(a,*i),pt(b,*i),pt(b,*j),pt(a,*j),mat,color);
        if (i!=p.begin()&&j!=p.begin()) {
            m.tri(pt(a,*p.begin()),pt(a,*i),pt(a,*j),mat,color);
            m.tri(pt(b,*p.begin()),pt(b,*j),pt(b,*i),mat,color);
        }
    }
}

// A tread's worn nose has a shallow round-over and occasional scalloped
// losses. The bearing remains level where a drum or upper step sits.
void tread(Mesh& m,Rng& rng,float l,float r,float top,float bottom,float z,float d,Mat mat,Tint tint) {
    float cut=rng.range(.011f,.018f);
    float hollow=(fabsf(.5f*(l+r))<2.6f?.016f:.003f);
    int n=std::max(16,int((r-l)*42));
    float chip=rng.range(.095f,.86f),deep=rng.chance(.46f)?rng.range(.012f,.044f):.008f;
    std::array<V3,7> old;
    for(int i=0;i<=n;i++) {
        float u=float(i)/n, t=1-fabsf(chip-u)*(r-l)/.083f;
        float nick=t>0?t*deep*rng.range(.55f,1.1f):0.f;
        float loss=cut*rng.range(.78f,1.23f)+nick+hollow*sinf(u*PI);
        float x=mix(l,r,u);
        float face=z-rng.range(.002f,.004f);
        float corner=(i==0||i==n)?.008f:0.f;
        std::array<V3,7> p{{
            {x,bottom,z-d},{x,bottom,face-.012f-corner},{x,bottom+.012f,face-corner},
            {x,top-loss*1.23f-corner,face-corner},{x,top-loss*.30f-corner,face-.29f*loss-corner},
            {x,top-corner,z-1.27f*loss-corner},{x,top-corner,z-d}}};
        if(i) for(int k=0;k<7;k++) {
            int j=(k+1)%7;
            m.quad(old[k],p[k],p[j],old[j],mat,k==3&&nick>.007f?warm(.756f,.93f):tint);
        }
        if(i==0||i==n) for(int k=1;k<6;k++)
            m.tri(p[0],p[k+(i==n)],p[k+(i==0)],mat,tint);
        old=p;
    }
}

void platform(Sanctuary& t) {
    Rng rng(41077);
    Mesh steps;
    for(int j=0;j<3;j++) {
        float h=floorY/3, y=h*(j+.5f);
        float x=25-j*.42f, z=11-j*.42f;
        bool top=j==2;
        // Split the top ring on the middle of each intercolumniation.
        // Every shaft has an uninterrupted bearing. Alternate returns.
        float d=top?2.12f:1.08f+j*.24f;
        for(int k=0;k<4;k++) {
            bool shortSide=k%2;
            float extent=(shortSide?z:x)-((shortSide!=bool(j%2))?d:0.f);
            float face=shortSide?x:z;
            Affine pose=rotY(k*PI/2);
            Mesh edge;
            int count=top?(shortSide?4:13):(shortSide?10:22)+j;
            float l=-extent;
            for(int i=1;i<=count;i++) {
                float r=i==count?extent:top?
                    (shortSide?(i-2)*front:(i-6.5f)*bay):mix(-extent,extent,float(i)/count)+rng.range(-.29f,.29f);
                float v=rng.range(.82f,1);
                // Cut-back at the bottom of each tread, just above the bed.
                tread(edge,rng,l,r,y+h/2,y-h/2+.034f,face,d,
                      top||rng.chance(.37f)?MARBLE:LIMESTONE,warm(v,rng.range(.92f,.99f)));
                block(edge,{(l+r)/2,y-h/2+.017f,face-d/2-.015f},
                      {r-l,.034f,d-.034f},LIMESTONE,.004f,warm(.72f));
                l=r;
            }
            append(steps,edge,pose);
        }
        float lx=x-d, lz=z-d;
        if (!top) {
            block(steps,{0,y,0},{2*lx,h,2*lz},LIMESTONE,.008f,warm(.67f));
        } else {
            // Stagger the paving bonds inside the colonnade.
            for(int k=0;k<14;k++) {
                float a=mix(-lz,lz,k/14.f), b=mix(-lz,lz,(k+1)/14.f), l=-lx;
                int n=21+k%2;
                for(int i=1;i<=n;i++) {
                    float r=i==n?lx:mix(-lx,lx,(i-(k%2)*.44f)/(n-(k%2)*.88f))+rng.range(-.19f,.19f);
                    ashlar(steps,{(l+r)*.5f,y,.5f*(a+b)},{r-l,h,b-a},MARBLE,rng.next(),.009f,
                           warm(rng.range(.76f,.96f),rng.range(.96f,1.03f)));
                    l=r;
                }
            }
        }
    }
    block(steps,{0,-.12f,0},{49.93f,.24f,21.93f},LIMESTONE,.009f,warm(.65f));
    t.make(baseLabel,std::move(steps));
    t.w.occupy(48,-102,98,-80);
    Path p{"steps",{},2.46f};
    for(int j=0;j<3;j++) p.points.push_back(centre+V3{24.79f-.42f*j,floorY*(j+1)/3,0});
    p.points.push_back(centre+V3{20.6f,floorY,0});
    t.w.paths.push_back(std::move(p));
    for(int j:{-1,1}) t.w.anchors.push_back({"person",centre+V3{21.02f,floorY,3.5f*j},.5f*PI});
    t.w.anchors.push_back({"person",centre+V3{24.805f,floorY/3,-1.18f},-.5f*PI});
}

// Cut twenty concave channels. Separate normals at the arris keep the
// narrow highlight, while the flute is smooth. Each drum closes at both
// ends. A small variable facet is lost at the most vulnerable arrises.
Mesh column(uint64_t seed) {
    Rng rng(seed);
    Mesh m;
    float joints[]={0,.917f,1.773f,2.716f,3.578f,4.462f,5.366f,6.232f,7.182f,8};
    for(int i=1;i<9;i++) joints[i]+=rng.range(-.057f,.057f);
    for(int j=0;j<9;j++) {
        float h0=joints[j],h1=joints[j+1];
        float ys[]={h0,h0+.009f,mix(h0,h1,.5f),h1-.008f,h1};
        float value=rng.range(.865f,.992f), amber=rng.range(.876f,.941f);
        for(int k=0;k<20;k++) {
            float a=TAU*(k+.5f)/20;
            V3 f{cosf(a),0,sinf(a)}, r{-sinf(a),0,cosf(a)};
            float nick=rng.chance(.079f)?rng.range(.007f,.022f):0;
            struct Sample { V3 p,n; };
            auto section=[&](int row,int i) {
                float y=ys[row],u=y/8;
                // Eight metres to the neck. Ratio to bottom diameter 5.28.
                float radius=.758f-.184f*u+.096f*u*(1-u);
                if (row==0||row==4) radius-=.009f;
                float q=(i-6)/6.f;
                float x=q*.156434465f; // half chord = sin(9 degrees)
                float cut=.0626f*(1-q*q)*(1+.18f*q*q);
                float wear=nick*(row==1&&i==11?1:0);
                auto p=up*y+radius*(r*x+f*(.98768834f-cut))-f*wear;
                auto n=normalize(f-r*(.40016f*q*(1.64f+.72f*q*q))+up*((.088f+.192f*u)/8));
                return Sample{p,n};
            };
            for(int i=0;i<12;i++) {
                float dust=1.f-fabsf((i-5.5f)/5.5f);
                Tint talc=warm(value*(1-.187f*dust),amber-.042f*dust);
                for(int row=0;row<4;row++) {
                    auto [p,n]=section(row,i);
                    auto [q,o]=section(row+1,i);
                    auto [s,v]=section(row+1,i+1);
                    auto [z,w]=section(row,i+1);
                    if (row==0||row==3) m.quad(p,q,s,z,LIMESTONE,warm(.65f,.80f));
                    else {
                        m.smooth(p,q,s,n,o,v,MARBLE,talc);
                        m.smooth(p,s,z,n,v,w,MARBLE,talc);
                    }
                }
                m.tri(up*h0,section(0,i).p,section(0,i+1).p,MARBLE,talc);
                m.tri(up*h1,section(4,i+1).p,section(4,i).p,MARBLE,talc);
            }
        }
    }
    lathe(m,up*8,{{0,.554f},{.008f,.581f},{.018f,.583f},{.023f,.569f},
          {.031f,.569f},{.039f,.584f},{.049f,.581f},{.056f,.573f},{.115f,.574f},
          {.127f,.589f},{.141f,.593f},{.145f,.579f},{.149f,.579f},
          {.155f,.604f},{.172f,.608f},{.177f,.591f},{.183f,.591f},
          {.19f,.622f},{.207f,.629f},{.211f,.613f},{.216f,.613f},
          {.225f,.645f},{.243f,.657f},{.249f,.646f},
          {.302f,.704f},{.356f,.752f},{.412f,.797f},{.475f,.837f},
          {.519f,.851f},{.547f,.851f},{.564f,.848f},{.58f,.832f},{.59f,.832f}},
          MARBLE,112,warm(.933f,.92f));
    ashlar(m,{0,8.748f,0},{1.905f,.316f,1.905f},MARBLE,rng.next(),.014f,warm(.951f,.913f));
    block(m,{0,8.913f,0},{1.80f,.014f,1.80f},MARBLE,.004f,warm(.73f));
    return m;
}

float axis(int j,int n) {
    float x=(j-.5f*n)*(n==12?bay:front);
    return j==0?x+.35f:j==n?x-.35f:x;
}
void peristyle(Sanctuary& t) {
    Rng rng(4701);
    MeshId id[3];
    for(int i=0;i<3;i++) id[i]=t.s.addMesh(orderLabel,column(rng.next()));
    for(int i=0;i<=12;i++) for(int k=0;k<=5;k++) if (!i||i==12||!k||k==5)
        t.put(id[rng.index(3)],translate({axis(i,12),floorY,axis(k,5)})*
              rotY(.5f*PI*rng.index(4)),warm(rng.range(.923f,1)));
    for(float x:{-anta,anta}) for(float z:{-1.89f,1.89f})
        t.put(id[rng.index(3)],translate({x,floorY,z})*scale({.745f,.925f,.745f}));
}

// Chamber walls are bonded from foot course to coping. The red outer
// wash stops at the projecting orthostates, with a blue margin and a
// narrow cream fillet above. The toichobate carries through the antae.
void chamber(Sanctuary& t) {
    Rng rng(5360);
    auto wall=[&](Affine frame,float a,float b,float depth,bool outerPassage) {
        Mesh m;
        auto course=[&](float y,float h,float projection,float length,Mat mat,int stagger) {
            float lo=a;
            int n=std::max(1,int((b-a)/length+.5f)+stagger);
            for(int i=1;i<=n;i++) {
                float hi=i==n?b:mix(a,b,(i-.41f*stagger)/(n-.82f*stagger))+rng.range(-.11f,.11f);
                bool red=mat==RED_PAINT;
                Tint coat=red?tint(V3{.711f,.119f,.062f}*rng.range(.936f,1)):warm(rng.range(.81f,1));
                block(m,{.5f*(hi+lo),y+.5f*h,0},{hi-lo,h,depth+projection},red?PIGMENT:mat,
                      red?.0022f:.008f,coat);
                lo=hi;
            }
        };
        course(0,.216f,.18f,2.82f,MARBLE,0);
        course(.216f,.83f,.052f,1.46f,LIMESTONE,1);
        course(1.046f,.093f,.129f,2.1f,MARBLE,0);
        course(1.139f,.089f,.028f,3,BLUE_PAINT,0);
        course(1.228f,.039f,.051f,3,MARBLE,0);
        for(int j=0;j<12;j++) course(1.267f+j*.579f,.579f,0,1.82f,RED_PAINT,j%2);
        course(8.215f,.065f,.072f,2.1f,MARBLE,1);
        course(8.28f,.176f,.066f,2.1f,BLUE_PAINT,1);
        course(8.456f,.074f,.137f,2.1f,MARBLE,0);
        course(8.53f,.26f,.256f,1.7f,MARBLE,0);
        for(int i=0;i<3;i++) course(8.79f+i*.59f,.59f,.012f,1.95f,LIMESTONE,i%2);
        if(outerPassage) {
            // Small relief lozenges above the colonnade passage.
            for(int i=-81;i<=81;i++) {
                float x=i*.234f;
                V3 c{x,8.365f,depth*.5f+.034f};
                slab(m,c+V3{0,-.062f,0},c+V3{.108f,0,0},c+V3{0,.062f,0},c+V3{-.108f,0,0},
                     .014f,MARBLE,.003f,warm(.92f));
            }
        }
        t.make(chamberLabel,std::move(m),frame);
    };
    for(float side:{1.f,-1.f}) {
        Affine form=side==1?Affine{}:rotY(PI);
        wall(form*translate({0,floorY,naos}),-19.11f,19.11f,.85f,true);
        Mesh antae;
        float bearing=(capital-floorY)*.925f;
        auto course=[&](float y,float h,float width,float d,Mat mat) {
            for(float z:{naos,-naos})
                ashlar(antae,{19.11f+.5f*width,y+.5f*h,z},{width,h,d},mat,rng.next(),.009f,
                       warm(rng.range(.87f,1)));
        };
        course(0,.292f,1.102f,1.248f,MARBLE);
        for(int i=0;i<9;i++) course(.292f+.829f*i,.829f,.965f,1.037f,MARBLE);
        course(7.753f,.068f,1.00f,1.10f,BLUE_PAINT);
        course(7.821f,.089f,1.11f,1.167f,MARBLE);
        course(7.91f,.053f,1.14f,1.20f,RED_PAINT);
        course(7.963f,bearing-7.963f,1.265f,1.339f,MARBLE);
        for(int i=0;i<3;i++) {
            float l=i==0?-6.29f:(i*front-naos),r=i==2?6.29f:((i+1)*front-naos);
            block(antae,{anta,bearing+.378f,(l+r)/2},{1.032f,.756f,r-l},MARBLE,.011f);
            block(antae,{anta,bearing+.806f,(l+r)/2},{1.105f,.10f,r-l},RED_PAINT,.008f);
            block(antae,{anta,bearing+.906f,(l+r)/2},{1.177f,.10f,r-l},MARBLE,.008f);
        }
        // An upper stone screen spanning between the two long walls.
        for(int i=0;i<6;i++) {
            float lo=mix(-5.13f,5.13f,i/6.f);
            block(antae,{anta,(bearing+.956f+10.56f)/2,lo+.855f},
                  {.83f,10.56f-bearing-.956f,1.71f},LIMESTONE,.009f);
        }
        for(float z:{-naos,naos})
            block(antae,{anta,(bearing+.956f+10.56f)/2,z},{.83f,10.56f-bearing-.956f,1.08f},LIMESTONE,.009f);
        t.make(chamberLabel,std::move(antae),form*translate({0,floorY,0}));
    }
    wall(translate({-15.26f,floorY,0})*east,-5.245f,5.245f,.78f,false);
    for(float j:{-1.f,1.f}) {
        float a=j<0?-5.245f:2.44f;
        wall(translate({15.26f,floorY,0})*east,a,a+2.805f,.78f,false);
    }
    Mesh fill;
    for(int k=0;k<4;k++) for(int i=0;i<3;i++)
        block(fill,{15.26f,floorY+7.84f+(k+.5f)*.68f,(i-1)*4.88f/3},
              {.78f,.68f,4.88f/3},k==0?RED_PAINT:LIMESTONE,.004f);
    // Low inner stone bench with a raised foot course at the closed end.
    for(int i=-3;i<=3;i++) {
        block(fill,{-14.33f,floorY+.1f,i*1.442f},{1.07f,.2f,1.442f},MARBLE,.012f);
        block(fill,{-14.50f,floorY+.36f,i*1.442f},{.63f,.32f,1.442f},LIMESTONE,.009f);
        block(fill,{-14.45f,floorY+.60f,i*1.442f},{.78f,.16f,1.442f},MARBLE,.012f);
    }
    // The middle bay of the bench rises into the lamp ledge. Two
    // flared supports, a recessed red back and one polished mensa.
    for(float side:{-1.f,1.f}) {
        lathe(fill,{-14.45f,floorY+.68f,.694f*side},
             {{0,.197f},{.054f,.197f},{.076f,.18f},{.087f,.149f},
              {.109f,.154f},{.127f,.138f},{.585f,.103f},{.613f,.11f},
              {.627f,.137f},{.641f,.136f},{.665f,.15f},{.691f,.183f},
              {.726f,.199f},{.755f,.199f}},MARBLE,36);
    }
    block(fill,{-14.75f,floorY+1.055f,0},{.132f,.755f,1.704f},RED_PAINT,.011f);
    block(fill,{-14.451f,floorY+1.465f,0},{.514f,.060f,1.847f},BLUE_PAINT,.008f);
    block(fill,{-14.45f,floorY+1.5275f,0},{.59f,.065f,1.921f},MARBLE,.009f);
    for(int k=-1;k<=1;k++)
        t.w.anchors.push_back({"lamp",centre+V3{-14.45f,floorY+1.56f,.56f*k},PI/2});
    t.make(chamberLabel,std::move(fill));
}

// A round-backed bronze nail, worked down from a bar. Local +Z is out.
void boss(Mesh& m,V3 p,float r,Mat metal=BRONZE) {
    Mesh b;
    lathe(b,{},{{-.25f,1},{.035f,1},{.14f,.94f},{.15f,.82f},{.175f,.74f},
         {.31f,.71f},{.465f,.55f},{.55f,.28f},{.58f,0}},metal,14);
    append(m,b,translate(p)*rotX(PI/2)*scale(r));
}

void gate(Sanctuary& t) {
    Affine f=translate({portal,floorY,0})*east;
    Mesh reveal,door,metal;
    // Sockets cut into the threshold and the underside of the lintel.
    constexpr float leaf=1.735f, pivot=1.739f, offset=-.584f;
    block(reveal,{0,.065f,-.416f},{4.88f,.13f,1.396f},MARBLE,.018f,warm(.86f));
    for(float j:{-1.f,1.f}) {
        block(reveal,{2.165f*j,3.5f,-.39f},{.55f,6.74f,.99f},MARBLE,.011f);
        block(reveal,{2.127f*j,3.5f,.122f},{.414f,6.74f,.077f},MARBLE,.008f);
        block(reveal,{2.409f*j,3.5f,.124f},{.106f,6.74f,.104f},MARBLE,.012f);
        post(reveal,{2.32f*j,.132f,.162f},{2.32f*j,6.87f,.162f},.041f,.041f,MARBLE,20);
        for(float y:{.13f,6.87f}) {
            float d=y<1?1.f:-1.f;
            V3 o{pivot*j,y,offset};
            post(reveal,o,o+up*(.022f*d),.13f,.12f,BRONZE,28,.005f);
            post(reveal,o,o+up*(.065f*d),.082f,.077f,BRONZE,28,.005f);
        }
        for(int i=0;i<15;i++) boss(reveal,{2.113f*j,.36f+i*.446f,.162f},.036f);
    }
    block(reveal,{0,7.175f,-.39f},{4.88f,.61f,1.046f},MARBLE,.016f);
    block(reveal,{0,6.95f,.151f},{4.972f,.15f,.085f},MARBLE,.012f);
    block(reveal,{0,7.53f,-.39f},{4.88f,.1f,1.17f},BLUE_PAINT,.008f);
    block(reveal,{0,7.71f,-.39f},{4.88f,.26f,1.191f},MARBLE,.012f);
    mould(reveal,-2.702f,2.702f,7.495f,0,
          {{0,.176f},{.048f,.243f},{.127f,.273f},{.182f,.276f},{.197f,.266f},{.197f,.069f},{0,.069f}},
          MARBLE);
    for(int i=-7;i<=7;i++) boss(reveal,{.306f*i,7.26f,.134f},.073f);
    t.make(doorLabel,std::move(reveal),f);
    constexpr float h=6.616f, a=-.098f;
    Rng rng(40039);
    // Stiles and four horizontal rails sandwich the recessed planks.
    for(float x:{a+.113f,leaf-.113f})
        block(door,{x,h/2,0},{.226f,h,.189f},DARK_WOOD,.008f);
    float step=(leaf-a-.452f)/6;
    for(int i=0;i<6;i++) {
        float x=a+.226f+(i+.5f)*step;
        block(door,{x,h/2,0},{step,h,.119f},WOOD,.005f,warm(rng.range(.73f,.96f)));
        for(float u:{-1.f,1.f}) {
            block(door,{x-step*.48f,h/2,u*.06f},{.014f,h,.011f},DARK_WOOD,.003f);
        }
    }
    post(metal,{0,-.105f,0},{0,h+.105f,0},.053f,.053f,BRONZE,20);
    for(float y:{.141f,1.503f,3.9f,h-.141f}) {
        for(float side:{-1.f,1.f}) {
            block(metal,{.817f,y,.079f*side},{leaf-a-.452f,.252f,.039f},DARK_WOOD,.007f);
            block(metal,{.748f,y,.108f*side},{1.603f,.124f,.027f},BRONZE,.005f);
            for(int i=0;i<6;i++) {
                V3 p{.066f+i*.257f,y,.12f*side};
                Mesh nail;
                boss(nail,{},.04f);
                append(metal,nail,translate(p)*rotY(side<0?PI:0));
            }
            if(side>0) boss(metal,{1.54f,y,.123f},.079f);
        }
        post(metal,{0,y-.124f,0},{0,y+.124f,0},.14f,.14f,BRONZE,28,.007f);
        for(float v:{-.108f,.108f})
            post(metal,{0,y+v-.009f,0},{0,y+v+.009f,0},.146f,.146f,BRONZE,28,.003f);
    }
    for(float x:{.029f,leaf-.09f})
        for(int i=0;i<19;i++) boss(metal,{x,.27f+i*.329f,.094f},.034f);
    // Stirrup through a projecting eye, with a loose ring hanging below.
    float x=1.377f,y=1.235f;
    boss(metal,{x,y,.053f},.127f);
    post(metal,{x,y,.089f},{x,y,.197f},.044f,.035f,BRONZE);
    post(metal,{x-.045f,y,.213f},{x+.045f,y,.213f},.028f,.028f,BRONZE);
    std::vector<Knot> ring;
    for(int i=0;i<36;i++) {
        float q=TAU*i/36;
        ring.push_back({{x+.153f*sinf(q),y-.142f+.165f*cosf(q),.208f+.013f*sinf(q)},.017f});
    }
    ring.push_back(ring.front());
    tube(metal,ring,BRONZE,10);
    // The square cradle for an interior barring timber.
    for(float u:{.467f,1.192f}) {
        block(metal,{u,1.515f,-.192f},{.085f,.075f,.176f},BRONZE,.007f);
        block(metal,{u,1.583f,-.264f},{.085f,.207f,.046f},BRONZE,.007f);
    }
    append(door,metal);
    for(float j:{1.f,-1.f}) {
        Mesh wing;
        append(wing,door,scale({j,1,1}));
        t.make(doorLabel,std::move(wing),f*translate({-pivot*j,.192f,offset})*
               rotY(j*radians(j>0?66.f:73.f)));
    }
}

// ---------- The relief cycle ------------------------------------------------
// The modelled figures are shallow in Z. Long contours return into the
// ground while elbows, hair, knees and hems are cut free of it.
struct Tier { float y, x, halfWidth, depth, z=0; };
void form(Mesh& m,std::initializer_list<Tier> profile,int pleats=0,Mat mat=MARBLE,
          Tint color=WHITE,float twist=0) {
    int n=pleats?pleats*6:22;
    auto pts=profile.begin();
    int nr=int(profile.size());
    auto sample=[&](int j,int i) {
        Tier p=pts[j];
        float turn=TAU*i/n, t=float(j)/(nr-1);
        float u=turn*pleats+t*twist;
        float v=pleats?1.f+(.105f*cosf(u)+.036f*sinf(2*u))*(1-.44f*t):1;
        return V3{p.x+v*p.halfWidth*cosf(turn),p.y,p.z+v*p.depth*sinf(turn)};
    };
    auto norm=[&](int j,int i) {
        return normalize(cross(sample(std::min(j+1,nr-1),i)-sample(std::max(j-1,0),i),
                           sample(j,(i+1)%n)-sample(j,(i+n-1)%n)));
    };
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        for(int j=0;j<nr-1;j++) {
            V3 a=sample(j,i),b=sample(j+1,i),c=sample(j+1,k),d=sample(j,k);
            V3 p=norm(j,i),q=norm(j+1,i),r=norm(j+1,k),s=norm(j,k);
            m.smooth(a,b,c,p,q,r,mat,color);
            m.smooth(a,c,d,p,r,s,mat,color);
        }
        m.tri({pts[0].x,pts[0].y,pts[0].z},sample(0,i),sample(0,k),mat,color);
        m.tri({pts[nr-1].x,pts[nr-1].y,pts[nr-1].z},sample(nr-1,k),sample(nr-1,i),mat,color);
    }
}

void head(Mesh& m,V3 p,float turn,bool runner) {
    Mesh face;
    form(face,{{-.081f,0,.023f,.024f,.034f},{-.074f,0,.037f,.043f,.021f},
        {-.057f,0,.049f,.058f,.01f},{-.031f,0,.056f,.066f,.005f},
        {-.01f,0,.059f,.069f},{.004f,0,.062f,.067f},{.022f,0,.063f,.075f},
        {.05f,0,.058f,.065f},{.068f,0,.045f,.051f},{.077f,0,.024f,.026f}});
    form(face,{{-.035f,0,.009f,.01f,.074f},{-.028f,0,.013f,.017f,.076f},
        {-.019f,0,.011f,.017f,.075f},{.018f,0,.007f,.009f,.07f}});
    for(float j:{-1.f,1.f}) {
        tube(face,{{{j*.004f,.013f,.069f},.0043f},{{j*.022f,.018f,.066f},.006f},
             {{j*.042f,.011f,.052f},.003f}},MARBLE);
        ellipsoid(face,{j*.025f,.001f,.061f},{.013f,.0054f,.004f},MARBLE,10,5);
        ellipsoid(face,{j*.058f,-.004f,-.003f},{.009f,.016f,.009f},MARBLE,12,5);
    }
    for(float y:{-.046f,-.052f}) ellipsoid(face,{0,y,.067f},{.017f,.003f,.005f},MARBLE,10,4);
    ellipsoid(face,{0,.036f,-.018f},{.071f,.059f,.078f},MARBLE,20,10,warm(.88f));
    if(!runner) ellipsoid(face,{0,.009f,-.085f},{.044f,.042f,.037f},MARBLE);
    for(int i=0;i<17;i++) {
        float a=TAU*i/17,c=cosf(a),s=sinf(a);
        V3 q{.061f*s,.006f+.026f*c,.066f*c-.004f};
        tube(face,{{q+V3{-.012f*c,.047f,.013f*s},.009f},
           {q+V3{.003f*c,.024f,0},.016f},{q+V3{.009f*c,.01f,0},.012f},{q,.007f}},MARBLE,8,warm(.85f));
    }
    append(m,face,translate(p)*rotY(turn));
}

void arm(Mesh& m,V3 shoulder,V3 elbow,V3 hand) {
    auto a=[&](float t){return mix(shoulder,elbow,t);};
    auto b=[&](float t){return mix(elbow,hand,t);};
    tube(m,{{a(-.12f),.018f},{shoulder,.047f},{a(.18f),.049f},{a(.35f),.039f},
            {a(.57f),.041f},{a(.89f),.030f},{elbow,.028f}},MARBLE,14);
    ellipsoid(m,elbow,{.029f,.031f,.029f},MARBLE,12,6);
    tube(m,{{elbow,.026f},{b(.19f),.035f},{b(.41f),.032f},{b(.87f),.018f},
            {hand,.021f},{b(1.12f),.011f}},MARBLE,12);
    V3 d=normalize(hand-elbow),f=normalize(cross({0,0,1},d));
    tube(m,{{hand,.018f},{hand+.026f*d,.027f},{hand+.042f*d,.022f}},MARBLE);
    for(int i=-1;i<=1;i++) {
        V3 p=hand+d*.036f+.012f*i*f;
        tube(m,{{p,.008f},{p+.018f*d,.007f},{p+.029f*d+V3{0,0,-.008f},.004f}},MARBLE,6);
    }
    tube(m,{{hand+d*.012f,.011f},{hand+d*.031f+f*.027f,.006f}},MARBLE,7);
}
void leg(Mesh& m,V3 hip,V3 knee,V3 foot) {
    auto a=[&](float t){return mix(hip,knee,t);};
    auto b=[&](float t){return mix(knee,foot,t);};
    tube(m,{{a(-.15f),.056f},{hip,.082f},{a(.21f),.086f},{a(.47f),.074f},
          {a(.7f),.06f},{a(.88f),.048f},{knee,.044f}},MARBLE,16);
    tube(m,{{b(-.11f),.039f},{knee,.045f},{b(.15f),.042f},{b(.28f),.051f},
            {b(.41f),.05f},{b(.68f),.033f},{b(.92f),.023f},{foot,.028f}},MARBLE,16);
    ellipsoid(m,knee+V3{.013f,.003f,0},{.037f,.042f,.039f},MARBLE,12,7);
    tube(m,{{foot+V3{-.018f,-.006f,0},.022f},{foot,.032f},
         {foot+V3{.024f,-.006f,.004f},.028f},{foot+V3{.069f,-.017f,.007f},.021f},
         {foot+V3{.095f,-.022f,.008f},.016f},{foot+V3{.103f,-.023f,.01f},.007f}},MARBLE,12);
}

// Figures stand in their own right-facing frame. Pose units span roughly
// one metre, before fitting the ensemble to the differing metope widths.
struct Pose {
    float lean;
    V3 elbow,hand,elbow2,hand2;
    float k1,f1,k2,f2;
    int dress=0;
    float tilt=0;
};
void actor(Mesh& m,V3 p,float size,int side,Pose v) {
    Mesh man,upper;
    float h=v.dress==2?.478f:.553f;
    leg(man,{-.047f,h,.032f},{v.k1,.309f,.046f},{v.f1,.042f,.041f});
    leg(man,{ .045f,h,-.012f},{v.k2,.303f,.008f},{v.f2,.042f,.009f});
    form(upper,{{-.064f,0,.064f,.047f},{-.038f,-.008f,.099f,.077f},
         {.012f,0,.105f,.089f},{.089f,0,.081f,.071f},{.163f,.008f,.097f,.083f},
         {.238f,.009f,.123f,.102f},{.293f,.007f,.127f,.086f},{.321f,0,.088f,.071f},
         {.352f,0,.041f,.046f},{.408f,.012f,.039f,.044f}});
    for(float j:{-1.f,1.f}) {
        ellipsoid(upper,{j*.052f,.248f,.072f},{.062f,.043f,.029f},MARBLE,14,6);
        tube(upper,{{{0,.294f,.082f},.007f},{{.077f*j,.299f,.071f},.009f},
                   {{.117f*j,.285f,.049f},.006f}},MARBLE);
    }
    Affine step=translate({0,h,.024f})*rotZ(-v.lean);
    append(man,upper,step);
    head(man,point(step,{.015f,.442f,.009f}),1.04f+v.tilt,v.dress!=1);
    if(v.dress) {
        Mesh robe;
        // Peplos and short belted travelling chiton.
        float hem=v.dress==1?.058f:.337f;
        float drift=v.dress==1?v.f1*.58f:(v.k1+v.k2)*.389f;
        form(man,{{hem,drift,.172f,.139f,.017f},{hem+.033f,drift*.96f,.169f,.14f,.017f},
            {mix(hem,h,.44f),v.k1*.28f,.154f,.133f,.018f},
            {h-.037f,0,.132f,.109f,.022f},{h+.062f,.055f*v.lean,.112f,.102f,.023f}},
            13,MARBLE,warm(.97f),3.8f);
        form(robe,{{.043f,0,.124f,.109f},{.083f,0,.107f,.093f},
            {.178f,.003f,.112f,.094f},{.26f,.008f,.136f,.113f},{.294f,.014f,.127f,.104f},
            {.321f,0,.097f,.071f}},11,MARBLE,warm(.95f),-4.3f);
        form(robe,{{.057f,0,.124f,.119f},{.065f,0,.127f,.12f},{.081f,0,.122f,.113f}},
             0,BLUE_PAINT,warm(.91f));
        append(man,robe,step);
    } else {
        form(man,{{h-.051f,0,.11f,.109f,.022f},{h-.027f,0,.124f,.111f,.022f},
              {h+.034f,.02f*v.lean,.115f,.1f,.022f}},9,MARBLE,warm(.83f),2.6f);
    }
    arm(man,point(step,{.081f,.272f,-.044f}),v.elbow2,v.hand2);
    arm(man,point(step,{-.062f,.277f,.071f}),v.elbow,v.hand);
    append(m,man,translate(p-up*.012f)*scale({side*size,size,.92f*size}));
}

void garland(Mesh& m,V3 p,float d) {
    std::vector<Knot> loop;
    for(int i=0;i<30;i++) {
        float a=TAU*i/30;
        V3 n{cosf(a),sinf(a),0},r{-n.y,n.x,0},pt=p+d*n;
        loop.push_back({pt,.007f});
        if(!(i%2)) tube(m,{{pt,.005f},{pt+n*.014f+r*.012f,.012f},
            {pt+n*.026f+r*.034f,.001f}},MARBLE,6);
    }
    loop.push_back(loop.front());
    tube(m,loop,MARBLE,8);
}
void horse(Mesh& m,bool rider,int stride) {
    Mesh a;
    // Barrel, haunch, withers, long face, a raised mane and bridle.
    tube(a,{{{-.36f,.488f,0},.051f},{{-.314f,.491f,0},.132f},
        {{-.224f,.487f,0},.161f},{{-.106f,.477f,0},.144f},
        {{.071f,.48f,0},.168f},{{.158f,.493f,0},.163f},{{.257f,.537f,0},.116f},
        {{.268f,.56f,0},.052f}},MARBLE,20);
    tube(a,{{{.143f,.506f,0},.126f},{{.201f,.568f,0},.135f},
       {{.222f,.657f,0},.106f},{{.255f,.742f,0},.092f},
       {{.294f,.79f,0},.069f},{{.332f,.788f,0},.055f}},MARBLE,18);
    tube(a,{{{.29f,.775f,0},.057f},{{.338f,.765f,0},.076f},
       {{.393f,.713f,0},.054f},{{.457f,.663f,0},.038f},
       {{.478f,.642f,0},.043f},{{.484f,.618f,0},.029f}},MARBLE,16);
    for(float side:{1.f,-1.f}) {
        ellipsoid(a,{.369f,.773f,.057f*side},{.014f,.012f,.009f},MARBLE,10,6,warm(.53f));
        ellipsoid(a,{.488f,.652f,.033f*side},{.009f,.006f,.008f},MARBLE,10,6,warm(.39f));
        tube(a,{{{.30f,.824f,.03f*side},.019f},{{.295f,.847f,.039f*side},.019f},
              {{.29f,.897f,.053f*side},.002f}},MARBLE);
        tube(a,{{{.292f,.811f,.058f*side},.009f},{{.344f,.751f,.072f*side},.008f},
           {{.44f,.642f,.044f*side},.007f},{{.451f,.623f,.038f*side},.01f}},MARBLE);
        // The cantering foreleg folds back at the knee.
        for(float end:{-1.f,1.f}) {
            float x=end*.215f, z=side*.072f;
            float w=end>0?1.f:-1.f;
            bool raised=stride&&(end*side>0);
            V3 k{x+end*.057f+.068f*side,raised?.298f:.225f,z};
            V3 f{x+side*.088f+end*.044f,raised?.151f:.062f,z};
            if(raised) f.x=x+(end>0?.021f:.14f);
            if(end<0) k.x=x-.064f-.043f*side;
            V3 p{x,.496f,z};
            tube(a,{{p,.092f},{p+V3{0,-.071f,0},.081f},
                 {p+V3{.044f*w,-.139f,0},.06f},{mix(p,k,.78f),.031f},{k,.031f},
                 {mix(k,f,.28f),.021f},{mix(k,f,.81f),.016f},{f,.022f}},MARBLE,14);
            lathe(a,f+V3{.009f,-.061f,.001f},{{0,.026f},{.005f,.029f},{.024f,.024f},
                  {.037f,.019f},{.062f,.016f}},MARBLE,12,warm(.82f));
        }
    }
    for(int i=0;i<10;i++) {
        float u=i*.059f;
        tube(a,{{{.314f-.315f*u,.835f-.298f*u,.012f},.013f},
             {{.281f-.33f*u,.852f-.376f*u,.041f},.023f},
             {{.256f-.35f*u,.826f-.405f*u,.062f},.02f},
             {{.238f-.343f*u,.779f-.40f*u,.088f},.004f}},MARBLE,9,warm(.87f));
    }
    for(int i=0;i<6;i++) {
        float g=i*.012f;
        tube(a,{{{-.318f,.55f,g},.013f},{{-.396f,.526f-g,g},.019f},
            {{-.439f,.407f-g,g},.021f},{{-.48f,.321f-g,g},.015f},
            {{-.535f,.23f-g,g},.005f}},MARBLE,9);
    }
    if(rider) {
        form(a,{{.557f,-.075f,.069f,.091f},{.638f,-.054f,.082f,.083f},
            {.702f,-.066f,.058f,.061f},{.822f,-.031f,.083f,.088f},
            {.866f,-.03f,.071f,.066f},{.896f,-.015f,.028f,.033f},
            {.922f,-.006f,.026f,.031f}},8,MARBLE,warm(.95f),2.1f);
        head(a,{.018f,.967f,.022f},1.21f,true);
        Mesh thigh;
        leg(thigh,{-.097f,.636f,.148f},{.064f,.507f,.198f},{-.027f,.30f,.185f});
        append(a,thigh,translate({-.013f,.097f,.019f})*scale({.82f,.82f,.84f}));
        arm(a,{-.048f,.839f,.047f},{-.037f,.709f,.113f},{.123f,.736f,.122f});
        tube(a,{{{.133f,.739f,.122f},.008f},{{.277f,.638f,.129f},.007f},
            {{.445f,.618f,.053f},.007f}},MARBLE);
    }
    append(m,a,translate({0,.062f,.081f})*scale({1,1,.681f}));
}

Mesh relief(int i) {
    Mesh m;
    Pose woman{.047f,{-.151f,.627f,.097f},{.026f,.575f,.173f},{.172f,.702f,.034f},
        {.247f,.822f,.117f},-.061f,-.087f,.094f,.089f,1};
    Pose stride{.23f,{-.154f,.68f,.126f},{.031f,.756f,.161f},{.21f,.669f,.006f},
        {.294f,.758f,.004f},-.02f,-.181f,.15f,.205f};
    Pose lunge{.39f,{.176f,.704f,.109f},{.26f,.855f,.12f},{.192f,.667f,.035f},
        {.336f,.64f,.049f},-.047f,-.198f,.233f,.19f,2};
    auto pair=[&](Pose l,Pose r) {
        actor(m,{-.286f,.063f,.055f},.96f,1,l);
        actor(m,{.287f,.063f,.064f},.958f,-1,r);
    };
    switch(i) {
    case 0: // a wreath awarded to an athlete
        woman.elbow2={.17f,.979f,.02f}; woman.hand2={.30f,1.075f,.091f};
        garland(m,{0,1.032f,.113f},.081f);
        stride.lean=.096f;
        stride.k2=.079f; stride.f2=.117f;
        pair(woman,stride);
        break;
    case 1: // two wrestlers
        stride.lean=.41f; stride.dress=2;
        stride.elbow={.01f,.823f,.103f}; stride.hand={.192f,.799f,.176f};
        stride.elbow2={.304f,.788f,-.013f};
        stride.hand2={.386f,.883f,.057f};
        pair(lunge,stride);
        break;
    case 2: case 3: case 4: // the uphill procession
        horse(m,i!=3,i!=2);
        if(i==3) {
            garland(m,{-.123f,.99f,.003f},.109f);
            tube(m,{{{.445f,.674f,.103f},.007f},{{.411f,.514f,.10f},.009f},
                {{.307f,.432f,.103f},.009f},{{.226f,.46f,.173f},.009f},
                {{.12f,.706f,.126f},.008f}},MARBLE);
        }
        break;
    case 5: // foot race
        stride.elbow={-.205f,.71f,.098f}; stride.hand={-.256f,.836f,.109f};
        stride.lean=.18f;
        actor(m,{-.269f,.061f,.061f},.918f,1,stride);
        stride.dress=2;
        stride.lean=.245f;
        stride.elbow={.087f,.604f,.11f}; stride.hand={.273f,.65f,.131f};
        stride.elbow2={-.067f,.687f,.016f}; stride.hand2={-.221f,.732f,.038f};
        stride.k1=.142f; stride.f1=-.134f;
        actor(m,{.187f,.065f,.09f},1.004f,1,stride);
        break;
    case 6: // libation at the altar
        woman.elbow2={.16f,.66f,.076f}; woman.hand2={.248f,.598f,.097f};
        lunge.elbow2={.17f,.683f,.071f}; lunge.hand2={.25f,.665f,.091f};
        lunge.dress=1; lunge.lean=.087f;lunge.k2=.094f;lunge.f2=.119f;
        pair(lunge,woman);
        block(m,{0,.241f,.113f},{.18f,.377f,.216f},MARBLE,.009f);
        block(m,{0,.091f,.124f},{.241f,.081f,.25f},MARBLE,.009f);
        block(m,{0,.461f,.123f},{.264f,.069f,.234f},MARBLE,.009f);
        lathe(m,{0,.495f,.134f},{{0,.046f},{.022f,.047f},{.028f,.028f},{.067f,.117f},
            {.096f,.131f},{.098f,.122f},{.076f,.093f},{.055f,.013f}},MARBLE,20);
        break;
    case 7: // two dancers
        woman.elbow={-.151f,.958f,.078f}; woman.hand={-.144f,1.108f,.102f};
        woman.hand2={.254f,.988f,.024f};
        lunge.elbow={-.149f,.731f,.076f}; lunge.hand={-.223f,.919f,.102f};
        lunge.dress=1; lunge.lean=-.09f;
        lunge.elbow2={.181f,.913f,.037f}; lunge.hand2={.298f,1.008f,.073f};
        pair(woman,lunge);
        break;
    case 8: // the garland carriers
        woman.hand2={.183f,.813f,.032f};
        stride.dress=1;
        actor(m,{-.294f,.061f,.056f},1,1,woman);
        actor(m,{.197f,.061f,.062f},.974f,1,stride);
        garland(m,{-.11f,.968f,.078f},.083f);
        garland(m,{.445f,.926f,.091f},.075f);
        break;
    }
    return m;
}

// ---------- Painted order ---------------------------------------------------
Mesh triglyph(uint64_t seed) {
    Rng rng(seed);
    Mesh m;
    block(m,{0,.634f,-.121f},{.799f,1.268f,.209f},BLUE_PAINT,.006f,warm(.72f));
    // Three broad upright bars. The arrises of the two half channels at
    // the extremities return into the adjacent metope.
    for(int k=-1;k<=1;k++) {
        float x=k*(.8f/3);
        block(m,{x,.616f,.011f},{.162f,1.232f,.187f},BLUE_PAINT,.004f);
        for(float side:{-1.f,1.f}) {
            // The projecting ridge loses small islands of pigment at
            // ankle and shoulder height, never in the sheltered groove.
            for(int j=0;j<5;j++) {
                float h=rng.range(.021f,1.173f);
                float u=x+side*.077f, w=rng.range(.002f,.009f);
                float a=rng.range(.004f,.019f);
                for(int k=0;k<4;k++) {
                    float v=h+a*k*.53f, r=w*rng.range(.31f,1.11f);
                    float l=std::min(u,u-side*r),b=std::max(u,u-side*r);
                    slab(m,{l,v,.10487f},{b,v,.10487f},{b,v+.52f*a,.10487f},
                         {l,v+.54f*a,.10487f},.001f,LIMESTONE,.00013f,warm(.825f));
                }
            }
            // Wedge between side of fillet and bottom of the V.
            V3 a{x+side*.079f,0,.102f},b{x+side*.1333f,0,-.006f},c{x+side*.079f,0,-.032f};
            V3 v{0,1.232f,0};
            if(side<0) std::swap(b,c);
            m.tri(a,c,b,BLUE_PAINT);
            m.tri(a+v,b+v,c+v,BLUE_PAINT);
            m.quad(a,b,b+v,a+v,BLUE_PAINT);
            m.quad(b,c,c+v,b+v,BLUE_PAINT);
            m.quad(c,a,a+v,c+v,BLUE_PAINT);
            // Rounded termination of the channel under the head moulding.
            for(int i=0;i<6;i++) {
                auto pointAt=[&](int j) {
                    float ang=PI*j/12;
                    return V3{x+side*(.079f+.054f*(1-cosf(ang))),
                             1.183f+.049f*sinf(ang),.104f};
                };
                V3 d=pointAt(i),e=pointAt(i+1);
                V3 f=d-up*(d.y-1.245f),g=e-up*(e.y-1.245f);
                if(side<0) {std::swap(d,e);std::swap(f,g);}
                slab(m,d,e,g,f,.125f,BLUE_PAINT,.0003f);
            }
        }
    }
    block(m,{0,1.277f,.007f},{.832f,.094f,.228f},BLUE_PAINT,.007f);
    mould(m,-.419f,.419f,1.323f,0,
         {{0,.115f},{.029f,.147f},{.077f,.157f},{.096f,.154f},{.096f,-.141f},{0,-.141f}},BLUE_PAINT);
    block(m,{0,-.17f,.077f},{.841f,.071f,.148f},BLUE_PAINT,.004f);
    for(int j=0;j<6;j++) lathe(m,{(j-2.5f)*.136f,-.34f,.078f},
        {{0,.041f},{.008f,.049f},{.038f,.049f},{.13f,.036f},{.14f,.038f}},MARBLE,16,warm(.98f,.934f));
    return m;
}

Mesh mutule() {
    Mesh m;
    block(m,{0,-.039f,.494f},{.823f,.078f,.583f},BLUE_PAINT,.008f);
    for(int j=0;j<6;j++) for(int k=0;k<3;k++) {
        float z=.307f+.184f*k;
        lathe(m,{(j-2.5f)*.136f,-.157f,z},{{0,.047f},{.009f,.052f},{.016f,.052f},
                      {.074f,.043f},{.079f,.043f}},BLUE_PAINT,12,warm(.87f));
    }
    return m;
}

// Raised leaf pattern cut into a cyma. The coloured tips follow the
// moulding in depth, leaving a narrow exposed strip along each ridge.
Mesh leafCourse() {
    Mesh m;
    for(float d:{1.f,-1.f}) {
        std::vector<V3> grid;
        for(int j=0;j<10;j++) {
            float u=j/9.f;
            float half=.046f*powf(sinf(.02f+3.09f*u),.74f);
            for(int i=0;i<=4;i++) {
                float a=(i-2)*.50f;
                grid.push_back({d*(.016f+.033f*u+.012f*sinf(PI*u))+half*a,
                      .012f+.122f*u,.012f+.032f*sinf(PI*.55f*u)-.007f*a*a});
            }
        }
        sheet(m,5,10,grid,.012f,d>0?MARBLE:RED_PAINT);
    }
    return m;
}

void entablature(Sanctuary& t) {
    Rng rng(6138);
    MeshId tr[4];
    for(int i=0;i<4;i++) tr[i]=t.s.addMesh(friezeLabel,triglyph(935+i));
    MeshId mt=t.s.addMesh(friezeLabel,mutule());
    MeshId leaf=t.s.addMesh(friezeLabel,leafCourse());
    MeshId groups[9];
    for(int n=0;n<9;n++) groups[n]=t.s.addMesh(reliefLabel,relief(n));
    constexpr int cycle[]={2,1,8,6,0,7,3,5,4,1,7,8,2,3,5,6,7,1,0,4,3,5,8,6};
    for(int k=0;k<4;k++) {
        bool shortFace=k%2;
        float d=shortFace?end:flank,range=shortFace?flank:end;
        int n=shortFace?5:12;
        float pitch=(range-.4f)/n;
        float edge=range+(shortFace?.83f:-1.5f);
        float limit=range+(shortFace?0:-1.5f);
        Affine frame=rotY(PI/2*k)*translate({0,0,d});
        Mesh masonry;
        for(int i=0;i<n;i++) {
            float a=i?axis(i,n):-limit, b=i==n-1?limit:axis(i+1,n);
            for(int side=0;side<2;side++) {
                block(masonry,{(a+b)*.5f,capital+.4575f,-.375f-side*.75f},
                      {b-a,.915f,.75f},MARBLE,.012f,warm(rng.range(.82f,.968f),rng.range(.863f,.933f)));
            }
            float start=a-(shortFace&&i==0?.13f:0),stop=b+(shortFace&&i==n-1?.13f:0);
            block(masonry,{(start+stop)*.5f,taenia-.0675f,-.685f},{stop-start,.135f,1.63f},
                  MARBLE,.006f,warm(.973f,.89f));
            if(!shortFace) mould(masonry,a,b,taenia,-1.50f,
                {{-.366f,.015f},{-.245f,.015f},{0,.015f},{0,-.406f},{-.09f,-.406f},
                 {-.146f,-.334f},{-.243f,-.282f},{-.351f,-.117f}},MARBLE);
            float l=i==0?-range-.13f:a;
            float r=i==n-1?range+.13f:b;
            block(masonry,{(l+r)*.5f,taenia-.028f,.131f},{r-l,.051f,.015f},RED_PAINT,.003f);
            // Solid backing and rear course spanning the architrave.
            // Stop the backing behind the adjoining relief recess. Only
            // the compound triglyph and taenia project to the arris.
            float from=a+(shortFace&&i==0?.392f:0),to=b-(shortFace&&i==n-1?.392f:0);
            block(masonry,{(from+to)*.5f,taenia+.71f,-.946f},{to-from,1.42f,1.108f},
                  LIMESTONE,.01f,warm(rng.range(.8f,.97f)));
        }
        for(int i=0;i<=2*n;i++) {
            float x=(i-n)*pitch;
            t.put(tr[rng.index(4)],frame*translate({x,taenia,0}),warm(rng.range(.879f,1)));
            t.put(mt,frame*translate({x,geison+.013f,0}));
            if(i==2*n) continue;
            float c=x+.5f*pitch, w=pitch-.80f;
            // Flush bearing under each group and a dark red recessed slab.
            block(masonry,{c,taenia+.71f,-.253f},{w,1.42f,.279f},RED_PAINT,.006f,warm(rng.range(.87f,1)));
            block(masonry,{x,taenia+.71f,-.308f},{.8f,1.42f,.169f},MARBLE,.003f);
            block(masonry,{c,taenia+.035f,-.012f},{w,.07f,.221f},MARBLE,.005f);
            block(masonry,{c,geison-.045f,.019f},{w,.09f,.272f},RED_PAINT,.008f);
            t.put(mt,frame*translate({c,geison+.013f,0}));
            int id=cycle[(i+3*k)%24];
            t.put(groups[id],frame*translate({c,taenia+.009f,-.113f})*
                scale({((k+i/3)%2?-1:1)*(w-.041f)/1.112f,1.077f,1}));
        }
        for(int i=0;i<2*n;i++) {
            float a=mix(-edge,edge,i/(2.f*n)), b=mix(-edge,edge,(i+1)/(2.f*n));
            float c=(a+b)*.5f;
            // Blue mutules and eighteen pendant guttae cut back into the
            // red soffit. The front is a cyma over a deep drip.
            block(masonry,{c,geison+.054f,-.388f},{b-a,.108f,2.224f},RED_PAINT,.005f);
            block(masonry,{c,geison+.284f,-.338f},{b-a,.352f,2.324f},MARBLE,.008f,
                  warm(rng.range(.884f,.975f),.93f));
            block(masonry,{c,geison+.114f,.806f},{b-a,.067f,.081f},MARBLE,.004f);
            mould(masonry,a,b,geison+.45f,.80f,{{0,.018f},{.026f,.024f},{.066f,.033f},
                {.098f,.035f},{.145f,.035f},{.154f,.022f},{.154f,-.082f},{0,-.082f}},BLUE_PAINT);
            block(masonry,{c,geison+.526f,-.389f},{b-a,.142f,2.222f},MARBLE,.005f);
            block(masonry,{c,geison+.6235f,-.335f},{b-a,.053f,2.33f},MARBLE,.009f);
            int leaves=std::max(2,int((b-a)/.218f));
            for(int l=0;l<leaves;l++)
                t.put(leaf,frame*translate({mix(a,b,(l+.5f)/leaves),geison+.45f,.80f}));
        }
        if(!shortFace) for(float s:{-1.f,1.f}) {
            float a=std::min(edge*s,(range+.83f)*s), b=std::max(edge*s,(range+.83f)*s);
            block(masonry,{(a+b)/2,geison+.527f,.83f},{b-a,.15f,.024f},BLUE_PAINT,.005f);
            for(int l=0;l<11;l++)
                t.put(leaf,frame*translate({mix(a,b,(l+.5f)/11),geison+.45f,.812f}));
            block(masonry,{(a+b)/2,geison+.114f,.829f},{b-a,.067f,.035f},MARBLE,.004f);
        }
        t.make(friezeLabel,std::move(masonry),frame);
    }
}

// ---------- Raking cornice and acroteria -----------------------------------
// Carve each petal as an expanding, curved leaf. The shallow hollow on
// the painted face is edged with an unpainted raised lip.
Mesh anthemion() {
    Mesh m;
    block(m,{0,.062f,0},{.884f,.124f,.46f},MARBLE,.013f);
    block(m,{0,.149f,0},{.797f,.05f,.388f},BLUE_PAINT,.007f);
    block(m,{0,.211f,0},{.755f,.074f,.364f},MARBLE,.007f);
    for(int j=-5;j<=5;j++) {
        float angle=j*.226f, reach=1.10f-.011f*j*j;
        V3 axis{sinf(angle),cosf(angle),0},across{cosf(angle),-sinf(angle),0};
        auto q=[&](float u,float r,float f) {
            float w=(.01f+.102f*powf(u,.83f))*sqrtf(saturate((1.014f-u)*11));
            return V3{0,.254f,.038f}+axis*(u*reach)+across*(r*w+angle*.17f*u*(1-u))+
                   V3{0,0,.047f*u*u+.027f*r*r+f};
        };
        std::vector<V3> grid;
        // Return the edge straight back into the body. Offsetting along
        // the curved face would throw spikes behind the narrow leaf tip.
        auto shell=[&](int i,int j) {
            float a=1.5708f*i/26;
            return q(sinf(a),.25f*(j-4),0);
        };
        V3 back{0,0,-.125f};
        for(int i=0;i<26;i++) for(int k=0;k<8;k++) {
            V3 a=shell(i,k),b=shell(i,k+1),c=shell(i+1,k+1),d=shell(i+1,k);
            m.quad(a,b,c,d,MARBLE);
            m.quad(a+back,d+back,c+back,b+back,MARBLE);
            auto edge=[&](V3 p,V3 r){m.quad(r,p,p+back,r+back,MARBLE);};
            if(i==0) edge(a,b);
            if(i==25) edge(c,d);
            if(k==0) edge(d,a);
            if(k==7) edge(b,c);
        }
        for(int i=0;i<=18;i++) for(int k=0;k<=6;k++) grid.push_back(q(.042f*i+.209f,(k-3)*.218f,.009f));
        sheet(m,7,19,grid,.019f,abs(j)>2?BLUE_PAINT:RED_PAINT);
        tube(m,{{q(.3f,0,.008f),.004f},{q(.71f,0,.011f),.009f},{q(.915f,0,.008f),.002f}},
              MARBLE,8,warm(.98f,.79f));
        for(float side:{1.f,-1.f}) {
            std::vector<Knot> lip;
            for(int i=0;i<=20;i++) lip.push_back({q(.05f*i,side,0),.013f});
            tube(m,lip,MARBLE,9);
        }
    }
    for(float side:{1.f,-1.f}) {
        std::vector<Knot> stem,edging;
        for(int j=0;j<=54;j++) {
            float a=j*.20f-PI, r=.236f*expf(-.165f*(a+PI));
            V3 p{side*(.235f+r*cosf(a)),.408f+r*sinf(a),.116f};
            stem.push_back({p,(j<29?.056f:.036f)});
            edging.push_back({p+V3{0,0,j<29?.048f:.032f},.013f});
        }
        tube(m,stem,MARBLE,11);
        tube(m,edging,RED_PAINT,8);
        boss(m,{.24f*side,.406f,.15f},.043f,GOLD);
    }
    for(int i=-2;i<=2;i++) {
        float a=i*.197f;
        tube(m,{{{.041f*i,.22f,.151f},.019f},
            {{.122f*sinf(a),.375f,.122f},.039f},
            {{.356f*sinf(a),.636f*cosf(a),.084f},.009f}},MARBLE,10);
    }
    return m;
}

void pediments(Sanctuary& t) {
    Mesh g;
    constexpr float rake=halfSpan;
    Rng rng(89903);
    // Blue tympanum in five horizontal courses, all joints backed.
    for(int j=0;j<5;j++) {
        float a=j*rise/5, b=(j+1)*rise/5, h=(a+b)/2;
        float w=rake-a/.30f;
        int n=2*(5-j);
        for(int i=0;i<n;i++) {
            float l=mix(-w,w,i/float(n)), r=l+2*w/n;
            float x0=l, x1=r;
            if(i==0) x0+=rake/5-.003f;
            if(i==n-1) x1-=rake/5-.003f;
            slab(g,{l,a,0},{r,a,0},{x1,b,0},{x0,b,0},.981f,BLUE_PAINT,.001f,
                 warm(rng.range(.7f,.83f)));
        }
        float r=w-1.05f;
        if(r>.01f) block(g,{0,h,-.65f},{2*r,b-a,.85f},LIMESTONE,0);
    }
    // Raking courses meet on a plumb mitre, leaving the entire clear
    // triangle and the front 1.24 m of bearing free of trim.
    for(float d:{-1.f,1.f}) {
        for(int j=0;j<9;j++) {
            float l=d*j*10.664f/9,r=d*(j+1)*10.664f/9;
            if(l>r) std::swap(l,r);
            auto run=[&](float y0,float y1,float z,float depth,Mat mat,float cut) {
                slab(g,{l,soffit(l)+y0,z},{r,soffit(r)+y0,z},
                      {r,soffit(r)+y1,z},{l,soffit(l)+y1,z},depth,mat,cut);
            };
            run(0,.235f,1.235f,2.242f,MARBLE,.009f);
            run(.235f,.286f,1.25f,2.263f,RED_PAINT,.006f);
            run(.286f,.428f,1.256f,.534f,BLUE_PAINT,.006f);
            run(.286f,.342f,.722f,1.729f,MARBLE,.006f);
            run(.428f,.516f,1.285f,.563f,MARBLE,.007f);
            run(.342f,.376f,.722f,1.736f,TERRACOTTA,.005f);
            run(.007f,.036f,1.24f,.021f,RED_PAINT,.003f);
            for(int i=0;i<6;i++) {
                float x=mix(l,r,(i+.5f)/6.f);
                V3 p{x,soffit(x)+.355f,1.260f};
                for(int k=0;k<6;k++) {
                    float a=TAU*k/6;
                    V3 axis{cosf(a),sinf(a)-d*.3f*cosf(a),0};
                    tube(g,{{p+axis*.007f,.007f},{p+axis*.039f,.015f},
                        {p+axis*.059f,.006f}},MARBLE,7);
                }
                boss(g,p+V3{0,0,.009f},.019f,GOLD);
            }
        }
    }
    // Level seats above ridge and at both eaves return into the coping.
    block(g,{0,rise+.516f,.927f},{.945f,.331f,.686f},MARBLE,.014f);
    for(float d:{1.f,-1.f}) {
        block(g,{10.176f*d,.520f,.964f},{.755f,.289f,.566f},MARBLE,.011f);
        block(g,{10.176f*d,.64f,.964f},{.797f,.076f,.597f},RED_PAINT,.009f);
    }
    MeshId back=t.s.addMesh(gableLabel,std::move(g)), fin=t.s.addMesh(plantLabel,anthemion());
    for(bool endEast:{false,true}) {
        Affine pose=pediment(endEast)*translate({0,0,-depth/2});
        pose.p=pose.p-centre;
        t.put(back,pose);
        t.put(fin,pose*translate({0,rise+.6815f,.931f}));
        for(float d:{-1.f,1.f})
            t.put(fin,pose*translate({d*10.176f,.678f,.966f})*rotY(d*.52f)*scale(.763f));
    }
}

// ---------- Timber roof -----------------------------------------------------
// Keep grain along local Y, even for the long continuous side purlins.
struct Carpentry {
    Sanctuary& temple;
    Rng seed{57201};
    std::map<std::tuple<float,float,float,Mat>,MeshId> stock;
    void cut(Affine pose,float x,float y,float z,Mat mat=WOOD) {
        auto key=std::make_tuple(x,y,z,mat);
        auto it=stock.find(key);
        if(it==stock.end()) {
            Mesh m;
            block(m,{},V3{x,y,z},mat,.006f);
            it=stock.emplace(key,temple.s.addMesh(frameLabel,std::move(m))).first;
        }
        temple.put(it->second,pose,warm(seed.range(.80f,1)));
    }
    void beamX(V3 p,float length,float h,float w,Mat mat=WOOD) {
        cut(translate(p)*rotZ(-PI/2),h,length,w,mat);
    }
    void brace(V3 a,V3 b,float x,float z) {
        V3 y=normalize(b-a);
        cut({{1,0,0},y,cross({1,0,0},y),(a+b)*.5f},x,length(b-a),z);
    }
};
constexpr float pitched(float z){ return 16.45f-.3f*z; }
constexpr float eave=10.67f, boardEnd=22.43f;
void frame(Sanctuary& t) {
    Carpentry c{t,Rng(57201),{}};
    for(float side:{-1.f,1.f}) {
        // Rest on the internal ledge of the frieze.
        c.beamX({0,11.325f,side*8.192f},44.86f,.59f,.338f,DARK_WOOD);
        Mesh cornice;
        // The stone drip of the long side carries the ends of the boards.
        for(int j=0;j<24;j++) {
            float a=mix(-boardEnd,boardEnd,j/24.f),b=mix(-boardEnd,boardEnd,(j+1)/24.f);
            mould(cornice,a,b,sill,0,{{0,10.617f},{.052f,10.629f},{.111f,10.601f},
                  {.155f,10.602f},{.392f,9.812f},{0,9.812f}},MARBLE,warm(.94f));
        }
        t.make(frameLabel,std::move(cornice),rotY(side<0?PI:0));
    }
    Mesh pins;
    for(int i=-6;i<=6;i++) {
        float x=clamp(i*bay,-22.11f,22.11f);
        c.cut(translate({x,11.864f,0})*rotX(PI/2),.428f,16.68f,.488f,DARK_WOOD);
        for(float z:{-8.2f,-naos,-2.835f,0.f,2.835f,naos,8.2f}) {
            float foot=12.108f, top=pitched(fabsf(z))-.22f-.355f;
            c.cut(translate({x,(foot+top)*.5f,z}),.32f,top-foot,.301f);
            // Shouldered block, oblique braces and a projecting dowel.
            c.cut(translate({x,foot+.072f,z}),.381f,.144f,.536f,DARK_WOOD);
            for(float side:{-1.f,1.f}) {
                if (fabsf(z)<8)
                    c.brace({x,top-1.07f,z+side*.11f},{x,top+.013f,z+.97f*side},.191f,.174f);
                V3 p{x+side*.151f,top-.142f,z};
                post(pins,p,p+V3{side*.032f,0,0},.038f,.036f,WOOD,12,.003f);
                block(pins,{x+side*.161f,top-.031f,z},{.025f,.392f,.123f},IRON,.003f);
                for(float h:{.073f,-.14f}) post(pins,p+up*(h+.142f),p+up*(h+.142f)+V3{side*.041f,0,0},
                   .027f,.025f,BRONZE,10,.004f);
                V3 ankle{x+side*.180f,foot+.034f,z};
                block(pins,ankle,{.041f,.342f,.091f},IRON,.004f);
                for(float h:{-.106f,.059f}) post(pins,ankle+up*h,ankle+up*h+V3{side*.046f,0,0},
                   .022f,.019f,BRONZE,12,.003f);
            }
        }
    }
    t.make(frameLabel,std::move(pins));
    for(float z:{-8.2f,-naos,-2.835f,0.f,2.835f,naos,8.2f}) {
        for(int i=0;i<6;i++) {
            float a=clamp((i-3)*(bay*2),-boardEnd,boardEnd);
            float b=clamp((i-2)*(bay*2),-boardEnd,boardEnd);
            c.beamX({(a+b)/2,pitched(fabsf(z))-.22f-.1775f,z},b-a,.355f,.29f,DARK_WOOD);
        }
    }
    for(float side:{-1.f,1.f}) {
        for(int i=-34;i<=34;i++) {
            float x=i*(bay/6);
            float z=4.93f;
            c.cut(translate({x,pitched(z)-.11f,side*z})*
                  rotX(side*(PI/2+atanf(.3f))),.159f,2*z*sqrtf(1.09f),.211f);
        }
        for(int i=0;i<42;i++) {
            float z=(i+.5f)*eave/42;
            for(int k=0;k<6;k++) {
                float a=clamp((k-3)*bay*2,-boardEnd,boardEnd);
                float b=clamp((k-2)*bay*2,-boardEnd,boardEnd);
                if(t.section&&a>=0) continue;
                c.cut(translate({(a+b)/2,pitched(z)+.034f,side*z})*
                     rotX(side*atanf(.3f))*rotZ(-PI/2),
                     .067f,b-a,eave*sqrtf(1.09f)/42.f);
            }
        }
    }
}

// Longitudinal lap and slightly curved raised edges carry water away from
// the butt joint. The separate cover bears on both neighbouring pan rims.
constexpr float tilePitch=48.30f/90;
constexpr float fall=10.675f/18;
Mesh tile(bool cover,bool first,bool last) {
    Mesh m;
    std::vector<V3> surface;
    int n=cover?17:15;
    float foot=fall+(last?.145f:.055f);
    for(float u:{1.f,.973f,.86f,.14f,0.f}) for(int i=0;i<n;i++) {
        float q=i*2.f/(n-1)-1;
        float x,z=foot*u,h;
        float step=(last?.041f:.044f)*u;
        if(cover) {
            float r=.113f+.036f*u;
            x=q*r;
            h=.014f+.124f*(1-powf(fabsf(q),1.44f))+.003f*u;
        } else {
            x=q*(tilePitch*.495f-.003f*(1-u));
            h=.008f*q*q+.061f*powf(fabsf(q),12.f);
        }
        float bevel=u==1?.004f:0;
        surface.push_back({x,step+h-bevel,z});
    }
    sheet(m,n,5,surface,cover?.024f:.035f,TERRACOTTA);
    if(cover&&last) {
        std::vector<V3> rib;
        for(float r:{.928f,.955f,.987f}) for(int i=0;i<n;i++) {
            float q=2.f*i/(n-1)-1;
            rib.push_back({q*(.116f+.036f*r),.041f*r+.019f+.124f*(1-powf(fabsf(q),1.44f))
                  +.003f*r,foot*r});
        }
        sheet(m,n,3,rib,.011f,CERAMIC);
    }
    if(!cover&&first) block(m,{0,-.025f,.036f},{tilePitch-.071f,.041f,.058f},TERRACOTTA,.006f);
    return m;
}

Mesh ridgeCap() {
    Mesh m;
    std::vector<V3> surface;
    for(float u:{0.f,.06f,.799f,.86f,.91f,.97f,1.f}) {
        for(int i=0;i<=24;i++) {
            float a=(i-12)*.138f;
            float r=.275f+.047f*u+(u==.97f?.012f:0);
            surface.push_back({u*.674f,r*cosf(a),r*sinf(a)});
        }
    }
    sheet(m,25,7,surface,.032f,TERRACOTTA);
    return m;
}

void roofing(Sanctuary& t) {
    MeshId tiles[3][2];
    Rng rng(90372);
    for(int i=0;i<3;i++) for(int k=0;k<2;k++)
        tiles[i][k]=t.s.addMesh(tileLabel,tile(k,i==0,i==2));
    auto fired=[&](float tone) {
        return tint({tone,rng.range(.74f,1),rng.range(.62f,1)});
    };
    for(float side:{1.f,-1.f}) {
        Affine plane=translate({0,pitched(0)+.106f,0})*rotY(side<0?PI:0)*rotX(atanf(.3f));
        for(int i=0;i<18;i++) {
            float batch=rng.range(.887f,1);
            for(int j=0;j<=90;j++) {
                float x=(j-45)*tilePitch;
                for(int k=0;k<2;k++) {
                    if(!k&&j==90) continue;
                    if(k&&(j==90||j==0)) continue;
                    float u=x+(k?0:.5f*tilePitch);
                    if(t.section&&side*u>0) continue;
                    float tone=k?rng.range(.85f,1):batch*rng.range(.818f,1);
                    auto id=tiles[i==17?2:i==0?0:1][k];
                    t.put(id,plane*translate({u,0,i*fall*sqrtf(1.09f)}),fired(tone));
                }
            }
        }
    }
    MeshId ridge=t.s.addMesh(tileLabel,ridgeCap());
    Mesh bed;
    mould(bed,0,.591f,0,0,{{-.102f,.239f},{.036f,.277f},{.114f,.211f},
        {.154f,0},{.114f,-.211f},{.036f,-.277f},{-.102f,-.239f},{-.038f,0}},
        TERRACOTTA,warm(.694f));
    MeshId bedding=t.s.addMesh(tileLabel,std::move(bed));
    for(int i=-41;i<41;i++) {
        if(t.section&&i>=0) continue;
        t.put(ridge,translate({i*.59f,16.572f,0}),fired(rng.range(.871f,1)));
        t.put(bedding,translate({i*.59f,16.572f,0}));
    }
}

void cameras(Sanctuary& t) {
    t.view("platform-face",{48,3.92f,0},{24,1.736f,0},31);
    t.view("platform-oblique",{36,4.61f,17},{22,1,6},31);
    t.view("platform-join",{24.9f,2.14f,12.14f},{23,.976f,9.69f},26);
    t.view("platform-detail",{25.21f,1.314f,1.17f},{24.40f,.835f,.68f},40);
    t.view("order-face",{46,5.69f,0},{23,6,0},35);
    t.view("order-oblique",{29,4.76f,24},{11,5.6f,8},35);
    t.view("order-join",{22.38f,8.89f,11.945f},{19.54f,9.687f,9.18f},33);
    t.view("order-detail",{21,3.31f,10.99f},{19.98f,2.937f,9.705f},29);
    t.view("frieze-face",{13,11.25f,22.66f},{13,11.25f,9.85f},19);
    t.view("frieze-oblique",{27,10.18f,14.14f},{23.27f,11.386f,9.51f},35);
    t.view("frieze-join",{20.4f,9.63f,12.389f},{19.55f,11.087f,10.01f},32);
    t.view("frieze-detail",{19.23f,11.421f,11.55f},{19.543f,12.409f,10.421f},28);
    t.view("relief-face",{11.725f,11.76f,13.48f},{11.725f,11.76f,9.846f},29);
    t.view("relief-oblique",{12.003f,11.56f,11.782f},{10.754f,11.709f,9.89f},36);
    t.view("relief-join",{16.575f,11.308f,11.466f},{16.609f,11.627f,9.859f},49);
    t.view("relief-detail",{14.92f,11.71f,10.863f},{14.617f,11.882f,9.818f},34);
    t.view("relief-horses",{1.956f,11.707f,13.89f},{1.956f,11.707f,9.806f},26);
    t.view("relief-procession",{21.51f,11.682f,13.829f},{21.51f,11.682f,9.849f},28);
    t.view("relief-race",{18.566f,11.693f,12.662f},{18.566f,11.693f,9.913f},34);
    t.view("relief-dancers",{8.801f,11.682f,12.466f},{8.801f,11.703f,9.85f},34);
    t.view("gable-face",{41,14.514f,0},{24,14.514f,0},40);
    t.view("gable-oblique",{40,11.944f,15.04f},{23.699f,14.107f,0},30);
    t.view("gable-join",{29.112f,14.683f,8.078f},{24.05f,13.345f,7.341f},26);
    t.view("gable-detail",{25.895f,15.556f,2.514f},{24.558f,15.631f,2.029f},27);
    t.view("palmette-face",{28.1f,17.594f,0},{24.438f,17.48f,0},29);
    t.view("palmette-oblique",{26.060f,17.186f,2.478f},{24.348f,17.378f,0},37);
    t.view("palmette-join",{26.206f,14.13f,12.676f},{24.313f,13.814f,10.088f},38);
    t.view("palmette-detail",{25.626f,17.634f,.25f},{24.367f,17.37f,.07f},27);
    t.view("naos-face",{31,4.67f,0},{15.488f,5.781f,0},44);
    t.view("naos-oblique",{21.43f,3.24f,7.388f},{8.265f,4.83f,7.023f},47);
    t.view("naos-join",{21.768f,8.007f,4.382f},{19.226f,9.326f,5.109f},47);
    t.view("naos-detail",{18.424f,2.56f,7.742f},{17.164f,2.05f,6.228f},37);
    t.view("naos-inner",{4.3f,5.4f,1.01f},{-12.75f,3.28f,0},41);
    t.view("naos-ledge",{-10.324f,3.08f,1.631f},{-14.426f,2.196f,0},35);
    t.view("naos-doorway",{47.678f,4.51f,2.047f},{15.591f,5.64f,.028f},31);
    t.view("naos-shade",{20.168f,4.179f,-.184f},{14.584f,4.977f,.026f},81);
    t.view("door-face",{24.24f,4.418f,0},{15.253f,4.935f,0},56);
    t.view("door-oblique",{18.38f,3.264f,2.864f},{14.842f,3.226f,.863f},60);
    t.view("door-join",{16.136f,1.92f,1.21f},{15.086f,1.34f,1.68f},33);
    t.view("door-detail",{15.151f,2.634f,.041f},{14.038f,2.388f,1.042f},37);
    t.view("frame-face",{29.971f,29.607f,13.833f},{11.125f,13.975f,0},49);
    t.view("frame-oblique",{19.365f,18.803f,11.906f},{7.83f,13.849f,2.948f},34);
    t.view("frame-join",{15.167f,15.034f,1.758f},{11.918f,12.661f,5.726f},39);
    t.view("frame-detail",{12.862f,14.052f,4.599f},{11.723f,14.132f,5.667f},35);
    t.view("tiles-face",{.032f,41.271f,32.847f},{0,14.755f,0},45);
    t.view("tiles-oblique",{28.002f,22.81f,19.244f},{14.543f,14.823f,5.82f},32);
    t.view("tiles-join",{19.235f,14.783f,12.826f},{18.564f,13.401f,10.478f},30);
    t.view("tiles-detail",{15.279f,17.714f,1.726f},{14.588f,16.673f,.226f},31);
    t.view("frieze-rider",{14.475f,11.753f,12.735f},{14.666f,11.73f,9.831f},32);
    t.view("frieze-wear",{19.292f,11.353f,10.518f},{19.519f,11.34f,9.954f},32);
    t.view("frieze-libation",{21.077f,11.717f,13.512f},{22.47f,11.707f,9.85f},27);
    t.view("frieze-leaf",{17.955f,12.968f,11.438f},{17.575f,12.992f,10.635f},21);
}

void build(World& w) {
    const char* cut=std::getenv("POLIS_TEMPLE_SECTION");
    Sanctuary t(w,cut&&std::string_view(cut)=="1");
    platform(t);
    peristyle(t);
    chamber(t);
    gate(t);
    entablature(t);
    pediments(t);
    frame(t);
    roofing(t);
    cameras(t);
}
const WorldModule module{"temple",35,build};
} // namespace
} // namespace polis::temple
