#include "world.hpp"
#include "terrain.hpp"
#include "architecture.hpp"
#include "cameras.hpp"
#include "geom.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace polis {
namespace {
using geo::Rng;
constexpr uint64_t seed=0x494b524941ull;
constexpr V3 centre{-127,34,-45}, X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr int rows=36;
constexpr float rise=15.f/rows, going=.75f, bottom=13.5f, top=bottom+rows*going;
constexpr float rear=41.58f;
constexpr float deck=1.f;
using View=std::string_view;

constexpr View bench="theatre.benches", stair="theatre.aisles",
    retaining="theatre.revetment", surface="theatre.orchestra", channel="theatre.drain",
    wings="theatre.parodoi", planks="theatre.platform", flight="theatre.stair",
    room="theatre.skene", entrance="theatre.doors", posts="theatre.porch",
    tiling="theatre.roof";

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
    {-4.0f,0,1.68f}, {-5.75f,0,.55f}, {-5.29f,0,-.95f}, {-4.17f,0,-1.53f},
    {-2.85f,0,-1.01f}, {-2.04f,0,.09f}, {-2.35f,0,1.18f},
    {2.55f,0,.58f}, {3.76f,0,-.15f}, {4.77f,0,.48f}, {5.77f,0,1.23f}, {6.93f,0,1.37f}
};

