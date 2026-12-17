#include "world.hpp"
#include "terrain.hpp"
#include "architecture.hpp"
#include "props.hpp"
#include "geom.hpp"
#include "cameras.hpp"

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
void survey(){
    for(float x=86;x<=118;x+=.25f) {
        float peak=-100;
        for(float z=46.4f;z<=49.61f;z+=.05f) peak=std::max(peak,ground(x,z));
        std::fprintf(stderr,"%5.2f %.3f\n",x,peak);
    }
    for(float z=4;z<=124;z+=.5f) {
        std::fprintf(stderr,"z %5.2f",z);
        for(float x:{86.f,90.f,95.f,97.f,98.f,98.5f,99.f,99.5f,100.f,102.f,104.f,104.5f,105.f,105.5f,106.f,107.f,109.f,114.f,118.f}) std::fprintf(stderr," %5.2f",ground(x,z));
        std::fprintf(stderr,"\n");
    }
}

using geo::Rng;
using props::Item;
using Label=std::string_view;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr unsigned seed=0x79d362ca;
constexpr Label ascent="potters.stair", crossway="potters.crossing",grit="potters.grit",
    bank="potters.retaining", paving="potters.threshold", walls="potters.wall", stone="potters.socle",
    repair="potters.render", door="potters.doors", shutter="potters.shutters", roof="potters.tiles",
    lean="potters.gallery", loft="potters.loft",steps="potters.flight", yard="potters.yard",
    trestle="potters.trestle", drying="potters.unfired", store="potters.rack", thrown="potters.amphora",
    wheel="potters.wheel", kiln="potters.kiln", fuel="potters.wood", crockery="potters.tableware",
    bench="potters.stool", bowl="potters.basin", hearth="potters.hearth", hook="potters.laundry",
    water="potters.cistern", sill="potters.drain", flowers="potters.herbs";
constexpr float thick=.38f;
Affine at(float x,float y,float z) { return translate({x,y,z}); }
Affine street(int side) { return {X*side,Y,Z,{102.f+side*2.f,0,0}}; }
Affine west(float x,float y,float z) { return {Z,Y,-X,{x,y,z}}; }
Affine east(float x,float y,float z) { return {-Z,Y,X,{x,y,z}}; }
Affine north(float x,float y,float z) { return {-X,Y,-Z,{x,y,z}}; }
Tint fade(Tint t,float f) {return tint(untint(t)*f);}
float midpoint(float a,float b) {return .5f*(a+b);}

// Keep the top grain continuous over a worn edge. A closed loop around
// a rectangular grid keeps seams and splits local to their cause.
enum Dress {Rubble, Paver, Tread, Cap};
constexpr Tint laneMix=0x9f999d, floorMix=0xcbb294;
float bell(float x) {return expf(-x*x);}
float ease(float x) {float t=saturate(x); return t*t*(3-2*t);}
template<class Pt>
void surface(Mesh& m,int nx,int nz,Pt point,Mat mat,Tint tint) {
    auto normal=[&](int i,int j) {
        return normalize(cross(point(i,std::min(j+1,nz))-point(i,std::max(j-1,0)),
            point(std::min(i+1,nx),j)-point(std::max(i-1,0),j)));
    };
    for(int j=0;j<nz;j++) for(int i=0;i<nx;i++) {
        V3 a=point(i,j),b=point(i,j+1),c=point(i+1,j+1),d=point(i+1,j);
        auto na=normal(i,j),nb=normal(i,j+1),nc=normal(i+1,j+1),nd=normal(i+1,j);
        auto facet=[&](V3 u,V3 v,V3 w,V3 x,V3 y,V3 z) {
            auto ng=normalize(cross(v-u,w-u));
            m.smooth(u,v,w,dot(ng,x)>.64f?x:ng,dot(ng,y)>.64f?y:ng,dot(ng,z)>.64f?z:ng,mat,tint);
        };
        if(length2(a-c)<length2(b-d)) { facet(a,b,c,na,nb,nc);facet(c,d,a,nc,nd,na); }
        else {facet(a,b,d,na,nb,nd);facet(b,c,d,nb,nc,nd);}
    }
}
Mesh dressed(Dress kind,unsigned variant) {
    Mesh m;
    Rng r(seed+3949*kind+variant);
    if(kind==Rubble) {
        // A quarry fragment breaks independently on the loaded top,
        // the foot and the exposed face. Its fractures die away inside
        // the bed instead of following one silhouette down the face.
        constexpr int sides=12;
        V3 last[sides*4]{},ring[sides*4];
        float chip[4],depth[4],pitch[4],corner[4];
        for(int j=0;j<4;j++) {
            chip[j]=r.range(-.411f,.411f);
            depth[j]=r.range(.017f,.086f);
            pitch[j]=r.range(-.166f,.21f);
            corner[j]=r.range(.025f,.112f);
        }
        float levels[]={-1,-.965f,-.889f,-.688f,-.39f,-.18f,-.064f,-.022f,0};
        for(int k=0;k<9;k++) {
            for(int side=0;side<4;side++) {
                V3 normal[]={-Z,X,Z,-X},n=normal[side],along=cross(n,Y);
                float y=levels[k];
                float loss=std::max(0.f,1+std::max(y,-1-y)*7);
                for(int j=0;j<sides;j++) {
                    float x=mix(-.5f+corner[side],.5f-corner[(side+1)%4],
                        (j+(j&&j<sides-1?r.range(-.234f,.244f):0))/(sides-1));
                    float breakage=depth[side]*bell(11*(x-chip[side]+pitch[side]*y))*bell((y+.115f)*3.2f);
                    float drift=.008f*cosf(x*8+y*4+side+variant)+.007f*cosf(x*7-y*7);
                    float radius=.497f-loss*r.range(.021f,.052f)-breakage+drift+r.range(-.007f,.007f);
                    float seat=k==8||k==0?.003f:k==7?.009f:.021f;
                    ring[sides*side+j]=n*radius+along*x+Y*(y+r.range(-seat,seat)-breakage*.53f);
                }
            }
            for(int j=0;j<sides*4;j++) {
                int next=(j+1)%(4*sides);
                if(k) m.quad(last[j],ring[j],ring[next],last[next],LIMESTONE,
                    fade(k<3?0xd0c1b2:0xfffcf9,r.range(.942f,1)));
                if(!k)m.tri(-Y,ring[j],ring[next],LIMESTONE,0x9e8c76);
                if(k==8)m.tri({},ring[next],ring[j],LIMESTONE);
            }
            std::copy_n(ring,sides*4,last);
        }
        return m;
    }
    constexpr int n=16;
    V3 grid[n+1][n+1]{};
    float cuts[]={-.5f,-.479f,-.448f,-.403f,-.347f,-.268f,-.183f,-.099f,0,
                        .086f,.166f,.273f,.348f,.404f,.449f,.481f,.50f};
    float age=r.range(.6f,1.36f)*(kind==Cap?.58f:1);
    float breakX=r.range(-.386f,.39f),skew=r.range(-.054f,.054f);
    float hollow=r.range(-.19f,.19f);
    float c[4]={r.range(.012f,.052f),r.range(.009f,.091f),r.range(.02f,.085f),r.range(.019f,.064f)};
    for(int i=0;i<=n;i++) for(int j=0;j<=n;j++) {
        float u=cuts[i],v=cuts[j];
        float edge=ease((fabsf(u)-.32f)*5.55f),lip=ease((fabsf(v)-.32f)*5.55f);
        float corner=c[(i<n/2)*2+(j<n/2)]*ease((fabsf(v)+fabsf(u)-.865f)*7.41f);
        float loss=age*bell((u-breakX+skew*(v-.5f))*19)*ease((v-.315f)*5.4f);
        float nick=age*bell((u+.232f-.092f*sinf(3*variant))*32)*ease((v-.39f)*9);
        float walk=kind==Tread?age*bell((u-hollow)*3.68f)*ease((v+.28f)*1.39f):0;
        float x=u*(1-corner-r.range(.001f,.022f)*edge);
        float z=v*(1-corner-.097f*loss-.052f*nick-r.range(.004f,.027f)*lip);
        if(kind==Tread||kind==Paver) {
            z+=.026f*age*cosf(5*u+variant)*lip;
            x+=.018f*sinf(5*v+variant)*edge;
        }
        float bevel=ease((std::max(fabsf(u),fabsf(v))-.446f)*18.52f);
        float y=-.157f*loss-.105f*nick-.046f*walk-.084f*corner
                -bevel*r.range(.026f,.082f)*age+r.range(-.014f,.003f)*(edge+lip+.21f);
        grid[i][j]={x,y,z};
    }
    surface(m,n,n,[&](int i,int j){return grid[i][j];},LIMESTONE,WHITE);
    for(int side=0;side<4;side++) {
        std::array<V3,6> prev{};
        for(int i=0;i<=n;i++) {
            V3 p=side==0?grid[i][0]:side==1?grid[n][i]:side==2?grid[n-i][n]:grid[0][n-i];
            V3 radial={p.x,0,p.z};
            float damage=age*r.range(0,.022f);
            std::array<V3,6> cut={radial*(.941f-damage)-Y*r.range(.967f,1.014f),
                radial*(1-damage*.31f)-Y*r.range(.85f,.92f),
                radial*(1-damage*.39f)-Y*r.range(.529f,.705f),
                radial*(1.016f-damage)-Y*r.range(.345f,.414f),
                p+radial*.019f-Y*r.range(.047f,.074f),p};
            if(i==0||i==n) {
                cut={radial*.94f-Y,radial*.98f-Y*.89f,radial-Y*.641f,radial-Y*.39f,
                    p+radial*.019f-Y*.059f,p};
            }
            if(i) {
                m.tri(-Y,prev[0],cut[0],LIMESTONE,0xb4a597);
                for(int k=0;k<5;k++)
                    m.quad(prev[k],prev[k+1],cut[k+1],cut[k],LIMESTONE,
                            fade(k<2?0x827566:k<4&&kind==Tread?0x948274:0xfff6ee,r.range(.89f,1)));
            }
            prev=cut;
        }
    }
    return m;
}

// Short shell fractures. The rough back is buried, the flaked front
// rises only a few millimetres above the local plane of compacted dust.
void fragment(Mesh& m,Rng& g,V3 p,float r,Mat mat,Tint colour,float height=1) {
    int n=5+g.index(3);
    float a=g.range(-PI,PI),aspect=g.range(.33f,.95f),h=height*g.range(.16f,.57f);
    V3 axis{cosf(a),0,sinf(a)},crosswise=cross(axis,Y);
    V3 top=p+Y*(h*r);
    V3 hi[7],lo[7],mid[7];
    for(int i=0;i<n;i++) {
        float b=TAU*(i+g.range(-.21f,.18f))/n;
        V3 v=(axis*cosf(b)+crosswise*(aspect*sinf(b)))*(g.range(.64f,1.f)*r);
        hi[i]=top+v*g.range(.39f,.91f)-Y*(h*r*g.range(.02f,.69f));
        mid[i]=p+v+Y*(h*r*g.range(-.31f,.16f));
        lo[i]=p+v*.76f-Y*(r*.67f);
    }
    for(int i=0;i<n;i++) {
        int j=(i+1)%n;
        m.tri(top,hi[j],hi[i],mat,colour);
        m.quad(mid[i],hi[i],hi[j],mid[j],mat,colour);
        m.quad(lo[i],mid[i],mid[j],lo[j],mat,fade(colour,.87f));
        m.tri(p-Y*(r*.67f),lo[i],lo[j],mat,colour);
    }
}
// Timbers are hewn along local +Y. The sections narrow at the ends
// and open along small drying checks on two faces.
Mesh board(unsigned k) {
    Mesh m;
    Rng r(seed+1303*k);
    V3 ring[10][20];
    float cuts[]={-.5f,-.493f,-.46f,-.41f,-.09f,.25f,.39f,.43f,.494f,.5f};
    float a=r.range(-.3f,.3f),b=r.range(-.3f,.3f);
    for(int i=0;i<10;i++) {
        float t=cuts[i];
        for(int j=0;j<4;j++) {
            V3 u[]={X,Z,-X,-Z},v[]={-Z,X,Z,-X};
            float loss=i==0||i==9?.048f:0;
            float q=.5f-loss-r.range(.042f,.096f);
            float split=std::max(0.f,((j%2?-t:t)-.386f)*8);
            V3 c=Y*t+v[j]*(.5f-loss-r.range(0,.008f));
            float crack=(j%2?a:b)+r.range(-.013f,.013f);
            float gap=.008f+.016f*split;
            auto w=&ring[i][5*j];
            w[0]=c-u[j]*q; w[1]=c+u[j]*(crack-gap);
            w[2]=c+u[j]*crack-v[j]*split*.14f;
            w[3]=c+u[j]*(crack+gap); w[4]=c+u[j]*q;
        }
    }
    for(int i=0;i<20;i++) {
        int j=(i+1)%20;
        m.tri(-Y*.5f,ring[0][i],ring[0][j],WOOD,0xc6ae9a);
        m.tri(Y*.5f,ring[9][j],ring[9][i],WOOD,0xc6ae9a);
        for(int k=0;k<9;k++)
            m.quad(ring[k][i],ring[k+1][i],ring[k+1][j],ring[k][j],WOOD,
                (i%5==1||i%5==2)&&(k<2||k>5)?0x97775c:WHITE);
    }
    return m;
}
struct Level {float a,b,y;};
struct District {
    World& w;
    Scene& s;
    arch::Kit arch;
    props::Kit pots;
    Rng g{seed};
    std::map<unsigned,MeshId> saved;
    std::vector<Level> treads;
    explicit District(World& world):w(world),s(w.s),arch(s),pots(s) {}
    void use(Label name,const Affine& f,Mesh m) {
        if(m.tris.empty()) return;
        s.place(s.addMesh(name,std::move(m)),f);
    }
    template<class Fn> void part(Label name,const Affine& f,unsigned key,Fn fn,Mat mat=INHERIT,Tint col=WHITE) {
        if(!saved.count(key)) saved[key]=s.addMesh(name,fn());
        s.place(saved.at(key),f,mat,col,{},name);
    }
    void solid(Label name,const Affine& f,V3 lo,V3 hi,Mat mat,Tint col=WHITE,bool bevel=false) {
        if(mincomp(hi-lo)<.00001f) throw std::logic_error("empty structural member "+std::string(name));
        part(name,f*translate((lo+hi)*.5f)*scale(hi-lo),100+bevel,[&] {
            Mesh m;
            geo::block(m,{},V3(1),PLASTER,bevel?.008f:0);
            return m;
        },mat,col);
    }
    void block(Label name,const Affine& f,Dress type,V3 top,V3 size,Tint col=WHITE,Mat mat=LIMESTONE) {
        auto variant=g.index(15);
        part(name,f*translate(top)*scale(size),1000+type*20+variant,
            [&]{return dressed(type,variant);},mat,col);
    }
    void timber(Label name,const Affine& f,V3 from,V3 to,float width,float h,Tint col=WHITE,V3 up=Y) {
        V3 a=normalize(to-from);
        if(fabsf(dot(up,a))>.999f) up=Z;
        V3 side=normalize(cross(a,up));
        auto variant=g.index(8);
        part(name,f*Affine{side*width,to-from,cross(side,a)*h,(from+to)*.5f},200+variant,
            [&]{return board(variant);},WOOD,fade(col,g.range(.81f,1)));
    }
    void pin(Label name,const Affine& f,V3 pos,V3 axis,float radius,Mat mat=DARK_WOOD) {
        auto v=normalize(axis);
        auto u=normalize(cross(v,fabsf(v.y)>.99f?Z:Y));
        part(name,f*Affine{u*radius,axis,cross(u,v)*radius,pos},221,[] {
            Mesh m;
            geo::lathe(m,{},{{-.5f,.74f},{-.482f,.97f},{-.376f,1},{.4f,1},{.485f,.88f},{.5f,.67f}},WOOD,12);
            return m;
        },mat);
    }
    // The yard has its own turner. Pull the handle from two apertures
    // in the outer wall, keeping the lining continuous behind both joins.
    static Mesh leatherHard(bool jug,int variant) {
        struct Section {float y,r;};
        // Heights and radii in millimetres, measured up from the foot.
        std::vector<Section> profile={{6,39},{5,61},{2,68},{.3f,73},{0,79},{.5f,86},{2,90},
            {5,93},{9,94},{13,92},{16,88},{18,83},{21,79},{24,78},{28,79},{33,83},{38,88},
            {51,99},{69,112},{88,124},{111,138},{135,150},{164,160},{192,168},{224,175},
            {241,176},{259,177},{269,177},{272,177},{276,176.6f},{286,175},{295,173},
            {302,171},{306,170},{315,167},{323,164},{328,162}};
        const int lower=int(profile.size())+4;
        auto append=[&](std::initializer_list<Section> knots){profile.insert(profile.end(),knots);};
        append({{333,160},{338,158},{343,155},{348,152},{353,148},{358,144},{363,139},
                 {368,133},{373,126},{378,118},{383,108},{388,98},{394,89},{400,82},{407,77}});
        const int upper=int(profile.size())+4;
        append({{412,75},{416,74},{420,73.5f},{424,73.3f},{428,73.5f},{432,73.9f},
            {436,74.5f},{440,75.5f},{444,76.8f},{449,79},{454,82},{458,85}});
        int startLip=int(profile.size());
        append({{461,89},{464,94},{467,97},{470,99},{474,100},{478,100},{481,99},
                {484,97},{487,94},{489,91},{490,87},{489,83},{486,80},{481,77},
                {475,75},{469,73}});
        int inside=int(profile.size());
        append({{461,71},{450,68},{438,65},{426,63},{412,65},{402,70},{391,79},
            {380,98},{369,117},{354,133},{337,148},{322,155},{304,161},{278,165},
            {249,166},{221,165},{193,158},{169,150},{144,140},{119,127},{94,112},
            {72,99},{56,86},{43,72},{34,62},{30,53},{29,38}});
        float phase=variant*1.762f+.27f;
        constexpr int n=128,hole=4;
        const int end=int(profile.size());
        auto dist=[](float col,float mid){
            float x=col-mid;
            return x< -n*.5f?x+n:x>n*.5f?x-n:x;
        };
        int roots[2]={jug?3*n/4:0,n/2},count=jug?1:2;
        struct Face{int i,j,k;Tint col; Mat mat;};
        std::vector<Face> faces;
        std::vector<V3> verts;
        auto push=[&](V3 p){verts.push_back(p);return int(verts.size())-1;};
        auto cell=[&](int a,int b,int c,int d,Tint colour,Mat mat=DRY_CLAY) {
            faces.push_back({a,b,c,colour,mat});faces.push_back({a,c,d,colour,mat});
        };
        auto ix=[&](int row,int col){return n*row+(col+n)%n;};
        float sx=jug?.616f:1,sy=jug?.651f:1;
        auto sculpt=[&](float row,float col) {
            // Round the boundaries of the thumb-sized sockets. The
            // clay to either side yields a little with the pull.
            float v=row,a=col;
            for(int k=0;k<count;k++)for(int y:{lower,upper}) {
                float x=dist(col,roots[k])/hole,h=(row-y)/hole;
                float edge=std::max(fabsf(x),fabsf(h));
                if(edge>=1.86f)continue;
                float roll=1-ease((edge-1)/.86f);
                float scale=std::max(1.f,edge);
                v-=hole*h*(1-sqrtf(1-.5f*x*x/(scale*scale)))*roll;
                a-=hole*x*(1-sqrtf(1-.5f*h*h/(scale*scale)))*roll;
            }
            int i=std::min(int(v),end-2);
            float y=mix(profile[i].y,profile[i+1].y,v-i);
            float radius=mix(profile[i].r,profile[i+1].r,v-i);
            float theta=a*TAU/n,t=y/490;
            V3 out{cosf(theta),0,sinf(theta)};
            float ring=bell((y-8)*.112f),toe=bell((y-23)*.083f);
            float foot=(.03f+.051f*cosf(phase))*ring-(.059f+.012f*variant)*toe;
            float belly=(.074f*sinf(phase)+.032f*cosf(phase*2))*bell((t-.36f)*4.75f);
            float neck=bell((t-.854f)*10.41f),lip=ease((t-.892f)*12);
            float wave=sinf(3*theta+phase)+.54f*sinf(6*theta-3*t+phase);
            float thumb=bell((1-cosf(7*theta+phase+.46f*sinf(3*theta)))*1.57f);
            float drag=bell((y-38+1.58f*cosf(2*theta+phase))*.397f);
            float fold=.72f*cosf(y*.237f+1.56f*sinf(theta+phase))+.33f*sinf(y*.56f+2*theta);
            float chip=bell((1-cosf(theta+phase*3))*112)+.59f*bell((1-cosf(theta-phase))*311);
            float spout=jug?powf(fmaxf(0,sinf(theta)),10.f)*ease((t-.85f)*7):0;
            float clay=1+belly+foot-.013f*drag+.014f*wave+.037f*sinf(phase)*bell((t-.683f)*7);
            clay+=neck*(.062f*cosf(phase)-.031f*thumb)+lip*(.072f*sinf(phase-2)+.012f*wave);
            if(jug)clay-=.152f*neck+.087f*lip;
            float rub=.45f*sinf(13*theta+y*.066f)+.34f*cosf(29*theta+phase);
            radius=radius*clay+.64f*fold+(ring+lip)*rub+17*spout-.99f*chip*(lip+ring);
            y+=ease(y*.093f)*(1.67f*wave+lip*(2.1f*sinf(theta+phase)+rub-2.71f*chip)
                +neck*(.94f-2.6f*thumb)+5*spout)+ring*2.6f*chip*ease(y*.21f);
            return .001f*(out*(radius*sx)+Y*(sy*y)+X*(1.83f*t*sinf(phase)));
        };
        for(int i=0;i<end;i++)for(int j=0;j<n;j++) push(sculpt(i,j));
        for(int i=0;i+1<end;i++)for(int j=0;j<n;j++) {
            bool opening=false;
            for(int k=0;k<count;k++)for(int y:{lower,upper})
                if(fabsf(i+.5f-y)<hole&&fabsf(dist(j+.5f,roots[k]))<hole)opening=true;
            if(opening)continue;
            float a=TAU*(j+.5f)/n;
            float y=profile[i].y;
            float damp=bell((y-63+24*sinf(2*a+phase))*.018f);
            float thumb=bell((1-cosf(a-2.6f))*4)*bell((y-330-16*cosf(a+phase))*.026f);
            float f=(i>inside?.83f:.986f)-.203f*damp-.136f*thumb
                +.024f*cosf(phase+y*.076f+.32f*cosf(a))+.041f*sinf(3*a+phase);
            // Iron-bearing slip follows the true waver of the rim.
            bool brush=variant==1||variant==4;
            bool rim=i>=startLip+1&&i<inside-2;
            bool band=!jug&&i<lower&&((y>=272&&y<276)||(y>=302&&y<306));
            Tint tone=fade(variant==3?0xc1a695:0xdaac89,f);
            bool wet=(brush && (rim||band))||(variant==2&&i<9);
            if(wet)tone=fade(variant==4?0xc38a64:0x86523a,.87f+.09f*cosf(a*3+phase));
            cell(ix(i,j),ix(i+1,j),ix(i+1,j+1),ix(i,j+1),tone,wet?CERAMIC:DRY_CLAY);
        }
        int bottom=push(Y*(sy*.006f)),top=push(Y*(sy*.028f));
        for(int j=0;j<n;j++) {
            faces.push_back({bottom,ix(0,j),ix(0,j+1),0x997657,DRY_CLAY});
            faces.push_back({top,ix(end-1,j+1),ix(end-1,j),0xc1967b,DRY_CLAY});
        }
        for(int k=0;k<count;k++) {
            int col=roots[k];
            float a=TAU*col/n,phi=phase+.713f*k;
            V3 radial{cosf(a),0,sinf(a)},side=cross(radial,Y);
            auto base=sculpt(lower,col),neck=sculpt(upper,col);
            float thick=(jug?.0082f:.0124f)*(1+.104f*sinf(phi)+.061f*cosf(3*phi));
            V3 heel=base+radial*(sx*(.021f+.003f*cosf(phi)))+Y*(sy*.029f);
            V3 head=neck+radial*(sx*(.041f+.009f*sinf(phi)))+Y*(sy*(.020f+.009f*cosf(phi)));
            auto path=[&](float t) {
                V3 p=heel+Y*(sy*.048f)+radial*(.0031f*sinf(phi));
                V3 q=head+radial*(sx*.036f)+Y*(sy*.009f);
                auto l=mix(heel,p,t),m=mix(p,q,t),r=mix(q,head,t);
                return mix(mix(l,m,t),mix(m,r,t),t)+side*(.0027f*sinf(PI*t)*sinf(phi));
            };
            // Reuse the exact boundary loops. The top loop runs the
            // other way around the strap as it returns to the neck.
            constexpr int slices=8*hole;
            std::array<int,slices> prior{};
            for(int layer=0;layer<=36;layer++) {
                std::array<int,slices> curr;
                float t=saturate((layer-6)/24.f);
                V3 p=path(t),along=normalize(path(t+.001f)-path(t-.001f)),up=normalize(cross(side,along));
                for(int j=0;j<slices;j++) {
                    int s=j/(2*hole),u=j%(2*hole)-hole;
                    int h=s==0?u:s==1?hole:s==2?-u:-hole;
                    int x=s==0?-hole:s==1?u:s==2?hole:-u;
                    int from=ix(lower+h,col+x),to=ix(upper-h,col+x);
                    if(layer==0){curr[j]=from;continue;}
                    if(layer==36){curr[j]=to;continue;}
                    float f=float(h)/hole,g=float(x)/hole;
                    float l=f*sqrtf(1-.5f*g*g),r=g*sqrtf(1-.5f*f*f);
                    float radius=thick*(.93f+.081f*cosf(t*TAU)+.042f*sinf(phi+5*l+6*t));
                    // Press the strap wider towards the thumb and thin
                    // the rising span. The neck join must pass below
                    // the rolled lip, even on the shortest jug.
                    V3 hold=p+up*(l*radius*(.94f-.107f*bell(r*4)))+side*(1.146f*r*radius);
                    if(layer<6||layer>30) {
                        bool start=layer<6;
                        float v=(start?layer:36-layer)/6.f;
                        V3 root=verts[start?from:to],centre=start?base:neck;
                        V3 d=start?along:-along;
                        auto i=mix(root,centre,start?.38f:.243f)+radial*(.0011f*sx);
                        auto a=mix(root,i,v),b=mix(i,hold-d*(sx*.011f),v),c=mix(hold-d*(sx*.011f),hold,v);
                        hold=mix(mix(a,b,v),mix(b,c,v),v);
                    }
                    curr[j]=push(hold);
                }
                if(layer)for(int j=0;j<slices;j++){
                    int next=(j+1)%slices;
                    float thumb=.94f+.058f*cosf(3*phi+layer*.22f+j*.16f);
                    cell(prior[j],prior[next],curr[next],curr[j],fade(variant==3?0xc1a695:0xdaac89,thumb));
                }
                prior=curr;
            }
        }
        // When surveying the assembly check that each directed edge
        // has exactly one mate, including the two seams of each strap.
        if(std::getenv("POLIS_POTTERS_BED")) {
            std::map<std::pair<int,int>,int> edges;
            for(auto f:faces) {
                ++edges[{f.i,f.j}]; ++edges[{f.j,f.k}]; ++edges[{f.k,f.i}];
            }
            for(auto [key,q]:edges) if(q!=1||!edges.contains({key.second,key.first}))
                throw std::logic_error("potters strap topology");
        }
        Mesh m;
        std::vector<V3> normals(verts.size());
        for(auto f:faces){
            auto n=normalize(cross(verts[f.j]-verts[f.i],verts[f.k]-verts[f.i]));
            for(auto j:{f.i,f.j,f.k})normals[j]+=n;
        }
        for(auto& n:normals)n=normalize(n);
        for(auto f:faces) m.smooth(verts[f.i],verts[f.j],verts[f.k],normals[f.i],normals[f.j],
            normals[f.k],f.mat,f.col);
        return m;
    }

