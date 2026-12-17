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
    int section;
    explicit Sanctuary(World& v,int cut):w(v),s(v.s),section(cut){}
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
                float fade=red?(.051f+.044f*cosf(.8f*(lo+hi))+.05f*sinf(y*1.55f)):0;
                Tint coat=red?tint((V3{.755f,.107f,.054f}+V3{.57f,.319f,.188f}*fade)*rng.range(.94f,1)):warm(rng.range(.81f,1));
                block(m,{.5f*(hi+lo),y+.5f*h,0},{hi-lo,h,depth+projection},red?PLASTER:mat,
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
        // Spalled edges above the projecting stone base. The coloured skin
        // thins and flakes along loose, branching lines, exposing lime.
        Rng loss(113+int((frame.p.x+frame.p.z)*10+400));
        for(int i=0;i<int((b-a)*3.6f);i++) {
            float x=loss.range(a+.17f,b-.17f);
            float y=loss.chance(.65f)?1.268f:loss.range(1.27f,5.82f);
            float angle=loss.range(-.65f,.65f), size=loss.range(.001f,.0093f);
            int steps=5+loss.index(14);
            for(int j=0;j<steps;j++) {
                float w=size*(1-j*.94f/steps)*loss.range(.46f,1.4f);
                float v=loss.range(.004f,.031f), u=v*angle+loss.range(-.011f,.011f);
                float z=.5f*depth+.00072f;
                if(x<a+.02f||x>b-.02f) break;
                if(loss.chance(.85f))
                    slab(m,{x-w,y,z},{x+w,y,z},{x+u+.4f*w,y+v,z},{x+u-.78f*w,y+v,z},
                         .001f,LIMESTONE,0,warm(loss.range(.64f,1),.88f));
                x+=u; y+=v;
                angle=angle*.83f+loss.range(-.41f,.41f);
            }
        }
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
// A dedication for a safe return. The carved ship occupies a round
// blue field set into the west wall. All parts of the carving return to
// that field. Front positions below are measured from the plaster.
void dedication(Sanctuary& t) {
    Affine west=translate({-14.87f,floorY+4.84f,0})*east;
    Mesh ground,front;
    lathe(ground,{},{{-.057f,2.89f},{.069f,2.89f},{.124f,2.834f},
        {.182f,2.785f},{.182f,2.544f},{.104f,2.514f},{.104f,.034f}},MARBLE,120);
    lathe(ground,{},{{.101f,2.541f},{.131f,2.541f}},BLUE_PAINT,112);
    lathe(ground,{},{{.169f,2.804f},{.214f,2.781f},{.228f,2.755f},
          {.207f,2.73f},{.196f,2.595f},{.222f,2.562f},{.217f,2.531f},
          {.124f,2.47f},{.109f,2.529f},{.169f,2.804f}},BRONZE,120);
    t.make(chamberLabel,std::move(ground),west*rotX(PI*.5f));
    // Pairs of chased leaves between the gilded heads of the cramps.
    Mesh sprig;
    for(float s:{1.f,-1.f}) {
        std::vector<V3> leaf;
        for(int j=0;j<=12;j++) for(int k=-2;k<=2;k++) {
            float u=j/12.f,v=k*.5f,m=sinf(PI*u),w=.047f*(.075f+m)*v;
            leaf.push_back({-.19f+.361f*u,2.663f+s*.054f*u+w,
                   .212f+.053f*m-.017f*fabsf(v)-.004f*u});
        }
        sheet(sprig,5,13,leaf,.029f,GOLD);
    }
    ellipsoid(sprig,{-.169f,2.667f,.212f},{.042f,.043f,.04f},GOLD);
    MeshId wreath=t.s.addMesh(chamberLabel,std::move(sprig));
    for(int i=0;i<44;i++) t.put(wreath,west*rotZ(TAU*i/44));
    // Two stepped corbels seat the lower rim. Bronze straps with
    // upset iron pins through their eyes retain it against the masonry.
    for(float sign:{-1.f,1.f}) {
        Mesh clamp;
        block(clamp,{0,2.974f,.119f},{.117f,.164f,.325f},BRONZE,.014f);
        block(clamp,{0,2.827f,.261f},{.122f,.239f,.059f},BRONZE,.011f);
        block(clamp,{0,2.753f,.223f},{.112f,.078f,.063f},BRONZE,.011f);
        post(clamp,{0,2.977f,-.21f},{0,2.977f,.297f},.028f,.045f,IRON,12);
        ellipsoid(clamp,{0,2.977f,.295f},{.043f,.041f,.015f},BRONZE);
        post(clamp,{0,2.75f,.153f},{0,2.75f,.306f},.016f,.033f,GOLD,10);
        t.make(chamberLabel,std::move(clamp),west*rotZ(PI*.5f*sign));
        float x=1.555f*sign;
        for(int i=0;i<4;i++) {
            float depth=.104f+.058f*i;
            block(front,{x,-2.89f+.081f*i,depth*.5f-.009f},
                 {.335f+.043f*i,.081f,depth},i==2?BLUE_PAINT:MARBLE,.007f);
        }
        for(int i=0;i<12;i++) {
            float l=x-.249f+.0415f*i,r=l+.0415f;
            auto top=[](float u){return -sqrtf(2.88f*2.88f-u*u);};
            slab(front,{l,-2.609f,.252f},{r,-2.609f,.252f},{r,top(r),.252f},
                 {l,top(l),.252f},.256f,MARBLE,0);
        }
    }
    // Raked stem with a curled terminal, flaring sheer and a high stern.
    // Each strake has a sprung top lip. The keel rests in a scroll of water.
    for(int j=0;j<4;j++) {
        std::vector<V3> band;
        for(int i=0;i<=50;i++) for(int l=0;l<5;l++) {
            float a=i/25.f-1,v=l*.25f,u=(j+v)*.25f;
            float x=a*(1.56f+.45f*u);
            float y=-1.168f+u*.584f+powf(a,4)*(.48f+u*.159f-.133f*a);
            band.push_back({x,y,.287f+.117f*sinf(u*2.37f)-.09f*a*a+.029f*v});
        }
        // Return each board to the blue field including the exposed ends.
        for(int i=0;i<50;i++) {
            auto pt=[&](int k,int l){
                auto q=band[(i+k)*5+std::min(4,l)];
                if(l==6) q=band[(i+k)*5];
                if(l>=5) q.z=.112f;
                return q;
            };
            for(int l=0;l<7;l++) {
                int n=(l+1)%7;
                front.quad(pt(0,l),pt(1,l),pt(1,n),pt(0,n),
                           j==3?RED_PAINT:OCHRE,warm(.79f+j*.066f));
                if(l>0&&l<6) {
                    if(!i) front.tri(pt(0,0),pt(0,l),pt(0,n),OCHRE);
                    if(i==49) front.tri(pt(1,0),pt(1,n),pt(1,l),OCHRE);
                }
            }
        }
    }
    tube(front,{{{-1.434f,-.875f,.21f},.115f},{{-1.788f,-.492f,.231f},.113f},
        {{-2.005f,.049f,.225f},.082f},{{-2.087f,.43f,.211f},.071f},
        {{-2.063f,.617f,.20f},.06f},{{-1.95f,.721f,.20f},.068f},
        {{-1.83f,.693f,.22f},.071f},{{-1.722f,.566f,.21f},.021f}},BRONZE,18);
    tube(front,{{{1.411f,-.943f,.221f},.079f},{{1.797f,-.555f,.248f},.127f},
          {{1.958f,-.159f,.219f},.106f},{{2.051f,.29f,.214f},.086f},
          {{2.034f,.571f,.192f},.06f},{{1.979f,.638f,.168f},.032f}},GOLD,18);
    ellipsoid(front,{1.633f,-.502f,.348f},{.223f,.099f,.062f},MARBLE,32);
    ellipsoid(front,{1.677f,-.502f,.398f},{.061f,.061f,.037f},BLUE_PAINT,24);
    ellipsoid(front,{1.687f,-.502f,.428f},{.025f,.026f,.023f},IRON);
    post(front,{-.147f,-.55f,.175f},{-.057f,1.975f,.172f},.078f,.046f,BRONZE);
    post(front,{-1.477f,1.397f,.239f},{1.537f,1.196f,.229f},.044f,.039f,BRONZE);
    for(float s:{-1.f,1.f})
        tube(front,{{{-.059f,1.887f,.164f},.024f},{{s*.971f,.573f,.173f},.019f},
               {{s*1.689f,-.253f,.169f},.024f}},OCHRE);
    // High relief sail, taut at the yard and filling out at its foot.
    auto canvas=[](float x,float h) {
        float a=1-x*x,b=sinf(PI*h);
        return V3{x*(1.49f-.137f*h+.14f*b)+.09f*b,
              mix(-.314f+.381f*a+.11f*x,1.293f-.093f*x,h),
              .242f+b*(.083f+.21f*a+.033f*cosf(x*22))};
    };
    std::vector<V3> sail;
    for(int j=0;j<=24;j++) for(int i=0;i<=56;i++)
        sail.push_back(canvas(i/28.f-1,j/24.f));
    sheet(front,57,25,sail,.128f,MARBLE,warm(.997f,.925f));
    for(int j=-3;j<=3;j++) {
        std::vector<Knot> line;
        for(int i=0;i<=24;i++) line.push_back({canvas(j*.316f,i/24.f),.014f});
        tube(front,line,OCHRE);
    }
    for(int j=0;j<=9;j++) {
        float x=-1.282f+.251f*j,y=-.67f+.115f*x*x;
        V3 p{x,y,.453f-.029f*x*x},r{.474f,-.945f,-.214f};
        post(front,p,p+r,.021f,.028f,BRONZE,10);
        post(front,p+r*.65f,p+r,.045f,.067f,GOLD,10);
        ellipsoid(front,p,{.06f,.062f,.044f},GOLD);
    }
    for(int j=0;j<2;j++) for(int i=-3+j;i<=3-j;i++) {
        std::vector<Knot> wave;
        for(int k=0;k<=21;k++) {
            float u=k/21.f;
            wave.push_back({{i*.446f-.13f+.34f*u+.114f*sinf(PI*u*2),
              -1.738f-j*.32f+.096f*i*i*.31f+.097f*cosf(PI*u*2),.162f},.066f-.037f*u});
        }
        tube(front,wave,MARBLE);
    }
    t.make(chamberLabel,std::move(front),west);
}

// Red ware with an open mouth, dark slip, contrasting body band and
// loop handles. One small jug accompanies the phiale on the table.
Mesh vessels(bool jar) {
    Mesh m;
    lathe(m,{},{{0,.115f},{.012f,.13f},{.033f,.121f},{.047f,.082f},{.075f,.087f},
        {.17f,.148f},{.314f,.199f},{.41f,.207f},{.465f,.18f},{.507f,.111f},
        {.53f,.085f},{.608f,.08f},{.652f,.095f},{.659f,.109f},{.679f,.112f},
        {.692f,.099f},{.692f,.09f},{.653f,.081f},{.606f,.068f},{.523f,.071f},
        {.485f,.114f},{.428f,.179f},{.353f,.188f},{.233f,.157f},
        {.128f,.092f},{.104f,.031f}},CERAMIC,48);
    lathe(m,{},{{.31f,.199f},{.348f,.205f},{.41f,.209f},{.433f,.198f},
        {.433f,.194f},{.312f,.193f},{.31f,.199f}},CERAMIC,48,0x1b131b);
    for(int j=0;j<23;j++) {
        float a=TAU*j/23;
        ellipsoid(m,{.206f*cosf(a),.377f,.206f*sinf(a)},{.013f,.036f,.013f},OCHRE,8,5);
    }
    for(float s:{1.f,-1.f}) {
        tube(m,{{{s*.146f,.477f,0},.035f},{{s*.206f,.525f,0},.025f},
            {{s*.221f,.583f,0},.022f},{{s*.2f,.64f,0},.023f},
            {{s*.153f,.66f,0},.024f},{{s*.083f,.651f,0},.03f}},CERAMIC,14,0x21151b);
        if(!jar) break;
    }
    return m;
}

// Fillets knotted through laurel crowns, left on the inside of the
// chamber. The twigs bear on the peg behind its broad retaining lip.
void fillets(Sanctuary& t) {
    for(int j=0;j<6;j++) {
        Rng rng(188+j);
        Mesh m,hook;
        lathe(hook,{},{{-.102f,.044f},{.007f,.044f},{.009f,.072f},
            {.013f,.079f},{.019f,.082f},{.023f,.081f},{.028f,.076f},
            {.029f,.048f},{.033f,.041f},{.043f,.036f},{.057f,.033f},
            {.122f,.033f},{.139f,.035f},{.148f,.043f},{.156f,.056f},
            {.161f,.062f},{.166f,.063f},{.171f,.061f},{.173f,.055f},
            {.176f,.051f},{.181f,.05f},{.189f,.041f},{.198f,.028f},
            {.202f,.02f},{.205f,.009f},{.205f,0}},BRONZE,40);
        lathe(hook,{},{{.169f,.058f},{.173f,.061f},{.176f,.06f},{.18f,.053f},
            {.178f,.048f},{.17f,.049f},{.169f,.058f}},GOLD,40);
        append(m,hook,rotX(PI*.5f));
        float r=rng.range(.292f,.386f);
        auto pt=[&](float a,float lift=0.f) {
            float w=r+.007f*sinf(a*7)+lift;
            return V3{sinf(a)*w,w*cosf(a)+.048f-r,.094f+.009f*sinf(5*a)};
        };
        for(int n=0;n<3;n++) {
            std::vector<Knot> stem;
            for(int i=0;i<136;i++) {
                float a=TAU*i/136, b=a*12+TAU*n/3;
                stem.push_back({pt(a,.012f*cosf(b))+V3{0,0,.012f*sinf(b)},.01f});
            }
            stem.push_back(stem.front());
            tube(m,stem,WOOD,8);
        }
        for(int i=0;i<90;i++) {
            float a=TAU*i/90,d=i%2?1.f:-1.f,h=rng.range(.047f,.093f);
            if(fabsf(sinf(a))<.099f||fabsf(fabsf(a-PI)-PI*.5f)<.051f) continue;
            float size=rng.range(.011f,.021f), length=rng.range(.18f,.36f);
            float roll=rng.range(-.88f,.66f), curl=rng.range(-.016f,.033f);
            auto stalk=[&](float u) {
                return pt(a+u*length,d*h*u*(1.41f-.41f*u))+
                    V3{0,0,.039f*u+.022f*sinf(PI*u)+curl*u*u};
            };
            tube(m,{{stalk(0),.0036f},{stalk(.086f),.003f},{stalk(.19f),.0024f},
                {stalk(.33f),.0018f},{stalk(.52f),.0009f}},WOOD,7,0xb1a163);
            std::vector<V3> leaf;
            for(int k=0;k<=10;k++) for(int q=-2;q<=2;q++) {
                float v=k*.1f,u=.171f+.829f*v,w=size*powf(sinf(.025f+3.094f*v),.84f);
                float b=roll+.53f*u, f=q*.5f;
                V3 l=normalize(cross(stalk(u+.02f)-stalk(u-.02f),{0,0,1}));
                leaf.push_back(stalk(u)+w*(l*(f*cosf(b))+V3{0,0,f*sinf(b)-.32f*fabsf(f)}));
            }
            sheet(m,5,11,leaf,.00065f,LEAF,warm(rng.range(.58f,1)));
        }
        for(float a:{.183f,PI*.5f,PI,PI*1.5f}) {
            std::vector<Knot> tie;
            for(int k=0;k<=90;k++) {
                float u=k/90.f,turn=TAU*5.25f*u;
                tie.push_back({pt(a+(u-.5f)*.113f,.023f*cosf(turn))+V3{0,0,.023f*sinf(turn)},.0037f});
            }
            tube(m,tie,ROPE,7);
            tube(m,{{tie.back().p,.004f},{pt(a+.036f)+V3{0,0,.025f},.004f},
                {pt(a-.047f)+V3{0,0,.027f},.004f},{pt(a-.072f,.013f)+V3{0,0,.022f},.0038f},
                {pt(a-.043f,.021f)+V3{0,0,.012f},.003f}},ROPE);
        }
        V3 root=pt(PI);
        for(float sign:{1.f,-1.f}) {
            float length=rng.range(.515f,.857f);
            std::vector<V3> scarf;
            for(int i=0;i<=24;i++) for(int q=-4;q<=4;q++) {
                float v=i/24.f,u=q*.25f;
                scarf.push_back(root+V3{.039f*u+sign*(.068f*v+.025f)+.028f*sinf(6*v),
                    -length*v+.013f*u,.036f+.046f*v+.022f*sinf(9*v+sign)+.006f*cosf(4*u)});
            }
            sheet(m,9,25,scarf,.004f,FABRIC,j%2?0x183a7d:0xf6cf97);
            tube(m,{{root+V3{.036f*sign,0,-.019f},.018f},
                {root+V3{.024f*sign,.034f,.013f},.022f},
                {root+V3{-.023f*sign,.004f,.041f},.025f},
                {root+V3{-.037f*sign,-.035f,.019f},.017f}},
                FABRIC,12,j%2?0x183a7d:0xf6cf97);
        }
        float side=j%2?1.f:-1.f;
        t.make(chamberLabel,std::move(m),translate({-11.6f+(j/2)*2.15f,floorY+2.71f,
            side*(naos-.425f)})*rotY(side>0?PI:0));
    }
}

// Pomegranate skin with longitudinal ribs, a compressed base, an open
// crown with folding dry sepals and a small recessed flowering scar.
void wholeFruit(Mesh& m,V3 q,V3 axis,Rng& rng) {
    V3 u=normalize(cross(axis,{1,0,0})),v=cross(axis,u);
    int n=6+rng.index(2);
    float bias=rng.range(-.16f,.17f),angle=rng.range(-1.f,1.f);
    Tint tone=tint(V3{.99f,rng.range(.15f,.41f),rng.range(.31f,.52f)});
    auto radial=[&](float a){return u*cosf(a)+v*sinf(a);};
    std::vector<V3> skin;
    for(int i=0;i<=24;i++) for(int j=0;j<=48;j++) {
        float a=TAU*j/48,t=PI*(.012f+.924f*i/24.f);
        float y=-.082f*cosf(t)-.0041f*cosf(a*n+.36f)*sinf(t)*sinf(2*t);
        float w=(1+.048f*cosf(n*a+angle)+.019f*cosf(3*a+t))*(1-.076f*y/.08f);
        V3 p=q+axis*y+radial(a)*(.084f*powf(sinf(t),.87f)*w)+u*(bias*y*y*9.f);
        if(q.y<1.10f) p.y=std::max(p.y,.976f);
        skin.push_back(p);
    }
    sheet(m,49,25,skin,.0024f,RIND,tone);
    ellipsoid(m,q-axis*.076f,{.008f,.008f,.008f},RIND,10,6,tone);
    V3 base=q+axis*.077f+u*(bias*.054f);
    std::vector<V3> crown;
    for(int i=0;i<=9;i++) for(int j=0;j<=72;j++) {
        float a=TAU*j/72,t=i/9.f;
        float f=powf(.5f+.5f*cosf(n*a+.43f*sinf(a*3)),1.42f);
        float h=.014f+.021f*f+.005f*sinf(3*a+.5f);
        float r=.024f-.0114f*sinf(PI*t*.83f)+.014f*f*t*t;
        crown.push_back(base+axis*(h*t)+radial(a+.23f*t*t)*r);
    }
    sheet(m,73,10,crown,.0024f,RIND,0xca5127);
    ellipsoid(m,base,{.018f,.018f,.018f},RIND,14,7,0x813b25);
    for(int i=0;i<12;i++) {
        V3 p=base+radial(i*TAU/12)*.008f;
        post(m,p+.011f*axis,p+rng.range(.016f,.021f)*axis,.0015f,.0008f,WOOD,6);
    }
}

void openFruit(Mesh& m,V3 base,Rng& rng) {
    // A torn edge runs around the chambers. The white inner skin fills
    // the shell to just below the broken lip and continues into septa.
    auto ring=[](float a){return V3{cosf(a),0,sinf(a)};};
    auto height=[](float a){return .077f+.014f*sinf(3*a)+.004f*cosf(9*a)+
        .0023f*sinf(25*a+.9f)+.0013f*cosf(51*a)-.022f*powf(.5f+.5f*cosf(a-.991f),93.f);};
    auto radius=[](float a){return .086f+.004f*cosf(5*a+.41f)+.0027f*sinf(3*a);};
    std::vector<V3> rind;
    for(int i=0;i<=17;i++) for(int j=0;j<=144;j++) {
        float a=TAU*(1-j/144.f),t=i/17.f;
        float r=radius(a)*sinf(.106f+1.415f*t);
        float h=height(a)*(1-cosf(t*PI*.5f));
        rind.push_back(base+ring(a)*r+up*h);
    }
    sheet(m,145,18,rind,.006f,RIND,0xdb2b32);
    for(int i=0;i<144;i++) {
        auto p=[&](int j,float f){
            float a=TAU*j/144;
            return base+ring(a)*(radius(a)*f)+up*(.072f+(height(a)-.075f)*f*f);
        };
        V3 l=p(i,.953f),r=p(i+1,.953f),a=p(i,.85f),b=p(i+1,.85f);
        m.quad(a,b,r,l,PEEL,0xffd1a7);
        m.tri(base+up*.072f,b,a,PEEL,0xf9cd9a);
        m.quad(l,r,base+ring(TAU*(i+1)/144)*.038f+up*.017f,
            base+ring(TAU*i/144)*.038f+up*.017f,PEEL,0xf9ca98);
    }
    float edges[]{0,1.117f,2.482f,3.692f,4.921f,TAU};
    for(int c=0;c<5;c++) {
        std::vector<Knot> pith;
        for(int i=0;i<=9;i++) {
            float f=i/9.f,a=edges[c]+.153f*sinf(PI*f)+.081f*cosf(f*PI*3+c);
            float y=.072f+(height(a)-.075f)*f*f;
            pith.push_back({base+ring(a)*.077f*f+up*(y+.009f*sinf(2.3f*f)),.007f-.003f*f});
        }
        tube(m,pith,PEEL,10,0xffdcab);
        for(int row=0;row<5;row++) {
            int count=row+1;
            for(int j=0;j<count;j++) {
                if(c==0&&row>2&&j>1) continue;
                float a=mix(edges[c],edges[c+1],(j+rng.range(.39f,.68f))/count)+.082f;
                float r=.016f+row*.0119f+rng.range(-.0017f,.0017f);
                float y=.072f+(height(a)-.075f)*(r*r/.0074f);
                V3 seed=base+ring(a)*r+up*(y+rng.range(.0007f,.0046f));
                ellipsoid(m,seed,{rng.range(.0053f,.0071f),rng.range(.0069f,.0097f),.0068f},RIND,10,6,
                        tint(V3{rng.range(.63f,1),rng.range(.065f,.194f),.236f}));
            }
        }
    }
    // Narrow tongue of rind left on the torn side. Its pale inner
    // membrane carries a last unbroken pair of arils.
    std::vector<V3> flap;
    for(int j=0;j<8;j++) for(int i=0;i<=8;i++) {
        float v=j/7.f,u=(i-4)*.25f,a=.976f+u*(.204f-.071f*v);
        float y=mix(height(a)-.014f,.026f+.007f*sinf(8*u),v);
        flap.push_back(base+ring(a)*(.082f+.028f*v+.013f*sinf(PI*v))+up*y);
    }
    sheet(m,9,8,flap,.005f,RIND,0xda3132);
    ellipsoid(m,base+up*.073f,{.013f,.009f,.01f},PEEL,12,8,0xffdfa3);
    for(float a:{.847f,.99f})
        ellipsoid(m,base+ring(a)*.071f+up*.065f,{.006f,.009f,.006f},RIND,10,6,0xf92448);
}

void offerings(Sanctuary& t) {
    Affine bench=translate({-14.45f,floorY+.68f,0})*east;
    MeshId jar=t.s.addMesh(chamberLabel,vessels(true));
    for(float s:{-1.f,1.f}) for(int i=0;i<3;i++)
        t.put(jar,bench*translate({s*(2.967f+.685f*i),0,.013f})*
            rotY(.117f*i*s)*scale((i==1?1.42f:1.025f)+s*.091f));
    // Oil traces around the three lamp seats and down the marble lip.
    Mesh stain;
    Rng rng(941);
    for(int k=-1;k<=1;k++) for(int j=0;j<4;j++) {
        float u=k*.56f+rng.range(.036f,.152f);
        ellipsoid(stain,{u,.88f,.155f+rng.range(-.033f,.074f)},
            {rng.range(.022f,.072f),.0019f,rng.range(.043f,.087f)},MARBLE,16,5,0x824823);
        if(j<2) tube(stain,{{{u,.879f,.222f},.005f},{{u+.013f,.88f,.279f},.008f},
            {{u+.016f,.874f,.292f},.007f},{{u+.015f,.861f,.294f},.007f},
            {{u+.02f,.828f,.295f},.003f}},MARBLE,8,0x643515);
    }
    t.make(chamberLabel,std::move(stain),bench);
    Affine frame=translate({-10.93f,floorY,0})*east;
    Mesh m;
    for(float s:{-1.f,1.f}) {
        for(float z:{-.422f,.422f}) {
            V3 p{s*1.12f,0,z};
            lathe(m,p,{{0,.089f},{.035f,.098f},{.067f,.08f},{.082f,.054f},
                {.096f,.069f},{.122f,.071f},{.161f,.059f},{.277f,.047f},
                {.52f,.062f},{.642f,.087f},{.68f,.074f},{.71f,.089f},{.75f,.08f}},WOOD);
            block(m,p+up*.832f,{.159f,.164f,.16f},WOOD,.008f);
            post(m,p+up*.026f,p+up*.049f,.101f,.10f,BRONZE,22);
            post(m,p+up*.677f,p+up*.706f,.092f,.097f,BRONZE,22);
            post(m,p+V3{0,.827f,0},p+V3{0,.827f,copysignf(.087f,z)},.018f,.018f,BRONZE);
        }
        block(m,{s*1.12f,.832f,0},{.077f,.144f,.714f},DARK_WOOD,.007f);
        block(m,{0,.832f,s*.422f},{2.114f,.144f,.088f},WOOD,.007f);
        for(int i=-10;i<=10;i++) {
            float x=i*.094f;
            post(m,{x,.831f,s*.456f},{x,.831f,s*.473f},.026f,.022f,BRONZE,10);
        }
        block(m,{0,.945f,s*.267f},{2.649f,.062f,.534f},WOOD,.006f);
    }
    // A folded wool runner trapped under the dish. Depth increases from
    // back edge to front lip then falls free into a softly puckered hem.
    auto cloth=[](float x,int i) {
        float v=std::max(0.f,(i-22)/24.f),a=x*.42f;
        float f=.026f*sinf(15*x+v)+.011f*sinf(7*x-.5f);
        if(i<21) return V3{a,.981f,.05f*i-.50f};
        if(i==21) return V3{a,.98f,.534f};
        return V3{a*(1+.059f*v)+.058f*v*v,.968f-v*(.635f+.018f*cosf(8*x)+.027f*x),
                  .546f+v*(.066f+f*1.8f)};
    };
    for(int j=0;j<7;j++) {
        constexpr int lines[]{0,35,36,38,41,43,44,46};
        std::vector<V3> strip;
        for(int i=lines[j];i<=lines[j+1];i++)
            for(int l=0;l<=64;l++) strip.push_back(cloth(l/32.f-1,i));
        sheet(m,65,lines[j+1]-lines[j]+1,strip,.0049f,FABRIC,j%2?0xf6ae41:0x173669);
    }
    for(int i=0;i<36;i++) {
        V3 a=cloth(i/17.5f-1,46);
        tube(m,{{a,.005f},{a+V3{0,-.013f,0},.008f},{a+V3{-.008f,-.068f,.008f},.003f}},
             FABRIC,6,0xdaa451);
    }
    V3 p{0,.981f,.011f};
    lathe(m,p,{{0,.126f},{.013f,.133f},{.019f,.12f},{.035f,.207f},
        {.069f,.291f},{.11f,.331f},{.123f,.337f},{.131f,.345f},{.136f,.342f},
        {.136f,.333f},{.109f,.321f},{.069f,.271f},{.043f,.195f},
        {.026f,.103f},{.031f,.067f},{.079f,.048f},{.091f,.025f}},BRONZE,64);
    for(int i=0;i<38;i++) {
        float u=TAU*i/38;
        ellipsoid(m,p+V3{.328f*cosf(u),.111f,.328f*sinf(u)},{.011f,.011f,.011f},GOLD,9,6);
    }
    lathe(m,p,{{.041f,.218f},{.056f,.25f},{.056f,.058f},{.041f,.069f},{.041f,.218f}},CERAMIC,48,0x552131);
    // Pomegranates with lobed calyxes. Several seeds fallen from a
    // split fruit beside the dish and a ring left by a displaced jug.
    for(V3 q:{V3{-.774f,1.058f,.021f},V3{-.607f,1.058f,.061f},V3{-.731f,1.058f,-.149f},
             V3{-.91f,1.058f,-.087f},V3{-.945f,1.058f,.084f},V3{-.701f,1.191f,-.033f}}) {
        V3 axis=normalize(V3{rng.range(-.94f,.94f),.62f,rng.range(-.85f,.85f)});
        wholeFruit(m,q,axis,rng);
    }
    V3 cut{-.681f,.976f,.231f};
    openFruit(m,cut,rng);
    for(int i=0;i<26;i++)
        ellipsoid(m,{-rng.range(.461f,.924f),.981f,rng.range(.29f,.421f)},
            {.009f,.005f,.006f},RIND,10,6,0xd61f36);
    lathe(m,{.671f,.975f,.172f},{{0,.085f},{.002f,.085f},{.002f,.077f},
        {0,.077f},{0,.085f}},WOOD,27,0x713727);
    append(m,vessels(false),translate({.816f,.976f,-.112f})*rotY(.211f)*scale(.77f));
    t.make(chamberLabel,std::move(m),frame);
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
        ellipsoid(face,{j*.026f,.001f,.065f},{.0039f,.0043f,.0024f},MARBLE,8,5,0x423325);
        ellipsoid(face,{j*.058f,-.004f,-.003f},{.009f,.016f,.009f},MARBLE,12,5);
    }
    for(float y:{-.046f,-.052f}) ellipsoid(face,{0,y,.067f},{.017f,.003f,.005f},MARBLE,10,4,0xe19b76);
    Tint hair=runner?0x9d6643:0x573826;
    ellipsoid(face,{0,.036f,-.018f},{.071f,.059f,.078f},MARBLE,20,10,hair);
    if(!runner) ellipsoid(face,{0,.009f,-.085f},{.044f,.042f,.037f},MARBLE,16,8,hair);
    for(int i=0;i<17;i++) {
        float a=TAU*i/17,c=cosf(a),s=sinf(a);
        V3 q{.061f*s,.006f+.026f*c,.066f*c-.004f};
        tube(face,{{q+V3{-.012f*c,.047f,.013f*s},.009f},
           {q+V3{.003f*c,.024f,0},.016f},{q+V3{.009f*c,.01f,0},.012f},{q,.007f}},MARBLE,8,hair);
    }
    std::vector<Knot> fillet;
    for(int j=0;j<32;j++) {
        float a=TAU*j/32;
        fillet.push_back({{.074f*cosf(a),.043f+.018f*sinf(a),-.009f+.079f*sinf(a)},.006f});
    }
    fillet.push_back(fillet.front());
    tube(face,fillet,runner?BLUE_PAINT:GOLD,7);
    append(m,face,translate(p)*rotY(turn));
}

