#include "architecture.hpp"
#include "geom.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace polis::arch {
namespace {

using geo::Rng;
enum Part : uint32_t {
    Stick, Field, Crest, CrestEnd, Bedding, Deck, Rafters, Gable, Foot, Saddle, Knee,
    Sill, Jamb, Lintel, Boards, Rails, Pull, Pivot, Scarf,
    Hinge, BoltSeat, BoltKey, TrussFoot, TrussSeat, Head, Shoulder,
    Coping, Closure, Fascia, Packing, Ledge, Corbel, Shaft, Fillet, Drawpin
};
uint64_t key(Part p,int a=0,int b=0,int c=0) {
    return uint64_t(p)<<48 | uint64_t(a)<<32 | uint64_t(b)<<16 | c;
}
Tint tone(Tint t,float light) { return tint(untint(t)*light); }
Tint blend(Tint a,Tint b) { return tint(untint(a)*untint(b)); }
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};

// Beam sections vary continuously. Keep the source length close to the
// fitted length, so the timber shader keeps the same grain scale.
Affine axial(V3 a,V3 b,V3 guide=Y) {
    V3 y=normalize(b-a);
    if(fabsf(dot(y,guide))>.999f) guide=Z;
    V3 x=normalize(cross(y,guide));
    return {x,y,cross(x,y),(a+b)*.5f};
}
int pieces(float extent,float spacing) {
    return std::max(1,int(std::round(extent/spacing)));
}

void peg(Mesh& m,V3 a,V3 b,float radius,Mat material=DARK_WOOD) {
    geo::post(m,a,b,radius,radius*.94f,material,8,radius*.2f);
}

// Successive closed sections. Average the directions of neighbouring
// strips, independent of the diagonal chosen to split each quad. Keep
// sharp changes of plane at the edges of a cut or a broken corner.
template<size_t N,class Shade>
void skin(Mesh& m,const std::vector<std::array<V3,N>>& rings,Mat mat,Shade shade,
          float crease=.77f) {
    int last=int(rings.size())-1;
    std::vector<std::array<V3,N>> unit(last);
    for(int j=0;j<last;j++) {
        auto& a=rings[j];
        auto& b=rings[j+1];
        for(int i=0;i<int(N);i++) {
            int k=(i+1)%N;
            unit[j][i]=normalize(cross(b[k]-a[i],a[k]-b[i]));
        }
    }
    for(int j=0;j<last;j++) for(int i=0;i<int(N);i++) {
        int k=(i+1)%N;
        auto normal=[&](int t,int s) {
            V3 v{};
            for(int h=std::max(0,t-1);h<=std::min(t,last-1);h++)
                for(int x:{int((s+N-1)%N),s}) {
                    V3 u=unit[h][x];
                    if(dot(u,unit[j][i])>crease) v+=u;
                }
            return normalize(v);
        };
        V3 a=rings[j][i], b=rings[j+1][i], c=rings[j+1][k], d=rings[j][k];
        V3 na=normal(j,i), nb=normal(j+1,i), nc=normal(j+1,k), nd=normal(j,k);
        auto triangle=[&](V3 p,V3 q,V3 r,V3 u,V3 v,V3 w) {
            V3 g=normalize(cross(q-p,r-p));
            m.smooth(p,q,r,dot(g,u)>.25f?u:g,dot(g,v)>.25f?v:g,dot(g,w)>.25f?w:g,
                     mat,shade(j,i));
        };
        if(length2(a-c)<length2(b-d)) {
            triangle(a,b,c,na,nb,nc);
            triangle(a,c,d,na,nc,nd);
        } else {
            triangle(a,b,d,na,nb,nd);
            triangle(b,c,d,nb,nc,nd);
        }
    }
}

// Star-shaped planar ends. The first section winds towards the viewer
// looking along the sweep. Keep the stone seating planes exactly flat.
template<size_t N>
void close(Mesh& m,const std::array<V3,N>& section,V3 centre,Mat mat,bool last,Tint tint=WHITE) {
    for(size_t i=0;i<N;i++) {
        auto a=section[i], b=section[(i+1)%N];
        if(last) std::swap(a,b);
        m.tri(centre,a,b,mat,tint);
    }
}

// Long timbers are hewn along +Y. A changing octagonal section lets
// the bevels widen over a knock and narrow again. On selected faces
// one drying check opens into a V near the end grain.
void hewn(Mesh& m,V3 centre,V3 size,uint32_t seed,float bevel,Tint colour) {
    Rng rng(seed);
    float b=std::min(bevel,mincomp(size)*.15f);
    float span=size.y, end=std::min(.022f,b*.84f/span);
    const float station[]={0,end,.037f,.112f,.287f,.51f,.697f,.858f,.955f,1-end,1};
    std::array<V3,20> lower{},upper{};
    std::array<Tint,20> wood{};
    struct Check { float x,extent,width; bool upper; };
    Check split[4];
    for(auto& c:split)
        c={rng.range(-.41f,.41f),rng.chance(.74f)?rng.range(.09f,.26f):0,
           rng.range(.26f,.67f),rng.chance(.5f)};
    int loss=int(rng.index(4)), knock=rng.chance(.5f)?1:9;
    const V3 tangents[]={X,Z,-X,-Z};
    const V3 normals[]={-Z,X,Z,-X};
    for(int j=0;j<=10;j++) {
        float t=station[j];
        bool endFace=j==0 || j==10;
        V3 mid=centre+Y*((t-.5f)*span);
        for(int side=0;side<4;side++) {
            auto c=split[side];
            V3 u=tangents[side],v=normals[side];
            float width=(side%2?size.z:size.x)*.5f;
            float depth=(side%2?size.x:size.z)*.5f;
            float retreat=b*(endFace?.79f:side%2?rng.range(0,.129f):0);
            float right=b*(endFace?.60f:rng.range(.65f,1.36f));
            float left=b*(endFace?.60f:rng.range(.63f,1.28f));
            if((side==loss || side==(loss+1)%4) && std::abs(j-knock)<2) {
                float bite=b*(j==knock?2.0f:.89f);
                if(side==loss) right+=bite;
                else left+=bite;
            }
            float amount=c.extent?saturate(1-(c.upper?1-t:t)/c.extent):0;
            if(endFace) amount*=.06f;
            float pos=c.x*(width-1.35f*b)+rng.range(-.31f,.31f)*b*amount;
            float mouth=b*(.117f+c.width*amount);
            left=std::min(left,width+pos-retreat-mouth-.0004f);
            right=std::min(right,width-pos-retreat-mouth-.0004f);
            V3 face=mid+v*(depth-retreat);
            int a=5*side;
            upper[a]=face-u*(width-left-retreat);
            upper[a+1]=face+u*(pos-mouth);
            upper[a+2]=face+u*pos-v*(.86f*amount*b);
            upper[a+3]=face+u*(pos+mouth);
            upper[a+4]=face+u*(width-right-retreat);
            wood[a]=wood[a+3]=colour;
            wood[a+1]=wood[a+2]=tone(colour,1-.68f*amount);
            wood[a+4]=tone(colour,rng.range(.78f,1.19f));
        }
        for(int i=0;i<20;i++) {
            int k=(i+1)%20;
            if(j==0) m.tri(mid,upper[i],upper[k],WOOD,tone(colour,.84f));
            else m.quad(lower[i],upper[i],upper[k],lower[k],WOOD,wood[i]);
            if(j==10) m.tri(mid,upper[k],upper[i],WOOD,tone(colour,.84f));
        }
        lower=upper;
    }
}

// Tile moulds in the tangent plane of a roof. X across the course, Z
// downhill; the roll of the next course lands on the neck of this one.
// Include the inside and both end sections, with a worn, bevelled mouth.
constexpr float gauge=.34f, tread=.412f, overlap=.064f;
enum Shape { Pan, Cover, Ridge };
struct Profile { V3 top,under,normal; };

