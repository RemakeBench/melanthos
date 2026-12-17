#include "world.hpp"
#include "terrain.hpp"
#include "houses.hpp"
#include "architecture.hpp"
#include "cameras.hpp"
#include "geom.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <unordered_map>

namespace polis {
namespace {
using geo::Rng;
constexpr uint64_t seed=0x494b524941ull;
constexpr V3 centre{-127,34,-45}, X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr int rows=36;
constexpr float rise=15.f/rows, going=.75f, bottom=13.5f, top=bottom+rows*going;
constexpr float rear=41.58f;
constexpr float deck=1.f;
constexpr float plankWidth=(20.36f-10.06f)/52;
constexpr float extension=4*plankWidth, apron=10.06f-extension;
using View=std::string_view;

constexpr View bench="theatre.benches", stair="theatre.aisles",
    retaining="theatre.revetment", surface="theatre.orchestra", channel="theatre.drain",
    wings="theatre.parodoi", planks="theatre.platform", flight="theatre.stair",
    room="theatre.skene", entrance="theatre.doors", posts="theatre.porch",
    tiling="theatre.roof", climb="theatre.climb", terrace="theatre.walk";

float sq(float x) {return x*x;}
Tint tone(Tint t,float k) { return tint(untint(t)*k); }
float bed(V3 p) {return ground(p.x+centre.x,p.z+centre.z)-centre.y;}
float highest(const Tri& t,V3 p,float h) {
    V3 d=p-t.a;
    float det=t.e1.x*t.e2.z-t.e1.z*t.e2.x;
    if(fabsf(det)<1e-8f) return h;
    float a=(d.x*t.e2.z-d.z*t.e2.x)/det;
    float b=(t.e1.x*d.z-t.e1.z*d.x)/det;
    if(a>=0 && b>=0 && a+b<=1)
        return std::max(h,t.a.y+t.e1.y*a+t.e2.y*b);
    return h;
}

// Measure from the axis running north. Traverse east with increasing
// angle. Instead of the full circle of a later theatre, strike a shallower
// curve across the central wedges. Ease the cut back into the outer rays.
V3 arc(float r,float a,float y=0) {
    float v=saturate(1-sq(a/.657f));
    return V3{r*sinf(a),y,r*(.057f*v*v*v-cosf(a))};
}
float wing(float r) {return PI*.5f-.326f*(r-bottom)/(top-bottom);}
constexpr float rays[]={-58.f,-29.15f,-2.8f,23.0f,46.7f,61.5f};
constexpr int aisles=std::size(rays);
float centreline(int i) {return radians(rays[i]);}
float halfWidth(int i,float r) {
    return (.50f+.046f*cosf(i*1.8f)+.0082f*(r-bottom))/r;
}
float divide(int i,float r,float side) {
    if(i<0) return -wing(r);
    if(i>=aisles) return wing(r);
    return centreline(i)+side*halfWidth(i,r);
}
struct Span {
    int i;
    bool steps;
    float angle(float r,float u) const {
        float a=steps?divide(i,r,-1):divide(i-1,r,1);
        float b=steps?divide(i,r,1):divide(i,r,-1);
        return mix(a,b,u);
    }
    V3 at(float r,float u,float y=0) const {return arc(r,angle(r,u),y);}
};

constexpr V3 rehearsal[]={
    {-4.0f,0,1.68f}, {-5.21f,0,.24f}, {-5.613f,0,-1.284f}, {-2.75f,0,-4.58f},
    {-3.573f,0,-.28f}, {1.414f,0,1.09f}, {3.09f,0,2.12f},
    {4.63f,0,.141f}, {1.86f,0,-.874f}, {1.623f,0,-2.465f}, {6.038f,0,1.515f}, {6.894f,0,2.39f}
};
// Keep the rehearsed directions independent of changes in the floor mesh,
// the number of footprints and the distribution of sweepings.
constexpr float facing[]={
    3.07648349f,.466496348f,.605996966f,.370280594f,-.240651086f,-1.04890132f,
    -1.67807543f,2.66170645f,2.89644623f,-2.89348817f,-2.71547341f,-2.6946311f
};
static_assert(std::size(rehearsal)==std::size(facing));

struct Yard {
    World& w;
    Scene shop;
    arch::Kit kit;
    std::vector<MeshId> chips,weeds,rough,boards,masonry,scree,crust,straw,shingle;
    MeshId pin;
    explicit Yard(World& world):w(world),kit(shop) {}
    void place(View label,MeshId id,Affine a,Tint t=WHITE,Mat mat=INHERIT) {
        w.s.place(id,translate(centre)*a,mat,t,{},label);
    }
    void finish(View label,Mesh m,Affine a={}) {
        if(!m.tris.empty()) place(label,w.s.addMesh(label,std::move(m)),a);
    }
    void anchor(View tag,V3 p,float yaw) {
        w.anchors.push_back({std::string(tag),centre+p,yaw});
    }
    void view(View name,V3 eye,V3 target,float fov) {
        w.view("theatre-"+std::string(name),centre+eye,centre+target,fov);
    }

    // Broken granules, fragments of wedge spoil and a few shoots root
    // only in fine grit under a rear lip or in a joint in the coping.
    void smallParts() {
        Rng g(seed+21);
        for(int k=0;k<18;++k) {
            Mesh m;
            int n=5+g.index(4);
            float left=g.range(-.4f,.35f);
            V3 toe{0,-.39f,0},head{left,g.range(.42f,.78f),.08f};
            std::vector<V3> a,b;
            for(int i=0;i<n;i++) {
                float h=(i+g.range(-.33f,.25f))*TAU/n;
                V3 p{cosf(h),0,sinf(h)};
                a.push_back(p*g.range(.62f,1.0f)-Y*g.range(0,.21f));
                b.push_back(p*g.range(.42f,.82f)+head*g.range(.33f,.78f));
            }
            for(int i=0;i<n;i++) {
                int j=(i+1)%n;
                m.tri(toe,a[i],a[j],CRAG);
                m.quad(a[i],b[i],b[j],a[j],CRAG);
                m.tri(head,b[j],b[i],CRAG);
            }
            chips.push_back(w.s.addMesh("theatre.chip",std::move(m)));
        }
        // Larger fragments retain a few old bedding planes. Intersect
        // an irregular core with split faces, eroding each line of
        // fracture before the angular rock settles into the slope.
        for(int k=0;k<21;k++) {
            Mesh m;
            constexpr int n=25,layers=13;
            std::array<std::array<V3,n>,layers> mesh{};
            std::array<V3,11> cut{};
            for(int i=0;i<int(cut.size());i++) {
                float a=g.range(0,TAU);
                cut[i]=normalize(V3{cosf(a),g.range(-1.21f,.91f),sinf(a)})*g.range(1.03f,1.88f);
            }
            float face=g.range(.77f,1.27f);
            for(int j=0;j<layers;j++) {
                float theta=PI*(j/float(layers-1)-.5f);
                for(int i=0;i<n;i++) {
                    float a=(i+.31f*(j%2)+g.range(-.12f,.12f))*TAU/n;
                    V3 v{cosf(a)*cosf(theta),sinf(theta),sinf(a)*cosf(theta)};
                    float clip=std::max(1.f,face*dot(v,{.13f,1.37f,.46f}));
                    for(auto q:cut) clip=std::max(clip,dot(v,q));
                    float loss=.038f*sinf(a*4+j*1.17f)+g.range(-.033f,.031f);
                    mesh[j][i]=v*(1/clip+loss);
                    if(!j) mesh[j][i]=-Y*.532f;
                    if(j==layers-1) mesh[j][i]=Y*(1/clip);
                }
            }
            auto normal=[&](int i,int j) {
                if(j==0) return -Y;
                if(j==layers-1) return Y;
                return normalize(cross(mesh[j+1][i]-mesh[j-1][i],
                                       mesh[j][(i+1)%n]-mesh[j][(i+n-1)%n]));
            };
            for(int j=1;j<layers;j++) for(int i=0;i<n;i++) {
                int b=(i+1)%n;
                V3 p=mesh[j-1][i],q=mesh[j][i],r=mesh[j][b],s=mesh[j-1][b];
                auto t=tone(WHITE,.84f+.16f*j/layers);
                if(j<layers-1) m.smooth(p,q,r,normal(i,j-1),normal(i,j),normal(b,j),CRAG,t);
                if(j>1) m.smooth(p,r,s,normal(i,j-1),normal(b,j),normal(b,j-1),CRAG,t);
            }
            scree.push_back(w.s.addMesh("theatre.scree",std::move(m)));
        }
        // Slivers of the compacted surface levered up and broken by
        // sandals. Preserve their flat underside, crumbling edge and
        // slumped cap, pressed back into the softer earth below.
        Rng mud(seed+4821);
        for(int k=0;k<16;k++) {
            Mesh m;
            int n=8+mud.index(5);
            V3 centre=V3{mud.range(-.21f,.17f),.51f,mud.range(-.23f,.21f)};
            V3 toe=centre-Y*1.3f;
            std::vector<V3> base,rim;
            for(int i=0;i<n;i++) {
                float a=TAU*(i+mud.range(-.33f,.34f))/n;
                V3 v=V3{cosf(a),0,sinf(a)}*mud.range(.63f,1.18f);
                base.push_back(v-Y*.41f);
                rim.push_back(v*mud.range(.57f,.96f)+Y*mud.range(.094f,.65f));
            }
            for(int i=0;i<n;i++) {
                int j=(i+1)%n;
                m.tri(toe,base[i],base[j],CRAG,0x99826d);
                m.quad(base[i],rim[i],rim[j],base[j],CRAG,0xc7b59c);
                m.smooth(centre,rim[j],rim[i],Y,normalize(Y+rim[j]),normalize(Y+rim[i]),
                         CRAG,tone(0xffeee6,mud.range(.89f,1.01f)));
            }
            crust.push_back(w.s.addMesh("theatre.fines",std::move(m)));
        }
        // Worn shingle, broad on its bed and flattened on the exposed
        // side. Use the same screened aggregate for repairs to the
        // orchestra and the coarser deposits just below the spill.
        for(int k=0;k<17;k++) {
            Mesh m;
            constexpr int N=11;
            std::array<V3,N> a{},b{};
            float lean=mud.range(-.24f,.21f);
            for(int i=0;i<N;i++) {
                float v=TAU*(i+mud.range(-.19f,.19f))/N;
                a[i]=V3{cosf(v),0,sinf(v)}*mud.range(.87f,1.12f);
                b[i]=a[i]*mud.range(.46f,.83f)+Y*(.54f+lean*a[i].x+mud.range(-.07f,.08f));
            }
            auto normal=[](V3 p){return normalize(p+Y*(.38f+.89f*p.y));};
            for(int i=0;i<N;i++) {
                auto j=(i+1)%N;
                m.tri(-Y*.68f,a[i],a[j],CRAG,0xc2b1a3);
                auto blend=[&](V3 a,V3 b,V3 c) {
                    m.smooth(a,b,c,normal(a),normal(b),normal(c),CRAG);
                };
                blend(a[i],b[i],b[j]);blend(a[i],b[j],a[j]);
                blend({.13f,.771f,.071f},b[j],b[i]);
            }
            shingle.push_back(w.s.addMesh("theatre.shingle",std::move(m)));
        }
        for(int k=0;k<6;k++) {
            Mesh m;
            for(int j=0;j<7+k;j++) {
                float a=g.range(0,TAU);
                V3 dir{cosf(a),0,sinf(a)},side{dir.z,0,-dir.x};
                float h=g.range(.056f,.233f), l=g.range(.023f,.135f);
                V3 root=dir*.009f-Y*.016f;
                Tint col=g.chance(.48f)?0x998648:0xc7ba80;
                std::vector<V3> leaf;
                for(int i=0;i<=5;i++) {
                    float t=i*.2f;
                    V3 mid=root+dir*l*t*t+Y*h*(1.55f*t-.78f*t*t);
                    V3 dx=side*(.0009f+.011f*sinf(t*PI));
                    leaf.push_back(mid-dx);leaf.push_back(mid+dir*.0028f);leaf.push_back(mid+dx);
                }
                geo::sheet(m,3,6,leaf,.00042f,j%3?GRASS:LEAF,col);
            }
            weeds.push_back(w.s.addMesh("theatre.shoot",std::move(m)));
        }
        for(int k=0;k<7;k++) {
            Mesh m;
            for(int j=0;j<21+k*2;j++) {
                float a=g.range(-PI,PI),h=g.range(.067f,.232f);
                float reach=g.range(.03f,.142f);
                V3 dir{cosf(a),0,sinf(a)},side{dir.z,0,-dir.x};
                V3 root=dir*g.range(.006f,.037f)-Y*.039f;
                float droop=g.range(.37f,.78f);
                std::vector<V3> blade;
                for(int f=0;f<=5;f++) {
                    float t=.2f*f;
                    V3 p=root+dir*(reach*t*t)+Y*h*t*(1.38f-droop*t)-Z*(.016f*t*t);
                    V3 across=side*(.00064f+.0038f*(1-t*t));
                    blade.push_back(p-across);blade.push_back(p+across);
                }
                auto hue=g.chance(.33f)?0x96804c:0xf5d57e;
                geo::sheet(m,2,6,blade,.00038f,GRASS,tone(hue,g.range(.68f,1)));
            }
            straw.push_back(w.s.addMesh("theatre.stubble",std::move(m)));
        }
    }
    void chip(View name,Rng& g,V3 p,float size) {
        V3 dim{size,size*g.range(.48f,.99f),size*g.range(.51f,1.12f)};
        Affine pose=translate(p)*rotY(g.range(-PI,PI))*scale(dim);
        Tint t=tint(V3(1,.946f,.844f)*g.range(.42f,.98f));
        place(name,chips[g.index(chips.size())],pose,t,g.chance(.47f)?LIMESTONE:CRAG);
    }
    void pebble(View name,Rng& g,V3 p,float radius,Tint hue) {
        float h=g.range(.34f,.76f)*radius;
        auto pose=translate(p-Y*(h*.18f))*rotY(g.range(-PI,PI))*
                  scale({radius,h,radius*g.range(.53f,.92f)});
        place(name,shingle[g.index(shingle.size())],pose,tone(hue,g.range(.62f,1.09f)));
    }
    void tuft(View name,Rng& g,V3 p,float size) {
        auto pose=translate(p)*rotY(g.range(-PI,PI))*scale(size);
        auto& stock=size>1.98f?straw:weeds;
        place(name,stock[g.index(stock.size())],pose);
    }