    static Mesh vessel(Item item,int variant) {
        if(item==Item::DryJar||item==Item::DryJug)return leatherHard(item==Item::DryJug,variant);
        Scene blank;
        props::Kit kit(blank);
        kit.place(item,{},"potters.blank",variant);
        bool fired=item==Item::OpenAmphora;
        float height=fired?.71f:.115f;
        float phase=variant*1.661f;
        auto press=[&](V3 p) {
            float y=p.y/height,a=atan2f(p.z,p.x);
            float wave=.006f*sinf(3*a+phase)+.0035f*sinf(7*a+y*2)+.0018f*cosf(15*a-7*y);
            float mark=bell((p.y-.059f-.003f*sinf(a*2+phase))*419);
            float pinch=bell((1-cosf(a-2.18f-phase))*21);
            float loss=pinch*ease((p.y-height+.018f)*72);
            float blade=bell((p.y-.031f+.002f*cosf(a))*686);
            float curve=fired?(.057f-variant*.079f)*bell((y-.352f)*4.6f):
                (.116f*sinf(phase-.6f))*bell((y-.31f)*5.1f)+.081f*sinf(phase+1)*bell((y-.836f)*7);
            float r=1+ease(p.y*21)*(curve+wave-.029f*loss-.014f*mark-.012f*blade
                +.004f*sinf(191*p.y+1.76f*cosf(a-3*y)));
            float z=p.y+.0017f*y*sinf(a*3+phase)-.003f*loss;
            return V3{p.x*r+.002f*y*cosf(phase),z,p.z*r};
        };
        Mesh m;
        for(auto t:blank.tris) {
            V3 p=t.a+(t.e1+t.e2)/3;
            float a=atan2f(p.z,p.x),y=p.y/height;
            float fire=bell((y-.55f-.14f*cosf(a+phase))*3.9f)*bell((1+cosf(a+phase))*1.21f);
            float damp=bell((y-.143f-.04f*sinf(a*3+phase))*5.61f);
            float wet=bell((p.y-.038f+.005f*cosf(a*3+phase))*127);
            float swipe=bell((y-.669f-.014f*sinf(a+phase))*16.1f)*bell((1-cosf(a-3.23f))*1.97f);
            Tint tint=fade(t.tint,1-(fired?.46f*fire:.29f*damp+.19f*wet+.24f*swipe));
            if(fired) tint=polis::tint(untint(tint)*untint(variant?0xcca383u:0xb07c56u));
            V3 u=press(t.a),v=press(t.a+t.e1),w=press(t.a+t.e2);
            if(t.smooth==NONE) m.tri(u,v,w,t.mat,tint);
            else {
                auto n=blank.smooth[t.smooth];
                auto norm=[&](uint32_t packed,V3 p) {
                    V3 normal=unpackNormal(packed);
                    // Transport the measured wheel normal across the
                    // local change of surface tangents.
                    V3 t=normalize(cross(normal,fabsf(normal.y)>.99f?Z:Y)),b=cross(normal,t);
                    V3 q=press(p);
                    return normalize(cross(press(p+t*.00031f)-q,press(p+b*.00031f)-q));
                };
                m.smooth(u,v,w,norm(n.a,t.a),norm(n.b,t.a+t.e1),norm(n.c,t.a+t.e2),t.mat,tint);
            }
        }
        return m;
    }
    void pot(Item item,const Affine& f,Label label,V3 pos,float yaw=0,float size=1) {
        unsigned choice=g.next();
        auto pose=f*translate(pos)*rotY(yaw)*scale(size);
        if(label!=drying) {
            pots.place(item,pose,label,choice);
            return;
        }
        Rng r(choice+2268);
        bool match=pos.z==.722f;
        int variant=r.index(6);
        if(f.p.x>103.5f&&f.p.x<103.7f&&f.p.z<10) {
            int k=int(roundf((pos.z+.722f)/.36f));
            variant=(k+(pos.x<0?3:0))%6;
        }
        float rise=match?1:r.range(.846f,1.158f);
        float girth=match?1:r.range(.872f,1.012f);
        Tint colors[]={0xfff4dd,0xe6a679,0xffcb91,0xd5b6ae,0xda8462,0xfff1cc};
        part(label,pose*scale({girth,rise,girth}),3700+int(item)*10+variant,
            [=]{return vessel(item,variant);},INHERIT,match?0xffddbe:colors[variant]);
        // Lifting the pot leaves a footprint, a dragged crescent of
        // slip and a few flakes where the base has been trimmed.
        float foot=item==Item::DryJar?.092f:item==Item::DryBowl?.064f:.059f;
        part(label,pose*scale({foot*girth,1,foot*girth}),2720+variant,[=]{
            Rng dirt(seed+variant*421);
            Mesh m;
            for(int k=0;k<4;k++) {
                std::vector<geo::Knot> strip;
                float start=dirt.range(-PI,PI),end=start+dirt.range(.36f,1.27f),q=dirt.range(.986f,1.17f);
                for(int j=0;j<=21;j++) {
                    float a=mix(start,end,j/21.f);
                    float radius=q+.013f*sinf(a*8)+.08f*sinf(a*.5f);
                    V3 p={radius*cosf(a),-.0018f,radius*sinf(a)};
                    strip.push_back({p,.008f+.018f*sinf(PI*j/21)});
                }
                Mesh smear;
                geo::tube(smear,strip,DRY_CLAY,6,dirt.chance(.5f)?0x97775d:0xb1977f);
                geo::append(m,smear,scale({1,.098f,1}));
            }
            for(int j=0;j<11;j++) {
                float a=dirt.range(0,TAU),q=dirt.range(1,1.337f);
                fragment(m,dirt,{q*cosf(a),.0004f,q*sinf(a)},dirt.range(.014f,.058f),DRY_CLAY,0xb19372,.147f);
            }
            return m;
        });
    }
    void landing(float a,float b,float h) {
        if(!treads.empty()) {
            auto prev=treads.back();
            if(fabsf(prev.b-a)>.0003f||fabsf(prev.y-h)>.18f)
                throw std::logic_error("potters broken stair");
        }
        for(int i=0;i<=16;i++) {
            float y=ground(100+i*.25f,a);
            if(y>h-.001f) throw std::logic_error("potters grade "+std::to_string(a)+" at "+std::to_string(y-h));
        }
        treads.push_back({a,b,h});
    }
    void run(float end,float h,int count,float going) {
        float a=treads.back().b;
        float startH=treads.back().y;
        for(int i=1;i<=count;i++) {
            float b=i==count?end:a+going;
            landing(a,b,mix(startH,h,float(i)/count));
            a=b;
        }
    }
    // Split bed, including sides below the cut and a shallow compacted
    // channel. Stone backing is recessed behind the nose of the riser.
    template<class Fn> void bedding(Label label,Affine f,float x0,float x1,float z0,float z1,
                                     float bottom,float pitch,Fn level) {
        int nx=std::max(3,int(ceilf((x1-x0)/pitch))),nz=std::max(3,int(ceilf((z1-z0)/pitch)));
        std::vector<V3> grid((nx+1)*(nz+1));
        auto at=[&](int i,int j)->V3&{return grid[i+(nx+1)*j];};
        Rng r(seed+int(fabsf(f.p.y*1635)));
        for(int i=0;i<=nx;i++) for(int j=0;j<=nz;j++) {
            float x=mix(x0,x1,(i+((i&&i<nx)?r.range(-.245f,.245f):0))/nx);
            float z=mix(z0,z1,(j+((j&&j<nz)?r.range(-.245f,.245f):0))/nz);
            at(i,j)={x,level(x,z),z};
        }
        Mesh m;
        surface(m,nx,nz,at,SOIL,label==yard?floorMix:laneMix);
        if(label==ascent || label==crossway || label==yard) {
            // Seat the grains directly on the triangulated deposit.
            // The walking line contains chips ground nearly flat and
            // crumbs of the larger, sharper stones left at its edges.
            auto fragments=label==yard?yard:grit;
            bool pad=fabsf(f.p.y-19.36f)<.001f;
            for(int i=1;i<nx;i++)for(int j=1;j<nz;j++) {
                auto p=at(i,j);
                if(pad&&fabsf(p.x)<1.34f)continue;
                if(label==yard && (p.x<4.57f||p.x>9.88f||fabsf(p.z-73.4f)<2))continue;
                float path=label==yard?p.x-6.2f+.3f*cosf(p.z):p.x;
                float scatter=.21f+.1f*sinf(p.x*11+p.z*6)+.1f*cosf(p.z*21-p.x*5);
                if(!r.chance(scatter))continue;
                int k=r.index(32);
                float d=r.range(.009f,.027f)*(.68f+.41f*ease(fabsf(path)));
                auto q=normalize(cross(at(i,j+1)-at(i,j-1),at(i+1,j)-at(i-1,j)));
                V3 side=normalize(cross(q,X)),front=cross(q,side);
                auto grain=Affine{side,q,front,p}*rotY(r.range(-PI,PI))*scale(d);
                part(fragments,f*grain,8300+k,[=]{
                    Rng grit(seed+231*k);
                    Mesh m;
                    auto shade=fade(k%9?0xb5a79a:0xad8f73,grit.range(.51f,.99f));
                    fragment(m,grit,{},1,k%9?LIMESTONE:TERRACOTTA,shade,k%5?.76f:1.22f);
                    for(int t=0;t<k%6;t++)
                        fragment(m,grit,{grit.range(-1.25f,1.74f),-.07f,grit.range(-.76f,.63f)},
                            grit.range(.195f,.554f),SOIL,fade(shade,grit.range(.58f,1.18f)),.95f);
                    return m;
                });
            }
        }
        auto side=[&](V3 a,V3 b) {
            m.quad(a,b,{b.x,bottom,b.z},{a.x,bottom,a.z},SOIL,0x514853);
        };
        for(int i=0;i<nx;i++) {
            side(at(i,0),at(i+1,0));
            side(at(i+1,nz),at(i,nz));
        }
        for(int j=0;j<nz;j++) {
            side(at(nx,j),at(nx,j+1));
            side(at(0,j+1),at(0,j));
        }
        m.quad({x0,bottom,z0},{x1,bottom,z0},{x1,bottom,z1},{x0,bottom,z1},SOIL);
        use(label,f,std::move(m));
    }
    // Chips grade out into fines downhill of a small berm. Each berm
    // includes earth under and around the fractures, never loose spheres.
    void sweep(Affine f,Rng& rng,float size,float amount=1,Label label=grit) {
        int variant=rng.index(13);
        part(label,f*scale({size,size*amount,size}),810+variant,[=] {
            Rng r(seed+variant*31);
            Mesh m;
            // Each piece has a buried back and a visible broken face.
            // The smaller dirt clods fill between pieces of stone.
            for(int i=0;i<53;i++) {
                float t=r.unit(),x=r.range(-.137f,.137f),z=r.range(-.063f,.063f);
                float amount=.27f+.73f*bell((z-.029f*sinf(x*25+variant))*21);
                float size=(.005f+.036f*t*t*t*t)*amount;
                bool sherd=i<2 && variant%3==1;
                float h=-.0011f-r.range(.003f,.062f)*size;
                fragment(m,r,{x,h,z},sherd?.029f:size,sherd?TERRACOTTA:
                    r.chance(.47f)?SOIL:LIMESTONE,fade(0xd4c3b7,r.range(.46f,.97f)),sherd?.49f:1.12f);
            }
            for(int i=0;i<7;i++) {
                float x=r.range(-.118f,.118f),z=r.range(-.039f,.039f);
                fragment(m,r,{x,-.004f,z},r.range(.013f,.045f),SOIL,
                    fade(laneMix,r.range(.69f,1)),.743f);
            }
            return m;
        });
    }
    // +Z points downhill. The high points of the walk remain at the
    // nominal survey levels. Through routes have two scuffed tracks.
    void tread(Affine f,float radius,float length,bool entry,bool flat,bool cross) {
        Label name=cross?crossway:ascent;
        float depth=std::min(length,.56f);
        float phase=f.p.z+f.p.x;
        float traffic=flat?0.f:g.range(.51f,1.11f);
        if(!flat && int(f.p.z*1.4f)%3==0) traffic=1.55f;
        bool pad=fabsf(f.p.y-19.36f)<.001f;
        auto dish=[&](float x,float z){
            float track=x-.18f*sinf(phase+z);
            float heel=bell((fabsf(track)-.36f)*3.53f);
            if(cross) return (.012f*cosf(4*z+phase+x)-.019f*heel-.014f*bell(track*1.77f)
                +.009f*sinf(7*x+.46f*z))*ease(z*2.41f);
            return -traffic*(.022f*bell(.94f*track)+.013f*heel)
                *(.59f+.42f*ease((z-length+.6f)*2.2f));
        };
        auto height=[&](float x,float z) {
            float edge=radius-fabsf(x);
            float wear=dish(x,z);
            float a=.008f*sinf(z*8+phase-x*5)+.0049f*cosf(x*24+phase-z*17)+.0041f*sinf(x*51+z*36);
            float h=wear-.014f+a-.012f*cosf(phase+x*.94f-z*2.22f)
                +(.043f+.014f*cosf(z*11+x))*bell(edge*5);
            float fan=z-.058f*cosf(x*4.2f+phase)-.04f;
            h+=bell(fan*7)*(.036f+.017f*sinf(phase+x*9)+.009f*cosf(21*x));
            float drag=z-.264f+.064f*sinf(phase+x*3)+.032f*cosf(x*15-z*3.4f);
            h+=.017f*bell(drag*11)-.007f*bell((drag-.081f)*26);
            if(cross)h+=.011f+.012f*sinf(phase+x*7+z*3)+.009f*cosf(z*9.47f+x*2.99f);
            // Loose banks meet across the drop under the outer stones.
            float last=ease((z-length+.24f)*4.16f);
            h-=last*(.011f+.098f*bell(edge*6));
            if(pad) h*=ease((fabsf(x)-1.29f)*3.5f);
            if(entry && (length>10||f.p.z==4)) h*=ease(z*4);
            V3 p=point(f,{x,0,z});
            return std::max(h,std::min(.0f,ground(p.x,p.z)-p.y+.0021f));
        };
        bedding(name,f,-radius,radius,0,length-.131f,-.471f,.066f,height);
        // Every row reaches back into the track, in a broken bond.
        // A worn step slopes towards the worn middle of its neighbour.
        int rows=std::max(1,int(roundf(length/.614f)));
        float front=length;
        for(int j=0;j<rows;j++) {
            float rear=j==rows-1?0:length*(rows-j-1)/rows+g.range(-.084f,.082f);
            float x=-radius;
            while(x<radius-.001f) {
                float width=g.range(.31f,.877f);
                if(radius-x-width<.304f) width=radius-x;
                float centre=x+width*.5f;
                float deep=front-rear;
                float dx=g.range(-.017f,.043f);
                float dy=g.range(-.009f,.014f)-(j?g.range(-.004f,.023f):0);
                float y=dish(centre,front)+dy;
                float slope=(dish(x+width,front)-dish(x,front))/width+g.range(-.029f,.029f);
                float sink=g.range(-.012f,.027f)+(dish(centre,rear)-dish(centre,front))/deep;
                if(pad||f.p.z==4||f.p.z+length==124) y=sink=slope=0;
                float yaw=g.range(-.057f,.054f);
                if(cross) {
                    // Joint lines wander and fan out at the landings.
                    // Each face follows the same broken line as its
                    // neighbour on the adjoining course.
                    auto offset=[&](float z,float x){
                        if(z==0||z==length)return 0.f;
                        return .113f*sinf(phase+x*1.98f+z*1.3f)+.063f*cosf(4*x-z*2.3f);
                    };
                    float edge=front+offset(front,centre);
                    deep=edge-rear-offset(rear,centre);
                    dx+=edge-front;
                    yaw-=(offset(front,x+width)-offset(front,x)+offset(rear,x+width)-offset(rear,x))*.28f/width;
                    slope*=.68f;
                    sink*=.84f;
                }
                auto loc=f*at(centre,y+sink*deep*.5f,front+dx-deep*.5f)
                    *rotZ(slope)*rotX(sink)*rotY(yaw);
                block(name,loc,j?Paver:Tread,{},{width+.002f,.246f,deep+g.range(-.035f,.021f)},
                    fade(g.chance(.34f)?0x9a9298:0x9c98a7,g.range(.476f,.828f)));
                if(x>-radius) {
                    block(name,f,Rubble,{x,dish(x,front)-.034f,front-.154f},
                          {.155f,.234f,.167f},0x887e79,SOIL);
                    sweep(f*at(x,y-.006f,front-.112f)*rotY(PI*.5f),g,.469f,1.11f);
                }
                x+=width;
            }
            front=rear;
        }
        // Scatter the individual spalls along the actual local surface,
        // with small knolls of coarse uncrushed stone along the returns.
        for(int j=0;j<int((pad?8:53)*length)+18;j++) {
            float x=g.range(-radius+.034f,radius-.034f);
            if(pad&&fabsf(x)<1.31f)continue;
            float z=g.range(.022f,length-.131f);
            if(g.chance(.37f)) z*=.23f;
            float size=g.range(.008f,.033f)*(.62f+.93f*ease((fabsf(x)-.39f)*.91f));
            if(g.chance(.083f))size*=1.81f;
            int k=g.index(24);
            part(grit,f*at(x,height(x,z)-size*.146f,z)*rotY(g.range(-PI,PI))*scale(size),3340+k,
                [=]{
                    Mesh m;
                    Rng r(seed+k*212);
                    fragment(m,r,{},1,k%9==1?TERRACOTTA:LIMESTONE,fade(0xc4b9b5,r.range(.47f,.96f)),1.08f);
                    for(int i=0;i<k%8;i++)
                        fragment(m,r,{r.range(-1.7f,1.4f),.11f,r.range(-1.4f,1.55f)},
                            r.range(.176f,.434f),SOIL,fade(laneMix,r.range(.67f,1)),1.07f);
                    return m;
                });
        }
        for(int sign:{-1,1}) {
            int count=std::max(1,int((length-depth)*5));
            for(int i=0;i<count;i++) {
                float x=sign*(radius-.086f-.326f*g.unit()*g.unit());
                float z=.062f+std::max(0.f,length-depth-.108f)*g.unit();
                sweep(f*at(x,height(x,z)-.004f,z)*rotY(PI*.5f+g.range(-.33f,.36f)),
                        g,g.range(.63f,1.43f),g.range(.87f,1.63f));
            }
            for(int i=0;i<5;i++) {
                float x=sign*g.range(.15f,radius-.1f),z=g.range(.027f,.104f);
                sweep(f*at(x,height(x,z)-.0035f,z)*rotX(.097f),
                    g,g.range(.46f,.887f),g.range(.62f,1.32f));
            }
            // Broken cobbles carried off a tread lodge against the next
            // foot. A flattened lower edge remains inside the deposit.
            Rng chips(seed+int((f.p.z+413)*147)+int(73*f.p.x)+sign);
            for(int i=0;i<6;i++) {
                float x=sign*chips.range(.457f,radius-.126f),z=chips.range(.035f,.083f);
                sweep(f*at(x,height(x,z)-.004f,z)*rotX(.146f),chips,
                    chips.range(.681f,1.286f),chips.range(.875f,1.62f));
            }
        }
        // A run of shallow impressions left by heels and toes on the
        // long landings. The donkey stands on the flat centre.
        if(length>1.1f && !flat) {
            int count=int(length*13);
            for(int i=0;i<count;i++) {
                float x=g.range(-radius+.15f,radius-.15f),z=g.range(.02f,length-depth);
                sweep(f*at(x,height(x,z)-.002f,z)*rotY(g.range(-PI,PI)),g,g.range(.47f,.91f),.91f);
            }
        }
    }
    void road() {
        landing(4,4.63f,22.8571f);
        run(11.53f,21.34f,9,.55625f);
        run(15.85f,20.15f,7,.46f);
        run(26.10f,19.36f,5,1.5625f);
        run(38.4f,18.49f,5,2.14f);
        run(49.6f,17.50f,6,1.6f);
        run(82.8f,15.12f,14,2.35f);
        run(124,4,65,.64f);
        Path path{"steps",{},4};
        for(auto [a,b,y]:treads) {
            float length=b-a;
            bool cross=fabsf(y-17.5f)<.001f, table=fabsf(y-21.34f)<.001f;
            bool level=cross || fabsf(y-19.36f)<.001f || table || a==4 || b==124;
            Affine f=at(102,y,midpoint(a,b));
            path.points.push_back(f.p);
            tread(at(102,y,a),2,length,a==4||cross,level,cross);
        }
        path.points.front().z=4; path.points.back().z=124;
        w.paths.push_back(std::move(path));
        Path lower{"lane",{},3.2f};
        for(int side:{-1,1}) {
            auto base=street(side);
            for(int j=0;j<2;j++) {
                float x0=j?1.38f:0,x1=j?14:1.38f,y=j?17.84f:17.67f;
                for(float x=x0;x<=x1;x+=.075f) for(float z=46.4f;z<=49.601f;z+=.05f)
                    if(ground(base.p.x+x*side,z)>y-.008f) throw std::logic_error("potters crossing");
                // Frame each approach across the slope, facing inward.
                tread(base*west(x1,y,48),1.6f,x1-x0,true,true,true);
            }
        }
        lower.points={{86,17.84f,48},{98.14f,17.84f,48},{99.31f,17.67f,48},
            {102,17.50f,48},{104.69f,17.67f,48},{105.86f,17.84f,48},{118,17.84f,48}};
        w.paths.push_back(std::move(lower));
    }
    float grade(float z) const {
        for(auto& t:treads) if(z<t.b) return t.y;
        return 4;
    }

