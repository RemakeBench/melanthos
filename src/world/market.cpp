#include "world.hpp"
#include "cameras.hpp"
#include "geom.hpp"
#include "props.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace polis {
namespace {
using geo::Rng;
using geo::Knot;
using props::Item;
using Name = std::string_view;
using std::vector;

constexpr V3 X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr uint32_t Seed=0x9a601d0;
constexpr Tint linen=0xffefdb, woad=0x42629b, madder=0x63070b;
constexpr float exchanges[]{-.33f,.28f,-.37f,.14f,.32f,-.35f,.12f,-.28f,.33f,-.16f};
constexpr Name polework="market.poles", lash="market.lashing", bench="market.trestles";
constexpr Name canopy="market.madder", stripe="market.stripe", shade="market.shades";
constexpr Name cloth="market.linen", curtain="market.curtain", weighing="market.balance";
constexpr Name cart="market.cart", wheel="market.wheels", traces="market.shafts";
constexpr Name load="market.cargo", scales="market.weights";

Affine at(float x,float y,float z){return translate({x,y,z});}
Tint tone(Tint c,float k){return tint(untint(c)*k);}
float sq(float x){return x*x;}
Affine frame(V3 p,V3 axis,V3 up=Y) {
    V3 v=normalize(axis);
    if(fabsf(dot(v,up))>.975f) up=Z;
    V3 u=normalize(cross(v,up));
    return {u,v,cross(u,v),p};
}

// Crown facets of a stripped coppice pole. Unequal taper, scars where
// branches have been cut and splits along the grain at the axe ends.
Mesh sapling(int variant) {
    Mesh m;
    constexpr int n=22, ny=26;
    Rng g(Seed+variant);
    float bark[n], ends[2][n];
    for(int i=0;i<n;i++){
        bark[i]=g.range(-.04f,.035f);
        ends[0][i]=g.range(.002f,.010f);
        ends[1][i]=g.range(.002f,.010f);
    }
    auto skin=[&](int i,int j) {
        i%=n;
        float t=j==0?0:j==1?.005f:j==ny-1?.995f:j==ny?1.f:float(j-1)/(ny-2);
        float a=TAU*i/n+.051f*sinf(10*t+variant)+.045f*cosf(3*t-7*variant);
        float scar=(.065f+.063f*cosf(2*i+variant))*expf(-sq((t-.42f-.07f*variant)*11));
        float r=.06f*(1.11f-.145f*t+bark[i]+scar+.034f*cosf(18*t+i*.41f));
        if(j==0||j==ny)r*=.85f;
        V3 v={r*cosf(a)+.006f*sinf(7*t+variant),3*t,r*sinf(a)+.004f*cosf(15*t-variant)};
        if(j<2)v.y+=ends[0][i];
        if(j>ny-2)v.y-=ends[1][i];
        return v;
    };
    for(int i=0;i<n;i++){
        float base=g.range(.68f,1.1f);
        for(int j=0;j<ny;j++){
            float rub=j==0||j==ny-1?.65f:j<4?.48f+.10f*j:1;
            m.quad(skin(i,j),skin(i,j+1),skin(i+1,j+1),skin(i+1,j),
                   WOOD,tone(0xc8c3bf,base*rub*g.range(.88f,1.12f)));
            if(j>0&&j<ny-2&&g.chance(.096f)){
                auto mark=[&](int k,float s){
                    V3 p=mix(skin(i,k),skin(i+1,k),s);
                    return p+V3{.0005f*cosf(TAU*i/n),0,.0005f*sinf(TAU*i/n)};
                };
                m.tri(mark(j,.34f),mark(j+1,.32f),mark(j+1,.54f),DARK_WOOD,0xa8a199);
                m.tri(mark(j+1,.32f),mark(j+2,.41f),mark(j+1,.54f),DARK_WOOD,0x9f8c79);
            }
        }
        m.tri({0,.005f,0},skin(i,0),skin(i+1,0),WOOD,0xbea697);
        m.tri({0,2.994f,0},skin(i+1,ny),skin(i,ny),WOOD,0xe1c6ab);
    }
    float h=1.26f+.21f*variant;
    V3 d=rotY(variant*2.38f).z;
    geo::post(m,Y*h+d*.042f,Y*(h+.015f)+d*.087f,.024f,.016f,WOOD,11,.0033f,0x9e867a);
    return m;
}

// Planed boards with rounded arrises, missing fibres along the end
// grain, longitudinal checks and worn margins. Length in local Y.
Mesh timber(int variant){
    Mesh m;
    Rng g(Seed+89+variant);
    constexpr int n=8;
    V3 profile[n]{{.042f,0,.05f},{-.042f,0,.05f},{-.05f,0,.042f},{-.05f,0,-.042f},
                  {-.042f,0,-.05f},{.042f,0,-.05f},{.05f,0,-.042f},{.05f,0,.042f}};
    float cut[2][n];
    for(auto& end:cut)for(float& c:end)c=g.range(.003f,.009f);
    int chipped=g.index(8);
    auto skin=[&](int i,int j){
        i%=n;
        int e=j>4;
        float k=cut[e][i]+.022f*(i==chipped&&e);
        float s=j==0||j==8?.83f:j==1||j==7?.987f:1;
        float y=j<2?(j?1.12f*k:k*.29f):j>6?1-(j==7?1.12f*k:k*.29f):float(j-1)/6;
        V3 v=profile[i]*(s+.012f*sinf(13*y+i*.2f+variant));
        v.y=y;return v;
    };
    for(int i=0;i<n;i++){
        for(int j=0;j<8;j++){
            Tint t=(j==0||j==7||i%2)?0xfbdcd2:0xc5bbb4;
            m.quad(skin(i,j),skin(i,j+1),skin(i+1,j+1),skin(i+1,j),WOOD,t);
        }
        m.tri({0,.001f,0},skin(i,0),skin(i+1,0),WOOD,0xa39b93);
        m.tri({0,.999f,0},skin(i+1,8),skin(i,8),WOOD,0x9d8778);
    }
    for(int i=0;i<n;i+=2)for(int side:{0,8}){
        float x=g.range(.13f,.77f);
        V3 a=mix(skin(i,side),skin(i+1,side),x);
        V3 b=mix(skin(i,side),skin(i+1,side),x+.029f);
        int j=side?7:1;
        V3 p=mix(skin(i,j),skin(i+1,j),x),q=mix(skin(i,j),skin(i+1,j),x+.019f);
        V3 delta=normalize(profile[i]+profile[i+1])*.00017f;
        int end=side?6:2;
        V3 tip=mix(skin(i,end),skin(i+1,end),x+g.range(-.028f,.027f));
        if(!side){std::swap(a,b);std::swap(p,q);}
        m.quad(a+delta,b+delta,q+delta,p+delta,DARK_WOOD,0x8d7365);
        m.tri(p+delta,q+delta,tip+delta,DARK_WOOD,0x725a4b);
    }
    return m;
}

// Twist three smaller cords into each loaded turn. Keep the strands
// normal to their common centre line around the two crossed timbers.
void laid(Mesh& m,const vector<V3>& path,float r,Tint t=0xe1cbb1){
    vector<Knot> line[3];
    V3 side;
    float phase=0;
    for(size_t i=0;i<path.size();i++){
        V3 a=path[i],v=normalize(path[std::min(i+1,path.size()-1)]-path[i-(i>0)]);
        if(i==0)side=frame({},v).x;
        else{phase+=length(a-path[i-1])*1.03f/r;side=normalize(side-v*dot(v,side));}
        for(int k=0;k<3;k++){
            float angle=phase+k*TAU/3;
            V3 offset=side*cosf(angle)+cross(v,side)*sinf(angle);
            line[k].push_back({a+offset*.48f*r,.52f*r});
        }
    }
    for(int k=0;k<3;k++)geo::tube(m,line[k],ROPE,5,tone(t,1-.082f*k));
}

void serve(Mesh& m,V3 p,V3 axis,float radius,float r,int turns,Tint c=0xd8c4a7){
    Affine f=frame(p,axis);
    vector<V3> knots;
    for(int i=0;i<=turns*40;i++){
        float u=i/40.f,a=u*TAU;
        knots.push_back(point(f,{radius*cosf(a),2.03f*r*(u-.5f*turns),radius*sinf(a)}));
    }
    laid(m,knots,r,c);
}

Mesh squareLash(){
    // X rail centre (0,0,.097), vertical pole through the origin.
    Mesh m;
    serve(m,{0,-.079f,0},Y,.067f,.0093f,3);
    serve(m,{0,.079f,0},Y,.064f,.0093f,2);
    for(float s:{-1.f,1.f}) {
        serve(m,{s*.084f,0,.097f},X,.056f,.0101f,2);
        vector<V3> knots;
        for(int i=0;i<=32;i++){
            float a=TAU*i/32;
            knots.push_back({.071f*cosf(a),s*.073f*cosf(a),.041f+.12f*sinf(a)});
        }
        laid(m,knots,.0114f);
    }
    for(int k=0;k<3;k++){
        float a=.11f+.013f*k;
        geo::tube(m,{{{.084f,-.025f,.139f},.006f},{{.094f,-.084f,.142f},.0054f},
                  {{a,-.132f,.139f},.004f},{{a-.008f,-.165f+.014f*k,.133f},.0028f}},ROPE,7);
    }
    return m;
}

struct Market {
    World& w;
    Scene& s;
    props::Kit kit;
    Rng g;
    MeshId sticks[4],boards[4],bind,crossTie,edgeTie,footing,runner,scaleKit,bread;
    MeshId roofSkin[6]{NONE,NONE,NONE,NONE,NONE,NONE};
    MeshId valance[6],edge[6];
    explicit Market(World& a):w(a),s(a.s),kit(a.s),g(Seed){}
    void stock();
    uint32_t place(Name name,MeshId m,Affine f,Tint t=WHITE){
        return s.place(m,f,INHERIT,t,{},name);
    }
    void add(Name name,Mesh m,Affine f){place(name,s.addMesh(name,std::move(m)),f);}
    void pole(Affine f,V3 a,V3 b,float r,Name tag=polework,Tint c=WHITE){
        Affine axis=frame(a,b-a);
        place(tag,sticks[g.index(4)],f*axis*scale({r/.06f,length(b-a)/3,r/.06f}),c);
    }
    void board(Name tag,Affine f,V3 a,V3 b,float width,float height,Tint c=WHITE,V3 up=Y){
        place(tag,boards[g.index(4)],f*frame(a,b-a,up)*scale({10*width,length(b-a),10*height}),c);
    }
    void item(Affine f,Item what,V3 p,float size=1,float yaw=0,int batch=-1);
    void linenRunner(Affine f,Tint c,float phase);
    void tent(Affine f,int station);
    void counter(Affine f,float half,float height,float depth=.72f);
    void offer(Affine f,int station);
    void gate(Affine f,int station);
    void carriage(Affine f);
    void views(Affine left,Affine right,Affine stall,Affine wagon);
};

void peg(Mesh& m,V3 p,V3 axis,float span,float r=.012f,Mat material=WOOD,Tint color=0x66584f){
    V3 a=axis*(span*.5f);
    geo::post(m,p-a,p+a,r*.87f,r,material,10,.002f,color);
    geo::post(m,p+a-axis*.003f,p+a+axis*.001f,r*1.06f,r*.84f,material,10,.001f,tone(color,1.31f));
}


// Shape a closed sheet first. Dye the two sides and their shared
// cut edge together so the twinned stripes follow every bend.
template<class Surface,class Dye>
void textile(Mesh& m,int nx,int ny,Surface position,Dye dye,float gauge=.0024f,Mat material=SAIL){
    vector<V3> grid;
    for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++)grid.push_back(position(float(i)/nx,float(j)/ny));
    size_t q=m.tris.size();
    geo::sheet(m,nx+1,ny+1,grid,gauge,material);
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
        int count=4+2*((i==0)+(i==nx-1)+(j==0)+(j==ny-1));
        auto t=dye((i+.5f)/nx,(j+.5f)/ny);
        for(int k=0;k<count;k++)m.tris[q++].tint=t;
    }
}