    // Courses of stones dressed to their own radial joint lines. The
    // foot hollow is a lower seat for the feet of the next row. Abrasion
    // varies across a tread, strongest on the walking line in the aisle.
    // Each block has two end cuts, a true bearing plane, and a splayed
    // bottom sunk into the bed. Narrow chips gather where feet catch the
    // nosing. Older spalls are shallower and have been rubbed smooth.
    void seat(Mesh& m,Span span,float r0,float u0,float u1,float y,Rng& g,Rng& scatter) {
        auto start=m.tris.size();
        auto laid=[&](V3 p) {
            float h=-1;
            for(auto i=start;i<m.tris.size();++i) h=highest(m.tris[i],p,h);
            if(h>0) p.y=h-.002f;
            return p;
        };
        bool step=span.steps;
        float run=step?.5f*going:going, h=step?.5f*rise:rise;
        float front=g.range(-.016f,.019f);
        float width=(span.angle(r0,u1)-span.angle(r0,u0))*r0;
        float joint=g.range(.001f,.0071f)/width, end=std::min(.036f,g.range(.012f,.032f)/width);
        float bevel=g.range(.013f,.037f);
        float nick=g.range(.06f,.94f), scar=g.chance(.35f)?g.range(.034f,.098f):g.range(0,.021f);
        float roll=g.range(-.012f,.012f),settle=g.range(-.011f,.009f);
        float tread=step?g.range(.017f,.034f):g.range(.005f,.016f);
        float recess=step?.006f:g.range(.021f,.050f);
        float band=step?.0f:g.range(-.042f,.035f);
        float wear=step?g.range(.84f,1.01f):g.range(.59f,.89f);
        float fracture=g.range(.009f,.039f);
        float rake=g.range(-.009f,.009f);
        float damage=g.chance(.6f)?.054f:0;
        int damagedEnd=g.index(2);
        Tint base=tint(V3(.935f,g.range(.91f,1),g.range(.94f,1.1f))*wear);
        if(!step && g.chance(.043f)) base=g.chance(.5f)?0xf4e9dd:0x8e8980;
        // The seated party occupies the first seven courses of wedge
        // four. Preserve both the hip levels and the shallow shelves
        // beneath the feet, including their original dressed slopes.
        const bool occupied=!step && span.i==4 && y<=7*rise;
        Rng chisel(seed+int(1431*r0)+int(931467*u0)+span.i*241);
        V3 mid=span.at(r0,.5f*(u0+u1),y);
        float age=.55f*sinf(mid.x*.51f+mid.z*.73f)+.45f*sinf(mid.z*.94f-y*.22f);
        float traffic=step?1.f:saturate(.85f-std::min(u0,1-u1)*1.73f+.13f*age-.021f*y);
        // Adjacent blocks are taken from much the same bed. Leave
        // lengths of the older darker ledge between the replacements.
        Rng set(seed+int(1547*r0)+int(835967*u0)+span.i*449);
        float vein=.58f*sinf(.698f*r0+.33f*mid.x+1.05f*sinf(mid.z*.399f))+
                   .34f*cosf(.38f*mid.z-.17f*mid.x)+.21f*age;
        bool renewed=set.chance(.073f+.042f*vein);
        // Course the salvaged stone of the cut first. Dressed replacement
        // blocks retain their finer grain. Keep one bed colour through
        // each block, including the transition from crown to riser.
        Mat stock=renewed?LIMESTONE:CRAG;
        float chalk=(step?.976f:.939f)+.077f*vein+.235f*(untint(base).x-.69f);
        if(renewed) chalk=set.range(.725f,.787f);
        base=tint(V3(.94f,.964f,1)*clamp(chalk,.71f,1.f));
        float eroded=renewed?.201f:clamp(.57f+.22f*traffic+.19f*age+set.range(-.34f,.27f),.18f,1.f);
        float tool=set.range(0,TAU);
        float pitch=set.range(-.019f,.021f);
        float camber=set.range(-.006f,.018f);
        float wornSpan=set.range(.131f,.351f);
        float widthRatio=step?.58f:set.range(.37f,.59f);
        bool hewn=!occupied && !step;
        float scarWidth=.11f,corner=.1f;
        if(!occupied) {
            joint*=.87f;
            roll*=step?.59f:.61f;
            settle*=step?.67f:.85f;
            front*=1.13f;
            fracture*=.88f;
            bevel*=1+.26f*traffic;
            corner=chisel.range(.059f,.218f);
            damage*=chisel.chance(.43f+.25f*traffic)?chisel.range(.31f,1.44f):.06f;
            tread*=chisel.range(.52f,1.06f);
            bool dropped=chisel.chance(.112f+.149f*traffic);
            scarWidth=chisel.range(.058f,.207f);
            scar=dropped?chisel.range(.027f,.087f):sq(chisel.unit())*.019f;
            if(hewn) {
                scar*=.91f;
                recess=.029f+.041f*eroded+set.range(-.008f,.009f);
                end*=set.range(.85f,1.36f);
                front+=.016f*age-.024f*traffic;
                band*=1.31f;
            }
        }
        constexpr int N=16;
        constexpr float stations[]={0,0,.072f,.141f,.229f,.323f,.41f,.5f,.593f,
                                    .69f,.79f,.879f,.931f,1,1};
        std::array<V3,N> last{},row{},oldNormals{},normals{};
        // Use the same number of courses across seat and foot hollow.
        // Gather extra cuts only at a sheared edge or a lost corner.
        std::vector<float> sections;
        if(!occupied) {
            sections={0,end,1-end,1};
            for(int j=2;j<=int(std::size(stations))-3;++j)
                sections.push_back(stations[j]+chisel.range(-.014f,.014f));
            if(scar>.023f) {
                nick=clamp(nick,scarWidth,1-scarWidth);
                for(float d:{-.97f,-.51f,0.f,.29f,.84f})
                    sections.push_back(nick+d*scarWidth);
            }
            if(damage && end<.029f)
                sections.push_back(damagedEnd?1.f-end-.019f:end+.019f);
            std::sort(sections.begin(),sections.end());
            sections.erase(std::unique(sections.begin(),sections.end(),[](float a,float b){
                return b-a<.0041f;
            }),sections.end());
        }
        int M=occupied?int(std::size(stations))-1:int(sections.size())-1;
        float heel=step?.028f:chisel.range(.034f,.058f);
        float wearCentre=chisel.range(.36f,.66f);
        float wave=chisel.range(0,2*PI);
        float dent=chisel.range(.2f,.8f);
        float prevCut=0;
        for(int j=0;j<=M;j++) {
            float t=!occupied?sections[j]:j==1?end:j==M-1?1-end:stations[j];
            if(occupied && j>=2 && j<=M-2) t+=g.range(-.015f,.015f);
            float u=mix(u0,u1,mix(joint,1-joint,t));
            float breakage=scar*saturate(1.09f-std::abs(t-nick)*8.6f);
            if(!occupied) {
                float z=(t-nick)/scarWidth;
                float bend=saturate(1.11f-sq(z)*(z<0?.99f:1.5f));
                breakage=scar*chisel.range(.87f,1.15f)*bend;
            }
            float arris=j==0||j==M?fracture*g.range(.54f,.89f):0;
            float chip=damage*(occupied?saturate(1-std::abs(t-damagedEnd)*7.3f):
                               sq(saturate(1-std::abs(t-damagedEnd)/corner)));
            float cut=std::min((step?.047f:.116f),.53f*arris+breakage+chip);
            float polish=tread*saturate(1.f-sq(2.1f*(t-.51f)));
            float rubbed=saturate(.54f+.36f*sinf(t*5+wave)+.19f*cosf(t*9+age));
            float fold=sinf(t*11+tool)+.46f*sinf(29*t+wave)+.33f*cosf(t*17+mid.z);
            float split=saturate(1-std::abs(t-dent)*16.5f);
            float hollow=saturate(1-sq((t-wearCentre)/wornSpan));
            float wearLine=saturate(.24f+.49f*eroded+.38f*hollow+.29f*fold-.26f*rubbed);
            if(!occupied) polish=tread*saturate(1.f-sq(2.24f*(t-wearCentre)))*
                                  (.6f+rubbed*.59f+.32f*traffic);
            float brow=front+g.range(-.007f,.009f)*(occupied?1:.65f)+.49f*polish+rake*(2*t-1);
            float level=y+settle+roll*(2*t-1)-arris*.66f;
            float topFace=level-polish+g.range(-.0045f,.0049f)-.24f*cut;
            float lower=y-h-.08f, depth=step?.067f:.111f;
            float edge=brow+cut, back=run-.005f-arris*.62f;
            float round=bevel*(step?.86f:1.59f)*g.range(.83f,1.21f);
            float lip=step?.011f:.032f;
            if(!occupied) {
                topFace-=.19f*cut;
                round=std::min(step?.041f:.082f,round*(1+.46f*rubbed));
                lip*=.53f+.38f*rubbed;
                if(hewn) {
                    // The raised part is sat upon and the shelf behind
                    // takes sandals. Splay the face back into the earth
                    // below the projecting nose, leaving a rain shadow.
                    float sag=.006f*hollow*eroded+.004f*split+.002f*fold*eroded;
                    float shift=.49f*pitch*(2*t-1)+camber*2*t*(1-t)+sag;
                    brow+=shift;
                    edge=brow+cut;
                    lip=.053f-.025f*wearLine+.005f*fold;
                    round=clamp(round*(.19f+.49f*wearLine+.094f*fold),.006f,.041f);
                    topFace-=sag+.003f*wearLine;
                    depth=.131f+.055f*wearLine-.017f*fold;
                    lower-=.061f;
                }
            }
            // Ease the last palm-width towards an aisle. A short
            // chamfer, rubbed down on both edges of each flight, takes
            // the projecting corner off an otherwise flat-ended block.
            float exit=occupied?0:std::max(u0==0?1-t*width/.192f:0,
                                            u1==1?1-(1-t)*width/.192f:0);
            if(exit>0) {
                float returnCut=exit*(.067f+.036f*traffic+.023f*sinf(wave));
                topFace-=.41f*returnCut;
                edge+=returnCut;
                brow+=returnCut*.88f;
                lip*=1-.84f*exit;
            }
            auto p=[&](float s,float q){
                float edge=std::max(.0f,1-s*3.76f);
                float side=(j==0?1.f:j==M?-1.f:0);
                float retreat=side*(occupied?.46f:.18f)*end*edge*saturate((q-topFace+.22f)*5.18f);
                return span.at(r0+s,u+retreat*(u1-u0),q);
            };
            row={p(.052f+arris,lower),p(.038f+arris,lower+.064f),
                 p(.031f+arris+front,y-h+.025f),p(brow+.032f+.49f*cut,topFace-depth-.013f),
                 p(brow+.011f+.80f*cut,topFace-depth),p(edge-lip*.34f,topFace-depth*.78f),
                 p(edge-lip*.48f,topFace-.59f*round-.34f*cut),
                 p(edge-lip*.25f+.28f*round,topFace-.19f*round-.15f*cut),
                 p(edge+round,topFace-.07f*cut),
                 p(run*.36f,level-.51f*polish+g.range(-.006f,.004f)),
                 p(run*.59f+band,level-.45f*polish),
                 p(run*.64f+band,level-recess),
                 p(run*.865f,level-recess+g.range(-.005f,.003f)),
                 p(back-.023f,level-.68f*recess),p(back,level-recess-.021f),
                 p(back,lower)};
            if(!occupied) {
                // A projecting heel fits underneath the following lip.
                // Lower it before the crossing so its bed meets the
                // underside of the next stone without piercing the rise.
                row[0]=p(.034f+arris,lower);
                row[8]=p(edge+round,topFace-.07f*cut-.009f*split);
                row[9].y-=.015f*split;
                row[14]=p(back+heel,level-.091f+.006f*split);
                row[15]=p(back+heel,lower);
                if(hewn) {
                    float backrest=run*widthRatio+band+.009f*fold;
                    float dish=recess+.005f*fold*eroded+.011f*hollow;
                    float foot=level-dish;
                    row[2]=p(.031f+arris+.31f*front,y-h+.018f);
                    row[3]=p(brow+.064f+.22f*cut,topFace-depth-.011f);
                    row[4]=p(brow+.029f+.59f*cut,topFace-depth);
                    row[5]=p(edge-lip*.45f,topFace-depth*(.92f-.19f*wearLine));
                    row[6]=p(edge-lip*.53f,topFace-.85f*round-.13f*cut);
                    row[7]=p(edge-lip*.48f+.21f*round,topFace-.29f*round-.12f*cut);
                    row[8]=p(edge-lip*.32f+.68f*round,topFace-.003f*split);
                    float shoulder=std::max(edge+.72f*round+.038f,backrest);
                    float pad=std::max(edge+.71f*round+.018f,std::min(.237f,shoulder-.017f));
                    row[9]=p(pad,level-.55f*polish-.004f*wearLine-.002f*fold-.013f*exit);
                    row[10]=p(shoulder,level-.003f*wearLine-.14f*polish-.005f*exit);
                    row[11]=p(shoulder+.062f+.013f*fold,foot+.008f*wearLine);
                    row[12]=p(run*.855f,foot-.012f*hollow);
                    row[13]=p(back-.034f,level-.73f*dish);
                    row[14]=p(back+heel,level-.137f);
                }
            }
            V3 dir=normalize(span.at(r0,u+.008f)-span.at(r0,u-.008f));
            for(int i=0;i<N;i++) {
                V3 a=normalize(row[i]-row[(i+N-1)%N]),b=normalize(row[(i+1)%N]-row[i]);
                normals[i]=normalize(cross(dir,a+b));
            }
            if(j>0) for(int i=0;i<N;++i) {
                int k=(i+1)%N;
                // Rub the arris, let dust collect low in the footwell.
                // No transverse stripes or tints at the section cuts.
                float value=i<2?.71f:i<5?.878f:i<10?1.f:i==10?.855f:i<13?.751f:.71f;
                if(i==11 || i==12) value+=.027f*(g.unit()-.5f);
                if(i>=5 && i<=7) value*=.968f+.052f*rubbed;
                auto mat=tone(base,value);
                if(i>=5 && i<=12 && std::max(cut,prevCut)<.083f) {
                    auto cap=[&](V3 n,int l) {
                        if(hewn && l>=8 && l<=10) return normalize(n+Y*4.2f);
                        if(l==9) return normalize(n+Y*1.6f);
                        if(l==10 || l==11) return normalize(n+Y*.52f);
                        return n;
                    };
                    auto a=cap(oldNormals[i],i),b=cap(normals[i],i);
                    auto c=cap(normals[k],k),d=cap(oldNormals[k],k);
                    m.smooth(last[i],row[i],row[k],a,b,c,stock,mat);
                    m.smooth(last[i],row[k],last[k],a,c,d,stock,mat);
                } else m.quad(last[i],row[i],row[k],last[k],stock,mat);
            }
            if(j==0 || j==M) {
                V3 c=p(.49f*run,y-.58f*h);
                for(int i=0;i<N;i++) {
                    int k=(i+1)%N;
                    m.tri(c,j?row[k]:row[i],j?row[i]:row[k],stock,tone(base,.86f));
                }
            }
            last=row;oldNormals=normals;prevCut=cut;
        }
        if(!occupied && !step && y<15) {
            float dust=chisel.range(.08f,.88f);
            for(int i=0,n=chisel.index(15)+7;i<n;++i) {
                float t=clamp(dust+chisel.range(-.131f,.149f),.052f,.951f);
                auto p=laid(span.at(r0+run-.028f-chisel.range(.007f,.112f),mix(u0,u1,t),y-recess));
                chip(bench,chisel,p,chisel.range(.012f,.058f));
            }
            if(chisel.chance(.191f)) {
                float d=chisel.range(.076f,.94f);
                auto p=laid(span.at(r0+run-.035f,mix(u0,u1,d),y-recess));
                tuft(bench,chisel,p-Y*.016f,chisel.range(.65f,1.67f));
            }
            // Fine material stays where the stair meets the returns
            // and in the sheltered cut just behind a seat.
            if(u0==0 || u1==1) {
                bool wall=(span.i==0 && u0==0) || (span.i==aisles && u1==1);
                bool left=wall?span.i==0:u0==0;
                int count=wall?49:chisel.index(18)+7;
                for(int i=0;i<count;i++) {
                    float d=chisel.range(.011f,wall?.121f:.073f);
                    V3 p=laid(span.at(r0+chisel.range(.381f,.695f),
                              mix(u0,u1,left?d:1-d),y-recess));
                    float size=chisel.range(.014f,.066f);
                    auto pose=translate(p)*rotY(chisel.range(-PI,PI))*
                              scale({size,size*.36f,size*.62f});
                    place(bench,crust[chisel.index(crust.size())],pose,0xccbaa7);
                    if(wall && i<2 && chisel.chance(.48f))
                        tuft(bench,chisel,p-Y*.032f,chisel.range(2.05f,3.51f));
                }
            }
        }
        if(!step && y<15 && scatter.chance(.86f)) {
            float loc=scatter.range(.08f,.92f);
            float rad=scatter.range(.033f,.168f);
            int count=5+scatter.index(24);
            for(int j=0;j<count;j++) {
                float t=clamp(loc+scatter.range(-.11f,.11f),.062f,.943f);
                float h0=y+settle+roll*(2*t-1)-.95f*recess;
                float d=rad*scatter.unit()+.028f;
                chip(bench,scatter,laid(span.at(r0+run-d,mix(u0,u1,t),h0-.004f)),
                     scatter.range(.012f,.047f));
            }
            if(scatter.chance(.143f))
                tuft(bench,scatter,span.at(r0+run-.017f,mix(u0,u1,loc),y-recess-.01f),
                     scatter.range(.74f,1.73f));
        }
        if(!step && scatter.chance(.45f)) {
            float t=scatter.chance(.5f)?.032f:.968f;
            float a=scatter.range(.38f,.57f);
            for(int j=0;j<9;j++) {
                float f=t+scatter.range(-.013f,.033f)*(t>.5f?-1:1);
                float d=clamp(a+scatter.range(-.096f,.082f),.353f,.562f);
                float h0=y+settle+roll*(2*t-1)-(d<.56f+band?.006f:recess);
                chip(bench,scatter,laid(span.at(r0+run*d,mix(u0,u1,f),h0-.009f)),
                     scatter.range(.014f,.034f));
            }
            if(scatter.chance(.12f)) {
                float h0=y+settle+roll*(2*t-1)-.022f;
                tuft(bench,scatter,span.at(r0+.41f*run,mix(u0,u1,t>.5f?1:0),h0),
                     scatter.range(.65f,1.34f));
            }
        }
    }

    // Close every lift of compacted embankment at the grade break. An
    // additional lower landing under the intermediate aisle stones gives
    // both steps full bearing. Earth returns into the terrain at Y=-.22.
    void bedding(Mesh& m,Span span,float r,float nr,float y,int n) {
        V3 a,b;
        for(int i=0;i<=n;i++) {
            float t=i/float(n);
            V3 c=span.at(r,t,y),d=span.at(nr,t,y);
            auto foot=[](V3 p){p.y=-.22f;return p;};
            if(i) {
                m.quad(a,c,d,b,SOIL,0x7a6554);
                m.quad(foot(a),foot(c),c,a,SOIL,0x6c5642);
                m.quad(foot(d),foot(b),b,d,SOIL,0x725948);
                m.quad(foot(b),foot(d),foot(c),foot(a),SOIL);
            }
            if(i==0) m.quad(foot(d),foot(c),c,d,SOIL,0x745742);
            if(i==n) m.quad(foot(c),foot(d),d,c,SOIL,0x735444);
            a=c;b=d;
        }
    }

    // Slabs in the aisles have a dressed walking surface. The shallow
    // track of passing feet ends at a short projecting hood over a
    // raked riser. Set the tail below the following block and recess
    // the joint slightly to trap the fines washed down from above.
    void treadStone(Mesh& m,Span span,float r,float y,int row,Rng& g) {
        constexpr float run=going/2,h=rise/2;
        constexpr int n=16;
        using Section=std::array<V3,n>;
        Section last{};
        float cant=g.range(-.004f,.004f),set=g.range(-.003f,.003f);
        float place=g.range(-.006f,.006f), end=g.range(-.005f,.005f);
        float walked=.49f+.121f*sinf(row*.127f+span.i)+g.range(-.076f,.061f);
        float depression=g.range(.002f,.013f);
        float bevel=g.range(.0055f,.012f);
        float polish=g.range(.002f,.009f);
        float hood=g.range(.014f,.033f);
        float chip=g.chance(.44f)?g.range(.014f,.039f):g.range(.001f,.008f);
        float seat=g.chance(.41f)?g.index(2):g.range(.13f,.868f);
        float split=g.range(.041f,.136f);
        float grade=g.range(.882f,.995f);
        Tint limestone=tint(V3(.991f,.977f,.956f)*grade);
        std::vector<float> cuts{0,.014f,.975f,1};
        for(int j=1;j<24;j++) cuts.push_back((j+g.range(-.21f,.21f))/24);
        for(float d:{-.98f,-.66f,-.36f,0.f,.22f,.51f,.68f,1.f})
            cuts.push_back(saturate(seat+d*split));
        std::sort(cuts.begin(),cuts.end());
        cuts.erase(std::unique(cuts.begin(),cuts.end(),[](float a,float b){
            return b-a<.001f;
        }),cuts.end());
        for(float t:cuts) {
            float u=mix(-.0031f,1.0031f,t);
            float edge=eased((.021f-std::min(t,1-t))*51);
            float p=(t-seat)/split;
            float lost=chip*saturate(1-std::abs(p)*(p<0?1.16f:.87f))*g.range(.78f,1.09f);
            float walk=sq(saturate(1-sq((t-walked)/.246f)));
            float b=bevel+polish*walk+.003f*edge;
            float z=place+end*t+.003f*walk+lost+.008f*edge+g.range(-.0009f,.0009f);
            float height=y+set+cant*(2*t-1)-edge*.007f;
            auto q=[&](float d,float level){return span.at(r+d,u,level);};
            // The stone end keys under the seat. Keep a narrow bed
            // of road dirt at the heel, below the lip of the next step.
            float foot=height-.37f*lost-depression*walk;
            float heel=.082f+.018f*sinf(3.47f*t+row*.722f)+.021f*edge;
            float base=y-h-.089f;
            Section s={
                q(.037f,base),q(.038f,y-h-.034f),q(.029f+place,y-h+.009f),
                q(z+.019f,foot-.079f),q(z+.013f,foot-.072f),
                q(z-hood+.005f,foot-.065f),q(z-hood,foot-.059f),
                q(z-hood,foot-b),q(z-hood+.27f*b,foot-.41f*b),q(z-hood+b,foot),
                q(.092f,height-.78f*depression*walk-.075f*lost),
                q(.202f,height-.41f*depression*walk),q(run-heel,height-.005f),
                q(run+.008f,height-.029f),q(run+.047f,height-.073f),
                q(run+.047f,base)};
            if(t>0) for(int i=0;i<n;i++) {
                int k=(i+1)%n;
                float v=i<3?.65f:i<6?.733f:i==6?.821f:i<10?1.066f:
                        i<11?.946f:i==11?.811f:i==12?.526f:.446f;
                m.quad(last[i],s[i],s[k],last[k],CRAG,tone(limestone,v));
            }
            if(t==0 || t==cuts.back()) {
                V3 c=q(.17f,y-.126f);
                for(int i=0;i<n;i++) {
                    int k=(i+1)%n;
                    m.tri(c,t?s[k]:s[i],t?s[i]:s[k],CRAG,tone(limestone,.87f));
                }
            }
            last=s;
        }
        // Short haunches carry the cut ends of the neighbouring
        // blocks. Leave the full tread clear between the haunches.
        if(row%2==0) for(int side:{-1,1}) {
            float a=side<0?-.094f:.971f;
            float b=side<0?.029f:1.094f;
            auto v=[&](float z,float u,float h) {return span.at(r+z,u,y+h);};
            auto hue=tone(0xb5a992,g.range(.71f,.93f));
            geo::slab(m,v(-.004f,a,.006f),v(-.004f,b,.006f),v(.314f,b,.047f),
                      v(.314f,a,.047f),.362f,CRAG,.012f,hue);
        }
    }

    void audience() {
        // Surface levels recorded at the five planted positions. A change
        // here moves the seated silhouettes as well as both sandal soles.
        constexpr float heights[]={1.24431694f,1.23734975f,2.48998427f,2.49034834f,2.90720606f};
        int seated=0;
        for(int wedge=0;wedge<=aisles;wedge++) {
            Span span{wedge,false};
            Mesh m;
            Rng g(seed+3130+wedge),scatter(seed+139+wedge);
            for(int j=0;j<rows;j++) {
                float r=bottom+going*j, y=(j+1)*rise;
                float wid=(span.angle(r,1)-span.angle(r,0))*r;
                int n=std::max(1,int(roundf(wid/g.range(1.37f,1.84f))));
                bedding(m,span,r,r+going,y-rise-.062f,n*2+1);
                float t=0;
                for(int i=0;i<n;i++) {
                    float end=i+1==n?1:(i+1+g.range(-.255f,.255f))/n;
                    seat(m,span,r,t,end,y,g,scatter);
                    t=end;
                }
                if(wedge==4 && (j==2 || j==5 || j==6)) {
                    for(float u:j==6?std::vector<float>{.19f}:std::vector<float>{.38f,.51f}) {
                        V3 p=span.at(r+.207f,u,-.5f);
                        for(auto& t:m.tris) p.y=highest(t,p,p.y);
                        if(std::abs(p.y-heights[seated++])>1e-6f)
                            throw std::logic_error("theatre seat bearing");
                        anchor("seat",p,atan2f(-p.x,-p.z));
                    }
                }
            }
            finish(bench,std::move(m));
        }
        for(int i=0;i<aisles;i++) {
            Span span{i,true};
            Mesh m;
            Rng g(seed+717+i);
            for(int j=0;j<rows*2;j++) {
                float r=bottom+.5f*going*j,y=.5f*rise*(j+1);
                bedding(m,span,r,r+.5f*going,y-.5f*rise-.062f,2);
                treadStone(m,span,r,y,j,g);
            }
            finish(stair,std::move(m));
        }
    }

