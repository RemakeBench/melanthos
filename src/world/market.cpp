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
constexpr Tint linen=0xffefdb, woad=0x42629b, madder=0x470b0c;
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
        float s=j==0||j==8?.83f:j==1||j==7?.954f:1;
        float y=j<2?(j?1.12f*k:k*.29f):j>6?1-(j==7?1.12f*k:k*.29f):float(j-1)/6;
        float loss=.088f*expf(-sq((y-.23f-.16f*variant)*14))*(i==chipped||i==(chipped+1)%8);
        V3 v=profile[i]*(s+.016f*sinf(13*y+i*.2f+variant)-loss);
        v.y=y;return v;
    };
    for(int i=0;i<n;i++){
        for(int j=0;j<8;j++){
            bool dry=(j==0||j==7||i%2);
            Tint t=dry?0xd8e0e2:0xc2c4cf;
            m.quad(skin(i,j),skin(i,j+1),skin(i+1,j+1),skin(i+1,j),WOOD,
                   tone(t,g.range(.79f,1.04f)));
            if(!dry)for(int k=0;k<11;k++){
                // Flaking along the grain and shallow dents where the
                // harder latewood remains after the softer grain wore.
                float u=g.range(.025f,.925f),w=g.range(.005f,.038f);
                float y=g.range(.009f,.68f),dy=g.range(.036f,.303f);
                auto pos=[&](float x,float t){
                    V3 a=skin(i,j),b=skin(i,j+1),c=skin(i+1,j+1),d=skin(i+1,j);
                    return a+(c-a)*fminf(x,t)+(t>x?(b-a)*(t-x):(d-a)*(x-t))+
                           normalize(profile[i]+profile[(i+1)%8])*.000084f;
                };
                auto p=pos(u,y),q=pos(u+w*.55f,y+dy*1.3f);
                auto a=pos(u-.003f,y+dy*.49f),b=pos(u+w,y+dy*.42f);
                m.quad(p,a,q,b,g.chance(.3f)?DARK_WOOD:WOOD,g.chance(.56f)?0xf1eeee:0x837575);
            }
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
    MeshId sticks[4],boards[4],bind,crossTie,edgeTie,footing[3],runner,scaleKit,bread[3];
    MeshId glazed[2],bundle[4],compressed,fruit[5],measuresKit,bulb[5],packet[2];
    MeshId roofSkin[6]{NONE,NONE,NONE,NONE,NONE,NONE};
    MeshId edge[6];
    vector<MeshId> strips[6];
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
    void household(Affine f,V3 p,float size,float yaw,int style) {
        place("market.jars",glazed[style],f*translate(p)*rotY(yaw)*scale(size));
    }
    void linenRunner(Affine f,Tint c,float phase);
    void tent(Affine f,int station);
    void counter(Affine f,float half,float height,float depth=.72f);
    void offer(Affine f,int station);
    void yard();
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
    float shift() const {return s==0?.852f:0.f;}
    float top(float x,float v) const {return h+x*rise+pitch*(1-v);}
    V3 rail(float x,float v) const {return {x,top(x,v),mix(zback,zfront,v)};}
    Affine hinge() const {
        V3 u=normalize({1,rise,0});
        return {u,cross(Z,u),Z,rail(shift(),1)+Y*.064f+Z*.083f};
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
        float x=(2*u-1)*half+shift();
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
        if(s==1)height+=.122f*sinf(8*u+.41f)+.026f*sinf(61*u+1)+.009f*cosf(220*u);
        if(s>=2)height+=.084f*cosf(5*u+s)+.047f*sinf(21*u+2*s);
        float tuck=.031f*sinf(44*u+s+2.4f*v)+.014f*sinf(78*u-3*v+s)+.004f*sinf(179*u+5*v);
        float bend=.047f*sinf(PI*v)+.045f*v*v*sinf(11*u+s)-.016f*v;
        if(s==1)bend+=v*(.054f*cosf(18*u-1.5f*v)+.022f*cosf(38*u+4*v));
        float wear=s==0?(.126f*expf(-sq((u-.71f)*76))+.054f*expf(-sq((u-.884f)*126))
            +.058f*expf(-sq((u-.621f)*85))+.013f*sinf(364*u)+.011f*cosf(519*u)):0;
        return {x+v*.018f*sinf(24*u+s),-height*v-slackEdge(u)*(1-v)+wear*v*v,
                bend+v*tuck*(1+gather)};
    }
    Mesh topCloth() const;
    Mesh hanging(float lo,float hi) const;
    Mesh endFold() const;
};

constexpr Loom looms[]{
    {0,3.072f,-1.025f,.917f,3.388f,.612f,.201f,.555f,madder,0x541114},
    {1,1.706f,-.981f,.734f,3.20f,0,.115f,.393f,linen,woad},
    {2,2.29f,-1.26f,1.33f,2.76f,.027f,.29f,.234f,0xf2d9af,0x893924},
    {3,2.53f,-1.31f,1.77f,3.135f,-.11f,.32f,.436f,0xd2b88b,0x385750},
    {4,2.26f,-1.23f,1.37f,2.86f,.12f,-.22f,.276f,0xb45429,0xd3a875},
    {5,2.12f,-1.27f,1.29f,2.585f,.033f,.51f,.241f,0xf8e3c9,0xac926a}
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
    if(!s){
        // Lapped strips secure the sun screen directly over the rail.
        // Let the folded edge break into unequal scallops over the
        // strongest courses of the warp. Keep the header stationary.
        for(int i=0;i<6;i++){
            auto lap=[&](float u,float t){
                float a=(i+u)/6,hem=.064f+.017f*sinf(45*a)+.015f*cosf(80*a)+.067f*sq(sinf(PI*u));
                float gather=.016f*sinf(27*u+.85f*t+i)*(.4f+.6f*sq(cosf(PI*u)));
                return point(hinge(),skirt(a,0)+V3{0,-t*hem,.011f+t*(.047f+gather)});
            };
            textile(m,60,10,lap,[&](float u,float t){return tone(cloth,.79f+.119f*sinf(17*u+i)+.066f*t);},.003f);
            vector<Knot> roll;
            for(int k=0;k<=60;k++)roll.push_back({lap(k/60.f,1),.0038f});
            geo::tube(m,roll,FABRIC,6,tone(cloth,.84f));
            for(int n=0;n<24;n++){
                float u=(n+.23f)/24;
                geo::tube(m,{{lap(u,.942f),.0014f},{lap(u,1)+Z*.005f,.0015f},
                        {lap(u+.014f,1)+Z*.005f,.0014f},{lap(u+.014f,.952f),.0011f}},ROPE,5,0xa55743);
            }
            // Pass through the doubled edge, round the rail and
            // take two turns over the standing part. Let the end
            // of the binding hang free of the working cloth.
            auto f=hinge();
            V3 pin=lap(.964f,.815f);
            vector<V3> line;
            for(int k=0;k<=144;k++){
                float t=k/144.f,a=3*TAU*t;
                line.push_back(pin+f.x*(.042f*t)+f.y*(.085f*sinf(a)+.023f)
                                  +Z*(.107f*cosf(a)-.089f));
            }
            laid(m,line,.0073f,0xba946e);
            V3 p=line.back(),q=p+f.x*.019f-f.y*.063f+Z*.029f;
            laid(m,{p,p+f.y*.023f+Z*.011f,p-f.x*.049f+Z*.016f,
                    p-f.x*.042f-f.y*.018f,p-f.x*.012f-f.y*.019f+Z*.005f,
                    p+f.x*.014f-f.y*.015f+Z*.022f,q},.0072f,0xc8a374);
            fray(m,g,q,-Y,.097f,.00183f,0xc8a374,11);
        }
    }else{
        // Double back over the stitched header. Adjacent moving
        // panels overlap this bound edge at every phase.
        textile(m,nx,5,[&](float u,float v){
            return point(hinge(),skirt(u,0)+V3{0,-.047f*v,.004f+.019f*v});
        },[&](float u,float){return tone(paint(u,1),.77f);},.004f);
    }
    return m;
}

Mesh Loom::hanging(float lo,float hi) const{
    Mesh m;
    Rng g(Seed+482+s+int(237*lo));
    {
        int nx=26;
        auto flap=[&](float u,float v){
            float phase=lo*47+s;
            float corner=powf(fabsf(2*u-1),6);
            V3 p=skirt(mix(lo,hi,u),v);
            p.x+=v*v*corner*(.5f-u)*(.012f+.011f*cosf(phase));
            p.y+=v*v*(.039f*corner*(1+.78f*cosf(phase+u*3))+.007f*cosf(23*u+phase));
            p.z+=v*corner*.022f*sinf(phase+u+v*4);
            return p;
        };
        textile(m,nx,19,flap,
            [&](float u,float v){return tone(paint(mix(lo,hi,u),1),v>.896f?.74f:1.f);},.003f);
        vector<Knot> hem;
        for(int i=0;i<=nx;i++){
            float u=i/float(nx);
            hem.push_back({flap(u,1),.0028f});
            if(g.chance(.81f))fray(m,g,hem.back().p,normalize({.1f,-1,.05f}),
                   g.range(.018f,.064f)*(1+.89f*sinf(67*lo+6*u)),.00152f,paint(mix(lo,hi,u),1),2);
        }
        geo::tube(m,hem,FABRIC,6,tone(cloth,.84f));
        for(float end:{0.f,1.f}){
            vector<Knot> seam;
            for(int j=0;j<=19;j++)seam.push_back({flap(end,j/19.f),.0036f});
            geo::tube(m,seam,FABRIC,6,tone(paint(mix(lo,hi,end),1),.71f));
        }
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


// Bend the sewn cloth from the top down. Each length of warp carries
// the next, so an inward gust also raises the hem. The folds travel
// along the rail with increasing delay towards the loose edge.
void movingHem(Market& market,const Loom& loom,Affine stall,Name label){
    const bool red=loom.s==0;
    const int nx=red?192:168,ny=red?18:16;
    constexpr int samples=160;
    constexpr float span=.05f;
    float frequency=red?.357f:.411f,phase=red?.42f:1.64f;
    Affine base=stall*loom.hinge();
    Rng g(Seed+605+loom.s);
    vector<std::array<V3,samples>> web((nx+1)*(ny+1));
    auto node=[&](int i,int j,int t)->V3&{return web[i+j*(nx+1)][t];};
    for(int i=0;i<=nx;i++){
        float u=float(i)/nx;
        float tuck=sq(cosf(PI*u*6));
        float gather=powf(tuck,4);
        float bearing=expf(-sq((u-.522f)*17));
        float corner=powf(fabsf(u*2-1),12);
        float notch=expf(-sq((u-.734f)*63))+.78f*expf(-sq((u-.875f)*110));
        float drop=red?.595f+.097f*sinf(10*u+.3f)+.055f*sinf(27*u)-.10f*notch:
                        .413f+.071f*sinf(11*u+1)+.057f*sinf(29*u);
        float course=(drop-.072f*gather-.071f*corner+.013f*cosf(85*u))/ny;
        for(int k=0;k<samples;k++){
            float a=TAU*k/samples;
            V3 p=loom.skirt(u,0);
            float arc=0;
            node(i,0,k)=p;
            for(int j=1;j<=ny;j++){
                float v=(j-.5f)/ny;
                float wave=a-7.24f*u-1.216f*v;
                float gust=.82f*sinf(wave)+.35f*sinf(2*a-13*u+1.75f*v+.54f)
                         +.19f*sinf(p.y*3+3*a-21*u-3*v);
                float flute=.29f*sinf(44*u+2.19f*v+.48f*cosf(a-2*v))+.13f*cosf(68*u-4*v);
                float curl=corner*.66f*sinf(2*a+u*5-v*3)+.41f*sinf(3*a-19*u+v*9);
                float released=saturate((v+.021f)*3.6f)*(1-.27f*gather);
                float angle=(red?-.43f:.54f)+gust*(red?1.12f:1.04f)+flute+curl*v*v;
                angle=mix(.26f+.166f*sinf(71*u),1.33f*tanhf(angle),released);
                // The lower folds face away from the traffic lane on
                // the red side. Keep the blue hem outside its brace.
                arc+=course*sinf(angle);
                float limit=arc>0?(red?.148f:.291f):(red?.525f-.403f*bearing:.063f);
                float z=arc/powf(1+sq(sq(arc/limit)),.25f);
                float dz=z-p.z;
                p.y-=sqrtf(fmaxf(.003f*course*course,course*course-dz*dz));
                p.z+=dz;
                node(i,j,k)=p;
            }
        }
    }

    // Adjacent triangles always share their three-dimensional nodes.
    // Each is carried by a sampled affine basis, including shear. The
    // thickness vector is common on both sides of every seam. Store
    // coordinates in metres so the yarn field has the right pitch.
    auto apply=[&](Mesh m,const std::array<Affine,samples>& keys){
        auto id=market.place(label,market.s.addMesh(label,std::move(m)),base);
        market.s.animate(id,keys,frequency,phase);
    };
    auto normalAt=[&](int i,int j){
        return normalize(cross(node(std::min(i+1,nx),j,0)-node(std::max(i-1,0),j,0),
                               node(i,std::min(j+1,ny),0)-node(i,std::max(j-1,0),0)));
    };
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++)for(int flip:{0,1}){
        int x=i+flip,y=j+flip,dir=flip?-1:1;
        std::array<Affine,samples> keys;
        for(int k=0;k<samples;k++){
            V3 p=node(x,y,k);
            keys[k]={(node(x+dir,y,k)-p)/span,(node(x,y+dir,k)-p)/span,-Z,p};
        }
        float u=(i+.5f)/nx,v=(j+.5f)/ny;
        float abrasion=expf(-sq((u-.737f)*38))+.75f*expf(-sq((u-.878f)*52));
        float age=.93f+.095f*cosf(13*u+v*2)+.037f*sinf(109*u+4*v);
        Tint color=red?tone(0x591116,age*(1-.264f*v*v)):loom.paint(u,1);
        V3 warp=X*span,weft=Y*span,t=Z*.0018f;
        // Carry the smooth normal at rest into the moving cloth.
        auto shade=[&](int a,int b){
            return normalize(mix(Z,normal(keys[0],normalAt(a,b)),.83f));
        };
        auto na=shade(x,y),nb=shade(x+dir,y),nc=shade(x,y+dir);
        Mesh m;
        // A narrow allowance overlaps neighbouring triangle edges
        // through the renderer's finite exposure.
        V3 a=-(X+Y)*.0011f,b=warp+X*.0022f-Y*.0011f,c=weft+Y*.0022f-X*.0011f;
        m.smooth(a+t,b+t,c+t,na,nb,nc,SAIL,color);
        m.smooth(a-t,c-t,b-t,-na,-nc,-nb,SAIL,color);
        if((!flip&&!j)||(flip&&j==ny-1))m.quad(-t,warp-t,warp+t,t,SAIL,color);
        if((!flip&&!i)||(flip&&i==nx-1))m.quad(-t,t,weft+t,weft-t,SAIL,color);
        // Sew the woven widths along a plain part of the ground.
        // Keep the two sides in the same material coordinates.
        if(x==0||x==nx||(!flip&&(red?x%32==0:x%24==12))){
            geo::tube(m,{{-t,.0031f},{weft-t,.0031f}},SAIL,7,tone(color,.75f));
            for(int k=0;k<3;k++){
                V3 p=weft*((k+.4f)/3)-t;
                geo::tube(m,{{p-X*.006f,.00088f},{p-Z*.0038f,.001f},
                    {p+X*.005f+Y*.004f,.0008f}},FABRIC,5,red?0xb86443:0xc0a488);
            }
        }
        if(red&&flip&&(j==ny-2||j==ny-3)){
            // Double row of fine warp-coloured repairs above the fray.
            for(int n=0;n<3;n++){
                V3 p=warp*((n+.05f)/3);
                geo::tube(m,{{p-t,.00082f},{p-t-Z*.0012f+X*.005f,.0011f},
                    {p-t+X*.012f,.00089f}},FABRIC,5,tone(0xa83424,g.range(.6f,1.08f)));
            }
        }
        if(flip&&j==ny-1){
            float r=.00381f-.002f*abrasion;
            geo::tube(m,{{{},r},{warp,r}},FABRIC,7,tone(color,.78f));
        }
        apply(std::move(m),keys);
    }

    // The last intact course gives way to worn groups of exposed
    // threads. Twist each group separately about its sewn upper end.
    for(int i=0;i<nx;i++){
        float u=(i+.5f)/nx;
        Tint color=red?0x5f1016:loom.paint(u,1);
        float cluster=sq(.5f+.5f*cosf(47*u+2*sinf(11*u)));
        float l=(red?.056f:.031f)*(1+cluster*1.41f)*g.range(.63f,1.21f);
        Mesh fringe;
        float wid=length(node(i+1,ny,0)-node(i,ny,0));
        int strands=red?12:6;
        for(int k=0;k<strands;k++){
            float h=(k+.5f)/strands;
            V3 root=X*((h-.5f)*wid);
            fray(fringe,g,root,normalize({.12f,-1,.053f}),l*g.range(.48f,1.15f),
                 g.range(.00112f,.00188f),tone(color,g.range(.72f,1.22f)),2);
        }
        std::array<Affine,samples> keys;
        for(int k=0;k<samples;k++){
            float a=TAU*k/samples;
            V3 p=node(i,ny,k),q=node(i+1,ny,k);
            V3 across=(q-p)/wid,b=normalize(cross(Z,across));
            Affine hem{across,b,normalize(cross(across,b)),(p+q)*.5f};
            float roll=.48f*sinf(2*a-14*u)+.24f*cosf(3*a-42*u)+(red?.56f:-.16f);
            keys[k]=hem*rotX(roll);
        }
        apply(std::move(fringe),keys);
    }
}

void Market::tent(Affine f,int station){
    const int version[]{0,1,2,3,5,4,3,4,5,2,3,5};
    int id=version[station];
    const Loom& loom=looms[id];
    if(station==1)f=f*at(.548f,0,0);
    Name name=station==0?canopy:station==1?stripe:shade;
    constexpr Tint dyes[]{WHITE,WHITE,0xebb691,0x85bdac,0xcc9e6b,0xf0854c,0xcdb09e,
                         0xe4b68e,0xebdece,0x819da3,0xdcc6a9,0x9eb4c8};
    Tint dye=dyes[station];
    float half=loom.half;
    float move=loom.shift();
    auto rail=[&](float x,float v){return loom.rail(x,v);};
    Mesh nails;
    for(int side:{0,1}){
        pole(f,rail(-half+move+.033f,side),rail(half+move-.032f,side),.050f);
        // Steps down into a shallow packed socket at the base.
        for(float sign:{-1.f,1.f}){
            float x=(half-.22f)*sign+move;
            bool inlet=side&&station==0&&sign>0;
            if(inlet)x=1.157f;
            if(station==1&&sign<0)x=-.566f;
            V3 p=rail(x,side)-Z*.097f;
            if(inlet){p.z=.393f;p.y-=.441f;}
            bool forward=station==1&&sign<0&&side;
            // Keep the brace inboard of the moving textile.
            if(forward)p.z-=.012f;
            V3 foot=p-Y*p.y;
            pole(f,foot-Y*.322f,p+Y*(forward?.108f:.045f),.061f);
            place(polework,footing[g.index(3)],f*translate(foot)*rotY(g.range(-1,2)),tone(WHITE,g.range(.72f,1)));
            if(!inlet)place(lash,bind,f*translate(p)*rotZ(atanf(loom.rise))*rotY(forward?PI:0));
            // Keep the long corner of each entrance stall in the air
            // on a triangulated outrigger so no post cuts across the view.
            float dir=((side&&station==0)||(station==1&&sign<0))?sign:-sign;
            float reach=inlet?2.53f:station==1&&sign<0?.982f:.56f;
            if(!(side&&station<2&&sign*x>1.f)){
                V3 lower=p-Y*(inlet?.456f:forward?1.605f:.48f*reach+.154f)+Z*(forward?-.071f:.082f);
                V3 upper=rail(x+dir*reach,side)-Y*.028f;
                pole(f,lower,upper,.034f);
                place(lash,crossTie,f*translate(lower-Z*(forward?-.071f:.082f))*scale({1,1,1.34f}));
                place(lash,edgeTie,f*translate(upper+Y*.006f)*rotZ(-.5f*PI)*scale({1.34f,1,1}));
                peg(nails,upper,Z,.127f);
                if(inlet){
                    pole(f,p-Y*.56f,rail(x,1)-Y*.407f,.038f);
                    V3 lower=p-Y*.14f+Z*.041f;
                    V3 end=rail(half+move-.109f,side)-Y*.081f-Z*.097f;
                    pole(f,lower,end,.045f);
                    place(lash,crossTie,f*translate(p-Y*.139f));
                    place(lash,crossTie,f*translate(end)*rotX(PI*.5f));
                    peg(nails,end,Z,.139f,.013f);
                    place(lash,crossTie,f*translate(p-Y*.535f));
                    place(lash,bind,f*translate(rail(x,1)-Z*.093f)*rotZ(atanf(loom.rise)));
                }
            }
        }
        for(int j=0;j<=6;j++){
            float x=(half-.081f)*(2*j/6.f-1)+move;
            V3 p=rail(x,side);
            place(lash,edgeTie,f*translate(p)*rotZ(-PI*.5f+atanf(loom.rise)));
            geo::tube(nails,{{p-Z*.053f,.0065f},{p+Y*.053f-Z*.048f,.007f},
                      {p+Y*.074f,.007f},{p+Y*.066f+Z*.084f,.006f},
                      {p-Y*.031f+Z*.051f,.006f},{p-Y*.05f,.0059f}},ROPE,7,0xc5ab8a);
        }
    }
    for(float u:{-1.f,1.f}){
        float x=u*(half-.112f)+move;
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
        if(station>=2){
            constexpr float joins[]={0,.116f,.271f,.378f,.503f,.692f,.809f,.935f,1};
            for(int i=0;i<8;i++)
                strips[id].push_back(s.addMesh(name,loom.hanging(joins[i],joins[i+1])));
        }
        edge[id]=s.addMesh(name,loom.endFold());
    }
    place(name,roofSkin[id],f,dye);
    place(name,edge[id],f,dye);
    float direction=dot(f.z,{-.47f,0,-.88f});
    if(station<2)movingHem(*this,loom,f,name);
    for(int i=0;i<int(strips[id].size());i++){
        auto loose=place(name,strips[id][i],f*loom.hinge()*rotX(-.175f*direction),dye);
        wind(s,loose,station*1.79f+.63f+.83f*i,.465f+.024f*(station%4),
             .262f+.063f*cosf(2*i+station));
    }
    if(station==0){
        // A sloping screen gathered to the centre upright with a
        // breast-high cord. The free return trails into the stall.
        V3 base=rail(1.157f,1)-Z*.097f;
        place(lash,crossTie,f*at(1.157f,1.642f,.393f));
        V3 a=base-Y*.399f-Z*.15f,b=rail(1.157f,0)-Y*.399f;
        pole(f,a,b,.042f);
        Mesh boot;
        serve(boot,a-Z*.035f,Z,.047f,.009f,5);
        geo::post(boot,a-Z*.011f,a+Z*.006f,.043f,.04f,LEATHER,24,.003f,0x99795f);
        laid(boot,{a+Z*.004f+X*.031f,a+Z*.012f-X*.012f,a-Y*.032f+Z*.01f,
                   a-Y*.061f-Z*.022f,a-Y*.131f-Z*.047f},.007f);
        add(lash,std::move(boot),f);
        for(auto p:{a,b}){
            pole(f,p-Y*.066f,p+Y*.439f,.032f);
            place(lash,crossTie,f*translate(p)*rotX(.5f*PI));
            place(lash,edgeTie,f*translate(p+Y*.449f)*rotZ(-PI*.5f));
        }
        place(lash,bind,f*at(1.157f,a.y,.393f)*rotY(-PI*.5f));
        Mesh panel;
        auto fall=[&](float u,float v){
            V3 p=mix(a,b,.341f+.659f*u);
            float waisted=expf(-sq((v-.865f)*8));
            float bend=1.8f*sinf(6*u+5*v)*v+4.3f*v+1.7f*sinf(4*v);
            float crease=.059f*sinf(33*u+bend)+.028f*sinf(71*u-3*v)+.018f*sinf(19*u-6*v);
            float gather=saturate(1.37f*v);
            float curving=1-.89f*gather*gather*(3-2*gather);
            p.x+=-.011f+(.009f+crease)*(1-.55f*waisted)-.032f*v-.073f*sinf(5*v+u*2)*sinf(PI*v);
            p.z=mix(p.z,.26f,1-curving)+.032f*sinf(24*u-9*v)*v;
            p.y=mix(p.y,1.391f+.072f*cosf(8*u),v)-.146f*sinf(PI*u)*sinf(PI*v);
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
        V3 nip{1.225f,1.647f,.378f};
        serve(panel,nip,Z,.022f,.0072f,3);
        for(float d:{-1.f,1.f}){
            V3 end=nip+V3{.025f,-.183f-.032f*d,.043f*d};
            laid(panel,{nip-Z*.026f,nip+X*.023f,nip+X*.039f-Y*.058f,end},.0083f);
            fray(panel,g,end,normalize({-.13f,-1,.26f*d}),.091f,.0019f,0xc29f79,19);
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
        float edge=saturate((sqrtf(sq(x)+sq(.665f*(v-.28f)))-.176f)*6);
        float ridge=sq(.5f+.5f*cosf(54*u+5*v*cosf(u*9)));
        return V3{x+.026f*t*cosf(6*u),.009f+edge*(.012f*ridge+.004f*cosf(23*u)*cosf(12*v))
                    -.046f*(1-cosf(angle))-l,
                    std::min((v-.48f)*1.32f,0.f)-.02f+.046f*sinf(angle)+
                    .032f*t*t+(wrinkle*(.5f+1.34f*t)+.022f*ridge)*sinf(angle)};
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

// Cast loaf-shaped weights with a flat seat and worn shoulders. A
// punched badge with shell, flippers and nose marks the top. The
// deeper notches opposite distinguish the pieces by touch.
Mesh measures(){
    Mesh m;
    for(int j=0;j<5;j++){
        V3 p=j==0?V3{.3049f,.1885f,.029f}:V3{.135f+(j-1)*.077f,0,.253f+.018f*cosf(j)};
        float r=.044f-.0057f*j;
        auto at=translate(p)*rotY(.48f*sinf(j*7))*scale(r);
        Mesh lump;
        auto skin=[&](int i,int k) {
            constexpr float radius[]{.801f,.881f,.935f,.985f,1,.986f,.963f,.907f,.841f,.785f,.74f,.68f};
            constexpr float h[]{0,.008f,.046f,.113f,.31f,.47f,.698f,.817f,.891f,.915f,.921f,.925f};
            float a=TAU*i/72;
            auto shoulder=[&](float x){return copysignf(powf(fabsf(x),j==2?.59f:j==4?.86f:.284f),x);};
            float wear=.014f*sinf(5*a+j)+.009f*cosf(13*a+k*.83f);
            float nick=0;
            for(int n=0;n<5-j;n++)nick+=.092f*expf(-sq((i-14-2*n)*1.7f)-sq((k-8)*.57f));
            float width=.73f+.27f*radius[k]+wear-nick-.041f*h[k]-.063f*(k>=10);
            return V3{shoulder(cosf(a))*width,(h[k]+.15f*wear*(k>0)-.37f*nick)*.88f,
                      shoulder(sinf(a))*.79f*width};
        };
        for(int i=0;i<72;i++){
            lump.tri({},skin(i,0),skin(i+1,0),BRONZE,0x786869);
            for(int k=0;k<11;k++){
                V3 a=skin(i,k),b=skin(i,k+1),c=skin(i+1,k+1),d=skin(i+1,k);
                auto norm=[&](int x,int z){
                    return normalize(cross(skin(x,std::min(z+1,11))-skin(x,std::max(z-1,0)),skin(x+1,z)-skin(x-1,z)));
                };
                auto na=norm(i,k),nb=norm(i,k+1),nc=norm(i+1,k+1),nd=norm(i+1,k);
                Tint t=k==7||k==8?0xad946e:k<3?0x544c46:0x877b6a;
                if(sinf(i*.52f+2*j+k*.51f)>.67f)t=0x446361;
                lump.smooth(a,b,c,na,nb,nc,BRONZE,t);
                lump.smooth(a,c,d,na,nc,nd,BRONZE,t);
            }
            lump.tri(Y*.819f,skin(i+1,11),skin(i,11),BRONZE,0x9d9280);
        }
        V3 centre{-.083f+.059f*j,.817f,-.053f};
        if(j==0){
        ring(lump,centre,Y,.425f,.018f,BRONZE,0x574b46);
        for(float s:{-1.f,1.f})for(float t:{-1.f,1.f})
            geo::tube(lump,{{centre+V3{.141f*s,0,.126f*t},.034f},
                 {centre+V3{.263f*s,0,.19f*t},.069f},{centre+V3{.304f*s,0,.229f*t},.029f}},BRONZE,10,0xdeb873);
        geo::ellipsoid(lump,centre,{.212f,.063f,.294f},BRONZE,24,10,0xffdd99);
        geo::ellipsoid(lump,centre-Z*.322f,{.065f,.043f,.074f},BRONZE,14,8,0xffdd99);
        for(float x:{-.155f,0.f,.155f})
            geo::tube(lump,{{centre+V3{-.18f,.02f,x},.012f},{centre+V3{0,.066f,x},.018f},
                            {centre+V3{.18f,.02f,x},.011f}},BRONZE,8,0x674b34);
        }else{
            // Fraction marks and a single leaf on the smaller pieces.
            for(int i=0;i<5-j;i++){
                V3 q{(i-(4-j)*.5f)*.275f,.817f,.382f+.018f*cosf(i+j)};
                ring(lump,q,Y,.084f,.027f,BRONZE,0x654423);
                geo::ellipsoid(lump,q,{.062f,.012f,.07f},BRONZE,10,5,0x2a2723);
            }
            V3 start=centre-X*.44f-Z*.118f;
            for(float d:{-1.f,1.f}){
                vector<Knot> leaf;
                for(int k=0;k<=14;k++){
                    float t=k/14.f;
                    leaf.push_back({start+X*(t*.85f)+Z*(.123f*t+d*.199f*sinf(PI*t)),.026f});
                }
                geo::tube(lump,leaf,BRONZE,8,0xb59255);
            }
            geo::tube(lump,{{start,.035f},{start+X*.888f+Z*.131f,.018f}},BRONZE,9,0xb08b4f);
        }
        geo::append(m,lump,at*scale({1,.69f+.092f*(j%3),j==1?.816f:j==3?.649f:1}),INHERIT,
                    j==2?0x8eabb3:j%2?0x9d916a:0xcaa981);
    }
    return m;
}

// A pitted pole and an uneven pointed blossom scar. The shorter
// ridges run into the pinching around the hollow left by the stem.
Mesh cured(int style){
    Mesh m;
    constexpr int n=64,rows=30;
    float phase=2.27f*style;
    auto sample=[&](int i,int j){
        float a=TAU*i/n,b=(j-.5f*rows)*PI/rows;
        float t=sinf(b),h=cosf(b);
        float pinch=sq(sinf(5*a+phase+2*t+.55f*cosf(4*a+3*t)));
        float ridge=.019f*pinch*pinch*expf(-sq((t-.31f*sinf(a*3))/.48f));
        float r=.0117f*h*(1-.062f*t+.016f*cosf(3*a+phase)-ridge+.009f*cosf(a*9-4*t+style));
        float pit=.0033f*expf(-sq(h/.219f))*(t>0);
        float y=(.0144f+.00127f*sinf(phase))*t-pit+.00034f*cosf(a*2+phase)*h*h;
        return V3{r*cosf(a)+.0011f*t*t,y,r*sinf(a)*.96f};
    };
    auto norm=[&](int i,int j){
        if(j<=0||j>=rows)return j?Y:-Y;
        return normalize(cross(sample(i,j+1)-sample(i,j-1),sample(i+1,j)-sample(i-1,j)));
    };
    Tint skin[]{0x161528,0x4b811d,0x201a36,0x385e15,0x281d39};
    for(int i=0;i<n;i++)for(int j=0;j<rows;j++){
        auto a=sample(i,j),b=sample(i,j+1),c=sample(i+1,j+1),d=sample(i+1,j);
        auto na=norm(i,j),nb=norm(i,j+1),nc=norm(i+1,j+1),nd=norm(i+1,j);
        Tint t=j==rows-1?0x2f251a:tone(skin[style],.89f+.094f*cosf(.31f*i+.45f*j+phase));
        if(j<rows-1)m.smooth(a,b,c,na,nb,nc,RIND,t);
        if(j)m.smooth(a,c,d,na,nc,nd,RIND,t);
    }
    for(int k=0;k<2+style;k++){
        vector<Knot> scar;
        int base=(k*25+style*11)%n;
        for(int j=0;j<7;j++){
            float t=j/6.f;
            scar.push_back({sample(base,3+2*k+j),.000014f+.000059f*sinf(PI*t)});
        }
        geo::tube(m,scar,PIGMENT,4,tone(skin[style],.42f));
    }
    if(style==3||style==2){
        V3 p=sample(0,rows);
        geo::tube(m,{{p,.00121f},{p+Y*.0032f,.00093f},{p+V3{.0023f,.0074f,0},.00076f},
                     {p+V3{.0039f,.0091f,0},.00063f}},WOOD,9,0x796d36);
    }
    return m;
}

void oliveHeap(Market& market,Affine f){
    // Set each olive in the gaps between the previous ones, starting
    // against the rising bowl of the bronze scale.
    Rng g(Seed+709);
    struct Seat {V3 p;float r;};
    vector<Seat> stack;
    for(int i=0;i<72;i++){
        float factor=g.range(.85f,1.044f),r=.0122f*factor,score=1;
        V3 best{};
        float tilt=g.range(.66f,2.1f);
        for(int trial=0;trial<38;trial++){
            float d=.086f*sqrtf(g.unit());
            V3 p=rotY(g.range(0,TAU)).z*d;
            p.y=.003f+(.0106f+.003f*sq(cosf(tilt)))*factor+.015f*sq(d/.086f);
            for(auto seat:stack){
                float h=sq(r+seat.r)-sq(p.x-seat.p.x)-sq(p.z-seat.p.z);
                if(h>0)p.y=fmaxf(p.y,seat.p.y+sqrtf(h));
            }
            float cost=p.y+.018f*sq(d/.086f);
            if(cost<score){score=cost;best=p;}
        }
        stack.push_back({best,r});
        auto pose=translate(best+V3{-.3049f,.20093f,.029f})*rotY(g.range(0,TAU))*rotZ(tilt)*rotY(g.range(0,TAU));
        market.place("market.olives",market.fruit[g.index(5)],f*pose*scale(factor));
    }
}

// Flatten a risen loaf on the stone. The two slashes re-open with
// raised lips and a broken inner surface. Colour comes from how much
// the crumb opens or the crust catches at the edge of the oven.
Mesh loaf(int batch){
    Mesh m;
    Rng g(Seed+609+batch);
    constexpr int n=144,rows=72;
    float shift=1.71f*batch;
    struct Crust {V3 p;float split,brown;};
    auto skin=[&](int i,int j){
        float a=TAU*i/n,t=j/float(rows),v=1-t;
        float radius= .121f*(1-.136f*expf(-sq(16*t)))*cosf(t*PI*.5f);
        float r=radius*(1+.033f*sinf(a*5+shift)+.026f*cosf(3*a)+.013f*cosf(9*a+shift));
        float x=r*cosf(a)*(batch==2?1.247f:1);
        float z=r*sinf(a)*(.916f-.134f*batch);
        float h=(batch==2?.061f:.070f+.008f*batch)*powf(sinf(t*PI*.5f),.74f);
        float rough=.54f*sinf(263*x+84*z+shift)+.31f*sinf(413*z-137*x)+.19f*cosf(623*x-517*z);
        float dent=.0013f*rough+.002f*sinf(93*x+shift)*sinf(74*z-3*x);
        float gap=0,ear=0;
        for(float s:{-1.f,0.f,1.f}){
            if(!s&&batch<2)continue;
            float slash=z-.17f*x+s*(.024f-.007f*cosf(18*x+shift))+.0022f*rough;
            if(batch==1&&s<0)slash=x+.22f*z+.0022f*rough;
            if(batch==2)slash=x-.58f*z+.062f*s+.0023f*rough;
            float length=batch==2?saturate((.061f-fabsf(z))*43):
                         saturate((.087f+.011f*s*x-.004f*batch-fabsf(x))*30);
            float q=slash/(.0066f+.0022f*cosf(46*x+s+shift));
            gap+=length*expf(-sq(q));
            ear+=length*expf(-sq((q-1.21f*(s?s:1.f))/.53f));
        }
        float brown=saturate(1.08f-2.35f*t+.087f*rough+.125f*sinf(61*x-71*z));
        h+=saturate(8*t)*(.0054f*ear-.014f*gap+dent-.005f*v*sq(sinf(32*x+21*z+shift)));
        if(j==0)h=0;
        return Crust{{x,h,z},gap,brown};
    };
    auto norm=[&](int i,int j){
        if(j==rows)return Y;
        return normalize(cross(skin(i,j+1).p-skin(i,std::max(0,j-1)).p,skin(i+1,j).p-skin(i-1,j).p));
    };
    Mesh sesame;
    geo::lathe(sesame,{},{{-.00265f,.00018f},{-.00237f,.00059f},{-.0015f,.00087f},
               {-.00061f,.001f},{.0006f,.00084f},{.00164f,.00053f},{.0025f,.000081f}},DRY_CLAY,10);
    for(int i=0;i<n;i++){
        m.tri({},skin(i,0).p,skin(i+1,0).p,OCHRE,0x77371b);
        for(int j=0;j<rows;j++){
            auto a=skin(i,j),b=skin(i,j+1),c=skin(i+1,j+1),d=skin(i+1,j);
            float gap=(a.split+b.split+c.split+d.split)*.25f;
            float brown=(a.brown+b.brown+c.brown+d.brown)*.25f;
            V3 color=mix(untint(0xe89f56),untint(0x793a13),brown);
            color=mix(color,untint(0xffeda5),gap);
            auto na=norm(i,j),nb=norm(i,j+1),nc=norm(i+1,j+1),nd=norm(i+1,j);
            Tint t=tint(color*g.range(.91f,1.043f));
            if(j<rows-1)m.smooth(a.p,b.p,c.p,na,nb,nc,OCHRE,t);
            m.smooth(a.p,c.p,d.p,na,nc,nd,OCHRE,t);
            V3 seed=(a.p+b.p+c.p+d.p)*.25f;
            V3 up=normalize(na+nb+nc+nd);
            if(j>14&&j<65&&gap<.23f&&g.chance(batch==2?.004f:batch==1?.016f:.026f)){
                V3 axis=normalize(cross(up,rotY(g.range(0,TAU)).z));
                geo::append(m,sesame,frame(seed+up*.00042f,axis,up)*scale({1,g.range(.81f,1.011f),.72f}),
                            INHERIT,tone(0xffe6ba,g.range(.78f,1.06f)));
            }else if(gap>.56f&&g.chance(.22f)){
                float r=g.range(.00052f,.00168f);
                geo::ellipsoid(m,seed,{r,r*.83f,r*.61f},OCHRE,7,5,0xffefbe);
            }
        }
    }
    return m;
}
// Footed table amphorae, kept apart from the pointed stoppered
// transport jars. A rolled rim seats the flange under the lid. The
// broad pot has a lower shoulder and a much shorter neck.
Mesh domestic(int style){
    Mesh m;
    constexpr int n=288;
    constexpr geo::Ring outer[]={{.001f,.072f},{0,.092f},{.004f,.098f},{.014f,.098f},
        {.021f,.091f},{.023f,.078f},{.031f,.072f},{.044f,.074f},{.064f,.087f},
        {.103f,.117f},{.162f,.149f},{.209f,.171f},{.267f,.185f},{.312f,.189f},
        {.335f,.187f},{.373f,.175f},{.402f,.157f},{.425f,.132f},{.441f,.106f},
        {.454f,.078f},{.462f,.072f},{.466f,.074f},{.469f,.074f},{.473f,.069f},
        {.491f,.065f},{.528f,.064f},{.558f,.066f},{.565f,.071f},{.568f,.082f},
        {.571f,.088f},{.579f,.093f},{.590f,.093f},{.594f,.089f},{.595f,.084f},
        {.595f,.073f},{.592f,.067f},{.586f,.064f}};
    auto profile=[&](int k){
        auto [y,r]=outer[k];
        if(style){
            r*=1.03f+.29f*saturate((y-.382f)/.112f);
            y=.808f*y-.047f*saturate((y-.469f)/.097f);
        }
        return geo::Ring{y,r};
    };
    auto chip=[&](float a,float q){
        return saturate(1-sq(sinf(a*3+.6f*style)/.18f)-sq((q-32)/2.91f))+
               saturate(1-sq(sinf(a*4+.742f)/.11f)-sq((q-3)/1.74f));
    };
    auto surface=[&](float j,float fraction,bool inside=false){
        int k=std::min(int(fraction),int(std::size(outer))-2);
        float t=fraction-k,a=TAU*j/n;
        auto [y0,r0]=profile(k);
        auto [y1,r1]=profile(k+1);
        float y=mix(y0,y1,t);
        float r=mix(r0,r1,t)+.00052f*sinf(6*a+4*y)+.00054f*cosf(240*y);
        if(inside)r-=.0095f;
        else{
            float c=chip(a,fraction);
            r-=.0037f*c;
            y-=fraction>28?.0025f*c:0.f;
        }
        y+=.00128f*cosf(3*a+3.8f*y)*saturate(5*y);
        return V3{r*cosf(a)+.0023f*sinf(13*y),y,r*sinf(a)*(.997f+.007f*sinf(22*y))};
    };
    // Sweep narrow slip bands into the shoulders and a chain of
    // dark ivy leaves around the middle. Wheel chatter cuts the
    // band at the high spots of the pot.
    Tint black=style?0x271d1f:0x181621,clay=style?0xe5a26d:0xb27865;
    Rng r(Seed+4938+style);
    vector<float> rings;
    for(int j=0;j<36;j++){
        int steps=j>=9&&j<=18?7:j>19&&j<29?4:1;
        for(int k=0;k<steps;k++)rings.push_back(j+k/float(steps));
    }
    rings.push_back(36);
    for(int i=0;i<n;i++){
        float a=TAU*(i+.5f)/n;
        m.tri({},surface(i,0),surface(i+1,0),TERRACOTTA,0x996347);
        auto norm=[&](int i,float k){
            float d=int(k)==k?.025f:.05f;
            return normalize(cross(surface(i,fminf(k+d,36))-surface(i,fmaxf(k-d,0)),
                                   surface(i+1,k)-surface(i-1,k)));
        };
        for(size_t j=1;j<rings.size();j++){
            float lo=rings[j-1],hi=rings[j],q=.5f*(lo+hi);
            bool band=q<6||(q>8&&q<9.3f)||(q>9.52f&&q<9.84f)||
                      (q>11.41f&&q<11.79f)||(q>12&&q<12.35f)||(q>15&&q<15.36f)||
                      (q>15.61f&&q<15.99f)||(q>18.31f&&q<19.9f)||(q>20&&q<24)||q>27;
            if(!style&&(q>24&&q<27))band=cosf(22*a)>.01f;
            float patch=.46f*sinf(a*3+q*.18f)+.28f*cosf(a*7-q*.37f+style)+.19f*cosf(2*a-q*.64f);
            float rubbed=expf(-sq(sinf(a-.29f)/.243f)-sq((q-25)/4.f));
            bool worn=chip(a,q)>.03f||(band&&r.chance(.0012f+.007f*sq(saturate(2*patch))+.013f*(q>31)+.25f*rubbed));
            Tint t=tone(worn?0xb98c6d:band?black:clay,(.878f+.27f*patch)*r.range(.918f,1.047f));
            auto a0=surface(i,lo),b=surface(i,hi),c=surface(i+1,hi),d=surface(i+1,lo);
            auto na=norm(i,lo),nb=norm(i,hi),nc=norm(i+1,hi),nd=norm(i+1,lo);
            m.smooth(a0,b,c,na,nb,nc,CERAMIC,t);
            m.smooth(a0,c,d,na,nc,nd,CERAMIC,t);
        }
        auto interior=[&](int i,int j){return j==27?surface(i,36):surface(i,j,true);};
        for(int k=27;k>7;k--)
            m.quad(interior(i,k),interior(i,k-1),interior(i+1,k-1),interior(i+1,k),TERRACOTTA,0x76533a);
        m.tri(Y*profile(7).height,interior(i+1,7),interior(i,7),TERRACOTTA,0x815237);
    }
    // Hand-trailed slip follows continuous arcs over the thrown surface.
    int count=style?14:18;
    auto paint=[&](float u,float h){
        return surface(n*u/count,h)+.00033f*V3{cosf(TAU*u/count),0,sinf(TAU*u/count)};
    };
    vector<Knot> vine;
    for(int k=0;k<=count*32;k++){
        float u=k/32.f;
        vine.push_back({paint(u,13.56f+.36f*sinf(TAU*u)),.0021f+.00051f*sinf(u*8)});
    }
    geo::tube(m,vine,CERAMIC,7,black);
    for(int k=0;k<2*count;k++){
        float s=k%2?-1:1;
        auto leaf=[&](float u,float v){
            return paint(k*.5f+.22f*v+(u-.5f)*(.279f*sinf(v*PI)+.01f),13.56f+s*1.23f*v);
        };
        textile(m,6,16,leaf,[&](float,float){return tone(black,1.28f);},.00038f,CERAMIC);
    }
    for(float s:{-1.f,1.f}){
        V3 root{s*profile(16).radius,.5f*(profile(16).height+profile(17).height),0};
        V3 neck{s*profile(26).radius,profile(26).height,0};
        vector<Knot> handle;
        for(int i=0;i<=24;i++){
            float u=i/24.f;
            V3 p=mix(root,neck,u);
            p.x+=s*(.074f*sinf(PI*u)+.021f*sq(sinf(PI*u))*(2*u-1));
            p.y+=.027f*sinf(PI*u)*(2*u-1);
            handle.push_back({p,.014f+.011f*powf(fabsf(2*u-1),4)});
        }
        geo::tube(m,handle,CERAMIC,20,black);
        for(auto p:{root,neck})geo::ellipsoid(m,p,{.019f,.026f,.025f},CERAMIC,20,12,tone(black,1.46f));
    }
    float height=profile(34).height;
    Mesh lid;
    geo::lathe(lid,{},{{-.013f,.054f},{-.013f,.061f},{0,.063f},{.001f,.084f},{.004f,.09f},
            {.009f,.091f},{.016f,.083f},{.026f,.061f},{.036f,.033f},{.04f,.014f},
            {.048f,.011f},{.052f,.014f},{.055f,.022f},{.062f,.023f},{.067f,.019f},
            {.068f,.009f}},CERAMIC,72,style?black:clay);
    ring(lid,Y*.008f,Y,.09f,.0028f,CERAMIC,style?clay:black);
    ring(lid,Y*.025f,Y,.061f,.0036f,CERAMIC,style?clay:black);
    geo::append(m,lid,at(0,height,0)*scale({style?1.318f:1,1,style?1.318f:1}));
    return m;
}

Mesh folded(int pattern,bool tied=false){
    Mesh m;
    Rng r(Seed+441+pattern);
    float phase=pattern*2.326f;
    // An accordion of cloth, eight layers and seven continuous
    // turns. Fuller edges, with the centre crushed under the load.
    auto pleat=[&](float u,float v){
        float l=v*8;
        int k=std::min(7,int(l));
        float t=l-k,s=k%2?-1.f:1.f;
        float z=.176f*(2*t-1)*s;
        float y=.005f+.01f*k;
        if(t>.948f&&k<7){
            float a=(t-.948f)*PI/.104f;
            z=s*(.157696f+.008f*sinf(a));
            y+=.005f*(1-cosf(a));
        }else if(t<.052f&&k>0){
            float a=(.052f-t)*PI/.104f;
            z=-s*(.157696f+.008f*sinf(a));
            y-=.005f*(1-cosf(a));
        }
        float edge=sq(2*u-1);
        float x=(.371f+.014f*sinf(phase))*(u-.5f)+.005f*cosf(12*v+7*u+phase);
        float dent=tied?expf(-sq((x+.098f)/.018f))+expf(-sq((x-.052f)/.018f)):0;
        z+=.011f*cosf(7*u+5*v+phase)+.0036f*cosf(18*u-6*v-phase)
          +.004f*cosf(9*u+18*v+phase)+.009f*edge*sinf(phase);
        float sag=(pattern%2?.0067f:.0033f)*edge*sq(v);
        float swell=.0033f*sinf(12*u+8*z+phase)+.0011f*cosf(26*u+11*z+v*2);
        float lift=.006f*sq(v)*expf(-sq((u-.271f-.14f*cosf(phase))/.12f))*sinf(19*z+phase);
        // The cart lines run parallel to local Z across the last
        // length. Suppress ripples inside their channels, retain a
        // curled edge and raised shoulder on either side.
        float shoulder=tied?.005f*(expf(-sq((x+.098f)/.046f))+expf(-sq((x-.052f)/.046f))):0;
        y+=v*(shoulder-sag+swell)+lift;
        y=mix(y,.005f+.00805f*k+.0006f*(1-sq(z/.175f)),dent*sq(v));
        return V3{x,y,z};
    };
    textile(m,60,224,pleat,[&](float u,float v){
        float x=fabsf(u-.5f);
        float edge=.379f+.031f*cosf(phase);
        return tone(fabsf(x-edge)<.027f||(pattern==2&&fabsf(x-.311f)<.01f)?0x784d39:linen,
                    .923f+.063f*cosf(17*v+phase));
    },.00925f,FABRIC);
    for(float u:{0.f,1.f}){
        vector<Knot> selvedge;
        for(int j=0;j<=224;j++)selvedge.push_back({pleat(u,j/224.f),.0048f});
        geo::tube(m,selvedge,FABRIC,7,tone(linen,.79f));
    }
    for(int i=0;i<=30;i++)fray(m,r,pleat(i/30.f,1),normalize({.02f,-.43f,-1}),.029f,.0012f,linen,2);
    return m;
}

// A soft packet under three continuous ligatures. The sewing and
// cords use the same gather function as the cloth under them.
Mesh packed(int style){
    Mesh m;
    Tint dye=style?0xb89376:0xceaf80;
    auto surface=[&](V3 v){
        auto f=[](float a){return sq(sq(sq(a)));};
        V3 p=v/powf(f(v.x)+f(v.y)+f(v.z),.125f);
        float u=v.x,w=v.z;
        float gather=expf(-sq((u+.49f+.068f*style)/.069f))+expf(-sq((u-.47f)/.067f));
        float pinch=expf(-sq(w/.09f));
        float wrinkle=.006f*sinf(u*13+p.y*3+w+style)*cosf(w*7+p.y)+.004f*cosf(15*w+p.x*6+style);
        float fold=.194f+.201f*w+.123f*cosf(5*w+style);
        float pleat=(.013f*expf(-sq((p.y-fold)/.24f))-.011f*expf(-sq((p.y+fold+.14f)/.13f))
                     +.003f*cosf(15*p.y+7*w-4*u+style))*sq(p.x)*sq(p.x);
        return V3{p.x*(.278f+pleat-.017f*pinch+.54f*wrinkle),
                .153f+p.y*(.154f-.014f*gather-.014f*pinch+wrinkle*(.64f+.36f*p.y)),
                p.z*(.197f-.016f*gather+.76f*wrinkle)+.005f*sinf(p.y*4)};
    };
    for(auto a:{X,Y,Z})for(float side:{-1.f,1.f}){
        V3 b{a.z,a.x,a.y},c=cross(a,b);
        auto pos=[&](int i,int j){return surface(a*side+b*(i/32.f-1)+c*(j/32.f-1));};
        auto normal=[&](int i,int j){
            return normalize(cross(pos(i+1,j)-pos(i-1,j),pos(i,j+1)-pos(i,j-1)))*side;
        };
        for(int i=0;i<64;i++)for(int j=0;j<64;j++){
            auto u=pos(i,j),v=pos(i+1,j),w=pos(i+1,j+1),q=pos(i,j+1);
            auto nu=normal(i,j),nv=normal(i+1,j),nw=normal(i+1,j+1),nq=normal(i,j+1);
            if(side<0){std::swap(v,q);std::swap(nv,nq);}
            float shade=.92f+.037f*cosf(.16f*i+.31f*j)+.033f*sinf(.21f*j);
            m.smooth(u,v,w,nu,nv,nw,FABRIC,tone(dye,shade));
            m.smooth(u,w,q,nu,nw,nq,FABRIC,tone(dye,shade));
        }
    }
    for(float end:{-1.f,1.f}){
        vector<Knot> welt;
        auto lip=[&](float t,float offset){
            return surface({end,.11f*sinf(3*t)+offset,t})+X*(.002f*end);
        };
        for(int k=0;k<=80;k++)welt.push_back({lip(k/40.f-1,0),.0052f});
        geo::tube(m,welt,FABRIC,8,tone(dye,.69f));
        for(int k=0;k<25;k++){
            float t=(k+.32f)/12.5f-1;
            geo::tube(m,{{lip(t,-.059f)-X*(.004f*end),.0014f},
                 {lip(t,-.022f)+X*(.005f*end),.0017f},
                 {lip(t+.023f,.03f)+X*(.005f*end),.0015f},
                 {lip(t+.025f,.075f)-X*(.003f*end),.0014f}},ROPE,5,0xf1d090);
        }
    }
    for(int k=0;k<3;k++){
        V3 center=X*(k==0?-.49f-.068f*style:k==1?.47f:0);
        V3 side=k==2?X:Z;
        vector<V3> line;
        for(int i=0;i<=256;i++){
            float a=TAU*i/256;
            V3 d=Y*cosf(a)+side*sinf(a);
            float r=fmaxf(fabsf(cosf(a)),fabsf(sinf(a)));
            line.push_back(surface(center+d/r)+d*(k==2?.0086f:.0048f));
        }
        laid(m,line,.007f,k==2?0xedcc91:0xbc975f);
        auto p=line[64];
        serve(m,p,Y,.008f,.0034f,3);
        laid(m,{p,p+side*.019f,p+side*.022f-Y*.041f,p+side*.016f-Y*.074f},.0055f);
    }
    return m;
}

Mesh onion(int variant){
    Mesh m;
    float phase=1.93f*variant;
    // Broad root plate, plump shoulders and the narrowing, hollow
    // dried neck are one continuous skin. Delaminated scales roll
    // off its surface. Slice ends stay different lengths.
    constexpr geo::Ring rows[]={{-.032f,.006f},{-.0315f,.013f},{-.027f,.022f},{-.019f,.031f},
         {-.009f,.037f},{0,.039f},{.009f,.038f},{.016f,.035f},{.022f,.031f},
         {.027f,.025f},{.031f,.018f},{.035f,.013f},{.038f,.009f},{.042f,.0078f},
         {.044f,.0073f},{.049f,.0084f}};
    auto skin=[&](float a,float q,float extra=0.f){
        int k=std::min(14,int(q));
        float y=mix(rows[k].height,rows[k+1].height,q-k);
        float t=saturate((q-9)/6);
        float l=q-k;
        float ra=rows[k].radius,rb=rows[k+1].radius;
        float da=(rb-rows[std::max(k-1,0)].radius)*.5f;
        float db=(rows[std::min(k+2,15)].radius-ra)*.5f;
        float r=mix(ra,rb,l*l*(3-2*l))+l*(1-l)*(da*(1-l)-db*l);
        float rib=cosf(11*a+q*.134f);
        r=r*(1+.019f*cosf(3*a+phase)+(.008f+.135f*t*t)*rib)+extra;
        return V3{r*cosf(a)+.008f*t*t*cosf(phase),
          y*(.987f+.072f*sinf(phase))+.00069f*cosf(2*a+phase)+sq(t)*(.0028f*sinf(3*a+phase)+.0013f*rib),
          r*sinf(a)+.004f*t*t*sinf(phase)};
    };
    constexpr Tint colour[]{0xb66331,0xffbe85,0xa13a20,0xdaa951,0x9d4725};
    constexpr Tint straw[]{0xdca76f,0xffcc77,0xbf7247,0xeeb059,0xbe8455};
    for(int i=0;i<80;i++){
        float a=TAU*i/80,b=TAU*(i+1)/80;
        m.tri(-.032f*Y,skin(a,0),skin(b,0),PIGMENT,0x714322);
        for(float j=0;j<15;j+=.5f){
            Tint t=tone(colour[variant],.842f+.145f*cosf(7*a+phase)+.131f*cosf(2*a+.16f*j));
            auto norm=[&](float w,float q){
                return normalize(cross(skin(w,q+.1f)-skin(w,fmaxf(0,q-.1f)),
                                       skin(w+.07f,q)-skin(w-.07f,q)));
            };
            float next=j+.5f;
            V3 pa=skin(a,j),pb=skin(a,next),pc=skin(b,next),pd=skin(b,j);
            if(j>=11)t=tone(straw[variant],.84f+.176f*cosf(9*a+phase)+.057f*(j-11));
            Mat material=j<11?BULB:PEEL;
            m.smooth(pa,pb,pc,norm(a,j),norm(a,next),norm(b,next),material,t);
            m.smooth(pa,pc,pd,norm(a,j),norm(b,next),norm(b,j),material,t);
        }
        if(i%5==0){
            V3 p=skin(a,.04f);
            geo::tube(m,{{p,.00057f},{p-Y*.004f,.0004f},{p-Y*(.008f+.003f*cosf(3*a))+X*.002f,.00018f}},
                      ROPE,5,0xa68251);
        }
    }
    for(int k=0;k<6;k++){
        auto peel=[&](float u,float v){
            float a=phase+1.047f*k+.84f*u+.177f*v+.049f*cosf(6*v+u*3);
            float q=5+v*(7.3f+1.35f*sinf(k+2*u+phase))+.92f*cosf(3*u)+.19f*cosf(16*u);
            return skin(a,q,-.00042f+.005f*sq(v)*sq(v)*sq(u)+.00012f*cosf(u*16));
        };
        textile(m,11,20,peel,[&](float u,float v){return tone(colour[variant],.84f+.16f*u+.42f*v);},
                .00016f,PEEL);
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
    Rng packing(Seed+45678);
    for(auto& socket:footing){
        m={};
        // Short stakes in the pit, clamped above the buried portion.
        for(int i=0;i<3;i++){
            V3 d=rotY(2.091f*i+.19f).z;
            auto blade=frame(d*.112f-Y*.129f,Y-d*.096f,d);
            Mesh stake;
            float length=.384f+packing.range(-.013f,.031f);
            // Adze the buried point, bevel the shoulders, knock
            // irregular splinters out of the driven head.
            auto end=[&](int j,int row){
                float a=(j%36)*TAU/36;
                auto cut=[&](float x){return copysignf(powf(fabsf(x),.51f),x);};
                float wear=.003f*cosf(7*a+i)+.002f*sinf(3*a);
                float notch=.014f*expf(-sq(sinf(2*a+i)/.22f));
                float y[]{0,.085f,.198f,length-.033f,length-.017f-notch,
                           length-.004f+wear-notch,length+wear-notch*.76f};
                float s[]{.37f,.91f,1,.982f,.935f,.79f,.48f};
                float c=s[row]*(1+.041f*cosf(5*a+.23f*row));
                return V3{.041f*cut(cosf(a))*c,y[row],.022f*cut(sinf(a))*c};
            };
            for(int j=0;j<36;j++){
                for(int k=0;k<6;k++){
                    Tint col=k<2?0x806452:k<4?0xb69879:0xd1af85;
                    stake.quad(end(j,k),end(j,k+1),end(j+1,k+1),end(j+1,k),
                               WOOD,tone(col,.87f+.096f*sinf(13*j+i)));
                }
                stake.tri({},end(j,0),end(j+1,0),WOOD,0x796545);
                stake.tri(Y*(length-.001f),end(j+1,6),end(j,6),WOOD,0xe4c799);
                if(j%6==0){
                    V3 chip=end(j,4);
                    geo::tube(stake,{{chip-Y*.025f,.0016f},{chip,.0019f},
                        {chip+normalize(V3{chip.x,0,chip.z})*.006f+Y*.017f,.00031f}},WOOD,5,0xc58656);
                }
            }
            geo::append(m,stake,blade);
            peg(m,d*.043f+Y*(.132f-.019f*i),d,.143f,.0087f,DARK_WOOD);
        }
        vector<V3> bindings;
        for(int i=0;i<=5*56;i++){
            float a=TAU*i/56+.19f,y=.144f+i*.0162f/56+.008f*cosf(a+1.24f)
                              +.0037f*cosf(3*a+.013f*i)+.004f*sinf(a*.81f);
            float r=.095f+.0125f*cosf(3*(a-.19f))+.024f*(.20f-y)+.0012f*cosf(a*5);
            bindings.push_back(rotY(a).z*r+Y*y);
        }
        laid(m,bindings,.0082f,0xad8663);
        V3 tail=bindings.back();
        V3 tip=tail+Z*.045f-Y*.112f+X*.041f;
        laid(m,{tail,tail+X*.036f-Y*.013f,tail+X*.027f-Y*.061f,tail-X*.004f-Y*.073f,
                tail-X*.011f-Y*.063f,tail+Z*.016f-Y*.054f,tail+Z*.034f-Y*.097f,tip},.0081f);
        fray(m,packing,tip,normalize({.25f,-1,.084f}),.082f,.00182f,0xcd9c6b,15);
        auto shortEnd=bindings.front();
        laid(m,{shortEnd,shortEnd-X*.032f+Z*.012f,shortEnd-X*.056f+Y*.041f+Z*.008f,
                shortEnd-X*.021f+Y*.088f,tail+X*.013f+Y*.012f,tail+X*.058f-Y*.014f},.0074f);
        fray(m,packing,tail+X*.058f-Y*.014f,normalize({.74f,-1,.146f}),.052f,.00192f,0xad9065,12);
        // Wedges driven down on the lee side, banked in with earth
        // and a few half-buried chips, exposed on the traffic side.
        for(float x:{-.05f,.051f}){
            V3 q{x,.005f,.055f};
            geo::beam(m,q-Y*.049f,q+Y*g.range(.069f,.119f)+Z*.02f,.042f,.031f,WOOD,.006f,0x95816d);
        }
        for(int i=0;i<14;i++){
            float a=i<4?1.05f+i*1.24f:g.range(0,TAU);
            float r=i<4?g.range(.079f,.109f):g.range(.011f,.041f);
            V3 q=rotY(a).z*(i<4?.087f+.64f*r:g.range(.139f,.199f));
            int n=32;
            float phase=packing.range(0,TAU);
            auto skin=[&](int j,int k){
                float t=TAU*(j%n)/n;
                float a=-.45f+1.943f*k/11;
                float taper=powf(fmaxf(0,cosf(a)),.78f);
                float chip=.08f*cosf(4*t+phase)+.031f*cosf(7*t+1.4f*a);
                float y=.819f*sinf(a)+taper*(.121f*cosf(3*t+phase)+.067f*cosf(5*t+2*a));
                return q+r*V3{cosf(t)*(1+chip)*taper+.07f*y,
                         y,sinf(t)*(.809f+.079f*cosf(5*t+i)+chip)*taper};
            };
            auto normal=[&](int j,int k){
                return normalize(cross(skin(j,k+1)-skin(j,k-1),skin(j+1,k)-skin(j-1,k)));
            };
            for(int j=0;j<n;j++){
                Tint dust=tone(i%3?0xad9373:0xc9b899,packing.range(.75f,.86f));
                for(int k=0;k<11;k++){
                    V3 a=skin(j,k),b=skin(j,k+1),c=skin(j+1,k+1),d=skin(j+1,k);
                    V3 na=normal(j,k),nb=normal(j,k+1),nc=normal(j+1,k+1),nd=normal(j+1,k);
                    m.smooth(a,b,c,na,nb,nc,CRAG,dust);
                    m.smooth(a,c,d,na,nc,nd,CRAG,dust);
                }
                m.tri(q+Y*(.829f*r),skin(j+1,11),skin(j,11),CRAG,dust);
                m.tri(q-Y*(.39f*r),skin(j,0),skin(j+1,0),CRAG,dust);
            }
        }
        socket=s.addMesh(polework,std::move(m));
    }
    runner=s.addMesh(cloth,runnerMesh());
    scaleKit=s.addMesh(weighing,balance());
    for(int i=0;i<5;i++)fruit[i]=s.addMesh("market.olives",cured(i));
    measuresKit=s.addMesh(scales,measures());
    for(int i=0;i<2;i++){
        bread[i]=s.addMesh("market.bread",loaf(i));
        glazed[i]=s.addMesh("market.jars",domestic(i));
        packet[i]=s.addMesh("market.bales",packed(i));
    }
    bread[2]=s.addMesh("market.bread",loaf(2));
    for(int i=0;i<4;i++)bundle[i]=s.addMesh(cloth,folded(i));
    compressed=s.addMesh(cloth,folded(2,true));
    for(int i=0;i<5;i++)bulb[i]=s.addMesh("market.onions",onion(i));
}

void Market::item(Affine f,Item what,V3 p,float size,float yaw,int batch){
    Name label;
    switch(what){
        case Item::Figs:label="market.figs";break;
        case Item::Onions:label="market.onions";break;
        case Item::Pomegranates:label="market.pomegranates";break;
        case Item::Crate:case Item::SlungCrate:label="market.crates";break;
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
    uint32_t seed=batch<0?g.next():uint32_t(batch);
    auto pose=f*translate(p)*rotY(yaw)*scale(size);
    if(what==Item::Bale){
        place(label,packet[seed%2],pose);
        return;
    }
    if(what==Item::Onions){
        kit.place(Item::Basket,pose,label,seed);
        Rng crop(seed+523);
        auto course=[&](float y,float r,int count){
            float phi=crop.range(0,TAU);
            for(int i=0;i<count;i++){
                float a=phi+TAU*i/count;
                V3 p=rotY(a).z*(r+crop.range(-.004f,.004f))+Y*(y+crop.range(-.004f,.003f));
                auto tx=translate(p)*rotY(a+PI+crop.range(-1.6f,1.6f))*rotX(crop.range(.113f,.988f));
                place(label,bulb[crop.index(5)],pose*tx*scale(crop.range(.916f,1.052f)));
            }
        };
        course(.053f,.116f,9);course(.053f,.041f,3);
        course(.117f,.149f,12);course(.115f,.069f,5);
        course(.179f,.163f,13);course(.181f,.086f,7);course(.176f,0,1);
        course(.239f,.156f,12);course(.242f,.077f,6);course(.241f,0,1);
        course(.301f,.09f,7);course(.308f,.009f,1);
        return;
    }
    if(what==Item::Crate||what==Item::SlungCrate){
        bool deep=what==Item::SlungCrate||bool(seed&4);
        if(deep)what=Item::SlungCrate;
        constexpr Tint colors[]{0xc28459,0x7591a4,0xfdd29c,0x8e4232,0xb3a884,0xdddac1};
        for(int i=0;i<5+(seed%2?1:0);i++){
            place(cloth,bundle[(i+seed)%4],pose*at(.011f*sinf(i+seed%3),.051f+.077f*i,.007f*cosf(5*i))*
                         rotY(PI*(i%2)+.029f*cosf(3*i)),colors[(i+seed%6)%6]);
        }
    }
    kit.place(what,pose,label,seed);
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
        household(f,{1.82f,1.113f,-.037f},1.292f,-.64f,0);
        item(f,Jug,{1.421f,1.113f,-.316f},1.164f,-.453f,1);
        item(f,Jar,{-.333f,1.113f,-.212f},1.287f,.364f,1);
        item(f,Sack,{-.932f,1.113f,-.161f},1.038f,.152f);
        item(fruit,Pomegranates,{-.419f,.953f,.821f},1.083f,-.16f);
        item(f,Basket,{-1.33f,.836f,.69f},1.16f,-.07f);
        item(f,Freight,{-1.696f,0,-.315f},.939f,.65f);
        item(f,Freight,{1.742f,0,-.853f},.908f,.16f);
        auto returns=f*at(2.658f,0,.322f);
        counter(returns,.463f,.873f,1.416f);
        household(returns,{-.086f,.873f,.676f},1.057f,.61f,1);
        item(returns,Jug,{-.219f,.873f,.344f},.882f,-.361f);
        item(returns,Jug,{.093f,.873f,.347f},1.08f,.045f);
        item(returns,Bowl,{.267f,.873f,.627f},.849f,-.247f);
        for(int k=0;k<3;k++)
            place(cloth,bundle[k],returns*at(.096f,.873f+.077f*k,-.101f)*rotY(.143f*k),
                  k==1?0x953426:0xe0bd84);
        item(returns,Jar,{-.098f,.873f,-.477f},.925f,-.411f);
        item(f,SlungCrate,{2.685f,0,-.674f},.951f,.224f,3);
    }else{
        auto shelf=f*at(.39f,0,0);
        counter(shelf*at(.802f,0,1.764f),1.251f,.521f,.806f);
        counter(f*at(-.74f,0,.351f),1.307f,.897f,.694f);
        counter(f*at(1.276f,0,.352f),.647f,.777f,.649f);
        household(shelf,{-.105f,.521f,1.663f},1.385f,.403f,0);
        household(shelf,{.51f,.521f,1.665f},1.091f,.775f,1);
        item(shelf,Jar,{.168f,.521f,1.998f},.883f,.28f);
        item(shelf,Jug,{.77f,.521f,2.004f},1.114f,-.785f);
        item(shelf,Freight,{1.206f,.521f,1.762f},1.26f,.527f,1);
        household(shelf,{1.77f,.521f,1.722f},1.132f,.198f,0);
        item(f,Freight,{-1.703f,.897f,.365f},1.093f,-.871f);
        item(f,Freight,{-1.084f,.897f,.341f},1.262f,.227f);
        item(f,Hydria,{-.405f,.897f,.344f},1.22f,-.038f,1);
        item(f,Jar,{.235f,.897f,.365f},1.33f,.414f);
        item(f,Jug,{.871f,.777f,.377f},1.31f,.42f);
        item(f,Jug,{1.35f,.777f,.35f},1.15f,-.427f);
        item(f,Jug,{1.702f,.777f,.354f},1.22f,-.976f);
        item(f,SlungCrate,{.752f,0,-.557f},1,-.027f,19);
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
        place(scales,measuresKit,a);
        oliveHeap(*this,a);
    }else if(j==2||j==6||j==9){
        struct Place {float offset,z,angle,size;int shape;};
        constexpr Place order[]{
            {-.347f,.69f,.32f,.96f,2},{.039f,.683f,-1.24f,.944f,1},
            {.299f,.76f,.811f,.841f,0},{-.327f,.973f,2.023f,.816f,1},
            {-.007f,1.006f,-.513f,1.117f,0},{.338f,1.041f,-.241f,.928f,2}
        };
        Rng crumbs(Seed+375+j);
        int k=0;
        Mesh sweep;
        for(auto [offset,z,angle,size,shape]:order){
            if((k++ + j)%7==0&&j!=6)continue;
            auto a=f*at(x+offset*side,h,z)*rotY(angle*side+crumbs.range(-.098f,.115f))*
                   scale(size*crumbs.range(.94f,1.02f));
            place("market.bread",bread[shape],a,tone(WHITE,crumbs.range(.67f,1)));
            for(int i=0;i<41;i++){
                // Leave scattered grains and crumbs around the heel.
                float r=crumbs.range(.00053f,.00283f),t=crumbs.range(0,TAU);
                V3 p{x+side*offset+.128f*cosf(t),h+r*.93f,z+.103f*sinf(t)};
                V3 q=p+Z*crumbs.range(-.048f,.048f);
                geo::ellipsoid(sweep,q,{r*1.26f,r,r*.84f},i%3?OCHRE:DRY_CLAY,6,4,
                               i%3?0xe69c4e:0xfac787);
            }
        }
        add("market.bread",std::move(sweep),f);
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
    // A second row toward the stoa. Set the stock on different
    // levels, rack a few stacks of wool in the shade.
    auto backTable=f*at(.063f,0,-1.783f)*rotY(.047f*cosf(j));
    float level=j%3==1?.731f:j%3==2?.996f:.604f;
    counter(backTable,1.67f,level,.651f);
    if(j==3||j==1||j==5||j==8){
        linenRunner(backTable*at(-.812f,level,.325f),j%2?0xb78c5a:0x598292,j);
        item(backTable,j%2?Onions:Pomegranates,{-.812f,level+.01f,0},1.188f,.208f);
        item(backTable,j==5?SlungCrate:Crate,{.687f,level,-.023f},.974f,.053f);
        item(backTable,Bale,{1.346f,level,-.022f},.901f,-.031f);
        item(backTable,Sack,{-1.408f,level,-.041f},1.077f,.211f);
        item(backTable,Jug,{-.169f,level,.11f},1.31f,-.73f);
    }else{
        for(int k=0;k<5;k++){
            float x=(k-2)*.638f;
            float angle=.659f*cosf(2*k+2.1f*j);
            if((k+j)%3)household(backTable,{x,level,0},1.179f+.102f*sinf(11*j+k),angle,(k+j)%2);
            else item(backTable,j==6?Basket:Freight,{x,level,.026f},1.107f,angle);
        }
    }
    if(j==0||j==1||j==4||j==7||j==8){
        // A dropped end used as a windbreak. Two long tails are
        // gathered back to the pole, the centre hangs under its weight.
        auto loom=looms[j==0?2:j==1||j==4||j==8?3:2];
        Mesh m;
        float end=j==8||j==1?-1.f:1.f;
        auto corner=[&](float u,float v){
            float b=4*u*(1-u);
            auto p=loom.rail(end*(loom.half-.112f),u)-Y*.08f;
            float crease=.041f*sinf(26*u+4*v+j)+.017f*sinf(59*u-6*v)+.008f*cosf(107*u+4*v);
            p.y-=v*(.911f+.418f*b+.113f*cosf(9*u+j)+.022f*sinf(31*u-j));
            p.x+=end*v*(.073f*sinf(PI*v)+crease-.108f+.133f*b);
            p.z+=v*(.155f*cosf(PI*u)-.101f*b+.017f*sinf(43*u+v));
            return p;
        };
        textile(m,70,26,corner,[&](float u,float v){
            float a=fabsf(v-.854f);
            return tone(a<.032f||v>.956f?loom.edging:loom.cloth,.74f+.127f*cosf(9*u+j));
        });
        for(int k=0;k<=70;k++)fray(m,g,corner(k/70.f,1),-Y,g.range(.023f,.081f),.002f,loom.edging,2);
        for(int k=0;k<7;k++)
            place(lash,edgeTie,f*translate(corner((k+.38f)/7.f,0))*rotX(PI*.5f)*scale({.81f,1,.81f}));
        add(shade,std::move(m),f);
    }
}

// Small unroofed displays alongside the three existing groups on
// the perimeter. Leave the path of the greeting party and the
// diagonal to the sacred way clear. No new people are published.
void Market::yard(){
    using enum Item;
    struct Return {float x,z,yaw,width,h;};
    constexpr Return tables[]{
        {-26.88f,51.29f,-1.011f,1.338f,.703f},
        {-18.09f,37.69f,-.671f,1.76f,.86f},
        {9.539f,50.979f,-.881f,1.28f,.648f},
        {-21.52f,31.81f,.225f,1.164f,.811f},
        {-.3f,31.84f,-.226f,1.558f,.566f},
        {-40.86f,47.129f,1.144f,.966f,.656f}
    };
    int i=0;
    for(auto [x,z,yaw,width,h]:tables){
        auto f=at(x,15,z)*rotY(yaw);
        counter(f,width,h,.793f);
        float left=.441f-width,right=width-.365f;
        if(i==1||i==3||i==5){
            item(f,i==3?Crate:SlungCrate,{left,h,-.012f},.948f,-.089f);
            item(f,Bale,{right,h,.129f},1.057f,.061f);
            for(int j=0;j<=2;j++)
                place(cloth,bundle[j],f*at(right,h+.325f+.077f*j,.136f)*rotY(.148f*j),
                       j==1?0x792623:0xd8b98f);
            if(i==1){
                item(f,Freight,{.716f,h,-.072f},1.154f,.147f);
                item(f,Freight,{.044f,h,-.033f},1.248f,-.23f);
                item(f,Jug,{-.435f,h,.183f},1.08f,-.821f);
                item(f,Jar,{-.686f,h,-.136f},1.281f,-.754f);
            }else if(i==3)item(f,Sack,{.028f,h,.024f},1.117f,.213f);
        }else{
            linenRunner(f*at(left,h,.397f),i==2?0x809270:i==4?0xa53724:0xd9c482,i);
            item(f,i==2?Figs:i==4?Onions:Pomegranates,{left,h+.009f,0},1.253f,.083f);
            household(f,{right,h,-.084f},1.393f,.618f,i==0);
            item(f,i==4?Freight:Hydria,{.243f,h,-.063f},1.214f,-.092f);
            item(f,Jug,{-.331f,h,.125f},1.179f,-.327f);
            item(f,Bowl,{-.404f,h,-.223f},1.044f,.067f);
        }
        if(i<5){
            item(f,Sack,{width+.317f,0,-.132f},1.28f,.25f*i);
            item(f,i==2?Onions:Basket,{width+.367f,0,.503f},1.071f,-.146f);
            if(i%2==0)item(f,Bale,{-width-.352f,0,-.04f},1.016f,-.286f);
        }
        ++i;
    }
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

// Intersect a plane normal to X with the packed articles and turn
// a stretched rope across their upper convex envelope. This follows
// the shoulder of each load even if the underlying kit changes.
vector<V3> restraint(const Scene& s,Affine f,uint32_t first,float x){
    vector<V3> points{{x,1.353f,-.588f},{x,1.353f,.588f}};
    for(uint32_t id=first;id<s.placementCount();id++){
        auto item=s.placementInstance(id);
        auto rel=inverse(f)*inverse(item.inv);
        auto visit=[&](auto&& visit,uint32_t node)->void{
            const auto& leaf=s.blas[node];
            if(!leaf.count){visit(visit,leaf.first);visit(visit,leaf.first+1);return;}
            for(uint32_t i=0;i<leaf.count;i++){
                auto& tri=s.tris[leaf.first+i];
                V3 a=point(rel,tri.a),b=a+polis::vector(rel,tri.e1),c=a+polis::vector(rel,tri.e2);
                auto cut=[&](V3 a,V3 b){
                    if((a.x<x)==(b.x<x))return;
                    V3 p=mix(a,b,(x-a.x)/(b.x-a.x));
                    if(fabsf(p.z)<.588f&&p.y>1.343f)points.push_back(p+Y*.0052f);
                };
                cut(a,b);cut(b,c);cut(c,a);
            }
        };
        visit(visit,item.root);
    }
    std::sort(points.begin(),points.end(),[](V3 a,V3 b){return a.z==b.z?a.y<b.y:a.z<b.z;});
    vector<V3> hull;
    for(V3 p:points){
        while(hull.size()>1){
            V3 u=hull.back()-hull[hull.size()-2],v=p-hull.back();
            if(u.y*v.z-u.z*v.y>0)break;
            hull.pop_back();
        }
        hull.push_back(p);
    }
    if(hull.size()<3)throw std::runtime_error("market rope misses its load");
    vector<V3> line{{x,1.283f,-.652f},{x,1.322f,-.632f}};
    for(size_t i=1;i<hull.size();i++){
        int count=int(ceilf(length(hull[i]-hull[i-1])/.007f));
        for(int k=0;k<count;k++)line.push_back(mix(hull[i-1],hull[i],float(k)/count));
    }
    line.push_back(hull.back());
    line.push_back({x,1.322f,.632f});
    line.push_back({x,1.283f,.652f});
    return line;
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
        V3 p=start+normalize(end-start)*.915f;
        V3 bolt={1.075f,.75f,side*.393f};
        peg(fittings,bolt,side*Z,.246f,.014f,IRON);
        // Drop the independent stand by drawing the ring-ended pin
        // out of each fork. The shaft then lifts clear of the jaws.
        V3 foot{1.756f,.019f,.436f*side};
        V3 heel=p-Y*.094f;
        board(traces,f,foot,heel,.094f,.101f,0xb5a194);
        board(traces,f,foot-X*.167f,foot+X*.167f,.139f,.051f,0xb6a38a);
        board(traces,f,heel-X*.108f,heel+X*.108f,.177f,.079f,0xc4ac81);
        V3 lock=p+Y*.082f;
        for(float j:{-1.f,1.f}){
            V3 root=heel+Z*(j*.078f);
            board(traces,f,root-Y*.035f,lock+Y*.044f+Z*(j*.078f),.044f,.098f,0xb0987a,X);
            peg(fittings,root,side*Z,.057f,.011f,IRON);
        }
        peg(fittings,lock,Z*side,.251f,.013f,IRON);
        V3 head=lock+Z*(side*.123f);
        ring(fittings,head-Y*.033f,Z,.036f,.0064f,BRONZE,0xf4c781);
        V3 stop=lock-Z*(side*.114f);
        geo::post(fittings,stop-Y*.034f,stop+Y*.046f,.005f,.009f,WOOD,10,.0015f);
        geo::rope(fittings,head-Y*.069f,heel+side*Z*.103f,.004f,.116f,ROPE,20,7);
        serve(fittings,heel-Y*.086f,Y,.066f,.0067f,2);
        peg(fittings,foot+Y*.023f,Y,.069f,.012f);
        for(float j:{-1.f,1.f}){
            auto root=foot+X*(.125f*j)+Y*.018f;
            auto knee=foot+Y*.243f-Z*(.027f*side);
            board(traces,f,root,knee,.041f,.038f,0x937b60);
            peg(fittings,root,side*Z,.116f,.007f);
            peg(fittings,knee,side*Z,.11f,.0092f);
        }
        peg(fittings,{1.75f,.316f,.41f*side},X,.127f,.012f,WOOD);
    }
    board(traces,f,{1.75f,.316f,-.473f},{1.75f,.316f,.473f},.074f,.085f,0xbb9277);
    board(traces,f,{1.738f,.699f,-.417f},{1.738f,.699f,.417f},.068f,.062f,0xc8a58a);
    add(traces,std::move(fittings),f);
    using enum Item;
    uint32_t first=s.placementCount();
    item(f,Freight,{-.71f,.867f,.247f},1.034f,.526f);
    item(f,Freight,{-.708f,.867f,-.256f},1.082f,.46f);
    item(f,Sack,{-.136f,.867f,-.312f},1.096f,.37f);
    item(f,Sack,{.458f,.867f,-.26f},1.257f,-.883f);
    item(f,Bale,{-.086f,.867f,.251f},1.216f,.019f);
    item(f,Bale,{.652f,.867f,.271f},1.119f,-.067f);
    for(int i=0;i<3;i++)
        place(cloth,i==2?compressed:bundle[i],f*at(-.116f,1.238f+.077f*i,.258f)*rotY(i==2?0:.066f*cosf(i)),
              i==0?0x85372a:i==1?0xac8d65:0x765339);
    // Cord and a tucked cloth above the topmost bale.
    Mesh line;
    auto tucked=[](float u,float v){
        float x=.692f+(u-.5f)*.493f;
        float drop=saturate((v-.536f)/.464f);
        float turn=saturate((v-.442f)/.094f);
        float rear=saturate(v/.442f);
        float wrinkle=.011f*cosf(28*u+5*v)+.007f*sinf(54*u-3*v)+.0041f*sinf(71*u+v);
        float z=.153f+.416f*rear+.038f*sinf(turn*PI*.5f)+.067f*drop+wrinkle*drop;
        float y=1.209f+.143f*sq(rear)+.84f*wrinkle*(1-rear)
              -.041f*(1-cosf(turn*.5f*PI))-(.286f+.024f*cosf(12*u+2))*drop;
        return V3{x+.009f*drop*cosf(u*12),y,z};
    };
    textile(line,80,50,tucked,[](float u,float v){
        float d=fabsf(u-.5f);
        return tone(d>.4f&&d<.46f?0x712c1b:linen,.977f-.09f*v);
    },.003f,FABRIC);
    for(int j=0;j<=80;j++)fray(line,g,tucked(j/80.f,1),-Y,g.range(.011f,.082f),.0016f,linen,3);
    add(load,std::move(line),f);
    line={};
    for(float x:{-.214f,-.064f,.504f}){
        laid(line,restraint(s,f,first,x),.0109f,0xe0caa4);
        for(float side:{-1.f,1.f}){
            V3 eye{x,1.259f,.619f*side};
            peg(line,eye,side*Z,.184f,.012f,IRON);
            ring(line,eye+Z*(side*.085f),Z,.014f,.005f,IRON);
            vector<V3> hitch;
            for(int i=0;i<=72;i++){
                float t=i/72.f,a=4.69f*PI*t;
                hitch.push_back(eye+Z*((.033f+.044f*t)*side)+.023f*(Y*cosf(a)+X*sinf(a)));
            }
            auto knot=eye+side*Z*.064f+Y*.047f;
            hitch.push_back(knot+X*.014f);
            hitch.push_back(knot+Y*.018f-X*.004f);
            hitch.push_back(knot-X*.016f-Y*.006f);
            hitch.push_back(knot+side*Z*.017f-Y*.009f);
            auto tip=eye+side*Z*.105f-Y*.114f-X*.026f;
            hitch.push_back(eye+side*Z*.104f-X*.036f);
            hitch.push_back(tip);
            laid(line,hitch,.0104f,0xd8bf99);
            serve(line,tip+Y*.022f,Y,.011f,.0025f,4);
            fray(line,g,tip,-Y,.068f,.0021f,0xbf9d70,9);
        }
    }
    // The two stoppers are free. Snub below the lug roots to keep
    // the toes seated in their packing when the cart goes over ruts.
    for(float side:{-1.f,1.f}){
        float size=side>0?1.034f:1.082f;
        V3 neck{side>0?-.71f:-.708f,.867f+.635f*size,side>0?.247f:-.256f};
        serve(line,neck,Y,.065f*size,.0077f,2);
        V3 stake{-1.021f,1.317f,.619f*side};
        serve(line,stake,Y,.047f,.009f,2);
        // Bring both lines through the open side between the lugs.
        // Change direction over the shoulder before dropping to wood.
        for(float sign:{-1.f,1.f}){
            V3 toward=rotY(side>0?.526f:.46f).z*side;
            V3 anchor=sign<0?stake+X*.046f:V3{-.418f,1.318f,.623f*side};
            V3 a=neck+normalize(toward+X*(sign*.46f))*(.067f*size);
            V3 b=neck+normalize(toward+X*(sign*.35f))*(.111f*size)-Y*.019f;
            V3 c=mix(b,anchor,.29f)+Y*.018f;
            vector<V3> linePath;
            for(auto pair:{std::pair{a,b},std::pair{b,c},std::pair{c,anchor}}){
                int n=int(ceilf(length(pair.second-pair.first)/.009f));
                for(int k=0;k<n;k++)linePath.push_back(mix(pair.first,pair.second,float(k)/n));
            }
            linePath.push_back(anchor);
            laid(line,linePath,.009f);
        }
        serve(line,{-.418f,1.318f,.618f*side},Y,.047f,.008f,3);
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
    show("madder",left,{{.357f,3.002f,4.083f},{.709f,2.984f,.417f},84},
        {{5.117f,7.51f,4.08f},{.653f,2.872f,.163f},59},
        {{1.474f,3.417f,2.37f},{1.792f,4.004f,1.028f},43},
        {{2.244f,4.252f,1.56f},{1.857f,4.475f,1.014f},37});
    show("header",left,{{1.304f,3.562f,3.762f},{1.751f,4.082f,.943f},46},
        {{3.252f,5.324f,1.997f},{1.781f,4.411f,.854f},41},
        {{1.629f,4.913f,1.622f},{1.838f,4.508f,.914f},38},
        {{1.644f,4.611f,1.463f},{1.84f,4.5f,1.064f},28});
    show("stripes",right,{{.547f,1.78f,4.15f},{.547f,1.72f,.65f},59},
        {{-3.537f,4.596f,3.351f},{.257f,1.821f,.165f},47},
        {{-.417f,2.335f,1.731f},{-.042f,3.103f,.974f},46},
        {{-.724f,2.775f,1.791f},{-.832f,2.955f,.996f},41});
    show("curtain",left,{{3.862f,2.814f,.22f},{1.109f,2.592f,-.199f},53},
        {{-1.211f,2.116f,.72f},{1.138f,2.683f,-.157f},58},
        {{1.778f,1.733f,.819f},{1.097f,1.65f,.349f},44},
        {{1.428f,1.744f,.027f},{1.107f,1.662f,.19f},30});
    show("lash",left,{{1.808f,2.904f,1.31f},{1.18f,3.531f,.477f},45},
        {{.23f,3.051f,.982f},{1.155f,3.618f,.398f},38},
        {{1.535f,3.435f,.748f},{1.134f,3.693f,.395f},44},
        {{1.286f,3.193f,.672f},{1.144f,3.214f,.418f},36});
    show("trestle",left,{{.802f,.551f,3.41f},{.781f,.556f,.859f},47},
        {{2.967f,1.431f,1.764f},{1.223f,.566f,.792f},42},
         {{2.231f,.482f,1.584f},{1.98f,.333f,.931f},37},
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
         {{-.593f,1.836f,.805f},{-.701f,1.487f,.271f},33});
    show("axle",wagon,{{-.985f,.249f,-.094f},{.003f,.464f,0},47},
        {{-.891f,.236f,.148f},{0,.629f,.469f},38},
        {{-.462f,.414f,.252f},{-.03f,.599f,.472f},37},
        {{-.563f,.152f,1.166f},{-.337f,.046f,.79f},35});
    show("stock",stall*at(-7,0,0),{{-.637f,1.501f,4.432f},{0,.845f,.849f},39},
        {{-2.878f,1.953f,3.081f},{-.462f,.819f,1.04f},42},
        {{1.632f,.465f,2.784f},{1.473f,.124f,1.776f},37},
        {{1.352f,.642f,2.849f},{1.492f,.221f,2.133f},37});
    show("fork",wagon,{{2.369f,.717f,-1.7f},{1.75f,.485f,0},37},
         {{2.754f,1.297f,1.28f},{1.75f,.493f,.134f},36},
         {{2.19f,1.108f,.772f},{1.736f,.888f,.389f},38},
         {{1.921f,.891f,.753f},{1.752f,.897f,.459f},33});
    show("restraint",wagon,{{.188f,2.174f,1.701f},{-.144f,1.287f,.114f},32},
         {{.728f,2.129f,-.966f},{.282f,1.37f,-.21f},37},
         {{-.447f,1.759f,.651f},{-.102f,1.463f,.318f},35},
         {{-.476f,1.508f,.894f},{-.217f,1.261f,.636f},34});
    show("fasten",wagon,{{-.124f,1.548f,.884f},{-.127f,1.414f,.329f},35},
         {{.232f,1.649f,.549f},{-.092f,1.436f,.277f},29},
         {{-.342f,1.811f,.369f},{-.211f,1.461f,.296f},29},
         {{-.187f,1.411f,-.961f},{-.142f,1.274f,-.645f},34});
    show("jars",left,{{3.995f,2.119f,2.733f},{1.989f,1.162f,.409f},34},
         {{2.787f,1.556f,2.511f},{2.322f,1.228f,.976f},35},
         {{3.58f,1.273f,1.038f},{2.738f,.937f,.944f},30},
         {{2.317f,2.046f,.495f},{1.826f,1.70f,.051f},31});
    show("folds",right,{{.417f,1.17f,-1.742f},{.734f,.328f,-.496f},38},
         {{1.472f,.789f,-1.421f},{.791f,.32f,-.534f},39},
         {{.067f,.383f,-.872f},{.448f,.275f,-.546f},37},
         {{.833f,.764f,-1.097f},{.737f,.497f,-.694f},29});
    show("yard",{},{{-21.5f,17.25f,58.753f},{-24,15.71f,48},35},
         {{-21.75f,17.841f,41.79f},{-18.351f,15.662f,37.28f},37},
         {{4.11f,17.074f,54.43f},{9.56f,15.447f,51.43f},31},
         {{-22.576f,17.806f,34.83f},{-21.399f,15.935f,31.765f},36});
    show("end",{},{{-37.715f,16.75f,47.22f},{-41,16.461f,47},47},
         {{-25.817f,21.17f,28},{-18.116f,16.48f,33},35},
         {{1.598f,18.39f,34.23f},{-.23f,15.796f,31.78f},37},
         {{-29.16f,17.373f,34.544f},{-31.58f,17.447f,32.306f},41});
    show("pits",b,{{-.366f,.412f,.269f},{-.312f,.227f,.04f},39},
         {{-.119f,.33f,.219f},{-.308f,.221f,.035f},31},
         {{-.466f,.273f,-.042f},{-.345f,.228f,.018f},25},
         {{-.241f,.339f,.096f},{-.304f,.259f,.045f},35});
    show("socket",stall,{{2.08f,.31f,1.985f},{2.07f,.147f,1.233f},38},
         {{1.661f,.571f,1.563f},{2.07f,.13f,1.234f},44},
         {{2.542f,.186f,1.114f},{2.074f,.074f,1.224f},38},
         {{2.173f,.202f,1.565f},{2.076f,.134f,1.222f},31});
    show("packet",right,{{1.522f,.489f,-1.414f},{1.545f,.155f,-.41f},37},
         {{2.181f,.552f,-.945f},{1.55f,.194f,-.435f},42},
         {{1.934f,.633f,-.687f},{1.641f,.288f,-.39f},28},
         {{2.229f,.213f,-.57f},{1.816f,.158f,-.461f},28});
    show("onion",left,{{1.069f,1.284f,1.841f},{1.122f,1.168f,.826f},39},
         {{.618f,1.904f,1.304f},{1.139f,1.18f,.764f},41},
         {{1.218f,1.18f,1.451f},{1.14f,1.149f,1.024f},36},
         {{1.324f,1.511f,1.064f},{1.177f,1.342f,.832f},32});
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
    if(sites.size()==12)market.yard();
    if(sites.size()>=3)market.views(local(0),local(1),local(2),wagon);
}
const WorldModule module{"market",80,buildMarket};

} // namespace
} // namespace polis