void tile(Mesh& m,V3 origin,Shape kind,Rng& rng,Tint colour) {
    const bool pan=kind==Pan, ridge=kind==Ridge;
    const int n=ridge?14:10;
    float front=tread+rng.range(-.011f,.005f), warp=rng.range(-.0043f,.0043f);
    float thickness=(ridge?.024f:.018f)*rng.range(.95f,1.07f);
    float rise=pan?.0175f:ridge?.026f:.024f;
    float lip=rng.range(.0022f,.0040f);
    float radius=(ridge?.173f:.086f)*rng.range(.99f,1.01f);
    float depth=(ridge?.146f:.090f)*rng.range(.985f,1.015f);
    auto section=[&](int row,float u) {
        float z=row==0?-overlap:(row==1?front-lip:front);
        float t=(z+overlap)/(tread+overlap);
        V3 normal;
        float x,h;
        if(pan) {
            x=(.165f+.003f*t)*u;
            h=thickness+.044f*u*u+.018f*u*u*u*u;
            normal=normalize(V3{-(.088f*u+.072f*u*u*u)/.166f,1,-rise/tread});
        } else {
            float a=1.375f*u;
            float rx=radius+(t-.5f)*(ridge?.024f:.017f);
            x=rx*sinf(a);
            h=(ridge?-.011f:.025f)+depth*cosf(a);
            normal=normalize(V3{sinf(a)*depth/rx,cosf(a),-rise/tread});
        }
        V3 outer=origin+V3{x,h+rise*t+warp*u*t,z+warp*u};
        V3 inner=outer-normal*thickness;
        if(row==2) {
            outer-=normal*lip;
            inner+=normal*lip;
        }
        return Profile{outer,inner,normal};
    };
    // Narrow chips in individual mouths. Keep the broken arris attached
    // to the sections on either side of it.
    int chip=rng.chance(.24f)?int(rng.index(n-1))+1:-1;
    Profile p[3][15];
    for(int j=0;j<3;j++) for(int i=0;i<=n;i++) {
        auto& v=p[j][i];
        v=section(j,2.f*i/n-1);
        if(i==chip && j) {
            v.top.z-=.012f;
            v.under.z-=.006f;
            v.top-=v.normal*.002f;
        }
    }
    auto smooth=[&](V3 a,V3 b,V3 c,V3 d,V3 na,V3 nb) {
        m.smooth(a,b,c,na,na,nb,TERRACOTTA,colour);
        m.smooth(a,c,d,na,nb,nb,TERRACOTTA,colour);
    };
    for(int i=0;i<n;i++) {
        auto a=p[0][i],b=p[1][i],c=p[1][i+1],d=p[0][i+1];
        smooth(a.top,b.top,c.top,d.top,a.normal,d.normal);
        smooth(d.under,c.under,b.under,a.under,-d.normal,-a.normal);
        auto e=p[2][i], f=p[2][i+1];
        m.quad(b.top,e.top,f.top,c.top,TERRACOTTA,colour);
        m.quad(c.under,f.under,e.under,b.under,TERRACOTTA,colour);
        m.quad(e.under,f.under,f.top,e.top,TERRACOTTA,colour);
        m.quad(a.under,a.top,d.top,d.under,TERRACOTTA,colour);
    }
    for(int j=0;j<2;j++) {
        auto a=p[j][0],b=p[j+1][0],c=p[j+1][n],d=p[j][n];
        m.quad(a.under,b.under,b.top,a.top,TERRACOTTA,colour);
        m.quad(d.under,d.top,c.top,c.under,TERRACOTTA,colour);
    }
}

// Covers bridge the actual open joint between adjacent pans. Each batch
// owns its left edge, with one extra strip closing the last exposed verge.
void courses(Mesh& m,int cols,int rows,int pattern) {
    Rng rng(key(Field,cols,rows,pattern));
    int px=pattern==4?int(rng.index(cols?cols:1)):-9;
    int py=int(rng.index(rows));
    for(int j=0;j<rows;j++) for(int i=0;i<std::max(cols,1);i++) {
        V3 pos{i*gauge,0,j*tread};
        auto firing=[&] {
            if(abs(i-px)+abs(j-py)<=1) return WHITE;
            float red=rng.range(.78f,1), gold=rng.range(.69f,1);
            return tint({red,gold,.7f*gold+.3f*red});
        };
        tile(m,pos,Cover,rng,firing());
        if(cols) tile(m,pos+X*(gauge*.5f),Pan,rng,firing());
    }
}

void ridgeStop(Mesh& m) {
    // Pressed end plaque, a pair of concentric raised rings and boss.
    Mesh wheel;
    geo::lathe(wheel,{},{{-.075f,.141f},{-.058f,.150f},{-.025f,.151f},
        {-.019f,.160f},{-.006f,.160f},{.004f,.150f},{.004f,.121f},{-.002f,.113f},{-.002f,.082f},
        {.004f,.078f},{.004f,.071f},{-.001f,.064f},{-.001f,.038f},
        {.012f,.030f},{.016f,.018f}},TERRACOTTA,28);
    geo::append(m,wheel,rotX(PI*.5f));
    for(int i=0;i<8;i++) {
        float a=i*PI*.25f;
        geo::ellipsoid(m,{.098f*cosf(a),.098f*sinf(a),-.001f},
                       {.009f,.009f,.006f},TERRACOTTA,8,4,0xe2cebb);
    }
}

// End of a rebated cross tie. The reduced tongue emerges through the
// plate, the broad shoulder seats behind it. Pins run across the lap.
void tieFoot(Mesh& m) {
    Mesh cut;
    geo::slab(cut,{-.655f,0,.113f},{-.107f,0,.113f},
              {-.107f,.148f,.113f},{-.655f,.274f,.113f},.226f,WOOD,.009f,0xd6c7bf);
    geo::block(cut,{-.102f,.083f,0},{.268f,.093f,.136f},WOOD,.007f,0xb49a89);
    for(float t:{-.314f,-.490f})
        peg(cut,{t,.097f,-.124f},{t,.097f,.124f},.016f);
    peg(cut,{-.296f,.128f,0},{-.296f,.237f,0},.014f);
    // Inclined bed with a vertical heel abutting the rafter.
    geo::slab(cut,{-.398f,.168f,.121f},{-.244f,.149f,.121f},
              {-.244f,.196f,.121f},{-.398f,.243f,.121f},.242f,WOOD,.006f,0xc2bda8);
    geo::append(m,cut,rotZ(.5f*PI));
}

// Seat at the lower end of a strut. Carry a tongue through the tie
// and draw it tight with a transverse treenail and a split key.
void trussSeat(Mesh& m) {
    Mesh pad;
    hewn(pad,{0,0,.025f},{.220f,.338f,.058f},491,.008f,0xbdab9c);
    geo::append(m,pad,Affine{X,Z,Y,{}});
    geo::block(m,{0,-.036f,0},{.241f,.081f,.107f},WOOD,.006f,0x9e9085);
    peg(m,{-.132f,-.039f,0},{.132f,-.039f,0},.0145f);
    for(float sign:{-1,1}) {
        peg(m,{0,-.055f,sign*.129f},{0,.061f,sign*.129f},.012f);
        geo::block(m,{sign*.120f,-.035f,.027f},{.011f,.060f,.009f},DARK_WOOD,.002f);
    }
}

void crossHead(Mesh& m) {
    // A broad saddle spreads the load over the square-cut post head.
    geo::block(m,{0,0,-.031f},{.211f,.345f,.078f},WOOD,.008f,0xddd0bf);
    geo::block(m,{0,0,-.075f},{.194f,.235f,.033f},DARK_WOOD,.005f);
    peg(m,{-.114f,0,-.051f},{.114f,0,-.051f},.014f);
    for(int sign:{-1,1}) peg(m,{0,sign*.139f,-.078f},{0,sign*.139f,.045f},.011f);
}

// Press each clay apron with an integral upstand, a rolled lap over
// the previous piece and a turned-down drip. Uneven drying leaves the
// mouth slightly twisted, even when the bed has been trued up.
void returnTiles(Mesh& m,int pieces,int batch) {
    Rng rng(811+pieces+49*batch);
    for(int i=0;i<pieces;i++) {
        Tint shade=tint({rng.range(.8f,1),rng.range(.72f,.98f),rng.range(.73f,1)});
        float drip=rng.range(.174f,.198f), fall=rng.range(-.005f,.0035f);
        float twist=rng.range(-.005f,.005f),bow=rng.range(-.006f,.008f);
        float upstand=rng.range(.356f,.365f);
        float knock=rng.chance(.25f)?rng.range(.15f,.93f):2.f;
        float lipDepth=rng.range(.014f,.024f);
        float roll=rng.range(.009f,.018f);
        constexpr float cuts[]={-.013f,-.009f,-.006f,0,.008f,.015f,.024f,.032f,.043f,.062f,
            .095f,.121f,.152f,.189f,.222f,.263f,.296f,.331f,.367f,.391f,.414f,.419f};
        constexpr int n=11;
        std::vector<std::array<V3,2*n>> rings;
        for(float local:cuts) {
            float x=.42f*i+local;
            float u=local/.42f;
            float edge=local==cuts[0] || local==cuts[std::size(cuts)-1]?.0036f:0;
            float ridge=roll*saturate(1-std::pow((local-.006f)/.033f,2.f));
            float dish=-.0035f*sinf(PI*u);
            float chip=.009f*saturate(1-std::abs(u-knock)*10.f);
            float lip=drip+bow*sinf(PI*u)+.005f*u-chip+rng.range(-.001f,.001f)-edge;
            float drop=.294f+fall+twist*(u-.5f)+.003f*cosf(4*u)+.37f*chip;
            float nose=drop-lipDepth;
            float wall=upstand+.003f*sinf(9*u)+.0016f*cosf(28*u);
            auto& row=rings.emplace_back();
            row={V3{x,.317f,0},{x,.314f,.005f},{x,.313f,.018f},
                 {x,.312f,.027f},{x,.311f,.038f},{x,.309f,.050f},
                 {x,.305f,.080f},{x,drop+.002f,lip-.034f},
                 {x,nose+.002f,lip-.017f},{x,nose,lip-.011f},{x,nose+.003f,lip-.004f},
                 {x,drop+.022f,lip},{x,drop+.028f,lip-.004f},
                 {x,drop+.030f,lip-.021f},{x,.334f,.080f},{x,.338f,.050f},
                 {x,.342f,.038f},{x,wall-.005f,.027f},{x,wall,.018f},
                 {x,wall-.001f,.005f},{x,wall-.004f,0}};
            for(int j=0;j<2*n;j++) {
                float raised=ridge*saturate((row[j].z-.035f)/.037f);
                row[j].y+=dish+(j<n?edge:raised-edge);
            }
        }
        skin(m,rings,TERRACOTTA,[&](int,int){return shade;},.69f);
        // Close the S-shaped section with corresponding samples on the
        // inner and outer surfaces. No crossing triangles at the lip.
        for(int j=0;j<n-1;j++) {
            int k=2*n-j-1;
            auto& a=rings.front(); auto& b=rings.back();
            m.quad(a[j],a[j+1],a[k-1],a[k],TERRACOTTA,shade);
            m.quad(b[j],b[k],b[k-1],b[j+1],TERRACOTTA,shade);
        }
    }
}