// Closed hand. The grip axis runs through the actual rein, stem or
// neighbouring wrist. Each finger turns back over it in three joints.
V3 clasp(Mesh& m,V3 elbow,V3 centre,V3 axis,float radius) {
    V3 f=normalize(axis);
    V3 d=normalize((centre-elbow)-dot(centre-elbow,f)*f);
    V3 out=normalize(cross(d,f));
    if(out.z<0) out=-out;
    V3 wrist=centre-d*(radius+.03f)-out*.009f;
    tube(m,{{wrist,.018f},{wrist+.012f*d,.024f},
           {centre-d*(radius+.008f)-out*.006f,.021f}},MARBLE,15);
    // Pad at the root of the thumb arches over the near wrist edge.
    tube(m,{{wrist+.01f*f,.014f},
        {wrist+.011f*d+.011f*f+.013f*out,.016f},
        {centre-d*(radius+.004f)+.014f*f+.014f*out,.013f}},MARBLE,12);
    auto nail=[&](V3 p,V3 along,V3 normal,float w) {
        V3 b=normalize(cross(normal,along)),a=normalize(cross(b,normal));
        Mesh plate;
        ellipsoid(plate,{},{w,w*.68f,w*.23f},MARBLE,11,5,0xedd5b0);
        append(m,plate,{a,b,normal,p});
    };
    for(int i=0;i<4;i++) {
        constexpr float widths[]{.0058f,.0069f,.0076f,.0073f};
        constexpr float offsets[]{-.019f,-.0067f,.0066f,.0206f};
        constexpr float turns[]{.882f,1.45f,1.88f,1.47f};
        float offset=offsets[i],width=widths[i];
        V3 p=centre+offset*f;
        std::vector<Knot> joint;
        joint.push_back({wrist+.011f*d+offset*.76f*f,.009f});
        V3 radial{};
        for(int j=0;j<=14;j++) {
            float u=j/14.f;
            float a=mix(-2.56f,turns[i],u);
            float jointRise=powf(.5f+.5f*cosf(7.1f*a+i*.79f),2.f);
            float r=radius+width+.0027f*jointRise;
            radial=cosf(a)*d+sinf(a)*out;
            joint.push_back({p+r*radial+f*(.004f*sinf(a*1.22f+.6f*i)-.004f*u),
                width*(1.18f-.45f*u+.142f*jointRise)});
        }
        tube(m,joint,MARBLE,10);
        ellipsoid(m,joint.back().p,V3{width*.81f},MARBLE,10,5);
        nail(joint.back().p+width*.71f*radial,joint.back().p-joint[13].p,radial,width*.76f);
    }
    V3 tip=centre+d*.015f-f*.005f+out*(radius+.018f);
    tube(m,{{wrist+.013f*d+.009f*f,.012f},
         {centre-d*(radius+.011f)+.021f*f+.011f*out,.013f},
         {centre-d*(radius+.004f)+.025f*f+out*(radius+.009f),.011f},
         {centre-d*.004f+.018f*f+out*(radius+.018f),.009f},
         {centre+d*.005f+.009f*f+out*(radius+.021f),.009f},
         {tip,.0078f}},MARBLE,12);
    ellipsoid(m,tip,{.008f,.0079f,.008f},MARBLE,12,7);
    nail(tip+.0068f*out,d-f,out,.0069f);
    return wrist;
}
void arm(Mesh& m,V3 shoulder,V3 elbow,V3 hand,V3 grip={},float radius=.008f) {
    bool closed=length2(grip)>.01f;
    if(closed) hand=clasp(m,elbow,hand,grip,radius);
    auto a=[&](float t){return mix(shoulder,elbow,t);};
    auto b=[&](float t){return mix(elbow,hand,t);};
    tube(m,{{a(-.12f),.018f},{shoulder,.047f},{a(.18f),.049f},{a(.35f),.039f},
            {a(.57f),.041f},{a(.89f),.030f},{elbow,.028f}},MARBLE,14);
    ellipsoid(m,elbow,{.029f,.031f,.029f},MARBLE,12,6);
    tube(m,{{elbow,.026f},{b(.19f),.035f},{b(.41f),.032f},{b(.87f),.018f},
            {hand,.019f},{b(1.046f),.012f}},MARBLE,12);
    if(closed) return;
    V3 d=normalize(hand-elbow),f=normalize(cross({0,0,1},d));
    tube(m,{{hand,.018f},{hand+.012f*d,.021f},{hand+.024f*d,.025f},
          {hand+.033f*d,.023f},{hand+.041f*d,.017f}},MARBLE,13);
    for(int i=0;i<4;i++) {
        V3 p=hand+d*.036f+.011f*(i-1.5f)*f;
        float l=i==0?.024f:i==1?.03f:i==2?.032f:.029f;
        V3 reach=l*d+f*(.0027f*(i-1.5f));
        V3 tip=p+reach+V3{0,0,-.013f-.003f*i};
        tube(m,{{p,.0065f},{p+reach*.48f,.0059f},
              {p+reach*.77f+V3{0,0,-.006f},.0052f},{tip,.0047f}},MARBLE,8);
        ellipsoid(m,tip,{.0048f,.0049f,.0048f},MARBLE,8,5);
    }
    tube(m,{{hand+d*.012f,.011f},{hand+d*.023f+f*.022f,.009f},
         {hand+d*.033f+f*.031f,.007f},{hand+d*.045f+f*.03f,.004f}},MARBLE,9);
}
void leg(Mesh& m,V3 hip,V3 knee,V3 foot,int cover=0) {
    auto a=[&](float t){return mix(hip,knee,t);};
    auto b=[&](float t){return mix(knee,foot,t);};
    if(!cover) tube(m,{{a(-.15f),.056f},{hip,.082f},{a(.21f),.086f},{a(.47f),.074f},
          {a(.7f),.06f},{a(.88f),.048f},{knee,.044f}},MARBLE,16);
    // Carry the calf into the instep as one loft, turning each ring
    // between the leading shin and the sole. The last rings flatten
    // over the metatarsals and enclose the roots of the five toes.
    struct Band {V3 front,back;float breadth;};
    std::vector<Band> rings;
    auto round=[&](V3 c,float r){
        rings.push_back({c+V3{r,0,0},c-V3{r,0,0},r});
    };
    if(cover!=1) {
        round(a(.66f),.057f);round(a(.88f),.046f);round(knee,.045f);
        round(b(.15f),.042f);round(b(.28f)-V3{.005f,0,0},.051f);
    }
    round(b(.41f)-V3{.005f,0,0},.05f);
    round(b(.61f),.036f);round(b(.78f),.027f);round(b(.89f),.024f);
    auto turn=[&](float x,float y,float x2,float y2,float z,float w){
        rings.push_back({foot+V3{x,y,z},foot+V3{x2,y2,z},w});
    };
    turn(.024f,.018f,-.025f,.007f,0,.025f);
    turn(.026f,.013f,-.026f,-.016f,0,.026f);
    turn(.031f,.008f,-.019f,-.032f,0,.024f);
    turn(.039f,.002f,-.004f,-.039f,.001f,.022f);
    turn(.047f,-.003f,.02f,-.038f,.002f,.023f);
    turn(.055f,-.008f,.046f,-.035f,.002f,.028f);
    turn(.066f,-.012f,.063f,-.038f,.003f,.034f);
    turn(.074f,-.015f,.075f,-.039f,.003f,.034f);
    turn(.081f,-.019f,.081f,-.037f,.003f,.031f);
    turn(.085f,-.023f,.085f,-.034f,.003f,.025f);
    constexpr int n=18;
    int end=int(rings.size())-1;
    auto edge=[&](int i,int k) {
        Band r=rings[i];
        float a=TAU*k/n;
        return mix(r.back,r.front,.5f+.5f*cosf(a))+V3{0,0,r.breadth*sinf(a)};
    };
    auto normal=[&](int i,int k){
        return normalize(cross(edge(i,k+1)-edge(i,k-1),
            edge(std::min(end,i+1),k)-edge(std::max(0,i-1),k)));
    };
    for(int k=0;k<n;k++) {
        for(int i=0;i<end;i++){
            V3 a=edge(i,k),b=edge(i,k+1),c=edge(i+1,k+1),d=edge(i+1,k);
            V3 p=normal(i,k),q=normal(i,k+1),r=normal(i+1,k+1),s=normal(i+1,k);
            m.smooth(a,b,c,p,q,r,MARBLE);
            m.smooth(a,c,d,p,r,s,MARBLE);
        }
        m.tri(.5f*(rings[0].front+rings[0].back),edge(0,k+1),edge(0,k),MARBLE);
        m.tri(.5f*(rings[end].front+rings[end].back),edge(end,k),edge(end,k+1),MARBLE);
    }
    for(int i=0;i<5;i++){
        float z=(i-2)*.0126f+.004f,r=.0088f-.00063f*i;
        V3 pad=foot+V3{.087f-i*.0017f,-.039f+r,z};
        ellipsoid(m,pad,{.015f-.0012f*i,r,r*1.015f},MARBLE,12,8);
        ellipsoid(m,pad+V3{.005f,.875f*r,0},{r*.57f,r*.134f,r*.64f},MARBLE,9,5,0xf3ded0);
    }
}

