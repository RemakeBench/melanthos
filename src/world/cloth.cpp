#include "world.hpp"
#include "geom.hpp"
#include "cameras.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <optional>

namespace polis {
namespace {

using geo::Knot;
using geo::Rng;
constexpr V3 X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr V3 wind{-.47f,0,-.88f};
constexpr uint64_t seed=0x484953544f53ULL;
constexpr Tint hemp=0xe3cda7;
constexpr int samples=64;

// Work across the fixture, through the fabric, then DOWN the warp. The
// direction of a local Y is south on the stair and into the wall on towers.
struct Frame {
    Affine f;
    float L;
    explicit Frame(const Path& path) {
        V3 a=path.points[0], b=path.points[1];
        L=length(b-a);
        V3 x=normalize(b-a);
        f={x,cross(x,Y),-Y,a};
    }
    V3 w(V3 p) const {return point(f,p);}
    V3 breeze() const {return vector(inverse(f),wind);}
};

float smooth(float a,float b,float x) {
    float u=saturate((x-a)/(b-a));
    return u*u*(3-2*u);
}
Tint fade(Tint base,float t) {return tint(untint(base)*t);}
using Route=std::vector<V3>;

// Lay three yarns round a common centre. The bearing portion repeats
// after one full turn. The return, hitches and cut ends bend continuously.
void laid(Mesh& m,const Route& spine,float r,float pitch,Tint color) {
    std::array<std::vector<Knot>,3> strand;
    V3 u;
    float arc=0;
    for(size_t i=0;i<spine.size();++i) {
        V3 t=normalize(spine[std::min(i+1,spine.size()-1)]-spine[i-(i>0)]);
        if(i==0) u=fabsf(t.y)>.9f?Z:Y;
        u=normalize(u-t*dot(u,t));
        V3 v=cross(t,u);
        if(i) arc+=length(spine[i]-spine[i-1]);
        for(int j=0;j<3;++j) {
            float a=TAU*(arc/pitch+j/3.f);
            strand[j].push_back({spine[i]+.492f*r*(u*cosf(a)+v*sinf(a)),r*.517f});
        }
    }
    for(int j=0;j<3;++j) geo::tube(m,strand[j],ROPE,7,fade(color,.95f+.025f*j));
}

Route fair(const Route& p,float endSpacing) {
    Route q;
    for(size_t i=1;i<p.size();++i) {
        V3 a=p[i-1],b=p[i],c=(b-p[i-1-(i>1)])*.5f,d=(p[i+(i+1<p.size())]-a)*.5f;
        int n=std::max(3,int(ceilf(length(b-a)/endSpacing)));
        for(int j=0;j<n;j++) {
            float t=float(j)/n;
            q.push_back(mix(a,b,t*t*(3-2*t))+(c*(1-t)-d*t)*(t*(1-t)));
        }
    }
    q.push_back(p.back());
    return q;
}

// Facing into the span from the anchorage. The bight on a domestic
// line goes through the YZ eye across its 13 mm section. On the street
// it takes two turns round the post in the space between the two pins.
Mesh fastening(bool post,float r,float pitch) {
    Route path;
    if(post) {
        path={{.185f,0,0},{.106f,0,0},{.03f,0,0}};
        for(int turn=0;turn<2;turn++) {
            constexpr float halfX=.055f, halfY=.051f;
            for(int j=0;j<4;++j) {
                V3 corner{(j==0||j==3)?-halfX:halfX,j<2?halfY:-halfY,0};
                for(int l=0;l<=3;l++) {
                    float a=PI*.5f*(j+l/3.f);
                    path.push_back(corner+V3{-r*sinf(a),r*cosf(a)-halfY-r,
                        -.017f*(turn+.25f*j+.04f*l/3)});
                }
            }
        }
    } else {
        // The load bears on the inside of the near part of the ring.
        // Its centre is 31 mm up the span. Cross the plane of the eye
        // 11.5 mm behind this centre and return outside it.
        path={{.185f,0,0},{.141f,0,0},{.115f,0,0},{.091f,0,0},{.058f,-.0072f,0},
              {.041f,-.0115f,0},{.031f,-.0116f,0},{.0252f,-.01005f,0},
              {.02095f,-.0058f,0},{.01945f,0,0},{.02095f,.0058f,0},{.0252f,.01005f,0},
              {.031f,.0116f,0},{.043f,.0123f,0},{.068f,.012f,0},{.086f,.0102f,0},
              {.098f,.0102f,0},{.104f,.0098f,-.003f},{.108f,.006f,-.0086f}};
    }
    // Lead the tail round the loaded part. Two turns with a crossing
    // at the shoulder of the second and a tuck before the falling end.
    float start=post?.087f:.119f;
    path.push_back({start-r,0,-2.03f*r});
    for(int j=0;j<=28;++j) {
        float a=j*TAU/14.f;
        float b=start+r*(j*5.1f/28);
        path.push_back({b,2.05f*r*sinf(a),-2.05f*r*cosf(a)});
    }
    float h=start+5.1f*r;
    path.push_back({h,2.32f*r,-2.46f*r});
    path.push_back({h-1.9f*r,3.91f*r,-1.16f*r});
    path.push_back({h-3.5f*r,3.97f*r,.76f*r});
    path.push_back({h-4.5f*r,2.38f*r,2.47f*r});
    path.push_back({h-5.3f*r,1.85f*r,4.4f*r});
    path.push_back({h-4.2f*r,1.91f*r,9*r});
    path.push_back({h-3.1f*r,2.38f*r,14*r});
    path.push_back({h-2.8f*r,2.31f*r,18.5f*r});
    path.push_back({h-3.f*r,2.25f*r,21*r});
    Mesh m;
    laid(m,fair(path,r*.78f),r,pitch,hemp);
    // A separate fine seizing oval binds the throat of the eye. Frapping
    // turns between the legs pull this binding against the standing part.
    if(!post) {
        std::vector<Knot> seiz;
        for(int i=0;i<=128;i++) {
            float a=TAU*i/16.f;
            seiz.push_back({{.081f+.000119f*i,.0051f+.0108f*cosf(a),
                           .00574f*sinf(a)*(1+.21f*cosf(a)*cosf(a))},.00102f});
        }
        geo::tube(m,seiz,ROPE,7,0xc07e50);
        std::vector<Knot> frap;
        for(int i=0;i<=48;i++) {
            float a=TAU*i/24;
            frap.push_back({{.08865f+.00904f*cosf(a),.0041f+i*.000049f,.00723f*sinf(a)},.00116f});
        }
        geo::tube(m,frap,ROPE,7,0xd99966);
    }
    V3 end=path.back();
    std::vector<Knot> whip;
    for(int i=0;i<=56;++i) {
        float a=TAU*i/14;
        whip.push_back({end+V3{r*cosf(a),r*sinf(a),r*(-3.5f+i*.032f)},r*.24f});
    }
    geo::tube(m,whip,ROPE,6,0x936044);
    for(int j=0;j<8;j++) {
        V3 tail=r*V3{cosf(1.79f*j),sinf(1.79f*j),0};
        geo::tube(m,{{end+tail*.45f-Z*r,r*.24f},{end+tail*.69f,r*.21f},
                      {end+tail*1.11f+Z*r*(.63f+.41f*(j%4)),r*.048f}},ROPE,5);
    }
    return m;
}

struct Cord {
    float r,pitch;
    MeshId straight,tie;
    Cord(Scene& s,bool posts):r(posts?.0076f:.0051f), pitch(r*10.7f) {
        Mesh m;
        Route turns;
        // Allow a small lap between the turns. The end cap of a single
        // yarn is perpendicular to its own helix, not to the line axis.
        float lap=.12f*r;
        for(int j=0;j<=15;j++) turns.push_back(X*(pitch*j/15));
        turns.push_back(X*(pitch+lap));
        laid(m,turns,r,pitch,hemp);
        straight=s.addMesh("cloth.cord",std::move(m));
        tie=posts?NONE:s.addMesh("cloth.eyes",fastening(false,r,pitch));
    }
};

enum Kind {Tunic, Wrap, Rag, Band, Hanging};
const char* const tag[]={"cloth.chiton","cloth.mantle","cloth.rag","cloth.girdle","cloth.banner"};
struct Piece {
    Kind kind;
    float centre,width,drop,returnDrop;
    Tint color,edge;
    bool repair;
    float end(int s) const {return centre+s*.5f*width;}
};

// Accumulate the reactions from uniform wet weight over each occupied
// length. Add the line's own weight. Both ends land at the standing parts.
struct Line : Frame {
    bool street=false,side=false;
    float sag=0,offset=0,r=0;
    std::vector<Piece> load;
    explicit Line(const Path& p):Frame(p){}
    float bend(float x) const {
        float u=x/L, b=.23f*u*(1-u);
        for(const Piece& p:load) {
            float a=p.end(-1)/L,w=p.width/L;
            auto sq=[](float x) {return x>0?x*x:0;};
            b+=(p.drop+p.returnDrop)*(.92f*u*w*(1-a-w*.5f)-
                .46f*(sq(u-a)-sq(u-a-w)));
        }
        return b;
    }
    V3 at(float x) const {
        float d=bend(x)*sag;
        return {x,offset+breeze().y*d*.090f,d};
    }
};

void hang(Scene& s,const Line& line,const Cord& cord,Tint grade) {
    int n=int(roundf((line.L-.37f)/cord.pitch));
    for(int i=0;i<n;++i) {
        float a=mix(.185f,line.L-.185f,float(i)/n);
        float b=mix(.185f,line.L-.185f,float(i+1)/n);
        V3 v=line.at(b)-line.at(a),x=normalize(v);
        V3 z=normalize(cross(x,Y));
        Affine f{v/cord.pitch,cross(z,x),z,line.at(a)};
        s.place(cord.straight,line.f*f,INHERIT,grade);
    }
    for(int e:{0,1}) {
        V3 anchor=line.at(line.L*e),leg=line.at(e?line.L-.185f:.185f)-anchor;
        // Shear the lead to meet the catenary. Keep both returns on the
        // same side of the stair posts, even at the opposite end.
        // Keep all wraps level between the two pins. On a steep span
        // introduce the load angle outside the hitch, clear of the post.
        if(line.street) {
            Mesh end=fastening(true,cord.r,cord.pitch);
            V3 v=leg-X*(e?-.185f:.185f);
            auto turn=[&](V3 p) {
                float t=saturate((p.x-.058f)/.127f);
                return p+v*(t*t*(2-t));
            };
            for(Tri& t:end.tris) {
                V3 a=turn(t.a);
                t.e1=turn(t.a+t.e1)-a;t.e2=turn(t.a+t.e2)-a;t.a=a;
            }
            s.place(s.addMesh("cloth.posts",std::move(end)),line.f*Affine{e?-X:X,Y,Z,anchor},INHERIT,grade);
        } else s.place(cord.tie,line.f*Affine{leg/.185f,Y,Z,anchor},INHERIT,grade);
    }
}

// Intersect complete sewn surfaces with horizontal planes. A joint can
// pass through faces, edge rolls, stitches and the corner of a mend. The
// reverse has its own free edge. Cutting the completed article keeps all
// these components in exactly the same moving frame on both faces.
struct Stitch {
    V3 p,n;
};
struct Slice {
    Mesh m;
    float lo,hi;
};

using Slices=std::vector<Slice>;
void divide(const Mesh& article,Slices& out) {
    for(const Tri& t:article.tris) {
        V3 a=t.a,b=a+t.e1,c=a+t.e2;
        float lo=std::min({a.z,b.z,c.z}),hi=std::max({a.z,b.z,c.z});
        V3 n=normalize(cross(t.e1,t.e2));
        Stitch v[3]={{a,n},{b,n},{c,n}};
        bool shade=t.smooth!=NONE;
        if(shade) {
            Smooth q=article.normals[t.smooth];
            v[0].n=unpackNormal(q.a); v[1].n=unpackNormal(q.b); v[2].n=unpackNormal(q.c);
        }
        for(auto& strip:out) {
            // The exposure translates a band by its centre velocity.
            // Extend both skins by a fraction of a millimetre at the
            // shared edge to cover residual motion within the shutter.
            float lower=strip.lo-.00067f, upper=strip.hi+.00067f;
            if(hi<lower || lo>=upper) continue;
            Stitch u[8];
            int k=0;
            for(int i=0;i<3;++i) {
                Stitch l=v[i],r=v[(i+1)%3];
                if(l.p.z>=lower && l.p.z<=upper) u[k++]=l;
                if(r.p.z==l.p.z) continue;
                bool reverse=l.p.z>r.p.z;
                if(reverse) std::swap(l,r);
                auto split=[&](float height) {
                    if(height<=l.p.z || height>=r.p.z) return;
                    float f=(height-l.p.z)/(r.p.z-l.p.z);
                    Stitch j{mix(l.p,r.p,f),mix(l.n,r.n,f)};
                    j.p.z=height;
                    u[k++]=j;
                };
                if(reverse) {split(upper);split(lower);}
                else {split(lower);split(upper);}
            }
            for(int i=2;i<k;++i) {
                Stitch p=u[0],q=u[i-1],r=u[i];
                if(shade) strip.m.smooth(p.p,q.p,r.p,p.n,q.n,r.n,t.mat,t.tint);
                else strip.m.tri(p.p,q.p,r.p,t.mat,t.tint);
            }
        }
    }
}

// A gust travels from the tie to the unsupported hem. Integrate unit
// tangent vectors, one per span. Across each oblique cut the changing
// shear terms cancel. Linear interpolation of the affine maps therefore
// preserves the shared row exactly, even between two keys.
struct Sweep {
    V3 lo{1.e8f},hi{-1.e8f};
    void add(V3 p) {lo=minv(lo,p);hi=maxv(hi,p);}
};
struct Weather {
    float period,phase,power;
    V3 air;
};

Sweep fly(Scene& s,const Line& line,const Piece& cloth,const Weather& gust,Mesh& article) {
    Slices strips;
    bool tower=cloth.kind==Hanging;
    // Cut across the bias so an arriving wave reaches one selvedge
    // before the other. Work in this coordinate only during subdivision.
    float kappa=tower?0:clamp(gust.air.x*.36f,-.31f,.31f);
    if(line.street) kappa=(line.at(cloth.end(-1)).z-line.at(cloth.end(1)).z)/cloth.width+.136f;
    float still=-1;
    for(int i=0;i<=24;i++) {
        float x=cloth.centre+cloth.width*(i/24.f-.5f);
        still=std::max(still,line.at(x).z+kappa*(x-cloth.centre));
    }
    still=tower?.273f:still+(cloth.kind==Tunic?.048f:.026f);
    auto bias=[&](Mesh& m,float factor) {
        for(auto& t:m.tris) {
            t.a.z+=factor*(t.a.x-cloth.centre);
            t.e1.z+=factor*t.e1.x;
            t.e2.z+=factor*t.e2.x;
        }
    };
    bias(article,kappa);
    float bottom=-1;
    for(auto& t:article.tris)
        bottom=std::max({bottom,t.a.z,t.a.z+t.e1.z,t.a.z+t.e2.z});
    int count=std::max(11,int((bottom-still)/(tower?.051f:.033f)));
    float rise=(bottom-still)/count;
    strips.push_back({{},-1.f,still});
    for(int j=0;j<count;++j)
        strips.push_back({{},still+j*rise,j+1==count?bottom+.001f:still+(j+1)*rise});
    divide(article,strips);
    Sweep bounds;
    std::array<V3,samples> pos{};
    pos.fill(Z*still);
    for(int j=0;j<=count;++j) {
        Slice& strip=strips[j];
        bias(strip.m,-kappa);
        // The renderer samples velocity at the local origin. Put it
        // in the middle of this oblique band, rounded to a double pick
        // of the flax so that the raised yarns still line up.
        float mid=j?(.5f*(strip.lo+strip.hi)+kappa*cloth.centre):still;
        mid=.0049f*roundf(mid/.0049f);
        for(Tri& t:strip.m.tris) t.a-=Z*mid;
        if(strip.m.tris.empty()) throw std::runtime_error("unoccupied cloth row");
        auto id=s.place(s.addMesh(tag[cloth.kind],std::move(strip.m)),line.f*translate(Z*mid));
        const auto& root=s.blas[s.placementInstance(id).root];
        if(!j) {
            bounds.add(root.lo+Z*mid);bounds.add(root.hi+Z*mid);
            continue;
        }
        std::array<Affine,samples> cycle;
        float d=(j-.5f)/count;
        float drag=gust.power*(.34f+.66f*smooth(0,.79f,d));
        for(int k=0;k<samples;k++) {
            float t=TAU*k/samples;
            float wave=t-1.84f*d;
            float force=1+.57f*sinf(wave+.32f)+.34f*sinf(2*wave+.73f)
                         +.26f*sinf(3*t-8.52f*d+.66f)+.13f*sinf(5*t-11.67f*d);
            float flutter=.21f*d*sinf(4*t-9.8f*d+gust.phase);
            float billow=(tower?0.f:.181f)*smooth(0,.22f,d)*
                (sinf(2*t-8.78f*d+.32f)+.429f*sinf(3*t-12.18f*d+gust.phase)
                  +.17f*sinf(5*t-15.71f*d));
            float trail=line.street?.118f:.27f;
            V3 slope=normalize(Z+X*(drag*gust.air.x*(trail*force+.16f*flutter))
                              +Y*(drag*gust.air.y*(force+flutter)+billow));
            float step=strip.hi-strip.lo;
            V3 skew=(slope-Z)*kappa;
            cycle[k]={X+skew,Y,slope,pos[k]+slope*(mid-strip.lo)-Z*mid-skew*cloth.centre};
            pos[k]+=slope*step;
            for(float z:{root.lo.z,root.hi.z}) for(float x:{root.lo.x,root.hi.x}) {
                V3 d=Z*mid+cycle[k].p+z*(slope-Z)+x*skew;
                bounds.add(root.lo+d);bounds.add(root.hi+d);
            }
        }
        s.animate(id,cycle,1/gust.period,gust.phase);
    }
    return bounds;
}

// A standing double row, often darker than the ground, is woven in
// immediately inside the turned hem. The seam roll and the mend sit proud.
struct Drapery {
    const Line& line;
    const Piece& p;
    float phase,shear,amp,thick,neckDepth,cut,flute,sweep,pucker;
    bool tunic,banner,sash;
    int nx,ny;
    Drapery(const Line& line,const Piece& p,Rng& g):
        line(line),p(p),phase(g.range(0,TAU)),shear(g.range(-.046f,.046f)*(line.street?.14f:1)),
        amp(g.range(.87f,1.2f)),thick(p.kind==Wrap?.00225f:p.kind==Hanging?.0034f:.00135f),
        neckDepth(g.range(.093f,.182f)),cut(g.range(.09f,.29f)),
        flute(g.range(3.5f,5.9f)),sweep(g.range(-1,1)),pucker(g.range(.48f,.79f)),
        tunic(p.kind==Tunic),banner(p.kind==Hanging),sash(p.kind==Band),
        nx(banner?72:sash?16:p.kind==Rag?24:tunic?48:40),
        ny(banner?36:sash?30:tunic?21:16) {}