// An irregular fillet of lime bedding follows the wall above the
// fired lip. Its drawn toe laps onto the apron and the rear is keyed
// back into the wall. Stop at the actual wall returns, before the verge.
void wallSeal(Mesh& m,int width,int variant) {
    Rng rng(width*671+variant);
    int n=width*24;
    std::vector<std::array<V3,8>> rings(n+1);
    for(int i=0;i<=n;i++) {
        float x=float(i)/n-.5f;
        float phase=variant+width*x;
        float lift=.0051f*sinf(5*phase)+.0027f*sinf(31*phase)+rng.range(-.0018f,.0018f);
        float end=std::min(i,n-i)==0?1.f:std::min(i,n-i)==1?.22f:0;
        float toe=.065f+.005f*sinf(17*phase)+rng.range(-.0026f,.0026f)-end*.014f;
        rings[i]={V3{x,.322f,-.012f},{x,.326f,toe+.004f},{x,.342f+lift*.42f,toe},
                  {x,.358f+lift*.78f,.049f-.006f*end},{x,.380f+lift*.52f,.036f},
                  {x,.398f+lift-end*.014f,.019f},{x,.405f+lift-end*.009f,.011f},
                  {x,.409f+lift-end*.009f,-.012f}};
    }
    constexpr Tint sand=0xb9a687;
    skin(m,rings,PLASTER,[](int,int j){return j<3?0xa2927eu:sand;},.74f);
    close(m,rings.front(),{-.5f,.342f,0},PLASTER,false,sand);
    close(m,rings.back(),{.5f,.342f,0},PLASTER,true,sand);
}

// Fill the hollow of each exposed pan below the apron lip. The bottom
// follows the pan curve, the outer edge recedes from the falling drip.
void headPacking(Mesh& m,int count) {
    for(int i=0;i<count;i++) {
        float x=gauge*i;
        V3 a{},b{},c{},d{};
        for(int j=0;j<=10;j++) {
            float u=(j-5)*.2f;
            float h=.173f+.045f*u*u+.018f*u*u*u*u;
            V3 A{x+.17f*u,h,.076f},B{x+.17f*u,h,.133f-.007f*u*u};
            V3 C{x+.17f*u,.304f,.153f},D{x+.17f*u,.304f,.076f};
            if(j>0) {
                m.quad(a,A,B,b,MUD_BRICK);
                m.quad(b,B,C,c,MUD_BRICK);
                m.quad(c,C,D,d,MUD_BRICK);
                m.quad(d,D,A,a,MUD_BRICK);
            }
            if(j==0) m.quad(A,B,C,D,MUD_BRICK);
            if(j==10) m.quad(A,D,C,B,MUD_BRICK);
            a=A;b=B;c=C;d=D;
        }
    }
}

} // namespace

template<class Build> MeshId Kit::mesh(uint64_t k,Build build) {
    auto it=parts.find(k);
    if(it!=parts.end()) return it->second;
    Mesh m;
    build(m);
    auto id=s.addMesh("architecture",std::move(m));
    parts.emplace(k,id);
    return id;
}

void Kit::beam(const Affine& parent,std::string_view label,V3 a,V3 b,float w,float h,Tint colour) {
    float len=length(b-a);
    int n=pieces(len,.5f);
    auto id=mesh(key(Stick,n),[&](Mesh& m){
        hewn(m,{},{.16f,n*.5f,.16f},1281+n,.008f,WHITE);
    });
    auto pose=parent*axial(a,b)*scale({w/.16f,len/(n*.5f),h/.16f});
    s.place(id,pose,INHERIT,colour,{},label);
}