// Figures stand in their own right-facing frame. Pose units span roughly
// one metre, before fitting the ensemble to the differing metope widths.
struct Pose {
    float lean;
    V3 elbow,hand,elbow2,hand2;
    float k1,f1,k2,f2;
    int dress=0;
    float tilt=0;
    int hue=0;
    float lift=0;
    V3 grip{},grip2{};
    float purchase=.008f;
};

// Skirt pleats open over the advancing knee and gather into the belt.
// The underfold is returned into the body on the back of the carving.
void skirt(Mesh& m,Pose v,float h,Tint robe) {
    constexpr int n=78;
    bool longHem=v.dress==1;
    auto vertex=[&](int i,int j) {
        float a=i*TAU/n,c=cosf(a),s=sinf(a),t=j/17.f;
        float u=powf(t,1.37f);
        float kx=.5f*(v.k1+v.k2),fx=.5f*(v.f1+v.f2);
        float sway=longHem?.026f*(v.hue-1):-.012f;
        float hem=(longHem?.081f:.296f)+(.016f+.007f*v.hue)*c+.009f*sinf(a*4);
        float y=mix(hem,h+.068f,t);
        float x=mix(longHem?fx+sway:kx,0,u)+sinf(PI*t)*(longHem?.72f*kx-fx*.4f:.009f);
        float fold=(10+v.hue*2)*a+(.91f+v.lean*8)*t+.7f*sinf(3*a+5*t)+.27f*v.hue;
        float w=(.013f*cosf(fold)+.0055f*sinf(2*fold)-.004f*cosf(3*a-2*t))*(1-.77f*u);
        float half=mix((longHem?.174f:.107f+.46f*fabsf(v.k1-v.k2))+.007f*v.hue,.117f,t);
        float depth=mix(.151f,.111f,t)+.019f*sinf(PI*t)*c;
        V3 p{x+c*(half+w),y,.018f+s*(depth+w)+.021f*sinf(PI*t)};
        // Draw the last three courses into the rotated girdle.
        V3 tight=point(translate({0,h,.024f})*rotZ(-v.lean),
            {c*(.11f+w),.062f,s*(.108f+w)});
        return mix(p,tight,saturate((t-.816f)/.184f));
    };
    auto normal=[&](int i,int j) {
        return normalize(cross(vertex(i,std::min(j+1,17))-vertex(i,std::max(j-1,0)),
                               vertex(i+1,j)-vertex(i-1,j)));
    };
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        for(int j=0;j<17;j++) {
            V3 a=vertex(i,j),b=vertex(i,j+1),c=vertex(k,j+1),d=vertex(k,j);
            V3 p=normal(i,j),q=normal(i,j+1),r=normal(k,j+1),s=normal(k,j);
            Mat mat=j==1?(v.hue==1?BLUE_PAINT:OCHRE):MARBLE;
            m.smooth(a,b,c,p,q,r,mat,j==1?WHITE:robe);
            m.smooth(a,c,d,p,r,s,mat,j==1?WHITE:robe);
        }
        V3 centre=.5f*(vertex(0,0)+vertex(n/2,0));
        m.tri(centre,vertex(i,0),vertex(k,0),MARBLE,robe);
        m.tri({0,h+.068f,.018f},vertex(k,17),vertex(i,17),MARBLE,robe);
    }
}