    // Local wall coordinates put the finished exterior at Z=0. A
    // mud-and-chip core backs the dressed face, including the returns
    // around the corner and the ends of the reveal.
    struct Bearing {float l,r,z,drop;};
    std::vector<Bearing> ledge;
    void courses(Label name,const Affine& f,float span,float low,float high,float depth,bool cap=false) {
        ledge.clear();
        if(high-low<.02f || span<.02f) return;
        solid(name,f,{.007f,low,-depth+.008f},{span-.007f,high-.001f,-.006f},MUD_BRICK,0x927a62);
        Rng lime(seed+int(span*873)+int(fabsf(f.p.x)*997.1f));
        int n=std::max(1,int(roundf((high-low)/(cap?.18f:.24f))));
        float base=low;
        for(int layer=0;layer<n;layer++) {
            float h=(high-low)/n;
            float next=layer+1==n?high:low+(layer+1)*h+g.range(-.035f,.035f);
            float x=0;
            while(x<span-.001f) {
                float width=g.range(.188f,.714f)*(cap?1.31f:1);
                if(span-x-width<.19f) width=span-x;
                float front=g.range(.012f,.036f);
                auto rock=[&](float b,float t,float span,float centre) {
                    float sun=g.range(.62f,1);
                    bool outer=centre-span*.5f<.002f;
                    if(!cap) {
                        // Long quoin alternating with a shorter header.
                        // The projecting shoulder dies into the next block.
                        if(outer) {
                            float extra=layer%2?.053f:.021f;
                            centre-=extra*.39f;
                            span+=extra;
                        }
                        if(t>=high-.003f) ledge.push_back({centre-span*.5f,centre+span*.5f,
                            front,lime.range(.001f,.109f)});
                    }
                    auto face=f*at(centre,t,-depth*.5f+front*.5f);
                    if(!cap) face=face*rotZ(g.range(-.017f,.017f))*rotY(g.range(-.014f,.016f));
                    block(name,face,cap?Cap:Rubble,{},{span+.008f,t-b+(cap?.005f:.014f),depth+front},
                        tint(V3{1,g.range(.86f,.999f),g.range(.83f,.99f)}*sun));
                    if(!cap&&lime.chance(.73f)) {
                        // Rubble and lime pushed into the arris. The return
                        // of a corner uses the next course as a header.
                        float h=lime.range(.018f,.052f);
                        part(name,f*at(centre+span*lime.range(-.32f,.32f),b+.015f,front-.037f)
                            *rotZ(lime.range(-.06f,.063f))*scale({span*lime.range(.21f,.55f),h,.061f}),
                            1000+lime.index(15),[&]{return dressed(Rubble,0);},LIMESTONE,
                            fade(0xb19883,lime.range(.72f,1)));
                    }
                };
                if(!cap&&width>.29f&&g.chance(.22f)) {
                    float split=mix(base,next,g.range(.24f,.68f));
                    rock(base,split,width,x+width*.5f);
                    rock(split,next,width*.57f,x+width*.285f);
                    rock(split,next,width*.43f,x+width*.785f);
                } else rock(base,next,width,x+width*.5f);
                x+=width;
            }
            base=next;
        }
    }
    // A rounded plaster return. The previous coat shows at the battered
    // ends and along the ragged roll at its foot. Samples of damp coarsely
    // ground clay are low-pass filtered before the wall is trowelled.
    void skirt(const Affine& f,float span,float y,float height,Mat mat,Tint coat,bool reverse=false) {
        if(height<.10f||span<.09f) return;
        int n=std::max(3,int(span/.078f));
        float phase=g.range(0,TAU);
        std::vector<float> rough,depth;
        for(int i=0;i<=n;i++) {
            rough.push_back(g.range(-.028f,.032f));
            depth.push_back(g.range(-.005f,.0045f));
        }
        auto value=[&](const std::vector<float>& a,int i) {
            return .25f*(a[std::max(0,i-1)]+a[std::min(n,i+1)])+.5f*a[i];
        };
        Mesh m;
        std::array<V3,7> l{};
        Rng wear(seed+int(f.p.z*271+f.p.x*104));
        float tear=0;
        int intervals=n+n*7/8;
        float last=.017f;
        for(int j=0;j<=intervals;j++) {
            int i=j*n/intervals;
            float u=j*span/intervals,station=reverse?span-u:u;
            float edge=ease(std::min(u,span-u)*6.37f);
            float allowance=.022f,spread=.017f;
            for(auto b:ledge) if(station>=b.l&&station<=b.r) {
                float joint=std::min(station-b.l,b.r-station);
                allowance=b.drop*(.57f+.45f*ease((station-b.l)*4))+.046f*bell(joint*21);
                spread=reverse?.01f:b.z;
                break;
            }
            float fine=bell((1-cosf(phase+u*15.21f))*3.16f);
            tear=tear*.88f+wear.range(-.006f,.006f);
            float loss=std::max(.002f,allowance+value(rough,i)+tear+.014f*cosf(phase+u*1.34f));
            loss=.61f*last+.39f*loss;
            last=loss;
            loss+=.022f*fine*ease(.53f+cosf(phase+u*3.6f));
            float z=(spread+.015f+value(depth,i)+.003f*tear)*edge+.003f;
            float h=y-loss*edge;
            float older=.008f+.015f*ease(19*rough[i]+.47f+wear.range(-.46f,.65f));
            std::array<V3,7> r={V3{u,h+.013f,-.014f},{u,h,z*.87f},{u,h+.005f,z},
                {u,h+older,z+.001f},{u,h+older+.006f,z+.002f},
                {u,y+.067f,z*.47f},{u,y+height,-.003f}};
            for(int k=0;k<6;k++) {
                Tint colour=k<2?0xb19674:k==2?0xdac09c:k==3?fade(coat,.91f):coat;
                Mat material=k<2?MUD_BRICK:k==2?PLASTER:mat;
                if(j) m.quad(l[k],r[k],r[k+1],l[k+1],material,colour);
            }
            if(j) m.quad(l[6],r[6],r[0],l[0],mat,coat);
            if(!j||j==intervals) for(int k=1;k<6;k++)
                m.tri(r[0],r[k+(j==intervals)],r[k+(j==0)],mat,coat);
            l=r;
        }
        use(repair,f,std::move(m));
    }
    // Apply the newer coat in strokes rather than a disc. A second
    // trowel pass almost feathers out against the original lime wash.
    void patch(const Affine& f,V3 centre,float rx,float ry,Mat mat,Tint coat) {
        Mesh m;
        V3 left[5]{};
        float drift=0;
        for(int i=0;i<34;i++) {
            float u=(i-16.5f)/16.63f;
            drift=.72f*drift+.28f*g.range(-.24f,.24f);
            float h=sqrtf(1-u*u)*ry*(.81f+.165f*sinf(5*u)+drift);
            float z=g.range(.0027f,.004f);
            V3 p={u*rx,.5f*ry*(drift+.31f*sinf(3*u)-.51f*u),0};
            V3 r[]={p-Y*h-Z*.003f,p-Y*(h*.861f)+Z*z,p+Z*(z+.001f),
                    p+Y*(h*.61f)+Z*z,p+Y*(h*.83f)-Z*.004f};
            for(int k=0;k<4;k++)
                if(i) m.quad(left[k],r[k],r[k+1],left[k+1],mat,coat);
            for(int k=0;k<5;k++) left[k]=r[k];
        }
        use(repair,f*translate(centre),std::move(m));
    }
    // The dense finished edge at the jamb and the stone sill lose
    // material where traffic brushes them. Reveal a second coat, then
    // coarser earth with scored joints carried around the opening.
    void reveal(Affine f,float h,float width,Mat mat,Tint coat,unsigned key) {
        if(width<.089f) return;
        auto shape=[=]{
            Mesh m;
            Rng r(seed+key*917);
            std::array<V3,10> left{};
            float grit=0,phase=r.range(0,TAU);
            for(int i=0;i<=64;i++) {
                float y=i/64.f;
                float end=ease(17*y)*ease(17*(1-y));
                float nick=bell((y-.369f-.06f*cosf(phase))*10.7f)+.68f*bell((y-.792f-.062f*sinf(phase))*36);
                grit=grit*.79f+.21f*r.range(-.14f,.14f);
                float wide=(.087f+.224f*nick+.025f*sinf(y*27+phase)+grit)*end+.078f;
                float worn=.036f+.084f*nick+.37f*grit;
                float z=.011f+.0021f*sinf(y*24)+.003f*grit;
                std::array<V3,10> cut={V3{-.012f,y,-.092f},{-.008f,y,-.019f},{.011f,y,.003f},
                    {clamp(worn,.019f,wide*.55f),y,.006f},{wide*.72f,y,.007f},{wide*.824f,y,.009f},
                    {wide,y,z+.003f},{wide+.116f,y,z},{.88f,y,.004f},{1,y,-.002f}};
                for(int k=0;k<9;k++) {
                    bool base=k<=2;
                    Tint col=base?0xb79373:k<=4?0xd4bd98:k==5?0xdbcdbc:WHITE;
                    if(i) m.quad(left[k],left[k+1],cut[k+1],cut[k],base?MUD_BRICK:k<5?PLASTER:mat,col);
                }
                if(!i||i==64) for(int k=1;k<9;k++) m.tri(cut[0],cut[k+(i==64)],cut[k+(i==0)],mat);
                left=cut;
            }
            return m;
        };
        part(walls,f*scale({std::min(width,.27f),h,1}),2200+key+int(mat)*10,shape,INHERIT,coat);
    }
    void fault(const Affine& f,V3 corner,int direction,float length) {
        Mesh m;
        V3 pos=corner;
        float radius=g.range(.0022f,.0051f);
        std::vector<geo::Knot> curve;
        for(int j=0;j<13;j++) {
            curve.push_back({pos,radius*(1-.076f*j)});
            pos+=V3{direction*length*g.range(.021f,.112f),length*g.range(-.096f,.009f),0};
        }
        geo::tube(m,curve,MUD_BRICK,5,0x52412a);
        use(repair,f,std::move(m));
    }
    struct Hole { float x,y,width,h,left,right; bool win=false,single=false; };
    struct Finish { Mat material; Tint wash; };
    void strengthen(Affine f,const arch::Opening& o,bool groundFloor) {
        // Work to the hinge line of arch::Kit. A diagonal wedged
        // between the two ledges transfers the free edge to the heel.
        float span=o.width-2*clamp(.095f*o.width,.044f,.178f);
        float base=clamp(.045f*o.height,.047f,.092f);
        float height=o.height-base-clamp(o.height*.079f,.067f,.2f)-.024f;
        float width=span/(o.single?1:2)-.01395f;
        Rng wood(o.seed);
        for(int leaf=0;leaf<(o.single?1:2);leaf++) {
            int sign=leaf?-1:1;
            auto hinge=f*at(sign*(.033f-.5f*span),base,-thick+.047f);
            auto plank=hinge*rotY(sign*clamp(leaf?o.right:o.left,0,PI*.5f))
                *scale({float(sign),1,1})*at(-.024f,.012f,.037f);
            part(door,plank*scale({width,height,1}),3430+(o.single?1:0),[=] {
                Mesh m;
                float d=o.single?.031f:.073f;
                geo::slab(m,{.079f,.192f,-.018f},{.079f+2*d,.192f,-.018f},
                    {.914f,.808f,-.018f},{.914f-2*d,.808f,-.018f},.036f,WOOD,.004f,0xc8ac8f);
                for(float k:{.046f,.31f,.711f,.954f}) {
                    auto c=V3{mix(.079f+d,.914f-d,k),mix(.192f,.808f,k),0};
                    Mesh peg;
                    geo::lathe(peg,{},{{-.055f,.008f},{-.052f,.0095f},{.018f,.008f},{.023f,.006f}},WOOD,9,0x765a49);
                    geo::append(m,peg,translate(c)*rotX(PI*.5f)*scale({o.single?.79f:1.75f,1,.58f}));
                }
                return m;
            },INHERIT,o.timber);
        }
        if(groundFloor) {
            // A two-course inner sill. Between the courses and the
            // room, long tapered flags let the raised doors swing free.
            int n=o.single?5:3;
            for(int j=0;j<n;j++) {
                unsigned key=wood.index(15);
                float h=j==0||j==n-1?.061f:.043f;
                float x=span*((j+.5f)/n-.5f);
                part(door,f*at(x,h,-thick-.245f)*rotX(-.061f)*scale({span/n,.179f,.529f}),
                    1020+key,[&]{return dressed(Paver,key);},LIMESTONE,0xac9584);
                for(int k=0;k<3;k++)
                    sweep(f*at(x,h+.001f,-thick-.23f+wood.range(-.16f,.14f))*rotY(wood.range(-PI,PI)),
                        wood,.338f,.81f,door);
            }
            if(o.single) {
                for(int j=0;j<2;j++) {
                    unsigned key=wood.index(15);
                    part(door,f*at(-span*.42f,.036f-.014f*j,-thick-.759f-j*.474f)*rotX(-.034f)
                         *scale({.46f,.143f,.489f}),1020+key,[&]{return dressed(Paver,key);},LIMESTONE,0xa79183);
                }
            }
        }
        // Splintered sapwood along the overhanging end grain of a
        // hewn lintel. Fibres run into the timber on both sides.
        float h=clamp(o.height*.079f,.067f,.2f);
        part(door,f*at(0,o.height-.5f*h,0)*scale({o.width,h,1}),3440+o.seed%6,[=]{
            Rng r(o.seed);
            Mesh m;
            for(float side:{-1.f,1.f})for(int j=0;j<8;j++) {
                float y=r.range(-.414f,.432f);
                float l=r.range(.043f,.254f);
                float z=.042f;
                float d=r.range(-.021f,.023f);
                std::vector<geo::Knot> line;
                for(int i=0;i<=12;i++) {
                    float t=i/12.f;
                    line.push_back({{(.618f-l*t)*side,y+d*t+.011f*sinf(6*t+j),
                        z-.006f*(t>.88f||!i)},.0016f+.0027f*(1-t)});
                }
                geo::tube(m,line,j%3?DARK_WOOD:WOOD,6,0xb39277);
            }
            return m;
        });
    }
    void panel(Affine f,float span,float height,Finish coat,std::vector<Hole> holes={},bool line=true) {
        struct Band {float left,right,base,top;};
        std::vector<Band> pieces={{0,span,0,height}};
        for(auto h:holes) {
            float lo=h.x-h.width*.5f,hi=lo+h.width;
            auto it=std::find_if(pieces.begin(),pieces.end(),[&](Band band){
                return lo>=band.left && hi<=band.right && h.y>=band.base && h.y+h.h<=band.top+.002f;});
            if(it==pieces.end()) throw std::logic_error("potters overlap opening "+std::to_string(f.p.z));
            auto [l,r,b,t]=*it;
            pieces.erase(it);
            if(lo-l>.003f) pieces.push_back({l,lo,b,t});
            if(r-hi>.003f) pieces.push_back({hi,r,b,t});
            if(t-(h.y+h.h)>.003f) pieces.push_back({lo,hi,h.y+h.h,t});
            if(h.y-b>.003f) pieces.push_back({lo,hi,b,h.y});
            arch::Opening o{h.width,h.h,thick,h.left,h.right,h.single,g.next(),
                g.chance(.24f)?0xbb9480u:0xf1e0d1u};
            if(h.win) arch.window(f*at(h.x,h.y,0),shutter,o);
            else {
                arch.door(f*at(h.x,h.y,0),door,o);
                strengthen(f*at(h.x,h.y,0),o,h.y<1);
            }
            if(line && h.y<2) {
                float start=h.y+.077f,hl=h.h-.218f;
                for(int sign:{-1,1}) {
                    float x=sign>0?hi:lo;
                    float margin=std::min(.29f,sign>0?r-hi:lo-l);
                    reveal(f*at(x,start,0)*scale({float(sign),1,1}),hl,margin,
                        coat.material,coat.wash,(o.seed+(sign>0))%6);
                    reveal(f*at(x,start,-thick)*scale({float(sign),1,-1}),hl,margin,
                        PLASTER,0xf5dabc,(o.seed+(sign<0))%6);
                    if(!h.win) {
                        Rng dust(o.seed+sign);
                        for(int j=0;j<5;j++) {
                            float u=x+sign*dust.range(-.19f,.092f);
                            float z=-thick-dust.range(.071f,.152f);
                            sweep(f*at(u,h.y-.004f,z)*rotY(dust.range(-PI,PI)),dust,.583f,.87f,door);
                        }
                    }
                }
                if(lo>.32f) fault(f,{lo,h.y+h.h-.019f,0},-1,std::min(.54f,lo-.091f));
                if(span-hi>.36f) fault(f,{hi,h.y+h.h-.033f,0},1,std::min(.64f,span-hi-.11f));
            }
        }
        float socle=line?g.range(.39f,.56f):.0f;
        for(auto [l,r,b,t]:pieces) {
            float lower=std::max(socle,b),upper=std::min(t,socle);
            if(upper>b) courses(stone,f*at(l,0,0),r-l,b-.024f,upper+.011f,thick);
            if(t>lower+.001f) {
                float skin=std::min(.027f,(r-l)*.19f);
                solid(walls,f,{l,lower,-thick+skin},{r,t,-skin},MUD_BRICK,0xb29476);
                solid(walls,f,{l,lower,-skin-.003f},{r,t,0},coat.material,coat.wash,true);
                solid(walls,f,{l,lower,-thick},{r,t,-thick+skin+.003f},PLASTER,0xf4e6d2,true);
                if(line && lower==socle)
                    skirt(f*at(l,0,0),r-l,socle,std::min(.26f,t-lower-.08f),coat.material,coat.wash);
                if(line && lower==socle && t-lower>.28f) {
                    auto state=g;
                    skirt(f*north(r,0,-thick),r-l,socle,.21f,PLASTER,0xe5ccb7,true);
                    g=state;
                }
            }
            if(line && t-lower>.88f && r-l>.88f) {
                float radius=std::min(.46f,.29f*(r-l));
                V3 pos{g.range(l+radius,r-radius),t-g.range(.24f,.47f),0};
                patch(f,pos,radius,g.range(.118f,.225f),coat.material,fade(coat.wash,g.range(.83f,.96f)));
            }
        }
    }
    struct Footprint {
        float x0,x1,z0,z1,y;
        float width() const {return x1-x0;}
        float depth() const {return z1-z0;}
        float x() const {return midpoint(x0,x1);}
        float z() const {return midpoint(z0,z1);}
    };
    float bottom(Affine f,Footprint r) {
        float low=200,high=-200;
        for(int i=0;i<=10;i++) for(int j=0;j<=16;j++) {
            auto pos=point(f,{mix(r.x0,r.x1,i*.1f),0,mix(r.z0,r.z1,j/16.f)});
            float h=ground(pos.x,pos.z);
            low=std::min(low,h); high=std::max(high,h);
        }
        if(high>r.y-.042f)
            throw std::logic_error("potters fill exposed at "+std::to_string(r.z0)+" at "+std::to_string(high-r.y));
        return low-.21f;
    }
    void floor(Affine f,Footprint r,bool streetFace,bool backFace,bool seaFace,bool rearFace) {
        float lo=bottom(f,r),y=r.y;
        Rng dust(seed+int(y*10021)+int(r.width()*1021));
        float phase=dust.range(-4,4);
        auto height=[&](float x,float z) {
            float dx=std::min(x-r.x0,r.x1-x),dz=std::min(z-r.z0,r.z1-z);
            float edge=std::min(dx,dz);
            float a=.005f*cosf(x*8+z*3+phase)+.004f*cosf(x*5-z*14)+.009f*sinf(x*2+z*3+phase);
            float banks=.046f*bell((edge-.29f)*3.72f)+.033f*bell((x-9.992f)*3)
                        +.021f*bell((x-4.16f)*4.1f);
            float channel=bell((x-6.68f-.218f*sinf(z*1.48f))*1.81f);
            float across=bell((z-r.z0-2.09f+.24f*sinf(x*3.24f))*1.95f);
            float h=a*.81f-.008f*(channel+across)+banks*(.8f+.32f*cosf(z*10+x*3)+12*a);
            // Give the sales table, the work seats and both sets of feet
            // a compacted sole. Deeper accumulation persists at the walls.
            float table=bell((x-6.49f)*.825f)*bell((z-r.z1+1.27f)*1.4f);
            float work=bell((x-2.35f)*.71f);
            if(fabsf(y-16.3f)<.002f && fabsf(x-6.72f)<1.41f && fabsf(z-73.35f)<1.52f)
                return std::max(0.f,h*.11f);
            float rough=.0056f*sinf(29*x+z*17)+.0051f*cosf(31*z-x*7);
            float beating=bell((x-6.615f+.32f*cosf(z*1.65f))*1.59f);
            float rut=bell((z-r.z0-1.3f+1.49f*sinf((x-4.31f)*.63f))*2.75f);
            float traffic=x-5.854f+.36f*cosf(z*.93f)+.115f*sinf(z*5.22f);
            float shoes=.008f*bell((fabsf(traffic)-.292f)*11)
                -.022f*bell(traffic*4.77f)*(.776f+.224f*cosf(z*11.43f));
            float spread=ease((x-4.4f)*1.5f)*ease((9.56f-x)*1.3f)*ease((z-r.z0-.4f)*1.4f);
            float low=rough+shoes-.013f*beating-.009f*rut+.022f*(1-rut)*(1-beating);
            return std::max(-.003f,h*(1-.88f*std::max(table,work)))+spread*low*(1-table)*
                ease((r.z1-2.23f-z)*3)*ease((fabsf(x-6.77f)+fabsf(z-r.z0-4.f)-1.1f)*2);
        };
        bedding(yard,f*at(0,y,0),r.x0+.01f,r.x1-.01f,r.z0+.017f,r.z1-.015f,lo-y,.152f,height);
        // Loose pavers and repairs at the foot of the uphill flight.
        // Its flattened channel splits around each bedded remnant.
        if(!rearFace && r.width()>7) {
            Rng yardSeed(seed+int(r.z0*3421));
            for(int i=0;i<31;i++) {
                float z=r.z0+yardSeed.range(2.86f,4.95f);
                float x=6.62f+yardSeed.range(-1.58f,1.74f);
                if(x<r.x0+.42f||fabsf(z-73.4f)<1.94f||
                    (fabsf(x-6.77f)<.94f&&fabsf(z-r.z0-3.99f)<1.04f))continue;
                float k=yardSeed.range(.134f,.401f);
                float h=height(x,z);
                unsigned v=yardSeed.index(15);
                part(yard,f*at(x,y+h+yardSeed.range(.002f,.019f),z)*rotY(yardSeed.range(-.38f,.385f))
                     *rotX(yardSeed.range(-.061f,.049f))*scale({k,.172f,k*yardSeed.range(.52f,1.14f)}),
                     1020+v,[&]{return dressed(Paver,v);},LIMESTONE,fade(0xad978c,yardSeed.range(.48f,.75f)));
                sweep(f*at(x,y+h-.003f,z+k*.36f),yardSeed,1.18f,.98f,yard);
            }
        }
        // A strip of broken slip and terracotta follows the footings and
        // the backs of terrace walls. Limit carry into the beaten route.
        for(float x:{r.x0+.452f,r.x1-.45f,4.632f,9.864f}) {
            if(x<r.x0+.12f||x>r.x1-.12f) continue;
            for(float z=r.z0+.16f;z<r.z1-.13f;z+=dust.range(.064f,.351f)) {
                float u=x+dust.range(-.113f,.139f);
                if(dust.chance(.51f)) u+=dust.range(-.134f,.124f);
                sweep(f*at(u,y+height(u,z)-.004f,z)*rotY(dust.range(1.19f,1.82f)),dust,
                    dust.range(.51f,1.64f),dust.range(.68f,1.5f),yard);
            }
        }
        for(float x=r.x0+.3f;x<r.x1-.22f;x+=dust.range(.107f,.354f))
            for(float z:{r.z0+dust.range(.04f,.32f),r.z1-dust.range(.42f,.67f)})
                sweep(f*at(x,y+height(x,z)-.005f,z)*rotY(dust.range(-.46f,.46f)),dust,
                    dust.range(.51f,1.52f),dust.range(.51f,1.65f),yard);
        for(int i=0;i<int(r.width()*r.depth()*1.91f);i++) {
            float x=dust.range(r.x0+.35f,r.x1-.35f),z=dust.range(r.z0+.272f,r.z1-.29f);
            if(fabsf(x-6.72f)<1.f&&fabsf(z-73.35f)<1.29f) continue;
            sweep(f*at(x,y+height(x,z)-.0027f,z)*rotY(dust.range(0,PI)),dust,dust.range(.37f,.87f),.985f,yard);
        }
        if(streetFace) courses(bank,f*west(r.x0,y,r.z0),r.depth(),lo-y,0,.255f);
        if(backFace) courses(bank,f*east(r.x1,y,r.z1),r.depth(),lo-y,0,.255f);
        if(seaFace) courses(bank,f*at(r.x0,y,r.z1),r.width(),lo-y,0,.28f);
        if(rearFace) courses(bank,f*north(r.x1,y,r.z0),r.width(),lo-y,0,.28f);
    }
    void gable(Affine f,Footprint r,float h,bool across,Finish c,float verge=.21f,float overhang=.265f) {
        arch::Roof settings;
        settings.length=across?r.width():r.depth();
        settings.depth=across?r.depth():r.width();
        settings.pitch=g.range(.27f,.363f);
        settings.verge=verge; settings.overhang=overhang;
        settings.seed=g.next();
        settings.gable=c.material; settings.wall=c.wash;
        settings.tile=tint({g.range(.76f,1),g.range(.64f,.97f),g.range(.68f,1)});
        settings.timber=0xf2dac6;
        arch.roof(f*at(r.x(),r.y+h,r.z())*rotY(across?0:-PI*.5f),roof,settings);
    }
    void parapet(Affine f,float span,float h,Finish c,float low) {
        courses(bank,f,span,low,.26f,thick);
        solid(walls,f,{0,.25f,-thick},{span,h,0},c.material,c.wash);
        skirt(f,span,.26f,.21f,c.material,c.wash);
        courses(stone,f*at(-.017f,0,.03f),span+.034f,h-.01f,h+.13f,thick+.06f,true);
    }
    // Split paving stones stand on a filled rubble flight. Gravity
    // pushes the bottom course back under the threshold.
    void approach(Affine f,float width,float base,float top,float depth,int count) {
        if(fabsf(f.z.x)<.1f) {
            // Clay carried to either side of the sunken approach by
            // feet. Let the run-out feather below the court surface.
            auto apron=[&](float x,float z) {
                float edge=fabsf(x)-width*.5f;
                float wave=.011f*sinf(12*z+x*11)+.010f*cosf(37*z+x*29)+.007f*sinf(31*x-11*z);
                float slope=.057f*bell(edge*4.78f)+.023f*bell((depth-z)*9.73f);
                float wear=.021f*bell((fabsf(x)-.226f+.042f*sinf(z*11))*4.5f);
                return mix(slope+wave-wear-.001f,-.06f,std::max(ease((z-depth-.1f)*3.31f),ease((edge-.18f)*4.55f)));
            };
            bedding(yard,f*at(0,base,0),-.5f*width-.44f,.5f*width+.44f,.028f,depth+.433f,-.151f,.077f,apron);
            // Fragments bedded into the sloping apron follow its actual
            // slope. Embed them individually to avoid the formation
            // of a bridging crust at the lower edge of the steps.
            Rng dust(seed+count*1787);
            for(int k=0;k<2;k++) {
                float sign=k?1:-1;
                for(int j=0;j<95;j++) {
                    float x=sign*(width*.5f+dust.range(.014f,.316f)),z=dust.range(.073f,depth+.119f);
                    float h=apron(x,z);
                    float radius=dust.range(.016f,.081f);
                    unsigned key=dust.index(19);
                    part(yard,f*at(x,base+h-.009f,z)*rotZ(-.183f*sign)*scale(radius),
                        3210+key,[=]{
                            Mesh m;
                            Rng r(seed+key);
                            fragment(m,r,{},1,r.chance(.137f)?TERRACOTTA:LIMESTONE,fade(0xc2a487,r.range(.46f,.96f)),1.22f);
                            for(int i=0;i<5;i++)
                                fragment(m,r,{r.range(-.44f,.59f),.03f,r.range(-.73f,.71f)},
                                    r.range(.218f,.488f),SOIL,0x967652,1.11f);
                            return m;
                        });
                }
            }
        }
        for(int i=0;i<count;i++) {
            float z=(count-i)*depth/count;
            float d=depth/count;
            float y=mix(base,top,float(i+1)/count);
            float height=(top-base)/count;
            if(y>base+.09f) {
                solid(paving,f,{-.5f*width+.094f,base-.39f,z-d},{.5f*width-.094f,y-.137f,z-.086f},MUD_BRICK,0x96816d);
                Rng dust(seed+int(y*1783));
                for(float sign:{-1,1}) {
                    float sx=sign*(width*.5f-.097f);
                    {
                        int n=std::max(1,int(ceilf((i*height+.36f)/.18f)));
                        for(int k=0;k<n;k++) {
                            float h=(i*height+.37f)/n;
                            unsigned key=dust.index(15);
                            part(paving,f*at(sx,y-height-.023f-k*h,z-.5f*d)*scale({.195f,h+.02f,d+.009f}),
                                1000+key,[&]{return dressed(Rubble,key);},LIMESTONE,0xc9b196);
                        }
                    }
                    if(i) sweep(f*at(sx*.86f,y-height-.003f,z+.071f)*rotY(dust.range(-.29f,.424f)),dust,.82f,1.35f,paving);
                    sweep(f*at(sx*.91f,y-.003f,z-d+.065f),dust,.51f,.88f,paving);
                    if(!i&&fabsf(f.z.x)<.1f) {
                        // A short worn track leaves the apron towards
                        // the two pads supporting the porch.
                        for(int k=0;k<7;k++) {
                            float x=sign*(width*.5f+dust.range(.34f,.671f));
                            float u=dust.range(.043f,depth+.227f);
                            sweep(f*at(x,base-.005f,u)*rotY(1.34f),dust,dust.range(.432f,1.063f),1.39f,yard);
                        }
                    }
                }
                if(i||fabsf(f.z.x)<.1f) for(int k=0;k<11;k++)
                    sweep(f*at(dust.range(-.41f,.41f)*width,y-height-.003f,z+dust.range(.032f,.149f)),
                        dust,dust.range(.32f,.748f),1.18f,paving);
            }
            int n=std::max(2,int(roundf(width/.51f)));
            for(int j=0;j<n;j++) {
                float dx=width/n;
                block(paving,f,Tread,{((j+.5f)/n-.5f)*width,y,z-d*.5f+.013f},
                    {dx-.005f,height+.08f,d+.038f},fade(0xfbeee0,g.range(.76f,.97f)));
                if(!i) {
                    unsigned key=(count+j)%15;
                    part(paving,f*at(((j+.5f)/n-.5f)*width,base-.054f,z-.095f)
                        *scale({dx+.002f,.437f,.18f}),1000+key,[&]{return dressed(Rubble,key);},
                        LIMESTONE,0x978574);
                }
            }
        }
    }