struct Yard {
    World& w;
    arch::Kit kit;
    std::vector<MeshId> chips,weeds,rough,boards;
    MeshId pin;
    explicit Yard(World& world):w(world),kit(world.s) {}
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
    }
    void chip(View name,Rng& g,V3 p,float size) {
        V3 dim{size,size*g.range(.48f,.99f),size*g.range(.51f,1.12f)};
        Affine pose=translate(p)*rotY(g.range(-PI,PI))*scale(dim);
        Tint t=tint(V3(1,.946f,.844f)*g.range(.42f,.98f));
        place(name,chips[g.index(chips.size())],pose,t,g.chance(.47f)?LIMESTONE:CRAG);
    }
    void tuft(View name,Rng& g,V3 p,float size) {
        auto pose=translate(p)*rotY(g.range(-PI,PI))*scale(size);
        place(name,weeds[g.index(weeds.size())],pose);
    }

    // Courses of stones dressed to their own radial joint lines. The
    // foot hollow is a lower seat for the feet of the next row. Abrasion
    // varies across a tread, strongest on the walking line in the aisle.
    // Each block has two end cuts, one or two nicks in the brow, a true
    // bearing plane, and a splayed bottom sunk into the bed.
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
        constexpr int N=16;
        constexpr float stations[]={0,0,.072f,.141f,.229f,.323f,.41f,.5f,.593f,
                                    .69f,.79f,.879f,.931f,1,1};
        std::array<V3,N> last{},row{},oldNormals{},normals{};
        constexpr int M=std::size(stations)-1;
        for(int j=0;j<=M;j++) {
            float t=j==1?end:j==M-1?1-end:stations[j];
            if(j>=2 && j<=M-2) t+=g.range(-.015f,.015f);
            float u=mix(u0,u1,mix(joint,1-joint,t));
            float breakage=scar*saturate(1.09f-std::abs(t-nick)*8.6f);
            float arris=j==0||j==M?fracture*g.range(.54f,.89f):0;
            float chip=damage*saturate(1-std::abs(t-damagedEnd)*7.3f);
            float cut=std::min((step?.047f:.116f),.53f*arris+breakage+chip);
            float polish=tread*saturate(1.f-sq(2.1f*(t-.51f)));
            float brow=front+g.range(-.007f,.009f)+.49f*polish+rake*(2*t-1);
            float level=y+settle+roll*(2*t-1)-arris*.66f;
            float topFace=level-polish+g.range(-.0045f,.0049f)-.24f*cut;
            float lower=y-h-.08f, depth=step?.067f:.111f;
            float edge=brow+cut, back=run-.005f-arris*.62f;
            float round=bevel*(step?.86f:1.59f)*g.range(.83f,1.21f);
            float lip=step?.011f:.032f;
            auto p=[&](float s,float q){
                float edge=std::max(.0f,1-s*3.76f);
                float side=(j==0?1.f:j==M?-1.f:0);
                float retreat=side*.46f*end*edge*saturate((q-topFace+.22f)*5.18f);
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
            V3 dir=normalize(span.at(r0,u+.008f)-span.at(r0,u-.008f));
            for(int i=0;i<N;i++) {
                V3 a=normalize(row[i]-row[(i+N-1)%N]),b=normalize(row[(i+1)%N]-row[i]);
                normals[i]=normalize(cross(dir,a+b));
            }
            if(j>0) for(int i=0;i<N;++i) {
                int k=(i+1)%N;
                float value= i<2?.58f:i<4?.80f:i<6?.85f:
                             i<8?1.16f:i<=9?1.f:i<13?.885f:.69f;
                if(j==1 || j==M) value*=.84f;
                if(i==11 || i==12) value*=g.range(.72f,.93f);
                if(i>=5 && i<=7 && cut<.045f) {
                    auto mat=tone(base,value);
                    m.smooth(last[i],row[i],row[k],oldNormals[i],normals[i],normals[k],LIMESTONE,mat);
                    m.smooth(last[i],row[k],last[k],oldNormals[i],normals[k],oldNormals[k],LIMESTONE,mat);
                } else m.quad(last[i],row[i],row[k],last[k],LIMESTONE,tone(base,value));
            }
            if(j==0 || j==M) {
                V3 c=p(.49f*run,y-.58f*h);
                for(int i=0;i<N;i++) {
                    int k=(i+1)%N;
                    m.tri(c,j?row[k]:row[i],j?row[i]:row[k],LIMESTONE,tone(base,.83f));
                }
            }
            last=row;oldNormals=normals;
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

    void audience() {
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
                        if(std::abs(p.y-y)>.094f) throw std::logic_error("theatre seat bearing");
                        anchor("seat",p,atan2f(-p.x,-p.z));
                    }
                }
            }
            finish(bench,std::move(m));
        }
        for(int i=0;i<aisles;i++) {
            Span span{i,true};
            Mesh m;
            Rng g(seed+717+i),scatter(seed+879+i);
            for(int j=0;j<rows*2;j++) {
                float r=bottom+.5f*going*j,y=.5f*rise*(j+1);
                bedding(m,span,r,r+.5f*going,y-.5f*rise-.062f,2);
                seat(m,span,r,0,1,y,g,scatter);
            }
            finish(stair,std::move(m));
        }
    }

    // Individually split revetment stones. Four straight beds with
    // irregularly trimmed arrises and a coarser, sometimes proud face.
    // Local +Z is the exposed face and Y=0 the flat underside.
    void rocks() {
        Rng g(seed+4);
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
            for(int i=0;i<n*4;i++) {
                curve[i]=(i%n+g.range(.24f,.71f))/n;
                offset[i]=g.range(-.002f,.002f)+.008f*cosf(phase+.40f*i);
                auto flank=[&](int k) {
                    float depth=std::min(abs(i-k),4*n-abs(i-k));
                    return dent*saturate(1.17f-depth*.39f)+g.range(.024f,.067f);
                };
                topCut[i]=flank(scar);baseCut[i]=flank(hit);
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
                                          (1+.24f*sinf(14*x+phase-5.3f*y));
                    upper[i]=u[i/n]*x+u[(i/n+3)%4]*depth+Y*y;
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
            rough.push_back(w.s.addMesh("theatre.quarry",std::move(m)));
        }
    }
    void bond(View label,Rng& g,V3 a,V3 b,V3 out,float h,float light=.84f) {
        // A small irregular batter, but keep the top and bed horizontal.
        auto v=normalize(out);
        Affine placement{b-a,Y*h-v*g.range(.0f,.021f),out,(a+b)*.5f};
        Tint t=tint(V3(1,g.range(.93f,1.02f),g.range(.82f,1.02f))*light*g.range(.66f,1.08f));
        place(label,rough[g.index(rough.size())],placement,t);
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
            bond(label,g,p+base,r+base,u*d,h,light);
            q=next;
        }
    }
    void revetment() {
        Rng g(seed+451);
        for(int side:{-1,1}) {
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
                    if(cap) d+=.115f;
                    auto a=flank(q,-.015f),b=flank(r,-.015f);
                    auto c=flank(q,d*.71f),e=flank(r,d*.71f);
                    if(y+rise>=std::min({bed(a),bed(b),bed(c),bed(e)})-.55f) {
                        auto out=(c+e-a-b)*.69f;
                        bond(retaining,g,a+out*.5f+Y*y,b+out*.5f+Y*y,out,
                             rise,cap?1.02f:.84f);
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
                landing.quad(a,c,d,b,SAND,tone(0xb1a18c,g.range(.92f,1.025f)));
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
                Tint t=tone(0xdcd4c4,g.range(.67f,1.07f));
                for(int l=0;l<=5;++l) {
                    float angle=mix(a+.00022f,b-.00022f,l/5.f);
                    float lip=.012f+(l==0 || l==5?-.012f:0);
                    float fall=-.064f-.043f*std::abs(angle)/(PI*.5f);
                    auto p=[&](float offset,float y) {return arc(r+offset,angle,y);};
                    // Shallow slot under the crossing stones. Set the
                    // cover bearing well above the central invert.
                    float sill=covered?-.039f:lip+.009f;
                    std::array<V3,16> row={
                        p(.0f,-depth),p(.0f,-.019f),p(.025f,lip),p(.116f,lip),
                        p(.128f,sill),p(.212f,sill),p(.237f,sill-.011f),
                        p(.281f,fall+.018f),p(.362f,fall),p(.482f,fall+.015f),
                        p(.541f,sill-.011f),p(.556f,sill),p(.646f,sill),
                        p(.669f,lip),p(.723f,lip),p(.731f,-depth)};
                    if(l) for(int i=0;i<16;i++) {
                        int k=(i+1)%16;
                        trough.quad(last[i],row[i],row[k],last[k],LIMESTONE,
                                    tone(t,i>=6&&i<=9?.49f:1));
                    }
                    if(l==0 || l==5) {
                        for(int i=0;i<14;i++) {
                            V3 a=row[i],b=row[i+1],c=a,d=b;
                            c.y=d.y=-depth;
                            if(i==0) continue;
                            if(l==0) trough.quad(c,a,b,d,LIMESTONE,t);
                            else trough.quad(c,d,b,a,LIMESTONE,t);
                        }
                    }
                    last=row;
                }
                if(covered) {
                    geo::slab(trough,arc(r+.128f,a+.00034f,.012f),arc(r+.128f,b-.00034f,.012f),
                        arc(r+.647f,b-.00034f,.012f),arc(r+.647f,a+.00034f,.012f),
                        .051f,LIMESTONE,.009f,t);
                } else if(g.chance(.46f)) {
                    for(int k=0;k<15;k++) {
                        float z=g.range(a,b);
                        float y=-.06f-.043f*std::abs(z)/(PI*.5f);
                        chip(channel,g,arc(r+g.range(.311f,.444f),z,y),g.range(.011f,.043f));
                    }
                }
                geo::slab(trough,arc(13.002f,a+.00015f,.008f),arc(13.002f,b-.00015f,.008f),
                            arc(bottom+.06f,b-.00015f,.008f),arc(bottom+.06f,a+.00015f,.008f),
                            .214f,LIMESTONE,.014f,t);
                a=b;
            }
            start=end;
        }
        // Discharge the two ends into gravel-filled pockets. Bridge
        // most of each mouth with removable slabs. Silt can be lifted
        // from the opening left beside the channel.
        for(float side:{-1,1}) {
            for(float x:{12.33f,12.945f}) {
                geo::ashlar(trough,{side*x,-.079f,.431f},{.184f,.203f,.862f},
                            LIMESTONE,g.next(),.015f,0xb9a790);
                geo::ashlar(trough,{side*(x<12.6f?x+.112f:x-.112f),-.093f,.425f},
                            {.095f,.105f,.85f},LIMESTONE,g.next(),.009f,0xa49680);
            }
            geo::ashlar(trough,{side*12.64f,-.074f,.955f},{.806f,.201f,.177f},
                        LIMESTONE,g.next(),.013f,0xcebea6);
            for(int j=0;j<2;j++)
                geo::ashlar(trough,{side*12.636f,-.009f,.386f+.32f*j},{.454f,.069f,.302f},
                            LIMESTONE,g.next(),.009f,0xc4b59f);
            for(int i=0;i<62;i++) chip(channel,g,{side*g.range(12.47f,12.81f),-.11f,g.range(.04f,.82f)},
                                       g.range(.014f,.051f));
        }
        finish(channel,std::move(trough));
    }

    // The northern half dies exactly against the gutter. The southern
    // half runs into the wings. Lower the fringe of the earthen topping
    // to meet the bare cut. Work the heel scuffs into the relief itself.
    void floor() {
        Rng g(seed+4);
        struct Mark {V3 p,u;float length,width,drop;};
        std::vector<Mark> scuffs;
        for(int i=0;i<312;i++) {
            V3 pos;
            float yaw=g.range(-PI,PI);
            if(i<244) {
                float r=g.range(2.6f,9.7f);
                pos={r*sinf(yaw),0,-r*cosf(yaw)};
                yaw+=g.range(-.62f,.62f);
            } else {
                pos={g.range(-18,18),0,g.range(.37f,8.1f)};
            }
            scuffs.push_back({pos,{cosf(yaw),0,sinf(yaw)},g.range(.132f,.52f),
                              g.range(.046f,.114f),g.range(.007f,.024f)});
        }
        auto dress=[&](V3& p) {
            float x=p.x,z=p.z,r=length(p);
            float field=.5f*sinf(.81f*x+.24f*z+cosf(z))+.42f*cosf(z*.73f-.38f*x)
                       +.39f*sinf(x*3.31f-z*2.1f)*cosf(z*1.87f);
            float arc1=saturate(1-sq((r-5.42f-.57f*field)/1.17f));
            float arc2=saturate(1-sq((r-8.71f-.41f*field)/.83f));
            float rise=g.range(-.0075f,.0085f)+field*.011f-.006f*arc1+.005f*arc2;
            float stain=.72f+.06f*field+.09f*arc1-.051f*arc2;
            for(auto& m:scuffs) {
                V3 d=p-m.p;
                if(length2(d)>.56f) continue;
                float k=sq(dot(d,m.u)/m.length)+sq((d.x*m.u.z-d.z*m.u.x)/m.width);
                rise+=m.drop*(.35f*saturate(1.5f-std::abs(k-1.34f))-saturate(1.1f-k));
                stain-=.16f*saturate(1.1f-k);
            }
            float guard=1;
            for(auto q:rehearsal) guard=std::min(guard,saturate((length(p-q)-.62f)*2.8f));
            guard=std::min(guard,saturate(r));
            if(r<13.f && z<.4f) guard*=saturate(std::abs(z)*3.6f);
            if(z>7.19f && z<21.3f && std::abs(x)<16.35f) guard=0;
            float lip=saturate(1.3f*std::max(std::abs(x)-22.f,z-21.1f));
            float margin=z<.25f?saturate((r-10.69f)*.58f):lip;
            p.y=rise*guard-.136f*lip;
            if(std::abs(std::abs(x)-12.638f)<.295f && z<.889f && z>-.03f) p.y=-.139f;
            stain*=g.range(.947f,1.053f)*(1-.21f*margin);
            return tint(V3(1,.986f,.851f)*stain);
        };
        Mesh m;
        auto add=[&](V3 a,V3 b,V3 c,Tint t0,Tint t1,Tint t2) {
            V3 normal=normalize(cross(b-a,c-a));
            V3 n=normalize(normal+.86f*Y);
            m.smooth(a,b,c,n,n,n,SAND,tint((untint(t0)+untint(t1)+untint(t2))/3));
        };
        // Maintain a uniform grain all the way to the rehearsal marks.
        // Stitch concentric courses, adding samples as length increases.
        auto strip=[&](auto layout,int nz,int base,int increase) {
            struct Sample {V3 p;Tint t;};
            std::vector<Sample> prev;
            for(int j=0;j<=nz;j++) {
                int nx=base+increase*j;
                std::vector<Sample> row;
                for(int i=0;i<=nx;i++) {
                    bool border=i==0||j==0||i==nx||j==nz;
                    float u=(i+(border?0:g.range(-.19f,.19f)))/std::max(1,nx);
                    float v=(j+(border?0:g.range(-.19f,.19f)))/nz;
                    V3 p=layout(u,v);
                    Tint t=dress(p);
                    row.push_back({p,t});
                }
                if(j) {
                    int a=0,b=0;
                    while(a<nx-increase || b<nx) {
                        bool next=b==nx || (a<nx-increase && (a+.5f)*nx<(b+.5f)*(nx-increase));
                        auto l=prev[a],r=row[b];
                        auto v=next?prev[++a]:row[++b];
                        add(l.p,v.p,r.p,l.t,v.t,r.t);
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
        for(int j=0;j<3020;++j) {
            float a=g.range(-PI,PI),r=g.range(.6f,11.3f);
            bool edge=j<1880;
            V3 p=edge?arc(g.range(11.2f,12.279f),a*.5f):
                      V3{r*sinf(a),0,-r*cosf(a)};
            if(g.chance(.23f)) p={g.range(-21,21),0,g.range(1,8)};
            if(length(p)<7.5f && g.chance(.71f)) continue;
            float size=g.range(.012f,edge?.057f:.042f);
            if(edge && g.chance(.16f)) size*=1.7f;
            bool clear=true;
            for(auto q:rehearsal) if(length(q-p)<.65f) clear=false;
            p.y=contact(p);
            if(clear && p.y>-.05f) chip(surface,g,p-Y*.002f,size);
        }
        for(int i=0;i<int(std::size(rehearsal));i++) {
            if(std::abs(contact(rehearsal[i]))>.0005f)
                throw std::logic_error("theatre rehearsal bearing");
            V3 q=i==0?V3{-4,0,-1.53f}:i<7?rehearsal[0]:V3{4.23f,0,-3.75f};
            V3 d=q-rehearsal[i];
            anchor("chorus",rehearsal[i],atan2f(d.x,d.z)+g.range(-.13f,.13f));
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
                float wear=g.range(.002f,.005f);
                float edge=g.range(.0019f,.0048f);
                if(k%4 && t<.041f) wear+=.009f*saturate(1-std::abs(t-.018f)/.018f);
                float alpha=check+g.range(-.0009f,.0009f);
                float v=1-saturate(t/extent);
                float cut=.00048f+.0031f*v;
                float y=2*(t-.5f);
                end={V3{-c+wear,y,-d},V3{start,y,-d},V3{c-edge,y,-d},V3{c,y,-d+edge},
                     V3{c,y,d-wear},V3{c-wear,y,d},V3{alpha+cut,y,d},
                     V3{alpha,y,d-.023f*v},V3{alpha-cut,y,d},
                     V3{-c+edge,y,d},V3{-c,y,d-edge},V3{-c,y,-d+wear}};
                for(int i=0;i<12;i++) {
                    int j=(i+1)%12;
                    if(t==0) m.tri(Y*y,end[i],end[j],WOOD,0xc2ab92);
                    else m.quad(last[i],end[i],end[j],last[j],WOOD,
                                i==6||i==7?tone(WHITE,1-.68f*v):WHITE);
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
              tint(V3(1,g.range(.91f,1.025f),g.range(.84f,1.04f))*g.range(.67f,1)*shade));
    }
    void peg(View name,V3 p,V3 dir,float k=1) {
        V3 z=std::abs(dir.y)<.95f?Y:Z;
        V3 v=normalize(cross(dir,z));
        place(name,pin,Affine{v*k,dir*k,cross(v,dir)*k,p});
    }

    // Y=1 is the level of all deck boards. Sink the first course in
    // the apron, support the inner joists on intermediate sleeper walls.
    void platform() {
        Rng g(seed+500);
        Mesh wall;
        constexpr float foot=.712f,skin=.073f;
        constexpr float fore=10.06f,aft=20.36f;
        for(int j=0;j<4;j++) {
            float y=foot-(4-j)*.239f;
            for(int side:{-1,1}) {
                float extent=j%2?12.34f:11.87f;
                auto front=[&](float x,float d) {
                    return V3{x,0,side<0?10.704f-d:19.75f+d};
                };
                coursing(planks,g,front,-extent,extent,y,.239f,.468f,g.range(.49f,.89f),.92f);
                float trim=j%2?.46f:0;
                auto flank=[&](float z,float d){return V3{side*(11.871f+d),0,z};};
                coursing(planks,g,flank,10.24f+trim,20.2f-trim,y,.239f,.468f,.66f,.92f);
            }
            for(float z:{12.34f,14.88f,17.39f}) {
                auto under=[&](float x,float d){return V3{x,0,z+d};};
                coursing(planks,g,under,-11.88f,11.88f,y,.239f,.436f,.901f,.73f);
            }
        }
        geo::block(wall,{0,.219f,15.236f},{24.448f,.965f,9.73f},SOIL,.04f,0x765e47);
        finish(planks,std::move(wall));
        constexpr float beamPitch=.61f;
        for(int i=-20;i<=20;i++) {
            float x=i*beamPitch;
            timber(planks,g,{x,foot+.1075f,9.993f+g.range(-.032f,.035f)},
                   {x,foot+.1075f,aft+.041f},.142f,.215f);
        }
        // The front row of feet stands on packed doubled joists.
        for(float x:{-11.95f,-3.83f,3.83f,11.95f})
            timber(planks,g,{x,foot+.1075f,10.09f},{x,foot+.1075f,12.68f},.162f,.215f);
        for(int j=0;j<52;j++) {
            float z=mix(fore,aft,(j+.5f)/52),width=(aft-fore)/52-.003f;
            float a=-12.421f;
            int next=-20;
            while(next<20) {
                int end=std::min(20,next+6+int(g.index(6)));
                if(end>17) end=20;
                float b=end==20?12.42f:end*beamPitch;
                timber(planks,g,{a+.0015f,deck-.5f*skin,z},{b-.0015f,deck-.5f*skin,z},
                       width,skin,Y,j==1?.82f:1);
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
        constexpr float run=.353f,h=1.f/6,front=10.06f-5*run;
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
        timber(flight,g,{-1.596f,.764f,10.155f},{1.596f,.764f,10.155f},
               .20f,.21f);
        for(float x:{-1.45f,0.f,1.45f}) {
            timber(flight,g,{x,.693f,10.088f},{x,.693f,10.432f},.113f,.097f);
            peg(flight,{x,.709f,10.053f},-Z,1.55f);
        }
        for(int k=0;k<5;k++) {
            float y=h*(k+1),z=front+run*k;
            for(int i=0;i<2;i++) {
                float f=z+(i?.255f:.073f);
                timber(flight,g,{-1.63f,y-.041f,f},{1.63f,y-.041f,f},
                       .168f,.082f,Y,i?.88f:1.08f);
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
            float z=9.48f;
            constexpr int n=14;
            for(int j=0;j<n;j++) {
                float back=j==n-1?21.1f:mix(9.48f,21.1f,(j+1+g.range(-.29f,.29f))/n);
                int nx=j%2?3:4;
                float a=12.37f;
                for(int k=0;k<nx;k++) {
                    float b=k+1==nx?16.08f:mix(12.37f,16.08f,(k+1+g.range(-.25f,.25f))/nx);
                    geo::ashlar(pavement,{side*(a+b)*.5f,-.018f,(z+back)*.5f},
                                {b-a,.344f,back-z},LIMESTONE,g.next(),g.range(.011f,.023f),
                                tone(0xe9dacc,g.range(.61f,.98f)));
                    a=b;
                }
                z=back;
            }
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

    // Thin hand-laid ochre plaster over a framed wall. The lower lime
    // coat stops an uneven handspan above the splash course. Return the
    // plaster around the jambs. The inner and outer faces have separate
    // ripples and a worn edge over a full thickness of mud brick.
    void daub(Mesh& m,V3 a,V3 b,float h,Rng& g) {
        float d=length(b-a);
        V3 u=normalize(b-a),v=cross(u,Y);
        int n=std::max(3,int(ceilf(d/.089f)));
        geo::beam(m,a+Y*(.5f*h),b+Y*(.5f*h),skin-.029f,h,MUD_BRICK,.012f,0x967a5c);
        for(float sign:{-1,1}) {
            auto face=v*sign;
            std::array<V3,10> last{},s{};
            float patch=g.range(.18f,.78f);
            for(int j=0;j<=n;j++) {
                float t=j/float(n),loss=.048f*g.range(.4f,1.23f)*saturate(1-4*std::abs(t-patch));
                float trim=j==0||j==n?.009f:0;
                float low=h>.9f?g.range(.075f,.141f)+loss:.007f;
                V3 p=mix(a,b,sign<0?1-t:t);
                for(int i=0;i<10;i++) {
                    float y=i==0?.003f:i==1?low-.009f:i==2?low:i==3?low+.009f:
                            mix(low+.017f,h-.006f,(i-3)/6.f);
                    float gap=skin*.5f-trim+g.range(-.002f,.005f)+(i<3?-.011f:0);
                    if(i==0 || i==9) gap-=.013f;
                    s[i]=p+Y*y+face*gap;
                    if(j&&i) m.quad(last[i-1],s[i-1],s[i],last[i],PLASTER,
                                     tone(0xffe6be,(i<3?.52f:i==3?.78f:1.f)*g.range(.9f,1)));
                }
                last=s;
            }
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
        arch::Roof roof{2*postX+.20f,roofBack-roofFront,.313f,.50f,false,INHERIT};
        roof.seed=6602;
        kit.roof(translate(centre+V3{0,roofPlate,(roofFront+roofBack)*.5f}),tiling,roof);
    }

    void inspections() {
        view("benches-face",{0,17,31},{0,7,-21},49);
        view("benches-oblique",{-21,17,-31},{9,4,-12},50);
        view("benches-join",{-2,2,.5f},{6,2,-14},28);
        view("benches-detail",{9.94f,5.37f,-11.6f},{10.25f,3.95f,-16.88f},28);
        view("benches-rim",arc(39.16f,-.63f,15.14f),arc(37.1f,-.55f,13.06f),33);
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

        view("orchestra-face",{0,25,-24},{0,0,0},48);
        view("orchestra-oblique",{17,6,-9},{-3,0,0},43);
        view("orchestra-join",{8,1.34f,6},{14,.05f,4},38);
        view("orchestra-detail",{7.71f,.73f,-6.96f},{8.75f,0,-7.96f},42);
        view("drain-face",{3.4f,13,4},{0,.31f,-10},43);
        view("drain-oblique",{6,1.9f,-8.5f},{11.1f,0,-6.1f},32);
        inspect("drain-join",0,10,2.04f,12.62f,0,1.53f,37);
        view("drain-detail",{-.13f,1.07f,-10.83f},{.47f,.02f,-11.97f},38);
        view("drain-trap",{11.3f,1.17f,-.62f},{12.67f,0,.22f},41);
        view("parodoi-face",{-14.15f,2.40f,1.4f},{-13.89f,1.97f,12},37);
        view("parodoi-oblique",{23.7f,9,7},{12.71f,1.30f,15.77f},50);
        view("parodoi-join",{13.75f,2.1f,23.3f},{14.14f,1.57f,11},46);
        view("parodoi-detail",{-12.01f,1.57f,8.19f},{-15.26f,.16f,10.97f},41);

        view("platform-face",{0,3.67f,-8.3f},{0,1.26f,10.1f},40);
        view("platform-oblique",{-15.46f,4.44f,3},{-5.91f,1.3f,11.51f},35);
        view("platform-join",{-7.2f,.36f,8.51f},{-5.97f,.83f,10.44f},34);
        view("platform-detail",{2,1.97f,10.86f},{3.23f,1.f,11.48f},36);
        view("stair-face",{-1.2f,1.75f,4.2f},{0,.55f,9.02f},34);
        view("stair-oblique",{4.16f,1.97f,7.52f},{0,.65f,9.23f},34);
        view("stair-join",{-3.56f,.57f,8.98f},{-1.35f,.87f,9.88f},32);
        view("stair-detail",{2.36f,.41f,7.69f},{1.4f,.22f,8.51f},36);
        view("skene-face",{0,4,-13.3f},{0,2,15.38f},36);
        view("skene-oblique",{-23.9f,7.67f,32.34f},{-1,3,16.66f},42);
        view("skene-join",{-1.64f,2.25f,12.15f},{-3.52f,2.38f,14.83f},59);
        view("skene-detail",{5.44f,1.81f,12.59f},{5.19f,1.39f,13.93f},43);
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
        for(int frame:{720,792,863,864,936,1007})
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
        rocks();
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