void fray(Mesh& m,Rng& g,V3 p,V3 dir,float l,float r,Tint c,int plies=3){
    V3 match=normalize(cross(dir,X));
    V3 run=normalize(cross(dir,match));
    for(int n=0;n<plies;n++){
        vector<Knot> cord;
        float a=g.range(0,TAU),len=l*g.range(.48f,1.17f),drift=g.range(-.21f,.21f);
        for(int k=0;k<=7;k++){
            float u=k/7.f;
            V3 v=dir*(u*len)+run*(drift*u*u*len+cosf(a+9*u)*r*(1+u))
                 +match*(sinf(7*u+a)*r+len*.041f*sinf(a+4*u)*u);
            cord.push_back({p+v,r*(1-.79f*u)});
        }
        geo::tube(m,cord,FABRIC,4,tone(c,g.range(.72f,1.18f)));
    }
}

// The upright, roof and movable selvage use the same sloping line.
// s = 0 and 1 are the entrance stations, the rest serve the stoas.
struct Loom {
    int s;
    float half,zback,zfront,h,rise,pitch,drop;
    Tint cloth,edging;
    float top(float x,float v) const {return h+x*rise+pitch*(1-v);}
    V3 rail(float x,float v) const {return {x,top(x,v),mix(zback,zfront,v)};}
    Affine hinge() const {
        V3 u=normalize({1,rise,0});
        return {u,cross(Z,u),Z,rail(0,1)+Y*.057f+Z*.084f};
    }
    Tint paint(float u,float v) const {
        float d=fabsf(u*(s==1?7:5)-roundf(u*(s==1?7:5)));
        bool band=s!=0&&(d<.102f||(d>.156f&&d<.202f));
        if(s==4)band=v<.077f||v>.878f||(v>.80f&&v<.83f);
        if(s==5)band=false;
        return tone(band?edging:cloth,.954f+.078f*sinf(12*u+16*v)+.044f*sinf(163*u));
    }
    float slackEdge(float u) const {
        return sq(sinf(PI*6*u))*(.034f+.023f*sinf(18*u+33*s)+.008f*cosf(41*u));
    }
    V3 fold(float u,float v) const {
        float x=(2*u-1)*half;
        float bow=4*v*(1-v);
        float tension=.25f+.055f*sinf(4*s+u*12)+.021f*sinf(17*u+s);
        float wave=.039f*sinf(54*u+s+3*v)+.013f*sinf(141*u-5*v+2*s)+.006f*cosf(46*v+60*u);
        float deep=.067f*(1-expf(-25*std::min(u,1-u)));
        float puckers=.042f*cosf(66*u+14*v)*cosf(32*u-5*v)*expf(-4*bow);
        float slack=(.12f+deep+.88f*sinf(PI*u))*saturate(11*std::min(u,1-u));
        float billow=bow*slack*(wave-tension)-.045f*sinf(PI*v)*sinf(TAU*u-3*v);
        float neck=sq(saturate((v-.947f)/.053f));
        return rail(x,v)+V3{.046f*bow*cosf(PI*u),.064f+billow+puckers*bow*3-neck*slackEdge(u),.083f*(2*v-1)};
    }
    V3 skirt(float u,float v) const {
        // Gravity draws up the two corners. Deeper scallops between
        // the three gatherings leave a row of unequal draped curves.
        float x=(2*u-1)*half*sqrtf(1+rise*rise);
        float gather=expf(-sq((u-.547f)*19))+.8f*expf(-sq((u-.135f)*28))+.63f*expf(-sq((u-.9f)*22));
        float curve=.073f*sinf(PI*u)+.065f*sinf(TAU*u*2.87f+s)+.017f*sinf(52*u+3*s);
        float height=drop+curve-gather*.094f+.009f*cosf(116*u)+(s==0?.094f*sinf(9*u+.26f):0.f);
        float tuck=.031f*sinf(44*u+s+2.4f*v)+.014f*sinf(78*u-3*v+s)+.004f*sinf(179*u+5*v);
        float bend=.047f*sinf(PI*v)+.045f*v*v*sinf(11*u+s)-.016f*v;
        float wear=s==0?(.126f*expf(-sq((u-.71f)*76))+.054f*expf(-sq((u-.884f)*126))
            +.058f*expf(-sq((u-.621f)*85))+.013f*sinf(364*u)+.011f*cosf(519*u)):0;
        return {x+v*.018f*sinf(24*u+s),-height*v-slackEdge(u)*(1-v)+wear*v*v,
                bend+v*tuck*(1+gather)};
    }
    Mesh topCloth() const;
    Mesh hanging() const;
    Mesh endFold() const;
};

constexpr Loom looms[]{
    {0,2.22f,-1.025f,.959f,3.416f,.466f,.008f,.405f,madder,0x541114},
    {1,1.706f,-.981f,.907f,3.20f,0,.115f,.371f,linen,woad},
    {2,2.29f,-1.26f,1.33f,2.76f,.027f,.29f,.234f,0xf2d9af,0x893924},
    {3,2.19f,-1.31f,1.42f,2.98f,-.054f,.16f,.28f,0xd2b88b,0x385750},
    {4,2.23f,-1.23f,1.37f,2.86f,-.022f,.22f,.243f,0xb45429,0xd3a875},
    {5,2.12f,-1.27f,1.29f,2.675f,.033f,.24f,.267f,0xf8e3c9,0xac926a}
};

Mesh Loom::topCloth() const{
    Mesh m;
    Rng g(Seed+322+s);
    int nx=s<2?196:112,ny=s<2?46:30;
    textile(m,nx,ny,[&](float u,float v){return fold(u,v);},
        [&](float u,float v){return tone(paint(u,v),g.range(.92f,1.04f));});
    // Folded seams joining the loom-width panels.
    for(int i=1;i<5;i++){
        float u=i*.2f;
        vector<Knot> cord;
        for(int j=0;j<=ny;j++)cord.push_back({fold(u,j/float(ny))+Y*.0025f,.0052f});
        geo::tube(m,cord,SAIL,6,tone(paint(u,.5f),.72f));
        for(int j=0;j<ny;j+=2){
            float v=(j+.32f)/ny;
            V3 p=mix(cord[j].p,cord[j+1].p,.32f);
            geo::tube(m,{{p-X*.005f,.001f},{p+Y*.006f,.0012f},
                {p+X*.005f+Z*.005f,.001f}},FABRIC,4,paint(u,v));
        }
    }
    for(int side:{0,1}){
        vector<Knot> cord;
        for(int i=0;i<=nx;i++)cord.push_back({fold(i/float(nx),side),side?.014f:.0065f});
        geo::tube(m,cord,FABRIC,7,tone(cloth,.68f));
    }
    return m;
}