void actor(Mesh& m,V3 p,float size,int side,Pose v) {
    Mesh man,upper;
    float h=v.dress==2?.478f:.553f;
    leg(man,{-.047f,h,.032f},{v.k1,.309f+.37f*v.lift,.046f},{v.f1,.042f+v.lift,.041f},v.dress);
    leg(man,{ .045f,h,-.012f},{v.k2,.303f,.008f},{v.f2,.042f,.009f},v.dress);
    form(upper,{{-.064f,0,.064f,.047f},{-.038f,-.008f,.099f,.077f},
         {.012f,0,.105f,.089f},{.089f,0,.081f,.071f},{.163f,.008f,.097f,.083f},
         {.238f,.009f,.123f,.102f},{.293f,.007f,.127f,.086f},{.321f,0,.088f,.071f},
         {.352f,0,.041f,.046f},{.408f,.012f,.039f,.044f}});
    for(float j:{-1.f,1.f}) {
        if(!v.dress) ellipsoid(upper,{j*.052f,.248f,.072f},{.062f,.043f,.029f},MARBLE,14,6);
        tube(upper,{{{0,.294f,.082f},.007f},{{.077f*j,.299f,.071f},.009f},
                   {{.117f*j,.285f,.049f},.006f}},MARBLE);
    }
    Affine step=translate({0,h,.024f})*rotZ(-v.lean);
    append(man,upper,step);
    head(man,point(step,{.015f,.442f,.009f}),1.04f+v.tilt,v.dress!=1);
    if(v.dress) {
        Mesh robe;
        Tint hue=v.hue==0?0xf9dcbe:v.hue==1?0xe6a354:0x80b6d4;
        skirt(man,v,h,hue);
        form(robe,{{.047f,0,.113f,.108f},{.083f,0,.108f,.105f},
            {.178f,.003f,.12f,.114f},{.26f,.008f,.143f,.121f},{.294f,.014f,.127f,.104f},
            {.321f,0,.097f,.071f}},11,MARBLE,hue,-4.3f);
        Mat sash=v.hue==2?RED_PAINT:BLUE_PAINT;
        form(robe,{{.047f,0,.113f,.111f},{.05f,0,.129f,.124f},
             {.055f,0,.13f,.126f},{.064f,0,.127f,.123f},{.077f,0,.128f,.124f},
             {.081f,0,.124f,.121f},{.083f,0,.109f,.11f}},0,sash);
        V3 buckle{-.049f,.065f,.117f};
        ellipsoid(robe,buckle,{.022f,.02f,.013f},GOLD);
        tube(robe,{{buckle,.009f},{buckle+V3{-.011f,-.017f,.008f},.011f},
            {buckle+V3{-.017f,-.052f,.019f},.008f},
            {buckle+V3{-.01f,-.089f,.026f},.006f}},sash);
        // Outer fold of the peplos, heavier at its free edge, hanging
        // from the two brooches. The long side responds to the raised arm.
        std::vector<V3> apron;
        for(int j=0;j<=13;j++) for(int i=0;i<=33;i++) {
            float u=j/13.f,x=2*i/33.f-1;
            float dip=(1-x*x)*(.052f+.017f*v.hue);
            float f=.014f*sinf(9*x-3*u+v.hue)+.007f*cosf(15*x+3*u);
            float y=mix(.158f-.035f*x+.02f*v.hue,.318f,u)-dip;
            apron.push_back({x*mix(.148f,.094f,u),y,.136f-.046f*x*x-.035f*u+f});
        }
        sheet(robe,34,14,apron,.033f,MARBLE,hue);
        for(float x:{-.093f,.093f}) {
            ellipsoid(robe,{x,.311f,.071f},{.023f,.021f,.016f},GOLD);
            ellipsoid(robe,{x,.311f,.084f},{.011f,.01f,.011f},BLUE_PAINT);
        }
        append(man,robe,step);
    } else {
        form(man,{{h-.068f,0,.154f,.131f,.022f},{h-.027f,0,.146f,.125f,.022f},
              {h+.034f,.02f*v.lean,.115f,.1f,.022f}},9,
              v.hue==1?OCHRE:v.hue==2?BLUE_PAINT:MARBLE,warm(.88f),2.6f);
    }
    arm(man,point(step,{.081f,.272f,-.044f}),v.elbow2,v.hand2,v.grip2,v.purchase);
    arm(man,point(step,{-.062f,.277f,.071f}),v.elbow,v.hand,v.grip,v.purchase);
    append(m,man,translate(p-up*.012f)*scale({side*size,size,1.06f*size}));
}