    // Individually split revetment stones. Four straight beds with
    // irregularly trimmed arrises and a coarser, sometimes proud face.
    // Local +Z is the exposed face and Y=0 the flat underside.
    void rocks(bool dressed) {
        Rng g(seed+4),cuts(seed+53);
        for(int j=0;j<32;j++) {
            Mesh m;
            constexpr int n=16;
            constexpr float layer[]={0,.023f,.059f,.125f,.203f,.344f,.524f,.72f,.842f,
                                      .921f,.962f,.994f,1};
            constexpr int layers=std::size(layer);
            std::array<std::array<V3,4*n>,layers> rings{};
            float curve[4*n],offset[4*n],topCut[4*n],baseCut[4*n];
            float crown=g.range(.019f,.039f),dent=g.range(.10f,.24f);
            int scar=g.index(4*n),hit=g.index(4*n);
            float phase=g.range(-PI,PI);
            float rake=cuts.range(-.013f,.013f),dressing=cuts.range(.061f,.128f);
            int chipped=cuts.index(4*n);
            for(int i=0;i<n*4;i++) {
                curve[i]=(i%n+g.range(.24f,.71f))/n;
                offset[i]=g.range(-.002f,.002f)+.008f*cosf(phase+.40f*i);
                auto flank=[&](int k) {
                    float depth=std::min(abs(i-k),4*n-abs(i-k));
                    return dent*saturate(1.17f-depth*.39f)+g.range(.024f,.067f);
                };
                topCut[i]=flank(scar);baseCut[i]=flank(hit);
                if(dressed) {
                    float distance=std::min(abs(i-chipped),4*n-abs(i-chipped));
                    topCut[i]=.55f*topCut[i]+dressing*saturate(1.34f-distance*.41f);
                    baseCut[i]*=.49f;
                    offset[i]*=.55f;
                }
            }
            for(int k=0;k<layers;k++) {
                auto& upper=rings[k];
                float h=layer[k];
                for(int i=0;i<4*n;++i) {
                    float bite=topCut[i]*sq(saturate((h-.752f)/.248f))
                              +baseCut[i]*sq(saturate(1-h/.225f));
                    float twist=g.range(-.0019f,.0019f);
                    V3 u[]={X,Z,-X,-Z};
                    float depth=.497f-offset[i]-bite*.4f+twist;
                    float y=h;
                    if(k&&k<layers-1) y+=g.range(-.047f,.047f)*4*h*(1-h);
                    float x=(curve[i]-.5f)*(1-.92f*bite)+twist;
                    if(i/n==2) depth+=crown*4*h*(1-h)*(1-3.88f*x*x)*
                                          (dressed?.384f:1.f)*
                                          (1+.24f*sinf(14*x+phase-5.3f*y));
                    if(dressed && i/n==2) {
                        float groove=saturate(1-std::abs(.43f+.16f*sinf(x*3+phase)-h)*6.1f);
                        depth-=groove*cuts.range(.001f,.018f);
                    }
                    upper[i]=u[i/n]*x+u[(i/n+3)%4]*depth+Y*y;
                    if(dressed) upper[i].x+=rake*(h-.5f);
                }
            }
            auto normal=[&](int k,int i) {
                auto v=rings[k][(i+1)%(4*n)]-rings[k][(i+4*n-1)%(4*n)];
                auto u=rings[std::min(layers-1,k+1)][i]-rings[std::max(0,k-1)][i];
                return normalize(cross(u,v));
            };
            for(int k=0;k<layers;k++) {
                auto& upper=rings[k];
                auto& lower=rings[std::max(0,k-1)];
                for(int i=0;i<4*n;++i) {
                    int l=(i+1)%(4*n);
                    if(k==0) m.tri({},upper[i],upper[l],LIMESTONE,0xc1b9ac);
                    else {
                        auto a=normal(k-1,i),b=normal(k,i),c=normal(k,l),d=normal(k-1,l);
                        Tint t=tone(WHITE,k<4?.75f+.063f*k:.99f);
                        m.smooth(lower[i],upper[i],upper[l],a,b,c,LIMESTONE,t);
                        m.smooth(lower[i],upper[l],lower[l],a,c,d,LIMESTONE,t);
                    }
                    if(k==layers-1) m.tri(Y,upper[l],upper[i],LIMESTONE);
                }
            }
            (dressed?masonry:rough).push_back(w.s.addMesh("theatre.quarry",std::move(m)));
        }
    }
    void bond(View label,Rng& g,V3 a,V3 b,V3 out,float h,float light=.84f,bool rim=false) {
        // A small irregular batter, but keep the top and bed horizontal.
        auto v=normalize(out);
        Affine placement{b-a,Y*h-v*g.range(.0f,.021f),out,(a+b)*.5f};
        Tint t=tint(V3(1,g.range(.93f,1.02f),g.range(.82f,1.02f))*light*g.range(.66f,1.08f));
        if(!rim) {
            placement.x*=1.009f;
            placement.y=Y*h+(placement.y-Y*h)*.44f;
            t=tint(V3(1,.974f,.926f)*(light*.69f+untint(t).x*.31f));
        }
        place(label,(rim?rough:masonry)[g.index(rough.size())],placement,t);
    }
    // A continuous packed heart keys into the cut, with courses of
    // alternating long stretchers and short tails stepping down each cheek.
    template<class Surface> void coursing(View label,Rng& g,Surface line,
                float a,float b,float y,float h,float depth,float length,float light=1) {
        int count=std::max(1,int(roundf((b-a)/length)));
        float q=a;
        for(int k=0;k<count;++k) {
            float next=k==count-1?b:mix(a,b,(k+1+g.range(-.26f,.26f))/count);
            float centre=(next+q)*.5f;
            V3 p=line(q,0),r=line(next,0);
            V3 u=line(centre,1)-line(centre,0);
            float d=depth+g.range(-.026f,.036f);
            auto base=u*(d*.46f)+Y*y;
            bond(label,g,p+base,r+base,u*d,h,light,label==retaining);
            q=next;
        }
    }
    // The upper cut shares the corners with the small trees rooted in
    // the original soil. Keep their root plates exposed and run the
    // foot of the slope between them. The tall cypresses at local
    // z = -47.5 are beyond the outer limit of this bank.
    static float fromRoots(V3 p) {
        constexpr V3 roots[]={{32.28f,0,.57f},{27.17f,0,6.2f},{42.12f,0,-18.75f},
            {39.55f,0,-25.08f},{-32.16f,0,2.26f},{-27.53f,0,8.8f},
            {-38.4f,0,-38.4f},{-32.4f,0,-39.3f},{-41.7f,0,-33.2f},
            {-42.2f,0,-27},{-41.f,0,-23.9f},{38,0,-38},{29.6f,0,-41.5f},
            {39,0,-30},{33.4f,0,-37.61f},{24.1f,0,-42.3f}};
        p.y=0;
        float d=100;
        for(auto q:roots) d=std::min(d,length2(p-q));
        return sqrtf(d);
    }
    static float eased(float v) {
        float t=saturate(v);
        return t*t*(3-2*t);
    }
    static float widthAt(float r,float side) {
        float bottom=std::min(2.31f+.78f*(r-13.5f),
            6.19f+.45f*cosf(r*.53f+side)+.58f*sinf(r*1.15f));
        float head=10.21f+.79f*cosf(r*.39f+side)+.36f*sinf(r*.89f);
        return mix(bottom,head,eased((r-21.2f)*.083f));
    }
    // Continue the lateral bank around the upper corner. Let the
    // sloping earth cover most of the wall beneath the coping. Expose
    // more of the courses in the two eroded channels.
    static float shoulderGrade(V3 p,float r,float d,float side) {
        float bare=bed(p);
        float t=saturate((d-.54f)/(widthAt(r,side)-.54f));
        float reach=eased((r-13.52f)*.87f);
        float shelf=.51f*cosf(1.14f*r+side)+.33f*sinf(r*.62f);
        float crest=(r-bottom)*rise/going+.147f+shelf;
        float shoulder=eased((r-30.f)*.124f);
        crest=mix(crest,std::min(15.25f,crest+.54f),shoulder);
        float slump=.28f*sinf(t*11+r*.84f)+.14f*sinf(t*19+r*.71f+side);
        float toe=mix((1-t*t)*(1-t*.47f),1-eased(t),shoulder);
        float high=mix(bare-.29f,std::max(bare-.29f,crest),
                     reach*saturate(toe+slump*t*(1-t)));
        float ripple=.098f*sinf(r*6+d)*cosf(4*d+.83f*r)+.056f*cosf(11*r+9*d);
        float leaned=high+ripple+.31f*aggregate(p,1.36f);
        return mix(bare-.31f,leaned,eased((fromRoots(p)-.9f)*.198f));
    }
    // Rain moves fines into the spaces between the radiating roots.
    // Preserve the original grade at the trunk axis. On a planted bench
    // the seat is level. On the hill follow the local dip at each foot.
    void rootBed(V3 centre,bool hillside,int site) {
        Rng g(seed+16842+site);
        Mesh fill;
        constexpr int n=70,k=33;
        std::array<V3,n> row{},prev{};
        float phase=g.range(0,TAU),angle=g.range(0,TAU);
        for(int j=0;j<=k;++j) {
            for(int i=0;i<n;++i) {
                float a=(i+g.range(-.176f,.18f))*TAU/n;
                float d=(j+g.range(-.25f,.21f))/k;
                float radius=.067f+.858f*d*(1+.056f*sinf(3*a+phase)+.051f*cosf(9*a));
                V3 p=centre+V3{radius*cosf(a),0,radius*sinf(a)};
                float base=hillside?bed(p):centre.y;
                float ridge=.045f*sinf(4*a+phase+2*d)+.036f*cosf(7*a-angle);
                float wash=.041f*aggregate(p,8.8f)+.019f*aggregate(p,20.1f);
                float h=(.175f+ridge)*eased((radius-.048f)*6.9f)*(1-eased(d*1.10f));
                h+=wash-.032f*(1-eased(d*10))-.086f*eased((d-.78f)*4.8f);
                p.y=base+h;
                row[i]=p;
                if(h<.014f || radius<.253f) continue;
                if(g.chance(.018f) && radius>.42f) {
                    float w=g.range(.061f,.184f);
                    auto pose=translate(p-Y*w*.37f)*rotY(angle+.35f*ridge)*
                        rotX(.26f+ridge)*scale({w*1.38f,w*.68f,.82f*w});
                    place(retaining,crust[g.index(crust.size())],pose,0xc9baa3);
                } else if(g.chance(.093f)) {
                    float size=g.range(.012f,.046f);
                    if(g.chance(.136f)) size=g.range(.052f,.112f);
                    pebble(retaining,g,p-Y*.005f,size,0xbead97);
                } else if(g.chance(.007f) && radius>.41f) {
                    tuft(retaining,g,p-Y*.024f,g.range(.42f,1.43f));
                }
            }
            if(j) for(int i=0;i<n;++i) {
                int t=(i+1)%n;
                float dust=.887f+.19f*aggregate(row[i],5.23f);
                fill.quad(prev[i],prev[t],row[t],row[i],SOIL,tone(0xc2a78c,dust));
            }
            prev=row;
        }
        // Trace the secondary roots over the heaved surface itself.
        // Branch where they turn, then bury the ends below the scree.
        size_t soil=fill.tris.size();
        auto seated=[&](V3 p,float offset) {
            p.y=hillside?bed(p):centre.y;
            for(size_t i=0;i<soil;i++) p.y=highest(fill.tris[i],p,p.y);
            return p+Y*offset;
        };
        int count=g.range(5,9);
        for(int i=0;i<count;++i) {
            float a=phase+TAU*(i+g.range(-.24f,.29f))/count;
            float length=g.range(.54f,.91f);
            float w=g.range(.032f,.076f), bend=g.range(-.38f,.37f);
            auto radial=[&](float t,float angle,float offset){
                float b=a+angle+bend*sinf(4*t);
                return seated(centre+V3{cosf(b),0,sinf(b)}*(.097f+t*length),offset);
            };
            std::vector<geo::Knot> path;
            for(int j=0;j<=10;j++) {
                float t=j*.1f;
                float width=w*(1.17f-t);
                float offset=.072f*(1-eased(4*t))-.29f*width-.071f*eased((t-.69f)*3.29f);
                path.push_back({radial(t,.017f*sinf(t*13),offset),width});
            }
            geo::tube(fill,path,BARK,10,0xa89178);
            if(i%3==1) continue;
            float turn=g.chance(.5f)?.46f:-.41f;
            auto fork=path[4];
            fork.radius*=.48f;
            geo::tube(fill,{fork,{radial(.53f,.27f*turn,-.009f),fork.radius*.85f},
                {radial(.62f,.61f*turn,-.003f),fork.radius*.62f},
                {radial(.74f,.78f*turn,-.008f),fork.radius*.42f},
                {radial(.81f,turn,-.051f),.004f}},BARK,7,0xb49b7c);
        }
        finish(retaining,std::move(fill));
    }
    void shoulders(float side) {
        Rng g(seed+(side>0?9108:9109));
        auto point=[&](float r,float d){return arc(r,side*(wing(r)+d/r));};
        std::vector<V3> planting;
        auto oil=[&](float r,float d) {
            V3 p=point(r,d);p.y=shoulderGrade(p,r,d,side)+.24f;
            planting.push_back(p);anchor("tree",p,0);
        };
        if(side>0) {oil(25.82f,2.87f);oil(33.17f,2.67f);oil(38.76f,2.67f);}
        else {oil(29.39f,2.92f);oil(36.17f,3.13f);}
        constexpr int N=78,M=264;
        std::array<V3,N+1> previous{},row{};
        Mesh fill;
        for(int i=0;i<=M;i++) {
            float r=mix(13.47f,rear+.62f,i/float(M));
            for(int j=0;j<=N;j++) {
                float da=i==0||i==M?0:g.range(-.028f,.029f);
                float d=mix(.17f,widthAt(r,side),(j+(j==0||j==N?0:g.range(-.21f,.21f)))/N);
                V3 p=point(r+da,d);
                float y=shoulderGrade(p,r+da,d,side),nearest=fromRoots(p);
                for(auto site:planting) {
                    float range=hypotf(site.x-p.x,site.z-p.z);
                    float t=saturate((1.97f-range)*1.13f);
                    y=mix(y,site.y,t*t*(3-2*t));
                    nearest=std::min(nearest,range);
                }
                float bare=bed(p);
                p.y=y;
                row[j]=p;
                if(i && j) {
                    V3 a=previous[j-1],b=previous[j],c=row[j-1];
                    float k=.837f+g.range(-.092f,.099f)+.068f*sinf(1.41f*r+d);
                    Tint t=tint(V3(.952f,.917f,.831f)*k);
                    if(side>0) fill.quad(a,b,p,c,SOIL,t);
                    else fill.quad(a,c,p,b,SOIL,t);
                    // A low curtain sinks through the bare ground near
                    // the inside joint with the wall.
                    if(j==1) {
                        V3 foota=a,footc=c;
                        foota.y=bed(a)-.31f;footc.y=bed(c)-.31f;
                        fill.quad(a,c,footc,foota,SOIL,0x75593b);
                    }
                    if(i==M) {
                        V3 base=p,heel=c;
                        base.y=bed(p)-.34f;heel.y=bed(c)-.34f;
                        fill.quad(c,p,base,heel,CRAG,0xbc9e79);
                    }
                }
                if(y<bare+.008f || nearest<.94f || d<.79f || r>=rear+.23f) continue;
                float ledge=saturate(.4f+.56f*cosf(1.29f*r-1.03f*d)+.35f*cosf(r*3.7f+d*.41f));
                if(g.chance(.014f+.062f*ledge)) {
                    float size=g.range(.047f,.236f);
                    if(nearest>1.41f && d>1.59f && g.chance(.24f))
                        size=g.range(.211f,.676f);
                    if(r>38) size=std::min(size,.43f);
                    V3 scale3{size,g.range(.62f,1.04f)*size,g.range(.76f,1.36f)*size};
                    Affine axis=translate(p-Y*(.091f*size))*rotY(g.range(-.58f,.71f))
                              *rotZ(g.range(-.12f,.42f)*side)*scale(scale3);
                    place(retaining,scree[g.index(scree.size())],axis,
                          tone(0xd7ccb3,g.range(.53f,.97f)),g.chance(.78f)?CRAG:LIMESTONE);
                } else if(g.chance(.119f)) {
                    chip(retaining,g,p,g.range(.019f,.084f));
                } else if(g.chance(.018f+.137f*ledge)) {
                    tuft(retaining,g,p-Y*.043f,g.range(.78f,3.44f));
                }
            }
            previous=row;
        }
        finish(retaining,std::move(fill));
        int site=side>0?5:0;
        for(auto p:planting) rootBed(p,false,site++);
    }
    // The two short retaining walls start with a return facing the
    // entrance. Short headers run into the packed bank behind the face.
    // The longer front stretches tie those headers together.
    void returns(float side) {
        Rng g(seed+(side<0?3401:3402));
        Rng set(seed+(side<0?25614:25615));
        auto line=[&](float x,float z){return V3{x*side,0,.22f+z+.07f*(x-bottom)};};
        auto back=[&](float z,float x){return V3{side*(bottom+.05f+x),0,z};};
        for(int j=0;j<4;j++) {
            float y=-.144f+j*.25f, end=20.61f-.37f*j;
            float start=bottom+(j%2?.59f:.081f);
            if(j%2) coursing(retaining,g,back,.16f,1.33f,y,.25f,.552f,.91f,.71f);
            coursing(retaining,g,line,start,end,y,.25f,.74f-.04f*j,.63f+.07f*j,.68f);
            if(!(j%2)) {
                auto p=line(bottom+.044f,.912f);
                bond(retaining,g,p+Y*y,p+Y*y+X*side*1.171f,Z*.502f,.25f,.741f);
            } else {
                // Carry the ends of the long returns on both sides
                // of the quoin. Stretchers alternate with headers.
                auto p=line(bottom+.569f,.889f)+Y*(y-.003f);
                bond(retaining,set,p,p+X*side*.717f,Z*.469f,.255f,.69f);
            }
            auto backfill=line(bottom+.112f,.381f)+Y*y;
            bond(retaining,set,backfill,backfill+side*X*.94f,Z*.484f,.25f,.52f);
            for(float x=start+1.04f;x<end-.26f;x+=1.73f) {
                V3 p=line(x,.58f)+Y*y;
                bond(retaining,g,p-X*.221f,p+X*.221f,Z*.63f,.243f,.78f);
            }
        }
        // Press a course of split footstones under the exposed corner.
        // Shallow wedged stones in front retain earth at its bearing.
        V3 edge=line(bottom+.016f,1.163f);
        bond(retaining,set,edge-.176f*Y,edge+1.073f*side*X-.176f*Y,Z*.527f,.271f,.598f);
        for(int i=0;i<3;i++) {
            V3 a=edge+(.043f+.342f*i)*side*X+Z*.304f;
            bond(retaining,set,a-.117f*Y,a-.117f*Y+.341f*side*X,
                 Z*set.range(.197f,.304f),set.range(.178f,.229f),.607f);
        }
        for(int i=0;i<152;++i) {
            V3 p=edge+side*X*set.range(-.074f,1.222f)+Z*set.range(.424f,.626f);
            pebble(retaining,set,p,set.range(.012f,.068f),0xc9ae8d);
            if(set.chance(.097f)) tuft(retaining,set,p-Y*.021f,set.range(.51f,1.16f));
        }
        // Rough battered apron stones sit in the compacted earth, with
        // washed fines and patches of grass along the lowest joint.
        for(int j=0;j<48;++j) {
            float x=g.range(13.59f,19.31f);
            V3 p=line(x,g.range(.63f,.92f));
            float h=g.range(.07f,.23f);
            place(retaining,scree[g.index(scree.size())],translate(p-Y*(h*.06f))*
                  rotY(g.range(-.67f,.47f))*scale({h*1.24f,h,h*.91f}),0xb09677);
            if(g.chance(.43f)) tuft(retaining,g,p+Z*.117f-Y*.023f,g.range(.68f,1.88f));
        }
    }

    // The uphill lane runs straight across the slope between houses
    // and cypresses. The diagonal approach passes between two trees.
    static float spine(float z) {
        return -4.50f+(z+41.32f)*(4.30f/7.715f);
    }
    static float cutLane(V3 p) {
        return eased((std::abs(p.x-spine(p.z))-1.29f)*.994f);
    }

    // A ledge is a wedge from the same dipping bed as its neighbours.
    // Several oblique fractures interrupt its front. The talus below
    // exposes the lower return and a few chips from the overhang.
    void ledges(const Mesh& bank) {
        // Take the finished bank as the lower envelope. The soil dips
        // by several metres behind a tree, so a common absolute sill
        // there would turn the back of the shelf into a vertical fin.
        std::array<std::vector<const Tri*>,96*48> bins;
        for(auto& tri:bank.tris) {
            auto a=tri.a,b=a+tri.e1,c=a+tri.e2;
            for(int x=int(std::min({a.x,b.x,c.x})+48);x<=int(std::max({a.x,b.x,c.x})+48);x++)
                for(int z=int(-std::max({a.z,b.z,c.z}));z<=int(-std::min({a.z,b.z,c.z}));z++)
                    if(x>=0 && x<96 && z>=0 && z<48) bins[96*z+x].push_back(&tri);
        }
        auto surface=[&](V3 p) {
            float h=bed(p);
            for(auto tri:bins.at(int(-p.z)*96+int(48+p.x))) h=highest(*tri,p,h);
            return h;
        };
        Mesh stone;
        Rng g(seed+80416);
        for(int layer=0;layer<4;layer++) {
            float start=-1.229f;
            while(start<1.219f) {
                float end=std::min(1.224f,start+g.range(.023f,.101f));
                float run=rear*(end-start);
                float fracture=g.range(.1f,.9f),notch=g.range(.048f,.16f);
                float parting=g.range(.76f,1.21f),batter=g.range(-.22f,.14f);
                float slump=g.range(-.2f,.17f);
                float phase=g.range(0,TAU);
                float skew=g.range(-.419f,.41f), drift=g.range(-.111f,.089f);
                auto hue=tone(0xf4ebe2,g.range(.741f,1.02f));
                int n=std::max(16,int(run*9.2f)),s=19;
                std::array<V3,19> prev{},row{};
                bool split=g.chance(.31f);
                for(int i=0;i<=n;i++) {
                    float t=i/float(n);
                    float u=t+(i==0||i==n?0:g.range(-.19f,.19f)/n);
                    float a=mix(start+.00054f,end-.00048f,u);
                    V3 outward{sinf(a),0,-cosf(a)};
                    float spread=std::min(14.21f,45.64f/std::max(std::abs(outward.x),-outward.z)-rear);
                    V3 edge=outward*(rear+.51f);
                    float roll=aggregate(edge,.147f)+.57f*aggregate(edge,.527f);
                    float high=.201f*sinf(13.71f*a)+.167f*cosf(26.33f*a+.31f*layer);
                    float fault=saturate(1-std::abs((u-fracture)/notch));
                    float erode=sq(saturate(1-std::min(t,1-t)*run*2.94f));
                    float splitDepth=(split?.58f:.16f)*fault+.36f*erode;
                    float wear=.116f*aggregate(edge,2.43f)+.036f*sinf(31*u+phase);
                    float advance=.198f+.213f*layer+.124f*roll+.053f*sinf(a*21.7f+layer)+drift+
                                  .05f*skew*(2*u-1);
                    float outer=clamp(advance*spread+wear-.57f*splitDepth,.71f,spread-.09f);
                    float reach=std::min(.98f+.12f*layer+.21f*parting,.13f*spread+.584f);
                    float base=std::max(.45f,outer-reach);
                    float y=15.362f+high-.69f*layer+.35f*roll+slump-.52f*splitDepth+wear;
                    float depth=parting*(.74f+.097f*layer);
                    float joint=std::min(.37f,outer-base);
                    V3 p0=outward*(rear+base),p1=outward*(rear+outer);
                    V3 p2=.5f*(p0+p1);
                    float exposed=.516f+.171f*roll+.126f*slump+.48f*high-.31f*splitDepth;
                    float local=std::min({surface(p1)+exposed,surface(p2)+.86f,
                                          surface(p0)+.69f});
                    float peel=std::min({15.391f,y+skew*(u-.5f),local})-.016f;
                    float distance=std::min({fromRoots(p0),fromRoots(p1),fromRoots(p2)});
                    float gap=eased((distance-.967f)*.61f)*eased(std::min(u,1-u)*run*3.7f)*
                              std::min({cutLane(p0),cutLane(p1),cutLane(p2)});
                    // Sink both ends into the underlying soil. Leave a
                    // ledge of earth to either side of a tree socket.
                    auto pt=[&](float d,float y) {
                        V3 p=outward*(rear+d);
                        float ground=surface(p)-.227f;
                        p.y=mix(ground+y*.5f,
                            std::min(15.427f,peel+y+g.range(-.019f,.02f)),gap);
                        return p;
                    };
                    float heel=outer-.46f*joint;
                    float broken=joint*(.113f+.19f*erode+.115f*fault);
                    float batterOut=.014f*sinf(phase+13*u)+.06f*batter;
                    auto toe=[&](float distance,float vertical) {
                        V3 p=pt(distance,vertical);
                        p.y=std::min(p.y,surface(p)+vertical*.39f);
                        return p;
                    };
                    float support=base+.53f*(outer-base);
                    row={pt(base,-depth*1.31f),pt(base,-.25f),
                         pt(mix(base,outer,.23f),-.057f),pt(mix(base,outer,.47f),wear*.32f),
                         pt(heel,.009f),pt(outer-broken,-.036f-splitDepth*.27f),
                         pt(outer,-.128f-splitDepth*.26f),
                         pt(outer-.029f+batterOut,-.321f*depth),
                         pt(outer-.086f+wear,-.419f*depth),
                         pt(outer-.059f+wear,-.455f*depth),
                         pt(outer-.034f+wear,-.537f*depth),
                         pt(outer-.089f,-.73f*depth),
                         pt(outer-.142f,-.806f*depth),
                         pt(outer-.124f,-.88f*depth),
                         pt(outer-.174f,-1.14f*depth),pt(support+.037f,-1.27f*depth),
                         toe(support+.022f,-1.37f*depth),
                         toe(base+.013f,-1.38f*depth),pt(base+.017f,-1.27f*depth)};
                    if(i>0) for(int k=0;k<s;k++) {
                        int j=(k+1)%s;
                        float shade=k==8?.513f:k==12?.671f:k<6?.991f:.906f;
                        V3 w=normalize(cross(row[k]-prev[k],row[j]-row[k]));
                        V3 v=normalize(cross(row[j]-prev[k],prev[j]-prev[k]));
                        V3 blend=normalize(w+v);
                        auto tint=tone(hue,shade);
                        stone.smooth(prev[k],row[k],row[j],blend,w,blend,CRAG,tint);
                        stone.smooth(prev[k],row[j],prev[j],blend,blend,v,CRAG,tint);
                    }
                    if(i==0 || i==n) {
                        V3 c=(row[2]+row[12])*.5f;
                        for(int k=0;k<s;k++) {
                            int j=(k+1)%s;
                            stone.tri(c,i?row[j]:row[k],i?row[k]:row[j],CRAG,tone(hue,.78f));
                        }
                    }
                    if(gap>.78f && row[3].y>surface(row[3]) && g.chance(.58f)) {
                        V3 p=mix(row[3],row[4],g.range(.02f,.81f));
                        float size=g.range(.033f,.238f);
                        size=std::min({size,(15.474f-p.y)*.84f,(45.82f-std::max(std::abs(p.x),-p.z))*.44f});
                        if(size>.023f) {
                            auto pose=translate(p-Y*.213f*size)*rotY(-a+.22f)*
                                scale({size*1.33f,size*.71f,size*.97f});
                            place(retaining,crust[g.index(crust.size())],pose,hue);
                        }
                        // Soil gathers at the break in the bed. Small
                        // patches of dry grasses grow through the shale.
                        if(layer && p.y<15.1f && g.chance(.19f+.15f*roll)) {
                            float stem=std::min({g.range(1.26f,3.87f),(15.44f-p.y)*3.27f,
                                        (45.85f-std::max(std::abs(p.x),-p.z))*3.48f});
                            if(stem>.74f) {
                                tuft(retaining,g,p-Y*.043f,stem);
                                auto lump=translate(p-Y*.073f)*rotY(phase)*scale({.16f,.17f,.143f});
                                place(retaining,crust[g.index(crust.size())],lump,0x937452,SOIL);
                            }
                        }
                    }
                    prev=row;
                }
                start=end;
            }
        }
        finish(retaining,std::move(stone));
    }