void Kit::roof(const Affine& pose,std::string_view label,const Roof& r) {
    if(!(r.length>.55f && r.depth>.65f && r.pitch>0 && r.overhang>=0))
        throw std::invalid_argument("architecture roof dimensions");
    Rng rng(r.seed);
    float half=r.depth*.5f, run=r.lean?r.depth:half, rise=run*r.pitch;
    float verge=r.verge<0?r.overhang:r.verge;
    float back=r.lean?(r.back<0?r.overhang:r.back):0;
    float edge=r.length*.5f+verge;
    float cs=1.f/std::hypot(1.f,r.pitch), sn=r.pitch*cs;
    float apex=r.lean?-half:0;
    // Step up the front ledger of a lean-to. At the high side the
    // rafter heel now lands on top of its bed after crossing its width.
    float seat=r.lean?.178f+.20f*r.pitch:.128f;
    constexpr float rafter=.130f, bed=rafter+.035f;
    float underside=seat+rise;
    float halfDeck=edge-.130f;
    Tint clay=blend(r.tile,tint({rng.range(.82f,1),rng.range(.76f,1),rng.range(.79f,1)}));
    auto wood=[&] { return tone(r.timber,rng.range(.58f,.94f)); };
    auto member=[&](V3 a,V3 b,float w,float h) {
        beam(pose,label,a,b,w,h,wood());
    };
    auto put=[&](MeshId id,const Affine& local,Tint colour,Mat mat=INHERIT) {
        s.place(id,pose*local,mat,colour,{},label);
    };

    // End long members over the cross beams. Their recessed half-laps
    // meet over the bearing point and are pinned through both tongues.
    int frames=std::max(1,int(std::ceil((r.length-.2f)/3.45f)));
    auto line=[&](float limit,float y,float z,float w,float h) {
        float a=-limit;
        for(int j=1;j<=frames;j++) {
            bool last=j==frames;
            float x=last?limit:(float(j)/frames-.5f)*(r.length-.20f);
            member({a,y,z},{last?x:x-.105f,y,z},w,h);
            if(!last) {
                auto joint=mesh(key(Scarf),[](Mesh& m){
                    for(int side:{-1,1}) {
                        geo::block(m,{0,-side*.016f,side*.038f},{.151f,.265f,.077f},
                                   WOOD,.0035f,side<0?0xbdb6ae:0xb4a89e);
                        peg(m,{0,side*.048f,-.081f},{0,side*.048f,.081f},.009f);
                    }
                });
                put(joint,Affine{Z*(w/.16f),X,Y*(h/.16f),{x,y,z}},r.timber);
            }
            a=x+.105f;
        }
    };
    // Two long wall plates take the tilted rafter feet. The cross beams
    // sit in housings in the plates and tie the long walls together.
    float plateEnd=r.length*.5f+clamp(verge-.15f,0,.12f);
    for(int sign:{-1,1}) {
        float z=sign*(half-.100f);
        float h=r.lean?(sign==-1?.190f:seat+.025f):.154f;
        float y=.5f*h+(r.lean && sign==-1?rise:0);
        line(plateEnd,y,z,.200f,h);
    }
    if(r.lean && back<.025f && verge>.18f) {
        // At the return of a high wall a projecting stone closes the
        // exposed end of the ledge and carries the end of the timber.
        auto endBed=mesh(key(Corbel),[](Mesh& m){
            geo::slab(m,{-.051f,-.187f,.095f},{.083f,-.122f,.095f},
                        {.129f,-.048f,.095f},{-.051f,-.048f,.095f},
                        .190f,LIMESTONE,.010f,0xd9cbc0);
            geo::ashlar(m,{.033f,-.024f,.009f},{.237f,.053f,.225f},
                        LIMESTONE,667,.008f,0xeee7dc);
        });
        float reach=(plateEnd-r.length*.5f+.017f)/.15f;
        for(int sign:{-1,1})
            put(endBed,translate({sign*r.length*.5f,rise,apex+.1f})*scale({sign*reach,1,1}),r.wall);
    }
    if(!r.lean)
        line(halfDeck,underside-.07f,0,.206f,.204f);

    int purlins=std::max(0,int(std::ceil(run/4.1f))-1);
    auto bearerHeight=[&](float distance){return underside-r.pitch*distance;};
    auto pin=mesh(key(Shoulder),[](Mesh& m) {
        peg(m,{-.107f,0,0},{.107f,0,0},.014f);
    });
    auto seatedPost=[&](float x,float z,float bottom,float top) {
        if(top<=bottom+.014f) return;
        float k=std::min(1.f,(top-bottom)/.255f);
        member({x,bottom-.012f,z},{x,top+.022f,z},.174f,.177f);
        put(mesh(key(TrussSeat),trussSeat),translate({x,bottom,z})*scale({1,k,1}),r.timber);
        put(mesh(key(Head),crossHead),Affine{Z,X,Y*k,{x,top,z}},r.timber);
    };
    for(int i=0;i<=frames;i++) {
        bool end=i==0 || i==frames;
        // Ordinary porch rafters span between two ledgers at different
        // heights. Leave the open ends clear unless supporting purlins.
        if(r.lean && !purlins && !(end && r.gable!=INHERIT)) continue;
        float x=(float(i)/frames-.5f)*(r.length-.20f);
        bool jointed=!(end && r.gable!=INHERIT) && half>1.f;
        float tie=jointed?clamp(.038f*r.depth,.186f,.275f):.136f;
        float stop=half-(jointed?.63f:.046f);
        member({x,tie*.5f,-stop},{x,tie*.5f,stop},jointed?.227f:.181f,tie);
        if(jointed) for(int sign:{-1,1}) {
            Affine cut=translate({x,0,half*sign})*Affine{Z*float(sign),Y*(tie/.274f),X,{}};
            put(mesh(key(TrussFoot),tieFoot),cut*rotZ(-.5f*PI),r.timber);
            if(!r.lean || sign>0)
                put(pin,translate({x,seat+r.pitch*.32f+.030f,sign*(half-.32f)}),r.timber);
        }
        if(end && r.gable!=INHERIT) {
            // The two sloping spandrels close over a full bearing beam.
            auto id=mesh(key(Gable),[](Mesh& m){
                geo::slab(m,{0,0,0},{0,1,0},{0,.008f,1},{0,0,1},.20f,PLASTER,.0026f);
            });
            for(int slope=0;slope<(r.lean?1:2);slope++) {
                Affine fill=translate({signNZ(x)*(.5f*r.length-.004f),.133f,apex});
                put(id,fill*scale({signNZ(x),rise+.010f,run*(slope?-1:1)}),r.wall,r.gable);
            }
        } else if(!r.lean && underside>.268f) {
            seatedPost(x,0,tie,underside-.162f);
            if(rise>.62f) for(int sign:{-1,1}) {
                float d=std::min(.49f*run,1.63f);
                V3 from{x,tie+.042f,sign*.028f},to{x,bearerHeight(d)+.004f,sign*d};
                member(from,to,.150f,.152f);
                put(pin,translate(mix(from,to,.051f))*scale({.81f,1,1}),r.timber);
                put(pin,translate(mix(from,to,.981f))*scale({.92f,1,1}),r.timber);
            }
        }
        if(!end || r.gable==INHERIT) for(int j=1;j<=purlins;j++) {
            float d=run*j/(purlins+1), y=bearerHeight(d)-.144f;
            if(y>.156f) for(int sign=1;sign>=(r.lean?1:-1);sign-=2) {
                float z=apex+sign*d;
                seatedPost(x,z,tie,y-.034f);
            }
        }
    }

    // Each slope uses a right-handed frame whose +Z runs down the fall.
    // The eaves are referenced to the *outer* edge of the cover mouths.
    int columns=pieces(2*halfDeck,gauge);
    float dx=2*halfDeck/columns;
    float high=-back/cs, low=(run+r.overhang-.321f*sn-.007f)/cs;
    float start=high+(r.lean?.070f:.008f);
    int rows=pieces(low-start,tread);
    float dz=(low-start)/rows;
    for(int slope=0;slope<(r.lean?1:2);slope++) {
        int sign=slope?-1:1;
        Affine f{X*float(sign),{0,cs,sign*sn},{0,-sn,sign*cs},{0,underside,apex}};
        auto across=[&](float z,float y,float depth,float height) {
            beam(pose*f,label,{-halfDeck,y,z},{halfDeck,y,z},depth,height,wood());
        };
        for(int i=1;i<=purlins;i++) {
            float d=run*i/(purlins+1);
            float z=apex+sign*d,y=bearerHeight(d)-.067f;
            line(halfDeck,y,z,.186f,.208f);
        }
        float boardEnd=low-.065f, boardStart=r.lean?high:-.135f*r.pitch;
        float timberStart=r.lean?high+.016f:-.055f*r.pitch;
        float timberEnd=boardEnd-.005f;
        float timberLen=timberEnd-timberStart;
        // A principal rafter follows each truss plane, independently of
        // the spacing of the smaller, regularly set common rafters.
        for(int j=0;j<=frames;j++) {
            bool end=j==0 || j==frames;
            float x=(float(j)/frames-.5f)*(r.length-.20f);
            float width=end && r.gable!=INHERIT?.186f:.178f;
            beam(pose*f,label,{x,.041f,timberStart},{x,.041f,run/cs-.052f},
                 width,.184f,wood());
            if(r.lean) {
                put(pin,f*translate({x,.045f,.110f/cs}),r.timber);
                // Projecting dovetail keys through the front of the
                // ledger mark each principal seat below the sloping cut.
                auto ledge=mesh(key(Ledge),[](Mesh& m) {
                    geo::slab(m,{-.054f,-.043f,.017f},{.054f,-.043f,.017f},
                              {.044f,.043f,.017f},{-.044f,.043f,.017f},.095f,
                              WOOD,.005f,0x99897d);
                    peg(m,{0,0,-.050f},{0,0,.028f},.013f);
                });
                put(ledge,translate({x,rise+.071f,apex+.197f}),r.timber);
            }
        }
        int bins=pieces(timberLen,.45f);
        float rafExtent=2*halfDeck-.106f;
        int spaces=pieces(rafExtent,.525f);
        float interval=rafExtent/spaces;
        for(int i=0;i<=spaces;i+=4) {
            int count=std::min(4,spaces-i+1);
            auto id=mesh(key(Rafters,count,bins),[&](Mesh& m){
                float len=bins*.45f;
                for(int j=0;j<count;j++) {
                    float x=.525f*j;
                    float l=len-(j*11%7)*.0023f;
                    hewn(m,{x,l*.5f,-rafter*.5f},{.108f,l,rafter},
                         883+j,.0115f,tone(WHITE,.79f+j*.061f));
                    peg(m,{x-.061f,l-.045f,-.090f},{x+.061f,l-.045f,-.090f},.010f);
                }
            });
            Affine raf{X*(interval/.525f),Z*(timberLen/(bins*.45f)),-Y,
                       {i*interval-rafExtent*.5f,0,timberStart}};
            put(id,f*raf,wood());
        }

        // Deck board butts land over rafters. Group four rows at a time,
        // running the grain along the boards, across the fall.
        float width=boardEnd-boardStart;
        int boards=pieces(width,.237f);
        float dw=width/boards;
        for(int a=0;a<spaces;a+=8) {
            int b=std::min(a+8,spaces);
            float u=a*interval-.5f*rafExtent-(a==0?.053f:0);
            float v=b*interval-.5f*rafExtent+(b==spaces?.053f:0);
            int size=pieces(v-u,.5f);
            for(int k=0;k<boards;k+=4) {
                int count=std::min(boards-k,4);
                auto id=mesh(key(Deck,count,size),[&](Mesh& m){
                    for(int j=0;j<count;j++) {
                        geo::block(m,{(j+.5f)*.237f,0,.0175f},{.236f,size*.5f-.001f,.035f},
                                   WOOD,.0028f,tone(WHITE,.745f+(j*5%7)*.036f));
                    }
                });
                Affine planks{Z*(dw/.237f),X*((v-u)/(.5f*size)),Y,
                              {(u+v)*.5f,rafter,boardStart+k*dw}};
                put(id,f*planks,wood());
            }
        }
        // Fascia, raised eaves fillet under the first course, and verge
        // boards closing the weather side of the outside rafters.
        int runs=std::max(1,int(std::ceil(spaces/6.f)));
        for(int t=0;t<runs;t++) {
            float a=t==0?-halfDeck:std::round(float(t)*spaces/runs)*interval-.5f*rafExtent;
            float b=t==runs-1?halfDeck:std::round(float(t+1)*spaces/runs)*interval-.5f*rafExtent;
            beam(pose*f,label,{a,.128f,boardEnd+.016f},{b,.128f,boardEnd+.016f},.037f,.073f,wood());
        }
        auto nail=mesh(key(Fascia),[](Mesh& m){
            peg(m,{0,0,-.060f},{0,0,.007f},.008f);
        });
        for(int i=0;i<=spaces;i++)
            put(nail,f*translate({interval*i-rafExtent*.5f,.111f,boardEnd+.035f}),r.timber);
        across(boardEnd+.016f,bed+.009f,.037f,.019f);
        if(r.lean) {
            // Close the ends of the channels at a high wall or a free
            // rear edge. The sloping apron laps over the pan heads and
            // beds into a clay fillet behind the cover rolls.
            across(high+.027f,.105f,.056f,.212f);
            float width=2*halfDeck+.145f;
            int count=pieces(width,.42f);
            float step=width/count;
            Affine curb{X,Y,Z-Y*r.pitch,{0,underside+back*r.pitch,apex-back}};
            auto seal=mesh(key(Closure),[](Mesh& m){
                geo::block(m,{0,.224f,.049f},{1,.190f,.102f},MUD_BRICK,.007f,0xf9e5de);
            });
            put(seal,curb*scale({width,1,1}),clay);
            for(int j=0;j<columns;j+=6) {
                int n=std::min(6,columns-j);
                auto bed=mesh(key(Closure,n),[&](Mesh& m){headPacking(m,n);});
                put(bed,curb*translate({dx*(j+.5f)-halfDeck,0,0})*scale({dx/gauge,1,1}),clay);
            }
            for(int j=0;j<count;j+=5) {
                int n=std::min(5,count-j);
                int batch=(r.seed+j)%4;
                auto top=mesh(key(Coping,n,batch),[&](Mesh& m){returnTiles(m,n,batch);});
                put(top,curb*translate({step*j-.5f*width,0,0})*scale({step/.42f,1,1}),clay);
            }
            if(back<.025f) {
                int metres=pieces(r.length,1),variant=r.seed%3;
                auto bead=mesh(key(Fillet,metres,variant),[&](Mesh& m){wallSeal(m,metres,variant);});
                put(bead,curb*scale({r.length,1,1}),r.wall);
            }
        }
        for(int side:{-1,1}) {
            float x=side*(halfDeck+.012f);
            beam(pose*f,label,{x,.082f,boardStart},{x,.082f,boardEnd+.034f},
                 .035f,.173f,wood());
            // A raised edge batten supports the outer half-roll where
            // there is no neighbouring pan to carry its lip.
            beam(pose*f,label,{x,.191f,boardStart},{x,.191f,boardEnd+.033f},
                 .047f,.065f,wood());
        }

        for(int j=0;j<rows;j+=4) {
            int height=std::min(4,rows-j);
            for(int i=0;;i+=4) {
                int at=std::min(i,columns);
                int count=std::min(4,columns-at);
                int pattern=rng.chance(.045f)?4:int(rng.index(4));
                auto id=mesh(key(Field,count,height,pattern),[&](Mesh& m){
                    courses(m,count,height,pattern);
                });
                Affine patch=translate({at*dx-halfDeck,bed,start+j*dz})
                           *scale({dx/gauge,1,dz/tread});
                put(id,f*patch,tone(clay,rng.range(.91f,1)));
                if(!count) break;
            }
        }
    }

    if(!r.lean) {
        // Rolled ridge tiles face along +X. Close exposed necks with
        // pressed clay end pieces, seated over the projecting ridge beam.
        float y=underside+bed/cs;
        int pitch=pieces(r.pitch,.025f);
        auto mortar=mesh(key(Bedding,pitch),[&](Mesh& m){
            float drop=.165f*pitch*.025f;
            geo::slab(m,{.5f,-.01f,0},{.5f,.125f,0},{.5f,.047f,.165f},
                      {.5f,-drop,.165f},1,MUD_BRICK,.004f,0xf4d4b8);
        });
        for(int sign:{-1,1})
            put(mortar,translate({0,y,0})*scale({2*(edge-.072f),1,float(sign)}),clay);
        float span=2*edge-.14f;
        int n=pieces(span,tread);
        float step=span/n;
        for(int i=0;i<n;i+=6) {
            int count=std::min(6,n-i);
            auto id=mesh(key(Crest,count),[&](Mesh& m){
                Rng kiln(0x9e9d);
                for(int j=0;j<count;j++)
                    tile(m,Z*(j*tread),Ridge,kiln,tone(WHITE,kiln.range(.79f,1)));
            });
            Affine caps{-Z,Y,X*(step/tread),{-.5f*span+.028f+i*step,y+.011f,0}};
            put(id,caps,clay);
        }
        auto end=mesh(key(CrestEnd),ridgeStop);
        for(int sign:{-1,1}) {
            Affine finial{-Z*float(sign),Y,X*float(sign),{sign*(edge-.018f),y+.005f,0}};
            put(end,finial,clay);
        }
    }
}