void garland(Mesh& m,V3 p,float d) {
    std::vector<Knot> loop;
    for(int i=0;i<30;i++) {
        float a=TAU*i/30;
        V3 n{cosf(a),sinf(a),0},r{-n.y,n.x,0},pt=p+d*n;
        loop.push_back({pt,.007f});
        if(!(i%2)) tube(m,{{pt,.005f},{pt+n*.014f+r*.012f,.012f},
            {pt+n*.026f+r*.034f,.001f}},GOLD,6);
    }
    loop.push_back(loop.front());
    tube(m,loop,OCHRE,8);
}

// Sample blended muscle masses on a local lattice. Extract a common
// surface through the barrel and the four joints, keeping the separate
// hoof wall, forelock and tack clear of this smoothed stone.
struct Carving {
    static constexpr int nx=106,ny=112,nz=58;
    static constexpr float h=.008f;
    static constexpr V3 origin{-.428f,-.006f,-.232f};
    std::vector<float> field=std::vector<float>(nx*ny*nz,1);
    // Long axis from a to b. The second axis runs through the visible
    // plane of the stone and the third goes down into the relief.
    void mass(V3 a,V3 b,float radius,float depth,float join) {
        V3 centre=.5f*(a+b),axis=normalize(b-a);
        V3 right=normalize(cross({0,0,1},axis)),normal=cross(axis,right);
        float length=.5f*polis::length(b-a);
        float unit=std::min(length,std::min(radius,depth));
        float pad=std::max(.019f,join);
        V3 reach={fabsf(axis.x)*length+fabsf(right.x)*radius+fabsf(normal.x)*depth,
                  fabsf(axis.y)*length+fabsf(right.y)*radius+fabsf(normal.y)*depth,
                  fabsf(axis.z)*length+fabsf(right.z)*radius+fabsf(normal.z)*depth};
        V3 lo=(centre-origin-reach*(1+pad/unit))/h,hi=(centre-origin+reach*(1+pad/unit))/h;
        for(int z=std::max(0,int(lo.z));z<=std::min(nz-1,int(hi.z));z++)
            for(int y=std::max(0,int(lo.y));y<=std::min(ny-1,int(hi.y));y++)
                for(int x=std::max(0,int(lo.x));x<=std::min(nx-1,int(hi.x));x++) {
                    V3 p=origin+h*V3{float(x),float(y),float(z)}-centre;
                    V3 q{dot(p,axis)/length,dot(p,right)/radius,dot(p,normal)/depth};
                    float d=unit*(polis::length(q)-1);
                    float& f=field[(z*ny+y)*nx+x];
                    float w=std::max(0.f,join-fabsf(f-d));
                    f=std::min(f,d)-w*w*.25f/join;
                }
    }
    void cut(Mesh& m,Tint stone) const {
        struct Sample{V3 p,n;};
        std::vector<Sample> surface(field.size());
        constexpr int step[]{1,nx,nx*ny};
        constexpr V3 dir[]{{1,0,0},{0,1,0},{0,0,1}};
        constexpr int corner[]{0,1,nx,nx+1,nx*ny,nx*ny+1,nx*ny+nx,nx*ny+nx+1};
        for(int z=0;z<nz-1;z++) for(int y=0;y<ny-1;y++) for(int x=0;x<nx-1;x++) {
            int id=(z*ny+y)*nx+x;
            unsigned mask=0;
            for(int k=0;k<8;k++) mask|=unsigned(field[id+corner[k]]<0)<<k;
            if(!mask||mask==255) continue;
            V3 p{},gradient{};
            int count=0;
            for(int d=0;d<3;d++) for(int k=0;k<8;k++) if(!(k&(1<<d))) {
                int j=id+corner[k];
                float f=field[j],g=field[j+step[d]];
                gradient+=dir[d]*(g-f);
                if((f<0)==(g<0)) continue;
                V3 base{float(k&1),float((k>>1)&1),float(k>>2)};
                p+=base+dir[d]*(f/(f-g));
                count++;
            }
            surface[id]={origin+h*(V3{float(x),float(y),float(z)}+p/float(count)),normalize(gradient)};
            for(int d=0;d<3;d++) {
                if((field[id]<0)==(field[id+step[d]]<0)) continue;
                int j=step[(d+1)%3],k=step[(d+2)%3];
                if(field[id]>0) std::swap(j,k);
                auto a=surface[id],b=surface[id-j],c=surface[id-j-k],e=surface[id-k];
                m.smooth(a.p,b.p,c.p,a.n,b.n,c.n,MARBLE,stone);
                m.smooth(a.p,c.p,e.p,a.n,c.n,e.n,MARBLE,stone);
            }
        }
    }
};

