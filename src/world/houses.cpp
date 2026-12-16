#include "houses.hpp"
#include "world.hpp"
#include "terrain.hpp"
#include "architecture.hpp"
#include "props.hpp"
#include "geom.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <string>

namespace polis {
namespace {
using geo::Rng;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr uint32_t townSeed=0x8af52109;

using Label=std::string_view;
using Item=props::Item;
constexpr float thick=.36f;
constexpr Label stone="houses.socle", mortar="houses.lime", patch="houses.repair";
constexpr Label revet="houses.terrace", entry="houses.entry", shutter="houses.shutter";
constexpr Label sill="houses.inner", stair="houses.stair", landing="houses.gallery";
constexpr Label flight="houses.street", gate="houses.market", paving="houses.lane";
constexpr Label pottery="houses.jars", water="houses.water", bowl="houses.meal";
constexpr Label planters="houses.garden", grate="houses.drain", kitchen="houses.hearth";
constexpr Label wash="houses.hook", stool="houses.bench", sleep="houses.couch";
constexpr Label deck="houses.loft", cover="houses.portico", roof="houses.roof";
constexpr Label sheds="houses.wing", altRoof="houses.cross";
constexpr Label roadside="houses.gateway", border="houses.cap", well="houses.cistern";
constexpr Label lean="houses.return", lintel="houses.shade", heap="houses.gravel";
constexpr Label trellis="houses.trellis", grape="houses.vine", crop="houses.fruit";
constexpr Label doorstep="houses.seat", fruit="houses.figs";

Tint shade(Tint t,float amount) { return tint(untint(t)*amount); }
Affine at(float x,float y,float z) { return translate({x,y,z}); }
Affine leftSide(V3 p) { return {Z,Y,-X,p}; }
Affine rightSide(V3 p) { return {-Z,Y,X,p}; }
Affine back(V3 p) { return {-X,Y,-Z,p}; }
Affine turn(Affine f,V3 p) { return f*translate(p); }

// Stone silhouettes are dressed against five successive beds. Overlong
// stones in a rough bed sometimes split in two with packing at the break.
// The outer flats of a tread meet the neighbouring landing at exactly Y=1.
enum Kind { Rubble, Block, Flag, Tread, Kerb };
void rock(Mesh& m,Rng& g,Kind kind,V3 p,V3 size,Tint color) {
    float damage=kind==Rubble?2.65f:kind==Block?1.46f:kind==Flag?1.26f:1.f;
    float ry=std::min(.10f,.018f/size.y),bx=.014f/size.x,bz=.014f/size.z;
    constexpr int N=9, H=6, M=4*N;
    using Ring=std::array<V3,M>;
    std::array<Ring,H+1> rings{};
    const V3 axes[]={X,Z,-X,-Z};
    const V3 out[]={-Z,X,Z,-X};
    float corner[4],loss[4],bias[4],pick[4];
    for(int s=0;s<4;s++) {
        corner[s]=std::min(damage*g.range(.012f,.029f),.162f*std::min(size.x,size.z));
        loss[s]=damage*g.range(.002f,.022f);
        bias[s]=damage*g.range(-.014f,.014f);
        pick[s]=g.range(.2f,.85f);
    }
    auto local=[&](V3 v){return p+(v+V3{.5f,0,.5f})*size;};
    const float heights[]={0,ry*.39f,ry*1.35f,.54f,1-ry*1.52f,1-ry*.47f,1};
    for(int j=0;j<=H;j++) {
        auto& upper=rings[j];
        float y=heights[j];
        int edge=std::min(j,H-j);
        for(int s=0;s<4;s++) {
            int prev=(s+3)%4,next=(s+1)%4;
            float trim=edge==0?1.f:(edge==1?.31f:.023f);
            auto shift=[&](int side) {
                return .003f+trim*(.005f+loss[side]*.36f)+bias[side]*(y-.5f);
            };
            for(int i=0;i<N;i++) {
                float u=float(i)/(N-1),xt=s%2?bz:bx,zt=s%2?bx:bz;
                float a=-.5f+(shift(prev)+corner[prev]*(1+.25f*trim))*xt/.014f,
                      b=.5f-(shift(next)+corner[s]*(1+.25f*trim))*xt/.014f;
                float notch=saturate(1.22f-6*fabsf(pick[s]-u-.02f*y));
                float inset=shift(s)+trim*loss[s]*notch+g.range(-.0021f,.0021f)*damage;
                float h=y;
                if(edge==1 || edge==2)
                    h+=(j<3?1:-1)*ry*(g.range(-.13f,.18f)+notch*damage*.28f);
                if(edge==0) h+=(j==0?1:-1)*ry*notch*damage*.116f;
                float track=kind==Tread&&j>=4&&s==2 ? .013f*std::pow(sinf(PI*u),2.f) : 0;
                float pos=mix(a,b,u)+u*(1-u)*g.range(-.055f,.055f);
                upper[s*N+i]=local(axes[s]*pos+out[s]*(.5f-inset*zt/.014f)+Y*(h-track/size.y));
            }
        }
    }
    // Smooth through the axed flats and carried corners. Abrupt changes
    // of plane caused by a missing flake retain a distinct arris.
    std::array<Ring,H> normals{};
    for(int j=0;j<H;j++) for(int i=0;i<M;i++) {
        int k=(i+1)%M;
        normals[j][i]=normalize(cross(rings[j+1][k]-rings[j][i],rings[j][k]-rings[j+1][i]));
    }
    for(int j=0;j<H;j++) for(int i=0;i<M;i++) {
        int k=(i+1)%M;
        auto norm=[&](int row,int col) {
            V3 q=normals[j][i];
            V3 sum=q;
            for(int a:{row-1,row}) if(a>=0&&a<H)
                for(int b:{(col+M-1)%M,col})
                    if(dot(normals[a][b],q)>.61f) sum+=normals[a][b];
            return normalize(sum);
        };
        V3 a=rings[j][i],b=rings[j+1][i],c=rings[j+1][k],d=rings[j][k];
        V3 na=norm(j,i),nb=norm(j+1,i),nc=norm(j+1,k),nd=norm(j,k);
        auto tri=[&](V3 a,V3 b,V3 c,V3 na,V3 nb,V3 nc) {
            V3 geom=normalize(cross(b-a,c-a));
            m.smooth(a,b,c,dot(na,geom)>.19f?na:geom,dot(nb,geom)>.19f?nb:geom,
                     dot(nc,geom)>.19f?nc:geom,LIMESTONE,color);
        };
        tri(a,b,c,na,nb,nc);tri(a,c,d,na,nc,nd);
        if(!j) tri(local({}),a,d,-Y,-Y,-Y);
        if(j==H-1) tri(local(Y),c,b,Y,Y,Y);
    }
}

// A lenticular deposit of powdered stone tapers to a torn margin and
// carries angular pieces that have rolled back into the sheltered edge.
Mesh gravel(int v) {
    Rng r(townSeed+6452*v);
    Mesh m;
    constexpr int n=50;
    for(int j=0;j<5;j++) {
        V3 c{r.range(.13f,.87f),r.range(.003f,.013f),r.range(.041f,.171f)};
        float w=r.range(.067f,.127f),d=r.range(.032f,.112f);
        V3 prev{},tail{};
        for(int i=0;i<=n;i++) {
            float t=TAU*i/n,l=i==0||i==n?1:r.range(.65f,1.12f);
            V3 p=c+V3{w*cosf(t)*l,0,d*sinf(t)*l};
            p.y=i==0||i==n?.001f:r.range(-.003f,.003f);
            V3 b=p;b.y=-.027f;
            if(i) {
                m.tri(c,p,prev,SOIL,0xe2cdb6);
                m.quad(prev,p,b,tail,SOIL,0xd5bda0);
                m.tri(c-Y*.036f,tail,b,SOIL,0xc4a17e);
            }
            prev=p;tail=b;
        }
    }
    for(int j=0;j<81;j++) {
        float x=r.range(.026f,.974f),z=r.range(0,.411f);
        float s=.004f+.014f*std::pow(r.unit(),2.f);
        if(j%11==0) {s*=1.72f;z*=.36f;}
        V3 p{x,r.range(-.28f,.11f)*s,z};
        geo::ellipsoid(m,p,{s*r.range(.67f,1.f),s*r.range(.41f,1),s*r.range(.61f,1.3f)},
                       LIMESTONE,6,4,shade(0xc4b09b,r.range(.53f,1.18f)));
    }
    return m;
}

Mesh stones(Kind kind,int count,int variant) {
    Rng g(townSeed+kind*223+count*87+variant);
    Mesh m;
    float w=kind==Rubble?.52f:kind==Flag?.61f:.87f;
    float h=kind==Flag?.14f:kind==Tread?.235f:.29f;
    float d=kind==Flag?.51f:kind==Tread?.49f:.385f;
    auto tintStone=[&] {
        float l=g.range(kind==Rubble?.41f:.64f,.96f);
        return tint({l,l*g.range(.844f,1.04f),l*g.range(.78f,1.05f)});
    };
    float a=0;
    for(int i=0;i<count;i++) {
        float b=(i+1==count?count:i+g.range(.793f,1.205f))*w;
        if(kind==Rubble && g.chance(.265f)) {
            float t=g.range(.086f,.171f);
            rock(m,g,kind,{a,0,0},{b-a,t,d},tintStone());
            rock(m,g,kind,{a,t,0},{b-a,h-t,d},tintStone());
        } else rock(m,g,kind,{a,0,0},{b-a,h,d},tintStone());
        a=b;
    }
    Mesh result;
    geo::append(result,m,scale({1/(w*count),1/h,1/d}));
    return result;
}

// The lower hem of render laps out onto the broken socle. Irregular
// tongues, an exposed undercoat and small spalls run around both sides.
Mesh apron(unsigned pattern) {
    Rng r(townSeed+pattern*799);
    Mesh m;
    for(float sign:{-1,1}) {
        float centre=r.range(.19f,.82f);
        float amount=r.range(.018f,.218f);
        std::array<V3,5> a{},b{};
        for(int i=0;i<=42;i++) {
            float x=(i+(i&&i<42?r.range(-.32f,.32f):0))/42.f;
            float u=std::abs(x-centre)*4.f;
            float depth=.006f+sinf(x*PI)*(.019f+r.range(-.013f,.013f)
                        +amount*saturate(1-u)*(.73f+.24f*cosf(x*46)));
            float lip=r.range(.007f,.013f);
            b={V3{x,.064f,.15f*sign},{x,.043f,.178f*sign},
               {x,-depth+.014f,(.181f+lip)*sign},{x,-depth,(.172f+lip)*sign},
               {x,-depth+.007f,.141f*sign}};
            if(i) for(int j=0;j<5;j++) {
                int k=(j+1)%5;
                V3 aa=a[j],bb=a[k],cc=b[k],dd=b[j];
                if(sign<0) {std::swap(aa,dd);std::swap(bb,cc);}
                if(j==1) {
                    V3 na=Z*sign,nb=normalize(na-.21f*Y);
                    m.smooth(aa,bb,cc,na,nb,nb,PLASTER,0xe9e0d7);
                    m.smooth(aa,cc,dd,na,nb,na,PLASTER,0xe9e0d7);
                } else m.quad(aa,bb,cc,dd,PLASTER,j==2?0xb09c81:0xe9e0d7);
            }
            if(!i||i==42) for(int j=1;j<4;j++) {
                V3 p=b[0],q=b[j],s=b[j+1];
                if((i==0)==(sign>0)) std::swap(q,s);
                m.tri(p,q,s,PLASTER);
            }
            a=b;
        }
    }
    return m;
}

// Trowel a fresh polygon of lime over an old corner and carry the
// hairline away from the point of bearing. The stepped inner rings
// continue the edges of the new wash back into the backing wall.
Mesh repair(unsigned pattern) {
    Mesh m;
    Rng r(townSeed^pattern*1993);
    V3 c{.14f,.076f,.0006f};
    int n=34;
    V3 last{},low{};
    for(int i=0;i<=n;i++) {
        float a=i*TAU/n;
        float radius=i>0 && i<n?r.range(.66f,1.21f):1.f;
        V3 d{.237f*cosf(a)*radius,.121f*sinf(a)*radius,0};
        V3 p=c+d+Z*r.range(.001f,.0045f),q=c+d*1.05f-Z*.012f;
        if(i) {
            m.tri(c,last,p,PLASTER,WHITE);
            m.quad(last,low,q,p,PLASTER,0xcbb695);
            m.tri(c-Z*.016f,q,low,PLASTER,0xac9279);
        }
        last=p;low=q;
    }
    V3 start{.018f,.024f,.0038f},end{.297f,.514f,.00039f};
    std::vector<geo::Knot> joint;
    for(int j=0;j<=20;j++) {
        float t=j/20.f;
        joint.push_back({mix(start,end,t)+X*r.range(-.017f,.017f),.0034f*(1-t)+.0013f});
    }
    geo::tube(m,joint,MUD_BRICK,5,0x665041);
    return m;
}

struct Hole {
    float x,bottom,w,h;
    Label name;
    float left=0,right=0;
    bool single=false;
};
struct Finish { Mat mat; Tint tint; };
struct Plot {
    housing::Strip row;
    int id;
    Affine f;
    float w,d;
    uint32_t seed;
};

struct Town {
    World& w;
    arch::Kit kit;
    props::Kit goods;
    std::map<int,MeshId> meshes;
    std::vector<Plot> plots;
    std::array<int,5> classes{};
    std::map<std::string,int> anchors,views;
    int trained=0,porches=0,benches=0,kitchens=0;
    bool audit=std::getenv("POLIS_HOUSES_BED")!=nullptr;
    explicit Town(World& world):w(world),kit(world.s),goods(world.s){}