namespace {

// One broad worn track runs from the courtyard towards the opening
// leaf and dies away on the inner side. Chips affect the outer arris
// without making the entire riser scallop in and out.
void threshold(Mesh& m,int pattern) {
    constexpr int n=66;
    std::vector<std::array<V3,22>> rings(n+1);
    Rng age(8923+pattern);
    float centre=age.range(-.054f,.03f);
    float knock=age.range(.28f,.40f)*(pattern&1?-1:1);
    auto hollow=[&](float x,float radius) {
        float q=x/radius;
        float t=saturate(1-q*q);
        return t*t;
    };
    for(int i=0;i<=n;i++) {
        float x=(float(i)/n-.5f)*1.009f;
        float track=hollow(x-centre,.366f);
        float chip=.012f*hollow(x-knock,.031f)+.004f*hollow(x+knock*.76f,.042f);
        float corner=i==0 || i==n?.007f:0;
        float rim=.0687f+.0013f*sinf(15*x+pattern)-.0028f*track-corner;
        float lip=.080f-.0126f*track-corner;
        float radius=.009f+.013f*track+.0011f*cosf(22*x)+chip*.87f;
        auto& b=rings[i];
        b[0]={x,0,-.345f};
        b[1]={x,0,rim-.006f};
        b[2]={x,.006f,rim};
        b[3]={x,.025f,rim-.0005f*track};
        for(int j=0;j<=6;j++) {
            float a=.5f*PI*j/6;
            float notch=chip*.35f*sinf(2*a);
            b[4+j]={x,lip-radius+(radius-notch)*sinf(a),
                      rim-radius+(radius-notch)*cosf(a)};
        }
        for(int j=0;j<10;j++) {
            float z=.016f-.040f*j;
            float rub=hollow(x-centre-.124f*z,.366f)*hollow(z+.024f,.348f);
            b[10+j]={x,.080f-.0126f*rub-corner,z};
        }
        b[20]={x,.074f-corner,-.357f};
        b[21]={x,.011f,-.357f};
    }
    skin(m,rings,LIMESTONE,[&](int i,int j){
        float rub=j>=4 && j<18?hollow(rings[i][0].x-centre,.366f):0;
        return tint(mix({.84f,.79f,.74f},{1,.99f,.94f},rub));
    },.68f);
    close(m,rings.front(),{-.5045f,.037f,-.135f},LIMESTONE,false);
    close(m,rings.back(),{.5045f,.037f,-.135f},LIMESTONE,true);
}

void ringPull(Mesh& m) {
    // A beaten escutcheon takes the knocks. The grip is heavier at the
    // shoulders and worn narrow where the fingers draw it forward.
    Mesh disc;
    geo::lathe(disc,{},{{-.005f,.045f},{-.002f,.049f},{.003f,.048f},
                         {.005f,.046f},{.005f,.043f},{.003f,.040f},
                         {.003f,.033f},{.001f,.031f},{.001f,.024f},
                         {.006f,.019f},{.008f,.010f}},BRONZE,24,0xa18667);
    geo::append(m,disc,translate({0,-.012f,0})*rotX(PI*.5f));
    std::vector<geo::Knot> grip;
    for(int i=0;i<32;i++) {
        float a=i*TAU/32;
        float x=(.046f+.0025f*sinf(a*3))*sinf(a);
        float y=.0455f*(cosf(a)-1);
        float z=.022f+.013f*cosf(a)+.0015f*sinf(2*a);
        grip.push_back({{x,y,z},.0055f+.0031f*std::abs(sinf(a))});
    }
    grip.push_back(grip.front());
    geo::tube(m,grip,IRON,10);
    // Burnished lower arc of the cast bronze sleeve, resting against the
    // strike face. The flattened inner radius marks the finger hold.
    std::vector<geo::Knot> sleeve(grip.begin()+11,grip.begin()+22);
    for(size_t i=0;i<sleeve.size();i++) {
        sleeve[i].radius+=i==0 || i==10?.0022f:.0011f;
        sleeve[i].p.z+=.0007f;
    }
    geo::tube(m,sleeve,BRONZE,12);
    geo::tube(m,{{{0,-.010f,0},.0055f},{{0,-.011f,.034f},.0055f},
                 {{0,-.007f,.044f},.005f},{{0,.004f,.046f},.005f},
                 {{0,.011f,.038f},.005f},{{0,.010f,0},.0055f}},BRONZE,7);
    for(int sign:{-1,1}) {
        peg(m,{.027f*sign,0,-.007f},{.027f*sign,0,.010f},.0044f,IRON);
        peg(m,{.018f*sign,-.038f,-.006f},{.018f*sign,-.038f,.007f},.0043f,IRON);
    }
}

void socket(Mesh& m) {
    geo::lathe(m,{},{{-.011f,.026f},{.004f,.028f},{.009f,.024f},{.009f,.019f},
                    {.013f,.016f},{.014f,.011f},{.092f,.011f}},BRONZE,16);
}

void heel(Mesh& m) {
    // Socket centre at zero. The ferrule rotates on the upstanding pin.
    // A pinned strap returns around the corner of the pivot stile.
    geo::lathe(m,{},{{.014f,.018f},{.017f,.022f},{.022f,.022f},
                    {.025f,.020f},{.070f,.020f},{.073f,.022f},{.079f,.022f},
                    {.083f,.018f},{.083f,.0115f},{.014f,.0115f}},BRONZE,16,0xbaa484);
    geo::slab(m,{.004f,.020f,-.003f},{.133f,.029f,-.003f},
                {.133f,.068f,-.003f},{.004f,.077f,-.003f},.015f,BRONZE,.003f,0xb79b82);
    for(float u:{.043f,.111f}) peg(m,{u,.049f,-.047f},{u,.049f,.002f},.007f,IRON);
    geo::lathe(m,{},{{.081f,.015f},{.086f,.016f},{.091f,.014f},{.094f,.009f}},IRON,12);
}

// Open-topped bar socket secured through the jamb. A removable beam
// drops into the sockets across the backs of both closed leaves.
void barSeat(Mesh& m) {
    geo::ashlar(m,{0,0,-.008f},{.088f,.264f,.038f},WOOD,41,.007f,0xb5a585);
    geo::block(m,{0,-.077f,-.084f},{.081f,.045f,.144f},DARK_WOOD,.005f);
    geo::block(m,{0,-.018f,-.142f},{.082f,.159f,.034f},DARK_WOOD,.005f);
    for(float y:{-.110f,.101f})
        peg(m,{0,y,.038f},{0,y,-.035f},.010f,BRONZE);
    peg(m,{0,-.078f,-.170f},{0,-.078f,-.040f},.010f,BRONZE);
}

void barKey(Mesh& m) {
    geo::block(m,{0,0,-.003f},{.098f,.117f,.055f},DARK_WOOD,.006f);
    for(float x:{-.028f,.028f})
        peg(m,{x,0,-.034f},{x,0,.034f},.0075f,IRON);
}

// Cut a limestone plinth from a slightly battered block. The setting
// beds stay planar. Narrow rubbing on the top edge gives way to deeper
// flake scars where the projecting course has taken a blow.
void footing(Mesh& m,V3 bottom,float w,float h,uint32_t seed) {
    Rng rng(seed);
    constexpr int face=32,corner=5,count=face+corner;
    constexpr int layers=16;
    std::vector<std::array<V3,4*count>> rings(layers+1);
    const V3 axis[]={X,Z,-X,-Z};
    const V3 normal[]={-Z,X,Z,-X};
    const float r=.5f*w;
    float radius[4],inset[4],chamfer[4];
    for(int side=0;side<4;side++) {
        radius[side]=rng.range(.009f,.019f);
        inset[side]=rng.range(.001f,.005f);
    }
    struct Flake {float at,span,depth,slant; bool top;};
    std::vector<Flake> chips;
    for(int i=0;i<4;i++) {
        float start=i+rng.range(.18f,.79f);
        chips.push_back({start,rng.range(.043f,.102f),rng.range(.006f,.016f),
                         rng.range(-.022f,.022f),true});
        chips.push_back({start-.079f,.036f,.004f,.008f,true});
        chips.push_back({i+rng.range(.08f,.92f),.081f,rng.range(.002f,.007f),-.018f,false});
    }
    int broken=rng.index(4);
    chips.push_back({broken+.958f,.087f,.016f,.016f,true});
    float phase=rng.range(0,TAU);
    for(int side=0;side<4;side++)
        chamfer[side]=side==broken?.87f:rng.range(.26f,.72f);
    for(int side=0;side<4;side++) for(int i=0;i<count;i++) {
        V3 u=axis[side],v=normal[side];
        float left=radius[(side+3)%4], right=radius[side];
        float angle=.5f*PI*std::max(i-face,0)/corner;
        float along=(i && i<face ? i+rng.range(-.18f,.18f) : float(i))/face;
        float curve=side+(i>=face?.94f+.06f*(i-face)/corner:.94f*along);
        float wave=TAU*curve;
        for(int j=0;j<=layers;j++) {
            int edge=std::min(j,layers-j);
            float bevel=std::min(edge*.25f,1.f);
            bool top=j>layers/2;
            float t=float(j)/layers;
            float cut=(top?.0061f:.0045f)+.0013f*sinf(2.0f*wave+phase)
                     +.0008f*cosf(5*wave-4*t)+.0006f*sinf(9*wave+3*t);
            float loss=0;
            for(auto chip:chips) if(top==chip.top) {
                float dist=fabsf(curve-chip.at-bevel*chip.slant);
                float s=std::min(dist,4-dist)/chip.span;
                loss+=chip.depth*saturate(1.35f-1.42f*s);
            }
            loss=std::min(loss,.017f);
            // The axed sides have almost no relief between their edges.
            // Keep the narrow, diagonal strokes out of the level beds.
            float tool=rng.range(-.00030f,.00030f)*(.25f+.75f*saturate(loss*200));
            float hammer=(.00051f*sinf(wave+3*t+phase)+tool)*bevel;
            float arris=cut+loss;
            float rise=arris*(1-cosf(.5f*PI*bevel));
            float y=top?h-rise:rise;
            if(edge>4) y=mix(.025f,h-.025f,(j-4.f)/8);
            float trim=cut*(1-mix(sinf(.5f*PI*bevel),bevel,.25f))+loss*(1-bevel);
            // Traces of dressing along the vertical arris. A blow can
            // remove one corner of the block without moving either bed.
            float axisDist=std::abs(curve-(broken+.975f+.031f*t));
            float span=std::min(axisDist,4-axisDist);
            float scar=saturate(1.45f-span*25)*saturate(1.2f-3.65f*fabsf(t-.62f));
            trim+=scar*(.006f+rng.range(-.0009f,.0009f));
            float retreat=inset[side]+.0026f*t+hammer;
            float l=inset[(side+3)%4], rr=inset[(side+1)%4];
            float a=std::min(1.f,along);
            // The same corner belongs to two sides. Both strips use a
            // common radius and a consistent batter all the way around.
            float toolCut=chamfer[side]-.14f*sinf(7*t+phase);
            float xp=mix(-r+l+left,r-rr-right,a)+right*mix(sinf(angle),2*angle/PI,toolCut);
            float zp=r-inset[side]-right*mix(1-cosf(angle),2*angle/PI,toolCut);
            V3 contour=u*xp+v*zp;
            rings[j][side*count+i]=bottom+Y*y+contour*(1-(retreat-inset[side]+trim)/r);
        }
    }
    auto stone=seed>200?0xe6dfd2u:0xcfc5b5u;
    skin(m,rings,LIMESTONE,[&](int j,int) {
        return tone(stone,j<4?mix(.79f,.985f,.25f*j):j>12?1.04f:1.f);
    },.72f);
    close(m,rings.front(),bottom,LIMESTONE,false,stone);
    close(m,rings.back(),bottom+Y*h,LIMESTONE,true,stone);
}

// A stopped mortise inside a shallow, open-sided housing. Take the
// weight at the shoulder. The narrower tongue deeper inside the shaft
// is restrained by a transverse oak pin. Cut only the occupied sides.
void stanchion(Mesh& m,float span,float drop,int sides) {
    struct Station { float y,seat,slot; };
    float q=drop/.568f;
    float base=-span-.105f,shoulder=-drop;
    float pocket=shoulder+.166f*q;
    std::vector<Station> cuts{{base,0,0},{base+.006f,0,0}};
    for(float f:{.055f,.16f,.35f,.49f,.63f,.85f,.94f})
        cuts.push_back({mix(base,shoulder,f),0,0});
    for(Station step:std::initializer_list<Station>{
        {shoulder-.005f,0,0},{shoulder-.001f,.19f,0},
        {shoulder,1,0},{shoulder+.028f*q,1,0},{shoulder+.031f*q,1,1},
        {shoulder+.122f*q,1,1},{shoulder+.125f*q,1,0},
        {pocket,1,0},{pocket+.002f,.16f,0},{pocket+.006f,0,0}})
        cuts.push_back(step);
    cuts.push_back({mix(pocket,-.105f,.56f),0,0});
    cuts.push_back({-.112f,0,0});
    cuts.push_back({-.105f,0,0});
    std::vector<std::array<V3,22>> rings(cuts.size());
    for(size_t j=0;j<cuts.size();j++) {
        auto [y,seat,slot]=cuts[j];
        auto& row=rings[j];
        float toe=saturate(1-(y-base)/.364f);
        float end=j==0 || j+1==cuts.size()?.005f:0;
        float half=.09f-end;
        for(int i:{0,1}) {
            float side=i==0?1.f:-1.f;
            float front=-side;
            float depth=(sides&(1<<i))?seat*.020f:0.f;
            float other=(sides&(2>>i))?seat*.020f:0.f;
            float mortise=(sides&(1<<i))?slot*.042f:0.f;
            float width=half-depth;
            auto eased=[&](float a) {
                return .007f+.002f*cosf(4.31f*y+a)+.0015f*sinf(13*y-a)
                           +toe*(.003f+.004f*cosf(9*y+a));
            };
            float b=eased(2.03f*i),c=eased(2.03f*(1-i)+4.6f);
            float split=-.012f+.003f*cosf(28*y+i);
            float t=.0007f+.0031f*toe;
            int n=11*i;
            row[n]={-side*(half-other-c),y,front*half};
            row[n+1]={side*(split-t),y,front*half};
            row[n+2]={side*split,y,front*(half-.007f*toe)};
            row[n+3]={side*(split+t*.73f),y,front*half};
            row[n+4]={side*(width-b),y,front*half};
            row[n+5]={side*width,y,front*(half-b)};
            row[n+6]={side*width,y,front*.038f};
            row[n+7]={side*(width-mortise),y,front*.034f};
            row[n+8]={side*(width-mortise),y,-front*.034f};
            row[n+9]={side*width,y,-front*.038f};
            row[n+10]={side*width,y,-front*(half-eased(2.03f*i+4.6f))};
            if(depth>0 && y<shoulder)
                for(int a=5;a<=10;a++) row[n+a].y=shoulder;
        }
    }
    skin(m,rings,WOOD,[&](int j,int i) {
        int side=i/11,k=i%11;
        if((sides&(1<<side)) && cuts[j].seat>.95f && k>=5 && k<10)
            return k==7?0x544236u:0x907c67u;
        if((k==1 || k==2) && cuts[j].y<base+.364f) return 0x705d50u;
        return k==4 || k==10?0xc6b4a3u:0xdad2c8u;
    },.90f);
    close(m,rings.front(),Y*base,WOOD,false);
    close(m,rings.back(),Y*-.105f,WOOD,true);
    for(int i:{0,1}) if(sides&(1<<i)) {
        V3 p{i?-.049f:.049f,shoulder+.076f*q,0};
        geo::block(m,p+X*(i?-.010f:.010f),{.061f,.092f*q,.067f},WOOD,.002f,0x897764);
    }
}

// A hand-shaved pin, slightly tapered and wedged on the driven end.
// Model it on the grain axis so the cheeks show fibres and the exposed
// ends show their cross section. The wedge is trimmed on a slant.
void drawpin(Mesh& m,int variant) {
    float head=.103f+.0011f*variant;
    Rng rng(7824+variant);
    std::vector<std::array<V3,9>> rings(5);
    float tilt=rng.range(-.22f,.15f);
    for(int i=0;i<9;i++) {
        float a=(i+rng.range(-.13f,.13f))*TAU/9;
        V3 v{cosf(a),0,sinf(a)};
        float r=rng.range(.0119f,.0138f);
        float bias=tilt*r*v.z;
        rings[0][i]=v*.0082f-Y*.098f;
        rings[1][i]=v*.0098f-Y*.096f;
        rings[2][i]=v*.0118f+Y*.084f;
        rings[3][i]=v*r+Y*(head+bias-rng.range(.001f,.0043f));
        rings[4][i]=v*(r-rng.range(.0009f,.0023f))+Y*(head+bias);
    }
    skin(m,rings,WOOD,[](int,int){return 0x6e5945u;},.97f);
    close(m,rings.front(),Y*-.098f,WOOD,false,0x665442);
    close(m,rings.back(),Y*head,WOOD,true,0x78604c);
    geo::slab(m,{.0028f,head-.009f,.011f},{.0028f,head-.009f,-.0102f},
                {.0028f,head+.0013f-.0102f*tilt,-.0102f},
                {.0028f,head+.0046f+.011f*tilt,.011f},.0055f,WOOD,.0007f,0xeac597);
}

// The heel has an actual level bearing and a squared nib before the
// diagonal begins. A broader plate spreads compression at the far end.
// The source +Y axis follows the grain between the two shoulders.
void knee(Mesh& m,int pattern) {
    Mesh cut;
    constexpr float xs[]={.070f,.075f,.103f,.111f,.116f,.145f,.208f,
                          .291f,.391f,.450f,.456f,.504f,.552f,.602f,.611f};
    std::vector<std::array<V3,8>> rings;
    Rng rng(994+pattern);
    for(float x:xs) {
        float y0=-.568f+std::max(x-.111f,0.f)*1.047f;
        float y1=-.025f+std::min(x-.456f,0.f)*1.035f;
        if(x==.070f) y0+=.004f;
        if(x==.611f) y0+=.003f;
        float half=.0565f+rng.range(-.0007f,.0007f)+.004f*saturate((.20f-x)/.084f);
        float b=std::min((y1-y0)*.32f,rng.range(.004f,.0075f));
        rings.push_back({V3{x,y0,-half+b},{x,y0,half-b},{x,y0+b,half},
                         {x,y1-b,half},{x,y1,half-b},{x,y1,-half+b},
                         {x,y1-b,-half},{x,y0+b,-half}});
    }
    skin(cut,rings,WOOD,[](int,int i){return i%2?0xb9a48fu:0xe6d9cdu;},.92f);
    close(cut,rings.front(),{.070f,-.49f,0},WOOD,false);
    close(cut,rings.back(),{.611f,-.036f,0},WOOD,true);
    geo::block(cut,{.530f,-.014f,0},{.202f,.031f,.133f},WOOD,.004f,0xb39d84);
    V3 through{.504f,-.056f,0};
    peg(cut,through-Z*.063f,through+Z*.063f,.0095f);
    geo::append(m,cut,rotZ(.25f*PI));
}

void leaves(Mesh& m,int n,bool shutter,int repair) {
    float step=shutter?.105f:.134f, h=shutter?.86f:2, d=shutter?.027f:.039f;
    Rng rng(key(Boards,n,shutter,repair));
    float p=0;
    for(int i=0;i<n;i++) {
        float next=(i+1)*step+(i+1==n?0:rng.range(-.010f,.010f));
        float z=rng.range(-.0015f,.0015f);
        float v=repair==3 && i==1?.98f:rng.range(.54f,.81f);
        Tint t=tint({v,v*rng.range(.91f,1.02f),v*rng.range(.88f,1.02f)});
        hewn(m,{(p+next)*.5f,h*.5f,z},{next-p-.001f,h,d},rng.next(),.0038f,t);
        if(i>0) // tongue in the joint keeps the boards light-tight
            geo::block(m,{p,h*.5f,0},{.016f,h-.010f,.010f},DARK_WOOD,.001f);
        p=next;
    }
    // A proud pivot stile is boreable for both hinge pins.
    geo::block(m,{.038f,h*.5f,0},{.069f,h-.003f,d+.009f},WOOD,.004f,0xb59f98);
}

void batten(Mesh& m,int n,bool shutter) {
    float step=shutter?.105f:.134f,w=n*step;
    float h=shutter?.063f:.091f,d=shutter?.024f:.035f;
    hewn(m,{0,w*.5f+.011f,d*.5f},{h,w-.044f,d},7281,.004f,0xc6bbac);
    for(int i=0;i<n;i++) {
        float x=(i+.5f)*step;
        float off=(i&1?1:-1)*h*.113f;
        peg(m,{off,x,-(shutter?.034f:.046f)},{off,x,d+.005f},shutter?.0055f:.008f);
    }
}

} // namespace