void charger(Mesh& a,Carving& body,float s,int beat,Tint stone) {
    float z=.078f*s;
    bool raised=beat==1?s>0:beat==2?s<0:false;
    auto toe=[&](V3 ankle,float angle) {
        Mesh foot;
        form(foot,{{-.068f,.022f,.029f,.025f},{-.064f,.023f,.032f,.026f},
           {-.061f,.023f,.036f,.029f},{-.052f,.02f,.031f,.026f},
           {-.041f,.017f,.026f,.024f},{-.036f,.014f,.025f,.022f},
           {-.034f,.013f,.022f,.021f}},0,MARBLE,0x886146);
        form(foot,{{-.04f,.014f,.022f,.021f},{-.037f,.014f,.025f,.022f},
             {-.031f,.012f,.024f,.02f},{-.023f,.008f,.017f,.017f},
             {-.007f,.003f,.017f,.017f},{.002f,0,.021f,.02f},
             {.015f,0,.017f,.016f}},0,MARBLE,stone);
        append(a,foot,translate(ankle)*rotZ(angle));
    };
    auto lower=[&](V3 k,V3 ankle,float angle) {
        V3 d=normalize(ankle-k),n={-d.y,d.x,0};
        body.mass(k-.02f*d,k+.031f*d,.027f,.024f,.014f);
        V3 outer{0,0,.017f*s};
        body.mass(k+outer-.016f*d+n*.008f,k+outer+.021f*d,.017f,.014f,.009f);
        body.mass(k+outer*.62f+.018f*d,ankle+outer*.5f,.009f,.01f,.007f);
        body.mass(k-.021f*d,ankle+.029f*d,.016f,.015f,.013f);
        body.mass(k-n*.012f,ankle-n*.013f,.008f,.011f,.008f);
        body.mass(ankle-.025f*d,ankle+.018f*d,.021f,.019f,.013f);
        body.mass(ankle-n*.017f-.019f*d,ankle-n*.013f+.009f*d,.013f,.016f,.01f);
        toe(ankle,angle);
    };
    V3 elbow{.166f,.354f,z},knee{.186f+.06f*s,.221f,z},ankle{.183f+.085f*s,.068f,z};
    if(raised) {
        elbow.x+=.043f;
        knee={.351f,.311f,z};
        ankle={.294f,.174f,z};
    } else if(beat) {
        knee.x=.174f-.025f*s;
        ankle.x=.122f-.037f*s;
    }
    // An oblique blade and the long triceps turning behind the elbow.
    body.mass({.103f,.596f,z},{.234f,.352f,z},.092f,.082f,.054f);
    body.mass({.084f,.587f,z*1.32f},{.193f,.366f,z*1.65f},.042f,.056f,.042f);
    body.mass({.224f,.491f,z},elbow-up*.037f,.06f,.058f,.037f);
    V3 d=normalize(knee-elbow);
    body.mass(elbow-.051f*d,knee+.008f*d,.041f,.038f,.027f);
    body.mass(elbow,knee+.019f*d,.028f,.025f,.016f);
    lower(knee,ankle,raised?-.68f:0);
    bool lifting=beat&&!raised;
    V3 stifle{-.174f,.354f,z},hock{-.265f+.04f*s,.233f,z};
    ankle={-.254f+.078f*s,.068f,z};
    if(lifting) {
        stifle.x=-.121f;
        hock.x=-.191f;
        ankle={-.079f,.131f,z};
    } else if(beat) {
        hock.x=-.304f;
        ankle.x=-.374f;
    }
    // Quadriceps running forward to the stifle. The longer back edge
    // contracts into the cord standing clear behind the point of hock.
    body.mass({-.265f,.616f,z},{-.219f,.323f,z},.111f,.098f,.046f);
    body.mass({-.271f,.551f,z*1.42f},stifle+V3{0,-.035f,z*.5f},.07f,.057f,.045f);
    body.mass({-.306f,.543f,z*1.49f},stifle+V3{-.061f,-.021f,.021f*s},.048f,.043f,.023f);
    d=normalize(hock-stifle);
    body.mass(stifle-.06f*d,mix(stifle,hock,.868f),.055f,.05f,.029f);
    body.mass(stifle,hock+.02f*d,.033f,.029f,.021f);
    body.mass(stifle+V3{-.069f,.023f,0},hock+V3{-.018f,-.009f,0},.022f,.018f,.015f);
    body.mass(stifle+V3{-.038f,.015f,.038f*s},hock+V3{-.014f,.003f,.011f*s},.018f,.018f,.017f);
    body.mass(hock+V3{-.018f,.027f,0},hock+.024f*d,.022f,.022f,.013f);
    lower(hock,ankle,lifting?-.43f:0);
}