    // Pack the exposed strip of ground between the building setback
    // and the street. Wash cuts into the bed at the edge of the walk.
    void verge(Affine f,float a,float b,float width) {
        if(width<.09f) return;
        Rng gritSeed(seed+int((a+b)*571));
        for(auto t:treads) {
            float z0=std::max(t.a,a),z1=std::min(t.b,b);
            if(z1-z0<.073f) continue;
            float top=t.y,phase=width*3.15f;
            auto level=[&](float x,float z) {
                V3 p=point(f,{x,0,z});
                float rise=ease(x/width);
                float fan=ease((t.a+.238f-z)*4.2f)*(grade(t.a-.04f)-top)*.41f
                    -ease((z-t.b+.287f)*3.484f)*(top-grade(t.b+.04f))*.59f;
                float bank=std::max(-.16f,ground(p.x,p.z)-top-fan+.004f)*rise;
                float channel=-.056f*bell((x-.124f)*10);
                return bank+channel+.014f*sinf(z*24+x*9+phase)+.011f*cosf(z*4+x*37)+fan;
            };
            bedding(ascent,f*at(0,top,0),0,width,z0,z1,-.54f,.093f,level);
            for(int j=0;j<2+int(7*(z1-z0));j++) {
                float x=gritSeed.range(.061f,width*.91f),z=gritSeed.range(z0+.062f,z1-.062f);
                float size=std::min((z1-z0)*2.37f,gritSeed.range(.46f,1.23f));
                sweep(f*at(x,top+level(x,z)-.012f,z)*rotY(1.47f),gritSeed,size,1.39f);
            }
        }
    }

    // Hand-fitting the levels at entrance steps avoids eating into
    // either the four-metre stair or an inward-swinging leaf.
    void stoop(Affine f,float y,float z,float width,float depth) {
        float threshold=grade(z),throat=depth;
        int n=std::max(1,int(ceilf((y-threshold)/.18f))-1);
        if(depth/n<.205f) throw std::logic_error("potters short stoop "+std::to_string(z));
        approach(f*west(depth,0,z),width,threshold,y-(y-threshold)/(n+1),throat,n);
    }

    void shade(Affine f,float depth,float span,float top) {
        // Ends of the front plate are supported by strapped knee braces.
        float y=top-.18f,z=depth-.1f;
        for(int sign:{-1,1}) {
            float x=sign*(span*.5f-.135f);
            arch.post(f*at(x,0,z),lean,{y,.167f,sign==1?.64f:0,sign==-1?.64f:0,g.next(),0xe0cdc1});
        }
        timber(lean,f,{-.5f*span,y+.09f,z},{.5f*span,y+.09f,z},.215f,.18f);
        arch::Roof r{span,depth,.20f,.28f,true,INHERIT,.16f,0,g.next()};
        arch.roof(f*at(0,top,depth*.5f),lean,r);
    }
    void upper(Affine f,Footprint r,float platform) {
        // A narrow outside stair lands on a projecting porch. Under the
        // room the deck planks are seated across transverse joists sunk
        // into both walls. A separate header supports the free edge.
        constexpr float h=2.83f;
        f=f*at(r.x0,r.y,r.z0);
        float d=r.depth(),w=r.width();
        float len=d-1.28f;
        int n=int(ceilf(len/.52f));
        for(int i=0;i<n;i++) {
            float z=.55f+len*i/(n-1);
            timber(loft,f,{.18f,h-.14f,z},{w-.096f,h-.14f,z},.131f,.17f,0xc5a994);
        }
        int boards=int(ceilf((w-.52f)/.22f));
        float dx=(w-.52f)/boards;
        for(int i=0;i<boards;i++) {
            float x=.26f+(i+.5f)*dx;
            timber(loft,f,{x,h-.029f,.23f},{x,h-.029f,d-.23f},dx-.003f,.058f);
        }
        float x0=-1.11f,z0=platform,z1=d-.29f;
        int count=int(ceilf((z1-z0)/2.5f))+1;
        for(int i=0;i<count;i++) {
            float z=mix(z0+.093f,z1-.093f,float(i)/(count-1));
            arch.post(f*west(x0,0,z),loft,{h-.345f,.155f,i?.48f:0,i+1<count?.48f:0,g.next()});
            timber(loft,f,{x0,h-.08f,z},{x0,h+.90f,z},.091f,.093f);
            pin(loft,f,{x0,h+.832f,z},X*.127f,.012f);
        }
        timber(loft,f,{x0,h-.255f,z0-.08f},{x0,h-.255f,z1+.06f},.18f,.18f);
        timber(loft,f,{x0,h+.83f,z0-.097f},{x0,h+.83f,z1+.04f},.075f,.105f);
        timber(loft,f,{x0,h+.44f,z0+.05f},{x0,h+.44f,z1},.049f,.081f);
        for(float rise:{.44f,.83f})
            timber(loft,f,{x0,h+rise,z1-.093f},{.054f,h+rise,z1-.093f},.075f,.091f);
        int bearers=int(ceilf((z1-z0)/.53f));
        for(int i=0;i<=bearers;i++) {
            float z=mix(z0+.07f,z1-.07f,float(i)/bearers);
            timber(loft,f,{x0-.105f,h-.114f,z},{.22f,h-.114f,z},.132f,.116f);
            pin(loft,f,{x0+.05f,h-.114f,z},Y*.18f,.013f);
        }
        for(int i=0;i<6;i++) {
            float x=-.20f*(i+.5f);
            timber(loft,f,{x,h-.028f,z0},{x,h-.028f,z1},.196f,.056f);
            for(float z:{z0+.07f,z1-.07f}) pin(loft,f,{x,h-.057f,z},Y*.12f,.011f);
        }
        // Fifteen exposed treads and the head landing.
        constexpr int risers=16;
        float dz=.233f,dy=h/risers,first=z0-15*dz;
        auto side=[&](float x) {
            block(steps,f,Tread,{x,.139f,first+.013f},{.28f,.27f,.431f});
            timber(steps,f,{x,.112f,first-.015f},{x,h-.121f,z0+.112f},.109f,.203f);
            for(int j:{0,7,14}) {
                float z=first+(j+.45f)*dz,y=(j+1)*dy;
                timber(steps,f,{x,y-.093f,z},{x,y+.944f,z},.077f,.077f);
                pin(steps,f,{x,y+.835f,z},X*.11f,.012f);
                pin(steps,f,{x,y-.035f,z},X*.137f,.011f);
            }
            timber(steps,f,{x,.935f,first},{x,h+.836f,z0+.085f},.082f,.082f);
        };
        side(x0); side(-.149f);
        for(int i=0;i<15;i++) {
            float y=(i+1)*dy,z=first+(.47f+i)*dz;
            timber(steps,f,{x0-.059f,y-.037f,z},{-.087f,y-.037f,z},.254f,.074f);
            for(float x:{x0+.036f,-.185f}) pin(steps,f,{x,y-.08f,z-.048f},Y*.164f,.01f);
        }
    }