    // Tunic shoulders lie across the line at two separate places.
    // The two scooped edges in between them clear the cord. Arm openings
    // close below the shoulder and the two sides share overcast seams.
    float shoulder(float u) const {
        float d=fabsf(u-.5f);
        if(d>.33334f) return smooth(.33334f,.5f,d)*(.122f+(u-.5f)*.103f*sweep);
        if(d<.24999f) return (1-16*d*d)*(neckDepth+.124f*sweep*(u-.5f));
        return 0;
    }
    float support(float u) const {return u<.5f?(tunic?5.f/24:.05f):(tunic?19.f/24:.95f);}
    float easeIn(float u) const {
        float away=u-support(u);
        return pucker*away*expf(-away*away*119);
    }
    float x(float u) const {
        float q=u-.5f;
        if(tunic||p.kind==Wrap) q=(q-easeIn(u))*(1-cut);
        return p.centre+p.width*q;
    }
    V3 top(float u) const {
        V3 q=line.at(x(u));
        if(tunic) q.z+=shoulder(u);
        if(banner) {
            float scallop=sinf(PI*(u*6-.5f));
            q.z=.118f+.036f*scallop*scallop;
            q.y=-.036f+.016f*scallop*scallop;
        }
        return q;
    }
    float radius() const {return line.r+thick*.47f;}
    // A worn sash narrows at the old waist crease. Turn both halves in
    // the same direction while they overlap. The longer free end twists
    // back and folds into a bundle where the terminal binding takes it.
    V3 belt(float u,float f,int face) const {
        V3 q=top(u);
        float mode=sweep<0?-1.f:1.f;
        float theta=mode*(1.63f*smooth(.09f,.66f,f)-2.31f*smooth(.68f,1.09f,f)
                      +.21f*sinf(f*9.2f+phase)*smooth(0,.25f,f));
        float end=u-.5f;
        float gather=face<0?smooth(.79f,.94f,f):0;
        float crease=smooth(.01f,.47f,f);
        float curl=crease*(.019f*expf(-end*end*94)-.011f*cosf(9*end));
        float x=end*p.width*mix(1-.244f*crease,.298f,gather);
        float y=face*(radius()+.018f*smooth(.04f,.32f,f))+curl*(1-gather)
                 +.0049f*sinf(21*u)*gather;
        q.x+=x*cosf(theta)-y*sinf(theta)-end*p.width
               +f*(.054f*sinf(6.9f*f+phase)+shear);
        q.y+=y*cosf(theta)+x*sinf(theta)+f*.02f*cosf(6.73f*f+phase);
        q.z+=f*p.drop+sinf(4.01f*u+phase)*.017f*f+.017f*f*end;
        return q;
    }
    V3 place(float u,float v,int face) const {
        V3 t=top(u);
        float edge=fabsf(2*u-1), end=u-.5f;
        float drop=face<0?p.drop:p.returnDrop;
        float span=p.width;
        float f=v*drop/p.drop;
        if(sash) return belt(u,f,face);
        float s=smooth(0,.41f,f);
        float base=TAU*u*std::max(1.48f,span*(banner?4.24f:flute))+phase;
        float fn=base+.84f*sinf(4.38f*f+u*3.28f)-.43f*sinf(4.8f*u+phase);
        float folds=.68f*sinf(fn)+(.35f-.12f*smooth(.74f,.96f,f))*sinf(1.94f*fn+1.47f*f)
                   +.25f*sinf(9.1f*u-2.46f*f+phase);
        float width=std::min(.068f,.133f*span);
        if(banner) width=.12f;
        float belly=amp*width*(.54f+.46f*s)*smooth(0,.137f,f)*folds;
        float free=smooth(.012f,.62f,f);
        float draw=0;
        if(tunic || p.kind==Wrap) {
            float shoulder=support(u),rel=u-shoulder;
            float spread=.071f+.296f*f;
            float ridge=expf(-.62f*rel*rel/(spread*spread));
            float angle=5.27f*rel/spread+1.94f*sweep*f+phase;
            float strain=smooth(.004f,.077f,f)*ridge*(1-.69f*free);
            draw=strain*(.032f*sinf(angle)+.012f*sinf(1.99f*angle-.73f));
            belly=belly*(1-.73f*strain)+draw;
            // Release the material pinched into the fastening down
            // each gore. Carry catenary tilt into the loose bottom.
            float pinned=t.x;
            t.x=mix(pinned,p.centre+span*end,free);
            t.z+=f*(line.at(t.x).z-line.at(pinned).z);
            float arch=(1-4*end*end)*smooth(.048f,.49f,f);
            t.z+=arch*(.037f+.053f*cut)*sinf(phase+.81f*f);
            t.z+=.014f*strain*cosf(angle);
        }
        if(tunic) {
            float neck=smooth(.245f,.09f,fabsf(end));
            float arm=smooth(.66f,1,edge);
            float stitch=smooth(.219f,.32f,v)*smooth(.79f,1,edge);
            float open=radius()+.028f*neck+.018f*arm;
            float girth=.046f+.016f*sinf(fn+.9f)+.015f*sinf(13*f-7*u+phase+.64f*face);
            float gap=mix(open,girth,smooth(.012f,.29f,v));
            t.y+=face*mix(gap,.00129f,stitch);
            t.x+=span*end*(.057f*free-.078f)*smooth(.38f,.64f,f)*sinf(4*f+phase);
            t.z-=v*shoulder(u);
        } else if(!banner) {
            float flare=radius()+(.017f+.007f*cosf(fn+.61f))*smooth(0,.44f,f);
            t.y+=face*flare;
            t.x-=end*span*(.064f*s-.037f*f);
            t.y+=face*.008f*sinf(8.3f*f+u*14.2f+phase+face)*s;
        } else {
            t.x-=end*span*(.052f*s-.028f*v);
            t.z+=v*(.118f-top(u).z);
        }
        float bite=smooth(.06f,1,f);
        float tip=(.024f+.045f*span)*bite;
        if(banner) tip*=1.9f;
        float slope=phase<PI?-.48f:.54f;
        t.x+=shear*f*f+.017f*f*sinf(phase+f*5.12f)+.014f*end*edge*sinf(f*9+phase)*s;
        t.y+=belly+.008f*s*sinf(f*13+6*u+phase);
        t.z+=v*drop+tip*(.74f*sinf(5.4f*u+phase)+.24f*cosf(fn)+slope*end)
             +.008f*f*f*sinf(21*u+phase);
        if(!banner) t.z+=end*bite*.184f*sinf(phase)+.014f*f*f*sinf(9*u+1.4f);
        return t;
    }
    int rows() const {return ny+5;}
    float v(int j) const {
        if(j<=ny) return .889f*j/ny;
        constexpr float hem[]={.909f,.932f,.954f,.97f,1};
        return hem[j-ny-1];
    }
    V3 at(int i,int j,int face) const {return place(float(i)/nx,v(j),face);}
    Tint dye(int i,int j) const {
        int col=std::min(i,nx-1-i);
        if(banner) {
            if(col==2 || col==5 || j==1 || j==ny || j==ny+3) return p.edge;
            if(col==3 || col==4 || j==ny+1 || j==ny+2) return 0x201e24;
            if(j>=ny-5 && j<ny && col>=6) {
                // Each turn of the key occupies six warp groups, with
                // one unbleached pick between the returning bars.
                constexpr const char* key[]={"#####.","#...#.","#.#.#.","#.###.","#....."};
                if(key[j-ny+5][i%6]=='#') return p.edge;
            }
        } else if(p.kind==Tunic) {
            if(j==ny+1 || j==ny+3) return j==ny+1?p.edge:fade(p.edge,.8f);
        } else if(p.kind==Wrap) {
            if(col==0 || j==ny || j==ny+2) return p.edge;
        } else if(p.kind==Band) {
            if(col==1||j==ny+3) return p.edge;
        } else if(j==ny+3) return p.edge;
        return p.color;
    }
    void tuck(Mesh& m,int face) const {
        // Lay a small skewed patch over the existing folds. Follow the
        // underlying mesh on shared vertices to keep it sewn to the body.
        int a=nx/3,b=a+(banner?6:nx/6),c=banner?22:ny*2/3,d=c+(banner?3:ny/5);
        auto vertex=[&](int i,int j) {return at(i,j,face)+Y*(face*thick*.91f);};
        std::vector<V3> grid;
        for(int j=c;j<=d;++j) for(int i=a;i<=b;++i) grid.push_back(vertex(i,j));
        geo::sheet(m,b-a+1,d-c+1,grid,thick*.84f,FABRIC,
                   tint(untint(p.color)*V3{.82f,.72f,.63f}));
        auto sew=[&](V3 l,V3 r,V3 inward) {
            float span=length(r-l);
            int n=std::max(2,int(span/.012f));
            for(int k=0;k<n;++k) {
                float u=(k+.5f)/n;
                V3 q=mix(l,r,u),a=normalize(r-l)*.0022f;
                V3 path=normalize(inward)*.0045f+a;
                V3 high=Y*(face*.0019f);
                geo::tube(m,{{q-path-high,.00087f},{q-a+high,.00103f},
                    {q+path+high,.00102f},{q+path-high,.00083f}},FABRIC,5,fade(p.edge,.84f));
            }
        };
        for(int j=c;j<d;++j) {
            sew(vertex(a,j),vertex(a,j+1),vertex(a+1,j)-vertex(a,j));
            sew(vertex(b,j),vertex(b,j+1),vertex(b-1,j)-vertex(b,j));
        }
        for(int i=a;i<b;++i) {
            sew(vertex(i,c),vertex(i+1,c),vertex(i,c+1)-vertex(i,c));
            sew(vertex(i,d),vertex(i+1,d),vertex(i,d-1)-vertex(i,d));
        }
    }