    // Retained, folded beds connect the ridge to the town. At either
    // shoulder the apron widens into the unbuilt corner. Cross the
    // old dressed grade in the centre and soften the edges of the cut.
    void tailings() {
        Rng g(seed+7812);
        float bound=wing(rear);
        constexpr int M=886,N=61;
        Mesh m;
        std::array<V3,N+1> last{},row{};
        for(int i=0;i<=M;i++) {
            float a=1.558f*(2.f*i/M-1);
            float flank=(std::abs(a)-bound)*rear;
            float side=signNZ(a);
            // Follow the slopes well back on both flanks while
            // remaining inside the theatre site and off the lanes.
            float toe=45.51f/std::max(std::abs(sinf(a)),cosf(a))-rear;
            toe=std::min(toe,17.1f+1.6f*cosf(a*16.1f)+1.1f*sinf(a*13));
            float hollow=.74f*sq(eased((cosf(a*8.53f+.29f)-.64f)*2.79f));
            float ridge=15.12f+.36f*cosf(a*15)+.29f*sinf(a*28.4f)-hollow;
            float start=flank<.01f?.43f:.145f;
            float joint=shoulderGrade(arc(rear,a),rear,std::max(.13f,flank),side);
            float reach=1-eased((flank-2.68f)/10.47f);
            for(int j=0;j<=N;j++) {
                float t=j/float(N),d=mix(start,toe,t);
                float b=a+(i && i<M?g.range(-.00091f,.00091f):0);
                V3 p={(rear+d)*sinf(b),0,-(rear+d)*cosf(b)};
                float bare=bed(p);
                float density=aggregate(p,.43f)+.45f*aggregate(p,1.39f);
                float stratum=sinf(.58f*p.x-.24f*p.z+.47f*cosf(2.64f*p.z));
                float bench=aggregate(p,.213f)+.54f*stratum;
                float outer=std::abs(p.x);
                float pockets=eased((fromRoots(p)-.92f)*.178f);
                float shelf=mix(eased(t),t,.63f)+.082f*bench*sinf(t*PI);
                float seams=aggregate(p,.709f)*.19f+.13f*stratum;
                float path=t+.07f*seams;
                float stair=.173f*eased((path-.232f)*11)+.349f*eased((path-.449f)*9)+
                            .478f*eased((path-.764f)*5.47f);
                shelf=mix(shelf,stair,.714f*eased((1.32f-std::abs(a))*3.31f));
                float top=ridge+.29f*density+.29f*bench-.133f*d;
                top=mix(top,joint-.29f*d,eased((flank+.44f)*.99f)*(1-eased(d*.31f)));
                float cut=bare-.32f;
                float layer=std::max(.0f,top-cut)*reach*(1-shelf);
                float roll=aggregate(p,3.84f)*.137f+.23f*density+g.range(-.014f,.018f);
                p.y=std::min(15.33f,cut+(layer+roll)*pockets*cutLane(p));
                row[j]=p;
                if(i&&j) {
                    auto t=tone(0xb79c83,g.range(.91f,1.08f)+.19f*density+.09f*bench);
                    auto mat=bench>.154f && layer>.39f?CRAG:SOIL;
                    m.quad(last[j-1],row[j-1],p,last[j],mat,t);
                    if(i==M) m.quad(row[j-1],p,p-Y*.44f,row[j-1]-Y*.44f,SOIL,t);
                }
                if(p.y<bare+.025f || d<.89f || j>N-2 || pockets<.11f || cutLane(p)<.94f) continue;
                float peat=saturate(.34f+.84f*density-.31f*bench);
                if(g.chance(.011f+.058f*saturate(.32f+density+.5f*bench))) {
                    float r=g.range(.057f,.31f);
                    bool bedrock=g.chance(.171f) && pockets>.64f && d>1.69f;
                    if(bedrock) r=g.range(.439f,.957f);
                    // Allow the coping to silhouette without loose
                    // material breaking the bronze bowl match.
                    r=std::min({r,(15.455f-p.y)*.93f,(45.99f-std::max(outer,-p.z))*.43f});
                    if(r<.039f) continue;
                    place(retaining,scree[g.index(scree.size())],
                        translate(p-Y*(r*.24f))*rotY(bedrock?.19f:-b)*rotX(g.range(-.36f,.21f))*
                        scale({r*(bedrock?1.88f:1.33f),r*.83f,r*.86f}),tone(0xc8bda4,g.range(.61f,1.03f)));
                } else if(g.chance(.021f+.178f*peat)) {
                    float size=std::min(g.range(.64f,4.31f),(15.54f-p.y)*3.04f);
                    tuft(retaining,g,p-Y*.049f,size);
                }
            }
            last=row;
        }
        ledges(m);
        finish(retaining,std::move(m));
    }

    // A short public stair keys into the lane uphill. Each step is
    // supported across its width on compacted fill between staggered
    // courses. Cap the two cheeks separately to keep grit off the path.
    void diagonal() {
        Rng g(seed+9022);
        Mesh flight,sill;
        constexpr float street=housing::street(-94)-centre.y;
        constexpr float high=15.934f,low=14.993f;
        constexpr float z0=-49.035f,z1=-42.42f,z2=-40.963f;
        constexpr float up=(high-street)/21,down=(high-low)/5;
        auto p=[](float z,float u,float y) {return V3{spine(z)+u,y,z};};
        auto slab=[&](Mesh& mesh,float a,float b,float l,float r,float top,float depth,
                      Mat mat,float bevel,Tint hue,float skew=0.f) {
            geo::slab(mesh,p(a,l,top),p(b,l+skew,top),p(b,r+skew,top),p(a,r,top),
                      depth,mat,bevel,hue);
        };
        auto step=[&](Mesh& mesh,float a,float b,float top,int j,int dir) {
            float left=-1.01f,part=j%2?g.range(-.29f,.093f):g.range(.116f,.33f);
            for(float right:{part,1.01f}) {
                // A broken nose returns beneath the walking plane and
                // finishes below the bed of the next stone.
                float pitch=g.range(-.004f,.004f);
                float loss=g.range(.007f,.035f),nick=g.range(.13f,.91f);
                float radius=g.range(.006f,.018f);
                auto hue=tone(0xddd3bc,g.range(.697f,1.03f));
                std::array<V3,11> last{};
                for(int i=0;i<=21;i++) {
                    float t=i/21.f;
                    float u=mix(left+.002f,right-.002f,t);
                    float wear=sq(saturate(1-sq((u+.14f*sinf(.6f*j))/.49f)));
                    float cut=loss*sq(saturate(1-std::abs(t-nick)*5.86f));
                    float lip=g.range(.014f,.021f)-cut;
                    float y=top+t*pitch-.004f*wear-(i==0||i==21?.006f:0);
                    float f=y-.008f*wear-.56f*cut;
                    float c=dir>0?a:b;
                    auto q=[&](float z,float h){return p(c+dir*z,u,h);};
                    float d=b-a;
                    std::array<V3,11> row{q(.021f,top-.302f),q(.011f,top-.179f),
                        q(.009f,f-.077f),q(-lip,f-.058f),q(-lip,f-radius),
                        q(-lip+radius,f),q(.103f,y-.005f*wear),q(d-.054f,y),
                        q(d+.004f,y-.013f),q(d+.031f,y-.093f),q(d+.031f,top-.302f)};
                    for(int k=0;k<11;k++) {
                        int l=(k+1)%11;
                        if(i) {
                            auto v=tone(hue,k<4?.736f:k<7?1.f:.746f);
                            if(dir>0) mesh.quad(last[k],last[l],row[l],row[k],CRAG,v);
                            else mesh.quad(last[k],row[k],row[l],last[l],CRAG,v);
                        }
                        if(i==0 || i==21) {
                            V3 mid=q(d*.5f,y-.159f);
                            mesh.tri(mid,row[k],row[l],CRAG,tone(hue,.72f));
                        }
                    }
                    last=row;
                }
                left=right;
            }
        };
        float base=z0;
        std::vector<V3> walking;
        auto record=[&](float z,float y) {
            for(float u:{-.862f,-.64f,-.27f,0.f,.318f,.562f,.862f})
                walking.push_back(p(z,u,y));
        };
        for(int i=0;i<=20;i++) {
            float end=z0+(i+1)*((z1-z0-.466f)/21)+(i>=10?.466f:0.f);
            float y=street+up*i;
            record(mix(base,end,.55f),y);
            float bedLevel=100;
            for(float z:{base,end}) for(float u:{-1.3f,0.f,1.3f})
                bedLevel=std::min(bedLevel,bed(p(z,u,0)));
            float depth=y-bedLevel+.39f;
            if(depth<.52f || up<.15f || up>.204f) throw std::logic_error("upper stair bed");
            slab(flight,base-.008f,end+.008f,-1.079f,1.079f,y-.234f,depth,SOIL,.004f,0x786250);
            if(i==0) slab(flight,base,end,-1.006f,1.006f,y,.352f,CRAG,.011f,0xc6b99f);
            else step(flight,base,end,y,i,1);
            for(int side:{-1,1}) {
                float lo=side<0?-1.366f:.966f;
                float hi=side<0?-.966f:1.366f;
                float at=y+g.range(.123f,.173f);
                float heel=bedLevel-.269f;
                float speed=g.range(.011f,.035f);
                int count=std::max(2,int(ceilf((at-heel)/.371f)));
                float rise=(at-heel)/count;
                for(int j=0;j<count;j++) {
                    float toe=g.range(-.037f,.011f);
                    float n=hi+speed+g.range(-.013f,.013f);
                    // Carry a header over the joint in the course
                    // below. Turn the outermost stones back into the
                    // bank, keeping their inner edge out of the stair.
                    float tie=(j%2 && i>0)?.124f:0;
                    float tail=j==count-1?.212f:(j==1 && i%3==0)?.093f:0.f;
                    slab(flight,base-.008f-tie,end+.013f,lo+toe-(side<0?tail:0),
                         n+(side>0?tail:0),at-j*rise,rise+.009f,
                         CRAG,g.range(.009f,.028f),tone(0xb9a68a,g.range(.67f,1.09f)),0);
                }
                if(i>0) {
                    // Retain the fill at both toes. Set shallow broken
                    // fragments between the stepped foot and its bed.
                    Rng debris(seed+34221+i*7+side);
                    for(int j=0;j<18;j++) {
                        float z=debris.range(base,end);
                        V3 foot=p(z,side*debris.range(1.354f,1.65f),0);
                        foot.y=bed(foot);
                        if(j==0 && i%3==0) tuft(climb,debris,foot,debris.range(.76f,2.19f));
                        else {
                            float size=debris.range(.017f,.186f);
                            auto pose=translate(foot-Y*(.19f*size))*rotY(debris.range(-.2f,.821f))*
                                      scale({size*1.43f,size*.71f,size});
                            place(climb,crust[debris.index(crust.size())],pose,0xbaa994);
                        }
                    }
                }
                if(g.chance(.69f))
                    for(int k=0;k<5;k++) pebble(climb,g,p(end-.056f,side*g.range(.863f,.923f),y),
                                                 g.range(.009f,.025f),0xb6a48f);
            }
            base=end;
        }
        // The sill crosses on the intact cap. A deeper setting either
        // side bears the slab where the wall curves away from its ends.
        slab(sill,z1,z2,-1.226f,1.217f,high-.096f,1.33f,CRAG,.017f,0xa7947d);
        for(int j=0;j<3;j++) {
            float a=mix(z1,z2,j/3.f),b=mix(z1,z2,(j+1)/3.f);
            float seam=g.range(-.34f,.31f);
            record((a+b)*.5f,high);
            slab(sill,a,b-.003f,-1.23f,seam,high,.161f,CRAG,.012f,0xd6c8b1);
            slab(sill,a,b-.003f,seam+.004f,1.23f,high-.003f,.161f,CRAG,.014f,0xc5b9a7);
        }
        for(int i=0;i<4;i++) {
            float a=z2+i*.326f,b=a+.326f,y=high-down*(i+1);
            record((a+b)*.5f,y);
            slab(flight,a,b,-1.009f,1.009f,y-.212f,y-low+.314f,CRAG,.014f,0xb0a689);
            step(flight,a,b,y,i,-1);
            for(float u:{-1.11f,1.11f})
                slab(flight,a,b,u-.158f,u+.158f,y+.051f,y-low+.17f,CRAG,.024f,0xa99981);
        }
        // Check the stone under either foot on every tread and flag.
        // An open joint can be 4 mm wide. Sample 5 mm either side.
        for(V3 q:walking) {
            float h=bed(q);
            for(auto m:{&flight,&sill}) for(auto& tri:m->tris) {
                h=highest(tri,q-X*.005f,h);
                h=highest(tri,q+X*.005f,h);
            }
            if(h>q.y+.008f || h<q.y-.032f) throw std::logic_error("upper stair tread");
        }
        finish(retaining,std::move(sill));
        finish(climb,std::move(flight));
    }

    // Runs of bedded flags where feet leave the six aisles. The
    // hard path dies away in the stretches of beaten earth between.
    void walk() {
        Rng g(seed+4681);
        Mesh flags;
        auto placeAt=[&](float u,float v,float y) {
            float a=wing(top)*u,b=wing(rear)*u;
            auto heel=arc(top+.034f,a,y);
            auto wall=V3{(rear-.098f)*sinf(b),y,-(rear-.098f)*cosf(b)};
            return mix(heel,wall,v);
        };
        auto width=[&](float u) {
            float x=1;
            for(int j=0;j<aisles;j++) x=std::min(x,std::abs(wing(top)*u-centreline(j))*14.f);
            float traffic=1-eased((x-.4f)*2);
            float bend=.45f+.105f*cosf(19*u)+.078f*sinf(43*u);
            float turn=eased((.176f-std::abs(u+.077f))*18.f);
            return std::pair{mix(.128f+.043f*sinf(17*u),.009f,std::max(turn,traffic)),
                             mix(bend,.91f,std::max(turn,traffic))};
        };
        float a=-.992f;
        while(a<.989f) {
            float b=std::min(.993f,a+g.range(.0086f,.024f));
            auto [a0,a1]=width(a);
            auto [b0,b1]=width(b);
            float u=(a+b)*.5f;
            float beaten=aggregate(arc(top,wing(top)*u),.192f);
            bool pave=(a1>.63f||b1>.61f||beaten>.124f||g.chance(.144f));
            bool crossing=std::abs(u+.079f)<.124f;
            if(pave) {
                int n=std::max(1,int(length(placeAt(u,a0,0)-placeAt(u,a1,0))/g.range(.41f,.79f)+.71f));
                for(int j=0;j<n;++j) {
                    float v0=j/float(n),v1=(j+1)/float(n);
                    float y=g.range(15.001f,15.018f);
                    float skew=g.range(-.031f,.031f);
                    V3 l=placeAt(a+.000073f,mix(a0,a1,v0)+.002f,y);
                    V3 r=placeAt(b-.000065f,mix(b0,b1,v0)+.002f,y);
                    V3 s=placeAt(b-.000065f,mix(b0,b1,v1)-.004f,y);
                    V3 t=placeAt(a+.000073f,mix(a0,a1,v1)-.004f,y);
                    if(j==n-1 && !crossing) {s=mix(s,r,-skew);t=mix(t,l,skew);}
                    geo::slab(flags,l,r,s,t,.136f,CRAG,g.range(.006f,.019f),
                              tone(0xc0b196,g.range(.64f,1.09f)));
                }
            }
            if(!crossing && a1<.851f) {
                float w=g.range(.124f,.276f);
                int n=g.index(14);
                for(int k=0;k<n;k++) {
                    V3 p=placeAt(g.range(a,b),g.range(.723f,.984f),14.989f);
                    if(k<3) tuft(terrace,g,p-Y*.012f,g.range(.71f,1.6f));
                    else pebble(terrace,g,p,g.range(.009f,.046f),0xbf9d7b);
                }
                if(g.chance(.31f)) {
                    V3 p=placeAt(u,.886f,14.967f);
                    place(terrace,crust[g.index(crust.size())],translate(p)*rotY(-u)*
                          scale({w*1.4f,w*.47f,.66f*w}),0x9f8867,SOIL);
                }
            }
            a=b;
        }
        finish(terrace,std::move(flags));
    }

