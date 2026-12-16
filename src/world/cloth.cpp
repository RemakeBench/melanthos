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
        path={{.185f,0,0},{.105f,0,0},{.072f,-.002f,0},{.050f,-.007f,0},
              {.037f,-.0113f,0},{.030f,-.0116f,0},{.023f,-.0084f,0},
              {.0195f,0,0},{.023f,.0084f,0},{.030f,.0116f,0},
              {.039f,.0117f,0},{.049f,.0101f,-.002f},{.058f,.006f,-.007f}};
    }
    // Lead the tail round the loaded part. Two turns with a crossing
    // at the shoulder of the second and a tuck before the falling end.
    float start=post?.087f:.070f;
    path.push_back({start-r,0,-2.03f*r});
    for(int j=0;j<=28;++j) {
        float a=j*TAU/14.f;
        float b=start+r*(j*4.6f/28);
        path.push_back({b,2.05f*r*sinf(a),-2.05f*r*cosf(a)});
    }
    float h=start+4.6f*r;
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
        tie=s.addMesh(posts?"cloth.posts":"cloth.eyes",fastening(posts,r,pitch));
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
    bool street=false;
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
        s.place(cord.tie,line.f*Affine{leg/.185f,Y,Z,anchor},INHERIT,grade);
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
            if(hi<strip.lo || lo>=strip.hi) continue;
            Stitch u[8];
            int k=0;
            for(int i=0;i<3;++i) {
                Stitch l=v[i],r=v[(i+1)%3];
                if(l.p.z>=strip.lo && l.p.z<=strip.hi) u[k++]=l;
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
                if(reverse) {split(strip.hi);split(strip.lo);}
                else {split(strip.lo);split(strip.hi);}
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
// tangent vectors, one per span. The horizontal columns of all samples
// are identical. Linear interpolation of the third column and translation
// therefore preserves the shared row exactly, even between two keys.
struct Sweep {
    V3 lo{1.e8f},hi{-1.e8f};
    void add(V3 p) {lo=minv(lo,p);hi=maxv(hi,p);}
};
struct Weather {
    float period,phase,power;
    V3 air;
};

Sweep fly(Scene& s,const Line& line,const Piece& cloth,const Weather& gust,
          Mesh& article,float still) {
    Slices strips;
    float bottom=-1;
    for(auto& t:article.tris)
        bottom=std::max({bottom,t.a.z,t.a.z+t.e1.z,t.a.z+t.e2.z});
    bool tower=cloth.kind==Hanging;
    int count=std::max(5,int((bottom-still)/(tower?.062f:.091f)));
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
        // Keep the fabric coordinates continuous through the whole
        // piece. The root follows the same nominal material point.
        float mid=still+(bottom-still)*.62f;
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
            V3 slope=normalize(Z+X*(drag*gust.air.x*(.27f*force+.16f*flutter))
                              +Y*(drag*gust.air.y*(force+flutter)));
            float step=strip.hi-strip.lo;
            cycle[k]={X,Y,slope,pos[k]+slope*(mid-strip.lo)-Z*mid};
            pos[k]+=slope*step;
            for(float z:{root.lo.z,root.hi.z}) {
                V3 d=Z*mid+cycle[k].p+z*(slope-Z);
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
    float phase,shear,amp,thick;
    bool tunic,banner;
    int nx,ny;
    Drapery(const Line& line,const Piece& p,Rng& g):
        line(line),p(p),phase(g.range(0,TAU)),shear(g.range(-.049f,.049f)),
        amp(g.range(.91f,1.14f)),thick(p.kind==Wrap?.0029f:p.kind==Hanging?.0034f:.0018f),
        tunic(p.kind==Tunic),banner(p.kind==Hanging),
        nx(banner?72:p.kind==Band?12:p.kind==Rag?18:24),
        ny(banner?36:12) {}

    // Tunic shoulders lie across the line at two separate places.
    // The two scooped edges in between them clear the cord. Arm openings
    // close below the shoulder and the two sides share overcast seams.
    float shoulder(float u) const {
        float d=fabsf(u-.5f);
        if(d>.33334f) return smooth(.33334f,.5f,d)*(u<.5f?.077f:.156f);
        if(d<.24999f) return (1-16*d*d)*(.134f+.068f*(u-.5f));
        return 0;
    }
    float x(float u) const {return p.centre+p.width*(u-.5f);}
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
    float radius() const {return line.r+thick*.36f;}
    V3 place(float u,float v,int face) const {
        V3 t=top(u);
        float edge=fabsf(2*u-1), end=u-.5f;
        float drop=face<0?p.drop:p.returnDrop;
        float span=p.width;
        float f=v*drop/p.drop;
        float s=smooth(0,.41f,f);
        float base=TAU*u*std::max(1.13f,span*4.24f)+phase;
        float fn=base+.84f*sinf(4.38f*f+u*3.28f)-.43f*sinf(4.8f*u+phase);
        float folds=.68f*sinf(fn)+(.35f-.12f*smooth(.74f,.96f,f))*sinf(1.94f*fn+1.47f*f)
                   +.25f*sinf(9.1f*u-2.46f*f+phase);
        float width=std::min(.054f,.114f*span);
        if(banner) width=.12f;
        float belly=amp*width*(.54f+.46f*s)*smooth(0,.137f,f)*folds;
        if(!banner) {
            // Diagonal compression wrinkles spread out under the two
            // support points. Increase the tension on the shorter side.
            float d=fabsf(end);
            float centre=tunic?.29f:.37f;
            float gathering=expf(-18*(d-centre)*(d-centre));
            float angle=36*u+(u<.5f?-1:1)*f*5;
            belly+=.016f*gathering*sinf(angle+phase)*smooth(.005f,.11f,f)*(1-smooth(.13f,.54f,f));
        }
        if(tunic) {
            float neck=smooth(.245f,.09f,fabsf(end));
            float arm=smooth(.66f,1,edge);
            float stitch=smooth(.235f,.33f,v)*smooth(.87f,1,edge);
            float open=radius()+.028f*neck+.018f*arm;
            float gap=mix(open,.031f+.018f*sinf(fn+.9f),smooth(0,.35f,v));
            t.y+=face*mix(gap,.0015f,stitch);
            t.x+=span*end*(-.13f*smooth(.29f,.015f,v)+.034f*v*v);
            t.z-=v*shoulder(u);
        } else if(!banner) {
            float flare=radius()+(.017f+.007f*cosf(fn+.61f))*smooth(0,.44f,f);
            t.y+=face*flare;
            t.x-=end*span*(.054f*s-.037f*f);
        } else {
            t.x-=end*span*(.052f*s-.028f*v);
            t.z+=v*(.118f-top(u).z);
        }
        float bite=smooth(.06f,1,f);
        float tip=(.013f+.027f*span)*bite;
        if(banner) tip*=1.9f;
        float slope=phase<PI?-.48f:.54f;
        t.x+=shear*f*f+.013f*f*sinf(phase+f*5.12f)+.009f*end*edge*sinf(f*9+phase)*s;
        t.y+=belly+.008f*s*sinf(f*13+6*u+phase);
        t.z+=v*drop+tip*(.74f*sinf(5.4f*u+phase)+.24f*cosf(fn)+slope*end)
             +.008f*f*f*sinf(21*u+phase);
        if(!banner) t.z+=end*bite*.151f*sinf(phase);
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
        int a=nx/3,b=a+(banner?6:4),c=banner?22:8,d=c+(banner?3:2);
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
            int finer=!banner && j>=ny?2:1;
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
                int step=prev.size()==next.size()?1:2;
                for(int i=0;i<count;i+=step) {
                    auto& a=prev[i/step];auto& b=prev[i/step+1];
                    auto& c=next[i+step];auto& d=next[i];
                    Tint color=dye(i/finer,j-1);
                    auto sew=[&](const Sample& l,const Sample& t,const Sample& r) {
                        m.smooth(l.l,t.l,r.l,l.n,t.n,r.n,FABRIC,color);
                        m.smooth(l.r,r.r,t.r,-l.n,-r.n,-t.n,FABRIC,color);
                    };
                    if(step==2) {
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
        if(face<0 && p.repair) tuck(m,face);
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
            bridge(4,6);bridge(18,20);
            for(int edge:{0,nx}) {
                std::vector<Knot> seam;
                for(int j=5;j<=rows();j++) {
                    V3 l=at(edge,j,-1),r=at(edge,j,1);
                    seam.push_back({(l+r)*.5f,.0036f});
                }
                geo::tube(m,seam,FABRIC,8,fade(p.color,.85f));
            }
        } else bridge(0,nx);
        // Fine spun ties hold heavier corners and the gathered shoulders
        // against the line. The short knotted ends face the outer court.
        if(tunic || p.kind==Wrap) for(float u:{tunic?5/24.f:.047f,tunic?19/24.f:.953f}) {
            V3 origin=top(u);
            float r=line.r+thick+.0021f;
            float s=u<.5f?-1:1;
            std::vector<Knot> tie;
            for(int j=0;j<=24;++j) {
                float a=TAU*j/12;
                float z=-r*cosf(a);
                float y=r*sinf(a);
                // Through both thicknesses, directly under the line.
                tie.push_back({origin+V3{.00048f*j-.0052f,y,z},.0022f});
            }
            V3 root=origin+V3{.006f,-r,.001f};
            tie.push_back({root,.0023f});
            tie.push_back({root+V3{-.009f,-.003f,.001f},.0023f});
            tie.push_back({root+V3{-.009f,-.006f,-.007f},.0025f});
            tie.push_back({root+V3{-.002f,-.006f,-.007f},.0024f});
            tie.push_back({root+V3{-.004f,-.007f,.003f},.0023f});
            tie.push_back({root+V3{.004f*s,-.014f,.013f},.0019f});
            tie.push_back({root+V3{.009f*s,-.018f,.032f},.0012f});
            geo::tube(m,tie,ROPE,6,0xe2c59f);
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
        geo::lathe(end,{},{{.016f,.045f},{.018f,.064f},{.023f,.068f},
            {.032f,.068f},{.038f,.063f},{.041f,.054f},{.051f,.052f},
            {.058f,.051f},{.06f,.043f},{.016f,.045f}},BRONZE,28);
        geo::lathe(end,{},{{.103f,.042f},{.105f,.053f},{.112f,.055f},
            {.117f,.049f},{.142f,.049f},{.153f,.054f},{.161f,.053f},
            {.167f,.046f},{.173f,.024f},{.174f,.01f}},BRONZE,28,0xc39862);
        geo::post(end,{-.078f,.074f,0},{.081f,.074f,0},.013f,.008f,BRONZE,12);
        geo::ellipsoid(end,{-.078f,.074f,0},{.012f,.017f,.018f},BRONZE,14,7);
        geo::post(end,{.064f,.074f,-.024f},{.064f,.074f,.026f},.005f,.004f,DARK_WOOD,8);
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
    auto bounds=fly(w.s,line,p,breeze,banner,.273f);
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
        return {{Rag,2.727f,.294f,.604f,.44f,0xfff9f4,0xe2d7b8,false},
                {Tunic,3.204f,.431f,1.057f,1.057f,0xffffff,0xd1c7b3,false},
                {Wrap,3.704f,.441f,.958f,.716f,0xf8edde,0xc4865e,true}};
    }
    constexpr Tint colors[]={0xefe5d1,0xffffff,0xfde2b8,0x9c6348,0x873329,0x284259,
                              0x68634a,0xce9654,0xecd0b2,0xe0d8c1,0xfff7e9,0xc3bd9d};
    constexpr Tint borders[]={0x6e2820,0xb56a37,0x394059,0x944939,0xe7cb97};
    std::vector<Piece> articles;
    float left=g.range(.24f,.43f), right=l.L-g.range(.3f,.6f);
    int max=idx%6==0?1:(idx%3==1?2:3);
    for(int j=0;j<max && left+.25f<right;++j) {
        Kind k=Kind((idx+j)%4);
        if(j==0 && max==1) k=Wrap;
        if(right-left<.45f) k=Band;
        float width=k==Band?g.range(.116f,.204f):k==Rag?g.range(.24f,.46f):
                    k==Wrap?g.range(.66f,1.19f):g.range(.491f,.741f);
        width=std::min(width,right-left);
        float drop=k==Rag?g.range(.39f,.67f):k==Band?g.range(.63f,.88f):
                   k==Tunic?g.range(.87f,1.07f):g.range(.72f,1.03f);
        float back=k==Tunic?drop:g.range(.49f,.98f)*drop;
        Tint color=k==Rag?colors[g.index(3)]:colors[g.index(std::size(colors))];
        Tint edge=borders[g.index(std::size(borders))];
        bool mend=(k==Rag||k==Wrap) && g.chance(.32f);
        articles.push_back({k,left+.5f*width,width,drop,back,color,edge,mend});
        left+=width+g.range(.161f,.329f);
    }
    float room=right-articles.back().end(1);
    float slide=g.range(.04f,.94f);
    for(auto& p:articles) p.centre+=room*slide;
    return articles;
}

void streetViews(World& w,const Line& l) {
    look(w,l,"posts-face",{2.18f,-4.68f,-.21f},{2.098f,0,.535f},36);
    look(w,l,"posts-oblique",{.626f,2.17f,-1.047f},{2.45f,0,.489f},42);
    look(w,l,"posts-join",{.32f,-.432f,-.169f},{.046f,0,.026f},37);
    look(w,l,"posts-detail",{3.85f,.245f,.068f},{4.143f,.02f,.017f},32);
    look(w,l,"stair-face",{3.32f,-2.178f,.779f},{3.218f,0,.611f},38);
    look(w,l,"stair-oblique",{1.379f,-.952f,1.65f},{3.261f,-.036f,.622f},41);
    look(w,l,"stair-join",{2.701f,-.641f,-.319f},{3.268f,0,.24f},36);
    look(w,l,"stair-detail",{3.818f,-.585f,.861f},{3.635f,-.07f,.783f},36);
    look(w,l,"stair-wind",{2.269f,-1.742f,1.15f},{3.252f,0,.622f},41);
    look(w,l,"stair-bough",{2.15f,-1.18f,-1.63f},{3.56f,.11f,.183f},52);
    look(w,l,"stair-reverse",{3.28f,2.09f,.33f},{3.214f,0,.64f},39);
    look(w,l,"stair-hem",{2.692f,-.61f,1.203f},{2.758f,-.089f,.749f},31);
    for(int n:{504,528,552,575})
        w.s.addCamera("cloth-film-"+std::to_string(n),sampleFilm(n));
}

void courtyardViews(World& w,const Line& line,int idx) {
    float L=line.L,c=.5f*L;
    // The survey alternates the two hands of the court.
    constexpr int west[]={1,2,4,5,6,8,10,11,12,15,16,20,21,22,24,25,27,28,29,32,33,36};
    float side=std::find(std::begin(west),std::end(west),idx)!=std::end(west)?1:-1;
    look(w,line,"yard"+std::to_string(idx),{c,side*3.52f,-.46f},{c,0,.62f},
         2*atanf(std::max(1.f,(L+.62f)*.32f)/3.68f)*180/PI);
    if(idx==3) {
        look(w,line,"eyes-face",{c,-3.46f,-.26f},{c,0,.45f},47);
        look(w,line,"eyes-oblique",{.38f,-2.36f,1.27f},{c,0,.393f},47);
        look(w,line,"eyes-join",{.197f,-.258f,-.132f},{.025f,.01f,.023f},41);
        look(w,line,"eyes-detail",{L-.217f,-.161f,.022f},{L-.049f,.014f,.021f},36);
        look(w,line,"cord-face",{c,-3.28f,.45f},{c,0,.24f},47);
        look(w,line,"cord-oblique",{L-.251f,-.54f,-.51f},{c,0,.24f},43);
        look(w,line,"cord-join",{.228f,-.153f,.075f},{.129f,0,.018f},34);
        look(w,line,"cord-detail",{.33f,-.17f,-.023f},{.381f,0,.035f},22);
        look(w,line,"eyes-profile",{.044f,-.106f,-.186f},{.039f,.011f,.009f},29);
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
        }
    }
}

void laundry(World& w,const Path& path,int index,const Cord& cord,bool survey) {
    Line l(path);
    l.street=index==0;
    l.r=cord.r;
    Rng g(seed+index*271);
    l.load=basket(l,g,index);
    l.offset=l.street?.051f+cord.r:0;
    l.sag=(l.street?.18f:g.range(.117f,.172f))/l.bend(.51f*l.L);
    hang(w.s,l,cord,l.street?WHITE:fade(WHITE,g.range(.76f,1)));
    Weather weather{l.street?3.2f:g.range(3.43f,5.32f),
                    l.street?.13f:g.range(0,TAU),l.street?.207f:g.range(.123f,.169f),l.breeze()};
    Sweep all;
    float previous=.185f,clear=100;
    for(auto& p:l.load) {
        Drapery d(l,p,g);
        Mesh m;
        d.leaf(m,-1); d.leaf(m,1); d.over(m);
        float still=std::max(l.at(p.end(-1)).z,l.at(p.end(1)).z)+(d.tunic?.13f:.021f);
        still=std::max(still,l.at(p.centre).z+(d.tunic?.13f:.021f));
        Weather wave=weather;
        wave.phase+=-.74f*(p.centre-.5f*l.L)*wave.air.x+.72f*g.unit();
        wave.power*=p.kind==Wrap?.71f:p.kind==Rag?1.27f:.94f;
        Sweep b=fly(w.s,l,p,wave,m,still);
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
            (l.street?4.408f:2.298f)-all.hi.z,clear,weather.period);
        for(auto& p:l.load) std::printf(" %s%s",tag[p.kind]+6,p.repair?"*":"");
        std::printf("\n");
    }
    if(l.street) streetViews(w,l);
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
    if(survey) std::printf("cloth %d towers %d domestic %d stair %zu tris %zu meshes %u placements\n",
        towers,yards,post.has_value(),w.s.tris.size()-tris,w.s.meshCount()-meshes,
        w.s.placementCount()-places);
}

const WorldModule module{"cloth",102,buildCloth};
}
}