    void leaf(Mesh& m,int face) const {
        struct Sample {V3 l,r,n;};
        std::vector<Knot> roll;
        std::vector<Sample> prev,next;
        // Resolve the turns of the bias edge twice as finely as the
        // hanging field. Split the last coarse row into a triangle fan
        // so that a grazing view never sees a gap behind the binding.
        for(int j=0;j<=rows();++j) {
            int finer=!banner && j>=ny?(p.kind==Wrap?3:2):1;
            int count=nx*finer;
            next.clear();
            for(int i=0;i<=count;++i) {
                float u=float(i)/count;
                V3 a=place(u,v(j),face);
                V3 x=place(float(i+(i<count))/count,v(j),face)-place(float(i-(i>0))/count,v(j),face);
                V3 z=place(u,v(j+(j<rows())),face)-place(u,v(j-(j>0)),face);
                V3 n=normalize(cross(x,z));
                float half=thick*(j==rows()||i==0||i==count?.87f:.5f);
                next.push_back({a+n*half,a-n*half,n});
                if(j==rows()) roll.push_back({a,thick*1.37f});
            }
            if(j) {
                int step=prev.size()==next.size()?1:finer;
                for(int i=0;i<count;i+=step) {
                    auto& a=prev[i/step];auto& b=prev[i/step+1];
                    auto& c=next[i+step];auto& d=next[i];
                    Tint color=dye(i/finer,j-1);
                    auto sew=[&](const Sample& l,const Sample& t,const Sample& r) {
                        m.smooth(l.l,t.l,r.l,l.n,t.n,r.n,FABRIC,color);
                        m.smooth(l.r,r.r,t.r,-l.n,-r.n,-t.n,FABRIC,color);
                    };
                    if(step==3) {
                        auto& g=next[i+1];auto& h=next[i+2];
                        sew(a,b,h);sew(b,c,h);sew(a,h,g);sew(a,g,d);
                    } else if(step==2) {
                        auto& mid=next[i+1];
                        sew(a,b,mid);sew(b,c,mid);sew(a,mid,d);
                    } else {sew(a,b,c);sew(a,c,d);}
                    if(i==0) m.quad(a.l,d.l,d.r,a.r,FABRIC,color);
                    if(i+step==count) m.quad(c.l,b.l,b.r,c.r,FABRIC,color);
                    if(j==1) m.quad(b.l,a.l,a.r,b.r,FABRIC,color);
                    if(j==rows()) m.quad(d.l,c.l,c.r,d.r,FABRIC,color);
                }
            }
            prev.swap(next);
        }
        geo::tube(m,roll,FABRIC,6,fade(p.color,.92f));
        if(sash || tunic || p.kind==Wrap) for(int i:{0,nx}) {
            std::vector<Knot> selvedge;
            int stop=tunic?int(.38f*ny):rows();
            for(int j=0;j<=stop;++j)
                selvedge.push_back({at(i,j,face),thick*(sash?1.53f:1.12f)});
            geo::tube(m,selvedge,FABRIC,7,fade(p.color,.88f));
        }
        if(face<0 && p.repair) tuck(m,face);
    }
    void binding(Mesh& m) const {
        // Several continuous turns over two folded selvages. The warp
        // gathers below in a row of alternating knotted finger braids.
        std::vector<Knot> binding;
        for(int k=0;k<5;k++) for(int j=0;j<=nx*2+1;j++) {
            float t=(k+j/float(2*nx+2))/5;
            int side=j>nx?-1:1;
            float x=(side<0?(nx*2+1-j):j)/float(nx);
            float v=.929f+.022f*t;
            auto q=place(x,v,-1);
            auto n=normalize(cross(place(x+.001f,v,-1)-place(x-.001f,v,-1),
                                   place(x,v+.001f,-1)-place(x,v-.001f,-1)));
            binding.push_back({q+n*(.00225f*side),.00182f});
        }
        geo::tube(m,binding,ROPE,7,0xcf9147);
        for(int i=0;i<8;i++) {
            auto a=at(2*i,rows(),-1),b=at(2*i+2,rows(),-1);
            V3 p1=mix(a,b,.5f)+Z*.008f;
            geo::tube(m,{{a,.0019f},{p1,.0028f},{b,.0018f}},FABRIC,6,p.edge);
            V3 end=p1+V3{.009f*cosf(i+phase),.009f*sinf(i*1.44f),.057f+.019f*cosf(i*2.6f)};
            for(int h=0;h<2;h++) {
                std::vector<Knot> braid;
                for(int j=0;j<=17;++j) {
                    float t=j/17.f;
                    float a=TAU*(1.53f*t+h*.5f);
                    V3 off={.00135f*sinf(a),.00135f*cosf(a),0};
                    braid.push_back({mix(p1,end,t)+off,j==17?.00034f:j==2?.00208f:.00127f});
                }
                geo::tube(m,braid,FABRIC,5,i%3?p.color:p.edge);
            }
        }
    }
    void over(Mesh& m) const {
        // The same cloth continues up, over the rope and back down.
        // Use two short bridges on the shoulders, one full turn elsewhere.
        auto bridge=[&](int first,int last) {
            std::vector<V3> arch;
            for(int j=0;j<=6;++j) for(int i=first;i<=last;++i) {
                float a=PI*j/6.f;
                V3 l=at(i,0,-1),r=at(i,0,1);
                V3 c=(l+r)*.5f;
                arch.push_back(c+(l-r)*(.5f*cosf(a))-Z*(radius()*sinf(a)));
            }
            geo::sheet(m,last-first+1,7,arch,thick,FABRIC,p.color);
        };
        if(tunic) {
            bridge(nx/6,nx/4);bridge(3*nx/4,nx*5/6);
            for(int edge:{0,nx}) {
                std::vector<Knot> seam;
                for(int j=ny/3+1;j<=rows();j++) {
                    V3 l=at(edge,j,-1),r=at(edge,j,1);
                    seam.push_back({(l+r)*.5f,.0036f});
                }
                geo::tube(m,seam,FABRIC,8,fade(p.color,.85f));
            }
        } else bridge(0,nx);
        if(sash) binding(m);
        // Fine spun ties hold heavier corners and the gathered shoulders
        // against the line. The short knotted ends face the outer court.
        if(tunic || p.kind==Wrap) for(float u:{support(0),support(1)}) {
            V3 origin=top(u);
            float r=line.r+thick+.00155f;
            float slope=(line.at(origin.x+.01f)-line.at(origin.x-.01f)).z*50.f;
            float s=u<.5f?-1:1;
            std::vector<Knot> tie;
            for(int j=0;j<=48;++j) {
                float a=TAU*j/16;
                float z=-r*cosf(a);
                float y=r*sinf(a);
                float dx=.00028f*j-.00672f;
                tie.push_back({origin+V3{dx,y,z+dx*slope},.00221f});
            }
            V3 root=origin+V3{.00672f,-r,.00672f*slope};
            tie.push_back({root+V3{.001f,.003f,-.007f},.00228f});
            tie.push_back({root,.0023f});
            tie.push_back({root+V3{-.009f,-.003f,.001f},.0023f});
            tie.push_back({root+V3{-.009f,-.006f,-.007f},.0025f});
            tie.push_back({root+V3{-.002f,-.006f,-.007f},.0024f});
            tie.push_back({root+V3{-.004f,-.007f,.003f},.0023f});
            tie.push_back({root+V3{.004f*s,-.014f,.013f},.0019f});
            tie.push_back({root+V3{.009f*s,-.021f,.043f},.0012f});
            geo::tube(m,tie,ROPE,8,0xcda972);
            geo::tube(m,{{origin+V3{-.0067f,0,-r-.0067f*slope},.0022f},
                        {root+V3{-.013f,.002f,-.009f},.0022f},
                        {root+V3{-.011f,-.006f,.001f},.002f},
                        {root+V3{-.008f,-.009f,.003f},.0022f},
                        {root+V3{-.002f,-.009f,-.006f},.0023f},
                        {root+V3{.004f,-.012f,-.004f},.0021f},
                        {root+V3{-.013f,-.018f,.023f},.0014f}},ROPE,8,0xae7b46);
        }
    }
};

Mesh staff(float L) {
    Mesh m;
    // Seat a 90 mm pole at the bottom of the two 98 mm sockets. A
    // shouldered ferrule and transverse pin outside each eye stop travel.
    geo::lathe(m,{},{{-.161f,.031f},{-.156f,.039f},{-.132f,.043f},
        {-.071f,.042f},{-.061f,.045f},{.068f,.045f},{.089f,.043f},
        {.116f,.045f},{L-.116f,.045f},{L-.089f,.043f},{L-.068f,.045f},
        {L+.061f,.045f},{L+.071f,.042f},{L+.132f,.043f},{L+.156f,.039f},
        {L+.161f,.031f}},WOOD,28,0xd5b896);
    for(float side:{-1,1}) {
        Affine pose=side<0?rotX(PI):translate(Y*L);
        Mesh end;
        // Turn the inside return down onto the wood at the journal.
        // A turned lip on the far side bears against the transverse pin.
        geo::lathe(end,{},{{.016f,.045f},{.017f,.057f},{.019f,.061f},
            {.026f,.062f},{.030f,.058f},{.034f,.054f},{.051f,.050f},
            {.058f,.053f},{.062f,.051f},{.062f,.045f},{.016f,.045f}},BRONZE,40);
        geo::lathe(end,{},{{.103f,.042f},{.105f,.053f},{.112f,.055f},
            {.117f,.049f},{.142f,.049f},{.153f,.054f},{.161f,.053f},
            {.167f,.046f},{.173f,.024f},{.174f,.01f}},BRONZE,28,0xc39862);
        geo::post(end,{-.061f,.072f,0},{.084f,.072f,0},.0124f,.0083f,BRONZE,18);
        geo::ellipsoid(end,{-.058f,.072f,0},{.012f,.016f,.018f},BRONZE,16,9);
        geo::post(end,{.065f,.072f,-.024f},{.065f,.072f,.026f},.0049f,.0036f,DARK_WOOD,12);
        // Linen keeper passed under both arms of the small cotter then
        // seized at the neck of the pole. It prevents the cotter backing out.
        std::vector<Knot> yarn;
        for(int i=0;i<=122;++i) {
            float u=TAU*i/36.f-2.42f;
            yarn.push_back({{.0448f*cosf(u),.0975f-.000116f*i,.0448f*sinf(u)},.00212f});
        }
        for(V3 q:Route{{.052f,.082f,.009f},{.063f,.08f,.014f},{.070f,.075f,.016f},
             {.070f,.069f,.016f},{.063f,.066f,.015f},{.057f,.072f,.015f},
             {.05f,.082f,.011f},{.046f,.088f,.002f},{.049f,.082f,-.008f},
             {.054f,.077f,-.014f},{.062f,.068f,-.016f},{.068f,.066f,-.016f},
             {.071f,.070f,-.016f},{.068f,.078f,-.016f},{.057f,.078f,-.015f},
             {.049f,.082f,-.011f},{.045f,.09f,-.012f},{.049f,.093f,-.007f},
             {.052f,.082f,-.007f},{.045f,.083f,-.004f},{.047f,.086f,-.011f},
             {.035f,.094f,-.038f}})
            yarn.push_back({q,.0021f});
        geo::tube(end,yarn,ROPE,8,side>0?0xcd9761:0xcc9158);
        geo::append(m,end,pose);
    }
    return m;
}

void suspend(Mesh& m,const Drapery& d) {
    for(int k=0;k<6;++k) {
        int i=6+12*k;
        auto tie=[&](int j,float v,int sign) {
            return d.place(float(i+j)/72,v,-1)+Y*(sign*.0023f);
        };
        std::vector<V3> g;
        for(float v:{.071f,.050f,.025f,0.f}) for(int j=-1;j<=1;j++)
            g.push_back(tie(j,v,-1));
        for(int step=0;step<=12;step++) for(int j=-1;j<=1;++j) {
            float a=PI*step/12.f;
            g.push_back({d.x(float(i+j)/72),-.0453f*cosf(a),.004f-.0453f*sinf(a)});
        }
        for(int j=-1;j<=1;j++) g.push_back({d.x(float(i+j)/72),.028f,.054f});
        for(float v:{0.f,.025f,.05f,.083f}) for(int j=-1;j<=1;j++)
            g.push_back(tie(j,v,1));
        geo::sheet(m,3,int(g.size()/3),g,.0038f,FABRIC,d.p.edge);
        // A backstitch passes through the two legs of each folded tab.
        for(int s:{-1,1}) for(int b=0;b<6;b++) {
            V3 a=tie(s,.012f+b*.01f,-1)-X*(s*.006f);
            V3 c=tie(s,.0165f+b*.01f,-1)-X*(s*.006f);
            geo::tube(m,{{a+Y*.009f,.0012f},{a-Y*.0044f,.0014f},
                         {c-Y*.0044f,.0014f},{c+Y*.009f,.0012f}},FABRIC,6,0x35120e);
        }
        for(int b=0;b<6;b++) {
            V3 a=mix(tie(-1,.054f,-1),tie(1,.054f,-1),(b+.2f)/6);
            V3 c=a+X*.004f;
            geo::tube(m,{{a+Y*.009f,.0012f},{a-Y*.0044f,.0013f},
                         {c-Y*.0044f,.0013f},{c+Y*.009f,.0012f}},FABRIC,6,0x35120e);
        }
    }
}

void fringe(Mesh& m,const Drapery& d,Rng& g) {
    for(int j=0;j<72;++j) {
        if(g.chance(.09f)) continue;
        V3 a=d.at(j,d.rows(),-1), b=d.at(j+1,d.rows(),-1);
        V3 q=mix(a,b,.5f)+Z*.013f;
        Tint c=j%6<3?d.p.edge:d.p.color;
        geo::tube(m,{{a,.0024f},{q,.0035f},{b,.0024f}},FABRIC,6,c);
        V3 yarn=q+Z*g.range(.034f,.073f)+V3{g.range(-.015f,.015f),g.range(-.022f,.009f),0};
        geo::tube(m,{{q,.0041f},{q+Z*.005f,.005f},{mix(q,yarn,.43f),.0035f},
                    {yarn,.0016f}},FABRIC,6,c);
        geo::tube(m,{{q,.003f},{mix(q,yarn,.54f)+Y*.0021f,.0024f},
                    {yarn+V3{.004f,.005f,-.008f},.0007f}},FABRIC,5,c);
    }
}

void look(World& w,const Frame& f,std::string name,V3 eye,V3 aim,float vfov,int light=1) {
    w.view("cloth-"+name,f.w(eye),f.w(aim),vfov,light);
}

void tower(World& w,const Path& path,int id,bool survey) {
    Line line(path);
    Rng g(seed+4117*id);
    auto rod=w.s.addMesh("cloth.staff",staff(line.L));
    w.s.place(rod,line.f*Affine{Z,X,Y,Z*.004f});
    Piece p{Hanging,.5f*line.L,line.L-.204f,path.width-.18f,0,
            id==2?0x233951u:id==1?0x761918u:0x6f180fu,0xe99848,id==0};
    Drapery d(line,p,g);
    Mesh banner;
    d.leaf(banner,-1);suspend(banner,d);fringe(banner,d,g);
    Weather breeze{2.40f+id*.29f,1.31f+id*2.12f,.415f,line.breeze()};
    auto bounds=fly(w.s,line,p,breeze,banner);
    if(survey)
        std::printf("tower %d wind %.3f %.3f period %.3f toward wall %.3f outward %.3f drop %.3f\n",
                    id,breeze.air.x,breeze.air.y,breeze.period,bounds.hi.y,-bounds.lo.y,bounds.hi.z);
    std::string station=std::string("tower")+std::to_string(id+1);
    look(w,line,station,{.09f,-7.3f,-.76f},{.76f,0,.93f},49,7);
    if(id==0) {
        look(w,line,"staff-face",{.85f,-2.42f,-.37f},{.76f,0,.23f},32,7);
        look(w,line,"staff-oblique",{-.28f,-1.41f,-1.39f},{.59f,.21f,.19f},39,7);
        look(w,line,"staff-join",{-.46f,-.33f,-.49f},{0,.024f,.015f},34,7);
        look(w,line,"staff-detail",{1.21f,-.42f,-.24f},{1.535f,0,0},28,7);
        look(w,line,"staff-lock",{1.661f,-.171f,.192f},{1.598f,-.002f,.054f},25,7);
        look(w,line,"staff-stop",{-.147f,-.193f,-.193f},{-.06f,.003f,-.034f},33,7);
    } else if(id==1) {
        look(w,line,"banner-face",{.75f,-4.76f,.71f},{.76f,0,.9f},32,7);
        look(w,line,"banner-oblique",{3.93f,-2.f,1.62f},{.76f,-.15f,.91f},41,7);
        look(w,line,"banner-join",{.21f,-.603f,-.23f},{.443f,-.014f,.106f},36,7);
        look(w,line,"banner-detail",{.074f,-.978f,1.83f},{.69f,-.47f,1.708f},41,7);
        look(w,line,"banner-wind",{3.24f,-.97f,1.23f},{.71f,-.43f,.92f},54,7);
    }
}

std::vector<Piece> basket(const Line& l,Rng& g,int idx) {
    if(l.street) {
        return {{Rag,2.709f,.252f,.723f,.46f,0xfff9f4,0xe2d7b8,false},
                {Tunic,3.159f,.415f,1.306f,1.306f,0xffffff,0xe2d1b0,false},
                {Wrap,3.671f,.428f,1.168f,.764f,0xfff8e8,0xe9bc8b,true}};
    }
    if(l.side) return {{Band,.342f,.119f,.682f,.42f,0x823722,0xda9f4a,false},
        {Wrap,.874f,.524f,.878f,.561f,0xfff2de,0x244362,true}};
    constexpr Tint colors[]={0xefe5d1,0xffffff,0xfde2b8,0x9c6348,0x873329,0x284259,
                              0x68634a,0xce9654,0xecd0b2,0xe0d8c1,0xfff7e9,0xc3bd9d};
    constexpr Tint borders[]={0x6e2820,0xb56a37,0x394059,0x944939,0xe7cb97};
    std::vector<Piece> articles;
    float left=g.range(.29f,.64f), right=l.L-g.range(.38f,.67f);
    bool study=idx==3||idx==9;
    int max=study?3:1+g.index(l.L>4.8f?5:4);
    for(int j=0;j<max && left+.225f<right;++j) {
        Kind k=study?Kind((idx+j)%4):Kind(g.index(4));
        if(idx==19) k=j%2?Tunic:Wrap;
        if(right-left<.45f && !study) k=Band;
        float width=k==Band?g.range(.106f,.171f):k==Rag?g.range(.206f,.56f):
                    k==Wrap?g.range(.59f,1.31f):g.range(.404f,.754f);
        width=std::min(width,right-left);
        float drop=k==Rag?g.range(.267f,.644f):k==Band?g.range(.64f,.927f):
                   k==Tunic?g.range(.694f,1.034f):g.range(.54f,.984f);
        float back=k==Tunic?drop:k==Band?g.range(.49f,.733f)*drop:g.range(.38f,.97f)*drop;
        Tint color=k==Rag?colors[g.index(3)]:colors[g.index(std::size(colors))];
        Tint edge=borders[g.index(std::size(borders))];
        bool mend=(k==Rag||k==Wrap) && (idx==9||g.chance(.34f));
        articles.push_back({k,left+.5f*width,width,drop,back,color,edge,mend});
        left+=width+g.range(.189f,study?.267f:.588f);
    }
    float room=right-articles.back().end(1);
    float slide=g.range(.04f,.94f);
    for(auto& p:articles) p.centre+=room*slide;
    return articles;
}

void streetViews(World& w,const Line& l) {
    look(w,l,"posts-face",{2.18f,-4.68f,-.21f},{2.098f,0,.855f},36);
    look(w,l,"posts-oblique",{.626f,2.17f,-1.047f},{2.45f,0,.899f},46);
    look(w,l,"posts-join",{.32f,-.432f,-.169f},{.046f,0,.026f},37);
    look(w,l,"posts-detail",{3.85f,.245f,.068f},{4.143f,.02f,.017f},32);
    look(w,l,"stair-face",{3.32f,-2.467f,1.179f},{3.218f,0,1.112f},43);
    look(w,l,"stair-oblique",{1.379f,-.952f,1.89f},{3.261f,-.036f,1.146f},48);
    look(w,l,"stair-join",{2.701f,-.641f,.089f},{3.268f,0,.563f},41);
    look(w,l,"stair-detail",{3.82f,-.582f,1.124f},{3.605f,-.07f,1.141f},39);
    look(w,l,"stair-wind",{1.954f,-1.606f,1.764f},{3.252f,0,1.141f},47);
    look(w,l,"stair-bough",{2.15f,-1.18f,-1.63f},{3.56f,.11f,.183f},52);
    look(w,l,"stair-reverse",{3.28f,2.36f,.569f},{3.214f,0,1.119f},45);
    look(w,l,"stair-hem",{2.692f,-.61f,1.5f},{2.758f,-.089f,1.211f},31);
    look(w,l,"stair-swell",{1.416f,-.293f,1.603f},{3.205f,.013f,1.13f},56);
    for(int n:{504,528,540,552,575})
        w.s.addCamera("cloth-film-"+std::to_string(n),sampleFilm(n));
}

void courtyardViews(World& w,const Line& line,int idx) {
    float L=line.L,c=.5f*L;
    // The survey alternates the two hands of the court.
    constexpr int west[]={1,2,4,5,6,8,10,11,12,15,16,20,21,22,24,25,27,28,29,32,33,36};
    float side=std::find(std::begin(west),std::end(west),idx)!=std::end(west)?1:-1;
    look(w,line,"yard"+std::to_string(idx),{c,side*3.52f,-.46f},{c,0,.62f},
         2*atanf(std::max(1.f,(L+.62f)*.32f)/3.68f)*180/PI);
    if(idx==19) {
        look(w,line,"washer-near",{.351f,-.246f,-.162f},{.071f,0,.031f},36);
        look(w,line,"washer-far",{L-.292f,-.174f,-.194f},{L-.061f,0,.017f},38);
        look(w,line,"washer-cross",{L-.049f,-.117f,-.207f},{L-.055f,0,0},26);
        look(w,line,"washer-lock",{L-.24f,-.15f,.059f},{L-.125f,0,.023f},32);
        look(w,line,"washer-wind",{c,-2.138f,1.1f},{c,0,.764f},56);
    }
    if(idx==3) {
        look(w,line,"eyes-face",{c,-3.46f,-.26f},{c,0,.45f},47);
        look(w,line,"eyes-oblique",{.38f,-2.36f,1.27f},{c,0,.393f},47);
        look(w,line,"eyes-join",{.197f,-.258f,-.132f},{.025f,.01f,.023f},41);
        look(w,line,"eyes-detail",{L-.217f,-.161f,.022f},{L-.049f,.014f,.021f},36);
        look(w,line,"cord-face",{c,-3.28f,.45f},{c,0,.24f},47);
        look(w,line,"cord-oblique",{L-.251f,-.54f,-.51f},{c,0,.24f},43);
        look(w,line,"cord-join",{.228f,-.153f,.075f},{.129f,0,.018f},34);
        look(w,line,"cord-detail",{.33f,-.17f,-.023f},{.381f,0,.035f},22);
        look(w,line,"eyes-profile",{.044f,-.106f,-.186f},{.059f,.011f,.009f},29);
        look(w,line,"eyes-turn",{L-.071f,.176f,-.173f},{L-.044f,.014f,.021f},32);
        look(w,line,"yard-wind",{c+.71f,-2.21f,1.07f},{c,0,.65f},49);
    }
    if(idx==3||idx==9) {
        for(auto& p:line.load) {
            if((idx==3 && p.kind!=Band && p.kind!=Tunic)||(idx==9 && p.kind!=Wrap && p.kind!=Rag)) continue;
            float u=p.centre,h=line.at(u).z,d=p.drop;
            std::string n=tag[p.kind]+6;
            look(w,line,n+"-face",{u,-1.84f,.54f},{u,0,h+d*.5f},41);
            look(w,line,n+"-oblique",{u+1.18f,-1.27f,.91f},{u,0,h+d*.50f},44);
            look(w,line,n+"-join",{u-.24f,-.47f,h-.226f},{u,0,h+.062f},45);
            look(w,line,n+"-detail",{u-.17f,-.47f,h+d+.16f},{u,0,h+d-.052f},37);
            if(p.kind==Band) {
                look(w,line,"girdle-tassel",{u-.072f,-.36f,h+d+.03f},{u,-.012f,h+d+.02f},32);
                look(w,line,"girdle-fold",{u+.37f,-.19f,h+.317f},{u,0,h+.33f},42);
                look(w,line,"girdle-whole",{u+.56f,-.87f,h+.515f},{u,0,h+.46f},55);
            }
            if(p.kind==Tunic||p.kind==Wrap) {
                float q=u-p.width*(p.kind==Tunic?.292f:.45f)*.805f;
                look(w,line,n+"-tie",{q-.137f,-.155f,h-.117f},{q,0,line.at(q).z+.026f},34);
                look(w,line,n+"-reverse",{u+.29f,.73f,h-.24f},{u,0,h+.122f},41);
            }
            if(p.kind==Tunic)
                look(w,line,"yard-swell",{u-.938f,-.799f,h+.739f},{u,0,h+.43f},55);
        }
    }
}

// Two arms over the narrow strip between the door and shutter. Carry
// each arm through the mudbrick onto a timber back plate, wedge the
// protruding tenon, and brace its nose to the lower through-stud.
Mesh lowerArm() {
    Mesh m;
    auto block=[&](V3 p,V3 size,Mat mat,Tint t=WHITE) {
        geo::block(m,p,size,mat,.0021f,t);
    };
    constexpr float x=-.154f;
    block({x,-.528f,.147f},{.145f,.073f,.505f},WOOD,0xd5b993);
    block({x,-.979f,.147f},{.142f,.065f,.479f},DARK_WOOD);
    block({x,-.469f,0},{.106f,1.076f,.106f},WOOD,0xc79f78);
    // The tenon narrows where the wedge draws it through the back plate.
    geo::block(m,{x,-1.042f,0},{.069f,.124f,.082f},WOOD,.0048f,0xbe9e76);
    geo::beam(m,{x,-.506f,.304f},{x,-.06f,.045f},.069f,.061f,WOOD,.004f,0xb29067,Z);
    geo::post(m,{x,-1.044f,.301f},{x,-.45f,.301f},.015f,.012f,DARK_WOOD,16);
    for(float h:{-.457f,-1.026f}) {
        block({x,h,.301f},{.058f,.017f,.059f},BRONZE);
        geo::post(m,{x-.044f,h,.302f},{x+.044f,h,.302f},.006f,.004f,IRON,12);
    }
    geo::beam(m,{x,-1.037f,-.123f},{x,-1.023f,.107f},.035f,.029f,DARK_WOOD,.003f,0xe2c595,Y);
    geo::post(m,{x-.071f,-.08f,.056f},{x+.071f,-.08f,.056f},.011f,.009f,DARK_WOOD,12);
    block({-.099f,0,0},{.009f,.084f,.083f},BRONZE);
    block({x-.059f,0,0},{.009f,.053f,.059f},BRONZE);
    geo::post(m,{x-.073f,0,0},{-.06f,0,0},.0098f,.0112f,BRONZE,20);
    geo::post(m,{x-.067f,0,-.037f},{x-.067f,0,.034f},.0045f,.0032f,IRON,12);
    for(float sign:{-1.f,1.f})
        geo::tube(m,{{{-.075f,0,0},.011f},{{-.051f,0,0},.0082f},
                     {{-.037f,0,.006f*sign},.0063f},{{-.026f,0,.016f*sign},.0053f}},BRONZE,16);
    std::vector<Knot> eye;
    for(int i=0;i<56;i++) {
        float a=TAU*i/56;
        eye.push_back({{.031f*cosf(a),0,.031f*sinf(a)},.0065f});
    }
    eye.push_back(eye.front());geo::tube(m,eye,BRONZE,18);
    return m;
}
void below(World& w,const Line& line) {
    auto arm=w.s.addMesh("cloth.arm",lowerArm());
    w.s.place(arm,line.f);
    w.s.place(arm,line.f*Affine{-X,Y,Z,X*line.L});
    look(w,line,"arm-face",{.753f,2.77f,.932f},{.766f,-.203f,.281f},38);
    look(w,line,"arm-oblique",{-1.28f,1.261f,.462f},{.417f,-.203f,.351f},44);
    look(w,line,"arm-join",{.397f,.141f,.611f},{-.147f,-.287f,.134f},44);
    look(w,line,"arm-detail",{.137f,-1.633f,.085f},{-.142f,-.998f,.119f},49);
    look(w,line,"arm-wedge",{.176f,-1.212f,-.145f},{-.14f,-1.038f,.008f},42);
    look(w,line,"arm-stud",{-.534f,.365f,-.194f},{-.182f,0,.02f},28);
    look(w,line,"arm-front",{.124f,.32f,-.204f},{-.046f,-.001f,.027f},36);
    look(w,line,"arm-far",{line.L-.29f,.48f,.191f},{line.L+.078f,-.071f,.043f},39);
    look(w,line,"arm-door",{-2.78f,2.548f,.711f},{.33f,-.32f,.732f},45);
    look(w,line,"arm-wind",{-.44f,1.438f,.688f},{.794f,0,.497f},42);
}

void laundry(World& w,const Path& path,int index,const Cord& cord,bool survey) {
    Line l(path);
    l.street=index==0;
    l.side=index==40;
    l.r=cord.r;
    Rng g(seed+index*271);
    l.load=basket(l,g,index);
    l.offset=l.street?.051f+cord.r:0;
    l.sag=l.street?.641f/l.bend(.739f*l.L):(l.side?.094f:g.range(.101f,.191f))/l.bend(.51f*l.L);
    hang(w.s,l,cord,l.street?WHITE:fade(WHITE,g.range(.76f,1)));
    Weather weather{l.street?3.2f:g.range(3.43f,5.32f),
                    l.street?.13f:g.range(0,TAU),l.street?.159f:g.range(.112f,.149f),l.breeze()};
    Sweep all;
    float previous=.185f,clear=100;
    for(auto& p:l.load) {
        Drapery d(l,p,g);
        Mesh m;
        d.leaf(m,-1); d.leaf(m,1); d.over(m);
        Weather wave=weather;
        wave.phase+=-.74f*(p.centre-.5f*l.L)*wave.air.x+.72f*g.unit();
        wave.power*=p.kind==Wrap?.71f:p.kind==Rag?1.27f:.94f;
        Sweep b=fly(w.s,l,p,wave,m);
        all.add(b.lo); all.add(b.hi);
        clear=std::min(clear,b.lo.x-previous); previous=b.hi.x;
        if(l.street && survey)
            std::printf("stair %s phase %.4f X %.4f %.4f Y %.4f %.4f Z %.4f %.4f\n",
                tag[p.kind],wave.phase,l.w(b.lo).x,l.w(b.hi).x,l.w(b.hi).y,l.w(b.lo).y,
                l.w(b.lo).z,l.w(b.hi).z);
    }
    clear=std::min(clear,l.L-.185f-previous);
    if(survey) {
        std::printf("wash %02d X %.4f Y %.4f Z %.4f length %.4f swing %.4f %.4f floor %.4f gap %.4f period %.4f",
            index,l.f.p.x,l.f.p.y,l.f.p.z,l.L,all.lo.y,all.hi.y,
            (l.street?4.408f:l.side?2.12f:2.298f)-all.hi.z,clear,weather.period);
        for(auto& p:l.load) std::printf(" %s%s",tag[p.kind]+6,p.repair?"*":"");
        std::printf("\n");
    }
    if(l.street) streetViews(w,l);
    else if(l.side) below(w,l);
    else courtyardViews(w,l,index);
}

void buildCloth(World& w) {
    bool survey=std::getenv("POLIS_CLOTH");
    size_t tris=w.s.tris.size(),meshes=w.s.meshCount();
    unsigned places=w.s.placementCount();
    int towers=0,yards=0;
    std::optional<Cord> pair,post;
    for(auto& p:w.paths) {
        if(p.points.size()!=2) continue;
        if(p.tag=="banner") tower(w,p,towers++,survey);
        if(p.tag=="washing") {
            if(fabsf(p.points[1].x-p.points[0].x)>4.f) {
                if(!post) post.emplace(w.s,true);
                laundry(w,p,0,*post,survey);
            } else {
                if(!pair) pair.emplace(w.s,false);
                laundry(w,p,++yards,*pair,survey);
            }
        }
    }
    if(post) {
        if(!pair) pair.emplace(w.s,false);
        laundry(w,{"washing",{{104.44f,21.81f,25.482f},{104.44f,21.81f,26.87f}},0},40,*pair,survey);
    }
    if(survey) std::printf("cloth %d towers %d domestic %d stair %zu tris %zu meshes %u placements\n",
        towers,yards,post.has_value(),w.s.tris.size()-tris,w.s.meshCount()-meshes,
        w.s.placementCount()-places);
}

const WorldModule module{"cloth",102,buildCloth};
}
}