Mesh Loom::hanging() const{
    Mesh m;
    Rng g(Seed+482+s);
    if(!s){
        // A coarse sun screen. Flattened bundles alternate above
        // and below one another. The open cells go all the way through.
        constexpr int nx=470,ny=34;
        auto yarn=[&](bool warp,int index,int count){
            vector<Knot> line;
            for(int k=0;k<=count;k++){
                int i=warp?index:k,j=warp?k:index;
                float u=i/float(nx),v=j/float(ny);
                float high=(((i+j)%2)^warp)?1.f:-1.f;
                V3 p=skirt(u,v);
                p+=V3{.00055f*sinf(34*i+29*v),.0006f*cosf(73*j+24*u),.00229f*high};
                line.push_back({p,g.range(.00191f,.00286f)*(warp?1.04f:1.f)});
            }
            Tint c=tone(cloth,g.range(.57f,1.21f));
            geo::tube(m,line,SAIL,6,c);
        };
        for(int i=0;i<=nx;i++)yarn(true,i,ny);
        for(int j=0;j<=ny;j++)yarn(false,j,nx);
        for(int i=0;i<=nx;i++){
            float u=i/float(nx);
            bool tear=fabsf(sinf(71*u+9*cosf(u*13)))<.32f;
            float l=tear?g.range(.065f,.213f):g.range(.007f,.032f);
            if(tear||g.chance(.48f))
                fray(m,g,skirt(u,1),normalize({.19f,-1.f,-.15f}),l,.00213f,cloth,tear?4:1);
        }
    }else{
        int nx=s==1?196:112;
        textile(m,nx,14,[&](float u,float v){return skirt(u,v);},
            [&](float u,float v){return tone(paint(u,1),v>.895f?.795f:1.f);});
        vector<Knot> hem;
        for(int i=0;i<=nx;i++){
            float u=i/float(nx);
            hem.push_back({skirt(u,1),.0028f});
            if(g.chance(.84f))fray(m,g,hem.back().p,normalize({.1f,-1,.05f}),
                   g.range(.011f,.065f),.00147f,paint(u,1),2);
        }
        geo::tube(m,hem,FABRIC,6,tone(cloth,.84f));
    }
    return m;
}

Mesh Loom::endFold() const{
    Mesh m;
    Rng g(Seed+493+s);
    for(float j:{-1.f,1.f}){
        auto corner=[&](float u,float v){
            auto p=fold((j+1)*.5f,u);
            float pull=4*u*(1-u);
            p.y-=v*(drop*(1.02f-.24f*pull)+.037f*cosf(13*u)+.021f*sinf(27*u));
            p.x+=j*(.032f*sinf(PI*v)+v*(.021f*sinf(32*u+s+v)+.007f*cosf(49*u)));
            return p;
        };
        textile(m,48,11,corner,[&](float u,float v){return paint((j+1)*.5f+.079f*u,v);});
        for(int k=0;k<=48;k++)if(g.chance(.87f))
            fray(m,g,corner(k/48.f,1),-Y,g.range(.015f,.056f),.00147f,cloth,2);
    }
    return m;
}

void wind(Scene& s,uint32_t placement,float phase,float hz,float amp,V3 axis=X){
    std::array<Affine,32> cycle;
    for(int j=0;j<32;j++){
        float a=TAU*j/32;
        float swing=.72f*sinf(a)+.29f*sinf(2*a-1)+.14f*sinf(4*a+2);
        cycle[j]=rotate(axis,amp*swing);
    }
    s.animate(placement,cycle,hz,phase);
}


void Market::tent(Affine f,int station){
    const int version[]{0,1,2,3,5,4,3,4,5,2,3,5};
    int id=version[station];
    const Loom& loom=looms[id];
    if(station==1)f=f*at(.548f,0,0);
    Name name=station==0?canopy:station==1?stripe:shade;
    Tint dye=station<2?WHITE:tone(WHITE,g.range(.76f,1));
    float half=loom.half;
    auto rail=[&](float x,float v){return loom.rail(x,v);};
    Mesh nails;
    for(int side:{0,1}){
        pole(f,rail(-half-.093f,side),rail(half+.092f,side),.050f);
        // Steps down into a shallow packed socket at the base.
        for(float sign:{-1.f,1.f}){
            float x=(half-.22f)*sign;
            bool inlet=side&&station==0&&sign>0;
            if(inlet)x=1.157f;
            if(station==1&&sign<0)x=-.566f;
            V3 p=rail(x,side)-Z*.097f;
            if(inlet){p.z=.393f;p.y-=.441f;}
            bool forward=station==1&&sign<0&&side;
            if(forward)p.z+=.194f;
            V3 foot=p-Y*p.y;
            pole(f,foot-Y*.106f,p+Y*(forward?.108f:.045f),.061f);
            place(polework,footing,f*translate(foot)*rotY(g.range(-1,2)),tone(WHITE,g.range(.72f,1)));
            if(!inlet)place(lash,bind,f*translate(p)*rotZ(atanf(loom.rise))*rotY(forward?PI:0));
            // Keep the long corner of each entrance stall in the air
            // on a triangulated outrigger so no post cuts across the view.
            float dir=((side&&station==0)||(station==1&&sign<0))?sign:-sign;
            float reach=inlet?.916f:station==1&&sign<0?.982f:.56f;
            if(!(side&&station<2&&sign*x>1.f)){
                V3 lower=p-Y*(inlet?.456f:forward?1.605f:.48f*reach+.154f)+Z*(forward?-.071f:.082f);
                V3 upper=rail(x+dir*reach,side)-Y*.028f;
                pole(f,lower,upper,.034f);
                place(lash,crossTie,f*translate(lower-Z*(forward?-.071f:.082f))*scale({1,1,1.34f}));
                place(lash,edgeTie,f*translate(upper+Y*.006f)*rotZ(-.5f*PI)*scale({1.34f,1,1}));
                peg(nails,upper,Z,.127f);
                if(inlet){
                    pole(f,p-Y*.56f,rail(x,1)-Y*.407f,.038f);
                    place(lash,crossTie,f*translate(p-Y*.535f));
                    place(lash,bind,f*translate(rail(x,1)-Z*.093f)*rotZ(atanf(loom.rise)));
                }
            }
        }
        for(int j=0;j<=6;j++){
            float x=half*(2*j/6.f-1);
            V3 p=rail(x,side);
            place(lash,edgeTie,f*translate(p)*rotZ(-PI*.5f+atanf(loom.rise)));
            geo::tube(nails,{{p-Z*.053f,.0065f},{p+Y*.053f-Z*.048f,.007f},
                      {p+Y*.074f,.007f},{p+Y*.066f+Z*.084f,.006f},
                      {p-Y*.031f+Z*.051f,.006f},{p-Y*.05f,.0059f}},ROPE,7,0xc5ab8a);
        }
    }
    for(float u:{-1.f,1.f}){
        float x=u*(half-.112f);
        pole(f,rail(x,0)-Y*.081f-Z*.063f,rail(x,1)-Y*.081f+Z*.061f,.038f);
        for(int j:{0,1}){
            V3 p=rail(x,j)-Y*.035f;
            place(lash,edgeTie,f*translate(p)*rotX(PI*.5f)*scale({1,.94f,1.57f}));
            peg(nails,p,Y,.176f);
        }
    }
    add(lash,std::move(nails),f);
    if(roofSkin[id]==NONE){
        roofSkin[id]=s.addMesh(name,loom.topCloth());
        valance[id]=s.addMesh(name,loom.hanging());
        edge[id]=s.addMesh(name,loom.endFold());
    }
    place(name,roofSkin[id],f,dye);
    place(name,edge[id],f,dye);
    float direction=dot(f.z,{-.47f,0,-.88f});
    auto loose=place(name,valance[id],f*loom.hinge()*rotX(-.102f*direction),dye);
    wind(s,loose,station*1.79f+.63f,.44f+.037f*(station%4),station==0?.181f:station==1?.231f:.203f);
    if(station==0){
        // A sloping screen gathered to the centre upright with a
        // breast-high cord. The free return trails into the stall.
        V3 base=rail(1.157f,1)-Z*.097f;
        place(lash,crossTie,f*at(1.157f,1.642f,.393f));
        V3 a=base-Y*.46f+Z*.09f,b=rail(1.157f,0)-Y*.46f;
        pole(f,a,b,.042f);
        for(auto p:{a,b}){
            pole(f,p-Y*.066f,p+Y*.439f,.032f);
            place(lash,crossTie,f*translate(p)*rotX(.5f*PI));
            place(lash,edgeTie,f*translate(p+Y*.449f)*rotZ(-PI*.5f));
        }
        place(lash,bind,f*at(1.157f,a.y,.393f)*rotY(-PI*.5f));
        Mesh panel;
        auto fall=[&](float u,float v){
            V3 p=mix(a,b,.341f+.659f*u);
            float crease=.035f*sinf(48*u+2*v)+.015f*sinf(86*u-2*v);
            float curving=1-.914f*sinf(PI*.542f*v);
            p.x+=-.017f+(.018f+crease)*(.7f+.29f*v)-.055f*v;
            p.z=mix(p.z,.26f,1-curving)+.018f*sinf(22*u-3*v)*v;
            p.y-=v*(1.946f-.102f*u+.041f*cosf(13*u));
            return p;
        };
        textile(panel,88,36,fall,[&](float u,float v){return tone(madder,.82f+.12f*sinf(36*u+v));});
        for(int j=1;j<=88;j++){
            auto p=fall(j/88.f,1);
            fray(panel,g,p,-Y,g.range(.013f,.077f),.0017f,madder,2);
        }
        for(int j=0;j<=6;j++)place(lash,edgeTie,f*translate(mix(a,b,.343f+j*.105f))*rotX(PI*.5f));
        add(curtain,std::move(panel),f);
        panel={};
        for(float h:{1.633f,1.658f}){
            vector<V3> points;
            for(int i=0;i<=64;i++){
                float t=i*TAU/64;
                points.push_back({1.136f+.104f*cosf(t),h+.014f*sinf(2*t),.286f+.177f*sinf(t)});
            }
            laid(panel,points,.009f);
        }
        add(lash,std::move(panel),f);
    }
}