    // Bench, doubled bearer and wedged-through stretcher. The common
    // stock serves the potter's board, work tables and low seats.
    void table(Affine f,Label label,float width,float h,float depth) {
        float dx=width*.372f;
        float t=std::min(.078f,depth*.136f),u=h-1.91f*t;
        int boards=int(ceilf(depth/.203f));
        for(int i=0;i<boards;i++) {
            float z=depth*((i+.5f)/boards-.5f);
            timber(label,f,{-.5f*width,h-.455f*t,z},{.5f*width,h-.455f*t,z},
                depth/boards-.0037f,.91f*t,0xfce3ca);
            for(float x:{-dx,dx}) pin(label,f,{x,h-.75f*t,z},Y*(1.53f*t),t*.138f);
        }
        for(int side:{1,-1}) {
            float x=side*dx;
            timber(label,f,{x,u+t*.50f,-.46f*depth},{x,u+t*.50f,.46f*depth},t*1.65f,t);
            timber(label,f,{x,u*.395f,-.44f*depth},{x,u*.395f,.44f*depth},t*1.17f,t*1.07f);
            for(int sign:{-1,1}) {
                timber(label,f,{x,0,sign*.393f*depth},{x,u+.019f,sign*.255f*depth},t*1.47f,t*1.39f,
                    0xcdb9ac,X);
                for(float l:{.395f,.94f})
                    pin(label,f,{x,u*l,sign*depth*mix(.393f,.255f,l)},X*t*1.68f,.149f*t);
            }
            timber(label,f,{x,u*.41f,0},{x*.46f,u+.061f,0},t,t,0xeacba5);
            pin(label,f,{x+side*t*.77f,u*.403f,0},Y*t*1.48f,t*.184f);
        }
        timber(label,f,{-dx-t*1.31f,u*.40f,0},{dx+t*1.31f,u*.40f,0},t*.74f,t*.76f);
        if(label==trestle) {
            Rng dust(seed+int(width*1321));
            Mesh m;
            for(int j=0;j<136;j++) {
                int i=dust.index(boards);
                float z=depth*((i+dust.range(.091f,.911f))/boards-.5f);
                float x=dust.range(-width*.469f,width*.469f);
                fragment(m,dust,{x,h-.00037f,z},dust.range(.002f,.015f),
                    DRY_CLAY,dust.chance(.5f)?0xb09174:0x84654f,.41f);
            }
            // Scraped powder on the near edge and two drifted seams.
            for(int i=0;i<2;i++) {
                float z=depth*(float(i+1)/boards-.5f);
                for(int j=0;j<40;j++) {
                    float u=width*dust.range(-.45f,.45f);
                    fragment(m,dust,{u,h-.001f,z+dust.range(-.005f,.005f)},
                        dust.range(.006f,.023f),DRY_CLAY,0xa08161,.52f);
                }
            }
            for(float x:{-dx,dx}) for(float sign:{-1,1})
                sweep(f*at(x,-.002f,sign*.41f*depth),dust,.51f,1,label);
            use(label,f,std::move(m));
        }
    }
    void rack(Affine f,float length,int levels) {
        // Against a wall facing local +Z, leave .16 m behind the
        // shelf centre. The lip stops a foot sliding into the room.
        for(int sign:{-1,1}) {
            float x=sign*(length*.5f-.091f);
            timber(store,f,{x,0,-.148f},{x,levels*.604f+.117f,-.148f},.076f,.081f);
            timber(store,f,{x,0,.154f},{x,levels*.604f+.117f,.154f},.052f,.062f);
            for(int i=0;i<levels;i++) {
                float y=(i+1)*.604f;
                timber(store,f,{x,y-.075f,-.205f},{x,y-.075f,.204f},.072f,.064f);
                pin(store,f,{x,y-.074f,.154f},X*.09f,.011f);
                pin(store,f,{x,y-.074f,-.148f},X*.092f,.011f);
                timber(store,f,{x,y-.333f,-.148f},{x,y-.091f,.115f},.046f,.053f);
            }
        }
        for(int i=0;i<levels;i++) {
            float y=(i+1)*.604f;
            for(float z:{-.1f,.1f}) timber(store,f,{-.5f*length,y-.022f,z},{.5f*length,y-.022f,z},.196f,.044f);
            timber(store,f,{-.5f*length,y-.004f,.201f},{.5f*length,y-.004f,.201f},.029f,.075f);
            int count=int((length-.24f)/.321f);
            for(int j=0;j<count;j++) {
                Item what=j%4==i?Item::DryJar:j%2?Item::DryBowl:Item::DryJug;
                float x=(length-.23f)*((j+.5f)/count-.5f);
                float scale=what==Item::DryJar?.86f:g.range(.79f,1.03f);
                pot(what,f,drying,{x,y,g.range(-.026f,.018f)},g.range(-.8f,1.f),scale);
            }
        }
    }
    void turner(Affine f) {
        // Stationary stone socket, pivot, long wood bearing and a
        // clay wheel head. The slip bowl has a distinct wet meniscus.
        part(wheel,f,323,[&] {
            Mesh m;
            geo::append(m,dressed(Cap,8),at(0,.145f,0)*scale({.44f,.157f,.47f}),LIMESTONE,0xb4a696);
            geo::lathe(m,{},{{.137f,.144f},{.152f,.151f},{.189f,.131f},{.201f,.121f},
                {.205f,.08f},{.164f,.073f}},LIMESTONE,40);
            // An oiled sleeve lets the journal turn. The swelling at
            // the foot rests on the thrust face; the head keys onto
            // the opposite end of the spindle over a tapered shoulder.
            geo::lathe(m,{},{{.164f,.074f},{.198f,.077f},{.201f,.111f},
                {.207f,.115f},{.211f,.112f},{.211f,.069f},{.164f,.069f}},BRONZE,64,0x856d53);
            geo::lathe(m,{},{{.164f,.062f},{.169f,.068f},{.211f,.068f},{.211f,.094f},
                {.229f,.099f},{.248f,.091f},{.253f,.087f},{.259f,.089f},{.321f,.094f},
                {.334f,.116f},{.351f,.119f},{.355f,.113f},{.355f,.081f},
                {.416f,.069f}},WOOD,48,0x91735a);
            geo::lathe(m,{},{{.212f,.095f},{.212f,.102f},{.217f,.107f},{.229f,.106f},
                {.233f,.102f},{.233f,.095f},{.212f,.095f}},BRONZE,48,0x956a4a);
            geo::lathe(m,{},{{.334f,.112f},{.334f,.12f},{.337f,.122f},{.349f,.123f},
                {.351f,.121f},{.351f,.112f},{.334f,.112f}},BRONZE,48,0xac8e68);
            for(int k=0;k<4;k++){
                V3 d{cosf(k*PI*.5f+.233f),0,sinf(k*PI*.5f+.233f)};
                geo::post(m,d*.109f+Y*.342f,d*.126f+Y*.342f,.0054f,.0051f,BRONZE,10,.001f);
            }
            geo::lathe(m,{},{{.418f,.064f},{.416f,.071f},{.355f,.082f},
                {.355f,.119f},{.364f,.133f},{.391f,.16f},{.445f,.196f},{.462f,.326f},
                {.47f,.339f},{.485f,.345f},{.506f,.345f},{.517f,.339f},{.522f,.319f},
                {.522f,.183f},{.52f,.178f},{.522f,.172f}},TERRACOTTA,64,0xb1a19b);
            geo::lathe(m,{},{{.521f,.088f},{.531f,.097f},{.539f,.118f},{.553f,.113f},
                {.558f,.09f},{.568f,.096f},{.594f,.123f},{.63f,.133f},{.647f,.137f},
                {.652f,.138f},{.67f,.136f},{.685f,.134f},{.699f,.129f},{.708f,.125f},
                {.711f,.117f},{.708f,.108f},{.684f,.113f},{.648f,.118f},{.607f,.106f},
                {.577f,.067f},{.571f,.044f}},MUD_BRICK,56,0xae8671);
            // The thrower's blade leaves a long curling ribbon of trimmed
            // leather-hard clay on the turning head.
            Rng r(seed+617);
            std::vector<geo::Knot> peel;
            for(int i=0;i<=72;i++) {
                float a=.461f+i*.076f,d=.135f+.001f*i+.039f*sinf(a*1.73f);
                peel.push_back({{d*cosf(a),.523f+.0032f*sinf(a*8)+.012f*bell((a-4.712f)*4),
                    d*sinf(a)},.0047f+.0014f*sinf(a*18)});
            }
            geo::tube(m,peel,MUD_BRICK,8,0xc78d64);
            for(int i=0;i<90;i++) {
                float a=r.range(0,TAU),d=r.range(.112f,.329f);
                fragment(m,r,{d*cosf(a),.5214f,d*sinf(a)},r.range(.002f,.019f),
                    MUD_BRICK,fade(0xc38d69,r.range(.68f,1)),.62f);
            }
            for(int i=0;i<4;i++) {
                float a=r.range(0,TAU),z=.485f;
                V3 d={cosf(a),0,sinf(a)};
                geo::tube(m,{{d*.316f+Y*.521f,.002f},{d*.339f+Y*.515f,.0046f},
                    {d*.344f+Y*.503f,.0051f},{d*.344f+Y*z,.002f}},MUD_BRICK,8,0x987158);
            }
            return m;
        });
        pot(Item::Bowl,f,bowl,{.43f,0,-.14f},.36f,1.18f);
        Mesh m;
        V3 centre={.43f,0,-.14f};
        geo::lathe(m,centre,{{.034f,.017f},{.055f,.119f},{.084f,.142f},{.097f,.145f},
            {.099f,.144f},{.098f,.14f},{.096f,.131f},{.096f,.101f}},
            CERAMIC,72,0xfde4bd);
        V3 outward=normalize(V3{1,0,1.1f}),across=cross(Y,outward);
        auto stem=[&](float t){return centre+outward*t+Y*(.092f+.326f*t);};
        geo::tube(m,{{stem(.072f),.0138f},{stem(.093f),.0156f},{stem(.121f),.013f},
            {stem(.184f),.011f},{stem(.245f),.014f},{stem(.278f),.011f},{stem(.282f),.008f}},WOOD,16);
        auto axis=normalize(stem(.1f)-stem(0));
        auto radial=cross(across,axis);
        Rng hair(seed+781);
        for(int i=0;i<108;i++) {
            float a=TAU*i/108,s=sqrtf(hair.unit()),length=hair.range(.072f,.101f);
            auto tuft=[&](float u){
                return stem(.086f-length*u)+s*(across*(cosf(a)*(.012f+.023f*u*u))+
                    radial*(sinf(a)*(.011f+.007f*u))) -Y*(.034f*u*u);
            };
            geo::tube(m,{{tuft(0),.0022f},{tuft(.42f),.0028f},{tuft(.69f),.0026f},
                {tuft(1),.0013f}},HAIR,5,fade(0xffca82,hair.range(.46f,.97f)));
            if(i%4==0) geo::tube(m,{{tuft(.36f),.001f},{tuft(.5f),.0027f},
                {tuft(.81f),.0021f}},CERAMIC,6,0xf5d7b1);
        }
        for(int j=0;j<6;j++) {
            std::vector<geo::Knot> tie;
            for(int i=0;i<=30;i++) {
                float a=TAU*i/30;
                tie.push_back({stem(.069f+.004f*j)+(across*cosf(a)+radial*sinf(a))*.016f,.0023f});
            }
            tie.back()=tie.front();
            geo::tube(m,tie,ROPE,6,0xb79370);
        }
        // Slip climbs the spreading brush and the wall of the dish.
        // Small bubbles collect along its curved wake.
        geo::lathe(m,centre+.04f*outward,{{.089f,.047f},{.095f,.049f},{.0967f,.034f},
            {.099f,.021f},{.101f,.015f}},CERAMIC,28,0xfadab4);
        for(int i=0;i<16;i++) {
            float a=hair.range(-1.72f,.3f),r=hair.range(.061f,.133f),d=hair.range(.0012f,.0038f);
            geo::ellipsoid(m,centre+V3{r*cosf(a),.0954f,r*sinf(a)},{d,.68f*d,d},CERAMIC,9,5,0xeeb889);
        }
        use(bowl,f,std::move(m));
        // Consume the original timber choices to retain the workshop
        // layout and the shared anchors of these occupied plots.
        g.index(8); g.range(.81f,1);
        Rng floor(seed+138);
        for(int j=0;j<21;j++) {
            float a=floor.range(0,TAU),d=floor.range(.236f,.412f);
            sweep(f*at(d*cosf(a),-.002f,d*sinf(a))*rotY(-a),floor,.612f,.97f,wheel);
        }
        table(f*at(-.12f,0,-.66f),bench,.544f,.362f,.379f);
    }