void Kit::door(const Affine& pose,std::string_view label,const Opening& o) {
    fit(pose,label,o,false);
}

void Kit::window(const Affine& pose,std::string_view label,const Opening& o) {
    fit(pose,label,o,true);
}

void Kit::fit(const Affine& pose,std::string_view label,const Opening& o,bool shutter) {
    if(!(o.width>.24f && o.height>.28f && o.depth>.07f))
        throw std::invalid_argument("architecture opening dimensions");
    float w=o.width,h=o.height,d=o.depth;
    float jamb=clamp(.095f*w,.044f,.178f);
    float sill=clamp(h*.045f,.047f,.092f);
    float lintel=clamp(h*.079f,.067f,.200f);
    float clearW=w-2*jamb,clearH=h-sill-lintel;
    Rng rng(o.seed);
    auto put=[&](MeshId id,const Affine& local,Tint t=WHITE) {
        s.place(id,pose*local,INHERIT,t,{},label);
    };
    // Inner ends of the sill and head fit between the masonry returns.
    // The projecting outer ends lap over both reveals.
    int age=shutter?0:o.seed%4;
    auto sillId=mesh(key(Sill,shutter,age),[&](Mesh& m){
        if(!shutter) return threshold(m,age);
        geo::ashlar(m,{0,.040f,-.174f},{1.004f,.08f,.366f},LIMESTONE,211,.008f);
        geo::ashlar(m,{0,.038f,.036f},{1.138f,.075f,.062f},LIMESTONE,737,.007f);
    });
    put(sillId,scale({w,sill/.08f,d/.35f}));
    auto head=mesh(key(Lintel),[](Mesh& m){
        hewn(m,{0,0,.175f},{.16f,1.004f,.356f},10891,.009f,0xa29e9a);
        hewn(m,{0,0,-.017f},{.164f,1.245f,.046f},521,.009f,0x8f8881);
        for(int side:{-1,1})
            peg(m,{0,side*.452f,.04f},{0,side*.452f,-.047f},.009f);
    });
    put(head,{Y*(lintel/.16f),X*w,-Z*(d/.35f),{0,h-.5f*lintel,0}},o.timber);
    for(int sign:{-1,1}) {
        int pattern=(o.seed+(sign==1?1:0))%6;
        auto jambId=mesh(key(Jamb,pattern),[&](Mesh& m){
            hewn(m,{-.05f,1,-.188f},{.102f,2.016f,.327f},113+pattern,.009f,0xaa988b);
            hewn(m,{-.053f,1,-.012f},{.109f,2.015f,.052f},791+pattern,.007f,0xb6b5b3);
            for(float y:{.093f,1.91f}) peg(m,{-.052f,y,-.034f},{-.052f,y,.020f},.0078f);
        });
        Affine frame=translate({sign*clearW*.5f,sill,0});
        put(jambId,frame*scale({-sign*jamb/.1f,clearH/2,d/.35f}),o.timber);
    }

    // A vertical pivot set into the sill and lintel clears both the
    // boards and their ledges as the leaf rotates through a right angle.
    float gap=shutter?.0065f:.009f;
    float leafW=clearW/(o.single?1:2)-gap*1.55f, leafH=clearH-.024f;
    float inset=std::min(shutter?.017f:.024f,leafW*.25f);
    float plane=shutter?-.062f:-d+.084f;
    float thick=shutter?.027f:.039f;
    float face=shutter?1:-1;
    float offset=shutter?.028f:.037f;
    float stopZ=plane-face*(.5f*thick+.018f);
    Tint stopColour=tone(o.timber,.60f);
    // A recessed frame stop covers the swing clearance on all four
    // edges. Its lower rail beds below the hollow in the threshold.
    for(float x:{-.5f*clearW+.012f,.5f*clearW-.012f})
        beam(pose,label,{x,sill-.005f,stopZ},{x,sill+clearH+.005f,stopZ},
             .058f,.034f,stopColour);
    for(float y:{sill+.009f,sill+clearH-.009f})
        beam(pose,label,{-.5f*clearW,y,stopZ},{.5f*clearW,y,stopZ},.034f,.052f,stopColour);
    int n=std::max(2,pieces(leafW,shutter?.105f:.134f));
    float widthScale=leafW/(n*(shutter?.105f:.134f));
    auto pivot=mesh(key(Pivot),socket);
    auto strap=mesh(key(Hinge),heel);
    auto pull=mesh(key(Pull),ringPull);
    auto rail=mesh(key(Rails,n,shutter),[&](Mesh& m){batten(m,n,shutter);});
    for(int leaf=0;leaf<(o.single?1:2);leaf++) {
        float sign=leaf?-1:1;
        float swing=clamp(leaf?o.right:o.left,0,PI*.5f)*sign*(shutter?-1:1);
        Affine hinge=translate({sign*(-clearW*.5f+gap+inset),sill,plane+face*offset});
        float k=std::min(shutter?.75f:1.f,leafW/.18f);
        put(pivot,hinge*scale({k,1,k}));
        put(pivot,hinge*translate(Y*clearH)*scale({k,-1,k}));
        Affine leafAxis=hinge*rotY(swing)*scale({sign,1,1});
        put(strap,leafAxis*scale({k,1,face*(shutter?.75f:1)}));
        put(strap,leafAxis*translate(Y*clearH)*scale({k,-1,face*(shutter?.75f:1)}));
        Affine panel=leafAxis*translate({-inset,.012f,-face*offset});
        int variant=int(rng.index(4));
        auto boards=mesh(key(Boards,n,shutter,variant),[&](Mesh& m){leaves(m,n,shutter,variant);});
        put(boards,panel*scale({widthScale,leafH/(shutter?.86f:2),1}),o.timber);
        for(float level:{.17f,.83f}) {
            Affine bar{-Y,X*widthScale,Z*face,{0,level*leafH,face*(.5f*thick-.002f)}};
            put(rail,panel*bar,o.timber);
        }
        float pullY=std::min(leafH*.54f,shutter?.56f:1.14f);
        float handle=std::min(shutter?.083f:.112f,leafW*.34f);
        Affine boss=translate({leafW-handle,pullY,-face*thick*.5f});
        put(pull,panel*boss*scale({k,k,-face*k}));
        // Fix the overlapping meeting strip to the leaf that closes
        // first. Its narrower edge always follows the opposite leaf.
        if(!o.single && leaf==int(o.left>o.right)) {
            float z=-face*(.5f*thick+.009f);
            beam(pose*panel,label,{leafW-.005f,0,z},{leafW-.005f,leafH,z},
                 .056f,.024f,stopColour);
        }
    }
    if(!shutter && o.left<=0 && (o.single || o.right<=0)) {
        float y=sill+clearH*.457f;
        float w=.5f*(o.width-jamb);
        auto seat=mesh(key(BoltSeat),barSeat);
        auto pad=mesh(key(BoltKey),barKey);
        for(float sign:{-1,1}) {
            put(seat,translate({sign*w,y,-d}),o.timber);
            put(pad,translate({sign*.26f*clearW,y,-d+.017f})*scale({1,1,1.92f}),o.timber);
        }
        beam(pose,label,{-w-.097f,y,-d-.079f},{w+.097f,y,-d-.079f},
             .088f,.111f,tone(o.timber,.78f));
    }
}