void Market::counter(Affine f,float half,float height,float depth){
    float edge=half-.188f,level=height-.057f,leg=depth*.323f;
    Mesh pins;
    for(float sign:{-1.f,1.f}){
        float x=sign*edge;
        board(bench,f,{x,level-.042f,-depth*.5f},{x,level-.042f,depth*.5f},.081f,.093f);
        for(float side:{-1.f,1.f}){
            V3 foot{x,-.012f,side*(leg+.025f)};
            V3 socket{x,level-.062f,side*(leg-.032f)};
            board(bench,f,foot,socket,.089f,.085f,0xc9b8ac);
            peg(pins,socket-Y*.008f,sign*X,.111f);
            V3 top{x,level-.104f,side*(leg-.029f)};
            board(bench,f,top+X*(.072f*sign),top-X*(.264f*sign),.055f,.038f,0x8c7264);
            V3 brace{x,level-.314f,foot.z*.81f};
            board(bench,f,brace,top-X*(.227f*sign),.043f,.052f,0xbaa38c);
            peg(pins,brace,side*Z,.104f,.009f);
            peg(pins,top-X*(.207f*sign),side*Z,.066f,.008f);
        }
        float rise=height*.27f;
        V3 through{x,rise,0};
        board(bench,f,through-Z*(leg+.054f),through+Z*(leg+.054f),.058f,.069f,0xb9aa9d);
        board(bench,f,through+X*(sign*.037f)-Y*.04f,through+X*(sign*.055f)+Y*.068f,.029f,.022f);
        for(float side:{-1.f,1.f})peg(pins,through+side*(leg-.003f)*Z,sign*X,.101f,.0097f);
    }
    board(bench,f,{-edge-.089f,height*.27f,0},{edge+.089f,height*.27f,0},.044f,.047f);
    board(bench,f,{-edge,level-.055f,0},{edge,level-.055f,0},.053f,.089f,0x8f7864);
    int n=std::max(3,int(depth/.17f));
    for(int i=0;i<n;i++){
        float z=depth*((i+.5f)/n-.5f);
        V3 p{0,level+.028f,z};
        float start=-half+.011f*g.unit(),end=half-.012f*g.unit();
        board(bench,f,p+start*X,p+end*X,depth/n-.003f,.059f,tone(WHITE,g.range(.68f,1)));
        for(float x:{edge,-edge})peg(pins,{x,level-.014f,z},Y,.146f,.009f);
    }
    add(bench,std::move(pins),f);
}

Mesh runnerMesh(){
    Mesh m;
    Rng g(Seed+524);
    auto drape=[&](float u,float v){
        float x=(u-.5f)*.813f;
        float t=saturate((v-.58f)/.42f);
        float wrinkle=.02f*sinf(34*u+t*2)+.009f*cosf(72*u-t)+.005f*sinf(96*u);
        float l=(.426f+.038f*sinf(u*7)+.012f*sinf(46*u))*t;
        float angle=saturate((v-.48f)*10)*PI*.5f;
        return V3{x+.026f*t*cosf(6*u),.009f+.005f*cosf(23*u)*cosf(12*v)
                    -.046f*(1-cosf(angle))-l,
                    std::min((v-.48f)*1.32f,0.f)-.02f+.046f*sinf(angle)+
                    .041f*t*t+wrinkle*sinf(angle)*(.5f+1.3f*t)};
    };
    textile(m,96,48,drape,[](float u,float v){
        float d=fabsf(u-.5f);
        Tint t=(d>.415f&&d<.453f)||(d>.381f&&d<.397f)||(d>.35f&&d<.361f)?0xb11418:linen;
        return tone(t,(.88f+.088f*sinf(u*14))*(v>.927f?.86f:1));
    },.003f,FABRIC);
    for(int j:{0,1}){
        vector<Knot> hem;
        for(int k=0;k<=48;k++)hem.push_back({drape(j,k/48.f),.0037f});
        geo::tube(m,hem,FABRIC,6,0xddb690);
    }
    for(int i=0;i<=96;i++)fray(m,g,drape(i/96.f,1),-Y,g.range(.017f,.06f),.00172f,linen,3);
    return m;
}

void Market::linenRunner(Affine f,Tint c,float phase){
    place(cloth,runner,f,tone(c,.94f+.06f*cosf(phase)));
}


void ring(Mesh& m,V3 p,V3 axis,float radius,float tube,Mat mat=BRONZE,Tint c=WHITE){
    auto a=frame(p,axis);
    vector<Knot> path;
    for(int j=0;j<32;j++){
        float h=TAU*j/32;
        path.push_back({p+(a.x*cosf(h)+a.z*sinf(h))*radius,tube});
    }
    path.push_back(path.front());
    geo::tube(m,path,mat,7,c);
}

Mesh balance(){
    Mesh m;
    // Hollow fork bearings on either side of the lever. The bronze
    // pivot and indicator share the beam's axis above the witness marks.
    V3 axis{0,.618f,.029f};
    geo::lathe(m,{},{{0,.104f},{.007f,.116f},{.019f,.112f},{.026f,.086f},
               {.031f,.065f},{.052f,.063f},{.058f,.041f},{.078f,.029f},{.086f,.026f},
               {.105f,.021f},{.482f,.016f},{.49f,.021f},{.507f,.022f},
               {.51f,.016f},{.52f,.019f},{.529f,.021f},{.538f,.016f}},BRONZE,32,0xb59572);
    for(float side:{-1.f,1.f}){
        V3 bearing=axis+Z*(side*.024f);
        geo::tube(m,{{{0,.524f,0},.012f},{{0,.548f,bearing.z*.93f},.01f},
                  {{0,.602f,bearing.z},.006f}},BRONZE,12);
        ring(m,bearing,Z,.014f,.0056f);
    }
    peg(m,axis,Z,.074f,.0074f,BRONZE,0xead8a2);
    geo::post(m,axis,axis+Y*.111f,.009f,.0016f,BRONZE,14,.0006f);
    float lean=-.026f;
    for(float side:{-1.f,1.f}){
        V3 p=axis+side*.305f*V3{cosf(lean),sinf(lean),0};
        geo::beam(m,axis,p,.012f,.016f,BRONZE,.002f,0xebd399);
        geo::post(m,p-X*.017f,p+X*.017f,.011f,.011f,BRONZE,13,.001f);
        ring(m,p-Y*.017f,Z,.015f,.0027f);
        ring(m,p-Y*.039f,X,.013f,.0021f);
        V3 centre=p-Y*.425f;
        geo::lathe(m,centre,{{0,.026f},{.002f,.046f},{.008f,.069f},
             {.017f,.092f},{.035f,.121f},{.04f,.128f},{.044f,.1285f},{.045f,.126f},
             {.044f,.124f},{.039f,.122f},{.02f,.091f},{.011f,.069f},
             {.005f,.046f},{.003f,.026f}},BRONZE,48);
        for(int j=0;j<3;j++){
            float a=TAU*j/3+.32f;
            V3 v={cosf(a),0,sinf(a)};
            V3 hook=centre+v*.127f+Y*.046f;
            ring(m,hook,cross(v,Y),.0062f,.0016f);
            geo::rope(m,hook+Y*.005f,p-Y*.048f,.0019f,.0012f,ROPE,10,7,0x765344);
        }
    }
    return m;
}

Mesh measures(){
    Mesh m;
    for(int j=0;j<5;j++){
        V3 p=j==0?V3{.3049f,.1885f,.029f}:V3{.14f+(j-1)*.073f,0,.266f};
        float r=.034f-.0048f*j;
        // Graduated ring weights with struck bars denoting the unit.
        geo::lathe(m,p,{{0,r*.93f},{.07f*r,r},{.58f*r,.972f*r},{.72f*r,.79f*r},
            {.78f*r,.57f*r},{.8f*r,.35f*r},{.68f*r,.29f*r},{r*.04f,r*.30f},{0,r*.34f}},BRONZE,20,0xb3a193);
        for(int k=0;k<5-j;k++){
            float theta=(k-2)*.42f;
            V3 d=rotY(theta).z;
            geo::post(m,p+d*(r*.455f)+Y*(r*.797f),p+d*(r*.724f)+Y*(r*.754f),
                      r*.034f,r*.027f,BRONZE,7,.0002f,0x987a54);
        }
    }
    return m;
}