    void display() {
        auto f=at(103.602f,21.575f,9.402f);
        // A single level bed underneath both pairs of trestle feet.
        for(int i=0;i<4;i++)
            block(paving,f,Paver,{0,0,(i-1.5f)*.455f},{.949f,.323f,.456f},0xe5d8cd);
        table(f*rotY(-PI*.5f),trestle,1.816f,.554f,.872f);
        for(int row=0;row<2;row++) for(int i=0;i<5;i++) {
            bool match=row==0&&i==4;
            Item what=i==1||(!row&&i==2)?Item::DryJug:Item::DryJar;
            float yaw=match?.732f:what==Item::DryJug?g.range(-.46f,1.57f):g.range(.06f,1.54f);
            float size=match?1.011f:what==Item::DryJug?g.range(.87f,1.08f):g.range(.78f,.93f);
            V3 position=match?V3{-.148f,.554f,.722f}:
                V3{row?.208f:-.184f,.554f,-.722f+i*.36f+g.range(-.015f,.015f)};
            pot(what,f,drying,position,yaw,size);
        }
        // Toe, side and shoulder supports. A pad of compressed straw
        // lines an earthen cup formed on the stone. Each cup tapers to
        // the toe of its own vessel and is stopped laterally by wedges.
        auto lead=at(104.338f,21.20f,12.858f);
        for(int sign:{-1,1}) {
            float z=sign*.288f;
            block(paving,lead,Tread,{0,0,z},{.632f,.647f,.574f},0xdbd1be);
            unsigned v=sign>0;
            auto q=g.next();
            float horizontal=v?1.183f:1.264f,vertical=v?1.351f:1.153f;
            float slope=v?.248f:.304f;
            float twist=v?1.751f:1.273f;
            auto lean=rotZ(-slope)*rotY(twist)*scale({horizontal,vertical,horizontal});
            auto jar=vessel(Item::OpenAmphora,v);
            float far=0;
            for(auto t:jar.tris) for(V3 p:{t.a,t.a+t.e1,t.a+t.e2})
                far=std::max(far,point(lean,p).x);
            // The bearing zone is the rough outer stone face below the
            // wash, between 15 and 35 mm forward of the clay wall.
            float toe=.202f-far;
            auto c=lead*at(toe,.016f,z);
            use(thrown,c*lean,std::move(jar));
            Rng straw(q);
            Mesh m;
            constexpr int n=46;
            V3 pad[12][n];
            for(int i=0;i<n;i++) {
                float a=TAU*i/n;
                float lump=.004f*cosf(a*3-v)+.004f*sinf(a*7+v)+straw.range(-.002f,.002f);
                float sag=-.022f*bell((1+cosf(a))*4)-.011f*cosf(a);
                float rim=.102f+lump+sag+.015f*sinf(a)*sinf(a);
                V3 d{cosf(a),0,sinf(a)};
                float fy[]={-.018f,-.008f,.008f,.042f,rim*.81f,rim,rim+.004f,rim-.003f,
                            .067f,.038f,.012f,.001f};
                float width[]={.133f,.142f,.148f,.143f,.118f,.097f,.078f,.058f,.043f,.034f,.027f,.017f};
                for(int j=0;j<12;j++) {
                    float r=width[j]+lump*(j>=7?.21f:1);
                    pad[j][i]=d*r+Y*fy[j]+X*(std::max(0.f,fy[j])*tanf(slope));
                }
            }
            for(int i=0;i<n;i++) {
                int k=(i+1)%n;
                for(int j=0;j<11;j++) m.quad(pad[j][i],pad[j+1][i],pad[j+1][k],pad[j][k],
                    j<4?MUD_BRICK:ROPE,j<4?0xb27648:fade(0xb58b54,straw.range(.68f,1)));
                m.tri(-Y*.018f,pad[0][i],pad[0][k],MUD_BRICK);
                m.tri({},pad[11][k],pad[11][i],ROPE);
                std::vector<geo::Knot> reed={{pad[3][i]*.81f,.002f}};
                for(int j=3;j<10;j++) {
                    auto a=pad[j][(i+j/4)%n];
                    reed.push_back({a+Y*.001f,.0026f});
                }
                reed.push_back({pad[9][(i+2)%n]*1.12f-Y*.012f,.002f});
                geo::tube(m,reed,ROPE,6,fade(0xcda864,straw.range(.59f,1)));
            }
            for(int j:{3,4,5,6}) {
                std::vector<geo::Knot> braid;
                for(int i=0;i<n;i++) {
                    V3 p=pad[j][i];
                    braid.push_back({p+Y*.002f,.0067f+.001f*sinf(i*3.72f)});
                }
                braid.push_back(braid.front());
                geo::tube(m,braid,ROPE,8,fade(0xc7985f,.68f+.041f*j));
            }
            for(float sign:{-1,1}) {
                geo::ashlar(m,{.047f,.012f,sign*.162f},{.233f,.093f,.116f},
                    LIMESTONE,straw.next(),.014f,0x977f69);
                // Cheeks lean toward the toe and clasp the outside
                // of the woven pad on both sides above the flags.
                V3 foot{.054f,.004f,sign*.177f};
                V3 end{.051f,.099f,sign*.115f};
                geo::beam(m,foot,end,.121f,.059f,WOOD,.009f,0x9c774e,X);
                geo::post(m,end-X*.029f,end+X*.033f,.013f,.011f,WOOD,13,.003f,0xc69261);
                sweep(c*at(.091f,-.016f,sign*.224f),straw,.584f,1.12f,thrown);
            }
            // A small clay chock takes the rub where the rounded shoulder
            // presses against a recessed joint in the masonry.
            geo::ashlar(m,{far+.024f,.467f*vertical-horizontal*.186f*sinf(slope),0},
                {.064f,.176f,.145f},MUD_BRICK,q,.014f,0x9f7452);
            use(thrown,c,std::move(m));
        }
    }
    // Split billets retain bark on the convex face. Cracked sapwood
    // and overburnt ends break up the bright inner surface of a split.
    void billet(Affine f,V3 p,V3 q,float size,bool charred=false) {
        V3 y=normalize(q-p),x=normalize(cross(y,Y));
        unsigned kind=g.index(5);
        part(fuel,f*Affine{x*size,q-p,cross(x,y)*size,p},666+kind+charred*10,[=] {
            Rng r(seed+kind);
            Mesh m;
            constexpr int n=16;
            V3 ring[7][n];
            float section[]={0,.021f,.136f,.477f,.736f,.965f,1};
            V3 end[n]={{-.46f,0,-.218f},{-.31f,0,-.334f},{-.176f,0,-.424f},{-.068f,0,-.422f},
                {.073f,0,-.439f},{.222f,0,-.396f},{.39f,0,-.331f},{.499f,0,-.227f},
                {.464f,0,.057f},{.246f,0,.342f},{.094f,0,.394f},{.068f,0,.223f},
                {.052f,0,.394f},{-.156f,0,.355f},{-.323f,0,.247f},{-.478f,0,.059f}};
            for(int j=0;j<7;j++) for(int i=0;i<n;i++) {
                float fy=section[j];
                auto c=end[i]*r.range(.937f,1.078f);
                if(!j||j==6) c*=charred?r.range(.656f,.884f):.89f;
                if(i==11) c.z+=.144f*sinf(fy*PI);
                float kink=sinf(fy*PI);
                if(charred)c*=1-.33f*kink-.09f*cosf(i*.81f);
                ring[j][i]=c+V3{(.073f*kind-.114f)*kink,fy+r.range(-.014f,.012f),
                    .052f*cosf(fy*4)+.057f*cosf(kind)*kink};
            }
            for(int i=0;i<n;i++) {
                int k=(i+1)%n;
                m.tri({},ring[0][i],ring[0][k],WOOD,charred?0x3b3631:0x967452);
                m.tri(Y,ring[6][k],ring[6][i],WOOD,charred?0x63574f:0xc9a372);
                for(int j=0;j<6;j++) {
                    Tint hot[]={0x746965,0x423531,0x2b201e,0x49372f,0x956244,0xde9c60};
                    float depth=.76f+.21f*cosf(1.74f*i+kind);
                    m.quad(ring[j][i],ring[j+1][i],ring[j+1][k],ring[j][k],i<7?BARK:WOOD,
                        i==10||i==11?0x412821:fade(charred?hot[j]:WHITE,r.range(.64f,.96f)*depth));
                }
            }
            for(int j=0;j<33;j++) {
                int k=r.index(6),i=r.index(16);
                V3 a=ring[k][i],b=ring[k+1][i];
                V3 n=normalize(end[i]);
                geo::tube(m,{{mix(a,b,.07f)-n*.007f,.006f},{mix(a,b,.36f)+n*.01f,.018f},
                    {mix(a,b,.97f)-n*.021f,.007f}},BARK,5,charred?0x816f5e:0xb4a389);
                if(charred&&k>0&&k<5) {
                    auto p=mix(a,b,r.range(.13f,.84f));
                    geo::ellipsoid(m,p,{.056f,.016f,.051f},SOIL,6,4,j%3?0x413532:0xb7b5ae);
                }
            }
            return m;
        },INHERIT,charred?0x9d8d7e:0xf8dfcd);
    }
    void cinders(Affine f,float radius,float level,int count) {
        part(fuel,f*at(0,level,0),451+(count>80),[=]{
            Rng r(seed+count*611);
            Mesh m;
            for(int j=0;j<count*3;j++) {
                float a=r.range(0,TAU),d=radius*sqrtf(r.unit());
                float size=j<count?r.range(.026f,.058f):r.range(.009f,.026f);
                fragment(m,r,{d*cosf(a),r.range(-.005f,.011f),d*sinf(a)},size,SOIL,
                    r.chance(.32f)?0x716d64:r.chance(.41f)?0x292926:0x413c32,1.5f);
            }
            return m;
        });
    }
    // The inside of a scorched ring is narrower than its outside.
    // Each voussoir follows the curvature of its actual bed.
    void ringStone(Mesh& m,Rng& r,float a,float b,float level,float rise,float ri,float ro,
                   float batter,Mat mat,Tint tone) {
        constexpr int n=8;
        std::array<V3,12> last{};
        for(int j=0;j<=n;j++) {
            float t=mix(a,b,float(j)/n);
            float loss=(j==0||j==n)?.008f:0;
            V3 d={sinf(t),0,cosf(t)};
            float radius=ro+r.range(-.006f,.004f)-loss;
            float bottom=level+r.range(-.003f,.003f);
            float top=level+rise+r.range(-.004f,.005f)-loss
                -.006f*bell((j-2.76f)*1.52f);
            float h=radius+batter,inner=ri+batter;
            std::array<V3,12> row={d*(ri+.012f)+Y*bottom,d*(radius-.016f)+Y*bottom,
                d*radius+Y*(bottom+.014f),d*(radius+.003f+.42f*batter)+Y*midpoint(bottom,top),
                d*(h+.003f)+Y*(top-.018f),d*(h-.004f)+Y*(top-.005f),
                d*(h-.019f)+Y*top,d*(inner+.014f)+Y*(top-.002f),
                d*(inner+.005f)+Y*(top-.009f),d*inner+Y*(top-.024f),
                d*(ri+.5f*batter)+Y*midpoint(bottom,top),d*ri+Y*(bottom+.013f)};
            for(int k=0;k<12;k++) {
                int v=(k+1)%12;
                float soot=ro>.46f&&ro<.52f&&ri<.30f?
                    (k>=8?.19f:k>=6?.45f+.156f*cosf(11*t):1.f):k>=8?.61f:1;
                Tint col=fade(tone,r.range(.96f,1.f)*soot);
                if(j) m.quad(last[k],row[k],row[v],last[v],mat,col);
                if(!j||j==n) {
                    V3 centre=(row[3]+row[10])*.5f;
                    m.tri(centre,row[j?v:k],row[j?k:v],mat,col);
                }
            }
            last=row;
        }
    }
    void oven(Affine f,bool firing) {
        // Dry-built chamber over a fire mouth. Rings are laid on a
        // tapering form, with the throat left open at the crown.
        const float radius=.783f;
        part(kiln,f,906,[&] {
            Mesh m;
            geo::lathe(m,{},{{-.192f,.76f},{.066f,.827f},{.08f,.825f},
                {.122f,.791f},{.130f,.669f}},LIMESTONE,52,0x958874);
            Rng r(seed+3419);
            float profile[]={radius,.808f,.79f,.785f,.804f,.803f,.78f,.76f,.718f,
                .658f,.571f,.47f,.36f,.268f,.258f};
            for(int j=0;j<14;j++) {
                bool mouth=j<3, gate=j>=5&&j<10;
                float gap=mouth?.355f:gate?asinf(.293f/profile[j]):0;
                float start=PI*.5f+(gap?gap:.14f*(j%2));
                float sweep=TAU-2*gap;
                int n=std::max(8,int(roundf(sweep*profile[j]/.283f)));
                float base=.125f+.102f*j;
                float thickness=j>=12?.164f:.19f;
                float a=start;
                for(int i=0;i<n;i++) {
                    float b=start+sweep*(i+1+(i==n-1?0:r.range(-.158f,.142f)))/n;
                    float tint=r.range(.71f,1);
                    float soot=bell((j-3.44f)*.482f)*bell((1-sinf((a+b)*.5f))*7.8f);
                    tint*=1-.64f*soot-.47f*bell((j-13)*.58f);
                    ringStone(m,r,a-PI*.5f,b-PI*.5f,base,.11f,profile[j]-thickness,profile[j]+r.range(-.007f,.007f),
                        profile[j+1]-profile[j],j<3?TERRACOTTA:MUD_BRICK,fade(j<6?0xc29475:0xc38d64,tint));
                    a=b;
                }
            }
            // Trowelled throat. A coiled liner projects through the last
            // course with a sooted, half-vitrified lip around the flue.
            geo::lathe(m,{},{{1.393f,.122f},{1.461f,.134f},{1.533f,.118f},{1.548f,.127f},
                {1.563f,.126f},{1.576f,.109f},{1.572f,.082f},{1.557f,.074f},{1.468f,.071f},
                {1.386f,.081f},{1.393f,.122f}},MUD_BRICK,53,0x48342b);
            geo::append(m,dressed(Rubble,6),at(0,.555f,.721f)*scale({.732f,.138f,.326f}),
                MUD_BRICK,0x745443);
            // Central support carries a perforated firing deck. Fire
            // and hot gas travel between the radial shelves and up the
            // narrow gaps between stacked pots.
            geo::lathe(m,{},{{.126f,.142f},{.203f,.114f},{.48f,.128f},{.546f,.178f},
                {.593f,.192f}},MUD_BRICK,29,0x553f37);
            for(int i=0;i<16;i++) {
                float a=i*TAU/16,b=a+TAU/16;
                ringStone(m,r,a+.018f,b-.018f,.549f,.073f,.088f,.632f,-.008f,
                    MUD_BRICK,fade(0x795247,r.range(.62f,.95f)));
            }
            geo::append(m,dressed(Rubble,2),at(0,1.189f,.475f)*scale({.784f,.121f,.317f}),
                MUD_BRICK,0x96634e);
            geo::append(m,dressed(Paver,5),at(0,.623f,.679f)*scale({.649f,.104f,.347f}),
                MUD_BRICK,0x9d654f);
            for(int sign:{-1,1})for(int k=0;k<4;k++)
                geo::append(m,dressed(Rubble,k+sign+1),at(sign*.286f,.71f+.12f*k,.613f-.043f*k)
                    *scale({.114f,.134f,.283f}),MUD_BRICK,0x8c5946);
            geo::lathe(m,{},{{.124f,.519f},{.142f,.537f},{.177f,.411f}},SOIL,36,0x2a2219);
            return m;
        });
        for(int i=-1;i<=1;i++)
            pots.place(Item::DryJug,f*at(i*.208f,.624f,.217f-.068f*abs(i))*rotY(.37f*i)*scale(.81f),kiln,72+i);
        pots.place(Item::DryJar,f*at(-.148f,.624f,-.153f)*scale(.787f),kiln,27);
        pots.place(Item::DryBowl,f*at(.193f,.624f,-.191f),kiln,25);
        // The unloaded kiln has its four closure courses dry stacked
        // next to the mouth. The firing kiln has them sealed with clay.
        part(kiln,f,910+firing,[&]{
            Mesh m;
            for(int i=0;i<4;i++)for(int j=0;j<2;j++) {
                float x=(j-.5f)*.232f;
                auto p=firing?at(x,.738f+i*.115f,.642f-.038f*i):
                    at(.631f+x,.121f*(i+1),.91f)*rotY(.043f*i);
                geo::append(m,dressed(Rubble,11-i*2-j),p*scale({.242f,.124f,.166f}),
                    MUD_BRICK,i==1?0xb98969:0x82543a);
                if(firing)geo::ashlar(m,{x,.675f+i*.115f,.645f-.038f*i},
                    {.24f,.128f,.132f},MUD_BRICK,481+i*8+j,.011f,0xa66e52);
            }
            return m;
        });
        cinders(f,.407f,.17f,68);
        for(int i=-1;i<=1;i++)
            billet(f,{i*.147f,.207f,.191f},{i*.112f+.026f,.155f,.79f+.17f*i},.104f+.014f*i,true);
        billet(f,{-.189f,.246f,.248f},{.166f,.283f,.583f},.091f,true);
        Rng ash(seed+int(f.p.z*102));
        for(int i=0;i<41;i++) {
            float a=ash.range(-PI,PI),d=ash.range(.835f,1.053f);
            sweep(f*at(d*sinf(a),-.001f,d*cosf(a))*rotY(a),ash,ash.range(.71f,1.261f),1.09f,kiln);
        }
        Mesh spoil;
        for(int i=0;i<148;i++) {
            float x=ash.range(-.242f,.269f),z=ash.range(.521f,1.321f);
            fragment(spoil,ash,{x,z<.723f?.126f:-.001f,z},ash.range(.006f,.049f),SOIL,
                ash.chance(.6f)?0x665a4e:0x372c26,1.16f);
        }
        use(fuel,f,std::move(spoil));
        if(firing) w.anchors.push_back({"forge",point(f,{0,1.57f,0})});
        for(int i=0;i<3;i++) for(int j=0;j<4-i;j++) {
            float x=-1.256f+.128f*(j+.5f*i);
            float y=.033f+.087f*i;
            billet(f,{x,y,-.497f+ash.range(-.112f,.082f)},
                {x+ash.range(-.044f,.036f),y+.006f,g.range(.203f,.764f)},ash.range(.115f,.147f));
        }
    }
    void cook(Affine f) {
        part(hearth,f,337,[&]{
            Mesh m;
            geo::lathe(m,{},{{-.153f,.459f},{.157f,.469f},{.188f,.443f},{.192f,.326f},
                {.142f,.287f}},MUD_BRICK,36,0x896042);
            geo::lathe(m,{},{{.133f,.332f},{.179f,.305f},{.186f,.26f}},SOIL,40,0x392b21);
            Rng ash(seed+310);
            for(int i=0;i<14;i++) {
                float a=TAU*i/14;
                ringStone(m,ash,a,a+TAU/14,-.035f,ash.range(.257f,.273f),.286f,
                    ash.range(.473f,.514f),ash.range(-.015f,.014f),LIMESTONE,
                    fade(ash.chance(.39f)?0x705546:0x9c7455,ash.range(.74f,1)));
            }
            // Three hand-formed fired-clay rests. Curved inner edges
            // support the belly of a cooking pot above the cinders.
            for(int i=0;i<3;i++) {
                float a=TAU*i/3+.213f;
                Mesh rest;
                constexpr int n=46;
                V3 row[9][n];
                for(int j=0;j<n;j++) {
                    float t=TAU*j/n;
                    float x=cosf(t),z=sinf(t);
                    float r=ash.range(.978f,1.022f)+.042f*cosf(3*t+i*1.6f);
                    row[0][j]={x*.102f*r,.195f,.376f+z*.086f};
                    row[1][j]={x*.112f*r,.247f,.376f+z*.095f};
                    row[2][j]={x*.096f*r,.261f,.365f+z*.088f};
                    row[3][j]={x*.081f*r,.289f,.345f+z*.079f};
                    row[4][j]={x*.067f*r,.327f,.302f+z*.088f};
                    row[5][j]={x*.061f*r,.356f,.267f+z*.073f};
                    row[6][j]={x*.057f*r,.376f+.016f*z,.258f+z*.067f};
                    row[7][j]={x*.054f*r,.391f+.021f*z+.012f*x*x,.258f+z*.054f};
                    row[8][j]={x*.042f*r,.392f+.018f*z+.009f*x*x,.258f+z*.042f};
                    for(int k=0;k<9;k++){
                        float heel=bell((k-1)*.75f);
                        row[k][j].x+=x*.027f*heel+.019f*(i-1)*sinf(k*.535f);
                        row[k][j].y+=.003f*sinf(3*t+i*2.32f)-.015f*heel;
                        row[k][j].z+=z*.018f*heel;
                    }
                }
                for(int j=0;j<n;j++) {
                    int k=(j+1)%n;
                    rest.tri({0,.195f,.376f},row[0][j],row[0][k],MUD_BRICK);
                    rest.tri({0,.389f,.258f},row[8][k],row[8][j],MUD_BRICK,0x382820);
                    for(int r=0;r<8;r++) rest.quad(row[r][j],row[r+1][j],row[r+1][k],row[r][k],MUD_BRICK,
                        fade(r>4?0x31241c:0x966349,ash.range(.58f,1.f)*(1-.65f*bell((j-18)*.198f))));
                }
                geo::append(m,rest,rotY(a)*scale({1.159f+.135f*i,.967f,1.012f}));
                for(int j=0;j<61;j++) {
                    float b=a+ash.range(-.492f,.47f),radius=ash.range(.297f,.453f);
                    fragment(m,ash,{radius*sinf(b),.222f,radius*cosf(b)},ash.range(.009f,.047f),
                        SOIL,j%4?0x312a25:0xadaba8,1.11f);
                }
            }
            for(int j=0;j<216;j++) {
                float a=ash.range(0,TAU),d=ash.range(.451f,.732f);
                fragment(m,ash,{d*cosf(a),.001f,d*sinf(a)},ash.range(.004f,.042f),SOIL,
                    ash.chance(.51f)?0x6c6158:0x3e3026,1.13f);
            }
            return m;
        });
        cinders(f,.276f,.181f,89);
        billet(f,{-.183f,.209f,-.041f},{.143f,.201f,.192f},.083f,true);
        billet(f,{.085f,.207f,-.199f},{.191f,.213f,.086f},.072f,true);
        billet(f,{.167f,.258f,-.105f},{-.094f,.251f,.168f},.085f,true);
        Rng ash(seed+int(f.p.z*38));
        for(int i=0;i<21;i++) {
            float a=ash.range(-PI,PI),d=ash.range(.497f,.591f);
            sweep(f*at(d*sinf(a),-.001f,d*cosf(a))*rotY(a),ash,ash.range(.51f,1.14f),1.09f,hearth);
        }
        w.anchors.push_back({"hearth",point(f,{0,.248f,0})});
    }
    struct Plot {
        float a,end,head,high,base;
    };
    static constexpr Plot sections[]={
        {4.46f,18.06f,9.02f,23.13f,21.575f},
        {18.61f,32.05f,22.26f,20.f,19.69f},
        {32.67f,46.1f,36.36f,19.02f,18.68f},
        {49.99f,64.5f,53.36f,17.78f,17.41f},
        {65.13f,81.79f,69.14f,16.52f,16.30f},
        {82.47f,95.6f,86.03f,15.24f,14.25f},
        {96.26f,109.51f,99.91f,11.66f,10.66f},
        {110.12f,123.62f,113.86f,8.f,7.03f}
    };
    void washPost(Affine f,V3 foot,float y) {
        float h=y-foot.y;
        f=f*translate(foot);
        timber(hook,f,{0,-.018f,0},{0,h+.165f,0},.111f,.103f);
        for(float j:{.149f,.467f}) {
            timber(hook,f,{0,j,.044f},{.32f,j,.044f},.072f,.083f);
            pin(hook,f,{0,j,0},Z*.17f,.014f,IRON);
        }
        for(float sign:{-1,1}) {
            timber(hook,f,{0,.435f,sign*.449f},{0,1.584f,sign*.04f},.064f,.069f,0xbeab94,X);
            block(hook,f,Cap,{0,.519f,sign*.449f},{.173f,.128f,.171f});
            pin(hook,f,{.11f,.476f,sign*.449f},X*.37f,.017f,IRON);
        }
        pin(hook,f,{0,1.545f,0},Z*.174f,.0145f,BRONZE);
        for(float offset:{-.063f,.069f})
            pin(hook,f,{0,h+offset,0},Z*.158f,.015f);
        // One unbroken lashing climbs the brace pair, crosses under
        // itself and comes back to two half hitches around the bight.
        Mesh m;
        std::vector<geo::Knot> loop;
        constexpr int pieces=44;
        for(int j=0;j<=pieces*5;j++) {
            float a=TAU*j/pieces;
            float level=1.392f+.0204f*j/pieces;
            auto oval=[](float x) {return copysignf(powf(fabsf(x),.511f),x);};
            float flare=.145f-(level-1.391f)*.363f;
            loop.push_back({{-.062f*oval(cosf(a)),level+.012f*sinf(a+.342f),
                flare*oval(sinf(a))},.0103f});
        }
        V3 bends[]={{-.076f,1.512f,.031f},{-.081f,1.494f,.042f},
            {-.083f,1.451f,.031f},{-.078f,1.397f,.019f},{-.062f,1.379f,.024f},
            {-.054f,1.381f,.001f},{-.069f,1.414f,-.012f},
            {-.083f,1.433f,.007f},{-.096f,1.433f,.027f},{-.089f,1.421f,.047f},
            {-.073f,1.412f,.059f},{-.068f,1.402f,.04f},{-.079f,1.407f,.016f},
            {-.096f,1.413f,.018f},{-.103f,1.409f,.036f},{-.101f,1.379f,.053f},
            {-.091f,1.341f,.057f},{-.089f,1.301f,.051f}};
        for(auto p:bends) loop.push_back({p,.0097f});
        geo::tube(m,loop,ROPE,10,0xc69771);
        for(int j=0;j<9;j++) {
            float a=TAU*j/9.f;
            V3 p=loop.back().p,d{cosf(a),0,sinf(a)};
            geo::tube(m,{{p+d*.004f,.0027f},{p+d*.009f-Y*.014f,.0022f},
                {p+d*.016f-Y*(.021f+.005f*(j%4)),.00057f}},ROPE,5,0xb5966d);
        }
        use(hook,f,std::move(m));
    }
    void plant(Affine f,float size) {
        // A chipped low pitcher reused as a planting tub. Earth rises
        // behind the rim. The herb builder receives its finished level.
        auto local=f*scale(size);
        part(flowers,local,418,[] {
            Mesh m;
            geo::lathe(m,{},{{0,.113f},{.009f,.119f},{.018f,.119f},{.03f,.106f},
                {.066f,.117f},{.14f,.161f},{.182f,.18f},{.211f,.181f},
                {.259f,.166f},{.279f,.155f},{.29f,.158f},{.314f,.18f},
                {.323f,.181f},{.332f,.176f},{.336f,.168f},{.33f,.159f},
                {.301f,.143f},{.277f,.142f},{.188f,.15f},{.054f,.084f}},TERRACOTTA,48,0xeab99b);
            for(float x:{-1.f,1.f}) {
                geo::tube(m,{{{x*.144f,.276f,-.011f},.018f},
                    {{x*.189f,.284f,-.018f},.012f},{{x*.208f,.263f,0},.011f},
                    {{x*.209f,.23f,.023f},.013f},{{x*.168f,.2f,.031f},.019f}},TERRACOTTA,12,0xebb594);
            }
            Rng soil(seed^3144);
            constexpr int n=38;
            V3 surface[11][n];
            auto level=[](float x,float z) {
                return .301f+.004f*cosf(51*x+12*z)+.005f*sinf(46*z-8*x)+.002f*cosf(117*z+55*x);
            };
            for(int j=0;j<=10;j++) for(int i=0;i<n;i++) {
                float a=TAU*i/n,r=.01456f*(j+soil.range(-.136f,.136f));
                if(!j)r=.006f;
                float x=r*cosf(a),z=r*sinf(a);
                surface[j][i]={x,level(x,z)+soil.range(-.002f,.002f),z};
            }
            for(int i=0;i<n;i++) {
                int k=(i+1)%n;
                m.tri({0,.307f,0},surface[0][k],surface[0][i],SOIL,0x6b4c36);
                for(int j=0;j<10;j++) m.quad(surface[j][i],surface[j][k],surface[j+1][k],surface[j+1][i],
                    SOIL,soil.chance(.62f)?0x755f4d:0x6e5239);
            }
            for(int i=0;i<112;i++) {
                float a=soil.range(0,TAU),r=soil.range(.009f,.135f);
                float x=r*sinf(a),z=r*cosf(a);
                fragment(m,soil,{x,level(x,z)-.001f,z},soil.range(.0037f,.023f),
                    soil.chance(.72f)?SOIL:LIMESTONE,soil.chance(.4f)?0x594735:0x79614c,1.38f);
            }
            return m;
        });
        w.anchors.push_back({"pot",point(local,{0,.303f,0})});
    }
    void cistern(Affine f) {
        // A stone draw-ring with a concave wear scar at the lip.
        // Pitch the overflow channel into a small soak beside it.
        part(water,f,430,[&] {
            Mesh m;
            Rng r(seed+339);
            // A lined reservoir with mortar between the outer courses.
            // The liner meets the water directly, behind the collar.
            geo::lathe(m,{},{{-.114f,.431f},{.194f,.424f},{.342f,.409f},
                {.342f,.311f},{.074f,.311f},{.047f,.28f}},
                PLASTER,78,0x84705b);
            geo::lathe(m,{},{{.45f,.311f},{.45f,.405f},{.582f,.395f},{.589f,.328f},
                {.562f,.311f},{.45f,.311f}},PLASTER,78,0x84705b);
            geo::lathe(m,{},{{.07f,.318f},{.391f,.318f},{.395f,.311f},
                {.391f,.306f},{.391f,.265f}},WATER,87,0xb3d2cb);
            for(int i=0;i<16;i++)
                ringStone(m,r,.125f+i*(TAU-.25f)/16-.005f,.125f+(i+1)*(TAU-.25f)/16+.005f,
                    .334f,.127f,.311f,.401f,0,PLASTER,0x867965);
            // Socket through the lining and third stone course. Water
            // bears 20 mm above the invert at the mouth of the pipe.
            Mesh bearing;
            geo::lathe(bearing,{},{{0,.046f},{.008f,.062f},{.114f,.093f},{.145f,.078f},{.151f,.051f},
                {.151f,.037f},{0,.037f},{0,.046f}},PLASTER,32,0x8c7966);
            geo::append(m,bearing,at(0,.393f,.304f)*rotX(PI*.5f+.10f));
            // Pack the two lower corners of the penetration. Leave
            // the centre of the collar and the bore completely open.
            for(int side:{-1,1}) {
                geo::ashlar(m,{side*.092f,.395f,.407f},{.078f,.197f,.088f},
                    MUD_BRICK,seed+side,.009f,0x977e6b);
            }
            geo::ashlar(m,{0,.476f,.391f},{.178f,.063f,.116f},
                MUD_BRICK,seed+7,.008f,0x96785f);
            for(int j=0;j<4;j++) {
                int n=j==3?9:12;
                float first=j==2?.14f:j*.21f;
                float a=first;
                float bottoms[]={-.073f,.134f,.309f,.501f};
                float heights[]={.214f,.181f,.199f,.151f};
                float inner=j==3?.307f:.336f,outer[]={.497f,.465f,.447f,.478f};
                for(int k=0;k<n;k++) {
                    float b=first+(j==2?TAU-.28f:TAU)*(k+1+(k==n-1?0:r.range(-.114f,.131f)))/n;
                    ringStone(m,r,a,b,bottoms[j],heights[j],inner,outer[j]+r.range(-.004f,.008f),
                        j<3?-.016f:-.004f,j?LIMESTONE:WET_ROCK,fade(j==3?0xe4cfbc:0xb6a08a,r.range(.68f,1)));
                    a=b;
                }
            }
            // Repeated draws of the cord polish adjacent scars at one
            // particular place on the rim.
            for(float t:{-.754f,-.692f}) {
                V3 axis{sinf(t),0,cosf(t)};
                geo::tube(m,{{axis*.311f+Y*.613f,.004f},{axis*.32f+Y*.638f,.006f},
                    {axis*.366f+Y*.647f,.0046f},{axis*.443f+Y*.647f,.0053f},
                    {axis*.464f+Y*.631f,.004f}},WET_ROCK,8,0x9d805d);
            }
            // A small drawpot. Its bronze bail engages a knotted line
            // over a removable carrying pole laid across the coping.
            V3 pot{.049f,.326f,.088f};
            geo::lathe(m,pot,{{0,.046f},{.009f,.056f},{.027f,.063f},{.091f,.075f},
                {.107f,.081f},{.113f,.076f},{.114f,.069f},{.028f,.057f},{.012f,.04f}},
                TERRACOTTA,38,0xe2b084);
            geo::lathe(m,pot,{{.016f,.057f},{.095f,.07f},{.098f,.067f},{.096f,.046f}},
                WATER,36,0xafd1c7);
            for(int sign:{-1,1}) {
                V3 base=pot+V3{.082f*sign,.09f,0};
                geo::tube(m,{{base+V3{-.013f*sign,-.019f,0},.009f},{base+V3{.01f*sign,-.008f,0},.009f},
                    {base+V3{.012f*sign,.009f,0},.009f},{base+V3{-.008f*sign,.016f,0},.009f}},
                    TERRACOTTA,8,0xca9971);
                geo::tube(m,{{base-Z*.011f+Y*.019f,.0037f},{base-Z*.012f,.0037f},
                    {base+Z*.013f,.0037f},{base+Z*.014f+Y*.018f,.0037f},
                    {base+V3{-.004f*sign,.069f,0},.004f},
                    {pot+V3{.054f*sign,.189f,0},.004f},{pot+Y*.208f,.004f}},BRONZE,8,0xa79471);
            }
            V3 tie=pot+Y*.208f;
            geo::tube(m,{{tie+X*.022f+Y*.043f,.005f},{tie+X*.011f+Y*.016f,.0056f},
                {tie+Z*.012f,.006f},{tie-Y*.009f,.006f},{tie-Z*.012f,.006f},
                {tie+Y*.016f,.006f},{tie+Y*.119f,.006f}},ROPE,8);
            V3 pole={.049f,.685f,.088f};
            geo::tube(m,{{pole-X*.617f,.022f},{pole-X*.612f,.025f},{pole-X*.48f,.035f},{pole-X*.295f,.036f},
                {pole,.029f},{pole+X*.322f,.032f},{pole+X*.558f,.027f},
                {pole+X*.562f,.023f}},WOOD,24,0xa28975);
            for(int side:{-1,1}) {
                // A removable yoke sits in a pair of lined stone shoes.
                // The seat follows the taper of the wood. Cord stops at
                // the inside cheeks arrest axial motion under the load.
                float rad=side<0?.0346f:.0311f;
                V3 centre{side*.389f,pole.y,pole.z};
                geo::ashlar(m,centre-Y*.056f,{.113f,.039f,.137f},LIMESTONE,
                    seed+side,.005f,0x938270);
                std::array<V3,12> section,prev{};
                for(int i=0;i<=32;i++){
                    float a=(i/32.f-.5f)*3.66f;
                    V3 direction={0,-cosf(a),sinf(a)};
                    float ru=rad+.014f+.006f*cosf(a);
                    for(int k=0;k<6;k++) {
                        float x[]={-.046f,-.043f,-.038f,.038f,.043f,.046f};
                        float bevel=k==0||k==5?.004f:0;
                        section[k]=centre+X*x[k]+direction*(rad+bevel);
                        section[11-k]=centre+X*x[k]+direction*(ru-bevel);
                    }
                    if(i)for(int k=0;k<12;k++){
                        int q=(k+1)%12;
                        m.quad(prev[k],section[k],section[q],prev[q],k<5?BRONZE:LIMESTONE,
                               k<5?0xb49371:0xae9583);
                    }
                    if(i==0||i==32)for(int k=0;k<5;k++) {
                        if(i)m.quad(section[k],section[11-k],section[10-k],section[k+1],BRONZE);
                        else m.quad(section[k],section[k+1],section[10-k],section[11-k],BRONZE);
                    }
                    prev=section;
                }
                std::vector<geo::Knot> stop;
                for(int k=0;k<=120;k++) {
                    float a=TAU*k/30;
                    stop.push_back({centre-X*(side*(.05f+.00031f*k))
                        +(Z*sinf(a)-Y*cosf(a))*(rad+.004f),.0052f});
                }
                V3 tip=stop.back().p;
                stop.push_back({tip+V3{side*.015f,-.011f,.002f},.005f});
                stop.push_back({tip+V3{side*.028f,-.007f,.018f},.005f});
                stop.push_back({tip+V3{side*.027f,.024f,.036f},.005f});
                stop.push_back({tip+V3{side*.02f,.046f,.028f},.004f});
                geo::tube(m,stop,ROPE,10,0xbe9668);
            }
            std::vector<geo::Knot> line;
            for(int j=0;j<=96;j++) {
                float a=TAU*j/24;
                line.push_back({pole+V3{j*.00048f,-.034f*cosf(a),.034f*sinf(a)},.0062f});
            }
            line.push_back({pole+V3{.041f,-.047f,.014f},.006f});
            line.push_back({pole+V3{.019f,-.039f,.04f},.006f});
            line.push_back({pole+V3{.006f,-.015f,.038f},.006f});
            line.push_back({pole+V3{-.013f,-.084f,.022f},.006f});
            geo::tube(m,line,ROPE,8,0xe7d2b9);
            return m;
        });
        // Socketed half-pipes drop 9 mm per lap. A bed of crushed
        // stone under the channel stops the joints pulling apart.
        Rng ash(seed+3423);
        for(int i=0;i<4;i++) {
            float z=.502f+.366f*i;
            part(sill,f*at(0,.141f-i*.009f,z)*rotX(.025f),431+i,[=] {
                Mesh m;
                Rng r(seed+i+171);
                std::array<V3,22> prev{};
                for(int k=0;k<=8;k++) {
                    float u[]={0,.009f,.019f,.033f,.114f,.223f,.312f,.356f,.381f};
                    float lip[]={.012f,.014f,.011f,0,0,0,0,0,-.004f};
                    std::array<V3,22> p;
                    for(int j=0;j<22;j++) {
                        bool inner=j>=11;
                        float a=PI*(inner?21-j:j)/10;
                        float radial=(inner?.081f:.104f)+lip[k]+r.range(-.0022f,.0023f);
                        p[j]={radial*cosf(a),-radial*sinf(a)+r.range(-.001f,.001f),u[k]};
                    }
                    for(int j=0;j<22;j++) {
                        int t=(j+1)%22;
                        if(k) m.quad(prev[j],p[j],p[t],prev[t],TERRACOTTA,
                            j>=14&&j<18?0x7b5841:j>10?0xa68c77:0xc88056);
                        if(j<10&&k==0) m.quad(p[j],p[j+1],p[20-j],p[21-j],TERRACOTTA);
                        if(j<10&&k==8) m.quad(p[j],p[21-j],p[20-j],p[j+1],TERRACOTTA);
                    }
                    prev=p;
                }
                return m;
            });
            // Support the outer barrel at its belly. The low point
            // of the inner tile stays above this course throughout
            // the lap, including where the wider socket bears.
            block(sill,f,Paver,{0,.035f-i*.009f,z+.175f},{.321f,.101f,.383f},0x99846f,MUD_BRICK);
            for(float sign:{-1,1}) {
                block(sill,f,Rubble,{sign*.156f,.089f-i*.009f,z+.18f},{.116f,.15f,.371f},0x977869);
                for(int j=0;j<3;j++)
                    sweep(f*at(sign*ash.range(.171f,.268f),.002f,z+.128f*j)*rotY(1.57f),ash,
                        ash.range(.63f,.99f),1.25f,sill);
            }
        }
        // The soak has no smooth floor. Darkened shingle and broken
        // tile fill the shallow hollow beyond the projecting last tile.
        part(sill,f*at(0,0,2.186f),439,[] {
            Rng r(seed+2143);
            Mesh m;
            geo::lathe(m,{},{{-.051f,.293f},{.006f,.322f},{.013f,.298f},{.009f,.163f}},
                SOIL,42,0x534633);
            for(int j=0;j<247;j++) {
                float a=r.range(0,TAU),d=.337f*sqrtf(r.unit());
                fragment(m,r,{d*cosf(a),r.range(.004f,.011f),d*sinf(a)},r.range(.016f,.073f),
                    r.chance(.82f)?WET_ROCK:TERRACOTTA,fade(0xb6a496,r.range(.54f,1)),1.162f);
            }
            return m;
        });
        for(int j=0;j<9;j++) {
            float a=TAU*(j-4)/11;
            block(sill,f,Rubble,{.34f*sinf(a),ash.range(.036f,.097f),2.186f+.32f*cosf(a)},
                {ash.range(.145f,.211f),.147f,ash.range(.116f,.173f)},0xa79785);
        }
        Mesh spout;
        geo::lathe(spout,{},{{0,.045f},{.035f,.052f},{.063f,.055f},{.068f,.049f},
            {.279f,.038f},{.287f,.045f},{.309f,.046f},{.323f,.041f},{.324f,.029f},
            {.317f,.027f},{.074f,.033f},{0,.022f},{0,.045f}},TERRACOTTA,24,0xc7ae8d);
        use(water,f*at(0,.393f,.304f)*rotX(PI*.5f+.10f),std::move(spout));
        Mesh run;
        geo::ashlar(run,{0,.087f,.505f},{.203f,.108f,.046f},TERRACOTTA,seed+481,.009f,0x9d6949);
        geo::tube(run,{{{0,.381f,.296f},.011f},{{0,.363f,.392f},.011f},
            {{0,.347f,.592f},.009f},{{0,.342f,.624f},.008f},{{0,.325f,.652f},.0073f},
            {{0,.293f,.685f},.0066f},{{0,.214f,.726f},.0058f},{{0,.058f,.766f},.0049f}},WATER,14);
        // The impacted stream backs up at the inlet. Follow the fall
        // of the jointed tiles with a single continuous free surface.
        std::vector<geo::Knot> stream;
        for(int i=0;i<=84;i++) {
            float z=.52f+i*.0173f;
            float fall=.025f*(z-.502f);
            float ripple=.0019f*cosf(z*161)*bell((z-.766f)*16)+.0009f*sinf(36*z);
            stream.push_back({{.003f*sinf(z*26),(.057f-fall+ripple)*2.5f,z},
                              .048f+.003f*sinf(z*42)});
        }
        stream.push_back({{0,.012f,1.995f},.041f});
        stream.push_back({{0,-.009f,2.023f},.032f});
        Mesh pour;
        geo::tube(pour,stream,WATER,32,0xa7c9ba);
        geo::append(run,pour,scale({1,.4f,1}));
        geo::lathe(run,{0,0,2.175f},{{.002f,.188f},{.014f,.193f},{.016f,.177f},
            {.015f,.108f}},WATER,48,0x9d9076);
        use(sill,f,std::move(run));
        pot(Item::Hydria,f,crockery,{-.692f,0,-.253f},.752f);
    }
    void plot(int i,int side) {
        auto [a,end,head,high,y]=sections[i];
        if(side<0&&i!=0) head+=i%3==1?.49f:.19f;
        auto f=street(side);
        g=Rng(seed+18351*i+side*731);
        bool first=i==0,shop=first&&side==1;
        bool two=(i*17+side*149)%4!=0 && !(i==2&&side==-1);
        Finish lime{PLASTER,tint({1,g.range(.86f,.985f),g.range(.71f,.96f)})};
        Finish gold{OCHRE,tint({1,g.range(.82f,.98f),g.range(.76f,.98f)})};
        Finish front=shop?gold:first?lime:g.chance(.34f)?gold:lime;
        Finish upperRoom=g.chance(.82f)?lime:gold;
        float frontEdge=first?.16f:g.range(.1f,1.04f);
        if((i==1&&side==1)||(i==2&&side==-1)||(i==4&&side==1)) frontEdge=1.72f;
        float wing=first?4.44f:g.range(3.87f,4.52f),rear=g.range(9.86f,10.23f);
        float alley=first?(shop?.57f:.21f):i>=5?1.48f:g.range(.63f,1.06f);
        float endShop=first?(shop?13.97f:14.73f):end-g.range(3.11f,4.f);
        float startShop=head+(first?.38f:.53f);
        float doorZ=first?(shop?11.176f:11.22f):i==1?24.58f:startShop+1.447f;
        float apron=first?.17f:g.range(.088f,.25f);
        float outer=g.range(13.33f,13.59f);
        float storeHeight=two?g.range(5.40f,5.87f):g.range(2.8f,3.42f);
        float loftStart=head+.56f;
        float platform=4.98f;
        float rearDoor=loftStart+platform+1.14f;
        if(std::getenv("POLIS_POTTERS_BED"))
            std::fprintf(stderr,"court %d side %+d y %.3f front %.2f..%.2f z %.2f..%.2f door %.2f step %.3f hall %.2f rear %.3f..%.3f loft %d gate %.3f\n",
                i,side,y,alley,wing,startShop,endShop,doorZ,grade(doorZ),frontEdge,rear,outer,two,rearDoor);

        Footprint hall{frontEdge,outer,a,head,high},court{alley,outer,head,end,y};
        verge(f,a,head,frontEdge+.011f);
        verge(f,head,endShop,alley+.021f);
        verge(f,endShop,end,first?.184f:apron+.015f);
        floor(f,hall,true,true,true,true);
        if(!first) floor(f,court,true,true,true,false);
        else {
            floor(f,{alley,wing,head,endShop,y},true,false,true,false);
            floor(f,{wing,outer,head,end,y},true,true,true,false);
            floor(f,{.17f,wing,endShop,end,20.374f},true,false,true,true);
            approach(f*west(wing,0,16.767f),1.179f,20.374f,y,1.862f,7);
        }
        float top=g.range(3.27f,3.81f);
        if(!first&&i%3==1&&side<0) top=3.11f;
        if(i==1&&side==1) top=3.86f;
        float entrance=6.67f+g.range(-.28f,.21f);
        // Some households have extended the uphill range into a
        // separate side room. Its ridge turns across the slope and
        // its lower end wall abuts the taller hall's return.
        bool annex=(i==1&&side>0)||(i==2&&side<0)||(i==3&&side>0)||
            (i==4&&side<0)||(i==5&&side>0)||(i==6&&side<0)||(i==7&&side<0);
        float joint=annex?4.842f:frontEdge;
        Finish sideWall=(i==3||i==4||i==6)?gold:lime;
        if(annex) {
            float h=2.50f+.09f*(i%3);
            top=std::max(top,3.81f);
            float span=joint-frontEdge;
            panel(f*at(frontEdge,high,head),span,h,sideWall,
                {{span*.5f,1.26f,.82f,.81f,.618f,.782f,true}});
            panel(f*north(joint,high,a),span,h,sideWall);
            panel(f*west(frontEdge,high,a+thick),hall.depth()-2*thick,h,sideWall,
                {{(hall.depth()-.76f)*.5f,1.06f,.835f,.914f,1.21f,.24f,true}});
            panel(f*west(joint,high,a+thick),hall.depth()-2*thick,top,lime,
                {{(hall.depth()-.76f)*.5f,0,1.19f,2.31f,1.41f,1.45f}});
            gable(f,{frontEdge,joint,a,head,high},h,false,sideWall,.169f,.167f);
            hall.x0=joint;
        } else {
            panel(f*west(frontEdge,high,a+thick),hall.depth()-2*thick,top,lime,
                {{(hall.depth()-.76f)*.5f,1.21f,.69f,.97f,g.chance(.48f)?1.3f:0,0,true}});
        }
        std::vector<Hole> inner={{entrance-joint,0,1.29f,2.30f,1.51f,1.49f},
            {hall.width()-1.84f,1.43f,.68f,.88f,0,0,true}};
        std::vector<Hole> back={{2.45f,1.44f,.84f,.70f,0,0,true}};
        if(!annex) {
            inner.push_back({2.20f,1.39f,.84f,.98f,.14f,.86f,true});
            back.push_back({9.88f,1.29f,.67f,.94f,0,0,true});
        }
        panel(f*at(joint,high,head),hall.width(),top,lime,inner);
        panel(f*north(outer,high,a),hall.width(),top,lime,back);
        panel(f*east(outer,high,head-thick),hall.depth()-2*thick,top,lime);
        gable(f,hall,top,true,lime,.18f,first?.177f:.218f);
        int houseRise=int(ceilf((high-y)/.179f));
        approach(f*at(entrance,0,head),1.52f,y,high,.29f*houseRise,houseRise);
        shade(f*at(6.73f,y,head),first?2.8f:2.14f,3.18f,first?3.91f:high-y+2.34f);
        // A gallery facing into the open court.
        Footprint room{rear,outer,loftStart,end-.144f,y};
        std::vector<Hole> roomFace={{rearDoor-loftStart,0,1.19f,2.31f,1.51f,1.46f},
            {1.44f,1.23f,.711f,.977f,0,0,true}};
        if(two) {
            roomFace.push_back({rearDoor-loftStart,2.83f,1.19f,2.31f,0,0});
            roomFace.push_back({1.44f,4.10f,.711f,.977f,.8f,.91f,true});
            upper(f,room,platform);
        }
        panel(f*west(rear,y,loftStart),room.depth(),storeHeight,upperRoom,roomFace);
        panel(f*east(outer,y,room.z1),room.depth(),storeHeight,upperRoom,
            {{2.11f,1.29f,.857f,.83f,.77f,.74f,true},
             {room.depth()-2.15f,1.61f,.709f,.715f,0,0,true}});
        panel(f*north(outer-thick,y,loftStart),room.width()-.76f,storeHeight,upperRoom);
        panel(f*at(rear+thick,y,room.z1),room.width()-.76f,storeHeight,upperRoom,
            {{room.width()*.5f-.38f,two?4.16f:1.26f,.78f,.94f,.99f,.31f,true}});
        gable(f,room,storeHeight,false,upperRoom);
        // The street room is entered from a short paved rise, and has
        // its own separate back door towards the light of the yard.
        Footprint show{alley,wing,startShop,endShop,y};
        float h=shop?2.482f: first?2.61f:g.range(2.56f,3.18f);
        float shopDoor=doorZ-startShop;
        std::vector<Hole> holes={{shopDoor,0,shop?1.91f:1.18f,2.305f,
            shop?1.565f:(i%3?1.44f:0),shop?0:(i%3?1.37f:0),false,shop}};
        if(show.depth()>shopDoor+1.75f) {
            float axis=first?(shop?13.036f:13.856f):endShop-.96f;
            holes.push_back({axis-startShop,shop?1.39f:1.037f,shop?.547f:first?.96f:.699f,shop?.73f:1.156f,
                shop?1.37f:0,0,true,true});
        }
        panel(f*west(alley,y,startShop),show.depth(),h,front,holes);
        panel(f*east(wing,y,endShop),show.depth(),h,front,
            {{show.depth()-1.37f,0,1.16f,2.29f,1.43f,1.57f}});
        panel(f*north(wing-thick,y,startShop),show.width()-.76f,h,front);
        if(shop) panel(f*at(alley+thick,y,endShop),show.width()-.76f,h,front,
            {{2.54f,2.011f,.685f,.396f,1.43f,1.346f,true}});
        else panel(f*at(alley+thick,y,endShop),show.width()-.76f,h,front);
        bool across=(i==3&&side<0)||(i==1&&side<0)||(i==6&&side>0)||(i==7&&side<0);
        gable(f,show,h,across,front,first?.153f:.21f,shop?.51f:across?.229f:.31f);
        if(shop) {
            approach(f*west(alley,0,doorZ),2.033f,grade(doorZ),21.479f,alley,1);
            turner(f*at(2.31f,y,12.17f));
            rack(f*north(2.56f,y,endShop-.611f),2.67f,3);
            display();
        } else {
            stoop(f,y,doorZ,1.563f,alley);
            if(i%3==1) {
                turner(f*at(wing-1.302f,y,endShop-1.644f));
                rack(f*north((wing+alley)*.5f,y,endShop-.611f),show.width()-1.1f,3);
            } else {
                table(f*west(wing-.74f,y,endShop-1.31f),bench,1.29f,.64f,.52f);
                pot(Item::Jug,f,crockery,{wing-.735f,y+.64f,endShop-1.064f},g.range(0,PI));
                pot(Item::Bowl,f,crockery,{wing-.735f,y+.64f,endShop-1.55f},.52f);
            }
        }
        // The street frontage steps down into a garden wall. Its cap
        // holds herbs and serves as the socket bed for the line.
        float garden=first?.17f:apron;
        float gy=first?20.374f:y;
        float wallHeight=first?(shop?.552f:.724f):g.range(.77f,1.43f);
        float wallBase=bottom(f,{garden,alley+.41f,endShop,end,gy})-gy;
        parapet(f*west(garden,gy,endShop),end-endShop,wallHeight,lime,wallBase);
        float begin=first?wing:garden+thick;
        if(first) parapet(f*at(garden+thick,gy,end),wing-garden-thick,1.f,lime,wallBase);
        parapet(f*at(begin,y,end),rear-begin,g.range(1.28f,1.86f),lime,wallBase);
        if(!first && alley>garden+.005f) {
            courses(bank,f*west(garden+.38f,y,endShop),end-endShop,wallBase,0,alley+.026f);
            solid(yard,f,{garden+.11f,y-.16f,endShop},{alley+.14f,y,end-.04f},SOIL);
            courses(bank,f*north(alley+.31f,y,endShop),alley-garden+.31f,wallBase,wallHeight,thick);
            courses(bank,f*at(garden,y,end),alley-garden+.11f,wallBase,0,.226f);
        }
        if(first) {
            washPost(f,{garden-.072f,gy,16.35f},24.4f);
            // Tie the post back to the stone core, its heel captured
            // between two projecting corbels on the street face.
            block(hook,f,Tread,{garden-.041f,gy,16.35f},{.245f,.22f,.329f});
            if(shop) {
                w.anchors.push_back({"tree-court",point(f,{1.73f,gy,15.554f})});
                w.anchors.push_back({"planter",point(f,{garden+.19f,gy+wallHeight+.13f,14.49f})});
                plant(f*at(garden+.19f,gy+wallHeight+.13f,15.174f),.75f);
            } else {
                w.anchors.push_back({"planter",point(f,{garden+.19f,gy+wallHeight+.13f,15.18f})});
                plant(f*at(garden+.19f,gy+wallHeight+.13f,17.176f),1.19f);
            }
        } else {
            if(frontEdge>1.5f) {
                float h=grade(a+.88f)+.146f;
                block(paving,f,Tread,{.39f,h,a+.88f},{.72f,.44f,.817f});
                plant(f*at(.386f,h,a+.883f),1.556f);
                pot(Item::Jar,f,crockery,{1.112f,high+.12f,a+1.52f},1.34f,1.17f);
                block(paving,f,Tread,{1.11f,high+.12f,a+1.52f},{.776f,.73f,.661f});
            }
            if(g.chance(.52f))
                w.anchors.push_back({"planter",point(f,{garden+.19f,y+wallHeight+.13f,endShop+.64f})});
            if((i==1&&side==1)||(i==5&&side==-1)) oven(f*at(2.58f,y,end-1.89f)*rotY(1.378f),true);
            else if((i+side+1)%3==0) cook(f*at(2.186f,y,end-1.555f));
            else w.anchors.push_back({"tree-court",point(f,{2.31f,y,end-1.902f})});
        }
        if(i==1) {
            auto spot=f*at(alley*.5f,y-(y-grade(doorZ))*.5f,doorZ);
            w.anchors.push_back({"person",spot.p,side>0?-1.527f:1.615f});
        }
        if(i%2) {
            table(f*at(6.42f,y,end-.917f),bench,1.79f,.724f,.722f);
            pot(Item::Jug,f,crockery,{6.122f,y+.724f,end-.971f},-.65f);
            pot(Item::Bowl,f,crockery,{6.606f,y+.724f,end-1.08f},.61f);
            table(f*at(6.37f,y,end-1.6f),bench,.68f,.393f,.354f);
        } else {
            pot(Item::Hydria,f,crockery,{4.981f,y,end-.845f},.488f);
            cook(f*at(6.494f,y,end-1.376f));
        }
        if(i==2 && side==1) {
            oven(f*at(6.47f,y,end-4.f),false);
        }
        if(i==3 || (first&&side<0) || i==6)
            cistern(f*at(6.77f,y,head+3.99f));
        if(i==4&&side>0) {
            auto sales=f*at(6.72f,y,head+4.21f);
            table(sales,trestle,1.77f,.763f,.672f);
            pot(Item::DryJar,sales,drying,{-.59f,.763f,.087f},-.23f);
            pot(Item::DryJug,sales,drying,{-.132f,.763f,-.017f},.27f);
            pot(Item::DryJug,sales,drying,{.17f,.763f,.112f},.38f);
            pot(Item::DryBowl,sales,drying,{.579f,.763f,.029f},.16f);
            w.anchors.push_back({"potters-vendor",point(sales,{-.23f,0,-.694f}),0});
            w.anchors.push_back({"potters-buyer",point(sales,{.194f,0,.758f}),PI});
        }
    }
    struct View { V3 eye,aim; float angle; };
    void inspect(std::string subject,View a,View b,View c,View d) {
        auto name="potters-"+subject;
        w.view(name+"-face",a.eye,a.aim,a.angle);
        w.view(name+"-oblique",b.eye,b.aim,b.angle);
        w.view(name+"-join",c.eye,c.aim,c.angle);
        w.view(name+"-detail",d.eye,d.aim,d.angle);
    }
    void cameras() {
        inspect("rim",
            {{102.652f,22.877f,9.471f},{103.454f,22.471f,10.124f},21},
            {{103.002f,22.437f,10.016f},{103.343f,22.526f,10.222f},25},
            {{103.447f,22.77f,10.507f},{103.362f,22.55f,10.212f},28},
            {{103.211f,22.366f,10.438f},{103.317f,22.507f,10.231f},34});
        inspect("shoe",
            {{93.22f,18.295f,57.185f},{92.84f,18.080f,57.432f},34},
            {{93.835f,18.222f,57.14f},{93.612f,18.080f,57.438f},33},
            {{93.349f,17.955f,57.664f},{93.224f,17.808f,57.844f},29},
            {{93.62f,17.984f,58.434f},{93.214f,17.745f,58.131f},33});
        inspect("outflow",
            {{93.477f,18.535f,58.659f},{93.243f,17.468f,58.911f},49},
            {{93.797f,18.033f,59.969f},{93.22f,17.46f,59.368f},38},
            {{93.569f,17.882f,58.564f},{93.227f,17.499f,58.408f},31},
            {{93.022f,17.838f,59.989f},{93.224f,17.45f,59.564f},37});
        inspect("journal",
            {{106.336f,21.816f,12.82f},{106.312f,21.821f,12.184f},32},
            {{106.844f,21.826f,12.394f},{106.31f,21.858f,12.17f},29},
            {{106.035f,21.841f,12.421f},{106.246f,21.795f,12.219f},26},
            {{106.036f,21.811f,12.277f},{106.207f,21.921f,12.195f},30});
        inspect("load",
            {{110.935f,19.732f,44.163f},{110.469f,19.364f,42.108f},46},
            {{109.484f,20.112f,43.664f},{110.42f,19.483f,42.163f},43},
            {{110.617f,19.575f,43.232f},{110.457f,19.403f,42.369f},37},
            {{110.584f,19.432f,43.041f},{110.482f,19.307f,42.313f},28});
        inspect("draw",
            {{93.401f,19.112f,58.589f},{93.227f,17.864f,57.463f},43},
            {{94.379f,18.692f,57.902f},{93.221f,17.935f,57.426f},38},
            {{93.453f,18.313f,57.057f},{93.221f,17.836f,57.451f},39},
            {{93.169f,18.299f,57.156f},{93.189f,17.956f,57.43f},42});
        inspect("heel",
            {{105.631f,22.711f,9.835f},{105.698f,22.675f,10.43f},118},
            {{106.812f,22.249f,9.976f},{105.523f,22.442f,10.46f},68},
            {{105.156f,21.868f,10.194f},{104.988f,21.709f,10.435f},45},
            {{105.054f,21.793f,10.391f},{104.925f,21.72f,10.433f},38});
        inspect("footring",
            {{102.687f,22.402f,10.581f},{103.415f,22.334f,9.946f},37},
            {{103.253f,22.803f,10.565f},{103.429f,22.465f,10.037f},28},
            {{103.124f,22.227f,10.367f},{103.442f,22.156f,10.084f},22},
            {{103.158f,22.683f,10.446f},{103.342f,22.518f,10.209f},38});
        inspect("feet",
            {{103.803f,20.866f,20.641f},{101.996f,20.268f,24.882f},38},
            {{103.597f,20.257f,25.833f},{101.906f,19.783f,23.851f},34},
            {{103.897f,19.853f,22.643f},{101.936f,19.424f,23.83f},24},
            {{103.666f,19.899f,24.881f},{102.454f,19.422f,23.91f},33});
        inspect("lime",
            {{102.027f,22.563f,13.76f},{104.592f,22.608f,13.068f},49},
            {{103.721f,22.412f,14.471f},{104.641f,21.854f,13.567f},41},
            {{103.623f,21.139f,14.801f},{104.161f,20.611f,15.067f},36},
            {{103.694f,23.297f,12.447f},{104.539f,23.259f,12.756f},38});
        inspect("lane",
            {{100.452f,21.057f,15.822f},{102.052f,19.906f,16.611f},47},
            {{103.188f,20.418f,16.23f},{103.563f,19.956f,16.627f},42},
            {{103.071f,21.143f,14.451f},{104.184f,20.471f,15.66f},41},
            {{103.384f,20.953f,14.238f},{103.873f,20.313f,14.971f},38});
        inspect("yard",
            {{109.282f,20.823f,27.72f},{111.57f,19.743f,23.04f},49},
            {{111.582f,20.415f,24.157f},{110.41f,19.88f,23.021f},44},
            {{111.147f,21.937f,12.83f},{111.317f,21.67f,11.409f},37},
            {{111.886f,21.851f,11.848f},{111.428f,21.639f,11.139f},28});
        inspect("door",
            {{105.712f,22.799f,11.612f},{106.072f,22.774f,10.48f},66},
            {{106.017f,22.949f,11.061f},{106.261f,22.775f,10.54f},41},
            {{105.861f,21.891f,10.886f},{105.023f,21.71f,10.43f},37},
            {{106.211f,22.838f,10.849f},{106.313f,22.72f,10.506f},32});
        inspect("brush",
            {{106.742f,22.131f,11.596f},{106.701f,21.658f,12.067f},38},
            {{107.246f,22.221f,12.254f},{106.748f,21.696f,12.033f},35},
            {{107.016f,21.754f,11.864f},{106.756f,21.676f,12.05f},31},
            {{106.971f,21.978f,12.226f},{106.756f,21.691f,12.021f},29});
        inspect("soak",
            {{94.121f,18.813f,60.512f},{93.263f,17.525f,59.198f},41},
            {{92.499f,18.133f,59.784f},{93.23f,17.49f,59.35f},42},
            {{93.674f,17.78f,59.67f},{93.233f,17.446f,59.379f},36},
            {{93.371f,18.726f,58.008f},{93.188f,17.866f,57.358f},44});
        inspect("charge",
            {{92.14f,22.656f,17.274f},{93.506f,21.826f,16.692f},45},
            {{93.981f,22.651f,15.911f},{93.518f,21.821f,16.69f},45},
            {{104.222f,21.744f,12.074f},{104.517f,21.723f,12.539f},33},
            {{104.289f,21.88f,13.719f},{104.508f,21.79f,13.148f},35});
        inspect("wash",
            {{102.689f,23.913f,15.828f},{104.062f,24.394f,16.376f},38},
            {{100.881f,24.602f,17.088f},{99.904f,24.379f,16.347f},34},
            {{103.537f,24.228f,16.561f},{104.088f,24.383f,16.344f},31},
            {{103.653f,21.814f,16.55f},{104.079f,21.823f,16.372f},32});
        inspect("shop",
            {{100.5f,22.96f,11.52f},{104.57f,22.81f,11.55f},49},
            {{101.45f,23.27f,15.82f},{104.57f,22.54f,11.5f},45},
            {{102.94f,22.96f,11.28f},{104.77f,21.69f,11.406f},36},
            {{103.34f,23.71f,10.98f},{104.57f,23.694f,10.194f},26});
        inspect("board",
            {{101.54f,22.167f,9.536f},{103.66f,22.105f,9.42f},37},
            {{102.22f,22.939f,11.33f},{103.64f,22.107f,9.44f},34},
            {{102.82f,21.765f,9.291f},{103.553f,21.878f,10.074f},33},
            {{103.041f,22.867f,10.957f},{103.469f,22.545f,10.116f},24});
        inspect("jars",
            {{102.93f,22.02f,12.893f},{104.32f,21.659f,12.888f},46},
            {{103.53f,22.157f,11.39f},{104.29f,21.769f,12.847f},42},
            {{103.846f,21.36f,12.942f},{104.235f,21.282f,13.143f},31},
            {{103.832f,22.444f,12.61f},{104.36f,22.011f,12.568f},35});
        inspect("workshop",
            {{104.009f,22.843f,11.15f},{106.38f,22.559f,12.308f},54},
            {{107.444f,23.399f,10.888f},{106.399f,22.47f,12.414f},58},
            {{106.009f,22.74f,11.425f},{106.63f,22.556f,13.454f},54},
            {{105.93f,22.698f,12.86f},{105.324f,22.741f,13.381f},33});
        inspect("wheel",
            {{106.22f,22.402f,13.029f},{106.34f,21.969f,12.217f},51},
            {{105.34f,22.896f,12.699f},{106.33f,21.94f,12.009f},42},
            {{105.595f,21.775f,12.297f},{106.303f,21.832f,12.174f},36},
            {{106.722f,22.344f,12.663f},{106.366f,22.091f,12.119f},38});
        inspect("well",
            {{93.68f,18.91f,60.284f},{93.23f,17.73f,57.94f},39},
            {{95.27f,19.549f,58.78f},{93.28f,17.678f,58.088f},41},
            {{92.174f,17.871f,58.934f},{93.226f,17.603f,58.442f},34},
            {{92.75f,18.162f,58.589f},{93.232f,17.969f,57.885f},32});
        inspect("kiln",
            {{109.34f,20.749f,30.615f},{106.546f,20.425f,30.116f},45},
            {{108.191f,22.799f,31.44f},{106.689f,20.277f,30.161f},49},
            {{108.224f,20.124f,30.289f},{107.306f,19.977f,30.266f},39},
            {{106.769f,21.919f,29.834f},{106.596f,21.239f,30.156f},42});
        inspect("fire",
            {{96.31f,18.371f,62.86f},{97.808f,17.543f,62.959f},38},
            {{97.391f,18.796f,63.803f},{97.784f,17.513f,62.915f},39},
            {{96.902f,17.837f,62.221f},{97.552f,17.573f,62.896f},33},
            {{97.326f,18.359f,63.083f},{97.816f,17.601f,62.938f},29});
        inspect("stairs",
            {{108.714f,21.629f,27.766f},{114.085f,22.122f,27.01f},58},
            {{109.152f,23.818f,31.378f},{113.789f,21.337f,27.516f},40},
            {{112.78f,20.736f,23.091f},{113.502f,20.13f,24.579f},39},
            {{111.99f,22.326f,26.957f},{112.956f,22.364f,27.919f},35});
        inspect("loft",
            {{110.544f,22.952f,28.922f},{113.69f,22.914f,28.947f},53},
            {{111.41f,21.168f,26.863f},{113.465f,22.401f,29.87f},49},
            {{112.214f,21.716f,29.278f},{113.125f,22.354f,28.015f},34},
            {{112.05f,23.586f,28.674f},{112.95f,23.361f,27.852f},27});
        inspect("court",
            {{110.719f,23.496f,16.6f},{110.709f,23.895f,9.671f},54},
            {{108.982f,25.124f,14.138f},{111.121f,23.424f,10.981f},62},
            {{110.639f,22.79f,13.998f},{110.646f,22.526f,10.903f},39},
            {{110.476f,25.011f,12.913f},{109.276f,25.386f,11.724f},38});
        inspect("meal",
            {{110.405f,20.991f,28.752f},{110.312f,20.071f,30.897f},40},
            {{108.872f,21.415f,29.141f},{110.407f,20.161f,30.941f},36},
            {{110.536f,20.134f,29.508f},{110.288f,19.881f,30.66f},34},
            {{110.739f,21.153f,30.064f},{110.324f,20.544f,31.023f},37});
        inspect("sales",
            {{110.915f,17.738f,75.86f},{110.75f,16.948f,73.42f},41},
            {{108.925f,17.507f,74.811f},{110.82f,16.852f,73.303f},44},
            {{110.148f,16.662f,74.987f},{110.213f,16.683f,73.358f},36},
            {{111.498f,17.538f,73.882f},{110.937f,17.219f,73.412f},40});
        inspect("post",
            {{101.335f,22.812f,16.152f},{104.122f,22.316f,16.34f},82},
            {{102.539f,23.349f,19.339f},{104.036f,22.354f,16.324f},63},
            {{102.801f,21.254f,15.797f},{104.097f,20.818f,16.377f},39},
            {{103.597f,21.865f,16.98f},{104.113f,21.835f,16.376f},32});
        inspect("plant",
            {{102.905f,21.759f,15.391f},{104.384f,21.074f,15.163f},36},
            {{100.895f,22.436f,16.711f},{99.64f,21.448f,17.161f},43},
            {{103.246f,20.82f,19.527f},{104.473f,19.908f,19.451f},36},
            {{103.926f,20.551f,19.889f},{104.398f,20.316f,19.498f},35});
        inspect("stair",
            {{102.14f,21.889f,17.973f},{102.05f,21.36f,10.236f},36},
            {{100.362f,21.038f,14.405f},{102.464f,21.11f,11.897f},36},
            {{101.772f,21.552f,13.112f},{103.745f,21.311f,11.63f},35},
            {{101.813f,21.09f,13.772f},{102.034f,20.827f,12.892f},31});
        inspect("way",
            {{101.814f,21.18f,23.604f},{102.081f,19.702f,39.424f},39},
            {{103.744f,21.69f,16.808f},{101.423f,19.752f,25.961f},43},
            {{101.93f,20.613f,26.84f},{104.799f,19.734f,24.595f},33},
            {{100.811f,20.145f,27.529f},{100.51f,19.23f,26.406f},39});
        inspect("cross",
            {{101.704f,19.295f,43.607f},{102.475f,18.329f,51.387f},51},
            {{104.594f,24.454f,49.155f},{101.828f,17.585f,47.957f},59},
            {{102.096f,18.292f,48.861f},{104.99f,17.581f,48.438f},32},
            {{101.26f,17.94f,48.183f},{99.903f,17.59f,48.385f},28});
        inspect("ends",
            {{101.941f,20.957f,17.731f},{102.147f,23.377f,4},47},
            {{101.885f,5.29f,125.602f},{101.787f,10.147f,109.9f},53},
            {{102.085f,19.217f,48.108f},{85.479f,18.017f,47.935f},40},
            {{101.628f,19.161f,47.947f},{118.375f,18.369f,48.38f},40});
        inspect("beds",
            {{101.646f,24.59f,6.552f},{102,22.76f,4},42},
            {{101.752f,5.170f,126.094f},{102,4,124},39},
            {{88.858f,18.921f,47.961f},{86,17.84f,48},36},
            {{115.621f,18.744f,47.673f},{118,17.84f,48},36});
        inspect("shutter",
            {{102.856f,23.504f,14.104f},{99.769f,23.215f,13.881f},33},
            {{101.282f,23.712f,11.91f},{99.791f,23.142f,13.902f},37},
            {{100.846f,22.977f,13.334f},{99.79f,22.606f,13.812f},29},
            {{100.674f,23.774f,13.517f},{99.812f,23.719f,13.808f},29});
        inspect("roof",
            {{111.009f,31.746f,19.994f},{110.401f,25.019f,10.532f},47},
            {{104.653f,25.244f,16.847f},{106.296f,24.447f,12.281f},45},
            {{102.866f,23.436f,12.483f},{104.534f,24.113f,11.371f},34},
            {{103.343f,24.251f,12.513f},{104.167f,24.362f,12.238f},32});
        inspect("homes",
            {{102.297f,49.696f,19.198f},{102,21.196f,18.132f},57},
            {{102.327f,45.967f,50.129f},{102,18.321f,49.321f},66},
            {{102.211f,43.397f,81.345f},{102,15.439f,80.679f},61},
            {{102.154f,35.956f,111.55f},{102,8,110.098f},62});
        inspect("port",
            {{102.595f,16.658f,84.535f},{102.555f,7.869f,116.68f},42},
            {{83.243f,29.654f,121.032f},{103.356f,13.295f,91.745f},38},
            {{102.876f,11.334f,104.989f},{105.435f,10.584f,101.905f},45},
            {{100.369f,7.399f,117.681f},{98.76f,7.119f,116.191f},38});
    }
    void build() {
        road();
        cameras();
        for(int i=0;i<8;i++) for(int side:{1,-1}) plot(i,side);

        w.paths.push_back({"washing",{{99.902f,24.4f,16.35f},{104.098f,24.4f,16.35f}},0});
        w.anchors.push_back({"donkey",{101.55f,19.36f,24},.08f});
        w.occupy(86,4,118,124);
        if(std::getenv("POLIS_POTTERS_BED")) for(auto& [tag,p,yaw,motion]:w.anchors) {
            if(p.x>=86&&p.x<=118&&p.z>=4&&p.z<=124)
                std::fprintf(stderr,"potters %s %.4f %.4f %.4f yaw %.3f\n",tag.c_str(),p.x,p.y,p.z,yaw);
        }
        for(int frame:{431,432,503,504,540,575})
            s.addCamera("potters-film-"+std::to_string(frame),sampleFilm(frame));
        Camera wide=sampleFilm(431);
        wide.vfov=17.8f;
        wide.target.y=1.944f;
        s.addCamera("potters-film-431-wide",wide);
    }
};
void build(World& w) {
    if(std::getenv("POLIS_POTTERS_BED")) survey();
    District d(w);
    d.build();
}
const WorldModule module{"potters",71,build};
} // namespace
} // namespace polis