    template<class Make> MeshId mesh(int key,Make make) {
        auto [it,fresh]=meshes.try_emplace(key,0);
        if(fresh) it->second=w.s.addMesh("houses",make());
        return it->second;
    }
    void place(Label label,MeshId id,Affine pose,Tint col=WHITE,Mat mat=INHERIT) {
        w.s.place(id,pose,mat,col,{},label);
    }
    void block(Label label,Affine f,V3 p,V3 size,Mat mat,Tint col=WHITE,float bevel=.007f) {
        if(mincomp(size)<=0) throw std::logic_error("nonpositive block in "+std::string(label));
        // Keep bevels in proportion to the short section of each member.
        V3 ref;
        int key=0;
        for(int i=0;i<3;i++) {
            int count=std::clamp(int(roundf(sqrtf(size[i]/std::max(.001f,bevel)))),2,60);
            key=(key<<6)|count;
            ref[i]=count*count*.003f;
        }
        if(!bevel) {ref=V3(1);key=0;}
        auto id=mesh(key,[=]{
            Mesh m;
            geo::block(m,{},ref,LIMESTONE,bevel?.003f:0);
            return m;
        });
        place(label,id,turn(f,p)*scale(size/ref),col,mat);
    }
    void timber(Label label,Affine f,V3 a,V3 b,float width,float height,Tint col=WHITE,Mat mat=WOOD) {
        V3 y=normalize(b-a),up=std::abs(y.y)>.96f?Z:Y,x=normalize(cross(y,up));
        block(label,f*Affine{x,y,cross(x,y),(a+b)*.5f},{},
              {width,length(b-a),height},mat,col,.005f);
    }
    void course(Rng& r,Label t,Affine f,Kind k,float l,float h,float d,Tint c=WHITE) {
        float nominal=k==Rubble?.523f:k==Flag?.664f:k==Tread?1.13f:.862f;
        int count=std::max(1,int(roundf(l*r.range(.86f,1.13f)/nominal)));
        int sections=(count+4)/5;
        float a=0;
        for(int i=0;i<sections;i++) {
            int n=count/sections+(i<count%sections);
            float b=i+1==sections?l:((i+1)*l/sections+r.range(-.25f,.25f));
            int pattern=r.index(10);
            auto id=mesh(300000+1000*k+100*n+pattern,[&] {return stones(k,n,pattern);});
            place(t,id,turn(f,{a,0,0})*scale({b-a,h,d}),shade(c,r.range(.91f,1.f)));
            a=b;
        }
    }
    // Local X along the wall, origin at the outside lower left arris.
    void masonry(Rng& r,Label t,Affine f,float l,float h,float d,Kind k=Rubble,Tint c=WHITE) {
        if(l<.03f||h<.04f) return;
        block(t,f,{.5f*l,.5f*h,-.5f*d},{l-.01f,h-.006f,d-.065f},MUD_BRICK,0x928877,.003f);
        int rows=std::max(1,int(roundf(h/(k==Rubble?.264f:.344f))));
        float a=0;
        for(int i=1;i<=rows;i++) {
            float b=i==rows?h:h*(i+r.range(-.14f,.14f))/rows;
            course(r,t,turn(f,{0,a,-d}),k,l,b-a,d,shade(c,mix(.78f,1,b/h)));
            a=b;
        }
    }
    void cap(Rng& r,Affine f,float l,float y,float d=thick) {
        block(border,f,{.5f*l,y+.026f,-.5f*d},{l,.068f,d+.016f},MUD_BRICK,0xb4aaa2);
        course(r,border,turn(f,{0,y+.038f,-d-.037f}),Kerb,l,.134f,d+.074f,0xdfcebf);
    }
    void wall(Rng&,Affine,float,float,Finish,float,std::vector<Hole>,Tint);
    void shadeVine(Rng&,Affine,float,float,int);
    void scatter(Rng& r,Affine f,float span,float chance=.92f) {
        int n=std::max(1,int(roundf(span/1.16f)));
        for(int i=0;i<n;i++) if(r.chance(chance)) {
            int variant=r.index(34);
            auto id=mesh(410000+variant,[&]{return gravel(variant);});
            place(heap,id,turn(f,{i*span/n,0,0})*scale({span/n,r.range(.67f,1.31f),r.range(.54f,1.31f)}));
        }
    }
    void anchor(Affine f,const std::string& tag,V3 p,float yaw=0) {
        V3 facing=vector(f,rotY(yaw).z);
        w.anchors.push_back({tag,point(f,p),atan2f(facing.x,facing.z)});
        anchors[tag]++;
    }
    void prop(Rng& r,Affine f,V3 p,Item i,Label label,float yaw=0,float k=1) {
        goods.place(i,turn(f,p)*rotY(yaw)*scale(k),label,r.next());
    }
    void view(std::string name,Affine f,V3 eye,V3 aim,float vfov,int light=1) {
        w.view("houses-"+name,point(f,eye),point(f,aim),vfov,light);
    }
    void house(const Plot&);
    void furnish(Rng&,Affine,float,float,float,bool,bool);
    void loft(Rng&,Affine,float,float,float,float,float,Tint,bool);
    void run();
    void neighbourhood(int,housing::Strip);
    void street(Rng&,Affine,float,float,Label,bool=false);
    void stairs(Rng&,Affine,float,float,float,int,Label,float=0,bool=false);
    void approach();
    void gates();
    void cameras();
};

// A hole cuts through the backing as well as the surface coat. Carry
// the corner coats to the jamb locally, with no false joints above the
// head or below a sill. A fitted stone base underlies the mudbrick.
void Town::wall(Rng& r,Affine f,float l,float h,Finish wash,float base,
                std::vector<Hole> holes,Tint wood) {
    std::sort(holes.begin(),holes.end(),[](Hole a,Hole b){return a.x<b.x;});
    auto lime=[&](float a,float b,float y,float top,int ends) {
        if(b-a<.001f||top-y<.001f) return;
        auto id=mesh(320000+ends,[&] {
            Mesh m;
            // Longitudinal plaster strips share boundary vertices at
            // openings. Round only the exposed ends of the actual wall.
            float low=ends&1?.006f:0,high=ends&2?.006f:0;
            std::vector<V3> outline{{low,0,0},{1-high,0,0}};
            if(high) outline.push_back({1,0,-.018f});
            if(high) outline.push_back({1,0,-thick+.018f});
            outline.push_back({1-high,0,-thick}); outline.push_back({low,0,-thick});
            if(low) outline.push_back({0,0,-thick+.018f});
            if(low) outline.push_back({0,0,-.018f});
            V3 c{.5f,0,-.5f*thick};
            for(size_t i=0;i<outline.size();i++) {
                V3 p=outline[i],q=outline[(i+1)%outline.size()];
                m.quad(p,q,q+Y,p+Y,PLASTER);
                m.tri(c,q,p,PLASTER); m.tri(c+Y,p+Y,q+Y,PLASTER);
            }
            return m;
        });
        place(mortar,id,turn(f,{a,y,0})*scale({b-a,top-y,1}),wash.tint,wash.mat);
    };
    auto pier=[&](float a,float b,float top,int ends) {
        if(b-a<.02f) return;
        if(base>.01f) {
            masonry(r,stone,turn(f,{a,-.055f,.007f}),b-a,base+.055f,thick+.014f);
            int n=std::max(1,int(roundf((b-a)/2.1f)));
            for(int i=0;i<n;i++) {
                unsigned variant=r.index(30);
                auto id=mesh(330000+variant,[&]{return apron(variant);});
                place(mortar,id,turn(f,{mix(a,b,float(i)/n),base,-thick*.5f})*
                      scale({(b-a)/n,1,1}),wash.tint,wash.mat);
            }
        }
        lime(a,b,base,top,ends);
    };
    float x=0;
    for(auto hole:holes) {
        float a=hole.x-hole.w*.5f,b=hole.x+hole.w*.5f,t=hole.bottom+hole.h;
        if(a<x || b>l || t>h) {
            std::fprintf(stderr,"bad opening %.3f..%.3f t%.3f, space %.3f..%.3f h%.3f\n",a,b,t,x,l,h);
            throw std::logic_error("residential opening exceeds wall");
        }
        pier(x,a,h,x==0?1:0);
        if(hole.bottom>0) pier(a,b,hole.bottom,0);
        lime(a,b,t,h,0);
        Affine pos=turn(f,{hole.x,hole.bottom,0});
        arch::Opening o{hole.w,hole.h,thick,hole.left,hole.right,hole.single,r.next(),wood};
        if(hole.name==grate) {x=b; continue;}
        if(hole.bottom>0) {
            kit.window(pos,hole.name,o);
            // Seat on the flat inner sill, clear of both the rail stop
            // and the outward shutter swing. The flame faces the lane.
            if(hole.left>0) anchor(pos,"lamp-window",{0,clamp(.045f*hole.h,.047f,.092f),-.239f});
        }
        else kit.door(pos,hole.name,o);
        if(r.chance(.56f) && b+.39f<l && t+.235f<h) {
            int variant=r.index(24);
            auto id=mesh(340000+variant,[&] {return repair(variant);});
            float s=std::min(1.f,(h-t-.018f)/.54f);
            place(patch,id,turn(f,{b+.034f,t+.004f,0})*scale({r.range(.68f,1.19f),s,1}),
                  shade(wash.tint,r.range(.77f,1.22f)),wash.mat);
        }
        x=b;
    }
    pier(x,l,h,x==0?3:2);
}

// A tread carries several walking flags. The strip of exposed bed along
// either side is an open watercourse with a low cheek of its own. Do
// not cap the crossings. They have the full usable width of the lane.
void Town::stairs(Rng& r,Affine f,float width,float run,float drop,int steps,Label label,
                  float bottom,bool edges) {
    float going=run/steps,rise=drop/steps;
    float side=edges?(width>6?.325f:.185f):0;
    float wall=.51f*side;
    Path path{"steps",{},width-side*2-.032f};
    Rng debris(townSeed+int(17*width+242*run));
    bool publicWay=label!=stair;
    for(int i=0;i<steps;i++) {
        float y=-rise*i;
        float z=going*i;
        Affine start=turn(f,{0,y,z});
        float support=bottom<0?bottom-y:-.87f;
        if(publicWay) {
            float lo=1000,hi=-1000;
            for(float u:{0.f,.25f,.5f,.75f,1.f}) for(float v:{.015f,.99f}) {
                V3 p=point(start,{width*u,0,going*v});
                float h=ground(p.x,p.z)-p.y;
                lo=std::min(lo,h); hi=std::max(hi,h);
            }
            support=std::min(-.48f,lo-.17f);
            if(audit&&hi>.002f)
                std::fprintf(stderr,"street grade Δ=%.3f m at %.2f %.2f, y%.3f\n",hi,start.p.x,start.p.z,start.p.y);
        }
        float h=std::min(.29f,std::max(.192f,rise+.041f));
        if(support<-.19f) {
            block(label,start,{width*.5f,.5f*(support-.108f),going*.5f},
                  {width-.048f,-support-.108f,going+.005f},MUD_BRICK,0x99877a,.004f);
            if(support<-.46f) for(int s:{-1,1}) {
                Affine face=s<0?leftSide({0,support,0}):rightSide({width,support,going});
                masonry(r,label,start*face,going,-support-.142f,.164f,Block,0xb0a397);
            }
        }
        course(r,label,turn(start,{side,-h,0}),Tread,width-2*side,h,going,0xeeeadf);
        if(going>.385f&&width<12) {
            scatter(debris,start*rightSide({side+.024f,.001f,going}),going,.38f);
            scatter(debris,start*leftSide({width-side-.024f,.001f,0}),going,.38f);
        }
        if(edges) for(int s:{-1,1}) {
            float x=s<0?0:width-side,kerb=s<0?0:width-wall;
            course(r,grate,turn(start,{x,-h-.023f,0}),Flag,side,h-.047f,going,0x8c8575);
            course(r,label,turn(start,{kerb,-h,0}),Kerb,wall,h+.066f,going,0xb8a993);
        }
        path.points.push_back(point(start,{width*.5f,0,going*.47f}));
    }
    if(publicWay) {
        w.paths.push_back(std::move(path));
        V3 a=f.p,b=point(f,{width,0,run});
        w.occupy(std::min(a.x,b.x),std::min(a.z,b.z),std::max(a.x,b.x),std::max(a.z,b.z));
    }
}

void Town::street(Rng& r,Affine f,float width,float depth,Label t,bool paved) {
    V3 a=f.p,b=point(f,{width,0,depth});
    w.occupy(std::min(a.x,b.x),std::min(a.z,b.z),std::max(a.x,b.x),std::max(a.z,b.z));
    // Compacted gravel, irregular paving repairs and a narrow, continuous
    // line of stones at both thresholds. A paved landing uses larger flags.
    float low=0;
    for(int j=0;j<=int(width);j++)
        for(float v:{0.f,.5f,1.f}) {
            V3 p=point(f,{float(j),0,depth*v});
            float y=ground(p.x,p.z)-p.y;
            low=std::min(low,y);
            if(audit&&y>.012f)
                std::fprintf(stderr,"lane grade Δ=%.3f m at %.2f %.2f y%.3f\n",y,p.x,p.z,p.y);
        }
    low=std::min(-.54f,low-.24f);
    block(t,f,{.5f*width,.5f*(low-.018f),.5f*depth},{width-.01f,-low-.018f,depth-.018f},
          SOIL,0xc4b5a9,.005f);
    if(low<-.80f) {
        masonry(r,t,turn(f,{0,low,depth}),width,-low-.077f,.20f,Block);
        masonry(r,t,f*leftSide({0,low,0}),depth,-low-.077f,.21f);
        masonry(r,t,f*rightSide({width,low,depth}),depth,-low-.077f,.21f);
    }
    int rows=paved?std::max(1,int(roundf(depth/.595f))):5;
    float z=0;
    for(int k=0;k<rows;k++) {
        float end=depth*(k+1)/rows;
        float edge=paved?.14f:.096f;
        if(!paved && k>0 && k+1<rows) {
            float pos=0;
            while(pos<width-.005f) {
                float stop=std::min(width,pos+r.range(1.3f,4.8f));
                if(width-stop<.45f) stop=width;
                if(r.chance(.41f)) {
                    course(r,t,turn(f,{pos,-edge,z}),Flag,stop-pos,edge,end-z,0xc8b7a2);
                } else {
                    block(t,f,{.5f*(pos+stop),-.056f,.5f*(z+end)},{stop-pos,.112f,end-z},SOIL,
                          shade(0xfff4d8,r.range(.944f,1.f)),.0004f);
                }
                pos=stop;
            }
        } else course(r,t,turn(f,{0,-edge,z}),Flag,width,edge,end-z,paved?0xeee6d8:0xc7b39e);
        z=end;
    }
    if(t==paving||t==roadside) {
        scatter(r,turn(f,{0,-.001f,.019f}),width,.93f);
        scatter(r,f*back({width,.001f,depth-.002f}),width,.85f);
        w.paths.push_back({"lane",{point(f,{0,0,depth*.5f}),point(f,{width,0,depth*.5f})},depth-.16f});
    } else {
        w.paths.push_back({"lane",{point(f,{width*.5f,0,0}),point(f,{width*.5f,0,depth})},width-.1f});
    }
}

// The four market flights fall away from the agora threshold. The three
// long rests also receive the cross streets. The short approach inside
// the gate is gentler and has neither side furniture nor kerbs.
void Town::approach() {
    Rng r(townSeed^0x4641);
    float z=82,y=15;
    auto down=[&](float end,float top,int n,bool edge=true) {
        stairs(r,at(-14.5f,y,z),9,end-z,y-top,n,gate,0,edge);
        if(edge) for(int s:{-1,1}) {
            // The adjacent platform is cut away for a narrow runnel.
            // Headers and long coping stones rest on its outer bank.
            for(int i=0;i<n;i+=2) {
                float u=mix(z,end,float(i)/n),v=mix(z,end,float(std::min(i+2,n))/n);
                float start=mix(y,top,float(i)/n),base=start-1.19f;
                float x=-10+s*4.50f;
                Affine cheek=s<0?rightSide({x,base,v}):leftSide({x,base,u});
                masonry(r,gate,cheek,v-u,start-base+.153f,.512f,Block,0xbeb59d);
                course(r,gate,turn(cheek,{0,start-base+.14f,-.555f}),Kerb,v-u,.168f,.587f,0xe3d3b9);
            }
        }
        z=end;
        y=top;
    };
    auto rest=[&](float end) {
        street(r,at(-14.5f,y,z),9,end-z,gate,true);
        for(float x:{-16.f,-5.5f}) {
            street(r,at(x,y,z),1.5f,end-z,paving,true);
            for(int s:{-1,1}) {
                float a=s<0?z:end;
                Affine cheek=s<0?back({x+1.5f,y-.656f,a}):at(x,y-.656f,a);
                masonry(r,gate,cheek,1.5f,.552f,.226f,Block);
            }
        }
        z=end;
    };
    down(93.5f,12.18f,18);rest(95.5f);
    down(107,8.82f,20);rest(109);
    down(120.5f,5.45f,20);rest(122.5f);
    down(132,2.5f,18);down(135.82f,1.5f,7,false);
    street(r,at(-14.5f,1.5f,z),9,136-z,gate,true);
    // Beyond the workshop rows there is a last, open staircase to the
    // sea. Keep it below the ray to the square sail beyond the basin.
    stairs(r,at(100,24.85f,0),4,4,24.85f-(24-4*4.f/14),12,flight,0,false);
    street(r,at(100,4,124),4,.72f,flight,true);
    stairs(r,at(100,4,124.72f),4,8.58f,1.599f,10,flight,0,false);
    stairs(r,at(100,2.401f,133.3f),4,2.57f,.901f,5,flight,0,false);
    street(r,at(100,1.50f,135.87f),4,.13f,flight,true);
}

void Town::gates() {
    Rng r(townSeed^0x8421);
    auto across=[&](float a,float b) {
        street(r,at(a,17.84f,46.4f),b-a,3.2f,roadside,true);
    };
    // Worn ramps let loaded carts off the unpaved road at both gates.
    // Recess the first stones in a bank that fades into the actual
    // road surface at the open end and meets the full 3.2 m street.
    auto ramp=[&](float x,float end) {
        float run=fabsf(x-end);
        Affine f=(x<end?rightSide({x,17.5f,49.6f}):leftSide({x,17.5f,46.4f}));
        constexpr int nx=65,nz=46;
        std::vector<V3> grid;
        Path path{"lane",{},3.20f};
        for(int j=0;j<nz;j++) {
            float t=j/float(nz-1);
            for(int i=0;i<nx;i++) {
                float u=(32-i)*.05f;
                V3 p=point(f,{u+1.6f,0,t*run});
                float bed=ground(p.x,p.z)-17.5f;
                float rut=std::abs(u)-.692f+.026f*sinf(8*t+u);
                float rough=(r.range(-.004f,.004f)+.012f*sinf(15*u+4*t)*cosf(11*t)
                           -.024f*expf(-64*rut*rut))*sinf(PI*t);
                float rise=.34f*t+rough;
                float y=std::max(rise,bed+.003f*std::min(1.f,t*18));
                if(i==32&&j%3==0) path.points.push_back(p+Y*y);
                grid.push_back({1.6f+u,y,t*run});
            }
        }
        Mesh m;
        geo::sheet(m,nx,nz,grid,.049f,SOIL,0xffecd4);
        place(roadside,w.s.addMesh("houses.gateway",std::move(m)),f);
        Affine incline=f*Affine{X,Y,Z+Y*(.34f/run),{}};
        block(roadside,incline,{1.60f,-.298f,run*.5f},{3.18f,.516f,run},SOIL,0xd7c3a6);
        for(float a:{0.f,2.90f}) for(int j=0;j<7;j++) {
            float z=j*run/7;
            course(r,roadside,turn(incline,{a,-.27f,z}),Kerb,.30f,.301f,run/7,0xd8c8b4);
        }
        scatter(r,incline*rightSide({.289f,0,run}),run);
        scatter(r,incline*leftSide({2.886f,0,0}),run);
        w.paths.push_back(std::move(path));
        w.occupy(std::min(x,end),46.4f,std::max(x,end),49.6f);
    };
    ramp(-195.134f,-191);
    ramp(191.536f,187);
    across(-68,-64.85f);
    stairs(r,rightSide({-64.85f,17.84f,49.6f}),3.2f,4.85f,2.84f,17,roadside);
    stairs(r,leftSide({38.85f,17.84f,46.4f}),3.2f,4.85f,2.84f,17,roadside);
    across(38.85f,61); across(85,86); across(118,119);
    // A southern link around the back of the council house returns to
    // the level square below the private plots. No gates in the stoas.
    for(float x:{-68.f,34.f}) {
        Affine f=x<0?rightSide({x,15.38f,82}):leftSide({41,15.38f,79.75f});
        float extent=x<0?8:7;
        street(r,at(x+(x<0?0:2),15.38f,79.75f),extent-2,2.25f,paving);
        stairs(r,turn(f,{0,0,extent-2}),2.25f,2,.38f,3,roadside);
    }
}

void Town::neighbourhood(int group,housing::Strip row) {
    float l=row.left,h=row.right,z=row.south-row.width(),d=z-row.north;
    float y=row.road();
    Rng streetSeed(townSeed^((group+2)*4459));
    if(row.south==136) {
        stairs(streetSeed,at(l,y,134.94f),h-l,.96f,.60f,4,flight);
        street(streetSeed,at(l,1.5f,135.90f),h-l,.1f,flight,true);
    }
    street(streetSeed,at(l,y,z),h-l,row.south==136?1.44f:row.width(),row.south==49.6f?roadside:paving,
           row.south==49.6f);
    std::vector<std::pair<float,float>> links;
    auto branch=[&](float x,float width=2.65f){links.emplace_back(x,x+width);};
    if(group<4) {branch(-93);branch(-48,3);}
    else if(group<9) branch(-48,3);
    else if(group>=10&&group<=13) branch(-194,2.45f);
    else if(group>=14&&group<=19) {
        branch(-168,2.7f);branch(-125.8f,3.35f);branch(-87,2.5f);
        if(group<=15) {branch(-48,3);branch(1,3);}
    }
    else if(group>=20&&group<=23) branch(-168,2.7f);
    else if(group==24) branch(-125.8f,3.35f);
    else if(group>=25&&group<=28) branch(-48,3);
    else if(group>=29&&group<=33) branch(177.6f,2.4f);
    else if(group==34) {branch(87,3);branch(143);branch(177.6f,2.4f);}
    else if(group>=35&&group<=37) branch(61,2.4f);
    else if(group>=38&&group<=39) branch(61,2.4f);
    else if(group>=40&&group<=44) branch(group>=42?155:143);
    else if(group>=45&&group<=48) {branch(22,2.6f);branch(51,2.4f);}
    else if(group>=49) branch(group>=42?155:143);

    int part=0;
    auto parcels=[&](float start,float stop) {
        float width=stop-start;
        if(width<1) return;
        Rng r(townSeed+345*(group+2)+part*39929); ++part;
        int count=std::max(1,int(roundf(width/(group<14?14.2f:13.45f))));
        if(group>=25&&group<=28 && start<-60) count=2;
        if(group>=45&&group<=48) count=2;
        if(group>=49) count=2;
        if(group==35 || group==36 || group==37) count=2;
        float dx=width/count;
        float x=start;
        for(int i=0;i<count;i++) {
            float offset=clamp((dx-11.6f)*.5f,.06f,1.6f);
            float b=(i+1==count)?stop:start+dx*(i+1)+r.range(-offset,offset);
            bool swap=r.chance(.51f);
            float aY=y+r.range(.103f,.172f);
            V3 p{swap?b:x,aY,row.north};
            Affine pose=translate(p)*scale({swap?-1.f:1.f,1,1});
            w.occupy(x,row.north,b,z);
            plots.push_back({row,int(plots.size()),pose,b-x,d,r.next()});
            x=b;
        }
    };
    for(auto [a,b]:links) {
        parcels(l,a);
        float rise=(row.north==82&&a>=-60&&a<=34?15:housing::street(row.north))-y;
        stairs(streetSeed,at(a,y+rise,row.north),b-a,d,rise,int(ceilf(rise/.174f)),flight,0,true);
        l=b;
    }
    parcels(l,h);
}

// A trestle with shouldered legs and a wedged stretcher. On the couch
// the bearer is laced in two directions and takes a rolled wool mattress.
Mesh trestle(bool bed,int pattern) {
    Mesh m;
    Rng r(6201+pattern);
    float half=bed?.92f:.72f,leg=bed?.294f:.591f;
    float d=bed?.38f:.31f;
    auto member=[&](V3 a,V3 b,float w,float h) {
        geo::beam(m,a,b,w,h,WOOD,.005f,shade(0xe1c2a6,r.range(.70f,1.12f)));
    };
    for(int i:{-1,1}) {
        float x=i*half;
        for(int j:{-1,1}) {
            float z=d*j;
            member({x,.003f,z},{x,leg+.026f,z},.073f,.086f);
            geo::post(m,{x,leg-.036f,z-.059f},{x,leg-.036f,z+.059f},
                      .008f,.008f,DARK_WOOD,8);
        }
        member({x,.127f,-d-.073f},{x,.127f,d+.073f},.058f,.07f);
        member({x,leg,-d-.052f},{x,leg,d+.052f},.092f,.079f);
        member({-half,leg,i*d},{half,leg,i*d},.072f,.078f);
        geo::block(m,{x+i*.064f,.137f,0},{.016f,.123f,.035f},DARK_WOOD,.003f);
    }
    member({-half-.09f,.129f,0},{half+.09f,.129f,0},.06f,.065f);
    if(!bed) {
        for(int j=0;j<4;j++) {
            float z=(j-1.5f)*.189f;
            member({-.824f,.654f,z},{.824f,.654f,z},.188f,.051f);
            for(float i:{-half,half}) geo::post(m,{i,.58f,z},{i,.681f,z},.009f,.009f,DARK_WOOD,8);
        }
    } else {
        for(int i=0;i<18;i++) {
            float x=(i-8.5f)*.098f;
            geo::rope(m,{x,.332f,-d},{x,.332f,d},.011f,.023f,ROPE,7,6);
        }
        for(int i=0;i<6;i++) {
            float z=(i-2.5f)*.124f;
            geo::rope(m,{-half,.335f,z},{half,.335f,z},.013f,.024f,ROPE,17,6);
        }
        for(int i=0;i<10;i++) {
            float x=(i-4.5f)*.175f,y=r.range(.372f,.395f);
            geo::ellipsoid(m,{x,y,0},{.153f,.079f,.398f},FABRIC,16,8,0xc39d76);
        }
        std::vector<V3> cloth;
        for(int j=0;j<=24;j++) for(int i=0;i<=24;i++) {
            float x=.909f*(1-i/12.f),z=.409f*(j/12.f-1);
            float y=.474f+.008f*sinf(x*37+z*2)+.009f*cosf(z*22+3*x)
                  -.12f*std::pow(std::abs(z)/.409f,9.f)-.031f*std::pow(std::abs(x)/.909f,16.f);
            cloth.push_back({x,y,z});
        }
        geo::sheet(m,25,25,cloth,.012f,FABRIC,pattern%2?0x884535:0x9d8456);
        geo::ellipsoid(m,{.698f,.526f,0},{.216f,.084f,.352f},FABRIC,24,12,0xdac1a3);
    }
    return m;
}

Mesh bracket() {
    Mesh m;
    geo::block(m,{0,-.054f,.017f},{.109f,.26f,.035f},WOOD,.004f,0x987a64);
    geo::block(m,{0,0,.039f},{.062f,.111f,.009f},BRONZE,.003f);
    for(float y:{.038f,-.036f,-.131f}) {
        geo::post(m,{0,y,-.049f},{0,y,.051f},.006f,.007f,BRONZE,10);
        geo::ellipsoid(m,{0,y,.051f},{.012f,.012f,.006f},BRONZE,12,6);
    }
    geo::post(m,{0,0,-.11f},{0,0,.085f},.011f,.008f,BRONZE,10);
    std::vector<geo::Knot> ring;
    for(int j=0;j<18;j++) {
        float t=j*TAU/18;
        ring.push_back({{0,.031f*sinf(t),.108f+.031f*cosf(t)},.0065f});
    }
    ring.push_back(ring.front());geo::tube(m,ring,BRONZE,9);
    return m;
}

Mesh ringwork(bool fire,bool water,int pattern) {
    Rng r(18000+pattern);
    Mesh m;
    float radius=water?.48f:fire?.48f:.835f;
    float h=water?.585f:.225f;
    // Bed radius follows the inscribed stone face, clear of the chamfers.
    geo::lathe(m,{},{{-.068f,radius-.029f},{.063f,radius-.022f},{h-.036f,radius-.026f},
        {h-.036f,radius-.195f},{.04f,radius-.186f},{.04f,.019f}},
        MUD_BRICK,36,0x78604d);
    int n=fire?11:water?12:19;
    int rows=water?3:1;
    for(int j=0;j<rows;j++) for(int i=0;i<n;i++) {
        float a=(i+.5f*(j%2))*TAU/n,x=radius-.089f;
        float s=sinf(PI/n),c=cosf(PI/n),d=radius-.21f;
        float y=h*(j+1)/rows+r.range(-.004f,.005f);
        Mesh brick;
        float e=x+.115f;
        geo::slab(brick,{-e*s,y,e*c},{e*s,y,e*c},{d*s,y,d*c},{-d*s,y,d*c},
                  h/rows+.008f,LIMESTONE,.019f,shade(fire?0xb6a290:0xddcabc,r.range(.6f,1.f)));
        geo::append(m,brick,rotY(a));
    }
    if(fire) {
        geo::ellipsoid(m,{0,.066f,0},{.287f,.043f,.284f},SOIL,20,8,0x383739);
        // Lay split sticks crosswise on ash. Expose a core of lighter
        // wood and short, broken ends at the old branch collars.
        for(int j=0;j<8;j++) {
            int layer=j/3;
            float y=layer==0?.124f:layer==1?.178f:.223f;
            float rad=layer==0?.032f:layer==1?.028f:.022f;
            float slide=(j%3-(layer==2?.5f:1.f))*.112f+r.range(-.011f,.011f);
            V3 u=layer==1?X:Z,v=layer==1?Z:X;
            V3 a=Y*y+v*slide-u*r.range(.147f,.184f);
            V3 b=Y*y+v*(slide+r.range(-.027f,.027f))+u*r.range(.146f,.177f);
            geo::post(m,a,b,rad,rad*.92f,BARK,11,.004f,shade(0x706052,r.range(.42f,1.f)));
            geo::post(m,b-u*.004f,b+u*.001f,rad*.74f,rad*.67f,WOOD,9,.0007f,0x695744);
            if(j>1 && r.chance(.73f)) {
                V3 root=mix(a,b,.76f);
                V3 tip=root+u*.046f+Y*.037f+v*.016f;
                geo::post(m,root,tip,rad*.57f,rad*.27f,BARK,8,.002f,0x625247);
            }
        }
        for(int j=0;j<48;j++) {
            float a=r.range(0,TAU),d=r.range(.123f,.244f);
            V3 c{d*cosf(a),.066f+.042f*sqrtf(1-d*d/.079f),d*sinf(a)};
            geo::ellipsoid(m,c,{r.range(.008f,.019f),.008f,.009f},SOIL,7,4,
                r.chance(.67f)?0x221f23:0xaca3a0);
        }
    } else if(water) {
        geo::lathe(m,{},{{.032f,.247f},{.377f,.267f},{.378f,.21f}},WATER,36);
        geo::lathe(m,{},{{.539f,.501f},{.565f,.546f},{.648f,.546f},
                       {.659f,.532f},{.659f,.257f},{.647f,.243f},{.565f,.243f},
                       {.539f,.264f},{.539f,.501f}},LIMESTONE,40,0xdbccba);
    } else {
        geo::ellipsoid(m,{0,.089f,0},{.72f,.11f,.72f},SOIL,32,12,0x705239);
    }
    return m;
}

void Town::furnish(Rng& r,Affine f,float width,float depth,float split,bool high,bool vaulted) {
    auto stand=[&](V3 p,bool bed) {
        int v=r.index(5);
        auto id=mesh(350000+(bed?100:0)+v,[&]{return trestle(bed,v);});
        place(bed?sleep:stool,id,turn(f,p));
    };
    float tx=split+.5f*(width-split),tz=depth*.44f;
    stand({tx,0,tz},false);
    prop(r,f,{tx-.46f,.6795f,tz+.05f},Item::Jug,pottery,r.range(-1,1));
    prop(r,f,{tx+.18f,.6795f,tz},Item::Bowl,bowl,r.range(-.4f,.4f));
    if(high||vaulted) prop(r,f,{tx+.53f,.6795f,tz+.103f},Item::Bowl,bowl,r.unit(),.79f);
    stand({split*.5f,0,1.135f},true);
    for(int i=0;i<(high?2:3);i++) {
        prop(r,f,{width-.82f,0,.94f+i*.558f},i==0?Item::Hydria:Item::Jar,
             i==0?water:pottery,r.range(-2,1),r.range(.89f,1.1f));
    }
}

// The loft is reached from the high terrace. Two hewn stringers bear on
// a single sunk footstone and on a twin beam at the stair head. Each tread
// seats on the two individually pinned saddles. The beam receives the
// ends of the floor joists over the entire gallery.
void Town::loft(Rng& r,Affine f,float w,float d,float g,float h,float head,Tint wood,bool reverse) {
    float edge=d+g;
    auto rail=[&](V3 a,V3 b,int count) {
        V3 shift=Y*.823f;
        timber(deck,f,a+shift,b+shift,.072f,.078f,wood);
        timber(deck,f,a+shift*.51f,b+shift*.51f,.046f,.058f,wood);
        for(int i=0;i<=count;i++) {
            V3 p=mix(a,b,float(i)/count);
            timber(deck,f,p-Y*.093f,p+shift,.078f,.083f,wood);
        }
    };
    int n=int(ceilf(w/.56f));
    for(int i=0;i<=n;i++) {
        float x=mix(.173f,w-.173f,float(i)/n),end=x<head-.13f?edge+.037f:d-.038f;
        timber(deck,f,{x,h-.142f,.14f},{x,h-.142f,end},.141f,.207f,wood);
    }
    auto floor=[&](float a,float b,float end) {
        int strips=int(ceilf((end-.27f)/.222f));
        for(int j=0;j<strips;j++) {
            float z=mix(.27f,end,(j+.5f)/strips);
            int bays=std::max(1,int(ceilf((b-a)/3.9f)));
            float start=a;
            for(int k=1;k<=bays;k++) {
                float x=k==bays?b:mix(.173f,w-.173f,roundf((mix(a,b,float(k)/bays)-.173f)/(w-.346f)*n)/n);
                timber(deck,f,{start,h-.023f,z},{x,h-.023f,z},(end-.27f)/strips-.002f,.046f,
                       shade(wood,r.range(.73f,1.3f)));
                start=x;
            }
        }
    };
    floor(.26f,head,edge);floor(head,w-.26f,d-.12f);
    timber(deck,f,{head-.098f,h-.151f,d-.19f},{head-.098f,h-.151f,edge},.197f,.233f,wood);
    // The handrail turns just at the open stair, returning into the wall.
    float front=edge-.071f;
    rail({.33f,h,front},{head-.09f,h,front},int(ceilf(head/1.42f)));
    rail({.33f,h,d+.06f},{.33f,h,front-.076f},1);
    int risers=17;
    float rise=h/risers,going=3.77f/(risers-1);
    float a=d+.155f,b=edge-.075f;
    float foot=head+3.77f;
    float span=b-a;
    course(r,stair,turn(f,{foot-going,-.03f,a-.05f}),Kerb,going+.175f,rise+.03f,span+.1f);
    auto treads=mesh(360001,[]{
        Mesh m;
        for(int i=0;i<2;i++) {
            geo::block(m,{i*.131f-.0655f,-.033f,0},{.129f,.066f,1},WOOD,.006f,
                       i?0xcca982:0xe0c4a5);
            for(float s:{-.425f,.425f})
                geo::post(m,{i*.131f-.0655f,-.091f,s},{i*.131f-.0655f,.002f,s},.008f,.008f,
                          DARK_WOOD,8);
        }
        Mesh result;
        geo::append(result,m,rotX(.5f*PI)); return result;
    });
    auto seat=mesh(360002,[]{
        Mesh m;
        geo::slab(m,{-.111f,-.142f,.061f},{.111f,-.295f,.061f},
                    {.111f,-.060f,.061f},{-.111f,-.060f,.061f},.122f,WOOD,.004f,0xcaa981);
        geo::post(m,{.027f,-.153f,-.072f},{.027f,-.153f,.072f},.013f,.012f,DARK_WOOD,9);
        return m;
    });
    for(float s:{a+.075f*span,b-.075f*span}) {
        timber(stair,f,{foot-.193f,.105f,s},{head-.02f,h-.25f,s},.133f,.207f,wood);
    }
    for(int i=1;i<risers-1;i++) {
        float x=foot-(i+.5f)*going,y=rise*(i+1);
        auto plank=turn(f,{x,y,(a+b)*.5f})*scale({going/.239f,1,span});
        place(stair,treads,plank*rotX(-.5f*PI),shade(wood,r.range(.88f,1.1f)));
        for(float s:{a+.075f*span,b-.075f*span}) {
            place(stair,seat,turn(f,{x,y,s})*scale({going/.239f,rise/.172f,1}),wood);
        }
    }
    rail({head,h,front},{foot-.212f,rise,front},3);
    (void)reverse;
}

// A fruiting cane, trained across a single crosspiece. Branches of the
// petiole follow the five major lobes into a turned, serrated margin.
Mesh foliage(int variant) {
    Mesh m;
    Rng r(townSeed+variant*701);
    auto origin=[&](float x) {
        return V3{x,.035f*sinf(7*x+variant),.039f*sinf(4*x+variant)};
    };
    std::vector<geo::Knot> branch;
    for(int i=0;i<=16;i++) branch.push_back({origin(i*.131f),.019f-.00085f*i});
    geo::tube(m,branch,BARK,8);
    for(int i=0;i<29;i++) {
        float x=i*.071f;
        V3 a=origin(x);
        float side=i%2?1.f:-1.f;
        V3 b=a+V3{r.range(-.069f,.077f),r.range(.022f,.111f),side*r.range(.023f,.115f)};
        V3 c=b+V3{r.range(-.09f,.09f),r.range(.006f,.062f),side*r.range(.036f,.15f)};
        geo::tube(m,{{a,.004f},{b,.0031f},{c,.0021f}},LEAF,5,0x9b9a56);
        Mesh leaf;
        std::vector<V3> nodes;
        constexpr int n=44;
        float size=r.range(.115f,.192f),bend=r.range(-.38f,.12f);
        Tint color=tint({r.range(.49f,.965f),r.range(.63f,1.f),r.range(.319f,.72f)});
        auto cut=[&](float u,float k) {
            float l=k*size*(1-.294f*fabsf(u)+.133f*cosf(u*6.79f));
            return V3{l*sinf(u),l*(k*bend+.194f*std::abs(sinf(u*3.35f))),l*cosf(u)};
        };
        for(int j=4;j>=0;j--) for(int i=0;i<=n;i++) {
            float u=4.47f*(i/float(n)-.5f);
            float k=j?.25f*j:.023f;
            if(j==4) k*=r.range(.954f,1.078f)*(i%2?.887f:1);
            nodes.push_back(cut(u,k));
        }
        geo::sheet(leaf,n+1,5,nodes,.00104f,LEAF,color);
        for(int j=-2;j<=2;j++) {
            float u=j*.91f;
            geo::tube(leaf,{{{},.00161f},{cut(u,.39f),.00117f},{cut(u,.775f),.00043f}},
                      LEAF,4,0xf6ec9d);
        }
        geo::append(m,leaf,translate(c)*rotY((side>0?0:PI)+r.range(-.98f,.98f))*
                    rotX(r.range(-.53f,.914f))*rotZ(r.range(-.55f,.596f)));
    }
    // Two little self-coiling tendrils chase the next support.
    for(float x:{.47f,1.65f}) {
        std::vector<geo::Knot> curl;
        V3 a=origin(x);
        curl.push_back({a,.0023f});curl.push_back({a+V3{.012f,0,.054f},.0018f});
        for(int i=0;i<28;i++) {
            float t=i*.562f;
            curl.push_back({a+V3{.010f*cosf(t),.0095f*sinf(t),.058f+i*.0031f},.00151f});
        }
        geo::tube(m,curl,LEAF,5);
    }
    return m;
}

Mesh grapes(int v) {
    Rng r(townSeed^v);
    Mesh m;
    V3 top{0,-.095f,0};
    geo::tube(m,{{{},.004f},{top,.0027f},{top-Y*.11f,.0016f}},BARK,6);
    for(int j=0;j<6;j++) {
        int n=9-j;
        V3 c=top-Y*(j*.021f);
        for(int i=0;i<n;i++) {
            float a=TAU*(i+.5f*(j%2))/n+.17f*v;
            V3 p=c+V3{cosf(a),0,sinf(a)}*(.00413f*n)+Y*r.range(-.004f,.004f);
            geo::post(m,c,p,.0021f,.0018f,BARK,5);
            float s=r.range(.0113f,.0139f);
            geo::ellipsoid(m,p,{s,s*1.122f,s},PIGMENT,10,6,
                shade(v%4?0x150f24:0x492b38,r.range(.58f,1.225f)));
        }
    }
    return m;
}

void Town::shadeVine(Rng& r,Affine f,float a,float b,int plotId) {
    float span=b-a, y=2.178f;
    constexpr float west=.601f,east=2.565f;
    for(float x:{west,east}) {
        for(float z:{a,b}) kit.post(turn(f,{x,0,z})*rotY(.5f*PI),trellis,
            {y,.133f,z==a?.427f:0.f,z==a?0.f:.427f,r.next(),0xcdb497});
        timber(trellis,f,{x,y+.067f,a-.182f},{x,y+.067f,b+.182f},.165f,.134f,0xb39a81);
        if(span>4.6f)
            kit.post(turn(f,{x,0,.5f*(a+b)})*rotY(.5f*PI),trellis,
                     {y,.133f,.407f,.407f,r.next(),0xbfa782});
    }
    auto trunk=mesh(400001,[] {
        Mesh m;
        geo::tube(m,{{{-.131f,-.03f,.132f},.069f},{{-.096f,.32f,.148f},.061f},
                     {{.069f,.731f,.116f},.046f},{{.152f,1.27f,-.012f},.051f},
                     {{.075f,1.81f,-.117f},.045f},{{.108f,2.13f,-.055f},.043f},
                     {{.14f,2.42f,.05f},.038f},{{.07f,2.479f,.145f},.036f}},BARK,10);
        for(float h:{.719f,1.76f}) {
            float sign=h<1?1.f:-1.f;
            float off=h<1?0:.017f;
            std::vector<geo::Knot> rope;
            constexpr V3 run[]={{.102f,0,.029f},{.067f,0,-.067f},{.057f,0,-.071f},
                {-.061f,0,-.071f},{-.071f,0,-.06f},{-.071f,0,.061f},{-.062f,0,.071f},
                {.044f,0,.161f},{.065f,0,.167f},{.092f,0,.161f},{.111f,0,.141f},{.120f,0,.114f}};
            int j=0;
            for(int k=0;k<3;k++) for(auto p:run) {
                if(p.z>.08f) {p.x+=off;p.z-=off*.63f;}
                rope.push_back({{p.x,h+.001f*j++,p.z*sign},.0056f});
            }
            rope.push_back({{.10f,h+.034f,.03f*sign},.0056f});
            rope.push_back({{.118f,h+.015f,.027f*sign},.0056f});
            rope.push_back({{.108f,h-.014f,.036f*sign},.0056f});
            rope.push_back({{.089f,h-.013f,.014f*sign},.0056f});
            rope.push_back({{.107f,h+.018f,.009f*sign},.0056f});
            rope.push_back({{.139f,h+.003f,.036f*sign},.0056f});
            rope.push_back({{.146f,h-.048f,.042f*sign},.005f});
            geo::tube(m,rope,ROPE,7);
        }
        return m;
    });
    place(grape,trunk,turn(f,{west,0,a}));
    auto stock=mesh(400002,[] {
        Mesh m;
        geo::tube(m,{{{0,0,0},.035f},{{.036f,-.012f,.267f},.034f},
                     {{.018f,.009f,.668f},.022f},{{.008f,-.008f,1.f},.013f}},BARK,11);
        return m;
    });
    place(grape,stock,turn(f,{west+.07f,2.478f,a+.096f})*scale({1,1,span+.034f}));
    int n=int(ceilf(span/.388f));
    bool detail=views["bunch"]==0 && f.p.z>48;
    for(int i=0;i<=n;i++) {
        float z=mix(a+.097f,b,float(i)/n);
        timber(trellis,f,{west-.174f,2.355f,z},{east+.217f,2.355f,z},.093f,.09f,0xc7ac87);
        auto knot=mesh(400003,[]{
            Mesh m;
            for(int s:{-1,1}) {
                std::vector<geo::Knot> rope;
                constexpr V3 turn[]={{.089f,-.106f,.064f},{.089f,-.072f,.057f},
                    {.089f,.088f,.053f},{.086f,.109f,.044f},{.08f,.114f,.032f},
                    {-.077f,.114f,-.031f},{-.084f,.107f,-.046f},{-.089f,.091f,-.055f},
                    {-.089f,-.097f,-.056f},{-.081f,-.119f,-.046f},{-.062f,-.121f,-.036f},
                    {.062f,-.121f,.049f},{.081f,-.117f,.061f}};
                for(int k=0;k<2;k++) for(auto p:turn) {
                    p.z*=s;p.x*=1+.14f*k;
                    p.y+=s*.005f;
                    rope.push_back({p,.0056f});
                }
                rope.push_back({{.104f,-.118f,.064f*s},.0056f});
                rope.push_back({{.104f,-.139f,.072f*s},.0053f});
                rope.push_back({{.081f,-.141f,.045f*s},.0053f});
                geo::tube(m,rope,ROPE,7);
            }
            geo::post(m,{.026f,-.113f,.023f},{.026f,.127f,.023f},.008f,.008f,DARK_WOOD,9);
            return m;
        });
        for(float x:{west,east}) place(trellis,knot,turn(f,{x,2.292f,z}));
        int v=r.index(13);
        auto growth=mesh(401000+v,[&]{return foliage(v);});
        auto inlet=mesh(403000+v,[&]{
            Mesh m;
            V3 p{0,.035f*sinf(v),.039f*sinf(v)};
            geo::tube(m,{{{.037f,0,.028f},.021f},{p,.019f},{p+X*.031f,.016f}},BARK,9);
            return m;
        });
        place(grape,inlet,turn(f,{west+.056f,2.477f,z}));
        place(grape,growth,turn(f,{west+.056f,2.477f,z}),
              tint({r.range(.63f,1.f),r.range(.77f,1.f),r.range(.594f,1.f)}));
        if(i%2 || r.chance(.46f)) {
            int k=r.index(9); float x=r.range(.34f,1.635f);
            V3 pos{west+.056f+x,2.477f+.035f*sinf(7*x+v),z+.039f*sinf(4*x+v)};
            auto id=mesh(402000+k,[&]{return grapes(k);});
            auto shoot=mesh(404000,[]{
                Mesh m;
                geo::tube(m,{{{},.0051f},{{.011f,.014f,.069f},.0048f},
                    {{.005f,.008f,.12f},.0044f},{{0,-.024f,.164f},.0038f}},BARK,8);
                return m;
            });
            place(crop,shoot,turn(f,pos));
            pos+=V3{0,-.021f,.164f};
            place(crop,id,turn(f,pos)*scale(r.range(.884f,1.272f)));
            if(detail && i>=n/2 && i<=n-2) {
                detail=false; views["bunch"]=plotId;
                view("bunch-face",f,pos+V3{.441f,-.426f,.211f},pos-Y*.14f,37);
                view("bunch-oblique",f,pos+V3{.984f,-.466f,.628f},pos-Y*.097f,43);
                view("bunch-join",f,pos+V3{.254f,-.262f,.074f},pos-Y*.024f-Z*.04f,31);
                view("bunch-detail",f,pos+V3{-.244f,-.277f,.13f},pos-Y*.158f,30);
            }
        }
    }
}

void Town::house(const Plot& p) {
    Rng r(p.seed);
    Rng site(townSeed^p.seed);
    const bool dense=p.row.north>=82, inland=p.row.south<0;
    auto finish=[&](bool green) {
        float value=r.range(.74f,1.12f);
        Tint c=tint({value,value*r.range(.79f,1.09f),value*r.range(.63f,1.09f)});
        if(green) return Finish{OCHRE,shade(c,1.04f)};
        return Finish{PLASTER,c};
    };
    Finish house=finish(r.chance(.106f)),face=r.chance(.521f)?finish(r.chance(.139f)):house;
    Tint timberTint=shade(0xe2c5a3,r.range(.76f,1.17f));
    Tint clay=tint({r.range(.41f,.96f),r.range(.79f,1.04f),r.range(.79f,1.f)});
    auto window=[&](float x,float y,float width,float height,bool small=false) {
        bool shut=r.chance(.55f);
        return Hole{x,y,width,height,shutter,shut?0:r.range(.44f,1.53f),
                    shut?0:r.range(.081f,1.54f),small};
    };
    auto doorway=[&](float x,float width,Label label,bool open) {
        return Hole{x,0,width,2.31f,label,open?r.range(1.28f,1.56f):0,
                    open?r.range(.83f,1.54f):0,width<1.19f};
    };
    float left=r.range(.375f,.49f),right=r.range(.37f,.475f);
    float width=p.w-left-right;
    float north=r.range(.38f,.56f);
    // Street fronts are set out from the neighbouring party break,
    // not a common cadastral line. Carry the same alignment down to
    // the actual landing and threshold. The road kerb remains straight.
    float drift=site.range(-1,1)*std::min({1.86f,p.d-10.33f,p.w*.133f});
    float skew=drift/p.w,shift=std::max(0.f,-drift);
    Affine lot=p.f*Affine{X+skew*Z,Y,Z,Z*shift};
    float front=p.d-std::abs(drift)-r.range(.274f,.443f);
    float drop=p.row.rise()*site.range(.908f,1.172f);
    float sillH=r.range(.423f,.719f);
    float split=width*r.range(.394f,.488f);
    float depth=clamp(p.d*r.range(.302f,.471f),3.59f,5.67f);
    float veranda=r.range(1.37f,1.66f);
    if(front-north-depth-veranda<4.26f) depth=front-north-veranda-4.26f;
    float eave=north+depth,edge=eave+veranda;
    float clear=std::max(6.59f,width-r.range(3.26f,4.34f));
    float wing=width-clear;
    float start=edge+r.range(.29f,.44f),wingDepth=front-start;
    float gateX=clear-r.range(1.51f,1.89f);
    bool tall=r.chance(inland?.41f:dense?.492f:.346f);
    bool annex=tall&&site.chance(.648f);
    bool crossRoof=(annex||width<14.8f) && r.chance(annex?.67f:.37f);
    bool shadeCourt=tall || r.chance(.65f);
    bool transverse=wingDepth>4.64f && r.chance(.48f);
    bool gateOpen=r.chance(.63f);
    float a=clamp(clear*.49f+r.range(-.318f,.42f),3.52f,
                  std::min(clear-2.78f,width-5.96f));
    float stepWidth=r.range(1.19f,1.41f);
    float upper=tall?r.range(2.90f,3.16f):0;
    float height=tall?r.range(2.49f,3.09f):shadeCourt?r.range(3.465f,3.92f):r.range(2.6f,3.61f);
    float wingHeight=r.range(2.47f,3.61f),gateHeight=r.range(2.43f,2.82f);
    float top=upper+height;
    float head=width-4.54f; // loft stair head
    int family=annex?4:tall?3:crossRoof?2:shadeCourt?1:0;
    ++classes[family];
    Affine f=turn(lot,{left,0,0});
    Affine high=turn(f,{0,drop,north});
    const char* type=annex?"return":tall?"upper":crossRoof?"cross":shadeCourt?"porch":"open";
    if(audit) std::fprintf(stderr,
        "plot %03d %s X=%.2f y=%.2f z=%.2f facing %.0f width=%.2f depth=%.2f terrace=%.2f\n",
        p.id,type,f.p.x,f.p.y,f.p.z,f.x.x,width,p.d,drop);

    // A few centimetres of packed floor on a sunken bed. The rear
    // chamber's pad follows the excavation, retaining fill below the
    // landing. Alternate courses turn in under the cheeks of the stairs.
    float low=0;
    for(float x:{0.f,.5f*p.w,p.w}) for(float z:{0.f,edge,p.d}) {
        V3 q=point(p.f,{x,0,z});
        low=std::min(low,ground(q.x,q.z)-p.f.p.y-.185f);
    }
    low=std::min(-.58f,low);
    block(revet,p.f,{p.w*.5f,low*.5f-.032f,p.d*.5f},
          {p.w-.024f,-low-.064f,p.d-.024f},SOIL,0x8f806f,.01f);
    block(revet,p.f,{p.w*.5f,-.051f,p.d*.5f},
          {p.w-.018f,.102f,p.d-.018f},SOIL,0xf9efde,.004f);
    masonry(r,revet,turn(p.f,{0,low,p.d}),p.w,-low-.081f,.262f,Block);
    for(int sign:{-1,1}) {
        Affine side=sign<0?leftSide({.005f,low,0}):rightSide({p.w-.005f,low,p.d});
        masonry(r,revet,p.f*side,p.d,-low-.069f,.217f,Rubble);
    }
    block(revet,lot,{p.w*.5f,.5f*drop-.085f,edge*.5f},
          {p.w-.084f,drop+.147f,edge-.06f},MUD_BRICK,0xaca499,.005f);
    block(revet,lot,{p.w*.5f,drop-.085f,depth*.5f+north*.5f},
          {p.w-.017f,.17f,eave},SOIL,0xdcd3bf,.004f);
    // A wedge of fill closes the gap on the uphill side.
    Mesh returnBed;
    geo::slab(returnBed,{.02f,drop-.003f,shift+.126f},
              {p.w-.02f,drop-.003f,shift+drift+.126f},{p.w-.02f,drop-.003f,.006f},
              {.02f,drop-.003f,.006f},drop+.122f,MUD_BRICK,.008f,0xc7bbaa);
    place(revet,w.s.addMesh("houses.terrace",std::move(returnBed)),p.f);
    for(int sign:{-1,1}) {
        float d=edge+shift+(sign<0?0:drift);
        Affine side=sign<0?leftSide({.014f,-.075f,0}):rightSide({p.w-.014f,-.075f,d});
        masonry(r,revet,p.f*side,d,drop-.02f,.235f,Rubble);
    }
    masonry(r,revet,turn(lot,{0,-.061f,edge}),p.w,drop-.047f,.297f,Rubble);
    masonry(r,revet,p.f*back({p.w,-.315f,0}),p.w,drop+.212f,.26f,Block);
    int rows=3;
    for(int j=0;j<rows;j++)
        course(r,landing,turn(lot,{0,drop-.137f,eave+j*veranda/rows}),
               Flag,p.w,.137f,veranda/rows,0xd4c4aa);
    int steps=int(ceilf(drop/.174f));
    float going=std::min(.392f,(front-edge-1.21f)/steps);
    stairs(r,turn(f,{a-.5f*stepWidth,drop,edge}),stepWidth,going*steps,
           drop,steps,stair,-drop-.127f);

    // A pair of rooms with independent outer access around a shared
    // spine wall. Its lintelled opening also allows internal circulation.
    float doorA=std::min(split-1.f,2.77f);
    float doorB=tall?split+1.085f:mix(split,width,.52f);
    float highSill=std::max(1.36f,housing::street(p.row.north)-high.p.y+.812f);
    float crown=annex?head+site.range(-.12f,.42f):width;
    bool lit=false;
    auto level=[&](float y,float h,bool up) {
        Affine foot=turn(high,{0,y,0});
        std::vector<Hole> apertures,outer,west,east;
        if(up) {
            apertures.push_back(window(1.43f,1.13f,.894f,1.04f));
            if(p.id>=116 && apertures.front().left>1.0f && !views["window"]) {
                views["window"]=p.id;
                auto frontWindow=turn(foot,{1.43f,1.13f,depth});
                view("window-face",frontWindow,{.12f,.46f,1.976f},{0,.48f,0},46);
                view("window-oblique",frontWindow,{.843f,.73f,-1.586f},{0,.54f,-.12f},48);
                view("window-join",frontWindow,{-.222f,.22f,.761f},{-.422f,.133f,0},36);
                view("window-detail",frontWindow,{-.345f,.211f,.352f},{-.466f,.074f,.038f},34);
            }
            apertures.push_back(doorway(head-1.13f,1.11f,sill,r.chance(.76f)));
            if(!annex) apertures.push_back(window(width-2.33f,1.22f,1.02f,.98f));
            if(head>6.39f) apertures.push_back(window(head-3.34f,1.27f,.68f,.84f,true));
        } else {
            apertures={doorway(doorA,1.217f,sill,r.chance(.72f))};
            if(!tall) apertures.push_back(doorway(doorB,1.17f,sill,r.chance(.59f)));
            if(!tall) lit=apertures[0].left>0&&apertures[1].left>0;
            if(!tall) apertures.push_back(window(width-.977f,1.32f,.67f,.861f,true));
            if(!tall && doorB-doorA>4.28f) apertures.push_back(window(split+1.038f,1.29f,.759f,.916f));
        }
        float span=up?crown:width;
        float bottom=up?1.25f:highSill;
        if(bottom+.829f<h) {
            outer.push_back(window(span*.273f,bottom,.753f,.746f,true));
            outer.push_back(window(span*.755f,bottom,.782f,.765f));
            if(r.chance(.79f)) west.push_back(window(depth*.39f,bottom,.713f,.758f,true));
            if(r.chance(.76f)) east.push_back(window(depth*.39f,bottom,.736f,.743f,true));
        }
        float base=up?0:sillH;
        wall(r,turn(foot,{0,0,depth}),span,h,house,base,apertures,timberTint);
        wall(r,foot*back({span,0,0}),span,h,house,base,outer,timberTint);
        wall(r,foot*leftSide({0,0,thick}),depth-2*thick,h,house,base,west,timberTint);
        if(annex&&up) east.clear();
        wall(r,foot*rightSide({span,0,depth-thick}),depth-2*thick,h,house,base,east,timberTint);
        if(annex&&up) {
            place(sleep,mesh(350103,[]{return trestle(true,3);}),turn(foot,{span*.5f,0,1.22f}));
            prop(r,foot,{.801f,0,1.41f},Item::Jug,pottery);
            return;
        }
        wall(r,foot*rightSide({split+.18f,0,depth-thick}),depth-2*thick,h,
             house,up?0:.334f,{doorway(depth*.40f,1.036f,sill,true)},timberTint);
        furnish(r,foot,width,depth,split,up,crossRoof);
    };
    level(0,tall?upper:height,false);
    if(tall) {
        // Locate the upper door in one chamber, clear of the partition.
        if(std::abs(head-1.13f-split)<.847f) split=head-1.13f+1.049f;
        level(upper,height,true);
        loft(r,high,width,depth,veranda,upper,head,timberTint,f.x.x<0);
    }
    Affine crest=turn(high,{crown*.5f,top,depth*.5f});
    float pitch=crossRoof?r.range(.208f,.258f):r.range(.246f,.408f);
    if(crossRoof) crest=crest*rotY(PI*.5f);
    kit.roof(crest,crossRoof?altRoof:roof,{crossRoof?depth:crown,crossRoof?crown:depth,
             pitch,r.range(.269f,.331f),false,house.mat,.294f,-1,r.next(),clay,timberTint,house.tint});
    if(annex) {
        float reach=width-crown, fall=site.range(.229f,.312f), ledger=upper+reach*fall;
        timber(lean,high,{crown+.1f,ledger-.082f,.018f},{crown+.1f,ledger-.082f,depth-.018f},
               .201f,.164f,timberTint);
        for(int j=0;j<=3;j++) {
            float z=mix(.19f,depth-.19f,j/3.f);
            timber(lean,high,{crown-.24f,ledger-.132f,z},{crown+.24f,ledger-.132f,z},
                   .131f,.137f,timberTint);
        }
        kit.roof(turn(high,{crown+.5f*reach,upper,.5f*depth})*rotY(PI*.5f),lean,
            {depth,reach,fall,.265f,true,house.mat,.153f,0,r.next(),
             shade(clay,r.range(.68f,.95f)),timberTint,house.tint});
    }

    // The open porch is optional. The deeper loft has a timber balcony
    // in its place. The stair below ends BETWEEN the two middle posts.
    float postZ=edge-.12f,first=1.42f;
    float last=tall?head-.136f:width-.24f;
    float beamTop=tall?upper-.24f:height-.734f-.249f*veranda;
    std::vector<float> posts;
    if(shadeCourt) {
        posts.push_back(first);
        float end=std::min(last,a+1.21f);
        posts.push_back(end);
        int more=int(ceilf((last-end)/3.23f));
        if(last-end<1.f) {posts.back()=last;more=0;}
        for(int i=1;i<=more;i++) posts.push_back(mix(end,last,float(i)/more));
        if(end-first>3.69f) posts.insert(posts.begin()+1,a-1.24f);
        float h=beamTop-.185f;
        timber(landing,f,{.03f,h+drop+.0925f,postZ},{last+.226f,h+drop+.0925f,postZ},
               .242f,.185f,timberTint);
        for(size_t j=0;j<posts.size();j++) {
            float x=posts[j];
            kit.post(turn(f,{x,drop,postZ}),landing,
                     {h,.177f,.565f,j+1==posts.size()?0.f:.565f,r.next(),timberTint});
        }
        if(!tall) {
            timber(cover,f,{.031f,drop+height-.829f,eave+.088f},
                 {width-.031f,drop+height-.829f,eave+.088f},.21f,.19f,timberTint);
            for(int i=0;i<=int(width/1.62f);i++) {
                float x=mix(.237f,width-.237f,float(i)/int(width/1.62f));
                timber(cover,f,{x,drop+height-.859f,eave-.182f},
                               {x,drop+height-.859f,eave+.229f},.128f,.123f,timberTint);
            }
            kit.roof(turn(f,{width*.5f,drop+beamTop,eave+veranda*.5f}),cover,
                     {width,veranda,.249f,.233f,true,INHERIT,.204f,0,
                      r.next(),shade(clay,.926f),timberTint,house.tint});
        }
    }

    // A separately fired tiled wing turns the corner of the court.
    // The inner leaf opens against a clear side wall, leaving the outer
    // plastered screen and the offset door unobstructed.
    float wx=clear+wing*.5f,midZ=.5f*(start+front);
    wall(r,turn(f,{clear,0,front}),wing,wingHeight,face,sillH,
         {window(wing*.5f,r.range(1.23f,1.45f),r.range(.74f,.995f),.921f)},timberTint);
    wall(r,f*back({width,0,start}),wing,wingHeight,face,sillH,{},timberTint);
    wall(r,f*leftSide({clear,0,start+thick}),wingDepth-.72f,wingHeight,face,sillH,
         {doorway(.5f*wingDepth-.36f,1.187f,sill,true)},timberTint);
    wall(r,f*rightSide({width,0,front-thick}),wingDepth-.72f,wingHeight,face,sillH,
         {window(wingDepth*.49f-.36f,1.49f,.674f,.674f,true)},timberTint);
    kit.roof(turn(f,{wx,wingHeight,midZ})*rotY(transverse?0.f:PI*.5f),sheds,
             {transverse?wing:wingDepth,transverse?wingDepth:wing,r.range(.26f,.396f),
              .255f,false,face.mat,.228f,-1,r.next(),shade(clay,r.range(.799f,1.24f)),timberTint,face.tint});
    prop(r,f,{width-.856f,0,start+1},Item::Jar,pottery,r.unit(),1.05f);
    prop(r,f,{width-.781f,0,start+1.57f},Item::Jar,pottery,r.unit(),.84f);
    prop(r,f,{width-.902f,0,front-.966f},Item::Hydria,water,r.unit());
    auto side=f*leftSide({0,0,edge});
    float sideH=r.range(1.86f,2.32f);
    wall(r,side,front-edge-thick,sideH,face,sillH,{},timberTint);
    cap(r,side,front-edge-thick,sideH);
    for(int s:{-1,1}) {
        Affine cheek=s<0?f*leftSide({0,drop,eave}):f*rightSide({width,drop,edge});
        float highWall=s<0?r.range(1.20f,1.57f):.89f;
        wall(r,cheek,veranda,highWall,house,.37f,{},timberTint);
        cap(r,cheek,veranda,highWall);
    }
    bool covered=site.chance(dense?.57f:.39f);
    if(covered) gateHeight=site.range(2.83f,3.015f);
    wall(r,turn(f,{0,0,front}),clear,gateHeight,face,sillH,
         {{.90f,0,.28f,.216f,grate},doorway(gateX,r.range(1.29f,1.516f),entry,gateOpen)},timberTint);
    cap(r,turn(f,{0,0,front}),clear,gateHeight);
    if(covered) {++porches;
        // Two housed knees carry the projecting lintel of the street
        // shelter. A through pin locks each end of the cross bearer.
        float span=site.range(2.19f,2.56f),reach=site.range(.776f,1.01f);
        float high=gateHeight+.157f,low=high-.274f*reach;
        for(int sign:{-1,1}) {
            float x=gateX+sign*.946f;
            timber(lintel,f,{x,low-.716f,front+.041f},{x,low-.137f,front+.041f},
                   .143f,.109f,timberTint);
            timber(lintel,f,{x,low-.231f,front-.263f},{x,low-.231f,front+reach+.068f},
                   .149f,.142f,timberTint);
            timber(lintel,f,{x,low-.663f,front+.039f},{x,low-.262f,front+reach-.054f},
                   .112f,.096f,timberTint);
            auto pin=mesh(413000,[]{
                Mesh m;
                geo::post(m,{0,-.185f,0},{0,.163f,0},.014f,.010f,DARK_WOOD,10);
                geo::block(m,{0,.145f,.011f},{.023f,.012f,.073f},WOOD,.003f);
                return m;
            });
            place(lintel,pin,turn(f,{x,low-.15f,front+reach-.108f}));
        }
        timber(lintel,f,{gateX-.5f*span,low-.08f,front+reach-.10f},
               {gateX+.5f*span,low-.08f,front+reach-.10f},.214f,.16f,timberTint);
        timber(lintel,f,{gateX-.5f*span,high-.075f,front+.082f},
               {gateX+.5f*span,high-.075f,front+.082f},.239f,.15f,timberTint);
        for(float dx:{-.838f,.838f}) {
            timber(lintel,f,{gateX+dx,high-.096f,front-.242f},
                {gateX+dx,high-.096f,front+.218f},.108f,.125f,timberTint);
        }
        kit.roof(turn(f,{gateX,low,front+.5f*reach}),lintel,
              {span,reach,.274f,.228f,true,INHERIT,.199f,.166f,site.next(),
               shade(clay,.869f),timberTint,face.tint});
    }
    // Hand-cut drain: a slotted throat and a projecting spout return
    // water outside the house. Leave the central chase open underneath.
    auto spout=mesh(368000,[]{
        Mesh m;
        geo::block(m,{0,.015f,-.165f},{.276f,.043f,.86f},LIMESTONE,.008f,0x908371);
        for(float sign:{-1,1}) geo::block(m,{sign*.112f,.073f,-.168f},
                                          {.054f,.133f,.837f},LIMESTONE,.007f,0xc3ac90);
        geo::block(m,{0,.178f,-.10f},{.286f,.083f,.39f},LIMESTONE,.007f,0xd3bba7);
        for(float z:{-.56f,-.497f,-.434f,-.371f}) geo::post(m,{-.124f,.14f,z},{.124f,.14f,z},
                                                .01f,.01f,BRONZE,8);
        return m;
    });
    place(grate,spout,turn(f,{.9f,0,front}));
    float opening=p.d-front-.002f-shift-skew*(gateX+left)-fabsf(skew);
    course(r,entry,turn(f,{gateX-.918f,-.111f,front+.002f}),Tread,1.836f,.139f,
           std::min(.72f,opening));
    float shelfX=gateX-1.94f;
    float room=p.d-front-shift-skew*(left+shelfX)-.72f*fabsf(skew);
    bool seat=room>.417f && site.chance(.784f);
    if(seat) {++benches;
        masonry(site,doorstep,turn(f,{shelfX-.614f,-.044f,front+.382f}),1.228f,
                .359f,.367f,Rubble,0xb8a48b);
        int cut=site.index(10);
        auto slab=mesh(304100+cut,[&]{return stones(Kerb,1,cut);});
        place(doorstep,slab,turn(f,{shelfX-.706f,.307f,front+.004f})*scale({1.412f,.112f,.427f}));
        prop(site,f,{shelfX-.357f,.419f,front+.238f},Item::Jar,pottery,site.range(-1,1),.91f);
        prop(site,f,{shelfX+.019f,.419f,front+.186f},Item::Jug,pottery,.431f);
        if(site.chance(.58f))
            prop(site,f,{shelfX+.364f,.419f,front+.216f},Item::Bowl,bowl,2,.855f);
    }
    scatter(site,turn(f,{.226f,0,front+.009f}),gateX-1.4f);
    scatter(site,turn(f,{clear+.107f,0,front+.018f}),wing-.17f);
    scatter(site,f*back({clear-.067f,0,front-thick-.01f}),clear-.39f);
    scatter(site,turn(f,{.382f,0,edge+.014f}),a-stepWidth*.57f-.41f);
    scatter(site,turn(f,{a+stepWidth*.51f,0,edge+.009f}),clear-a-stepWidth*.58f);

    // Three different uses of the watered corner. The warm fire is open
    // to the sky. The cistern receives a lifting jar. In other courts a
    // young tree grows out of a ring of renewed soil and a stone bed.
    float centre=.5f*(edge+front)-.08f;
    V3 focus{1.68f,0,centre};
    int use=r.index(100);
    bool fire=use<10,tree=use>=10&&use<38,draw=use>=41&&use<73;
    bool washing=!tree&&!draw&&!fire&&shadeCourt&&r.chance(.52f);
    if(tree||draw||fire) {
        int variant=r.index(8);
        auto rim=mesh(370000+(tree?0:draw?100:200)+variant,[&]{return ringwork(fire,draw,variant);});
        place(tree?planters:draw?well:kitchen,rim,turn(f,focus)*rotY(r.range(-.3f,.3f)));
        if(tree) anchor(f,"tree-court",focus+Y*.199f);
        if(fire) anchor(f,"hearth",focus+Y*.235f);
        if(draw) {
            float yaw=r.range(-1,1);
            V3 base=focus+V3{.772f,0,.451f};
            prop(r,f,base,Item::Hydria,water,yaw);
            if(p.id>=116 && !views["water"]) {
                views["water"]=p.id;
                auto hydria=turn(f,base)*rotY(yaw);
                view("water-face",hydria,{.172f,.458f,1.022f},{0,.257f,0},38);
                view("water-oblique",hydria,{.783f,.525f,-.308f},{0,.254f,0},46);
                view("water-join",hydria,{.342f,.074f,.291f},{.058f,.032f,0},33);
                view("water-detail",hydria,{.411f,.396f,.23f},{.227f,.263f,.013f},34);
            }
        }
    } else if(washing) {
        auto hook=mesh(380000,bracket);
        float y=2.298f;
        V3 p0{first,y,postZ+.086f},p1{first,y,front-thick};
        place(wash,hook,turn(f,p0)); place(wash,hook,f*back(p1));
        w.paths.push_back({"washing",{point(f,p0+Z*.108f),point(f,p1-Z*.108f)},0});
        anchors["washing"]++;
    }
    bool grown=!washing&&!fire&&!tree&&site.chance(.377f);
    if(grown) {++trained;shadeVine(site,f,edge+.422f,front-.826f,p.id);}
    bool work=!fire&&!draw&&!tree&&site.chance(.804f);
    if(work) {++kitchens;
        int variant=site.index(5);
        auto bench=mesh(350000+variant,[&]{return trestle(false,variant);});
        Affine worktop=turn(f,{1.321f,0,centre})*rotY(.5f*PI);
        place(stool,bench,worktop);
        prop(site,worktop,{-.328f,.6795f,.047f},Item::Figs,fruit,.02f);
        prop(site,worktop,{.191f,.6795f,-.071f},Item::Jug,pottery);
        prop(site,worktop,{.499f,.6795f,.139f},Item::Bowl,bowl,.671f);
        prop(site,worktop,{.236f,0,.612f},Item::Jar,pottery,.937f);
    }
    if(r.chance(.36f)&&!grown) anchor(f,"planter",{2.195f,0,front-1.01f});
    if(r.chance(.081f)) anchor(f,"lamp",{gateX-1.25f,0,front-.729f});
    if(r.chance(.335f)) anchor(f,"person",{gateX+.14f,0,front-1.833f},r.range(1.82f,3.66f));
    if(r.chance(.31f)) prop(r,f,{clear-.799f,0,start+.403f},Item::Jug,pottery,r.range(-1,1));
    if(r.chance(.593f)) prop(r,f,{.717f,drop,eave+.556f},Item::Jar,pottery,r.unit(),.94f);
    // A low wooden guard returns to the wall on either side of the
    // private flight. Never bridge the opening at the stair head.
    if(drop>.872f) {
        auto railing=[&](float a,float b) {
            if(b-a<.45f) return;
            float z=edge-.047f;
            int n=int(ceilf((b-a)/1.69f));
            for(int i=0;i<=n;i++) {
                float x=mix(a,b,float(i)/n);
                bool onPost=false;
                for(float px:posts) if(fabsf(px-x)<.23f) onPost=true;
                if(!onPost)
                    timber(landing,f,{x,drop-.027f,z},{x,drop+.712f,z},.068f,.079f,timberTint);
            }
            for(float y:{.388f,.712f})
                timber(landing,f,{a,drop+y,z},{b,drop+y,z},.065f,.077f,timberTint);
        };
        railing(.234f,a-.5f*stepWidth-.034f);
        railing(a+.5f*stepWidth+.034f,tall?head-.026f:width-.213f);
    }

    // Inspect each frontage, then enter past its fittings. Keep the
    // sampling explicit so that adding another prop cannot move a lens.
    auto selected=[&](std::string name) {
        if(p.id<116 || width<11.23f || views[name]) return false;
        views[name]=p.id; return true;
    };
    auto four=[&](std::string name,V3 e1,V3 t1,float l1,V3 e2,V3 t2,float l2,
                                      V3 e3,V3 t3,float l3,V3 e4,V3 t4,float l4) {
        view(name+"-face",f,e1,t1,l1);
        view(name+"-oblique",f,e2,t2,l2);
        view(name+"-join",f,e3,t3,l3);
        view(name+"-detail",f,e4,t4,l4);
    };
    float half=width*.5f;
    if(selected(type)) {
        four(type,{half,drop+top+6.92f,front+6.16f},{half,drop+1.5f,eave+1.53f},tall?65:55,
             {-.47f,drop+top+5.82f,front+2.7f},{half,drop+1.30f,eave+.63f},tall?67:55,
             {a-.71f,drop+1.05f,front-.696f},{doorA+.76f,drop+1.26f,eave+.04f},58,
             {crown-.669f,drop+top+.67f,eave+1.51f},{crown-.394f,drop+top+.27f,eave-.13f},45);
    }
    if(annex&&selected("annex"))
        four("annex",{width+1.4f,drop+upper+2.832f,eave+4.13f},{crown+.52f,drop+upper+1.04f,eave-1.05f},49,
             {width-1.26f,drop+upper+5.06f,north+.9f},{crown+.87f,drop+upper+.668f,eave-1.92f},65,
             {crown+1.191f,drop+upper+2.401f,eave-.599f},{crown+.228f,drop+upper+1.804f,eave-.421f},54,
             {crown+.349f,drop+upper+.93f,eave+.741f},{crown+.174f,drop+upper+1.241f,eave},36);
    if(covered&&selected("shelter"))
        four("shelter",{gateX,1.631f,front+2.568f},{gateX,1.839f,front+.193f},73,
             {gateX-2.25f,3.797f,front+1.92f},{gateX,gateHeight-.21f,front+.524f},49,
             {gateX+.161f,1.816f,front+.57f},{gateX+.907f,2.551f,front+.134f},42,
             {gateX+1.612f,2.539f,front+1.122f},{gateX+.926f,2.592f,front+.727f},43);
    if(seat&&selected("seat"))
        four("seat",{shelfX,.964f,front+1.651f},{shelfX,.49f,front+.206f},47,
             {shelfX+1.423f,.825f,front+1.123f},{shelfX,.58f,front+.2f},43,
             {shelfX-.638f,.241f,front+.882f},{shelfX-.429f,.328f,front+.34f},41,
             {shelfX+.478f,.873f,front+.736f},{shelfX-.135f,.669f,front+.252f},38);
    if(work&&selected("food"))
        four("food",{3.058f,1.602f,centre},{1.312f,.826f,centre},54,
             {2.524f,1.071f,centre+1.34f},{1.455f,.736f,centre},45,
             {2.014f,.691f,centre+.992f},{1.367f,.641f,centre+.359f},33,
             {1.965f,1.37f,centre+.234f},{1.29f,.914f,centre+.381f},34);
    if(grown&&selected("vine"))
        four("vine",{a+2.461f,2.063f,centre},{1.548f,1.442f,centre},57,
             {1.886f,6.27f,front+.141f},{1.429f,1.57f,centre},58,
             {1.638f,1.981f,edge+.639f},{.637f,2.282f,edge+.501f},38,
             {1.326f,.886f,edge+1.056f},{.674f,.752f,edge+.44f},37);
    if(gateOpen&&selected("door")) {
        four("door",{gateX,1.29f,front+2.2f},{gateX,1.32f,front},67,
             {gateX-3.718f,1.414f,front+2.04f},{gateX,1.07f,front},43,
             {gateX-.602f,.546f,front+.928f},{gateX-.133f,.134f,front-.06f},46,
             {gateX-.14f,1.85f,front+.67f},{gateX+.678f,2.29f,front},34);
    }
    if(!gateOpen&&selected("bolt")) {
        four("bolt",{gateX,1.42f,front+2.24f},{gateX,1.25f,front},61,
             {gateX,1.68f,front-2.37f},{gateX,1.187f,front-.24f},68,
             {gateX-.616f,.876f,front-1.3f},{gateX+.4f,.98f,front-.36f},39,
             {gateX+.04f,1.24f,front+.61f},{gateX+.08f,1.19f,front-.242f},34);
    }
    if(selected("drain")) {
        four("drain",{1.39f,.89f,front+1.79f},{1.37f,.47f,front},45,
             {.827f,.77f,front-1.33f},{.925f,.12f,front-.3f},43,
             {.51f,.267f,front+.712f},{.9f,.114f,front+.048f},31,
             {1.245f,.46f,front-.761f},{.902f,.117f,front-.505f},28);
    }
    if(selected("wing")) {
        four("wing",{clear-3.95f,1.48f,midZ},{clear,1.534f,midZ},57,
             {clear-4.11f,5.62f,front+.615f},{wx,1.83f,midZ},51,
             {wx-2.24f,1.16f,front+1.95f},{wx-.477f,1.643f,front},53,
             {wx-.87f,1.42f,front+1.05f},{wx-.032f,1.661f,front-.059f},42);
        four("repair",{clear-2.728f,2.306f,midZ},{clear,2.213f,midZ+.195f},44,
             {clear-1.283f,2.443f,midZ-.39f},{clear,2.432f,midZ+.687f},33,
             {clear-.446f,2.613f,midZ+.465f},{clear,2.391f,midZ+.689f},34,
             {clear-.224f,2.542f,midZ+.966f},{clear,2.48f,midZ+.736f},38);
    }
    if(!grown&&!washing&&!tree&&selected("coping"))
        four("coping",{4.37f,3.967f,centre},{.196f,sideH-.423f,centre},53,
             {1.047f,sideH+.67f,edge+.097f},{.199f,sideH+.078f,centre},43,
             {1.53f,gateHeight+.526f,front-1.864f},{.191f,sideH+.183f,front-.51f},33,
             {.972f,sideH+.019f,centre+.261f},{.282f,sideH+.076f,centre},28);
    if(lit&&!shadeCourt&&house.mat==PLASTER&&selected("room")) {
        float x=.5f*(split+width),z=north+.44f*depth;
        four("room",{width-1.643f,drop+1.63f,eave-.621f},{x,drop+.63f,z},63,
             {split+.724f,drop+1.21f,north+.656f},{x,drop+.924f,z},59,
             {x-.941f,drop+.52f,z+.765f},{x-.333f,drop+.391f,z+.222f},44,
             {x+.64f,drop+1.254f,z+.709f},{x-.19f,drop+.788f,z},34);
        float sx=.5f*split;
        four("couch",{sx,drop+1.27f,eave-.777f},{sx,drop+.373f,north+1.135f},45,
            {split-.743f,drop+1.06f,north+1.97f},{sx+.18f,drop+.257f,north+1.11f},44,
            {sx+.526f,drop+.144f,north+2.018f},{sx+.788f,drop+.27f,north+1.536f},40,
            {sx-.284f,drop+.906f,north+1.673f},{sx+.494f,drop+.517f,north+1.135f},36);
    }
    if(tall&&selected("loft")) {
        four("loft",{head+2.034f,drop+6.681f,edge+.387f},{head+1.906f,drop+1.478f,postZ-.477f},43,
             {head+3.893f,drop+1.477f,postZ-.172f},{head-.53f,drop+upper+.163f,postZ-.472f},56,
             {head+.55f,drop+1.616f,edge+.722f},{head-.319f,drop+upper-.249f,eave+.96f},44,
             {head+3.982f,drop+.864f,edge-.492f},{head+3.388f,drop+.213f,postZ-.441f},53);
        four("floor",{head-.74f,drop+upper+1.292f,postZ-.422f},{1,drop+upper+.56f,postZ-.618f},53,
             {1,drop+1.251f,postZ-.492f},{head-.366f,drop+upper-.358f,postZ-.287f},51,
             {head-.783f,drop+upper+.571f,edge+1.073f},{head-.099f,drop+upper-.094f,edge-.131f},45,
             {2.88f,drop+1.485f,edge+.748f},{first,drop+beamTop-.329f,postZ},35);
    }
    if(!tall&&shadeCourt&&selected("shade")) {
        four("shade",{a+1.142f,drop+1.361f,front-.663f},{a-.42f,drop+1.731f,eave},52,
             {first+.413f,drop+1.311f,eave+.4f},{width-.326f,drop+1.681f,eave+.881f},58,
             {first+1.642f,drop+1.26f,postZ-.388f},{first+.251f,drop+beamTop,postZ-.446f},48,
             {first+.675f,drop+beamTop+.8f,edge+.377f},{first,drop+height-.032f,eave+.162f},36);
    }
    auto corner=[&](const char* name) {
        if(selected(name)) four(name,{a+.282f,1.68f,centre+.795f},{1.5f,.357f,centre},52,
            {1.06f,2.53f,front-.83f},{1.831f,.202f,centre},43,
            {2.478f,.355f,centre-.928f},{1.617f,.253f,centre},37,
            {2.32f,1.113f,centre+.37f},{1.71f,.228f,centre},39);
    };
    if(draw) corner("cistern");
    if(fire) corner("hearth");
    if(tree) corner("garden");
    if(washing&&selected("line")) {
        four("line",{4.845f,2.72f,centre},{first,2.32f,centre},51,
             {1.141f,1.617f,centre+.455f},{first,2.33f,postZ},47,
             {1.775f,2.524f,front-1.132f},{first,2.302f,front-thick},31,
             {first+.322f,2.314f,postZ+.451f},{first,2.273f,postZ+.111f},30);
    }
}

void Town::cameras() {
    for(int j=0;j<5;j++)for(int i=0;i<4;i++) {
        float x=-150+i*100,z=-120+j*58.f;
        float y=j==0?50:j==1?39:j==2?27:j==3?18:9;
        view("survey-"+std::to_string(j+1)+char('a'+i),{},
             {x,y+86,z+16},{x,y,z},48);
    }
    view("harbour-face",{}, {-9.3f,8.802f,147.3f},{-10,4.6f,132},40);
    view("harbour-oblique",{}, {-.91f,20.1f,138.3f},{-10,5.42f,124.51f},56);
    view("harbour-join",{}, {-10.54f,2.312f,139.46f},{-13.478f,1.61f,135.823f},38);
    view("harbour-detail",{}, {-13.055f,2.342f,136.39f},{-13.604f,1.845f,134.945f},36);
    view("market-face",{}, {-10,3.899f,133.841f},{-10,14.14f,81},28);
    view("market-oblique",{}, {-12,25.28f,125.553f},{-9.26f,9,108},66);
    view("market-join",{}, {-9.559f,16.119f,78.46f},{-13.21f,14.85f,83.553f},43);
    view("market-detail",{}, {-7.377f,13.412f,95.67f},{-5.958f,12.046f,96.593f},39);
    view("steps-face",{}, {-46.5f,7.27f,121.334f},{-46.5f,11.54f,97},54);
    view("steps-oblique",{}, {-47.52f,13.667f,108.763f},{-45.3f,7.361f,112.51f},56);
    view("steps-join",{}, {-47.66f,10.207f,106.253f},{-45.72f,8.667f,109.51f},46);
    view("steps-detail",{}, {-46.884f,7.482f,117.838f},{-47.927f,6.436f,116.947f},39);
    view("lane-face",{}, {-55.064f,10.465f,108.063f},{-45.519f,10.005f,108.22f},60);
    view("lane-oblique",{}, {-45.284f,14.295f,114.76f},{-50.826f,9.942f,108.21f},51);
    view("lane-join",{}, {-44.24f,9.931f,108.67f},{-41.558f,9.171f,106.913f},48);
    view("lane-detail",{}, {-41.04f,9.345f,108.741f},{-41.72f,8.84f,107.11f},39);
    view("gate-face",{}, {-188.64f,19.71f,47.511f},{-201.61f,20.763f,48},53);
    view("gate-oblique",{}, {183.5f,25.084f,45.603f},{194.947f,18.915f,47.675f},53);
    view("gate-join",{}, {-61.29f,17.332f,46.961f},{-68.811f,17.754f,48.784f},43);
    view("gate-detail",{}, {35.691f,17.044f,49.026f},{37.443f,16.92f,47.74f},42);
    view("ramp-face",{}, {-196.812f,19.24f,47.825f},{-192.733f,17.541f,48},47);
    view("ramp-oblique",{}, {189.688f,19.672f,45.36f},{189.237f,17.64f,48.217f},51);
    view("ramp-join",{}, {185.475f,18.662f,47.154f},{187.72f,17.721f,48.44f},41);
    view("ramp-detail",{}, {-193.846f,18.072f,47.86f},{-192.205f,17.751f,47.266f},35);
    view("bed-face",{}, {-15.549f,8.886f,110.291f},{-14.974f,8.768f,109.241f},49);
    view("bed-oblique",{}, {-4.461f,10.718f,104.447f},{-5.213f,9.572f,105.508f},58);
    view("bed-join",{}, {-14.072f,12.248f,96.31f},{-14.517f,12.291f,95.848f},43);
    view("bed-detail",{}, {-15.427f,5.587f,123.436f},{-15.063f,5.588f,123.171f},38);
    view("crossing-face",{}, {84.814f,19.387f,47.916f},{89.547f,17.971f,48.007f},57);
    view("crossing-oblique",{}, {120.175f,19.593f,48.811f},{116.642f,17.763f,48.06f},46);
    view("crossing-join",{}, {117.216f,18.421f,48.112f},{118.222f,17.745f,47.849f},40);
    view("crossing-detail",{}, {86.537f,18.273f,47.683f},{85.913f,17.822f,47.425f},41);
    view("port-face",{}, {102,3.46f,138.24f},{102,5,118},49);
    view("port-oblique",{}, {97,10.814f,125.438f},{101,3.458f,128.61f},54);
    view("port-join",{}, {103.162f,26.12f,-1.956f},{101.412f,23.193f,5.14f},45);
    view("port-detail",{}, {100.432f,5.107f,125.435f},{101.725f,3.947f,123.973f},47);
}
void Town::run() {
    for(int j=0;j<int(std::size(housing::plan));j++) {
        auto n=plots.size();
        auto a=housing::plan[j];
        neighbourhood(j,a);
        if(audit){
            std::fprintf(stderr,"group %d X=%.1f…%.1f Z=%.2f…%.2f: %zu (%zu); W",
                       j,a.left,a.right,a.north,a.south,plots.size()-n,plots.size());
            for(int i=int(n);i<int(plots.size());i++) std::fprintf(stderr," %.1f",plots[i].w);
            std::fprintf(stderr,"\n");
        }
    }
    approach(); gates();
    cameras();
    for(const auto& p:plots) house(p);
    std::fprintf(stderr,"Houses %zu open %d porch %d cross %d upper %d partial %d\n",plots.size(),classes[0],classes[1],classes[2],classes[3],classes[4]);
    if(audit) std::fprintf(stderr,"shaded entrances %d seats %d food benches %d vines %d\n",porches,benches,kitchens,trained);
    if(audit) for(auto& [tag,n]:anchors) std::fprintf(stderr,"%s %d\n",tag.c_str(),n);
    if(audit) for(auto& [name,n]:views) std::fprintf(stderr,"camera %s plot %d\n",name.c_str(),n);
}
void buildHomes(World& w){Town(w).run();}
const WorldModule module{"houses",70,buildHomes};
} // namespace
} // namespace polis