    void revetment() {
        Rng g(seed+451);
        for(int side:{-1,1}) {
            Rng trim(seed+473+side),repair(seed+2189+side);
            auto flank=[&](float r,float d) {return arc(r,side*(wing(r)+d/r));};
            Mesh core;
            for(int course=-2;course<=rows+1;++course) {
                float start=bottom+going*std::max(0,course-2);
                float y=course*rise;
                float q=start;
                // Turn the coping from step to step, and continue its
                // course backwards under the following row.
                int i=0;
                while(q<rear-.02f) {
                    float gap=rear-q;
                    float advance=i==0?going:i==1?g.range(.42f,1.31f):g.range(.56f,1.67f);
                    if(gap<advance+.42f) advance=gap;
                    float r=q+advance;
                    float d=std::min(2.18f,.59f+.073f*std::max(0.f,
                                   (r-bottom)*rise/going-y+.6f));
                    bool cap=i==0 && course>=2;
                    float check=d+(cap?.115f:0);
                    float size=rise;
                    if(cap) {
                        d+=trim.range(.029f,.178f);
                        if(course<rows) {
                            float cut=trim.chance(.28f)?trim.range(.135f,.237f):trim.range(.003f,.072f);
                            size-=cut;
                        }
                    }
                    auto a=flank(q,-.015f),b=flank(r,-.015f);
                    auto c=flank(q,d*.71f),e=flank(r,d*.71f);
                    if(y+rise>=std::min({bed(a),bed(b),bed(flank(q,check*.71f)),
                                                      bed(flank(r,check*.71f))})-.55f) {
                        auto out=(c+e-a-b)*.69f;
                        bool rake=cap && course<rows-1;
                        bond(retaining,g,a+out*.5f+Y*y,b+out*.5f+Y*y,out,
                             rake?.085f:size,cap?.91f:.84f);
                        // A triangular packing course levels the rough
                        // ends of the seating wall under the raking cap.
                        // Fit the replacement stones a little proud.
                        if(rake) {
                            float h=.151f+repair.range(-.021f,.037f);
                            V3 u=a+Y*(y+.081f)+out*.52f,v=u+b-a;
                            auto n=normalize(cross(b-a,Y));
                            auto shift=n*(length(out)*.44f);
                            geo::slab(core,u+shift,v+shift,v+shift+Y*(rise+h-.079f),
                                    u+shift+Y*(h-.079f),2*length(shift),LIMESTONE,
                                    .019f,tone(0xb8ad9f,repair.range(.71f,1.08f)));
                            float depth=repair.range(.157f,.293f);
                            auto l=a+Y*(y+h)+out*.454f,r=b+Y*(y+h+rise)+out*.454f;
                            auto cover=[&](V3 a,V3 b){
                                bond(retaining,repair,a,b,out*repair.range(1.063f,1.179f),
                                     depth,repair.range(.55f,.79f),true);
                            };
                            if(repair.chance(.39f)) {
                                V3 mid=mix(l,r,repair.range(.37f,.58f));
                                cover(l,mid);cover(mid,r);
                            } else cover(l,r);
                            if(repair.chance(.36f)) {
                                // Late repairs pack the wider seams
                                // between two coping stones with spalls.
                                auto joint=l+Y*(depth-.021f);
                                for(int i=0;i<9;i++)
                                    chip(retaining,repair,joint+out*repair.range(-.39f,.42f),
                                         repair.range(.013f,.047f));
                                if(repair.chance(.62f))
                                    tuft(retaining,repair,joint+out*.37f-Y*.06f,repair.range(2,2.67f));
                            }
                        }
                        if(cap && course<rows && trim.chance(.79f)) {
                            for(unsigned j=0,n=6+trim.index(15);j<n;++j) {
                                auto p=mix(a,b,trim.range(.78f,.97f))+out*trim.range(.18f,.45f);
                                if(rake) p.y=.137f+rise*dot(p-a,b-a)/length2(b-a)-size;
                                chip(retaining,trim,p+Y*(y+size-.006f),trim.range(.016f,.055f));
                            }
                            if(trim.chance(.28f))
                                tuft(retaining,trim,b+(a-b)*.029f+out*.31f+Y*(size+y-.027f),
                                     trim.range(1.06f,1.73f));
                        }
                        // The packed heart lies behind the exposed
                        // face and stops short of the cap and returns.
                        if(!cap && i!=0) {
                            V3 u=normalize(b-a);
                            auto front=cross(Y,u);
                            float width=d*std::abs(dot(normalize(out),front));
                            geo::beam(core,a+out*.42f+u*.055f+Y*(y+.5f*rise),
                                      b+out*.42f-u*.055f+Y*(y+.5f*rise),
                                      std::max(.12f,.54f*width),
                                      rise-.049f,SOIL,.008f,0x624935);
                        }
                    }
                    q=r;++i;
                }
            }
            finish(retaining,std::move(core));
            shoulders(side);
            returns(side);
        }
        float theta=wing(rear);
        auto back=[&](float u,float d) {
            float a=u/rear;
            return V3{(rear+d)*sinf(a),0,-(rear+d)*cosf(a)};
        };
        for(int j=-10;j<3;j++) {
            float y=15+j*.30f;
            float w=j==2?.76f:j<0?.80f:.63f;
            coursing(retaining,g,back,-theta*rear-.47f,theta*rear+.47f,y,.30f,w,
                     g.range(.69f,1.3f),j==2?1:.815f);
        }
        // Stop the walkway against the rear parapet. Spread a thin
        // compacted gravel topping on a continuous fill.
        Mesh landing;
        V3 a,b;
        for(int i=0;i<=316;++i) {
            float u=2*i/316.f-1;
            V3 c=arc(top-.008f,wing(top)*u,14.976f);
            V3 d=back(theta*rear*u,.12f)+Y*(14.992f+g.range(-.008f,.002f));
            if(i) {
                V3 low{0,3.19f,0};
                landing.quad(a,c,d,b,SAND,tone(0x897762,g.range(.92f,1.025f)));
                landing.quad(a-low,c-low,c,a,SOIL);
                landing.quad(d-low,b-low,b,d,SOIL);
                landing.quad(b-low,d-low,c-low,a-low,SOIL);
                if(g.chance(.19f)) tuft(retaining,g,mix(c,d,.83f),g.range(.47f,1.61f));
                for(int k=0;k<6;k++)
                    chip(retaining,g,mix(c,d,g.range(.71f,.91f)),g.range(.009f,.052f));
            }
            a=c;b=d;
        }
        finish(retaining,std::move(landing));
        walk();
        tailings();
        diagonal();
        int site=12;
        for(V3 p:{V3{42.12f,0,-18.75f},V3{39.55f,0,-25.08f}}) {
            p.y=bed(p);
            rootBed(p,true,site++);
        }
    }

    // Open out from the cut stone throat onto the eroded soil. The
    // wash and its gravel use the same surface as the dance floor,
    // turning slightly towards the lower ground on either side.
    static float washLine(float z,float side) {
        return side*.091f*sinf(4.15f*z+.57f*side)*eased((z-2.01f)*2.08f);
    }
    static float scour(float x,float z,float side,float rise,float& shade) {
        float opened=eased((z-1.82f)*2.32f);
        float slide=washLine(z,side);
        float variation=aggregate({x,0,z},6.81f);
        float grit=aggregate({x,0,z},21.39f);
        float field=aggregate({x,0,z},3.08f);
        float basin=eased((z-2.29f)*1.47f);
        float fan=.309f+.117f*basin+.068f*sinf(z*7.13f+side)+.113f*variation+
                  .171f*field+.049f*grit;
        float width=mix(.273f,clamp(fan,.224f,.515f),opened);
        float lateral=std::abs(x-slide);
        float lip=eased((width+.128f+.081f*opened-lateral)/( .264f+.141f*opened));
        float pool=eased((3.602f+.155f*variation+.068f*grit-z)*2.41f);
        // A straight palm-wide throat remains open past the end
        // stone. Keep the first gravel either side of this line.
        float reachSide=clamp(.93f+.42f*field+.36f*variation+.15f*grit,.57f,1.236f);
        float track=eased((lateral-.044f)/((.065f+.151f*basin)*reachSide));
        float cut=eased((lateral-.041f)/((.154f+.187f*basin)*reachSide));
        float length=saturate((z-2.002f)*1.36f);
        float fall=.026f*(.46f*length+.54f*eased(length));
        float ripple=(.009f*variation+.019f*grit)*cut;
        float y=-.090f-fall+.037f*cut+.016f*track+ripple;
        // Shoals on alternating margins of the wash. Continue the
        // low line through the pool, but leave partly submerged banks
        // under the thin edges of the water, where grit can collect.
        float gritBar=x-slide+.102f*side*sinf(13.72f*z);
        float shoal=eased((z-2.48f)*5.59f)*eased((lateral-.048f)*18.51f);
        float rim=saturate(1-sq(gritBar/.148f));
        float flat=eased((lateral-.06f)*14.48f)*eased((.26f-lateral)*12.2f);
        y+=shoal*(rim*(.012f+.025f*grit+.019f*field)+.009f*variation-.021f*flat);
        float reach=eased((z-1.913f)*17.1f);
        float taper=lip*pool;
        float ridge=saturate(1-sq((lateral-width)/.132f))*pool;
        float tread=.012f*eased((z-.19f)*2.6f)*eased((1.83f-z)*2.36f);
        float soaked=eased((width+.128f+.076f*variation+.081f*field-lateral)*2.65f)*
                     eased((3.74f+.122f*field-z)*2.2f)*opened;
        float wet=eased((-.067f-y+.007f*grit)*24)*taper;
        shade*=1-(.206f+.227f*(1-track))*taper-.069f*ridge-.222f*wet
                  -(.195f+.13f*field+.16f*variation)*soaked;
        float heave=(.003f+.011f*variation+.009f*grit)*ridge;
        return mix(rise+heave-tread,mix(-.136f,y,reach),taper);
    }

    // A reamed gutter follows the toe of the earthwork. Its shallow
    // invert falls to two silt pits. Rebate the sides to seat crossing
    // slabs under the feet of every stair, flush with the dust floor.
    void drainage() {
        Rng g(seed+149);
        Mesh trough;
        constexpr float r=12.27f;
        float start=-PI*.5f;
        for(int section=0;section<=aisles*2;section++) {
            bool covered=section%2;
            float end=section==2*aisles?PI*.5f:centreline(section/2)+(covered?1:-1)*.056f;
            int n=covered?2:std::max(1,int(roundf((end-start)*r/.95f)));
            float a=start;
            for(int j=0;j<n;++j) {
                float b=j==n-1?end:mix(start,end,(j+1+g.range(-.146f,.146f))/n);
                constexpr float depth=.26f;
                std::array<V3,16> last{};
                Tint t=tone(0xf9f2de,g.range(.801f,1.02f));
                // Each trough is hollowed from one length of the
                // underlying bed. Water wears the shoulders unevenly
                // as it descends. Leave solid seats for the flags.
                float wear=g.range(.003f,.018f),nick=g.range(.1f,.91f);
                float phase=g.range(-PI,PI);
                constexpr int cuts=23;
                for(int l=0;l<=cuts;++l) {
                    float u=l/float(cuts);
                    float angle=mix(a+.00022f,b-.00022f,u);
                    float scar=.017f*sq(saturate(1-std::abs(u-nick)*7.67f));
                    float wav=.005f*sinf(9*u+phase)+.002f*cosf(22*u);
                    float lip=.013f-.61f*wear+wav-scar-(l==0 || l==cuts?.009f:0);
                    float fall=-.061f-.016f*std::abs(angle)/(PI*.5f);
                    auto p=[&](float offset,float y) {return arc(r+offset,angle,y);};
                    // Shallow slot under the crossing stones. Set the
                    // cover bearing well above the central invert.
                    float sill=covered?-.038f:lip-.006f;
                    std::array<V3,16> row={
                        p(.0f,-depth),p(.0f,-.024f),p(.025f+wav,lip-.002f),
                        p(.112f+wav,lip),p(.129f,sill),p(.194f-wav-scar,sill),
                        p(.226f-wav-scar,sill-.012f),p(.281f-scar,fall+.013f),
                        p(.366f+wav,fall),p(.478f,fall+.013f),
                        p(.539f+wav,sill-.013f),p(.579f+wav,sill),p(.646f,sill),
                        p(.667f+wav,lip-.002f),p(.716f,lip-.008f),p(.731f,-depth)};
                    if(l) for(int i=0;i<16;i++) {
                        int k=(i+1)%16;
                        auto normal=[](const auto& r,int j) {
                            auto across=normalize(r[j]-r[j-1])+normalize(r[j+1]-r[j]);
                            auto line=normalize(cross(across,Y));
                            return normalize(cross(line,across));
                        };
                        if(i>=2 && i<=12) {
                            auto a=normal(last,i),b=normal(row,i);
                            auto c=normal(row,k),d=normal(last,k);
                            auto shade=tone(t,i==7 || i==8?.53f:i>=6&&i<=9?.77f:1);
                            trough.smooth(last[i],row[i],row[k],a,b,c,CRAG,shade);
                            trough.smooth(last[i],row[k],last[k],a,c,d,CRAG,shade);
                        } else trough.quad(last[i],row[i],row[k],last[k],CRAG,t);
                    }
                    if(l==0 || l==cuts) {
                        for(int i=0;i<14;i++) {
                            V3 a=row[i],b=row[i+1],c=a,d=b;
                            c.y=d.y=-depth;
                            if(i==0) continue;
                            if(l==0) trough.quad(c,a,b,d,CRAG,t);
                            else trough.quad(c,d,b,a,CRAG,t);
                        }
                    }
                    last=row;
                }
                if(covered) {
                    geo::slab(trough,arc(r+.128f,a+.00034f,.003f),arc(r+.128f,b-.00034f,.003f),
                        arc(r+.647f,b-.00034f,.003f),arc(r+.647f,a+.00034f,.003f),
                        .041f,CRAG,.011f,tone(t,.98f));
                } else if(g.chance(.46f)) {
                    for(int k=0;k<15;k++) {
                        float z=g.range(a,b);
                        float y=-.059f-.016f*std::abs(z)/(PI*.5f);
                        float p=g.range(.295f,.479f);
                        pebble(channel,g,arc(r+p,z,y+.152f*std::abs(p-.362f)),
                               g.range(.011f,.031f),0xb39d87);
                    }
                }
                geo::slab(trough,arc(13.002f,a+.00015f,.008f),arc(13.002f,b-.00015f,.008f),
                            arc(bottom+.06f,b-.00015f,.008f),arc(bottom+.06f,a+.00015f,.008f),
                            .214f,CRAG,g.range(.009f,.023f),t);
                a=b;
            }
            start=end;
        }
        // Continue the invert beneath two rebated footplates. Narrow
        // the throat over the sill and let it fall into a wider rock
        // bed. The coarser stone is on the shoulders of the outfall,
        // clear of the central line of wet silt. The bare cut lies
        // 120 mm below the floor at both of the discharge points.
        for(float side:{-1,1}) {
            float centre=side*12.638f;
            for(float sign:{-1,1}) {
                float start=0;
                for(float end:{.567f,1.376f,1.747f+g.range(-.11f,.11f),2.179f+g.range(-.117f,.061f)}) {
                    bool bridge=start==.567f;
                    // Splay the two cheeks as their upper arrises
                    // descend below the flanks of the scoured earth.
                    auto ledge=[](float z){return .009f-.022f*eased(z*1.86f)
                                                -.068f*eased((z-1.36f)*1.24f);};
                    float dz=end-start;
                    auto cheek=[&](float mid,float width,bool bearing){
                        bool notch=bearing && bridge;
                        float a=notch?-.053f:ledge(start),b=notch?-.053f:ledge(end);
                        float h=.193f+(a+b)*.5f;
                        float flare=.095f*sign*eased((end-1.78f)*3.11f);
                        V3 origin{centre+sign*mid+flare*.5f,-.193f,(start+end)*.5f};
                        Affine pose{X*width,Y*h,{flare,b-a,dz+.004f},origin};
                        place(channel,rough[g.index(rough.size())],pose,
                            tone(0xffecd8,g.range(.801f,.997f)),CRAG);
                    };
                    cheek(.314f,.188f,false);
                    cheek(.175f,.095f,true);
                    start=end;
                }
            }
            auto slope=[](float z){return -.077f-.0048f*z;};
            for(int j=0;j<5;j++) {
                float z=j*.402f;
                auto p=[&](float x,float z){return V3{centre+x,slope(z),z};};
                geo::slab(trough,p(-.156f,z),p(-.156f,z+.401f),p(.156f,z+.401f),p(.156f,z),
                          .122f,CRAG,.003f,tone(0xb9a99a,g.range(.57f,.78f)));
            }
            for(int j=0;j<2;j++)
                place(channel,rough[g.index(rough.size())],
                    translate({centre,-.054f,.772f+.4f*j})*scale({.438f,.044f,.399f}),
                    j?0xe1d8cf:0xf3ebd1,CRAG);
            // The last hollow retains a shallow lens after run-off.
            // Bury the entire perimeter in the shoulders of the swale.
            geo::slab(trough,{centre-.32f,-.105f,2.158f},{centre-.32f,-.105f,3.62f},
                       {centre+.32f,-.105f,3.62f},{centre+.32f,-.105f,2.158f},
                       .038f,WATER,.002f);
            // Place graded fragments after the soil has been meshed.
            for(int i=0;i<108;i++) {
                float z=g.range(.07f,1.99f);
                float x=(g.chance(.5f)?1:-1)*g.range(.076f,.128f);
                pebble(channel,g,{centre+x,slope(z),z},g.range(.004f,.016f),0x978069);
            }
        }
        finish(channel,std::move(trough));
    }