void horse(Mesh& m,bool rider,int beat,int variant) {
    Mesh a;
    Carving body;
    Tint stone=variant==0?0xf7d29f:variant==1?0xc1855e:0xfaf0dc;
    Tint hair=variant==0?0x9d6448:variant==1?0x503429:0xac8666;
    body.mass({-.364f,.495f,0},{.262f,.454f,0},.141f,.145f,.042f);
    body.mass({-.371f,.501f,0},{-.09f,.488f,0},.141f,.14f,.044f);
    body.mass({-.131f,.453f,0},{.282f,.501f,0},.156f,.15f,.048f);
    body.mass({.123f,.398f,0},{.244f,.757f,0},.122f,.12f,.044f);
    body.mass({.163f,.534f,0},{.265f,.808f,0},.112f,.087f,.037f);
    body.mass({.132f,.661f,0},{.368f,.815f,0},.086f,.071f,.033f);
    for(float s:{1.f,-1.f}) charger(a,body,s,beat,stone);
    body.cut(a,stone);
    // Underjaw, eye socket, fine bridge and two lips round the bit.
    form(a,{{.585f,.449f,.026f,.028f},{.594f,.45f,.042f,.041f},
         {.611f,.456f,.05f,.048f},{.633f,.454f,.06f,.05f},
         {.656f,.435f,.057f,.044f},{.688f,.402f,.063f,.053f},
         {.716f,.361f,.087f,.066f},{.739f,.349f,.081f,.074f},
         {.771f,.347f,.066f,.073f},{.811f,.332f,.054f,.06f},
         {.831f,.312f,.034f,.041f}},0,MARBLE,stone);
    for(float s:{1.f,-1.f}) {
        ellipsoid(a,{.327f,.743f,.043f*s},{.062f,.061f,.048f},MARBLE,20,10,stone);
        ellipsoid(a,{.38f,.765f,.068f*s},{.012f,.009f,.009f},IRON,14,7);
        ellipsoid(a,{.385f,.769f,.075f*s},{.003f,.003f,.003f},MARBLE,8,5);
        tube(a,{{{.355f,.77f,.07f*s},.004f},{{.372f,.783f,.068f*s},.008f},
           {{.384f,.78f,.065f*s},.008f},{{.393f,.765f,.059f*s},.004f}},MARBLE,10,stone);
        ellipsoid(a,{.481f,.634f,.043f*s},{.014f,.008f,.0065f},MARBLE,12,6,0x462d26);
        tube(a,{{{.426f,.619f,.044f*s},.003f},{{.468f,.61f,.044f*s},.004f},
            {{.495f,.606f,.021f*s},.003f}},MARBLE,7,hair);
        tube(a,{{{.307f,.805f,.032f*s},.017f},{{.308f,.843f,.042f*s},.023f},
            {{.315f,.867f,.047f*s},.016f},{{.336f,.897f,.051f*s},.001f}},MARBLE,12,stone);
        tube(a,{{{.298f,.82f,.048f*s},.007f},{{.324f,.787f,.084f*s},.007f},
            {{.36f,.742f,.089f*s},.007f},{{.401f,.677f,.059f*s},.007f},
            {{.43f,.62f,.043f*s},.007f}},BRONZE);
        tube(a,{{{.425f,.627f,.036f*s},.009f},{{.44f,.645f,.05f*s},.009f},
            {{.469f,.66f,.035f*s},.008f},{{.478f,.667f,0},.007f}},BLUE_PAINT);
        for(V3 q:{V3{.43f,.62f,.046f*s},V3{.359f,.742f,.092f*s}})
            ellipsoid(a,q,{.015f,.016f,.009f},GOLD,12,6);
    }
    for(int i=0;i<14+variant;i++) {
        float f=i/float(13+variant), u=f*(2-f);
        V3 p{.305f-.26f*u+.0041f*sinf(i*2.54f),.823f-.209f*f*f+.005f*cosf(i*1.83f),0};
        float bend=.023f*cosf(3*i+.59f*variant);
        std::vector<Knot> curl;
        for(int j=0;j<=16;j++) {
            float v=j/16.f;
            V3 offset{-.034f*sinf(v*PI*1.44f)-.057f*v*v+bend*v,
                .052f*sinf(PI*v)-(.102f+.029f*sinf(i*1.2f))*v*v,
                .103f*(1-powf(1-v,2.8f))};
            curl.push_back({p+offset,.019f+.004f*sinf(PI*v)-.017f*powf(v,3.4f)});
        }
        tube(a,curl,MARBLE,10,hair);
    }
    for(int i=0;i<9;i++) {
        float g=i*.009f,k=beat?.028f:.003f;
        std::vector<Knot> locks;
        for(int l=0;l<=20;l++) {
            float u=l/20.f;
            float x=-.306f-.165f*(1-powf(1-u,5.f))-k*u+.023f*sinf(8*u-21*g);
            float y=.567f-(.42f+g)*powf(u,1.37f);
            locks.push_back({{x,y,g+.009f*cosf(u*6+g)},.024f-.021f*powf(u,2)});
        }
        tube(a,locks,MARBLE,10,hair);
    }
    if(rider) {
        form(a,{{.554f,-.075f,.069f,.093f},{.638f,-.054f,.086f,.084f},
            {.702f,-.066f,.066f,.061f},{.822f,-.031f,.088f,.088f},
            {.866f,-.03f,.076f,.069f},{.896f,-.015f,.028f,.033f},
            {.922f,-.006f,.026f,.031f}},8,MARBLE,warm(.95f),2.1f);
        head(a,{.013f,.967f,.022f},.819f+variant*.28f,true);
        Mesh thigh;
        leg(thigh,{-.097f,.636f,.148f},{.064f,.507f,.198f},{-.027f,.30f,.185f});
        append(a,thigh,translate({-.013f,.097f,.019f})*scale({.82f,.82f,.84f}));
        V3 fist{.126f,.711f+.024f*variant,.157f};
        arm(a,{-.048f,.839f,.047f},{-.041f+.014f*variant,.71f,.12f},fist,up,.0069f);
        std::vector<Knot> rein;
        // The free end bends back over the web of the thumb, leaving
        // the loaded side taut under the curled fingers.
        for(int j=0;j<=24;j++) {
            float u=j/24.f;
            V3 a0=fist+V3{-.098f,-.062f,.018f},a1=fist+V3{-.072f,.031f,.022f};
            V3 a2=fist+V3{-.011f,.099f,.003f},a3=fist+up*.034f;
            V3 q=mix(mix(mix(a0,a1,u),mix(a1,a2,u),u),
                     mix(mix(a1,a2,u),mix(a2,a3,u),u),u);
            rein.push_back({q,.0053f+.0011f*u});
        }
        rein.push_back({fist-up*.032f,.0064f});
        fist+=V3{.004f,-.042f,0};
        for(int j=0;j<=26;j++) {
            float u=j/26.f;
            V3 middle=mix(V3{.19f,.557f,.189f},V3{.334f,.558f,.139f},u);
            V3 q=mix(mix(fist,middle,u),mix(middle,V3{.432f,.62f,.05f},u),u);
            rein.push_back({q,.0064f});
        }
        tube(a,rein,BRONZE);
        // The wind catches the rider's mantle behind the clasp.
        std::vector<V3> fabric;
        for(int j=0;j<=14;j++) for(int i=0;i<=12;i++) {
            float u=j/14.f,v=i/12.f;
            fabric.push_back({-.078f-u*(.362f+.049f*v),
              .838f+.021f*v+u*(.151f*v-.099f+.049f*variant)-.072f*sinf(PI*u),
              .059f+.019f*u+.031f*sinf(.6f*u+v*12)*u});
        }
        sheet(a,13,15,fabric,.064f,variant==0?OCHRE:variant==1?BLUE_PAINT:RED_PAINT);
        ellipsoid(a,{-.086f,.852f,.071f},{.022f,.021f,.017f},GOLD);
    }
    append(m,a,translate({0,.052f,.079f})*scale({1,1,.786f}));
}