Mesh olives(){
    Mesh m;
    Rng g(Seed+709);
    V3 base{-.3049f,.201f,.029f};
    for(int layer=0;layer<3;layer++){
        int limit=3-layer;
        for(int r=0;r<=limit;r++){
            float d=r*.024f;
            int n=std::max(1,int(5.71f*r));
            for(int i=0;i<n;i++){
                float angle=(i+.33f*layer+g.range(-.111f,.108f))*TAU/n;
                V3 p=base+rotY(angle).z*d+Y*(.015f+.021f*layer+.011f*sq(d/.075f));
                auto f=translate(p)*rotY(angle+g.range(-.9f,.9f))*rotX(g.range(-.87f,.86f));
                Mesh one;
                geo::ellipsoid(one,{},{.0119f,.0111f,.0141f},CERAMIC,11,7,
                        g.chance(.37f)?0x44481e:0x1b0f21);
                geo::post(one,Z*.0133f,Z*.0151f,.0017f,.0013f,DARK_WOOD,6,.0002f);
                geo::append(m,one,f);
            }
        }
    }
    return m;
}

// Rustic round loaf. A split along each scoring line pushes the
// crust apart, exposing a lighter, rough band of crumb inside.
Mesh loaf(){
    Mesh m;
    Rng g(Seed+609);
    constexpr int n=128;
    auto section=[](int i,int j) {
        float a=TAU*i/n,t=j/22.f;
        float r=(.093f+.033f*sinf(t*PI))*(1+.031f*cosf(a*3)+.025f*sinf(a*5+2));
        float h=.084f*sinf(.5f*PI*t);
        if(t>.39f)r*=1-sq((t-.39f)/.61f);
        if(j==22)return V3{0,.084f,0};
        float cut=r*(sinf(a)*.924f+.185f*cosf(a));
        float notch=expf(-sq((cut-.024f)/.008f))+expf(-sq((cut+.028f)/.009f));
        h-=.011f*notch*saturate((t-.42f)*5)*sinf(t*PI)+.004f*t*(1+sinf(a*6))*r/.12f;
        return V3{r*cosf(a),h,r*sinf(a)};
    };
    auto norm=[&](int i,int j){
        if(j==22)return Y;
        V3 tangent=section(i+1,j)-section(i-1,j);
        return normalize(cross(section(i,j+1)-section(i,std::max(0,j-1)),tangent));
    };
    for(int i=0;i<n;i++){
        m.tri({},section(i,0),section(i+1,0),OCHRE,0x692d16);
        for(int j=0;j<22;j++){
            V3 a=section(i,j),b=section(i,j+1),c=section(i+1,j+1),d=section(i+1,j);
            float slit=fabsf(fabsf(a.z*.924f+.185f*a.x)-.026f);
            Tint t=slit<.006f&&j>10?0xffe9ba:j<8?0x983819:0xe69442;
            auto na=norm(i,j),nb=norm(i,j+1),nc=norm(i+1,j+1),nd=norm(i+1,j);
            t=tone(t,g.range(.78f,1.04f));
            if(j<21)m.smooth(a,b,c,na,nb,nc,OCHRE,t);
            m.smooth(a,c,d,na,nc,nd,OCHRE,t);
            if(j>=11&&j<19&&g.chance(.19f))
                geo::ellipsoid(m,(a+b+c+d)*.25f,{.0025f,.0017f,.0012f},DRY_CLAY,5,3,0xffeece);
        }
    }
    return m;
}

void Market::stock(){
    for(int i=0;i<4;i++){
        sticks[i]=s.addMesh(polework,sapling(i));
        boards[i]=s.addMesh(bench,timber(i));
    }
    bind=s.addMesh(lash,squareLash());
    Mesh m;
    serve(m,{},Y,.068f,.009f,3);
    crossTie=s.addMesh(lash,std::move(m));
    m={};serve(m,{},Y,.055f,.008f,2);
    edgeTie=s.addMesh(lash,std::move(m));
    m={};
    for(int i=0;i<6;i++){
        Affine f=rotY(TAU*i/6)*at(0,.009f,.094f);
        Mesh chip;
        geo::ashlar(chip,{},{.08f,g.range(.054f,.118f),.063f},g.chance(.7f)?LIMESTONE:CRAG,
                    g.next(),.014f,0xb69e89);
        geo::append(m,chip,f*rotX(g.range(-.16f,.36f))*rotZ(g.range(-.21f,.22f)));
    }
    footing=s.addMesh(polework,std::move(m));
    runner=s.addMesh(cloth,runnerMesh());
    scaleKit=s.addMesh(weighing,balance());
    bread=s.addMesh("market.bread",loaf());
}

void Market::item(Affine f,Item what,V3 p,float size,float yaw,int batch){
    Name label;
    switch(what){
        case Item::Figs:label="market.figs";break;
        case Item::Onions:label="market.onions";break;
        case Item::Pomegranates:label="market.pomegranates";break;
        case Item::Crate:label="market.crates";break;
        case Item::Hydria:label="market.hydria";break;
        case Item::Jug:label="market.jugs";break;
        case Item::Jar:label="market.jars";break;
        case Item::Bowl:label="market.bowls";break;
        case Item::Basket:label="market.baskets";break;
        case Item::Freight:label="market.amphorae";break;
        case Item::Bale:label="market.bales";break;
        case Item::Sack:label="market.sacks";break;
        default:return;
    }
    kit.place(what,f*translate(p)*rotY(yaw)*scale(size),label,batch<0?g.next():uint32_t(batch));
}

void Market::gate(Affine f,int station){
    using enum Item;
    if(!station){
        auto fruit=f*at(0,0,-.038f);
        counter(fruit*at(.784f,0,.827f),1.38f,.953f,.641f);
        counter(f*at(-1.223f,0,.638f),.581f,.836f);
        counter(f*at(.31f,0,-.146f),1.794f,1.113f,.838f);
        item(fruit,Figs,{.266f,.953f,.837f},1.469f,-.115f);
        item(fruit,Onions,{1.135f,.965f,.805f},1.216f,.325f);
        linenRunner(fruit*at(1.159f,.953f,1.1475f),WHITE,.13f);
        item(fruit,Jug,{1.594f,.953f,.64f},1.146f,-1.04f,1);
        item(fruit,Jug,{1.919f,.953f,.589f},1.103f,-.864f,1);
        item(fruit,Bowl,{1.715f,.953f,.914f},.947f,-.15f);
        item(fruit,Bowl,{1.99f,.953f,.983f},.84f,.08f,1);
        item(f,Hydria,{.898f,1.113f,-.105f},1.605f,-.37f,1);
        item(f,Jug,{.267f,1.113f,.006f},1.362f,-.791f,0);
        item(f,Jug,{1.386f,1.113f,.067f},1.076f,.806f,1);
        item(f,Jar,{1.82f,1.113f,-.037f},1.41f,-.84f,0);
        item(f,Jug,{1.421f,1.113f,-.316f},1.164f,-.453f,1);
        item(f,Jar,{-.333f,1.113f,-.212f},1.287f,.364f,1);
        item(f,Sack,{-.932f,1.113f,-.161f},1.038f,.152f);
        item(fruit,Pomegranates,{-.419f,.953f,.821f},1.083f,-.16f);
        item(f,Basket,{-1.33f,.836f,.69f},1.16f,-.07f);
        item(f,Freight,{-1.696f,0,-.315f},.939f,.65f);
        item(f,Freight,{1.742f,0,-.853f},.908f,.16f);
    }else{
        auto shelf=f*at(.39f,0,0);
        counter(shelf*at(.802f,0,1.764f),1.251f,.521f,.806f);
        counter(f*at(-.74f,0,.351f),1.307f,.897f,.694f);
        counter(f*at(1.276f,0,.352f),.647f,.777f,.649f);
        item(shelf,Freight,{-.105f,.521f,1.663f},1.19f,.403f,1);
        item(shelf,Freight,{.51f,.521f,1.665f},1.14f,1.004f,1);
        item(shelf,Jar,{.168f,.521f,1.998f},.883f,.28f);
        item(shelf,Jug,{.77f,.521f,2.004f},1.114f,-.785f);
        item(shelf,Freight,{1.206f,.521f,1.762f},1.26f,.527f,1);
        item(shelf,Freight,{1.77f,.521f,1.722f},.963f,.198f,0);
        item(f,Freight,{-1.703f,.897f,.365f},1.093f,-.871f);
        item(f,Freight,{-1.084f,.897f,.341f},1.262f,.227f);
        item(f,Hydria,{-.405f,.897f,.344f},1.22f,-.038f,1);
        item(f,Jar,{.235f,.897f,.365f},1.33f,.414f);
        item(f,Jug,{.871f,.777f,.377f},1.31f,.42f);
        item(f,Jug,{1.35f,.777f,.35f},1.15f,-.427f);
        item(f,Jug,{1.702f,.777f,.354f},1.22f,-.976f);
        item(f,Crate,{.752f,0,-.557f},1,-.027f);
        item(f,Bale,{1.545f,0,-.398f},1.07f,.086f);
        item(f,Sack,{-1.143f,0,-.437f},1.143f,-.2f);
    }
}