    // The theatre is resurfaced with screened chalk fines after rain.
    // Use the same world-space aggregate field as earth() so the lighter
    // fines tend to fill the broad, dark hollows in the earthen bed.
    static float aggregate(V3 p,float f) {
        p=(p-V3((p.x+p.y+p.z)*(2.f/3.f)))*f+V3(2.84f,7.15f,-.59f);
        constexpr uint32_t X=0x2d39f523u,Y=0xb524ee5bu,Z=0x63074af9u;
        int x=int(floorf(p.x)),y=int(floorf(p.y)),z=int(floorf(p.z));
        V3 v=p-V3(x,y,z);
        v=v*v*(V3(3)-v*2);
        auto sample=[](uint32_t q) {
            q^=q>>16;q*=0x7feb352du;q^=q>>15;q*=0x846ca68bu;q^=q>>16;
            return (q>>8)*0x1p-24f;
        };
        uint32_t i=x*X+y*Y+z*Z;
        auto layer=[&](uint32_t j) {
            return mix(mix(sample(j),sample(j+X),v.x),mix(sample(j+Y),sample(j+X+Y),v.x),v.y);
        };
        return mix(layer(i),layer(i+Z),v.z)-.5f;
    }
    // The northern half dies exactly against the gutter. The southern
    // half runs into the wings. Lower the fringe of the earthen topping
    // to meet the bare cut. Work the heel scuffs into the relief itself.
    void floor() {
        Rng g(seed+4);
        // Alternate feet on curved paths, with a wandering centre line.
        // Each stamp has a narrow waist, a rounded heel, the broad turn of
        // the toe, and a ridge of powder pushed in the direction of travel.
        struct Mark {V3 p,u;float span,depth,slur,side,roll;};
        std::vector<Mark> marks;
        std::array<std::vector<unsigned>,96*96> traffic;
        auto near=[&](V3 p)->const auto& {
            return traffic[int(48+2*p.x)+96*int(48+2*p.z)];
        };
        auto step=[&](V3 p,V3 u,float side,float force) {
            if(g.chance(.14f) || std::abs(p.x)>22 || std::abs(p.z)>22) return;
            float angle=g.range(-.23f,.16f)+side*.094f;
            V3 axis=normalize(u+cross(Y,u)*angle);
            for(int i=int(48+2*p.x)-2;i<=int(48+2*p.x)+2;i++)
                for(int j=int(48+2*p.z)-2;j<=int(48+2*p.z)+2;j++)
                    traffic[i+96*j].push_back(marks.size());
            marks.push_back({p,axis,g.range(.83f,1.13f),g.range(.009f,.032f)*force,
                             g.chance(.38f)?g.range(.013f,.091f):0.f,side,
                             g.range(-1.21f,1.28f)});
        };
        auto route=[&](V3 a,V3 control,V3 b,float force) {
            float path=length(control-a)+length(b-control);
            float side=g.chance(.5f)?1.f:-1.f;
            for(float t=g.unit()*.43f/path;t<1;t+=g.range(.43f,.724f)/path) {
                V3 h=mix(a,control,t),k=mix(control,b,t);
                V3 u=normalize(k-h),p=mix(h,k,t)+cross(Y,u)*side*g.range(.063f,.148f);
                step(p,u,side,force*g.range(.45f,1.19f));side=-side;
            }
        };
        for(float s:{-1,1}) {
            route({s*20,0,4.56f},{s*13,0,3.88f},{s*4,0,1.1f},1.0f);
            route({s*14,0,9.26f},{s*14.7f,0,4.35f},{s*5,0,-1.01f},.96f);
            route({s*.6f,0,8.24f},{s*.34f,0,4.38f},{s*4.98f,0,.66f},1.08f);
            route({s*13.92f,0,9.25f},{s*8.93f,0,5.32f},{s*.44f,0,7.71f},.67f);
            route({s*10.54f,0,-4.7f},{s*7.65f,0,-2.7f},{s*1.85f,0,.53f},.78f);
            route({s*5.7f,0,-10.24f},{s*6.08f,0,-6.26f},{s*3.82f,0,.5f},.73f);
        }
        // Three overlapping passes cross the empty centre. The chorus
        // has broken formation and approached from both sides. Old worn
        // tracks survive as fragments between the fresher marks.
        route({-8,0,-6},{-4,0,-3},{4,0,-2},.70f);
        route({7,0,-7},{1,0,-5},{-4,0,6},.75f);
        route({11,0,4},{5,0,1},{-7,0,-1},1.03f);
        route({3,0,8},{-5,0,3},{-9,0,-4},.74f);
        for(int i=0;i<229;i++) {
            float a=g.range(-PI,PI);
            V3 u{cosf(a),0,sinf(a)};
            V3 p={g.range(-9.74f,9.96f),0,g.range(-8.54f,7.27f)};
            if(i<101) {
                auto q=rehearsal[i%std::size(rehearsal)];
                p=q+u*g.range(.52f,2.14f);
                if(g.chance(.43f)) u=cross(Y,u);
            }
            step(p,u,i%2?1:-1,g.range(.31f,1.23f));
        }
        // Pauses and turns leave deeper ball and heel impressions.
        // Place each of these over the earlier traffic and retain the
        // scuffed edge from the pivot in the compacted surface.
        for(V3 p: {V3{.32f,0,6.58f},{-4.44f,0,3.07f},{-7.16f,0,-3.24f},
                   {5.11f,0,1.63f},{-.49f,0,-3.13f},{.65f,0,-2.87f}}) {
            V3 d=normalize(V3{.58f+.38f*sinf(p.x*3.78f+p.z),0,-.83f});
            step(p,d,1,1.44f);
            step(p+.12f*cross(d,Y)-d*.26f,d,-1,1.26f);
            step(p-.028f*d,normalize(d+.67f*cross(d,Y)),1,1.22f);
        }
        // Refine only the triangles enclosing those impressions. Each
        // edge is split according to its midpoint in plan, independently
        // of which of the two neighbouring triangles is visited first.
        struct Sample {V3 p,n,t;};
        auto dress=[&](V3 p) {
            float x=p.x,z=p.z,r=length(p);
            float field=.5f*sinf(.81f*x+.24f*z+cosf(z))+.42f*cosf(z*.73f-.38f*x)
                       +.39f*sinf(x*3.31f-z*2.1f)*cosf(z*1.87f);
            float swing=.61f*sinf(z*1.16f+x*.76f)+field;
            float sweep=saturate(1-sq((x*.51f-z*.894f-2.27f+.63f*swing)/1.75f))*
                        saturate(1-sq((z+.62f)*.113f));
            float trail=saturate(1-sq((z-std::abs(x)*.236f+.45f*field)/1.36f));
            float apron=saturate(1-sq((std::abs(x)-14.17f+.31f*field)/1.53f))*saturate(z-3);
            float crossway=saturate(1-sq((x+.6f*field)/1.18f))*saturate(z-2)*saturate(9-z);
            float walked=std::max({trail,apron,crossway,.75f*sweep});
            float grains=aggregate(p,8.41f)+.78f*aggregate(p,14.28f);
            float crush=aggregate(p+V3(.18f*field),2.76f);
            float heel=aggregate({x*.93f,z*.86f,z*2.01f},6.3f);
            float rise=(grains*.017f+crush*.024f+heel*.012f)*(1-.53f*walked)+
                       field*.008f-.009f*walked;
            // The material reads the pressure of traffic from red.
            // Keep the highest pressure in the impressions themselves.
            float stain=.563f+.025f*field-.042f*walked-.009f*sweep+.071f*crush;
            V3 grad{};
            for(auto id:near(p)) {
                const auto& m=marks[id];
                V3 d=p-m.p;
                if(length2(d)>.16f) continue;
                float v=dot(d,m.u)/m.span;
                float u=dot(d,cross(Y,m.u))/m.span;
                float h=v-clamp(v,-.085f,.077f+m.slur);
                float ball=saturate(1-sq((v-.068f)/.067f));
                float waist=saturate(1-sq((v+.017f)/.061f));
                float width=.049f+.015f*ball-.008f*waist;
                u+=m.side*(.004f*ball-.007f*waist);
                float k=(sq(u)+sq(h))/sq(width)+.18f*grains-.14f*heel;
                if(k>3.25f) continue;
                float ridge=saturate(1-std::abs(k-1.73f)*.76f);
                float pressure=saturate(1.3f-k);
                float strength=std::min(.027f,m.depth*(1-.32f*waist)*
                               clamp(.92f+v*6.4f*m.roll+grains*.46f,.11f,1.37f));
                rise+=strength*(ridge*.238f-pressure*(1.04f+.14f*ball));
                stain+=strength*(3.32f*ridge-14.1f*pressure);
                grad+=(u*cross(Y,m.u)+h*m.u)*(strength/sq(width))*
                      (k>1.73f?-.6f:k<.38f?.44f:1.63f);
            }
            float guard=1;
            for(auto q:rehearsal) guard=std::min(guard,saturate((length(p-q)-.55f)*4.8f));
            if(z<.3f) guard*=saturate(std::abs(z)*13.f);
            if(z>7.93f && z<21.3f && std::abs(x)<16.35f)
                guard*=1-saturate((z-7.93f)*1.36f);
            if(z>6.81f && std::abs(x)<1.99f) guard*=saturate((7.38f-z)*1.76f);
            float lip=saturate(1.3f*std::max(std::abs(x)-22.f,z-21.1f));
            float atDrain=z<=0?hypotf(x,z)/(.943f+.057f*saturate(2.4f*std::abs(x)/(r+.1f))):0;
            float margin=z<.25f?saturate((atDrain-10.43f)*.57f):lip;
            // Windrows beneath the eaves, below the chipped nosing
            // and beside the invert tail off into each walking lane.
            float gradation=saturate(1-sq((atDrain-12.13f+.17f*crush)/.43f));
            float alley=saturate(1-sq((std::abs(x)-15.82f+.08f*swing)/.54f))*
                        saturate((z-4)*.4f)*saturate((9.13f-z)*2.21f);
            float under=saturate(1-sq((z-9.23f+.052f*field)/.47f))*
                        saturate((std::abs(x)-1.71f)*1.73f)*saturate(13-std::abs(x));
            float drifts=std::max({gradation,alley,under});
            p.y=std::max(-.041f,rise)*guard-.136f*lip+
                drifts*(.023f+.022f*grains+.031f*crush)*saturate(std::abs(z)*9);
            if(z>-.04f && z<3.71f && std::abs(std::abs(x)-12.638f)<.69f)
                p.y=scour(x-signNZ(x)*12.638f,z,signNZ(x),p.y,stain);
            float drift=aggregate(p+centre,.234f);
            float pool=aggregate((p+centre+V3(.31f,-.09f,.45f)*drift)*V3(.69f,1.5f,1),1.42f);
            float fines=saturate(.49f-1.38f*pool-.84f*drift);
            float edge=z<.21f?saturate((r-11.57f+.53f*sinf(2.3f*x)+.15f*field)*2):0;
            stain*=(1+.13f*grains)*(1-.124f*margin-.096f*edge-.127f*drifts);
            stain*=1.f-.116f*drift-.131f*pool+.156f*(fines-.5f);
            return Sample{p,normalize(Y-grad*guard),V3(.993f,.955f,.968f)*clamp(stain,.201f,.761f)};
        };
        Mesh m;
        auto add=[&](auto& self,int depth,Sample a,Sample b,Sample c)->void {
            if(depth>0) {
                auto split=[&](Sample a,Sample b,Sample& dest) {
                    V3 p=(a.p+b.p)*.5f;p.y=0;
                    if(p.z>-.24f && p.z<3.77f && std::abs(std::abs(p.x)-12.638f)<.713f) {
                        dest=dress(p);return true;
                    }
                    float halo=.091f+length(b.p-a.p)*.65f;
                    for(auto id:near(p)) {
                        auto& mk=marks[id];
                        V3 d=p-mk.p;
                        if(length2(d-mk.u*clamp(dot(d,mk.u),-.094f,.09f+mk.slur))<sq(halo)) {
                            dest=dress(p);return true;
                        }
                    }
                    return false;
                };
                Sample e,f,l;
                bool ab=split(a,b,e),bc=split(b,c,f),ca=split(c,a,l);
                auto sub=[&](Sample a,Sample b,Sample c){self(self,depth-1,a,b,c);};
                if(ab&&bc&&ca) {sub(a,e,l);sub(e,b,f);sub(l,f,c);sub(e,f,l);return;}
                auto one=[&](Sample a,Sample b,Sample c,Sample e){sub(a,e,c);sub(e,b,c);};
                auto two=[&](Sample a,Sample b,Sample c,Sample e,Sample f) {
                    sub(a,e,c);sub(e,b,f);sub(e,f,c);
                };
                if(ab&&bc) return two(a,b,c,e,f);
                if(bc&&ca) return two(b,c,a,f,l);
                if(ca&&ab) return two(c,a,b,l,e);
                if(ab) return one(a,b,c,e);
                if(bc) return one(b,c,a,f);
                if(ca) return one(c,a,b,l);
            }
            V3 n=normalize(cross(b.p-a.p,c.p-a.p))*1.18f;
            m.smooth(a.p,b.p,c.p,normalize(a.n+n),normalize(b.n+n),normalize(c.n+n),
                     SAND,tint((a.t+b.t+c.t)/3));
        };
        // Maintain a uniform grain all the way to the rehearsal marks.
        // Stitch concentric courses, adding samples as length increases.
        auto strip=[&](auto layout,int nz,int base,int increase) {
            std::vector<Sample> prev;
            for(int j=0;j<=nz;j++) {
                int nx=base+increase*j;
                std::vector<Sample> row;
                for(int i=0;i<=nx;i++) {
                    bool border=i==0||j==0||i==nx||j==nz;
                    float u=(i+(border?0:g.range(-.19f,.19f)))/std::max(1,nx);
                    float v=(j+(border?0:g.range(-.19f,.19f)))/nz;
                    V3 p=layout(u,v);
                    row.push_back(dress(p));
                }
                if(j) {
                    int a=0,b=0;
                    while(a<nx-increase || b<nx) {
                        bool next=b==nx || (a<nx-increase && (a+.5f)*nx<(b+.5f)*(nx-increase));
                        auto l=prev[a],r=row[b];
                        auto v=next?prev[++a]:row[++b];
                        add(add,3,l,v,r);
                    }
                }
                prev.swap(row);
            }
        };
        strip([](float u,float v){return arc(v*12.287f,(u-.5f)*PI);},102,0,3);
        strip([](float u,float v){return V3{(u-.5f)*45.8f,0,21.98f*(1-v)-.009f};},141,293,0);
        // Sink a continuous packed bed below the loose top. It also fills
        // the gaps where the unpaved outer edges enter the hillside.
        geo::block(m,{0,-.217f,10.53f},{45.0f,.195f,21.42f},SOIL,.016f,0x87674c);
        for(int i=0;i<72;++i) {
            float a=PI*(i/72.f-.5f),b=PI*((i+1)/72.f-.5f);
            V3 p=arc(12.275f,a,-.047f),q=arc(12.275f,b,-.047f);
            V3 h=Y*.202f;
            m.tri(-Y*.047f,q,p,SOIL);
            m.quad(p,q,q-h,p-h,SOIL);
            m.tri(-Y*.249f,p-h,q-h,SOIL);
        }
        std::array<std::vector<unsigned>,48*48> bins;
        for(unsigned j=0;j<m.tris.size();j++) {
            auto& t=m.tris[j];
            if(t.mat!=SAND) continue;
            V3 a=t.a+minv({},minv(t.e1,t.e2))+V3(24);
            V3 b=t.a+maxv({},maxv(t.e1,t.e2))+V3(24);
            for(int x=int(a.x);x<=int(b.x);x++) for(int z=int(a.z);z<=int(b.z);z++)
                bins[x+z*48].push_back(j);
        }
        auto contact=[&](V3 p) {
            float h=-.4f;
            for(auto id:bins[int(24+p.x)+48*int(24+p.z)])
                h=highest(m.tris[id],p,h);
            return h;
        };
        // Check the tessellated swale on either side, starting on
        // the last stone at its actual elevation. Leave the silt
        // pool below this course, with at least 8 mm standing depth.
        for(float side:{-1,1}) {
            float h=-.077f-.0048f*2.009f;
            for(int j=0;j<=72;++j) {
                float z=2.011f+.01f*j;
                V3 p{side*12.638f+washLine(z,side),0,z};
                float y=contact(p);
                if(y>h+.00004f || y<-.119f)
                    throw std::logic_error("theatre runnel blocked");
                h=y;
            }
            if(h>-.113f) throw std::logic_error("theatre pool depth");
        }
        // The larger sorted fans form in a few eddies. Place the fine
        // wash right across the throat, under the water and onto dry
        // land. Use the actual mesh at the contact under each grain.
        for(float side:{-1,1}) {
            Rng silt(seed+(side>0?632:633));
            for(int i=0;i<358;++i) {
                bool cluster=i<34;
                float z=silt.range(2.153f,3.641f);
                float margin=.264f+.269f*eased((z-2)*.92f);
                float x=side*12.638f+washLine(z,side)+silt.range(-margin,margin);
                if(i<18) {
                    z=silt.range(2.68f,3.26f);
                    x=side*12.638f+washLine(z,side)-.102f*side*sinf(13.72f*z)+silt.range(-.03f,.034f);
                }
                float radius=silt.range(.004f,cluster?.039f:.016f);
                int n=cluster?10+silt.index(19):2+silt.index(5);
                for(int j=0;j<n;++j) {
                    V3 p{x+silt.range(-.063f,.076f),0,z+silt.range(-.109f,.114f)};
                    float delta=std::abs(p.x-side*12.638f-washLine(p.z,side));
                    if(delta>.618f || (p.z<2.24f && delta>.088f)) continue;
                    p.y=contact(p);
                    float r=radius*silt.range(.27f,1);
                    if(delta<.066f && p.z<2.74f) continue;
                    if(p.y<-.106f && !cluster) r*=.69f;
                    float depth=silt.range(.27f,.79f)*r;
                    auto pose=translate(p-Y*depth*silt.range(-.06f,.47f))*
                              rotY(silt.range(-PI,PI))*scale({r,depth,r*silt.range(.47f,1.23f)});
                    auto& grain=silt.chance(.39f)?crust:shingle;
                    auto hue=p.y<-.085f?0x8b7966:p.y<-.04f?0xb49671:0xe3cfb1;
                    place(channel,grain[silt.index(grain.size())],pose,
                          tone(hue,silt.range(.66f,1.03f)),CRAG);
                }
            }
        }
        // Pull up a broken patch, then walk some of it along a drag
        // line. Ground each flake on the actual mesh. Avoid the full
        // planted width of a performer and the clear drain slot.
        Rng wash(seed+2854);
        auto ravel=[&](V3 p,float radius,float yaw) {
            if(fabsf(p.x)>22 || p.z>9.41f) return;
            if(p.z<0 && length(p)>11.49f) return;
            if(p.z>=0 && p.z<3.71f && fabsf(fabsf(p.x)-12.618f)<.54f) return;
            for(auto q:rehearsal) if(length2(q-p)<sq(.53f+radius)) return;
            p.y=contact(p);
            if(p.y<-.052f) return;
            if(wash.chance(.72f)) {
                pebble(surface,wash,p,radius*.81f,wash.chance(.77f)?0xc5b498:0x958778);
                return;
            }
            float width=radius*wash.range(.46f,.94f);
            float height=std::min(.018f,radius*wash.range(.20f,.47f));
            auto pose=translate(p-Y*height*.276f)*rotY(yaw)*scale({radius,height,width});
            place(surface,crust[wash.index(crust.size())],pose,
                  tone(0xf2eee8,wash.range(.75f,1.08f)),CRAG);
        };
        for(int j=0;j<3610;++j) {
            float yaw=wash.range(-PI,PI);
            float a=wash.range(-PI*.5f,PI*.5f);
            V3 p=j<1610?arc(11.43f*sqrtf(wash.unit()),a):
                 V3{wash.range(-20.74f,20.74f),0,wash.range(.05f,9.07f)};
            if(j>2950) {
                float x=wash.range(2.0f,12.3f);
                if(j%3==0) p={wash.chance(.5f)?15.84f:-15.84f,0,wash.range(4.41f,8.24f)};
                else p={wash.chance(.5f)?x:-x,0,wash.range(8.86f,9.24f)};
            }
            float w=aggregate(p,.82f)-.56f*aggregate(p+X*.858f,1.39f);
            float radius=wash.range(.009f,j>2950?.068f:.042f)*(.94f+.48f*w);
            float scale=wash.range(.033f,.24f);
            V3 u{cosf(yaw),0,-sinf(yaw)};
            unsigned count=1+wash.index(j>2950?10:w>.06f?9:4);
            for(unsigned i=0;i<count;i++) {
                V3 along=u*wash.range(-scale,scale)+cross(Y,u)*wash.range(-.117f,.11f);
                ravel(p+along,radius*(i==0?.95f:wash.range(.11f,.78f)),
                      yaw+wash.range(-.45f,.72f));
            }
        }
        // Fine sweepings blow up against the inner kerb. The deposit
        // narrows where the stair traffic crosses the invert.
        for(int i=0;i<3610;i++) {
            float a=g.range(-PI*.5f,PI*.5f),gap=1;
            for(int j=0;j<aisles;j++) gap=std::min(gap,saturate((fabsf(a-centreline(j))-.031f)*21));
            float width=(.14f+.07f*sinf(7*a)+.034f*cosf(23*a))*gap;
            float dr=.011f+sq(g.unit())*width;
            auto p=arc(12.27f-dr,a);
            p.y=contact(p);
            if(p.y<-.04f || gap<.13f) continue;
            float size=g.range(.007f,.031f)*(.47f+gap);
            pebble(surface,g,p,size,0xb6a184);
            if(g.chance(.006f)) tuft(surface,g,p,g.range(.42f,.72f));
        }
        for(int j=0;j<4450;++j) {
            float a=g.range(-PI,PI),r=g.range(.6f,11.3f);
            bool edge=j<1880;
            V3 p=edge?arc(g.range(11.2f,12.279f),a*.5f):
                      V3{r*sinf(a),0,-r*cosf(a)};
            if(g.chance(.23f)) p={g.range(-21,21),0,g.range(1,8)};
            if(length(p)<7.5f && g.chance(.52f)) continue;
            float size=g.range(.004f,edge?.033f:.021f);
            if(edge && g.chance(.16f)) size*=1.48f;
            bool clear=true;
            for(auto q:rehearsal) if(length(q-p)<.65f) clear=false;
            p.y=contact(p);
            if(clear && p.y>-.05f) pebble(surface,g,p,size,0xe3d4bb);
        }
        for(int i=0;i<int(std::size(rehearsal));i++) {
            if(std::abs(contact(rehearsal[i]))>.0005f)
                throw std::logic_error("theatre rehearsal bearing");
            anchor("chorus",rehearsal[i],facing[i]);
        }
        finish(surface,std::move(m));
    }

    // Hewn boards along the local grain. A pair of tool cuts run into
    // one end, with narrower daylight checks at the other. Square
    // mortises, ties and lap joints above the eave belong to arch::Kit.
    void stock() {
        for(int k=0;k<17;k++) {
            Mesh m;
            Rng g(seed+k+513);
            float check=g.range(-.057f,.057f),extent=g.range(.03f,.164f);
            float start=g.range(-.031f,.031f);
            std::array<V3,12> end{},last{};
            constexpr float stops[]={0,.0014f,.009f,.018f,.04f,.084f,.17f,.358f,.525f,.71f,
                                           .814f,.901f,.962f,.983f,.994f,.999f,1};
            for(float t:stops) {
                float trim=(t==0||t==1)?.0032f:0;
                float c=.09f-trim,d=.05f-trim;
            float wear=g.range(.002f,.007f);
                float edge=g.range(.0019f,.0048f);
                if(k%4 && t<.041f) wear+=.009f*saturate(1-std::abs(t-.018f)/.018f);
                float alpha=check+g.range(-.0009f,.0009f);
                float v=1-saturate(t/extent);
                float cut=.00046f+.0036f*v;
                float y=2*(t-.5f);
                // The crushed edge of a board loses more wood by its
                // end grain. Keep its seat level below the pin.
                float bruised=k%5==2?.014f*saturate(1-std::abs(t-.084f)*12):0;
                float skinned=.0014f*sinf(t*18+k*.91f);
                end={V3{-c+wear,y,-d},V3{start,y,-d},V3{c-edge,y,-d},V3{c,y,-d+edge},
                     V3{c+skinned,y,d-wear-bruised},V3{c-wear-bruised,y,d},V3{alpha+cut,y,d},
                     V3{alpha,y,d-.023f*v},V3{alpha-cut,y,d},
                     V3{-c+edge,y,d},V3{-c,y,d-edge},V3{-c,y,-d+wear}};
                for(int i=0;i<12;i++) {
                    int j=(i+1)%12;
                    if(t==0) m.tri(Y*y,end[i],end[j],WOOD,0xc2ab92);
                    else m.quad(last[i],end[i],end[j],last[j],WOOD,
                                i==6||i==7?tone(WHITE,1-.78f*v):i==4?0xf8f1df:WHITE);
                    if(t==1) m.tri(Y*y,end[j],end[i],WOOD,0xb69980);
                }
                last=end;
            }
            boards.push_back(w.s.addMesh("theatre.timber",std::move(m)));
        }
        Mesh m;
        geo::lathe(m,{},{{-.066f,.008f},{-.063f,.010f},{.0f,.0105f},
                           {.003f,.0092f},{.004f,.006f}},DARK_WOOD,9);
        geo::block(m,{-.0007f,.0032f,.0f},{.002f,.003f,.014f},WOOD,.0006f);
        pin=w.s.addMesh("theatre.peg",std::move(m));
    }
    void timber(View name,Rng& g,V3 a,V3 b,float width,float depth,
                V3 up=Y,float shade=.91f) {
        V3 u=normalize(b-a),v=normalize(cross(u,up));
        Affine raw{v*width/.18f,(b-a)*.5f,cross(v,u)*depth/.10f,(a+b)*.5f};
        if(g.chance(.5f)) raw.x=-raw.x;
        if(g.chance(.5f)) raw.y=-raw.y;
        place(name,boards[g.index(boards.size())],raw,
              tint(V3(1,g.range(.95f,1.035f),g.range(.91f,1.05f))*g.range(.845f,1)*shade));
    }
    void peg(View name,V3 p,V3 dir,float k=1,float depth=1) {
        V3 z=std::abs(dir.y)<.95f?Y:Z;
        V3 v=normalize(cross(dir,z));
        place(name,pin,Affine{v*k,dir*(k*depth),cross(v,dir)*k,p});
    }

