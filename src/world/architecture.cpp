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
    Sill, Jamb, Lintel, Boards, Rails, Pull, Pivot, Scarf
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

// Long timbers are hewn along +Y. A changing octagonal section lets
// the bevels widen over a knock and narrow again. On selected faces
// one drying check opens into a V near the end grain.
void hewn(Mesh& m,V3 centre,V3 size,uint32_t seed,float bevel,Tint colour) {
    Rng rng(seed);
    float b=std::min(bevel,mincomp(size)*.15f);
    float span=size.y, end=b*.84f/span;
    const float station[]={0,end,.058f,.139f,.287f,.51f,.697f,.852f,.931f,1-end,1};
    std::array<V3,20> lower{},upper{};
    std::array<Tint,20> wood{};
    struct Check { float x,extent,width; bool upper; };
    Check split[4];
    for(auto& c:split)
        c={rng.range(-.41f,.41f),rng.chance(.64f)?rng.range(.10f,.32f):0,
           rng.range(.22f,.51f),rng.chance(.5f)};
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
            float amount=c.extent?saturate(1-(c.upper?1-t:t)/c.extent):0;
            if(endFace) amount=0;
            float pos=c.x*(width-1.35f*b)+rng.range(-.31f,.31f)*b*amount;
            float mouth=b*(.117f+c.width*amount);
            V3 face=mid+v*(depth-retreat);
            int a=5*side;
            upper[a]=face-u*(width-left-retreat);
            upper[a+1]=face+u*(pos-mouth);
            upper[a+2]=face+u*pos-v*(.86f*amount*b);
            upper[a+3]=face+u*(pos+mouth);
            upper[a+4]=face+u*(width-right-retreat);
            wood[a]=wood[a+3]=colour;
            wood[a+1]=wood[a+2]=tone(colour,1-.68f*amount);
            wood[a+4]=tone(colour,rng.range(.87f,1.04f));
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
    float front=tread+rng.range(-.005f,.004f), warp=rng.range(-.0028f,.0028f);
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
    int chip=rng.chance(.13f)?int(rng.index(n-1))+1:-1;
    Profile p[3][15];
    for(int j=0;j<3;j++) for(int i=0;i<=n;i++) {
        auto& v=p[j][i];
        v=section(j,2.f*i/n-1);
        if(i==chip && j) {
            v.top.z-=.007f;
            v.under.z-=.004f;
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
    constexpr float seat=.128f, rafter=.130f, bed=rafter+.035f;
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
        float y=.077f+(r.lean && sign==-1?rise:0);
        line(plateEnd,y,z,.200f,.154f);
    }
    if(!r.lean)
        line(halfDeck,underside-.057f,0,.18f,.174f);

    int purlins=std::max(0,int(std::ceil(run/4.1f))-1);
    auto bearerHeight=[&](float distance){return underside-r.pitch*distance;};
    for(int i=0;i<=frames;i++) {
        bool end=i==0 || i==frames;
        if(r.lean && !purlins && !end) continue;
        float x=(float(i)/frames-.5f)*(r.length-.20f);
        member({x,.068f,-half+.046f},{x,.068f,half-.046f},.172f,.136f);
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
            // A short strut carries the ridge down to each tie.
            member({x,.131f,0},{x,underside-.129f,0},.139f,.145f);
            if(rise>.62f) for(int sign:{-1,1}) {
                float d=std::min(.56f*run,1.48f);
                member({x,.17f,sign*.035f},{x,bearerHeight(d)-.032f,sign*d},.104f,.112f);
            }
        }
        if(!end || r.gable==INHERIT) for(int j=1;j<=purlins;j++) {
            float d=run*j/(purlins+1), y=bearerHeight(d)-.144f;
            if(y>.156f) for(int sign=1;sign>=(r.lean?1:-1);sign-=2) {
                float z=apex+sign*d;
                member({x,.129f,z},{x,y,z},.140f,.142f);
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
            line(halfDeck,y,z,.147f,.178f);
        }
        float boardEnd=low-.065f, boardStart=r.lean?high:-.135f*r.pitch;
        float timberStart=r.lean?high+.016f:-.055f*r.pitch;
        float timberEnd=boardEnd-.005f;
        float timberLen=timberEnd-timberStart;
        // A principal rafter follows each truss plane, independently of
        // the spacing of the smaller, regularly set common rafters.
        for(int j=0;j<=frames;j++) {
            bool end=j==0 || j==frames;
            if(!end && r.lean && !purlins) continue;
            float x=(float(j)/frames-.5f)*(r.length-.20f);
            float width=end && r.gable!=INHERIT?.186f:.141f;
            beam(pose*f,label,{x,.057f,timberStart},{x,.057f,run/cs-.052f},
                 width,.152f,wood());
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
                    hewn(m,{x,len*.5f,-rafter*.5f},{.108f,len,rafter},
                         883+j,.008f,tone(WHITE,.84f+j*.046f));
                    peg(m,{x-.058f,len-.045f,-.090f},{x+.058f,len-.045f,-.090f},.009f);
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
        across(boardEnd+.016f,.133f,.035f,.064f);
        across(boardEnd+.016f,bed+.009f,.037f,.019f);
        if(r.lean) across(high+.025f,.112f,.052f,.193f);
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

void ringPull(Mesh& m) {
    // Forged eye riveted through a disc. The free ring hangs in its eye.
    Mesh disc;
    geo::lathe(disc,{},{{-.004f,.034f},{.002f,.039f},{.006f,.037f},
                         {.006f,.026f},{.010f,.022f},{.010f,.014f}},BRONZE,20);
    geo::append(m,disc,rotX(PI*.5f));
    std::vector<geo::Knot> grip;
    for(int i=0;i<24;i++) {
        float a=i*TAU/24;
        grip.push_back({{.047f*sinf(a),.047f*(cosf(a)-1),.025f+.010f*cosf(a)},
                        .006f-.001f*cosf(a)});
    }
    grip.push_back(grip.front());
    geo::tube(m,grip,IRON,8);
    geo::tube(m,{{{0,-.010f,0},.0055f},{{0,-.011f,.034f},.0055f},
                 {{0,-.007f,.044f},.005f},{{0,.004f,.046f},.005f},
                 {{0,.011f,.038f},.005f},{{0,.010f,0},.0055f}},BRONZE,7);
    for(int sign:{-1,1})
        peg(m,{.029f*sign,0,0},{.029f*sign,0,.009f},.0038f,IRON);
}

void socket(Mesh& m) {
    geo::lathe(m,{},{{0,.024f},{.003f,.025f},{.005f,.023f},{.005f,.015f},
                    {.009f,.014f},{.010f,.010f},{.035f,.010f}},BRONZE,12);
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
    auto sillId=mesh(key(Sill),[](Mesh& m){
        geo::ashlar(m,{0,.040f,-.174f},{1.004f,.08f,.366f},LIMESTONE,211,.008f);
        geo::ashlar(m,{0,.038f,.036f},{1.138f,.075f,.062f},LIMESTONE,737,.007f);
    });
    put(sillId,scale({w,sill/.08f,d/.35f}));
    auto head=mesh(key(Lintel),[](Mesh& m){
        geo::ashlar(m,{0,0,.175f},{.16f,1.004f,.356f},WOOD,10891,.009f,0xa29e9a);
        hewn(m,{0,0,-.017f},{.164f,1.245f,.046f},521,.009f,0x8f8881);
        for(int side:{-1,1})
            peg(m,{0,side*.452f,.04f},{0,side*.452f,-.047f},.009f);
    });
    put(head,{Y*(lintel/.16f),X*w,-Z*(d/.35f),{0,h-.5f*lintel,0}},o.timber);
    auto jambId=mesh(key(Jamb),[](Mesh& m){
        geo::ashlar(m,{-.05f,1,-.188f},{.102f,2.007f,.327f},WOOD,113,.006f,0xaa988b);
        hewn(m,{-.053f,1,-.012f},{.109f,2.006f,.052f},791,.007f,0xb6b5b3);
        for(float y:{.093f,1.91f}) peg(m,{-.052f,y,-.034f},{-.052f,y,.020f},.0078f);
    });
    for(int sign:{-1,1}) {
        Affine frame=translate({sign*clearW*.5f,sill,0});
        put(jambId,frame*scale({-sign*jamb/.1f,clearH/2,d/.35f}),o.timber);
    }

    // A vertical pivot set into the sill and lintel clears both the
    // boards and their ledges as the leaf rotates through a right angle.
    float gap=shutter?.0065f:.009f;
    float leafW=clearW/(o.single?1:2)-gap*1.55f, leafH=clearH-.024f;
    float inset=std::min(shutter?.043f:.060f,leafW*.32f);
    float plane=shutter?-.048f:-d+.063f;
    float thick=shutter?.027f:.039f;
    int n=std::max(2,pieces(leafW,shutter?.105f:.134f));
    float widthScale=leafW/(n*(shutter?.105f:.134f));
    auto pivot=mesh(key(Pivot),socket);
    auto pull=mesh(key(Pull),ringPull);
    auto rail=mesh(key(Rails,n,shutter),[&](Mesh& m){batten(m,n,shutter);});
    for(int leaf=0;leaf<(o.single?1:2);leaf++) {
        float sign=leaf?-1:1;
        float swing=clamp(leaf?o.right:o.left,0,PI*.5f)*sign*(shutter?-1:1);
        Affine hinge=translate({sign*(-clearW*.5f+gap+inset),sill,plane});
        float k=shutter?.75f:1.f;
        put(pivot,hinge*scale({k,1,k}));
        put(pivot,hinge*translate(Y*clearH)*scale({k,-1,k}));
        Affine panel=hinge*rotY(swing)*scale({sign,1,1})*translate({-inset,.012f,0});
        int variant=int(rng.index(4));
        auto boards=mesh(key(Boards,n,shutter,variant),[&](Mesh& m){leaves(m,n,shutter,variant);});
        put(boards,panel*scale({widthScale,leafH/(shutter?.86f:2),1}),o.timber);
        float face=shutter?1:-1;
        for(float level:{.17f,.83f}) {
            Affine bar{-Y,X*widthScale,Z*face,{0,level*leafH,face*(.5f*thick-.002f)}};
            put(rail,panel*bar,o.timber);
        }
        float pullY=std::min(leafH*.54f,shutter?.56f:1.14f);
        float offset=std::min(shutter?.055f:.073f,leafW*.23f);
        Affine boss=translate({leafW-offset,pullY,-face*thick*.5f});
        put(pull,panel*boss*scale({k,k,-face*k}));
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
    auto foot=mesh(key(Foot),[](Mesh& m){
        geo::ashlar(m,{0,.056f,0},{.346f,.112f,.341f},LIMESTONE,48,.013f);
        geo::ashlar(m,{0,.154f,0},{.265f,.087f,.269f},LIMESTONE,291,.0075f);
        geo::block(m,{0,.205f,0},{.214f,.019f,.216f},DARK_WOOD,.003f);
    });
    put(foot,scale(k),tone(WHITE,rng.range(.82f,1)));
    beam(pose,label,{0,.209f*k,0},{0,p.height-.068f*k,0},p.width,p.width,
         tone(p.timber,rng.range(.70f,.99f)));
    auto saddle=mesh(key(Saddle),[](Mesh& m){
        geo::block(m,{0,0,-.043f},{.208f,.368f,.086f},WOOD,.0065f,0xc7bdbd);
        geo::block(m,{0,0,-.092f},{.197f,.265f,.026f},DARK_WOOD,.0045f);
        peg(m,{-.111f,0,-.061f},{.111f,0,-.061f},.012f);
    });
    Affine top=translate({0,p.height,0});
    put(saddle,top*Affine{Z*k,X*k,Y*k,{}},p.timber);
    // Both ends of a knee are cut to bear flat against the shaft or
    // beam. Pegged tenons run into the faces, beyond the bearing line.
    auto brace=[&](float reach,float sign) {
        if(reach==0) return;
        auto knee=mesh(key(Knee),[](Mesh& m){
            Mesh cut;
            geo::slab(cut,{.061f,-.568f,.055f},{.620f,0,.055f},
                      {.474f,0,.055f},{.061f,-.420f,.055f},.110f,WOOD,.006f);
            for(auto p:{V3{.112f,-.442f,0},V3{.485f,-.062f,0}})
                peg(cut,p-Z*.060f,p+Z*.060f,.009f);
            geo::append(m,cut,rotZ(.25f*PI));
        });
        // Keep the lower cut embedded 29 mm into a nominal post even
        // when the shaft and knee reach are varied independently.
        float seat=std::min(.061f*k,.3f*reach);
        Affine fit=translate(X*(sign*seat))*scale({sign*(reach-seat)/.559f,reach/.62f,k})
                  *translate(X*-.061f);
        put(knee,top*fit*rotZ(-.25f*PI),p.timber);
    };
    brace(p.left,-1);
    brace(p.right,1);
}

} // namespace polis::arch