Mesh relief(int i,int variant) {
    Mesh m;
    Pose woman{.047f,{-.151f,.627f,.097f},{.026f,.575f,.173f},{.172f,.702f,.034f},
        {.247f,.822f,.117f},-.061f,-.087f,.094f,.089f,1};
    Pose stride{.23f,{-.154f,.68f,.126f},{.031f,.756f,.161f},{.21f,.669f,.006f},
        {.294f,.758f,.004f},-.02f,-.181f,.15f,.205f};
    Pose lunge{.39f,{.176f,.704f,.109f},{.26f,.855f,.12f},{.192f,.667f,.035f},
        {.336f,.64f,.049f},-.047f,-.198f,.233f,.19f,2};
    float turn=variant-1;
    woman.hue=variant; stride.hue=(variant+2)%3; lunge.hue=(variant+1)%3;
    woman.tilt=turn*.393f; stride.tilt=-turn*.242f; lunge.tilt=-turn*.364f;
    woman.k1+=turn*.051f; woman.f1-=turn*.052f;
    woman.lean+=turn*.082f;
    woman.elbow.x-=.052f*turn; woman.hand.y+=turn*.112f;
    stride.k2-=turn*.039f; stride.f2-=turn*.062f;
    lunge.f1+=turn*.041f; lunge.k1-=turn*.058f;
    auto pair=[&](Pose l,Pose r) {
        actor(m,{-.286f,.063f,.055f},.96f,1,l);
        actor(m,{.287f,.063f,.064f},.958f,-1,r);
    };
    // Solve against the other arm in the installed orientation. The far
    // actor faces left. Offset and height include the carving's plinth.
    auto grasp=[&](Pose& l,V3 elbow,V3 wrist,float t,bool far) {
        V3 q=mix(elbow,wrist,t);
        V3 centre={(.573f-.958f*q.x)/.96f,q.y*.958f/.96f,
                   (.009f+1.06f*.958f*q.z)/(1.06f*.96f)};
        V3 axis=(wrist-elbow)*V3{-1,1,1};
        if(far){l.hand2=centre;l.grip2=axis;}
        else {l.hand=centre;l.grip=axis;}
        l.purchase=.0182f;
    };
    switch(i) {
    case 0: // a wreath awarded to an athlete
        woman.elbow2={.165f,.99f,.053f}; woman.hand2={.31146f,1.074f,.07174f};
        woman.grip2=up;
        garland(m,{.095f,1.082f,.128f},.082f);
        stride.lean=.191f+.079f*turn;
        stride.hand2={.313f,.903f+.068f*turn,.081f};
        stride.elbow={-.091f,.655f,.129f}; stride.hand={.073f,.738f,.182f};
        stride.k2=.079f; stride.f2=.117f;
        pair(woman,stride);
        break;
    case 1: // two wrestlers
        stride.lean=.364f+.107f*turn; stride.dress=2;
        lunge.lean=.348f-turn*.091f;
        lunge.lift=.055f+.051f*turn;
        stride.elbow={.139f,.722f,.134f}; stride.hand={.333f,.868f,.172f};
        lunge.elbow={.133f,.706f,.169f};
        grasp(lunge,stride.elbow,stride.hand,.821f,false);
        stride.elbow2={.304f,.788f,-.013f};
        stride.hand2={.386f,.883f,.057f};
        pair(lunge,stride);
        break;
    case 2: case 3: case 4: // the uphill procession
        horse(m,i!=3,i==2?0:i==4?1:2,variant);
        if(i==3) {
            garland(m,{-.123f,.99f,.003f},.109f);
            tube(m,{{{.43f,.67f,.111f},.006f},{{.418f,.568f,.109f},.007f},
                {{.387f,.503f,.11f},.006f},{{.345f,.488f,.138f},.007f},
                {{.287f,.496f,.179f},.007f},{{.222f,.547f,.221f},.007f},
                {{.12f,.704f,.126f},.008f}},BRONZE);
        }
        break;
    case 5: // foot race
        stride.elbow={-.185f,.71f,.098f}; stride.hand={-.212f,.844f+.077f*turn,.109f};
        stride.lean=.219f+.09f*turn;
        stride.lift=.112f+.07f*turn;
        actor(m,{-.269f,.061f,.061f},.918f,1,stride);
        stride.dress=2;
        stride.hue=variant; stride.lean=.245f-.079f*turn;
        stride.lift=.049f-.036f*turn;
        stride.elbow={.087f,.604f,.11f}; stride.hand={.273f,.65f,.131f};
        stride.elbow2={-.067f,.687f,.016f}; stride.hand2={-.221f,.732f,.038f};
        stride.k1=-.019f; stride.f1=-.118f;
        actor(m,{.187f,.065f,.09f},1.004f,1,stride);
        break;
    case 6: // libation at the altar
        woman.elbow2={.16f,.697f,.076f}; woman.hand2={.213f,.613f,.097f};
        lunge.elbow2={.114f,.691f,.118f}; lunge.hand2={.283f,.643f,.098f};
        lunge.grip2=up;lunge.purchase=.018f;
        lunge.dress=1; lunge.lean=.087f-.055f*turn;lunge.k2=.094f;lunge.f2=.119f;
        lunge.elbow={-.143f,.676f,.113f};lunge.hand={-.038f,.801f+.044f*turn,.161f};
        pair(lunge,woman);
        block(m,{0,.241f,.113f},{.18f,.377f,.216f},MARBLE,.009f);
        block(m,{0,.091f,.124f},{.241f,.081f,.25f},MARBLE,.009f);
        block(m,{0,.461f,.123f},{.264f,.069f,.234f},MARBLE,.009f);
        lathe(m,{0,.495f,.134f},{{0,.046f},{.022f,.047f},{.028f,.028f},{.067f,.117f},
            {.096f,.131f},{.098f,.122f},{.076f,.093f},{.055f,.013f}},BRONZE,20);
        for(int i=0;i<3;i++)
            ellipsoid(m,{(i-1)*.053f,.597f,.151f},{.027f,.027f,.026f},OCHRE);
        ellipsoid(m,{-.014f,.668f,.155f},{.021f,.023f,.022f},OCHRE);
        break;
    case 7: // two dancers
        woman.elbow={-.151f,.958f,.078f}; woman.hand={-.107f+.112f*turn,1.088f,.102f};
        woman.elbow2={.147f,.947f,.103f};
        lunge.elbow={-.149f,.731f,.076f}; lunge.hand={-.223f,.919f,.102f};
        lunge.dress=1; lunge.lean=-.09f-.073f*turn;
        lunge.lift=.037f; lunge.f1=-.084f;lunge.k1=-.041f;lunge.f2=.118f;lunge.k2=.094f;
        lunge.elbow2={.181f,.913f,.057f}; lunge.hand2={.305f,1.031f,.091f};
        grasp(woman,lunge.elbow2,lunge.hand2,.936f,true);
        pair(woman,lunge);
        break;
    case 8: // the garland carriers
        woman.hand2={.184f,.836f,.02075f};woman.grip2={1,0,0};
        stride.hand2={.25462f,.8244f,.0281f};stride.grip2={1,0,0};
        stride.lean=.107f+.051f*turn;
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
    MeshId groups[9][3];
    int repetitions[9]{};
    for(int n=0;n<9;n++) for(int j=0;j<3;j++)
        groups[n][j]=t.s.addMesh(reliefLabel,relief(n,j));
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
            block(masonry,{c,taenia+.71f,-.253f},{w,1.42f,.279f},RED_PAINT,.006f,
                  warm(rng.range(.79f,1),.88f+.054f*cosf(i*2.5f+k)));
            block(masonry,{x,taenia+.71f,-.308f},{.8f,1.42f,.169f},MARBLE,.003f);
            block(masonry,{c,taenia+.035f,-.012f},{w,.07f,.221f},MARBLE,.005f);
            block(masonry,{c,geison-.045f,.019f},{w,.09f,.272f},RED_PAINT,.008f);
            t.put(mt,frame*translate({c,geison+.013f,0}));
            int id=cycle[(i+3*k)%24];
            t.put(groups[id][repetitions[id]++%3],frame*translate({c,taenia+.009f,-.113f})*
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
    t.view("seed",{-10.46f,2.44f,.675f},{-10.705f,2.11f,.678f},31);
    t.view("tear",{-10.44f,2.225f,.461f},{-10.717f,2.102f,.698f},31);
    t.view("crown",{-10.433f,2.326f,.931f},{-10.867f,2.161f,.853f},32);
    t.view("votive-leaves",{-11.09f,3.553f,-4.72f},{-11.261f,3.396f,-5.133f},39);
    t.view("votive-wrap",{-11.42f,3.936f,-4.878f},{-11.56f,3.818f,-5.139f},32);
    t.view("votive-ribbon",{-11.468f,3.041f,-4.57f},{-11.6f,3.064f,-5.114f},35);
    t.view("grip",{14.752f,11.952f,10.347f},{14.785f,11.885f,9.928f},35);
    t.view("rein",{15.151f,11.919f,10.374f},{14.825f,11.871f,9.928f},31);
    t.view("toes",{14.853f,11.542f,10.051f},{14.675f,11.439f,9.952f},29);
    t.view("heel",{14.408f,11.229f,10.157f},{14.321f,11.214f,9.877f},39);
    t.view("clasp",{8.628f,12.276f,10.266f},{8.783f,12.153f,9.888f},31);
    t.view("race-step",{18.904f,11.287f,10.111f},{18.682f,11.156f,9.83f},35);
    t.view("wrist",{8.91f,12.213f,10.365f},{8.788f,12.141f,9.887f},34);
    t.view("grapple",{10.587f,11.943f,10.414f},{10.741f,11.989f,9.96f},33);
    t.view("wreath",{12.614f,12.059f,10.512f},{12.806f,12.204f,9.88f},37);
    t.view("sash",{20.051f,11.584f,10.464f},{20.272f,11.711f,9.951f},37);
    t.view("runner",{18.841f,11.198f,10.629f},{18.567f,11.25f,9.846f},31);
    t.view("west",{-49,6.23f,-1.28f},{-21,9.426f,0},46);
    t.view("east",{49,6.23f,1.28f},{21,9.426f,0},46);
    t.view("west-wall",{-18.84f,3.25f,.43f},{-15.66f,3.83f,-.45f},78);
    t.view("naos-sun",{7.46f,3.53f,-3.55f},{15.09f,3.42f,.187f},58);
    t.view("naos-axis",{19,3.22f,.21f},{-12,4.41f,.019f},25);
    t.view("naos-seats",{-5.14f,4.55f,-2.63f},{-13.88f,4.42f,.39f},58);
    t.view("naos-oil",{-13.285f,3.019f,.727f},{-14.4f,2.62f,.38f},26);
    t.view("ship-face",{-8.54f,5.87f,0},{-14.75f,5.89f,0},54);
    t.view("ship-oblique",{-10.45f,4.66f,-4.04f},{-14.65f,5.642f,0},61);
    t.view("ship-join",{-13.931f,6.114f,3.67f},{-14.687f,5.91f,2.813f},31);
    t.view("ship-seat",{-13.54f,3.32f,-2.11f},{-14.66f,3.176f,-1.41f},31);
    t.view("ship-detail",{-12.429f,5.76f,-.821f},{-14.410f,5.51f,-1.141f},38);
    t.view("table-face",{-7.881f,2.19f,0},{-10.831f,1.783f,0},33);
    t.view("table-oblique",{-8.894f,2.98f,2.31f},{-10.95f,1.847f,.018f},39);
    t.view("table-join",{-9.68f,1.689f,1.729f},{-10.53f,1.764f,1.055f},34);
    t.view("table-detail",{-10.32f,3.41f,.062f},{-10.85f,2.127f,.013f},54);
    t.view("table-fruit",{-10.307f,2.456f,.947f},{-10.789f,2.116f,.696f},38);
    t.view("votive",{-9.55f,3.076f,-1.62f},{-9.52f,3.094f,-5.206f},34);
    t.view("votive-peg",{-11.928f,3.875f,-4.734f},{-11.6f,3.788f,-5.15f},29);
    t.view("horse-hoof",{14.259f,11.304f,10.783f},{14.586f,11.359f,9.866f},38);
    t.view("horse-bit",{14.465f,11.764f,10.583f},{14.986f,11.907f,9.86f},36);
    t.view("horse-step",{.952f,11.693f,12.01f},{.977f,11.69f,9.841f},39);
    t.view("horse-chest",{2.397f,11.742f,10.887f},{2.782f,11.694f,9.867f},37);
    t.view("relief-dance",{8.169f,11.706f,10.945f},{8.89f,11.861f,9.821f},41);
    t.view("relief-folds",{21.043f,11.981f,10.82f},{20.562f,11.711f,9.841f},47);
    t.view("relief-gift",{22.014f,11.562f,10.84f},{22.434f,11.592f,9.81f},43);
    t.view("west-metopes",{-28.014f,11.527f,-1.006f},{-23.85f,11.705f,-1.82f},27);
    t.view("east-metopes",{28.462f,11.856f,1.543f},{23.85f,11.673f,2.783f},27);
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
    t.view("relief-detail",{14.92f,11.71f,10.983f},{14.617f,11.882f,9.818f},39);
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
    Sanctuary t(w,cut&&std::string_view(cut)=="2"?2:(cut&&std::string_view(cut)=="1"));
    platform(t);
    peristyle(t);
    chamber(t);
    dedication(t);
    offerings(t);
    fillets(t);
    gate(t);
    entablature(t);
    pediments(t);
    // 1 opens the boarding over the eastern trusses. 2 lifts the
    // whole roof clear for inspection of the fittings in the naos.
    if(t.section!=2) {
        frame(t);
        roofing(t);
    }
    cameras(t);
}
const WorldModule module{"temple",35,build};
} // namespace
} // namespace polis::temple