    // Y=1 is the level of all deck boards. Sink the first course in
    // the apron, support the inner joists on intermediate sleeper walls.
    void platform() {
        Rng g(seed+500),base(seed+517);
        Mesh wall;
        constexpr float foot=.712f,skin=.073f;
        constexpr float fore=apron,aft=20.36f;
        // The exposed apron projects four more boards in front of the
        // posts. A slightly flared stone plinth beds the projecting ends
        // and the doubled joists under the four stepped post shoes.
        constexpr float face=apron+.074f;
        constexpr float beds[]={-.32f,-.054f,.208f,.417f,foot};
        for(int j=0;j<4;j++) {
            float y=beds[j],height=beds[j+1]-y;
            for(int side:{-1,1}) {
                float extent=j%2?12.34f:11.87f;
                if(side>0) {
                    auto back=[&](float x,float d) {return V3{x,0,19.75f+d};};
                    coursing(planks,g,back,-extent,extent,y,height,.468f,g.range(.49f,.89f),.92f);
                } else {
                    float x=-extent;
                    float depth=j==0?.74f:j==1?.64f:j==2?.548f:.587f;
                    while(x<extent-.001f) {
                        float next=x+base.range(.29f,j==2?.74f:.91f);
                        if(next>extent-.31f) next=extent;
                        float z=face+.49f-depth*.5f+base.range(-.032f,.024f);
                        float bright=base.chance(.23f)?.77f:1.06f;
                        bond(planks,base,{x,y,z},{next,y,z},-Z*depth,height,bright,true);
                        x=next;
                    }
                    // Recess the packed earthen joints behind the dressed
                    // face. Put the chips in the ground splash course.
                    geo::beam(wall,{-extent,y+height*.5f,face+.18f},
                              {extent,y+height*.5f,face+.18f},.29f,height,MUD_BRICK,.006f,0x977454);
                }
                float trim=j%2?.46f:0;
                auto flank=[&](float z,float d){return V3{side*(11.871f+d),0,z};};
                coursing(planks,g,flank,face+trim,20.2f-trim,y,height,.468f,.66f,.92f);
            }
            for(float z:{10.53f,12.34f,14.04f,17.39f}) {
                auto under=[&](float x,float d){return V3{x,0,z+d};};
                coursing(planks,g,under,-11.88f,11.88f,y,height,.436f,.901f,.73f);
            }
        }
        geo::block(wall,{0,-.021f,14.91f},{24.184f,.441f,10.5f},SOIL,.03f,0x765e47);
        for(int j=0;j<412;j++) {
            float x=base.range(-12.29f,12.32f);
            if(fabsf(x)<1.66f) continue;
            chip(planks,base,{x,-.005f,face-.104f-sq(base.unit())*.291f},
                 base.range(.015f,.076f));
        }
        finish(planks,std::move(wall));
        constexpr float beamPitch=.61f;
        for(int i=-20;i<=20;i++) {
            float x=i*beamPitch;
            float tip=(abs(i)==6 || abs(i)==20)?.183f:-.048f+g.range(-.029f,.032f);
            timber(planks,g,{x,foot+.1075f,fore+tip},
                   {x,foot+.1075f,aft+.041f},.142f,.215f);
        }
        // The front row of feet stands on packed doubled joists.
        for(float x:{-11.95f,-3.83f,3.83f,11.95f}) {
            // Narrow projecting returns in the plinth take the load
            // under each joist pair. The last bed receives the pinned
            // end block. Keep the rest open to the air.
            for(int j=0;j<4;j++) {
                float width=j==0?.92f:j==1?.81f:j==2?.714f:.762f;
                float z=face-.128f+.034f*j;
                float offset=std::abs(x)>10?-signNZ(x)*.03f:0;
                bond(planks,base,{x+offset-.5f*width,beds[j],z},
                     {x+offset+.5f*width,beds[j],z},-Z*(.46f-.04f*j),
                     beds[j+1]-beds[j],j<2?.749f:.922f);
            }
            timber(planks,g,{x,foot+.1075f,fore+.183f},{x,foot+.1075f,12.68f},.162f,.215f);
            // Oak blocking keyed into the ends below the feet, with
            // visible end pins through the weathered face of each pair.
            float outside=(x<0?-1.f:1.f)*(std::abs(x)>10?12.2f:3.66f);
            timber(planks,g,{std::min(x,outside)-.105f,foot+.1075f,fore+.088f},
                   {std::max(x,outside)+.105f,foot+.1075f,fore+.088f},.198f,.215f);
            for(float dx:{x,outside}) peg(planks,{dx,.812f,fore-.011f},-Z,1.46f,2.78f);
        }
        for(int j=-4;j<52;j++) {
            float z=mix(10.06f,aft,(j+.5f)/52),width=plankWidth-.0041f;
            float a=-12.421f;
            int next=-20;
            while(next<20) {
                int end=std::min(20,next+6+int(g.index(6)));
                if(end>17) end=20;
                float b=end==20?12.42f:end*beamPitch;
                timber(planks,g,{a+.0015f,deck-.5f*skin,z},{b-.0015f,deck-.5f*skin,z},
                       width,skin,Y,j<8?1.06f:.965f);
                peg(planks,{a+(next==-20?.229f:.041f),deck,z-.026f},Y);
                peg(planks,{b-(end==20?.222f:.041f),deck,z+.025f},Y);
                for(int k=next+2;k<end-1;k+=2)
                    peg(planks,{k*beamPitch,deck,z+.011f},Y,.85f);
                next=end;a=b;
            }
        }
        anchor("person",{8.86f,deck,12.7f},-2.49f);
        anchor("person",{-1.38f,deck,11.69f},-3.079f);
    }

    void stairs() {
        Rng g(seed+993);
        // End the five treads one rise short of the deck. Each is
        // carried by three notched timbers on a pair of buried shoes.
        constexpr float run=.353f,h=1.f/6,front=apron-5*run;
        for(float x:{-1.45f,0.f,1.45f}) {
            bond(flight,g,{x-.184f,-.193f,front+.18f},{x+.184f,-.193f,front+.18f},
                 Z*.498f,.216f,.9f);
            // Saw the horizontal seats out of a single raking timber.
            // Its lower end runs level on the limestone for 310 mm
            // before turning up. Grain follows the straight lower edge.
            V3 u=normalize(Z*run+Y*h);
            Affine sloped{X,u,cross(X,u),{x,0,front}};
            Mesh stringer,part;
            for(int k=0;k<5;k++) {
                float y=(k+1)*h-.082f,z=front+k*run;
                float r=z+.034f,s=z+run+.034f;
                float a=k==0?.023f:.023f+(k-1)*h,b=.023f+k*h;
                geo::slab(stringer,{x+.084f,y,r},{x+.084f,y,s},
                    {x+.084f,b,s},{x+.084f,a,r},.168f,WOOD,.004f,0xd8c499);
                if(x!=0) peg(flight,{x+signNZ(x)*.084f,y-(k?.098f:.026f),z+.079f},
                             X*signNZ(x),1.35f);
            }
            geo::append(part,stringer,inverse(sloped));
            finish(flight,std::move(part),sloped);
        }
        timber(flight,g,{-1.596f,.764f,apron+.095f},{1.596f,.764f,apron+.095f},
               .20f,.21f);
        for(float x:{-1.45f,0.f,1.45f}) {
            timber(flight,g,{x,.693f,apron+.028f},{x,.693f,apron+.372f},.113f,.097f);
            peg(flight,{x,.709f,apron-.007f},-Z,1.55f);
        }
        for(int k=0;k<5;k++) {
            float y=h*(k+1),z=front+run*k;
            for(int i=0;i<2;i++) {
                float f=z+(i?.255f:.073f);
                timber(flight,g,{-1.63f,y-.041f,f},{1.63f,y-.041f,f},
                       .168f,.082f,Y,i?.97f:1.11f);
                for(float x:{-1.45f,0.f,1.45f}) peg(flight,{x,y,f},Y,1.42f);
            }
        }
    }
    static constexpr float postX=15.66f,roofFront=10.67f,roofBack=20.19f,
        roofPlate=5.04f,header=4.60f,wallStart=13.92f,skin=.295f,doorW=2.37f,doorH=3.013f;

    void lateral() {
        Rng g(seed+729);
        for(float side:{-1,1}) {
            // Light reaches these paths from both ends of the skene.
            // Thread each paving strip between deck and roof supports.
            Mesh pavement;
            float z=8.047f;
            constexpr int n=18;
            // Long landing slabs under the post feet. Two shorter
            // risers blend the pavement into the passing traffic.
            for(int j=0;j<n;j++) {
                float back=j==0?8.78f:j==1?9.48f:j==15?21.1f:j==16?21.61f:
                           j==17?22.03f:mix(9.48f,21.1f,(j-1+g.range(-.23f,.23f))/14);
                float level=j==0?.036f:j==1?.104f:j==16?.052f:j==17?-.045f:.154f;
                int nx=j%2?3:4;
                if(j<=1 || j>=16) nx=5;
                float a=12.34f;
                for(int k=0;k<nx;k++) {
                    float b=k+1==nx?16.14f:mix(12.34f,16.14f,(k+1+g.range(-.25f,.25f))/nx);
                    float front=j?z:z+g.range(-.285f,.146f);
                    float settle=level+g.range(-.006f,.004f);
                    float loss=g.range(.033f,.076f),knock=g.range(.15f,.91f);
                    float heel=g.range(.012f,.027f);
                    Tint t=tone(0xe9dfcd,g.range(.83f,1.06f));
                    std::array<V3,12> row{},old{};
                    for(int l=0;l<=18;l++) {
                        float u=l==1?.024f:l==17?.974f:l/18.f;
                        float x=mix(a+.001f,b-.001f,side>0?1-u:u);
                        float corner=(l==0||l==18)?.015f:0;
                        float traffic=saturate(1-sq((x-14.06f)*.838f));
                        float chip=loss*saturate(1.27f-std::abs(u-knock)*14);
                        float cut=front+traffic*.018f+chip+corner;
                        float h=x>15.25f && j>=2 && j<16?.154f:
                                settle-heel*traffic-corner+g.range(-.002f,.002f);
                        float base=std::min(-.209f,h-.29f);
                        auto p=[&](float z,float y){return V3{x*side,y,z};};
                        row={p(front+.006f,base),p(front+.004f,base+.08f),
                             p(cut,h-.052f-.34f*chip),p(cut+.009f,h-.019f-.29f*chip),
                             p(cut+.036f,h-.003f-.20f*chip),p(cut+.11f,h),
                             p(mix(front,back,.43f),h),p(back-.129f,h+.002f),
                             p(back-.035f,h),p(back-.009f,h-.009f),p(back-.002f,h-.031f),
                             p(back-.001f,base)};
                        for(int i=0;i<12;i++) {
                            int f=(i+1)%12;
                            if(l) pavement.quad(old[i],row[i],row[f],old[f],LIMESTONE,
                                   tone(t,i<=1?.75f:i==3?1.06f:.98f));
                            if(l==0||l==18) {
                                V3 centre=p(.5f*(front+back),.58f*base+.42f*h);
                                pavement.tri(centre,l?row[f]:row[i],l?row[i]:row[f],LIMESTONE,t);
                            }
                        }
                        old=row;
                    }
                    if(!j) for(int i=0;i<18;i++)
                        chip(wings,g,{side*g.range(a,b),-.003f,front-g.range(.008f,.177f)},
                             g.range(.012f,.047f));
                    a=b;
                }
                z=back;
            }
            geo::block(pavement,{side*14.235f,-.165f,14.91f},{3.75f,.231f,13.21f},SOIL,
                       .03f,0x886443);
            finish(wings,std::move(pavement));
            // Lateral cheek wall turns over the edge of the packed
            // terrace and ties the return of the building to the spur.
            for(int j=-1;j<3;j++) {
                float y=j*.289f;
                auto wall=[&](float z,float d) {return V3{side*(16.16f+d),0,z};};
                float turn=j%2?.492f:0;
                coursing(wings,g,wall,9.034f+turn,22.16f-turn,y,.289f,j==2?.606f:.528f,
                         g.range(.53f,.98f),j==2?1:.78f);
                auto curb=[&](float x,float d) {return V3{side*x,0,9.031f+d};};
                coursing(wings,g,curb,16.60f-turn,22.6f,y,.289f,j==2?.622f:.525f,.92f);
                auto tail=[&](float x,float d) {return V3{side*x,0,21.68f+d};};
                coursing(wings,g,tail,16.60f-turn,22.65f,y,.289f,j==2?.61f:.522f,.786f);
            }
            for(int i=0;i<183;i++) {
                float z=g.range(8.6f,20.4f),x=16.736f+sq(g.unit())*.58f;
                chip(wings,g,{x*side,.0f,z},g.range(.018f,.083f));
                if(g.chance(.083f)) tuft(wings,g,{side*x,0,z},g.range(.72f,1.48f));
            }
        }
    }

    // Unfired bricks bedded on a timber sill. Give the brown coat and
    // the lime finish separate eroded contours, so the missing plaster
    // exposes real tilted returns, rough backing and staggered bed joints.
    void daub(Mesh& m,V3 a,V3 b,float h,Rng& g) {
        float d=length(b-a);
        V3 u=normalize(b-a),v=cross(u,Y);
        bool footing=h>.9f;
        if(footing) {
            int count=int(ceilf(d/4.1f));
            for(int i=0;i<count;i++) {
                V3 x=mix(a,b,i/float(count)),z=mix(a,b,(i+1.f)/count);
                timber(room,g,x+Y*.072f,z+Y*.072f,.313f,.144f,Y,.79f);
                for(float q:{.079f,.918f})
                    for(float s:{-1.f,1.f}) peg(room,mix(x,z,q)+Y*.062f+v*(s*.156f),v*s,1.3f,1.67f);
            }
            h-=.144f;a+=Y*.144f;b+=Y*.144f;
        }
        constexpr float bed=.124f;
        geo::beam(m,a+Y*(.5f*h),b+Y*(.5f*h),bed*2-.011f,h,MUD_BRICK,.006f,0x9b8262);
        // Form the visible courses over the sill. Above the deepest
        // spall the brick faces are under continuous render.
        for(int j=0;j<(footing?5:0);j++) {
            float s=0;
            while(s<d-.003f) {
                float e=std::min(d,s+(!s && (j%2)?.18f:g.range(.311f,.488f)));
                if(d-e<.13f) e=d;
                float y=.058f+.116f*j;
                auto p=a+Y*y;
                geo::beam(m,p+u*s,p+u*e,2*bed+g.range(-.002f,.004f),.115f,MUD_BRICK,
                          g.range(.004f,.009f),tone(0xe3c5a6,g.range(.84f,1)));
                s=e;
            }
        }
        for(float sign:{-1,1}) {
            auto face=v*sign;
            constexpr int N=17;
            std::array<V3,N> last{},s{};
            float phase=g.range(-PI,PI);
            bool wallFace=footing && sign<0 && a.z<15;
            int n=int(ceilf(d/(footing?(wallFace?.0087f:.018f):.089f)));
            std::vector<V3> patches;
            for(int i=0;i<int(d/1.36f)+2;i++)
                patches.push_back({g.range(.17f,d-.18f),g.range(.064f,.49f),g.range(.118f,.44f)});
            if(footing) {
                patches.push_back({.132f,.354f,.194f});
                patches.push_back({d-.221f,.244f,.279f});
            }
            for(int j=0;j<=n;j++) {
                float t=(j+(j&&j!=n?g.range(-.29f,.29f):0))/n;
                float x=t*d;
                float broken=.032f+.017f*sinf(4*x+phase)+.013f*sinf(12*x-phase);
                for(auto& notch:patches) {
                    float q=fabsf((x-notch.x)/notch.z);
                    float v=saturate(1-q*q*q);
                    broken+=.59f*notch.y*v*(.85f+.095f*sinf(31*x+phase)+.055f*sinf(53*x)+
                                             .037f*cosf(117*x+phase)+.022f*sinf(x*214));
                }
                float low=footing?clamp(broken+g.range(-.006f,.008f),.018f,.524f):.005f;
                float scratch=.009f+low*clamp(.6f+.23f*sinf(12*x+phase)+.113f*cosf(43*x)
                                              +.031f*sinf(x*145),.13f,.89f);
                float start=footing?std::min(low-.009f,scratch):.002f;
                V3 p=mix(a,b,sign<0?1-t:t);
                float trim=j==0 || j==n?.026f:0;
                float ripple=.0018f*sinf(8*x+phase)+.00043f*sinf(32*x+phase);
                auto at=[&](float height,float depth) {
                    return p+Y*height+face*(depth-trim+ripple);
                };
                s[0]=at(start,.114f);
                s[1]=at(start-.001f,.132f);
                s[2]=at(start+.003f,.135f);
                s[3]=at(low,.1355f);
                s[4]=at(low-.001f,.143f+g.range(-.002f,.002f));
                s[5]=at(low+.005f,.148f);
                s[6]=at(low+.018f,.149f+g.range(-.0014f,.0014f));
                s[7]=at(low+.06f,.148f);
                for(int i=8;i<=14;i++) {
                    float y=mix(low+.06f,h-.037f,(i-7)/7.f);
                    float fluctuation=.0018f*sinf(8*y+12*x)+g.range(-.00025f,.00025f);
                    s[i]=at(y,.147f+fluctuation);
                }
                s[15]=at(h-.002f,.145f);
                s[16]=at(h-.002f,.113f);
                if(j) for(int i=0;i<N;i++) {
                    int k=(i+1)%N;
                    bool under=i<=2 || i==N-1;
                    Tint tint=under?0xffefdb:i<=4?0xdabf96:i<=6?0xeacfa7:0xffdfae;
                    m.quad(last[i],s[i],s[k],last[k],under?MUD_BRICK:PLASTER,tint);
                }
                last=s;
            }
            // Short splinters of old finish collect on the deck at the
            // exposed side of the sill, never across the threshold.
            if(footing) for(auto loss:patches) {
                int count=g.index(16);
                for(int j=0;j<count;j++) {
                    float along=clamp(loss.x+loss.z*g.range(-.57f,.73f),.12f,d-.12f);
                    V3 p=mix(a,b,sign<0?1-along/d:along/d)-Y*.144f;
                    p+=face*g.range(.16f,.235f);
                    float sz=g.range(.009f,.046f);
                    auto pose=translate(p)*rotY(g.range(-PI,PI))*scale({sz,sz*.23f,sz*.67f});
                    place(room,chips[g.index(chips.size())],pose,0xe9cda6,PLASTER);
                }
            }
        }
    }