void Kit::post(const Affine& pose,std::string_view label,const Post& p) {
    if(!(p.width>0 && p.height>2*p.width && p.left>=0 && p.right>=0))
        throw std::invalid_argument("architecture post dimensions");
    auto put=[&](MeshId id,const Affine& local,Tint t=WHITE){
        s.place(id,pose*local,INHERIT,t,{},label);
    };
    float k=p.width/.18f;
    Rng rng(p.seed);
    int variant=rng.index(7);
    auto foot=mesh(key(Foot,variant),[&](Mesh& m){
        footing(m,{},.346f,.112f,48+variant);
        footing(m,{0,.112f,0},.277f,.086f,290+variant);
    });
    put(foot,scale(k),tone(WHITE,rng.range(.82f,1)));
    auto pad=mesh(key(Packing),[](Mesh& m) {
        Mesh board;
        hewn(board,{},{.218f,.220f,.020f},782,.0028f,0xd3bfaf);
        geo::append(m,board,{},DARK_WOOD);
    });
    put(pad,Affine{Z*k,X*k,Y*k,{0,.208f*k,0}},p.timber);
    // The head, shaft and knee depth use a common vertical scale. This
    // preserves the exact seat height across continuously varying sizes
    // without a unique post mesh per building.
    float shaftHeight=p.height-.218f*k;
    int intervals=pieces(shaftHeight/k-.105f,.32f);
    float span=.32f*intervals;
    float sy=shaftHeight/(span+.105f);
    float reach=std::max(p.left,p.right);
    int station=std::clamp(pieces(.96f*reach/sy,.05f),5,int((span+.105f)*16));
    float drop=.05f*station;
    int sides=(p.left>0?2:0)|(p.right>0?1:0);
    auto shaft=mesh(key(Shaft,intervals,station,sides),[&](Mesh& m){
        stanchion(m,span,drop,sides);
    });
    Affine top=translate({0,p.height,0});
    put(shaft,top*scale({k,sy,k}),tone(p.timber,rng.range(.80f,1)));
    for(int i:{0,1}) if(sides&(1<<i)) {
        int shape=rng.index(5);
        auto id=mesh(key(Drawpin,shape),[&](Mesh& m){drawpin(m,shape);});
        V3 p{(i?-.049f:.049f)*k,-drop*sy*(1-.076f/.568f),0};
        float a=(i?-1:1)*rng.range(.30f,1.22f);
        put(id,top*translate(p)*rotX(.5f*PI)*rotY(a)*scale(k),tone(WHITE,.88f));
    }
    auto saddle=mesh(key(Saddle),[](Mesh& m){
        geo::block(m,{0,0,-.043f},{.208f,.368f,.086f},WOOD,.0065f,0xc7bdbd);
        geo::block(m,{0,0,-.092f},{.197f,.265f,.026f},DARK_WOOD,.0045f);
        peg(m,{-.111f,0,-.061f},{.111f,0,-.061f},.012f);
    });
    put(saddle,top*Affine{Z*k,X*k,Y*sy,{}},p.timber);
    auto brace=[&](float reach,float sign) {
        if(reach==0) return;
        int pattern=rng.index(4);
        auto id=mesh(key(Knee,pattern),[&](Mesh& m){knee(m,pattern);});
        float seat=.070f*k;
        float sx=std::max(reach-seat,.001f)/.550f;
        Affine fit=translate(X*(sign*seat))*scale({sign*sx,drop*sy/.568f,k})
                  *translate(X*-.070f);
        put(id,top*fit*rotZ(-.25f*PI),p.timber);
    };
    brace(p.left,-1);
    brace(p.right,1);
}

} // namespace polis::arch