void Market::offer(Affine f,int station){
    using enum Item;
    constexpr float h=.86f;
    int j=station-2;
    float u=exchanges[j];
    counter(f*at(0,0,.845f),1.87f,h);
    V3 vendor=point(f,{u+.135f,0,.18f});
    V3 customer=point(f,{u-.135f,0,1.51f});
    float yaw=atan2f(f.z.x,f.z.z);
    w.anchors.push_back({"vendor",vendor,yaw});
    w.anchors.push_back({"buyer",customer,yaw+PI});

    // Leave the part of the counter within arm's reach clear.
    const Item left[]{Figs,Basket,Onions,Jar,Pomegranates,Jug,Bowl,Hydria,Jar,Sack};
    const Item right[]{Jug,Jar,Freight,Bowl,Onions,Pomegranates,Basket,Freight,Hydria,Freight};
    const Item stores[]{Sack,Bale,Crate,Sack,Crate,Bale,Crate,Sack,Bale,Sack};
    float side=u<0?1.f:-1.f;
    float x=side*1.29f;
    auto product=[&](Item what,float q,float y){
        item(f,what,{q,y,.842f+g.range(-.035f,.036f)},g.range(.88f,1.057f),g.range(-.49f,.52f));
    };
    if(j==0||j==4||j==7){
        auto a=f*at(x,h,.802f);
        place(weighing,scaleKit,a);
        add(scales,measures(),a);
        add("market.olives",olives(),a);
    }else if(j==2||j==6||j==9){
        for(int k=-1;k<=1;k++)for(int z:{-1,1}){
            auto a=f*at(x+.29f*k,h,.84f+.143f*z)*rotY(g.range(0,TAU))*scale(g.range(.88f,1.04f));
            place("market.bread",bread,a,tone(WHITE,g.range(.78f,1)));
        }
    }else{
        linenRunner(f*at(x,h,1.205f),j==8?0x75a0ad:linen,j);
        product(left[j],x,h+.009f);
    }
    product(j%2==0?left[j]:right[j],-side*1.497f,h);
    product(j%2==0?right[j]:left[j],-.9f*side,h);
    if(j==1||j==5)product(Jug,.596f*side,h);
    if(j==1||j==3||j==5||j==8){
        item(f,j==5?Jar:Hydria,{-1.384f*side,0,1.66f},.921f,.299f);
        item(f,j==5?Jug:Basket,{-1.497f*side,0,2.167f},.972f,-.279f);
    }
    // Unpacked goods at the aisle and a spare container beside the
    // seller. Keep a continuous route in under the end of the shade.
    for(int k=0;k<2+(j%2);k++){
        float along=(1.541f-k*.525f)*side;
        Item stock=k==0?stores[(j+4)%10]:k==1?(j%2?Pomegranates:Basket):Jug;
        if(k==0&&stock==Crate)stock=Sack;
        if(k==0&&stock==Bale)stock=Jar;
        item(f,stock,{along,0,1.54f+g.range(-.055f,.076f)},.952f,g.range(-.532f,.573f));
    }
    if(j==0||j==4||j==7){
        item(f,Bowl,{.532f*side,h,.86f},.857f,.198f);
        item(f,Jug,{.514f*side,h,.612f},.83f,-.685f);
    }else if(j==2||j==6||j==9){
        item(f,Jug,{.589f*side,h,.65f},.971f,-.238f);
    }else{
        item(f,Bowl,{.61f*side,h,1.033f},.979f,.31f);
    }
    float back=(j%3-1)*.34f;
    item(f,stores[j],{.986f*side,0,-.74f+back},.98f,.15f);
    item(f,j%2?Sack:Freight,{-.909f*side,0,-.66f-back},1.085f,.152f*j);
    if(j%3==1)item(f,j==1?Basket:Figs,{-1.568f*side,0,-.52f},1,.068f);
}


// One felloe carries two tenoned spokes. The iron shoe laps the
// join to the next one. +Z is outward on both wheels.
Mesh wheelParts(){
    Mesh m;
    Rng g(Seed+830);
    Affine axle=rotX(.5f*PI);
    Mesh hub;
    geo::lathe(hub,{},{{-.127f,.068f},{-.12f,.082f},{-.098f,.084f},{-.087f,.077f},
      {-.064f,.089f},{-.052f,.124f},{-.039f,.135f},{.04f,.135f},{.053f,.127f},
      {.066f,.099f},{.077f,.092f},{.09f,.093f},{.10f,.084f},{.106f,.066f},
      {.106f,.048f},{.09f,.045f},{-.118f,.045f},{-.127f,.051f}},DARK_WOOD,44,0xaa9c92);
    for(float z:{-.106f,.072f}){
        float r=z<0?.086f:.095f;
        geo::lathe(hub,{},{{z-.009f,r},{z-.006f,r+.004f},{z+.009f,r+.004f},
                   {z+.012f,r},{z+.011f,r-.004f},{z-.009f,r-.004f}},IRON,44,0xb18c73);
    }
    geo::append(m,hub,axle);
    for(int j=0;j<6;j++){
        float phase=j*TAU/6;
        auto curved=[&](float a,float r,float z){return V3{r*cosf(a),r*sinf(a),z};};
        auto sweep=[&](float h,float arc,float r0,float r1,float w,float b,Mat mat,Tint c){
            // Section from inner front up the face and over the tread.
            V3 profile[]={{r0+b,0,w},{r1-b,0,w},{r1,0,w-b},{r1,0,-w+b},
                         {r1-b,0,-w},{r0+b,0,-w},{r0,0,-w+b},{r0,0,w-b}};
            for(int k=0;k<8;k++){
                auto p=profile[k],q=profile[(k+1)%8];
                for(int l=0;l<20;l++){
                    float a=h+arc*l/20,h1=h+arc*(l+1)/20;
                    m.quad(curved(a,p.x,p.z),curved(a,q.x,q.z),
                           curved(h1,q.x,q.z),curved(h1,p.x,p.z),mat,
                           tone(c,(k%2?1.24f:1.f)*g.range(.96f,1)));
                }
                m.tri(curved(h,.5f*(r0+r1),0),curved(h,q.x,q.z),curved(h,p.x,p.z),mat,c);
                m.tri(curved(h+arc,.5f*(r0+r1),0),curved(h+arc,p.x,p.z),curved(h+arc,q.x,q.z),mat,c);
            }
        };
        sweep(phase+.0014f,TAU/6-.0028f,.536f,.619f,.042f,.006f,WOOD,tone(0xb5adab,g.range(.68f,1)));
        sweep(phase-.19f,TAU/6-.0008f,.617f,.627f,.047f,.003f,IRON,0x896e5a);
        for(int k:{-1,1}){
            float a=phase+k*.069f;
            V3 p=curved(a,.576f,0);
            peg(m,p,Z,.101f,.0089f,IRON,0xa89580);
            geo::post(m,curved(a,.609f,0),curved(a,.628f,0),.008f,.0094f,IRON,12,.001f);
        }
        for(float z:{-.042f,.042f}){
            V3 p=curved(phase,.576f,z);
            geo::beam(m,curved(phase-.093f,.576f,z),p,.038f,.008f,IRON,.002f,0xaf9581,Z);
            geo::beam(m,curved(phase+.093f,.576f,z),p,.038f,.008f,IRON,.002f,0xaf9581,Z);
        }
        for(int k=0;k<2;k++){
            float a=phase+(k+.5f)*TAU/12;
            V3 d={cosf(a),sinf(a),0};
            peg(m,d*.574f,Z,.087f,.007f);
            peg(m,d*.112f,Z,.112f,.0064f,IRON);
        }
    }
    return m;
}

Mesh spoke(){
    Mesh m;
    geo::lathe(m,{},{{.086f,.016f},{.111f,.021f},{.127f,.037f},{.142f,.034f},
                      {.176f,.029f},{.202f,.026f},{.328f,.019f},{.468f,.021f},
                      {.517f,.025f},{.536f,.028f},{.538f,.018f},{.599f,.017f}},WOOD,9,0xb6a491);
    return m;
}

// Carved shoes cup the iron tread. A rebated bottom lies flat on
// the dust while a transverse bore takes the pull loop.
Mesh chock(){
    Mesh m;
    constexpr int n=10;
    auto rim=[](int j,int k){
        float d=.131f+.025f*j;
        float h=.626f-sqrtf(sq(.627f)-d*d);
        float w=.071f+.006f*sinf(j*.23f);
        switch(k%8){
            case 0:return V3{d,h,-w+.004f};
            case 1:return V3{d,h,w-.004f};
            case 2:return V3{d,h-.004f,w};
            case 3:return V3{d,.001f,w};
            case 4:return V3{d,-.005f,w-.006f};
            case 5:return V3{d,-.005f,-w+.006f};
            case 6:return V3{d,.001f,-w};
            default:return V3{d,h-.004f,-w};
        }
    };
    for(int k=0;k<8;k++){
        for(int j=0;j<n;j++)m.quad(rim(j,k),rim(j,k+1),rim(j+1,k+1),rim(j+1,k),
                                            WOOD,k==0?0x645344:k%2?0xcaa074:0x987756);
        m.tri({.131f,.004f,0},rim(0,k+1),rim(0,k),DARK_WOOD);
        m.tri({.381f,.056f,0},rim(n,k),rim(n,k+1),WOOD,0x997963);
    }
    geo::tube(m,{{{.341f,.047f,0},.008f},{{.384f,.051f,.028f},.008f},
              {{.414f,.038f,.031f},.007f},{{.433f,.025f,0},.007f},
              {{.412f,.032f,-.029f},.007f},{{.385f,.05f,-.032f},.008f},
              {{.352f,.046f,-.007f},.008f}},ROPE,8);
    peg(m,{.358f,.042f,0},Z,.158f,.005f,IRON);
    return m;
}