    // Build the joinery in the shop once. Roof boards settle together
    // between trusses. The plate, pivot shoes and beam bearings stay at
    // their marked levels. Move the pans and covers down the fall where
    // the battens have eased, preserving their overlap and grain axes.
    void fitShop(Affine frame,float pitch) {
        std::unordered_map<uint32_t,MeshId> stock;
        for(unsigned i=0;i<shop.placementCount();++i) {
            auto piece=shop.placementInstance(i);
            auto name=shop.label(i);
            auto pose=inverse(piece.inv);
            bool roof=name==tiling;
            if(!roof && stock.contains(piece.root)) {
                w.s.place(stock.at(piece.root),pose,piece.mat,piece.tint,{},name);
                continue;
            }
            Affine relative=inverse(frame)*pose;
            Affine source=inverse(relative);
            auto warp=[&](V3 p,bool tile) {
                V3 q=point(relative,p);
                float x=q.x,z=q.z;
                float bay=.5f+.5f*cosf(2.007f*x+.11f);
                float cant=saturate((fabsf(z)-4.77f)*3.33f);
                float span=saturate((q.y-.093f)*.93f);
                float sag=(.028f+.028f*bay+.024f*sinf(.592f*x+.23f*z));
                float drop=sag*span+.033f*bay*sq(cant);
                V3 d{0,-drop,0};
                if(tile) {
                    float gate=saturate(fabsf(z)*2.83f)*saturate((16.1f-fabsf(x))*1.73f);
                    float slide=.024f*sinf(9.06f*x+2.71f*z)+.022f*cosf(2.76f*x-3.47f*z);
                    float edge=.024f*sinf(2.53f*x+z*.86f)+.013f*sinf(6.13f*x+z*4.49f);
                    d+=V3{edge,-pitch*signNZ(z)*slide,slide}*gate;
                }
                return p+vector(source,d);
            };
            Mesh m;
            // Kit meshes share storage between placements. Copy only
            // their own leaves, keeping the wood's original local axis.
            auto copy=[&](auto& self,unsigned node)->void {
                auto leaf=shop.blas[node];
                if(!leaf.count) {
                    self(self,leaf.first);self(self,leaf.first+1);return;
                }
                for(unsigned j=leaf.first;j<leaf.first+leaf.count;++j) {
                    auto t=shop.tris[j];
                    bool tile=roof && t.mat==TERRACOTTA;
                    V3 a=t.a,b=t.a+t.e1,c=t.a+t.e2;
                    if(tile) {
                        V3 site=point(relative,(a+b+c)/3);
                        float x=site.x,z=site.z;
                        float batch=.103f*cosf(1.7f*x-1.48f*z)+.051f*cosf(4.6f*x+2.4f*z);
                        float worn=.736f+batch+.035f*sinf(3.21f*x+2.75f*z);
                        // Newer lots at the repaired verge and eaves.
                        float patch=std::min({sq((x-8.61f)/1.85f)+sq((z+3.86f)/.91f),
                           sq((x+5.97f)/1.11f)+sq((z+2.34f)/.77f),
                           sq((x+13.6f)/1.78f)+sq((z-3.37f)/1.62f)});
                        float fresh=saturate((1.21f-patch+batch)*2.8f);
                        V3 clay=untint(t.tint)*V3(.939f,1.064f,1.17f)*worn;
                        t.tint=tint(mix(clay,V3(1,.843f,.792f),fresh*.94f));
                    }
                    if(roof) {
                        a=warp(a,tile);b=warp(b,tile);c=warp(c,tile);
                    }
                    if(t.smooth==NONE) m.tri(a,b,c,t.mat,t.tint);
                    else {
                        auto ns=shop.smooth[t.smooth];
                        auto bend=[&](uint32_t packed) {
                            V3 n=unpackNormal(packed);
                            if(!roof) return n;
                            // Tilt the shading normal through the same
                            // angle as the displaced triangular surface.
                            V3 u=normalize(cross(t.e1,t.e2)),v=normalize(cross(b-a,c-a));
                            V3 turn=cross(u,v);
                            return normalize(n+cross(turn,n)+cross(turn,cross(turn,n))/
                                             std::max(.1f,1+dot(u,v)));
                        };
                        m.smooth(a,b,c,bend(ns.a),bend(ns.b),bend(ns.c),t.mat,t.tint);
                    }
                }
            };
            copy(copy,piece.root);
            auto id=w.s.addMesh(name,std::move(m));
            if(!roof) stock.emplace(piece.root,id);
            w.s.place(id,pose,piece.mat,piece.tint,{},name);
        }
    }
    void building() {
        Rng g(seed+1948);
        Mesh panels;
        constexpr float xwall=12.06f,zc=wallStart+.5f*skin;
        float a=-xwall;
        for(int i=0;i<3;i++) {
            float x=(i-1)*6.66f;
            float b=x-.5f*doorW;
            daub(panels,{a,deck,zc},{b,deck,zc},header-deck,g);
            a=x+.5f*doorW;
            daub(panels,{b,deck+doorH,zc},{a,deck+doorH,zc},header-deck-doorH,g);
            arch::Opening o{doorW,doorH,skin};
            o.seed=g.next();
            if(i==2) {o.left=1.33f;o.right=.34f;}
            kit.door(translate(centre+V3{x,deck,wallStart})*rotY(PI),entrance,o);
            // Outer frame overlapping the plaster keys the head into
            // the wall. Leave the rebate and through swing unobstructed.
            for(int s:{-1,1}) {
                float post=x+s*(doorW*.5f+.046f);
                timber(entrance,g,{post,deck,wallStart-.042f},{post,deck+doorH,wallStart-.042f},
                       .123f,.119f,Z,.83f);
                for(float y:{deck+.23f,deck+doorH-.34f})
                    peg(entrance,{post,y,wallStart-.10f},-Z,1.28f);
            }
            float cap=deck+doorH+.071f;
            timber(entrance,g,{x-1.52f,cap,wallStart-.064f},{x+1.52f,cap,wallStart-.064f},
                   .17f,.146f,Y,.88f);
            for(int s:{-1,1}) peg(entrance,{x+s*1.24f,cap,wallStart-.15f},-Z,1.35f);
        }
        daub(panels,{a,deck,zc},{xwall,deck,zc},header-deck,g);
        for(int s:{-1,1}) {
            float x=s*(xwall-skin*.5f);
            daub(panels,{x,deck,wallStart+skin},{x,deck,roofBack-skin},header-deck,g);
            timber(room,g,{x,header+.22f,wallStart},{x,header+.22f,roofBack},
                   .32f,.44f);
            for(float z:{wallStart+.125f,17.2f,roofBack-.12f}) {
                timber(room,g,{x,deck,z},{x,header,z},.375f,.247f,X);
                for(float y:{1.18f,4.16f}) peg(room,{x+s*.122f,y,z},X*float(s),1.3f);
            }
        }
        // Let daylight and air through the shaded strip between the
        // plastered shoulder of the changing room and the roof beam.
        float ledge=header-.58f;
        daub(panels,{-xwall,deck,roofBack-.5f*skin},{xwall,deck,roofBack-.5f*skin},
             ledge-deck,g);
        for(int i=-3;i<3;i++) {
            float a=i*3.86f,b=a+3.86f,z=roofBack-.134f;
            timber(room,g,{a,ledge+.06f,z},{b,ledge+.06f,z},.36f,.12f);
            for(int j=1;j<10;j++) {
                float x=mix(a,b,j/10.f);
                timber(room,g,{x,ledge+.104f,z},{x,header+.014f,z},.067f,.082f,Z);
            }
        }
        for(float z:{roofBack-.1f,wallStart+.138f}) {
            for(int i=-3;i<=3;i++) {
                if(z<16 && (i==0||abs(i)==2)) continue;
                float x=i*3.86f;
                timber(room,g,{x,deck,z},{x,header,z},.227f,.377f,Z);
                for(float y:{deck+.18f,header-.154f}) {
                    V3 dir=z<16?-Z:Z;
                    peg(room,{x,y,z+dir.z*.188f},dir,1.6f);
                }
            }
        }
        finish(room,std::move(panels));

        // Put the end posts down on the two through passages. Keep
        // the middle free so the chorus can climb to the centre door.
        for(float z:{roofFront+.10f,roofBack-.10f}) {
            for(float x:{-postX,-11.91f,-3.83f,3.83f,11.91f,postX}) {
                bool end=std::abs(x)>15;
                if(!end && z>16) continue;
                float foot=end?.154f:deck;
                arch::Post p{header-foot,.246f,.81f,.81f,g.next()};
                if(x< -15) p.left=0;
                if(x>15) p.right=0;
                kit.post(translate(centre+V3{x,foot,z}),posts,p);
            }
        }
        // Half-lap the deep longitudinal girders at the supports.
        // A pair of hardwood pins straddles each division.
        auto girder=[&](View label,float z,std::initializer_list<float> divisions) {
            auto first=divisions.begin();
            for(auto it=first;it+1!=divisions.end();++it) {
                float l=*it,r=*(it+1);
                for(float offset:{-.11f,.11f}) {
                    float y=header+.22f+offset;
                    float a=l-(it==first?.22f:offset),b=r+(it+2==divisions.end()?.22f:-offset);
                    timber(label,g,{a,y,z},{b,y,z},.36f,.221f);
                }
                for(float x:{l+.08f,l-.08f}) {
                    peg(label,{x,header+.21f,z-.18f},-Z,2.0f);
                    peg(label,{x,header+.21f,z+.18f}, Z,2.0f);
                }
            }
        };
        girder(posts,roofFront+.10f,{-postX,-11.91f,-3.83f,3.83f,11.91f,postX});
        girder(room,wallStart+.138f,{-11.91f,-3.86f,3.86f,11.91f});
        girder(room,roofBack-.10f,{-postX,-11.58f,-3.86f,3.86f,11.58f,postX});
        arch::Roof roof{2*postX+.20f,roofBack-roofFront,.313f,.32f,false,INHERIT};
        roof.verge=.49f;
        roof.seed=6602;
        Affine frame=translate(centre+V3{0,roofPlate,(roofFront+roofBack)*.5f});
        kit.roof(frame,tiling,roof);
        fitShop(frame,roof.pitch);
    }

    void inspections() {
        view("climb-face",{-10.41f,17.04f,-51.47f},{-6.4f,14.62f,-45.25f},49);
        view("climb-oblique",{-14.81f,17.68f,-44.43f},{-6.26f,14.74f,-44.1f},43);
        view("climb-east",{.19f,18.58f,-45.8f},{-6.81f,14.64f,-45.3f},46);
        view("climb-join",{-8.51f,13.65f,-50.68f},{-8.46f,12.32f,-48.71f},48);
        view("climb-detail",{-6.4f,15.39f,-45.62f},{-5.91f,15.31f,-43.75f},42);
        view("climb-down",{-4.42f,19.38f,-41.14f},{-8.7f,12.94f,-48.23f},48);
        view("climb-cap",{-5.41f,17.72f,-43.83f},{-4.17f,15.27f,-40.17f},47);
        view("climb-inner",{-2.63f,16.28f,-37.3f},{-4.33f,15.32f,-40.63f},43);
        view("climb-plan",{-6.81f,25.66f,-45.99f},{-6.91f,14.22f,-45.33f},51);
        view("climb-bond",{-11.8f,14.44f,-45.76f},{-8.04f,13.61f,-46.21f},40);
        view("climb-toe",{-6.98f,13.47f,-49.77f},{-8.98f,12.32f,-48.61f},44);
        view("climb-route",{-13.18f,24.92f,-49.95f},{-6.29f,14.81f,-44.64f},54);
        view("walk-face",{-5.74f,26.14f,-39.3f},{-5.03f,14.66f,-39.72f},37);
        view("walk-oblique",{-12.08f,17.28f,-37.07f},{-4.34f,15.06f,-40.2f},36);
        view("walk-join",{-3.89f,16.18f,-40.07f},{-1.81f,14.71f,-38.27f},41);
        view("walk-detail",{1.49f,16.06f,-39.87f},{-.42f,14.97f,-39.27f},39);
        view("benches-face",{0,17,31},{0,7,-21},49);
        view("benches-oblique",{-21,17,-31},{9,4,-12},50);
        view("benches-join",{-2,2,.5f},{6,2,-14},28);
        view("benches-detail",{8.86f,6.15f,-15.81f},{9.88f,4.41f,-17.88f},33);
        view("benches-wear",arc(29.11f,.27f,10.54f),arc(30.73f,.289f,9.41f),32);
        view("benches-seated",{6.03f,1.77f,-9.75f},{9.14f,1.53f,-13.65f},42);
        view("benches-rim",arc(39.16f,-.63f,15.14f),arc(37.1f,-.55f,13.06f),33);
        view("benches-corner",{12.45f,3.03f,-4.39f},{15.88f,1.38f,-1.18f},34);
        view("benches-joint",{11.33f,2.69f,-10.38f},{12.94f,1.29f,-9.74f},37);
        auto inspect=[&](View name,int aisle,float from,float high,float towards,
                          float targetHeight,float sweep,float fov) {
            float a=centreline(aisle);
            auto p=arc(from,a,high)+V3{cosf(a),0,sinf(a)}*sweep;
            view(name,p,arc(towards,a,targetHeight),fov);
        };
        inspect("aisles-face",1,4,6.5f,29,7.6f,0,37);
        inspect("aisles-oblique",1,40,16.63f,25,6,3.1f,47);
        inspect("aisles-join",3,10,1.8f,13.85f,.31f,-1.5f,31);
        inspect("aisles-detail",0,17.24f,3.84f,19.29f,3.27f,1.63f,32);

        view("revetment-face",{30,19,24},{28,7,-5},42);
        view("revetment-oblique",{56,22,-24},{28,9,-14},49);
        view("revetment-join",{19,3,6},{22,4,-1.71f},36);
        view("revetment-detail",{23.03f,9.13f,-.74f},{24.638f,6.87f,-3.27f},42);
        view("revetment-walk",{28,16.45f,-28.16f},{17,14.4f,-37.52f},42);
        view("revetment-bed",{7.4f,16.7f,-45.41f},{9.2f,14.27f,-40.1f},48);
        view("revetment-tree",{27.01f,6.63f,2.56f},{25.79f,4.26f,-.99f},37);
        view("revetment-side",{-14.71f,5.62f,10.57f},{-22.34f,3.21f,-2.1f},42);
        view("revetment-west",{-8.9f,4.32f,9.06f},{-17.21f,1.69f,-.67f},35);
        view("revetment-east",{12.31f,4.79f,3.66f},{18.13f,1.69f,-.41f},35);
        view("revetment-bank",{-36.21f,18.22f,-34.57f},{-29.67f,12.8f,-29.39f},41);
        view("revetment-hill",{-68,34,-34},{-16,10,-12},32);
        view("revetment-return",{12.74f,1.24f,3.22f},{13.95f,.56f,.76f},36);
        view("revetment-rear",{-2,36,-93},{1,11,-33},41);
        view("revetment-corner",{-51,27,-56},{-28,12,-27},39);
        view("revetment-bench",{-41.2f,16.8f,-28.5f},{-34.5f,13.8f,-21.7f},42);
        view("revetment-ridge",{35.7f,21,-37.5f},{25,13,-31.3f},44);
        view("revetment-pocket",{38.35f,15.05f,-31.63f},{39.56f,6.93f,-25.18f},39);
        view("revetment-spur",{-53.61f,22.16f,-24.28f},{-36.74f,11.71f,-16.33f},36);
        view("revetment-cut",{21.06f,15.96f,-41.68f},{17.67f,14.43f,-37.2f},32);
        view("revetment-ledge",{-13.72f,17.98f,-48.32f},{-15.53f,13.95f,-39.02f},38);
        view("revetment-upper",{40.78f,8.91f,-24.16f},{39.55f,6.59f,-25.08f},37);
        view("revetment-olive",{27.9f,7.98f,1.03f},{25.8f,5.86f,-.98f},37);
        view("revetment-roots",{26.99f,6.71f,-.09f},{25.82f,5.43f,-1.14f},44);
        view("revetment-lime",{3.53f,18.99f,-47.65f},{1.32f,14.73f,-42.21f},33);
        view("revetment-shelf",{-5.73f,16.6f,-46.31f},{1.3f,14.19f,-43.01f},31);
        view("revetment-town",{-39.03f,21.8f,-49.02f},{-11.42f,13.68f,-41.37f},37);
        view("revetment-fault",{34.92f,17.71f,-31.81f},{29.07f,13.72f,-29.01f},38);
        view("drain-pool",{12.81f,.57f,3.82f},{12.56f,-.09f,2.82f},33);
        view("drain-spread",{-13.52f,1.46f,4.09f},{-12.61f,-.05f,2.52f},43);
        view("benches-upper",arc(37.44f,.369f,15.68f),arc(41.3f,.46f,14.75f),32);
        view("benches-flight",arc(38.95f,-.398f,15.72f),arc(34.12f,-.27f,11.25f),32);
        view("orchestra-sweep",{-1.2f,.66f,-4.01f},{-.48f,.018f,-3.13f},33);
        view("orchestra-pivot",{5.61f,.57f,2.44f},{5.14f,.017f,1.64f},27);
        view("orchestra-light",{1.11f,.51f,7.21f},{.36f,.011f,6.52f},29);

        view("orchestra-face",{0,25,-24},{0,0,0},48);
        view("orchestra-oblique",{17,6,-9},{-3,0,0},43);
        view("orchestra-join",{8,1.34f,6},{14,.05f,4},38);
        view("orchestra-detail",{7.71f,.73f,-6.96f},{8.75f,0,-7.96f},42);
        view("orchestra-trail",{15.34f,1.74f,7.81f},{13.7f,0,5.87f},39);
        view("orchestra-heel",{.95f,1.31f,7.6f},{.25f,0,6.5f},36);
        view("orchestra-turn",{-5.76f,1.08f,4.63f},{-4.33f,0,3.14f},34);
        view("orchestra-step",{5.17f,.55f,-.12f},{6.08f,.08f,1.54f},27);
        view("orchestra-drift",{-7.04f,.93f,-4.71f},{-7.18f,.02f,-3.3f},37);
        view("orchestra-centre",{.5f,.33f,-6.2f},{.13f,.12f,-.43f},19);
        view("orchestra-gap",{1.13f,3.21f,-3.91f},{-.59f,0,-3.12f},39);
        view("orchestra-scuff",{16.69f,.44f,6.32f},{15.43f,.072f,7.99f},34);
        view("drain-face",{3.4f,13,4},{0,.31f,-10},43);
        view("drain-oblique",{6,1.9f,-8.5f},{11.1f,0,-6.1f},32);
        inspect("drain-join",0,10,2.04f,12.62f,0,1.53f,37);
        view("drain-detail",{-.13f,1.07f,-10.83f},{.47f,.02f,-11.97f},38);
        view("drain-trap",{10.78f,2.69f,2.01f},{12.67f,0,.69f},46);
        view("drain-exit",{12.45f,.33f,2.82f},{12.64f,-.038f,1.66f},31);
        view("drain-head",{12.09f,.78f,1.31f},{12.69f,0,.06f},41);
        view("drain-run",{12.19f,2.76f,-.55f},{12.62f,-.026f,1.51f},49);
        view("drain-fall",{12.73f,.57f,1.02f},{12.65f,-.086f,2.53f},39);
        view("drain-silt",{13.37f,.445f,2.96f},{12.59f,-.071f,2.23f},39);
        view("drain-west",{-10.53f,1.97f,2.44f},{-12.86f,-.01f,1.84f},46);
        view("parodoi-face",{-14.15f,2.40f,1.4f},{-13.89f,1.97f,12},37);
        view("parodoi-oblique",{23.7f,9,7},{12.71f,1.30f,15.77f},50);
        view("parodoi-join",{13.75f,2.1f,23.3f},{14.14f,1.57f,11},46);
        view("parodoi-detail",{-12.02f,1.01f,6.96f},{-14.04f,.092f,8.69f},36);
        view("parodoi-bearing",{-14.29f,.73f,9.23f},{-15.57f,.22f,10.77f},33);
        view("parodoi-return",{12.96f,.73f,19.8f},{14.1f,-.012f,21.91f},38);

        view("platform-face",{0,3.67f,-8.3f},{0,1.26f,10.1f},40);
        view("platform-oblique",{-15.46f,4.44f,3},{-5.91f,1.3f,11.51f},35);
        view("platform-join",{-7.2f,.36f,8.51f-extension},{-5.97f,.83f,10.44f-extension},34);
        view("platform-head",{3.18f,.34f,8.26f},{3.79f,.94f,9.46f},39);
        view("platform-support",{-5.31f,1.43f,6.39f},{-3.74f,.91f,10.27f},36);
        view("platform-foot",{11.09f,.662f,7.61f},{11.93f,.48f,9.28f},37);
        view("platform-act",{6.44f,1.76f,9.84f},{8.94f,.993f,12.62f},27);
        view("platform-bed",{9.46f,.651f,10.243f},{9.49f,.776f,9.36f},48);
        view("platform-detail",{2,1.97f,10.86f},{3.23f,1.f,11.48f},36);
        view("stair-face",{-1.2f,1.75f,4.2f-extension},{0,.55f,9.02f-extension},34);
        view("stair-oblique",{4.16f,1.97f,7.52f-extension},{0,.65f,9.23f-extension},34);
        view("stair-join",{-3.56f,.57f,8.98f-extension},{-1.35f,.87f,9.88f-extension},32);
        view("stair-detail",{2.36f,.41f,7.69f-extension},{1.4f,.22f,8.51f-extension},36);
        view("skene-face",{0,4,-13.3f},{0,2,15.38f},36);
        view("skene-oblique",{-23.9f,7.67f,32.34f},{-1,3,16.66f},42);
        view("skene-join",{-1.64f,2.25f,12.15f},{-3.52f,2.38f,14.83f},59);
        view("skene-detail",{5.44f,1.81f,12.59f},{5.19f,1.39f,13.93f},43);
        view("skene-return",{4.85f,1.46f,13.31f},{5.28f,1.28f,13.94f},33);
        view("skene-rear",{2.45f,1.73f,21.74f},{2.11f,1.31f,20.2f},32);
        view("doors-sill",{5.82f,1.36f,13.14f},{6.46f,1.15f,13.98f},33);
        view("skene-vent",{-6.94f,3.57f,22.92f},{-7.57f,4.13f,20.01f},30);
        view("doors-face",{.33f,2.53f,9.3f},{0,2.57f,13.97f},45);
        view("doors-oblique",{5.17f,2.41f,9.61f},{6.74f,2.45f,14.12f},48);
        view("doors-join",{.06f,2.71f,17.5f},{.1f,2.4f,14.08f},48);
        view("doors-detail",{-.54f,2.39f,13.27f},{.005f,2.22f,14.147f},32);
        view("doors-pivot",{5.95f,1.277f,14.69f},{5.727f,1.14f,14.163f},24);
        view("doors-bar",{1.6f,2.25f,15.67f},{.64f,2.21f,14.13f},30);
        view("porch-face",{-1.18f,2.83f,2.1f},{-3.65f,2.69f,10.73f},34);
        view("porch-oblique",{14.7f,2.94f,6.91f},{4.17f,2.5f,11.71f},33);
        view("porch-join",{2.59f,2.17f,9.5f},{3.83f,1.161f,10.76f},31);
        view("porch-detail",{-5.19f,3.71f,9.84f},{-3.92f,4.37f,10.73f},34);
        view("roof-face",{-3.66f,12,-8},{0,5.03f,14.75f},45);
        view("roof-oblique",{23,9.2f,9.1f},{10,5.16f,16.92f},37);
        view("roof-join",{20.34f,2.23f,15.49f},{14.3f,5.58f,15.38f},56);
        view("roof-detail",{14.99f,6.14f,9.35f},{14.26f,5.06f,10.82f},38);
        view("roof-framing",{6.67f,2.47f,12.15f},{9.84f,5.36f,15.38f},56);
        view("roof-ridge",{17.52f,7.14f,16.19f},{15.74f,6.83f,15.45f},32);
        view("roof-pass",{7.88f,7.51f,8.93f},{8.83f,5.36f,11.53f},37);
        view("roof-board",{-11.58f,4.54f,9.36f},{-10.36f,5.02f,10.54f},39);
        view("study-lower",{-14.51f,12.79f,-27.83f},{5.56f,2.06f,-1.31f},40);
        view("study-axis",{-9.95f,11.08f,-26.31f},{4.02f,2.29f,1.12f},41);
        for(int frame:{720,792,800,812,818,846,863,864,936,1007,1295,1296,1314})
            w.s.addCamera("theatre-f"+std::to_string(frame),sampleFilm(frame));
    }

    // Bound the cut beneath both lens tracks, including the aisle at
    // the wide-angle eye. Use the minimum possible radial projection
    // under the flattened centre as a conservative seat height bound.
    void clearances() {
        for(int j=720;j<=1007;j++) {
            auto cam=sampleFilm(j);
            for(float t:{-.5f,0.f,.5f}) {
                V3 p=cam.eye+cam.velocity*(t*FILM_SHUTTER)-centre;
                float r=hypotf(p.x,p.z);
                float seats=clamp((r/.943f-bottom)/going+1,0,rows)*rise+.05f;
                if(p.y<seats+1.45f || (r>41.37f && p.y<16.36f))
                    throw std::logic_error("theatre camera track");
            }
        }
    }

    void run() {
        w.occupy(-173,-91,-81,-18);
        clearances();
        smallParts();
        rocks(false);
        rocks(true);
        stock();
        audience();
        revetment();
        drainage();
        floor();
        platform();
        stairs();
        lateral();
        building();
        for(auto p:{V3{32.28f,0,.57f},V3{27.17f,0,6.2f},V3{42.12f,0,-18.75f},
                    V3{39.55f,0,-25.08f},V3{-32.16f,0,2.26f},V3{-27.53f,0,8.8f},
                    V3{-21.92f,0,16.03f},V3{20.62f,0,13.73f}}) {
            p.y=bed(p);
            anchor("tree",p,0);
        }
        inspections();
    }
};

void theatre(World& w) { Yard(w).run(); }
const WorldModule module{"theatre",40,theatre};
} // namespace
} // namespace polis