void Market::carriage(Affine f){
    const V3 centre{0,.625f,0};
    Mesh pins;
    auto disk=s.addMesh(wheel,wheelParts());
    auto rad=s.addMesh(wheel,spoke());
    auto stop=s.addMesh(cart,chock());
    geo::post(pins,centre-Z*.966f,centre+Z*.966f,.0434f,.0434f,DARK_WOOD,24,.0036f);
    geo::beam(pins,centre-Z*.622f,centre+Z*.622f,.174f,.131f,DARK_WOOD,.011f);
    for(float side:{-1.f,1.f}){
        float turn=side>0?.061f:.394f;
        auto a=f*translate(centre+Z*(side*.784f))*rotY(side>0?0:PI)*rotZ(turn);
        place(wheel,disk,a);
        for(int k=0;k<12;k++)place(wheel,rad,a*rotZ((k+.5f)*TAU/12)*scale({1.08f,1,.86f}),
                                      tone(WHITE,g.range(.69f,1)));
        V3 collar=centre+Z*(side*.90f);
        ring(pins,collar,Z,.051f,.012f,IRON);
        V3 eye=collar+Z*(side*.024f);
        V3 rake=normalize({side*.3f,1,0});
        geo::post(pins,eye-rake*.081f,eye+rake*.081f,.0084f,.014f,IRON,13,.0016f);
        ring(pins,eye+rake*.093f,Z,.017f,.0051f);
        for(float sideX:{-1.f,1.f})
            place(cart,stop,f*at(0,0,.784f*side)*rotY(sideX>0?0:PI));
        // Paired runners bed on the square middle of the axle.
        board(cart,f,{-1.15f,.746f,.435f*side},{1.219f,.746f,.435f*side},.123f,.122f,0x8e8074);
        for(float sign:{-1.f,1.f}){
            float x=sign*.104f,z=.435f*side;
            geo::tube(pins,{{{x,.81f,z-.061f},.012f},{{x,.69f,z-.07f},.013f},
                     {{x,.57f,z-.082f},.012f},{{x,.555f,z-.048f},.012f},
                     {{x,.555f,z+.057f},.012f},{{x,.57f,z+.081f},.012f},
                     {{x,.687f,z+.07f},.012f},{{x,.805f,z+.056f},.012f}},IRON,7,0x936a55);
        }
    }
    add(wheel,std::move(pins),f);
    Mesh body;
    for(int i=0;i<12;i++){
        float x=(i-5.5f)*.179f;
        board(cart,f,{x,.835f,-.585f},{x,.835f,.585f},.176f,.065f,tone(WHITE,g.range(.74f,.96f)));
        for(float side:{-1.f,1.f})peg(body,{x,.807f,.435f*side},Y,.126f,.009f);
    }
    for(float side:{-1.f,1.f}){
        for(int i=0;i<3;i++){
            float y=.938f+.143f*i;
            board(cart,f,{-1.114f,y,.564f*side},{1.11f,y,.564f*side},.048f,.14f,
                  tone(0xc5b8aa,g.range(.72f,1)));
            board(cart,f,{1.038f*side,y,-.542f},{1.038f*side,y,.542f},.051f,.14f,
                  tone(0xd2b6a0,g.range(.71f,.96f)));
        }
        for(float x:{-1.021f,-.417f,.37f,1.016f}){
            float h=g.range(1.34f,1.411f);
            board(cart,f,{x,.774f,.619f*side},{x,h,.619f*side},.068f,.072f,0x987f67);
            board(cart,f,{x,.773f,.374f*side},{x,.773f,.668f*side},.088f,.084f,0x846343);
            for(int j=0;j<3;j++)peg(body,{x,.936f+.144f*j,.598f*side},side*Z,.133f,.0093f,
                     j==1?WOOD:IRON,0xa89381);
            peg(body,{x,.776f,.609f*side},side*Z,.14f,.0123f,IRON);
        }
        board(cart,f,{-1.103f,1.318f,.559f*side},{1.109f,1.318f,.559f*side},.063f,.051f);
        for(float sign:{-1.f,1.f}){
            V3 p={1.038f*sign,1.311f,side*.545f};
            geo::tube(body,{{p-Z*(side*.114f),.011f},{p,.012f},
                           {p-X*(.14f*sign),.011f}},IRON,7);
            for(float y:{.933f,1.22f})peg(body,{1.046f*sign,y,side*.503f},X*sign,.108f,.0081f,IRON);
        }
        board(cart,f,{1.091f*side,.798f,-.648f},{1.091f*side,.798f,.646f},.072f,.083f,0xa8957c);
        board(cart,f,{1.09f*side,.859f,-.449f},{1.09f*side,1.282f,.43f},.044f,.065f,0xb7a78b);
        for(float sign:{-1.f,1.f})peg(body,{1.071f*side,1.078f+.148f*sign,.313f*sign},
                                         X*side,.12f,.009f,IRON);
    }
    add(cart,std::move(body),f);
    Mesh fittings;
    // Sloping draught shafts over the projecting runners. Recess
    // the oval hand grips between a shoulder and a retaining lip.
    for(float side:{-1.f,1.f}){
        V3 start{.84f,.721f,.337f*side},end{3.473f,1.086f,.361f*side};
        float l=length(end-start);
        auto b=frame(start,end-start);
        Mesh handle;
        geo::lathe(handle,{},{{0,.036f},{.016f,.058f},{.36f,.061f},{1.8f,.042f},
           {l-.341f,.039f},{l-.328f,.043f},{l-.302f,.043f},{l-.281f,.024f},
           {l-.063f,.022f},{l-.052f,.031f},{l-.024f,.032f},{l-.012f,.027f},{l,.013f}},
           WOOD,16,0xbfa385);
        geo::lathe(handle,{},{{l-.274f,.023f},{l-.26f,.025f},{l-.088f,.023f},{l-.068f,.022f},
           {l-.068f,.02f},{l-.274f,.02f}},LEATHER,18,0xc2906d);
        for(float j:{.215f,.722f,l-.36f,l-.093f}){
            float rad=j<.8f?.067f:j>l-.2f?.024f:.041f;
            serve(handle,Y*j,Y,rad,.005f,3,0xc09272);
        }
        add(traces,std::move(handle),f*b);
        V3 p=start+normalize(end-start)*.71f;
        peg(fittings,p,Z*side,.133f,.012f,BRONZE);
        ring(fittings,p+Z*(side*.082f),X,.028f,.006f);
        V3 bolt={1.075f,.75f,side*.393f};
        peg(fittings,bolt,side*Z,.246f,.014f,IRON);
        // A drop leg supports the tongue while the cart is parked.
        V3 foot{1.583f,.012f,.29f*side};
        board(traces,f,foot,p-X*.095f,.061f,.068f,0x907969);
        board(traces,f,foot+Y*.28f,start+X*.164f,.041f,.04f,0xad906d);
        peg(fittings,p-X*.095f,side*Z,.14f,.011f,IRON);
        peg(fittings,foot+Y*.28f,side*Z,.083f,.011f);
        board(traces,f,foot-X*.127f,foot+X*.127f,.101f,.048f);
    }
    add(traces,std::move(fittings),f);
    using enum Item;
    item(f,Freight,{-.71f,.867f,.247f},1.034f,.526f);
    item(f,Freight,{-.708f,.867f,-.256f},1.082f,.46f);
    item(f,Sack,{-.136f,.867f,-.312f},1.096f,.37f);
    item(f,Sack,{.458f,.867f,-.26f},1.257f,-.883f);
    item(f,Bale,{-.086f,.867f,.251f},1.216f,.019f);
    item(f,Bale,{.652f,.867f,.271f},1.119f,-.067f);
    // Cord and a tucked cloth above the topmost bale.
    Mesh line;
    auto tucked=[](float u,float v){
        float x=.692f+(u-.5f)*.493f;
        float drop=saturate((v-.536f)/.464f);
        float turn=saturate((v-.442f)/.094f);
        float rear=saturate(v/.442f);
        float wrinkle=.011f*cosf(28*u+5*v)+.007f*sinf(54*u-3*v)+.0041f*sinf(71*u+v);
        float z=.153f+.416f*rear+.038f*sinf(turn*PI*.5f)+.067f*drop+wrinkle*drop;
        float y=1.212f+.14f*sq(rear)+.84f*wrinkle*(1-rear)
              -.041f*(1-cosf(turn*.5f*PI))-(.286f+.024f*cosf(12*u+2))*drop;
        return V3{x+.009f*drop*cosf(u*12),y,z};
    };
    textile(line,80,50,tucked,[](float u,float v){
        float d=fabsf(u-.5f);
        return tone(d>.4f&&d<.46f?0x712c1b:linen,.977f-.09f*v);
    },.003f,FABRIC);
    for(int j=0;j<=80;j++)fray(line,g,tucked(j/80.f,1),-Y,g.range(.011f,.082f),.0016f,linen,3);
    for(float x:{-.42f,.374f}){
        float height=x>0?1.543f:1.351f;
        geo::tube(line,{{{x,1.23f,-.608f},.008f},{{x,1.354f,-.546f},.008f},
                       {{x,height,-.316f},.008f},{{x,height-.037f,-.126f},.008f},
                       {{x,1.36f,.535f},.008f},{{x,1.349f,.586f},.008f},
                       {{x,1.241f,.617f},.008f}},ROPE,8);
        for(float side:{-1.f,1.f})serve(line,{x,1.25f,.617f*side},Y,.046f,.007f,2);
    }
    add(load,std::move(line),f);
}


struct View {V3 eye,target;float fov;};
void Market::views(Affine left,Affine right,Affine stall,Affine wagon){
    auto show=[&](Name subject,const Affine& f,View a,View b,View c,View d){
        int k=0;
        const char* suffix[]={"face","oblique","join","detail"};
        for(auto v:{a,b,c,d})
            w.view("market-"+std::string(subject)+"-"+suffix[k++],
                   point(f,v.eye),point(f,v.target),v.fov);
    };
    show("gate",{},{{-10,16.65f,83},{-10,16.6f,76},47},
         {{-16.2f,21,85.3f},{-10,15.91f,76.74f},43},
         {{-10,16.62f,73.4f},{-10,16.7f,79},42},
         {{-10.06f,17.86f,80.02f},{-8.76f,18.16f,77.4f},46});
    show("madder",left,{{.05f,2.518f,4.27f},{0,2.26f,.544f},73},
        {{3.788f,5.97f,3.823f},{.36f,2.355f,.187f},55},
        {{.328f,2.853f,1.756f},{.836f,3.591f,1.026f},48},
        {{1.239f,3.495f,1.496f},{1.452f,3.697f,1.06f},33});
    show("stripes",right,{{.547f,1.78f,4.15f},{.547f,1.72f,.65f},59},
        {{-3.537f,4.596f,3.351f},{.257f,1.821f,.165f},47},
        {{-.417f,2.335f,1.731f},{-.042f,3.103f,.974f},46},
        {{-.724f,2.775f,1.791f},{-.832f,2.955f,.996f},41});
    show("curtain",left,{{3.192f,2.514f,.22f},{1.109f,2.502f,-.199f},58},
        {{-.774f,1.939f,.75f},{1.138f,2.517f,-.157f},59},
        {{1.778f,1.733f,.819f},{1.097f,1.65f,.349f},44},
        {{1.428f,1.744f,.027f},{1.107f,1.662f,.19f},30});
    show("lash",left,{{1.808f,2.512f,1.31f},{1.18f,3.31f,.477f},45},
        {{.17f,3.015f,.838f},{1.155f,3.462f,.398f},38},
        {{1.535f,3.377f,.635f},{1.134f,3.474f,.395f},44},
        {{1.286f,3.003f,.672f},{1.144f,3.011f,.418f},36});
    show("trestle",left,{{.802f,.551f,3.41f},{.781f,.556f,.859f},47},
        {{2.967f,1.431f,1.764f},{1.223f,.566f,.792f},42},
        {{2.594f,.428f,.853f},{1.98f,.333f,.827f},40},
        {{2.338f,.977f,1.376f},{2.006f,.894f,1.116f},38});
    show("fruit",left,{{.59f,1.618f,2.934f},{.61f,1.046f,.815f},42},
        {{-1.184f,1.735f,2.051f},{.632f,1.102f,.893f},39},
        {{.766f,1.012f,1.649f},{.87f,1.066f,1.063f},36},
        {{.121f,1.624f,1.19f},{.272f,1.319f,.86f},33});
    show("linen",left,{{1.242f,1.133f,2.31f},{1.188f,.81f,1.067f},43},
        {{2.298f,1.241f,1.793f},{1.361f,.848f,1.193f},43},
        {{1.156f,1.132f,1.659f},{1.034f,.923f,1.212f},30},
        {{1.562f,.518f,1.501f},{1.483f,.493f,1.198f},36});
    show("pottery",left,{{.391f,1.85f,2.265f},{.817f,1.35f,-.144f},38},
        {{2.547f,2.323f,.764f},{1.55f,1.188f,-.078f},44},
        {{.456f,1.763f,.447f},{.761f,1.527f,-.028f},43},
        {{2.266f,1.498f,1.407f},{1.949f,1.039f,.996f},32});
    show("freight",right,{{.378f,1.237f,3.93f},{.812f,.881f,1.405f},39},
        {{-2.08f,2.072f,2.503f},{.055f,1.007f,.976f},42},
        {{-.383f,.758f,2.118f},{.281f,.661f,1.658f},34},
        {{.116f,1.83f,2.148f},{.287f,1.328f,1.649f},31});
    show("west",{},{{-22,18,47},{-41,16.75f,47},48},
        {{-33,21,33},{-41,16.139f,44},45},{{-37,16.67f,43},{-41,16.3f,43},47},
        {{-39.113f,16.51f,45},{-40.31f,15.91f,44.315f},39});
    show("north",{},{{-10,20,64},{-10,16.48f,32},48},{{14,21,39},{-9,16.49f,32},39},
        {{-14,16.61f,36.9f},{-14,16.54f,32},46},
        {{-15.495f,16.632f,33.739f},{-15.282f,15.93f,32.833f},38});
    show("shade",stall,{{0,1.7f,5},{0,1.489f,.21f},44},
        {{3.78f,3.831f,3.22f},{0,1.448f,0},42},
        {{2.552f,.387f,1.914f},{2.086f,.077f,1.245f},34},
        {{2.885f,2.35f,1.016f},{2.212f,2.733f,1.03f},38});
    Affine b=stall*at(1.29f,.86f,.802f);
    show("balance",b,{{0,.456f,1.235f},{0,.342f,0},44},
        {{.75f,.847f,.726f},{0,.254f,0},39},{{-.014f,.754f,.322f},{.003f,.604f,.026f},40},
        {{-.477f,.474f,.282f},{-.308f,.211f,.034f},34});
    show("weights",b,{{.163f,.468f,.843f},{.218f,.118f,.138f},39},
        {{.532f,.306f,.607f},{.233f,.053f,.142f},41},
        {{.328f,.364f,.234f},{.312f,.205f,.025f},34},
        {{.22f,.195f,.471f},{.249f,.021f,.265f},31});
    show("bread",at(-15.29f,15.86f,32.845f),{{0,.536f,1.153f},{0,.032f,0},37},
        {{-.654f,.645f,.759f},{0,.013f,0},41},{{.406f,.096f,.608f},{.32f,.02f,.148f},29},
        {{-.082f,.223f,.304f},{0,.065f,.145f},36});
    show("stores",right,{{.727f,1.187f,-2.206f},{.542f,.396f,-.365f},55},
        {{1.644f,1.218f,-1.764f},{.822f,.322f,-.47f},47},
        {{.424f,.284f,-1.356f},{.799f,.146f,-.807f},39},
        {{1.925f,.591f,-.881f},{1.535f,.273f,-.422f},37});
    show("basket",left,{{-.423f,1.557f,1.938f},{-.388f,1.14f,.812f},41},
        {{-1.236f,1.929f,1.152f},{-.488f,1.144f,.786f},44},
        {{1.663f,1.231f,1.322f},{1.303f,1.149f,.864f},39},
        {{1.195f,1.649f,.942f},{1.11f,1.276f,.756f},32});
    show("cart",wagon,{{.967f,1.69f,-4.739f},{1.118f,.818f,0},39},
        {{-2.861f,2.758f,3.514f},{.552f,.727f,0},35},
        {{1.942f,.297f,-1.607f},{.027f,.693f,-.274f},44},
        {{-.889f,1.392f,1.168f},{-1.017f,1.203f,.563f},34});
    show("wheel",wagon,{{.097f,.641f,2.662f},{0,.625f,.769f},43},
        {{-1.35f,.762f,2.254f},{-.056f,.687f,.767f},44},
        {{.443f,.837f,1.38f},{0,.63f,.896f},37},
        {{-.828f,.665f,1.17f},{-.568f,.587f,.815f},34});
    show("shaft",wagon,{{2.419f,1.179f,-2.956f},{2.253f,.661f,0},35},
        {{4.303f,1.893f,1.442f},{1.879f,.671f,0},38},
        {{1.649f,.441f,1.063f},{1.342f,.751f,.343f},40},
        {{3.688f,1.243f,.741f},{3.237f,1.045f,.36f},31});
    show("cargo",wagon,{{.192f,2.741f,1.926f},{0,1.322f,0},39},
        {{-.967f,2.221f,-1.932f},{-.214f,1.266f,0},39},
        {{.783f,1.631f,1.076f},{.449f,1.276f,.482f},34},
        {{-.8f,2.038f,.712f},{-.726f,1.588f,.232f},32});
    show("axle",wagon,{{-.985f,.249f,-.094f},{.003f,.464f,0},47},
        {{-.891f,.236f,.148f},{0,.629f,.469f},38},
        {{-.462f,.414f,.252f},{-.03f,.599f,.472f},37},
        {{-.563f,.152f,1.166f},{-.337f,.046f,.79f},35});
    show("stock",stall*at(-7,0,0),{{-.637f,1.501f,4.432f},{0,.845f,.849f},39},
        {{-2.878f,1.953f,3.081f},{-.462f,.819f,1.04f},42},
        {{1.632f,.465f,2.784f},{1.473f,.124f,1.776f},37},
        {{1.352f,.642f,2.849f},{1.492f,.221f,2.133f},37});
    for(int frame:{576,594,612,648,684,719})
        s.addCamera("market-film-"+std::to_string(frame),sampleFilm(frame));
}

void buildMarket(World& w){
    vector<Anchor> sites;
    for(const auto& a:w.anchors)if(a.tag=="stall")sites.push_back(a);
    if(sites.empty())return;
    Market market(w);
    market.stock();
    auto local=[&](int i){return translate(sites[i].p)*rotY(sites[i].yaw);};
    for(int j=0;j<int(sites.size())&&j<12;j++){
        Affine f=local(j);
        market.g=Rng(Seed+17239*(j+1));
        market.tent(f,j);
        if(j<2)market.gate(f,j);
        else market.offer(f,j);
    }
    auto wagon=at(-6.51f,15,74.094f)*rotY(-.271f);
    market.carriage(wagon);
    if(sites.size()>=3)market.views(local(0),local(1),local(2),wagon);
}
const WorldModule module{"market",80,buildMarket};

} // namespace
} // namespace polis
