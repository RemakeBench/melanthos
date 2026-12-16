// Melanthos. A departure on the oars, and three sisters hauled stern first.
// The ship's X runs forward, Z is starboard, Y zero is still water.
#include "cameras.hpp"
#include "geom.hpp"
#include "terrain.hpp"
#include "world.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace polis {
namespace {
using namespace geo;
using Label=std::string_view;
constexpr Label hull="galleys.hull", banks="galleys.banks", steering="galleys.steering",
                rig="galleys.rig", rowers="galleys.rowers", oars="galleys.oars",
                hauled="galleys.hauled", shores="galleys.shores";
constexpr V3 X{1,0,0}, Y{0,1,0}, Z{0,0,1}, origin{-86,0,210}, speed{1.2f,0,0};
constexpr Tint tar=0x453f3c, salt=0xe3d8cd, red=0xcdad90, straw=0xeddaaf;
constexpr float keel=-1.02f, deck=2.32f, half=17.24f, step=.858f, mastX=.83f;
constexpr uint64_t seed=0xacedcc31;
constexpr float pitch=.085f, bankAngle=PI/12;
constexpr int cycle=48;
using Cycle=std::array<Affine,cycle>;

struct Tier {
    int count;
    float x,h,reach;  // x station stagger, height and half-breadth of fulcrum
    float y,z;        // height of cushion and half-breadth of rower's centre
    float lever,outer;
    V3 pin(int i)const{return {x+i*step,h,reach};}
    V3 sit(int i)const{return {x+i*step+.431f,y,z};}
};
constexpr Tier ranks[]={
    {27, .413f,.430f,1.596f,.239f,.569f,1.047f,3.06f},
    {27, .103f,1.035f,2.042f,.851f,1.121f,.977f,3.18f},
    {31,-.207f,1.655f,2.565f,1.624f,1.684f,1.015f,3.34f}
};
constexpr Motion underway{speed};
constexpr Affine port{X,Y,-Z,{}};
Tint shade(Tint c,float k) {return tint(untint(c)*k);}
float sq(float s) {return s*s;}
float eased(float s){s=saturate(s);return s*s*(3-2*s);}
Affine along(V3 p,V3 axis,V3 guide=Z) {
    V3 y=normalize(axis),x=normalize(cross(y,guide));
    if(length2(x)<1.e-5f) x=normalize(cross(y,X));
    return {x,y,cross(x,y),p};
}
V3 ring(float a) {return {cosf(a),0,sinf(a)};}

// Static and removable fittings are separate from the common hull stock.
// Local Y of the finished mesh follows the grain of the principal timber.
struct Berth {
    int index;
    float run;
    Affine vessel;
    Affine way;
    Tint wood;
};
struct Yard {
    World& w;
    std::vector<Berth> dry;
    explicit Yard(World& world):w(world) {
        const Affine axes=rotY(bankAngle);
        for(int i=0;i<3;i++) {
            int bay=2*i;
            V3 foot=point(translate({-130,.05f,150})*axes,X*(3.1f+bay*6.2f));
            for(auto& a:w.anchors)
                if(a.tag=="slip"&&length(foot-a.p)<.03f) foot=a.p;
            float t=i==0?-19.28f:i==1?-21.16f:-18.96f;
            Affine way=translate(foot)*axes*Affine{X,Y,Z-Y*pitch,{}};
            Affine bed=translate(point(way,Z*t))*rotY(bankAngle-PI*.5f)*rotZ(-atanf(pitch));
            dry.push_back({bay,t,bed*translate(-Y*keel),way,
                           i==0?0xdbc3adU:i==1?0xabc4caU:0xffedd9U});
        }
    }
    MeshId stock(Label tag,Mesh m,V3 grain=Y) {
        if(grain.y!=1||grain.x!=0||grain.z!=0) {
            Mesh q;
            append(q,m,inverse(along({},grain)));
            m=std::move(q);
        }
        return w.s.addMesh(tag,std::move(m));
    }
    void place(MeshId id,Label tag,Affine local={},Tint color=WHITE,bool common=true) {
        w.s.place(id,translate(origin)*local,INHERIT,color,underway,tag);
        if(common) for(auto& b:dry)
            w.s.place(id,b.vessel*local,INHERIT,tint(untint(color)*untint(b.wood)),{},hauled);
    }
    void fitting(Label tag,Mesh m,V3 grain=X,bool mirror=false,bool common=true) {
        MeshId id=stock(tag,std::move(m),grain);
        Affine a=along({},grain);
        place(id,tag,a,WHITE,common);
        if(mirror)place(id,tag,port*a,0xf7f7fc,common);
    }
    void shell();
    void gallery();
    void extremities();
    void decks();
    void rigging();
    void steeringGear();
    void crew();
    void ways();
    void views();
    void contacts();
};

// Axial loft. An ordered section winds towards -X. The eased ends of a
// plank turn into the light independently of its long chamfered arrises.
using Section=std::array<V3,8>;
Section cutCorners(V3 a,V3 b,V3 c,V3 d,float k) {
    Section s;
    V3 p[]={a,b,c,d};
    for(int i=0;i<4;i++) {
        float cut=std::min({k,.28f*length(p[(i+1)%4]-p[i]),.28f*length(p[(i+3)%4]-p[i])});
        s[i*2]=p[i]+normalize(p[(i+3)%4]-p[i])*cut;
        s[i*2+1]=p[i]+normalize(p[(i+1)%4]-p[i])*cut;
    }
    return s;
}
template<class Profile>
void bend(Mesh& m,float l,float r,int n,Profile section,Mat mat,Tint c,float b=.003f) {
    Section prev{};
    for(int j=-1;j<=n+1;j++) {
        bool end=j<0||j>n;
        float x=end?(j<0?l:r):mix(l+b,r-b,float(j)/n);
        Section s=section(x);
        if(end) {
            V3 mid;
            for(V3 p:s) mid+=p*.125f;
            for(V3& p:s) p+=normalize(mid-p)*b;
            for(int k=0;k<8;k++) {
                if(j<0)m.tri(mid,s[k],s[(k+1)%8],mat,c);
                else m.tri(mid,s[(k+1)%8],s[k],mat,c);
            }
        }
        if(j>=0)for(int k=0;k<8;k++) {
            int q=(k+1)%8;
            m.quad(prev[k],s[k],s[q],prev[q],mat,c);
        }
        prev=s;
    }
}
template<class Rail>
void ribband(Mesh& m,float l,float r,Rail base,float h,float thick,Mat mat,Tint c,
             float bevel=.006f,float span=.265f) {
    bend(m,l,r,std::max(1,int(ceilf((r-l)/span))),[&](float x) {
        V3 o=base(x),v=Y*(h*.5f),u=Z*(thick*.5f);
        return cutCorners(o-v+u,o+v+u,o+v-u,o-v-u,bevel);
    },mat,c,std::min(.0035f,h*.15f));
}
void bind(Mesh& m,V3 p,V3 axis,float r,float cord,int turns,
          Tint tone=0xe1c7a3,Mat mat=ROPE,int sides=16) {
    auto f=along(p,axis);
    std::vector<Knot> line;
    for(int j=0;j<=turns*sides;j++) {
        float t=float(j)/sides;
        line.push_back({point(f,ring(TAU*t)*r+Y*((t-.5f*turns)*cord*1.99f)),cord});
    }
    tube(m,line,mat,6,tone);
}
void tie(Mesh& m,V3 a,V3 b,float r,float sag,Tint c=0xdcc9aa,int n=16) {
    rope(m,a,b,r,sag,ROPE,n,8,c);
}
void peg(Mesh& m,V3 p,V3 normal,float r=.012f,Mat mat=WOOD,Tint c=0xc1a087) {
    post(m,p-normal*.035f,p+normal*.006f,r,r*.97f,mat,8,.002f,c);
}
void plank(Mesh& m,V3 a,V3 b,float breadth,float depth,Tint c,Mat mat=WOOD) {
    beam(m,a,b,breadth,depth,mat,.005f,c);
}

// Section at amidships, taken from the garboard up. The ninth strake
// between .254 and .606 takes the leathered lower oar ports.
constexpr V3 side[]={
    {0,-.907f,.092f},{0,-.861f,.371f},{0,-.792f,.669f},
    {0,-.705f,.926f},{0,-.587f,1.167f},{0,-.404f,1.346f},
    {0,-.195f,1.457f},{0,.034f,1.517f},{0,.254f,1.559f},
    {0,.606f,1.633f},{0,.761f,1.738f},{0,.945f,1.878f}
};
float runout(float x) {return saturate((fabsf(x)-12.f)/(half-12.f));}
float rise(float x) {
    float t=runout(x);
    return t*t*t*(x<0?1.67f:1.082f);
}
float breadth(float x) {
    float u=runout(x);
    return 1-u*u*(1.52f-.556f*u);
}
V3 station(float x,V3 yz) {
    return {x,yz.y+rise(x),yz.z*breadth(x)};
}
V3 bilge(float x,int k,float u) {return station(x,mix(side[k],side[k+1],u));}
float cap(float x) {
    float u=runout(x);
    return deck+.136f+u*u*u*(x<0?1.12f:.72f);
}
V3 lip(float x,float drop=0) {
    return {x,cap(x)-drop,(side[11].z-.068f)*breadth(x)};
}
V3 upper(float x,float u) {return mix(station(x,side[11]),lip(x),u);}
// Follow the surface with feathered, interrupted scratches that lift
// paint and reveal different amounts of the underlying timber.
template<class Surface>
void worn(Mesh& m,Rng& g,Surface surface,float x,float len,float width) {
    std::array<V3,14> scar;
    float skew=g.range(-.0037f,.0036f);
    for(int k=0;k<=6;k++) {
        float u=k/6.f;
        V3 p=surface(x+u*len)+Y*(skew*u+g.range(-.23f,.23f)*width);
        float r=width*(.095f+sinf(PI*u)*g.range(.48f,1.1f));
        scar[k]=p-Y*r;
        scar[7+k]=p+Y*r;
    }
    sheet(m,7,2,scar,.0035f,WOOD,shade(g.chance(.76f)?0xad855d:0xf8dbaa,g.range(.43f,.9f)));
}
void sheathing(Mesh& m,Rng& g,int k,float a,float b) {
    Tint c=shade(k<=6?0x696d62:k==7?0xa08d74:0xe5c6a5,g.range(.72f,.99f));
    bend(m,a,b,std::max(1,int(ceilf((b-a)/.196f))),[&](float x) {
        V3 lo=station(x,side[k]),hi=station(x,side[k+1]);
        V3 in=normalize(cross(hi-lo,X))*.054f;
        return cutCorners(lo,hi,hi+in,lo+in,.005f);
    },DARK_WOOD,c);
}
void Yard::shell() {
    Rng g(seed);
    Mesh skin,inner,spars,pitching;
    for(int k=0;k<11;k++) {
        float a=-half;
        for(float b:{-11.91f,11.91f,half}) {
            if(k!=8 || a!=-11.91f) {
                for(float p=a;p<b;) {
                    float q=std::min(b,p+g.range(3.68f,6.46f));
                    if(b-q<1.45f) q=b;
                    sheathing(skin,g,k,p,q);
                    p=q;
                }
            }
            a=b;
        }
        // Pitch in the seams. Flat exposed lips remain visible above it.
        std::vector<Knot> caulk;
        for(int j=0;j<=172;j++) {
            float x=mix(-half,half,j/172.f);
            caulk.push_back({station(x,side[k])+normalize(cross(side[k+1]-side[k],X))*.010f,.008f});
        }
        tube(skin,caulk,DARK_WOOD,6,tar);
    }
    // Planking and a painted wale on the higher sides of the two short
    // end decks. The long central stretch remains open to the rowers.
    for(float sign:{-1.f,1.f}) {
        float l=sign<0?-half:13.48f,r=sign<0?-13.48f:half;
        for(int k=0;k<7;k++) {
            bend(skin,l,r,24,[&](float x) {
                V3 a=upper(x,k/7.f),b=upper(x,(k+1)/7.f);
                return cutCorners(a,b,b-Z*.052f,a-Z*.052f,.006f);
            },DARK_WOOD,shade(0xebd7bf,g.range(.6f,.95f)));
        }
        ribband(skin,l,r,[](float x){return lip(x,.05f);},
                .121f,.165f,WOOD,0xdeb98f,.013f,.123f);
        for(float h:{.159f,.356f}) ribband(skin,l,r,[&](float x) {
            return lip(x,h)+Z*.048f;
        },.048f,.029f,PIGMENT,0xb8a17e,.006f,.132f);
        ribband(skin,l,r,[](float x){return lip(x,.257f)+Z*.032f;},
                .142f,.051f,RED_PAINT,red,.009f,.139f);
        for(int k=0;k<8;k++) {
            float x=sign*(13.51f+k*.486f);
            V3 a=upper(x,.01f)-Z*.074f,b=lip(x,.044f)-Z*.064f;
            beam(inner,a,b,.106f,.095f,WOOD,.009f,0xc5ab90,Z);
            for(float drop:{.058f,.25f}) peg(skin,lip(x,drop)+Z*(drop<.1f?.082f:.059f),Z,.018f,BRONZE);
        }
    }
    // Short broken strokes where loading lines have abraded the stripe.
    for(int j=0;j<278;j++) {
        float x=(j%2?-1.f:1.f)*g.range(13.584f,17.137f),h=g.range(.19f,.317f);
        bool edge=g.chance(.34f);
        if(edge) h=(g.chance(.5f)?.159f:.356f)+g.range(-.016f,.017f);
        float w=g.range(.011f,.09f),r=g.range(.0011f,.0067f);
        worn(skin,g,[&](float u){return lip(u,h)+Z*(edge?.0636f:.0586f);},x,w,r);
    }
    // Hollow shell returns into the keel stock. A separate wearing shoe
    // has an uninterrupted flat underside on the covered haul timbers.
    ribband(spars,-half,half,[](float x){return V3{x,keel+.046f+rise(x),0};},
            .092f,.213f,DARK_WOOD,0x906f55,.012f,.127f);
    ribband(spars,-half,half,[](float x){return V3{x,keel+.197f+rise(x),0};},
            .221f,.253f,DARK_WOOD,0x8b6a54,.015f,.132f);
    ribband(spars,-15.61f,15.47f,[](float x){return V3{x,-.627f+rise(x),0};},
            .148f,.199f,WOOD,0x977766,.009f,.16f);
    for(int i=-17;i<=17;i++) {
        float x=(i+.987f)*step-.013f;
        // Ring frames between the thalamites' ports. Each timber grows
        // out of a transverse floor over the keel and carries two wales.
        std::vector<V3> curve;
        for(int k=0;k<=11;k++) {
            V3 n=normalize(cross(side[std::min(k+1,11)]-side[std::max(k-1,0)],X));
            curve.push_back(station(x,side[k])+n*.093f);
        }
        curve[0].z=-.008f;
        for(int k=0;k<11;k++) {
            V3 alongFrame=normalize(curve[k+1]-curve[k]);
            beam(inner,curve[k]-alongFrame*.023f,curve[k+1]+alongFrame*.023f,
                 .103f,.09f,WOOD,.006f,shade(0xc3a17d,g.range(.7f,1)),cross(X,alongFrame));
            if(k%2==0||k>5)
                peg(skin,bilge(x,k,.37f),normalize(cross(X,side[k+1]-side[k])),
                    g.range(.011f,.016f),k==9?BRONZE:WOOD,0x6c5948);
        }
    }
    for(int k:{7,9,11}) {
        ribband(skin,-half,half,[&](float x){return station(x,side[k])+Z*(k==7?.018f:.032f);},
                k==7?.089f:.117f,k==7?.065f:.123f,DARK_WOOD,k==7?0x868683:0xffdcc2,.011f,.16f);
        for(int i=-19;i<=19;i++) {
            V3 p=station(i*step-.012f,side[k])+Z*(k==7?.050f:.092f);
            peg(skin,p,Z,.016f,BRONZE);
        }
    }
    ribband(skin,-16.97f,16.97f,[](float x){return bilge(x,10,.4f)+Z*.015f;},
            .077f,.039f,RED_PAINT,0xa58b68,.004f,.121f);
    for(int j=0;j<174;j++) {
        float x=g.range(-16.84f,16.84f),h=g.range(-.027f,.027f);
        worn(skin,g,[&](float u){return bilge(u,10,.4f)+V3{0,h,.0356f};},
             x,g.range(.012f,.081f),g.range(.0011f,.007f));
    }
    // A few bands of shell and weed at the old waterline are visible
    // above the slip. Clusters follow a wavering tide mark.
    for(int i=0;i<313;i++) {
        float x=g.range(-15.7f,15.7f);
        float wash=sinf(1.3f*x)+.44f*sinf(4.2f*x);
        if(wash<-.43f&&g.chance(.7f))continue;
        for(int k=0;k<g.range(1,8);k++) {
            float u=x+g.range(-.078f,.08f),h=g.range(.05f,.85f)+.129f*wash;
            V3 p=bilge(u,6,h);
            float r=g.range(.003f,.017f);
            if(g.chance(.34f)) post(pitching,p-Z*.003f,p+Z*(r*.87f),r,r*.56f,LIMESTONE,6,.001f,0x9a8763);
            else ellipsoid(pitching,p,{1.84f*r,r,r*.29f},LEAF,6,3,0xb4bca2);
        }
    }
    fitting(hull,std::move(skin),X,true);
    fitting(hull,std::move(spars));
    fitting(hull,std::move(inner),Y,true);
    fitting(hull,std::move(pitching),X,true);
}

// A flared opening leaves a real passage through the planking.
// The hide is turned under the ring and caught by eight small copper tacks.
Mesh opening() {
    Mesh m;
    auto shellAt=[](float x,float y) {return V3{x,y,.074f*y/.352f};};
    auto dir=[](int j){
        // Include the four corners of the panel among the radial samples.
        float t=TAU*(j%16)/16;
        if(j%4==2)t=(j/4)*PI*.5f+
            (j/4%2?atan2f(.3f,.176f):atan2f(.176f,.3f));
        return V3{cosf(t),sinf(t),0};
    };
    V3 n=normalize(V3{0,-.074f/.352f,1});
    auto rim=[&](int j,float r,float d) {
        V3 p=dir(j);
        return shellAt(p.x*r,p.y*r*.91f)+Z*d;
    };
    for(int j=0;j<16;j++) {
        auto edge=[&](int i) {
            V3 p=dir(i);
            float f=1.f/std::max(fabsf(p.x)/.3f,fabsf(p.y)/.176f);
            return shellAt(p.x*f,p.y*f);
        };
        V3 a=edge(j),b=edge(j+1),u=rim(j,.128f,0),v=rim(j+1,.128f,0),d=n*.054f;
        m.quad(a,b,v,u,DARK_WOOD,0xd2ad80);
        m.quad(u-d,v-d,b-d,a-d,DARK_WOOD,0xc6a485);
        m.quad(u,v,v-d,u-d,DARK_WOOD,0x6a5541);
        m.quad(a-d,b-d,b,a,DARK_WOOD,0xa8926c);
        auto cuff=[&](float r0,float h0,float r1,float h1,Tint tone) {
            m.quad(rim(j,r0,h0),rim(j+1,r0,h0),rim(j+1,r1,h1),rim(j,r1,h1),LEATHER,tone);
        };
        cuff(.151f,-.005f,.151f,.009f,0xb38461);
        cuff(.151f,.009f,.118f,.014f,0xb39877);
        cuff(.118f,.014f,.085f,.038f,0x966f53);
        cuff(.085f,.038f,.065f,.045f,0xcfad7c);
        cuff(.065f,.045f,.063f,.025f,0x734635);
        cuff(.063f,.025f,.122f,-.006f,0x886449);
        if(!(j%2)) peg(m,rim(j,.137f,.012f),n,.009f,BRONZE);
    }
    for(float dx:{-.229f,.229f})for(float dy:{-.119f,.119f})
        peg(m,shellAt(dx,dy),n,.013f,WOOD,0x796247);
    // Heel of the pin is let into the sill below the port.
    post(m,{.067f,-.197f,-.066f},{.067f,.108f,-.066f},.03f,.021f,WOOD,10,.004f);
    bind(m,{.067f,.057f,-.066f},Y,.024f,.006f,3);
    return m;
}
Mesh thole() {
    Mesh m;
    block(m,{.012f,-.067f,0},{.254f,.041f,.133f},DARK_WOOD,.009f,0xd3af8f);
    post(m,{.068f,-.194f,0},{.068f,.129f,0},.029f,.026f,WOOD,12,.005f,0xf9dcab);
    bind(m,{.068f,.078f,0},Y,.027f,.006f,3);
    // Cruck of leather round thole and loom. The shaft may swivel in it.
    for(float s:{-1.f,1.f}) {
        float z=s*.023f;
        tube(m,{{{.068f,.056f,z},.008f},{{.011f,.060f,z},.011f},{{-.04f,.047f,z},.011f},
                {{-.054f,.021f,z},.011f},{{-.05f,-.018f,z},.011f},
                {{-.032f,-.043f,z},.011f},{{.018f,-.049f,z},.012f},{{.063f,-.026f,z},.009f}},
                LEATHER,8,0xb09470);
    }
    for(float x:{-.081f,.112f}) peg(m,{x,-.047f,0},Y,.008f,BRONZE);
    return m;
}
// The bench is short. Each man has his own foot stretcher and pad.
Mesh bench(bool lower) {
    Mesh m;
    for(float x:{-.066f,.066f}) {
        block(m,{x,-.063f,0},{.13f,.051f,.509f},WOOD,.006f,0xe4c992);
        for(float z:{-.216f,.216f})peg(m,{x,-.038f,z},Y,.009f);
    }
    // A low stuffed cushion, fuller at its edge, thins under the sitter.
    std::vector<V3> pad;
    for(int z=0;z<=12;z++) for(int x=0;x<=8;x++) {
        float a=(x-4)/4.f,b=(z-6)/6.f;
        float t=1-std::max(fabsf(a),fabsf(b));
        pad.push_back({a*(.127f-.016f*powf(fabsf(b),4)),
                      -.034f+.038f*eased(t*4)+.002f*sinf(7*b+3*a),
                      -b*(.202f-.011f*powf(fabsf(a),4))});
    }
    sheet(m,9,13,pad,.041f,LEATHER,0xbc9068);
    for(float z:{-.155f,.155f}) {
        tube(m,{{{-.086f,-.011f,z},.008f},{{-.131f,-.039f,z},.008f},{{-.14f,-.071f,z},.008f},
                {{-.10f,-.09f,z},.008f},{{.111f,-.09f,z},.008f},{{.14f,-.07f,z},.008f},
                {{.13f,-.04f,z},.008f},{{.088f,-.01f,z},.008f}},ROPE,6,0xb89777);
    }
    if(lower) {
        block(m,{-.807f,-.214f,0},{.277f,.028f,.401f},WOOD,.003f,0xe0c79b);
        block(m,{-.93f,-.176f,0},{.033f,.054f,.408f},WOOD,.005f,0xdfc8a0);
        for(float z:{-.184f,.184f}) peg(m,{-.882f,-.20f,z},Y,.009f);
    } else {
        block(m,{-.567f,-.415f,0},{.277f,.054f,.505f},WOOD,.006f,0xe0c79b);
        block(m,{-.700f,-.354f,0},{.043f,.081f,.49f},WOOD,.01f,0xdfc8a0);
        for(float z:{-.216f,.216f}) peg(m,{-.66f,-.388f,z},Y,.011f);
    }
    return m;
}
Mesh outrigger() {
    Mesh m;
    V3 a{0,.917f,1.785f},b{0,1.384f,2.565f};
    beam(m,a,b,.103f,.117f,WOOD,.009f,0xe4c8a1);
    beam(m,{0,.625f,1.588f},{0,1.391f,2.532f},.084f,.084f,DARK_WOOD,.008f,0xc5a07e);
    for(float d:{-1.f,1.f}) {
        V3 c={0,1.165f,2.192f},e={d*.322f,1.394f,2.527f};
        beam(m,c,e,.059f,.077f,WOOD,.007f,0xbca182);
    }
    for(float y:{.641f,.934f,1.438f}) {
        V3 p={0,y,y<.7f?1.699f:y<1?1.976f:2.639f};
        peg(m,p,Z,.015f,BRONZE);
    }
    return m;
}
void Yard::gallery() {
    Mesh rails,braces;
    Rng g(seed+2);
    MeshId seats[]={stock(banks,bench(true),Z),stock(banks,bench(false),Z)};
    auto arch=stock(banks,outrigger());
    auto upperLock=stock(banks,thole());
    auto lowerLock=stock(banks,opening(),X);
    for(int k=0;k<3;k++) {
        auto t=ranks[k];
        int n=t.count/2;
        float l=t.pin(-n).x-.34f,r=t.pin(n).x+.68f;
        for(float sideSign:{-1.f,1.f}) {
            V3 d=Z*sideSign;
            plank(rails,{l,t.y-.13f,t.z+d.z*.216f},{r,t.y-.13f,t.z+d.z*.216f},
                  .064f,.093f,0xc7a584);
        }
        if(k>0) {
            ribband(rails,l,r,[&](float x){return V3{x,t.h-.141f,t.reach};},
                    .117f,.148f,WOOD,0xc4956c,.009f,1.3f);
        }
        if(k==2) {
            // A continuous lower stringer and the keyed, painted brow of
            // the outrigger. Knees land in the gap between the sweeps.
            ribband(rails,l,r,[&](float x){return V3{x,t.h-.255f,t.reach-.026f};},
                    .118f,.127f,DARK_WOOD,0x90654a,.01f,1.2f);
            for(int j=0;j<6;j++) {
                float a=mix(l,r,j/6.f),b=mix(l,r,(j+1)/6.f);
                ribband(rails,a,b,[&](float x){return V3{x,t.h-.201f,t.reach+.069f};},
                        .14f,.029f,RED_PAINT,shade(red,g.range(.66f,.99f)),.004f,2);
                for(float h:{-.062f,.062f}) {
                    ribband(rails,a,b,[&](float x){return V3{x,t.h-.201f+h,t.reach+.089f};},
                            .024f,.021f,PIGMENT,0xbe9a72,.002f,2);
                }
            }
            for(int j=0;j<329;j++) {
                float x=g.range(l,r-.18f),h=g.range(-.048f,.04f);
                worn(rails,g,[&](float u){return V3{u,t.h-.201f+h,t.reach+.085f};},
                     x,g.range(.013f,.15f),g.range(.0012f,.005f));
            }
        }
        for(int i=-n;i<=n;i++) {
            V3 s=t.sit(i),p=t.pin(i);
            for(Affine f:{Affine{},port}) {
                place(seats[k>0],banks,f*translate(s)*along({},Z),shade(WHITE,g.range(.63f,1)));
                if(k)place(upperLock,banks,f*translate(p));
                else place(lowerLock,banks,f*translate(p)*along({},X));
                if(k==2)place(arch,banks,f*translate(X*(p.x+.386f)),shade(WHITE,g.range(.71f,1)));
            }
            // A stepped frame is interrupted at the next lower loom.
            // Its uprights pair with the aft man's shorts to brace both.
            for(float d:{-1.f,1.f}) {
                float x=s.x-.553f,z=s.z+d*.216f;
                float foot=k==0?-.731f:k==1?(d<0?-.66f:-.351f):(d<0?.036f:.884f);
                if(k==2&&d<0)foot+=.14f*runout(x);
                beam(braces,{x,foot,z},{x,s.y-.119f,z},.07f,.068f,WOOD,.006f,0xc4a281,Z);
                if(k==0) beam(braces,{x,-.687f,.036f},{x,foot,z},.087f,.09f,DARK_WOOD);
                if(k==1 && d<0)beam(braces,{x,-.672f,.815f},{x,foot,z},.083f,.086f,DARK_WOOD);
                if(k) {
                    V3 top={x,s.y-.44f,z};
                    beam(braces,top-X*.109f,top+X*.09f,.082f,.053f,DARK_WOOD,.005f,0xebcbb1);
                    peg(braces,top+Z*.04f,Z,.012f);
                }
            }
            if(k==2) {
                beam(braces,{s.x-.553f,.934f,1.556f},{s.x-.553f,.934f,2.113f},
                     .076f,.093f,WOOD,.005f,0xf6c595);
            } else if(!k) {
                // The annular port insert occupies .6 m of the strake.
                float a=i==-n?-11.91f:p.x+.3f-step,b=p.x-.3f;
                sheathing(rails,g,8,a,b);
                if(i==n)sheathing(rails,g,8,p.x+.3f,11.91f);
            }
        }
    }
    fitting(banks,std::move(rails),X,true);
    fitting(banks,std::move(braces),Y,true);
}

// The facing is inlaid into the two sides of the bow. The contour is
// sampled on the plank itself so both points return into the outer skin.
V3 faceAt(float x,float h,float d) {
    V3 a=upper(x,0),b=upper(x,1);
    return mix(a,b,(h-a.y)/(b.y-a.y))+Z*d;
}
void eye(Mesh& m) {
    constexpr float x=15.44f,h=1.943f;
    for(int rim=0;rim<2;rim++) {
        std::vector<V3> contour;
        for(int j=0;j<=6;j++)for(int i=-18;i<=18;i++) {
            float u=i/18.2f,v=j/3.f-1,scale=rim?.84f:1.f;
            float height=h+scale*(.091f*u+v*.246f*powf(1-u*u,.83f));
            contour.push_back(faceAt(x+u*.528f*scale,height,.035f+rim*.018f-.015f*u*u));
        }
        sheet(m,37,7,contour,.037f,rim?MARBLE:DARK_WOOD,rim?0xfdeacd:0x382f28);
    }
    std::vector<Knot> brow;
    for(int i=-12;i<=12;i++) {
        float u=i/12.f;
        brow.push_back({faceAt(x+u*.592f,h+.122f+.096f*u+.202f*(1-u*u),.006f),.039f-.026f*u*u});
    }
    tube(m,brow,BLUE_PAINT,9,0x998268);
    V3 p=faceAt(x,h,.054f);
    V3 tangent=normalize(faceAt(x+.03f,h,0)-faceAt(x-.03f,h,0));
    V3 n=normalize(cross(tangent,Y));
    post(m,p-n*.026f,p+n*.008f,.151f,.144f,DARK_WOOD,28,.005f,tar);
    post(m,p,p+n*.015f,.119f,.115f,BRONZE,28,.004f);
    post(m,p+n*.014f,p+n*.022f,.074f,.073f,BLUE_PAINT,24,.004f,0x583f38);
    peg(m,p+n*.023f,n,.014f,BRONZE);
    for(float a:{-.444f,.444f}) peg(m,faceAt(x+a,h+.18f*a,.04f),n,.013f,BRONZE);
}
V3 bez(V3 a,V3 b,V3 c,V3 d,float t) {
    V3 p=mix(a,b,t),q=mix(b,c,t),r=mix(c,d,t);
    return mix(mix(p,q,t),mix(q,r,t),t);
}
void Yard::extremities() {
    Mesh ends,decor;
    eye(decor);
    for(float direction:{-1.f,1.f}) {
        bool stern=direction<0;
        float base=half-.026f,top=cap(half*direction);
        auto path=[&](float t) {
            V3 p={base*direction,rise(direction*half)+keel+.037f,0};
            V3 q={direction*(half+.142f),top-.21f,0};
            V3 r={direction*(half-(stern?1.065f:.566f)),top+(stern?.67f:.472f),0};
            if(t<.54f) return bez(p,p+Y*.197f,q-Y*.291f,q,t/.54f);
            return bez(q,q+V3{.077f*direction,stern?1.223f:.754f,0},
                       r+V3{-.093f*direction,stern?.622f:.384f,0},r,(t-.54f)/.46f);
        };
        auto edge=[&](float u) {
            return normalize(cross(path(u+.001f)-path(u-.001f),Z));
        };
        // Laminated, pegged timbers. Thin exposed arrises on the curl
        // keep a distinct line of light over the darker hardwood.
        for(int k=-1;k<=1;k++) {
            bend(ends,0,1,70,[&](float t) {
                float cut=1-.42f*t*t*t;
                V3 n=edge(t)*(.056f*cut),z=Z*((k==0?.147f:.124f)*cut),c=path(t)+n*(k*2.f);
                return cutCorners(c-n+z,c-n-z,c+n-z,c+n+z,.013f);
            },k==direction?RED_PAINT:k==0?WOOD:DARK_WOOD,
             k==0?0xa47d5e:k==direction?0x9b765a:0xdebb94,.0013f);
        }
        for(int j=1;j<=10;j++) {
            float u=j*.092f;
            peg(decor,path(u)+Z*(.147f*(1-.42f*u*u*u)),Z,.02f,BRONZE);
        }
        for(float t:{.133f,.533f,.715f}) {
            V3 d=normalize(path(t+.01f)-path(t-.01f));
            for(int j=-1;j<=1;j++) {
                V3 o=path(t)+d*(j*.028f),a=edge(t)*(.166f*(1-.4f*t*t*t)),b=Z*(.144f*(1-.4f*t*t*t));
                tube(ends,{{o+a*.84f+b,.014f},{o-a*.84f+b,.014f},{o-a+b*.81f,.014f},
                          {o-a-b*.81f,.014f},{o-a*.84f-b,.014f},{o+a*.84f-b,.014f},
                          {o+a-b*.81f,.014f},{o+a+b*.81f,.014f},{o+a*.84f+b,.014f}},ROPE,7,0x947457);
            }
        }
        // Carved fillet at the free end and a bronze through-pin.
        post(ends,path(.944f),path(1),.101f,.073f,DARK_WOOD,17,.021f);
        peg(decor,path(.939f)+Z*.098f,Z,.023f,BRONZE);
    }
    fitting(hull,std::move(ends),Y);
    fitting(hull,std::move(decor),X,true);
}
V3 cleat(float direction,float sign) {
    return {direction*15.57f,deck+.275f,.473f*sign};
}
void Yard::decks() {
    Mesh boards,transoms,deckGear;
    Rng g(seed+3);
    // The geometric sea runs through the whole bay at Y zero. Lay a
    // close-boarded inner sole just above it. The lowest row extends
    // both legs onto a batten on this sole beneath the next man's seat.
    auto sole=[](float x) {
        float h=std::max(.018f,rise(x)-.4f);
        int k=0;
        while(k<10&&side[k+1].y+rise(x)<h)k++;
        float u=(h-rise(x)-side[k].y)/(side[k+1].y-side[k].y);
        return V3{x,h,bilge(x,k,u).z-.024f};
    };
    for(int i=0;i<164;i++) {
        V3 a=sole(mix(-17.15f,17.15f,i/164.f)),b=sole(mix(-17.15f,17.15f,(i+1)/164.f));
        slab(transoms,a,b,point(port,b),point(port,a),.054f,WOOD,.003f,
             shade(0xcba979,g.range(.63f,.97f)));
        if(i>10&&i<154)for(float z:{-.79f,0.f,.79f}) {
            V3 p=mix(a,b,.5f);
            p.z*=z;
            peg(transoms,p,Y,.009f,WOOD,0x967866);
        }
    }
    for(float z:{-.84f,.84f})plank(boards,{-13.89f,-.084f,z},{13.89f,-.084f,z},
               .09f,.099f,0x8f735b,DARK_WOOD);
    // Cover planks are short and adzed to the changing breadth.
    for(float d:{-1.f,1.f}) {
        for(int i=0;i<17;i++) {
            float x=d*(13.487f+i*.166f),q=x+.0825f*d;
            float z=faceAt(q,deck,0).z;
            float za=faceAt(q-.081f,deck,0).z-.026f,zb=faceAt(q+.081f,deck,0).z-.026f;
            slab(boards,{q-.081f,deck,za},{q+.081f,deck,zb},{q+.081f,deck,-zb},{q-.081f,deck,-za},
                 .061f,WOOD,.006f,shade(0xffe6bd,g.range(.66f,.98f)));
            if(i%3==0) {
                block(transoms,{q,deck-.12f,0},{.127f,.127f,(z-.098f)*2},DARK_WOOD,.011f,0xddbb91);
                beam(deckGear,{q,-.68f+rise(q),0},{q,deck-.142f,0},.117f,.14f,WOOD,.008f,0xccac8d,Z);
                for(float sideSign:{1.f,-1.f}) beam(deckGear,{q,deck-.772f,0},
                    {q,deck-.135f,sideSign*z*.82f},.103f,.094f,WOOD,.009f,0xdcbea2);
            }
            for(float z0:{-.76f,.76f})peg(boards,{q,deck,z0*z},Y,.012f,WOOD,0x82684b);
        }
        for(float s:{-1.f,1.f}) {
            bend(deckGear,13.51f,16.31f,18,[&](float x) {
                V3 o=faceAt(d*x,deck-.116f,-.092f)*V3{1,1,s};
                V3 u=Z*.046f,v=Y*(.055f*d);
                return cutCorners(o+u-v,o+u+v,o-u+v,o-u-v,.009f);
            },WOOD,0xc79976);
            V3 c=cleat(d,s);
            post(deckGear,c-Y*.381f,c+Y*.14f,.082f,.063f,WOOD,14,.009f,0xd5aa7c);
            post(deckGear,c+V3{-.155f,.081f,0},c+V3{.155f,.081f,0},.031f,.031f,DARK_WOOD);
            block(deckGear,c-Y*.242f,{.232f,.067f,.21f},WOOD,.009f,0xd2ad84);
            for(float dx:{-.089f,.089f})peg(deckGear,c+V3{dx,-.21f,0},Y,.011f);
            bind(deckGear,c,Y,.079f,.013f,3);
            V3 previous;
            for(int j=0;j<4;j++) {
                V3 q=lip(d*(13.551f+.726f*j),.061f);
                q.z*=s;
                post(deckGear,q-Y*.12f,q+Y*.368f,.038f,.029f,WOOD,10,.006f,0xcaa884);
                if(j) {
                    beam(deckGear,previous+Y*.314f,q+Y*.314f,.067f,.061f,WOOD,.009f,0xd7b08a);
                    tie(deckGear,previous+Y*.146f,q+Y*.146f,.012f,.053f);
                }
                bind(deckGear,q+Y*.275f,Y,.034f,.008f,3);
                previous=q;
            }
        }
    }
    // Light fore-and-aft gangway. The central bay surrounds the mast
    // shoe all the way down to the keelson.
    for(float d:{-1.f,1.f}) {
        for(int i=0;i<7;i++) {
            float a=mix(-13.482f,13.482f,i/7.f)+.002f,b=mix(-13.482f,13.482f,(i+1)/7.f)-.002f;
            if(a<mastX&&b>mastX) {
                plank(boards,{a,deck-.029f,d*.141f},{mastX-.194f,deck-.029f,d*.141f},.278f,.058f,straw);
                a=mastX+.194f;
            }
            plank(boards,{a,deck-.029f,d*.141f},{b,deck-.029f,d*.141f},.278f,.058f,
                  shade(0xffdbac,g.range(.7f,.97f)));
        }
        for(float x:{mastX-.228f,mastX+.228f}) {
            block(boards,{x,deck+.02f,0},{.096f,.102f,.581f},DARK_WOOD,.009f);
            peg(boards,{x,deck+.071f,.19f*d},Y,.013f,BRONZE);
        }
        plank(boards,{-13.57f,deck-.115f,d*.204f},{13.57f,deck-.115f,d*.204f},.091f,.125f,0xaf8c66);
        block(boards,{mastX,deck-.008f,d*.228f},{.361f,.098f,.119f},DARK_WOOD,.009f);
        block(boards,{mastX,-.463f,d*.192f},{.61f,.202f,.088f},WOOD,.009f);
        block(boards,{mastX+d*.212f,-.462f,0},{.111f,.204f,.342f},WOOD,.007f);
    }
    for(int i=-8;i<=8;i++) {
        float x=step*2*i;
        block(transoms,{x,deck-.216f,0},{.126f,.106f,.556f},WOOD,.007f,0xbb9574);
        beam(deckGear,{x,-.573f,0},{x,deck-.241f,0},.147f,.145f,DARK_WOOD,.01f,0xffe2bc,Z);
        for(float d:{-1.f,1.f}) {
            peg(boards,{x,deck,.202f*d},Y,.012f,WOOD,0xa98a6c);
            beam(transoms,{x,deck-.586f,0},{x,deck-.221f,d*.19f},.083f,.074f,WOOD);
        }
    }
    fitting(hull,std::move(boards));
    fitting(hull,std::move(transoms),Z);
    fitting(hull,std::move(deckGear),Y);
    // Both people have a flat, clear standing area inside their rails.
    for(float d:{-1.f,1.f})
        w.anchors.push_back({"crew-galley",origin+V3{d*14.84f,deck,.273f},
                             PI*.5f-(d>0?.145f:.186f),underway});
}

// Blend a fed oval into a wider, thinner paddle. Ridges on both faces
// and a bevelled toe leave the driving face broad and its edges fine.
void blade(Mesh& m,float base,float len,float w,float r,Tint c) {
    struct Radius {float t,x,z;};
    Radius profile[]={{0,.97f,.41f},{.09f,1.f,.53f},{.24f,.87f,.86f},
                     {.53f,.66f,1.f},{.84f,.49f,.996f},{.965f,.43f,.926f},
                     {.996f,.37f,.79f},{1,.23f,.712f}};
    auto edge=[&](Radius a,int i) {
        float d=TAU*(i%20)/20,s=sinf(d);
        float rib=1-.39f*saturate(fabsf(s)*5.f)*eased(a.t*5.f);
        return V3{cosf(d)*r*a.x*rib,base+a.t*len,s*w*a.z};
    };
    for(int j=0;j<7;j++)for(int i=0;i<20;i++) {
        V3 a=edge(profile[j],i),b=edge(profile[j+1],i),
           d=edge(profile[j],i+1),e=edge(profile[j+1],i+1);
        m.quad(a,b,e,d,WOOD,shade(c,.79f+.2f*cosf(i*2.3f)));
        if(!j)m.tri(Y*base,a,d,WOOD,c);
        if(j==6)m.tri(Y*(base+len),e,b,DARK_WOOD,c);
    }
}
void Yard::steeringGear() {
    Mesh blades,bridge,upper;
    V3 a{-14.12f,3.211f,1.526f},b{-16.19f,-.772f,2.385f},d=normalize(b-a);
    auto yAt=[&](float y){return a+d*((y-a.y)/d.y);};
    V3 seat=yAt(2.237f);
    // Each quarter rudder has its own braced outer bearing.
    V3 base={seat.x,seat.y-.134f,0};
    beam(bridge,base,base+Z*2.061f,.203f,.154f,WOOD,.011f,0xce9963);
    beam(bridge,{seat.x,.858f,1.465f},seat+V3{0,-.142f,.269f},.112f,.124f,DARK_WOOD);
    for(float sideSign:{-1.f,1.f}) {
        V3 p=seat+Z*(sideSign*.146f);
        block(upper,p,{.176f,.234f,.082f},DARK_WOOD,.009f,0xdeb794);
        peg(upper,p+Y*.119f,Y,.023f,BRONZE);
    }
    fitting(steering,std::move(bridge),Z,true);
    fitting(steering,std::move(upper),Y,true);
    V3 x=normalize(cross(d,X));
    Affine f={x,d,cross(x,d),a};
    float l=length(b-a);
    lathe(blades,{},{{-.211f,.045f},{-.195f,.062f},{-.14f,.072f},{.07f,.071f},{.115f,.078f},
                     {.874f,.092f},{1.249f,.094f},{l-1.66f,.072f},{l-.869f,.057f}},WOOD,16,0xdcb381);
    blade(blades,l-1.43f,1.43f,.245f,.076f,0xbbaa8f);
    bind(blades,Y*(l-1.41f),Y,.075f,.009f,5);
    bind(blades,Y*.093f,Y,.077f,.01f,4);
    bind(blades,-Y*.075f,Y,.075f,.01f,3);
    auto id=stock(steering,std::move(blades));
    for(Affine sidePose:{Affine{},port})place(id,steering,sidePose*f,WHITE,false);
    Mesh tiller;
    V3 grip{-14.43f,deck+.89f,.533f};
    post(tiller,a+Z*.196f,grip,.052f,.029f,WOOD,13,.006f,0xffd29f);
    post(tiller,grip+Z*.027f,grip-Z*.111f,.028f,.023f,WOOD,12,.006f,0xe2b47b);
    bind(tiller,grip+normalize(a-grip)*.142f,a-grip,.034f,.005f,6);
    V3 p=yAt(seat.y);
    for(float dx:{-.046f,.046f}) {
        auto at=[&](float dy,float dz){return p+V3{dx,dy,dz};};
        tube(tiller,{{at(-.19f,.155f),.018f},{at(.096f,.165f),.018f},{at(.154f,.057f),.019f},
                     {at(.162f,0),.019f},{at(.132f,-.123f),.018f},{at(-.182f,-.16f),.018f}},
                     ROPE,9,0xb09980);
    }
    fitting(steering,std::move(tiller),Z,true,false);
    Mesh keeper;
    tie(keeper,grip,cleat(-1,1)+Y*.024f,.011f,.048f);
    bind(keeper,grip,Z,.03f,.009f,4);
    place(stock(steering,std::move(keeper)),steering,port,WHITE,false);
}

// Two hardwood cheeks leave a slot for the sheave. The lanyard turns
// under the sheave and the other line coils about the short standing end.
void tackle(Mesh& m,V3 c,V3 axis,float scaleFactor) {
    Mesh b;
    for(float sign:{-1.f,1.f}) {
        auto cover=translate(Z*(sign*.042f));
        std::vector<V3> q;
        for(int i=0;i<=12;i++) {
            float a=PI*(i+.28f)/12.56f;
            for(float d:{-1.f,1.f})q.push_back(point(cover,{.068f*d*sinf(a),-.123f*cosf(a),.011f*sign*sinf(a)}));
        }
        sheet(b,2,13,q,.019f,WOOD,sign>0?0xd5ac79:0x937454);
    }
    post(b,-Z*.062f,Z*.062f,.016f,.016f,BRONZE,10,.003f);
    post(b,-Z*.026f,Z*.014f,.048f,.048f,DARK_WOOD,17,.004f);
    std::vector<Knot> strop;
    for(int i=0;i<=22;i++) {
        V3 p=ring(TAU*(i%22)/22);
        strop.push_back({{.068f*p.x,.122f*p.z,0},.015f});
    }
    tube(b,strop,ROPE,7,0xa7896b);
    bind(b,Y*.105f,Y,.036f,.009f,4);
    append(m,b,along(c,axis)*scale(scaleFactor));
}
constexpr float yardHeight=7.62f;
V3 yard(float z) {return {mastX-.285f-.031f*z,yardHeight-.093f*sq(z/5.93f)+.027f*z,z};}
void Yard::rigging() {
    Mesh pole,bar,lines,cloth;
    V3 foot{mastX,0,0},head=foot+Y*11.84f;
    lathe(pole,foot,{{-.55f,.142f},{-.33f,.148f},{2.46f,.144f},{4.72f,.127f},
                    {7.17f,.118f},{11.46f,.085f},{11.82f,.081f},{11.86f,.073f}},
          WOOD,19,0xd1a578);
    for(float h:{2.52f,4.9f,7.58f,10.62f,11.22f,11.54f}) {
        float r=h<4?.149f:h<7?.134f:h<10?.12f:.091f;
        bind(pole,foot+Y*h,Y,r+.004f,.014f,h<5?7:5);
    }
    post(pole,head-Y*.19f,head+Y*.022f,.095f,.077f,DARK_WOOD,17,.01f);
    // Tied, opposed staves overlap at the middle of the yard.
    for(float d:{-1.f,1.f}) {
        std::vector<Knot> rod;
        for(int i=0;i<=36;i++) {
            float t=i/36.f,z=d*mix(-1.05f,6.03f,t);
            float r=mix(.084f,.042f,t*t);
            rod.push_back({yard(z)+Y*(d*.049f*(1-eased((t-.11f)*4.f))),r});
        }
        tube(bar,rod,WOOD,14,0xeac499);
        post(bar,yard(d*5.981f),yard(d*6.105f),.065f,.036f,DARK_WOOD,15,.006f);
        for(float u:{5.93f,5.55f,3.52f,1.27f}) {
            float r=.084f-.042f*sq((u+1.05f)/7.08f);
            bind(bar,yard(d*u),yard(1)-yard(-1),r+.006f,.012f,5);
        }
        V3 v=head-Y*(d<0?.26f:.594f)+X*(d*.086f);
        tie(lines,cleat(d,-1),v,.018f,.137f);
        // Lifts run to the ends of the yard. The divided falls return to
        // wooden blocks and then to the travelling sling at the mast head.
        auto sling=yard(3.52f*d);
        V3 a=yard(5.55f*d),b=head-Y*.633f+Z*(.091f*d);
        tie(lines,a,b,.012f,.129f);
        V3 q=mix(sling,b,.613f)-X*.094f;
        tackle(lines,q,b-sling,.916f);
        tie(lines,b,q,.017f,.035f);
        tie(lines,q,sling,.014f,.044f);
        tie(lines,q+X*.039f,foot+Y*7.574f-X*.113f,.012f,.044f);
        // Braces stop on the quarter bitts, clear of both steering oars.
        V3 v0=yard(5.93f*d),v1=cleat(-1,d);
        V3 u=mix(v0,v1,.084f)-Y*.085f;
        tie(lines,v0,u,.011f,.033f);
        tackle(lines,u,v0-v1,.964f);
        tie(lines,u,v1,.013f,.254f);
        for(int i:{-3,4}) {
            V3 anchor={ranks[2].pin(i).x+.378f,1.483f,2.611f*d};
            V3 crown=head-Y*(i>0?1.235f:.61f)+Z*(.073f*d);
            V3 top=mix(anchor,crown,.14f),lower=mix(anchor,crown,.058f);
            tackle(lines,top,crown-anchor,1.13f);
            tackle(lines,lower,anchor-crown,1.1f);
            tie(lines,crown,top,.017f,.068f);
            tie(lines,lower,anchor,.016f,.01f);
            for(float a:{-.04f,0.f,.04f}) tie(lines,lower+X*a,top+X*a,.009f,.006f);
            bind(lines,anchor-Z*(.032f*d),X,.112f,.015f,3);
        }
    }
    for(float z:{-.845f,-.351f,.351f,.845f})
        bind(bar,yard(z),Z,.129f,.015f,6);
    for(float h:{-.044f,.021f,.082f}) {
        tube(lines,{{yard(0)+V3{0,h,.116f},.018f},{yard(0)+V3{-.092f,h,.077f},.018f},
                    {yard(0)+V3{-.102f,h,0},.018f},{yard(0)+V3{-.078f,h,-.093f},.018f},
                    {foot+V3{0,yardHeight+h,-.136f},.018f},{foot+V3{.109f,yardHeight+h,-.064f},.018f},
                    {foot+V3{.129f,yardHeight+h,.013f},.018f},{foot+V3{.097f,yardHeight+h,.111f},.018f},
                    {yard(0)+V3{0,h,.116f},.018f}},ROPE,8,0xa18866);
    }

    // Bundled linen hangs lower and opens into multiple folds half-way
    // between adjacent gaskets. Follow the hem and the tail of each tie.
    Rng g(seed+5);
    constexpr int count=14,N=16;
    std::array<float,count+1> stop{};
    for(int i=0;i<=count;i++)
        stop[i]=mix(-5.423f,5.423f,i/float(count))+(i&&i<count?g.range(-.103f,.091f):0);
    for(int i=0;i<=count;i++) {
        float a=stop[i],b=stop[std::min(i+1,count)];
        for(float dz:{-.018f,.018f}) {
            V3 p=yard(a+dz);
            std::vector<Knot> path;
            for(int j=0;j<=22;j++) {
                V3 v=ring(TAU*(j%22)/22);
                path.push_back({p+V3{v.x*.115f,.205f*v.z-.111f,0},.012f});
            }
            tube(lines,path,ROPE,7,0xdbb48c);
        }
        V3 tieOff=yard(a)-Y*.307f;
        bind(lines,tieOff,Y,.025f,.008f,4);
        V3 end=tieOff-V3{g.range(.052f,.123f),g.range(.108f,.211f),g.range(.033f,.144f)};
        tube(lines,{{tieOff,.013f},{mix(tieOff,end,.43f)-Y*.031f,.011f},{end,.008f}},ROPE,7);
        if(i==count)break;
        float sag=g.range(.067f,.196f);
        auto fold=[&](int u,int v) {
            float t=u/float(N),f=sinf(PI*t),z=mix(a,b,t);
            float h=TAU*(v%40)/40+.122f*f;
            float crumple=1+f*(.165f*sinf(5*h+3*f+a)+.094f*cosf(9*h-4*t));
            float w=(.112f+.087f*f)*crumple;
            return yard(z)+V3{w*cosf(h)-.074f*f,
                   -.194f-sag*f+(.126f+f*.134f)*sinf(h)*crumple,0};
        };
        std::vector<V3> wrap;
        for(int j=40;j>=0;j--) for(int k=0;k<=N;k++)wrap.push_back(fold(k,j));
        sheet(cloth,N+1,41,wrap,.009f,SAIL,shade(0xfcebd8,g.range(.72f,.97f)));
        for(int j:{3,16,27,31}) {
            std::vector<Knot> hem;
            for(int k=0;k<=N;k++)hem.push_back({fold(k,j),j==27?.012f:.005f});
            tube(cloth,hem,j==27?OCHRE:SAIL,6,j==27?0xa56032:0xdabf9a);
        }
        for(int j:{18,23,32,36}) {
            std::vector<Knot> hem;
            for(int k=0;k<=N;k++) {
                float u=sinf(PI*k/N);
                hem.push_back({fold(k,j)+V3{j<27?-.009f:.009f,-.006f,0}*u,
                               .004f+.017f*u});
            }
            tube(cloth,hem,SAIL,9,shade(0xebd7ac,g.range(.8f,.97f)));
        }
        if(!i||i==count-1) {
            int k=i==0?0:N;
            V3 c=yard(stop[i==0?0:count])-Y*.194f;
            for(int j=0;j<40;j++) {
                V3 p=fold(k,j),q=fold(k,j+1);
                if(i==0)cloth.tri(c,q,p,SAIL,straw);
                else cloth.tri(c,p,q,SAIL,straw);
            }
        }
    }
    fitting(rig,std::move(pole),Y,false,false);
    fitting(rig,std::move(bar),Z,false,false);
    fitting(rig,std::move(lines),Y,false,false);
    fitting(rig,std::move(cloth),Z,false,false);
}

// Curved cross sections of the body and garments. Morph the section by a
// small, drifting set of folds as the cloth bunches around a belt or knee.
struct Form {float y,x,depth,width,pleat=0;};
void contour(Mesh& m,std::initializer_list<Form> section,Mat mat,Tint c,
             int slices=16,float phase=0,Affine f={}) {
    int count=int(section.size());
    std::vector<V3> p(slices*count),n(slices*count);
    auto atIndex=[&](int i,int j){return std::clamp(i,0,count-1)*slices+(j+slices)%slices;};
    for(int i=0;i<count;i++)for(int j=0;j<slices;j++) {
        auto r=section.begin()[i];
        float a=TAU*j/slices;
        float fold=1+r.pleat*(.62f*sinf(8*a+phase+2.66f*r.y)+.47f*cosf(11*a-2*phase-1.76f*r.y)
                            +.31f*sinf(5*a+6*r.y));
        p[atIndex(i,j)]=point(f,{r.x+cosf(a)*r.depth*fold,
                           r.y+r.pleat*.062f*sinf(6*a+phase),sinf(a)*r.width*fold});
    }
    for(int i=0;i<count;i++)for(int j=0;j<slices;j++) {
        V3 dx=p[atIndex(i+1,j)]-p[atIndex(i-1,j)],da=p[atIndex(i,j+1)]-p[atIndex(i,j-1)];
        n[atIndex(i,j)]=normalize(cross(dx,da));
    }
    auto tri=[&](int a,int b,int d){m.smooth(p[a],p[b],p[d],n[a],n[b],n[d],mat,c);};
    for(int i=0;i<count;i++)for(int j=0;j<slices;j++) {
        int a=atIndex(i,j),b=atIndex(i+1,j),d=atIndex(i,j+1),e=atIndex(i+1,j+1);
        if(i<count-1) {tri(a,b,e);tri(a,e,d);}
        if(!i||i==count-1) {
            auto r=section.begin()[i];
            m.tri(point(f,{r.x,r.y,0}),p[i?d:a],p[i?a:d],mat,c);
        }
    }
}
Mesh lowerBody(Tint fabric,Tint trim,float fold,bool lower) {
    Mesh m;
    for(float s:{-1.f,1.f}) {
        V3 hip={0,.106f,.091f*s},knee={-.374f,.121f,.109f*s};
        V3 ankle={lower?-.744f:-.506f,lower?-.117f:-.305f,.126f*s};
        contour(m,{{0,0,.068f,.069f},{.076f,0,.081f,.07f},{.206f,0,.069f,.061f},
                   {.319f,0,.061f,.057f},{.384f,.003f,.062f,.056f},{.414f,0,.042f,.039f}},
                SKIN,WHITE,14,0,along(hip,knee-hip));
        contour(m,{{-.044f,.006f,.039f,.034f},{-.013f,.002f,.056f,.052f},
                   {.044f,.002f,.056f,.047f},{.103f,.012f,.058f,.049f},
                   {.161f,.019f,.062f,.052f},{.232f,.016f,.048f,.044f},
                   {.346f,.009f,.032f,.029f},{.402f,.002f,.03f,.031f},
                   {.445f,0,.034f,.032f},{.461f,0,.023f,.022f}},
                SKIN,0xf7e6d4,16,0,along(knee,ankle-knee)*scale({1,length(ankle-knee)/.445f,1}));
        // Layered sandal sole on the foot stretcher with a leather Y strap.
        V3 foot={lower?-.806f:-.568f,lower?-.2f:-.388f,s*.123f};
        contour(m,{{0,0,.112f,.038f},{.006f,-.003f,.119f,.044f},{.016f,-.003f,.114f,.041f}},
                LEATHER,0x88705b,16,0,translate(foot));
        contour(m,{{.012f,0,.112f,.042f},{.037f,-.004f,.11f,.043f},
                   {.052f,.029f,.069f,.041f},{.078f,.059f,.043f,.034f},{.11f,.058f,.026f,.027f}},
                SKIN,0xffeddb,16,0,translate(foot));
        for(float z:{-.042f,.042f})
            tube(m,{{foot+V3{-.051f,.016f,z},.008f},{foot+V3{-.052f,.046f,z*.44f},.008f},
                  {foot+V3{-.027f,.054f,0},.008f},{foot+V3{.071f,.088f,z*.8f},.008f}},
                 LEATHER,6,0x9a6c52);
        bind(m,foot+V3{.061f,.091f,0},Y,.037f,.006f,2,0x9a6c52,LEATHER);
    }
    Affine a=along({-.331f,.12f,0},X);
    contour(m,{{.022f,-.003f,.119f,.211f,.065f},{.063f,-.009f,.126f,.207f,.07f},
               {.165f,-.011f,.136f,.21f,.067f},{.262f,-.01f,.134f,.203f,.064f},
               {.347f,-.01f,.129f,.201f,.054f},{.414f,-.023f,.101f,.146f,.075f},
               {.444f,-.026f,.065f,.096f,.041f}},
            FABRIC,fabric,36,fold,a);
    contour(m,{{.016f,-.003f,.119f,.212f,.065f},{.024f,-.004f,.124f,.214f,.067f},
               {.043f,-.007f,.126f,.212f,.07f}},FABRIC,trim,36,fold,a);
    // Folds pool over the cushion. The return goes under the moving
    // sash on either side of the hip pivot, including at full reach.
    contour(m,{{.026f,-.013f,.11f,.155f,.061f},{.054f,-.005f,.127f,.185f,.055f},
               {.12f,-.008f,.145f,.195f,.058f},{.166f,-.008f,.147f,.192f,.082f},
               {.203f,-.007f,.135f,.181f,.092f},{.242f,-.024f,.107f,.133f,.091f},
               {.257f,-.021f,.093f,.124f,.053f}},FABRIC,fabric,36,fold);
    return m;
}
void head(Mesh& m,Rng& g,int k,float q) {
    // The raised eyebrow, cheek, mouth and receding jaw are separate
    // landmarks. A lock sits in front of the ear under the band.
    contour(m,{{.692f,-.067f,.037f,.05f},{.707f,-.043f,.065f,.066f},{.748f,-.032f,.083f,.079f},
               {.79f,-.02f,.096f,.085f},{.839f,-.014f,.097f,.088f},{.88f,-.009f,.095f,.087f},
               {.92f,-.01f,.086f,.079f},{.964f,-.012f,.053f,.052f}},
            SKIN,0xfdf3ec,21);
    contour(m,{{.752f,-.119f,.012f,.015f},{.765f,-.125f,.019f,.016f},
               {.797f,-.114f,.013f,.011f},{.826f,-.107f,.005f,.008f}},SKIN,WHITE,9);
    for(float s:{-1.f,1.f}) {
        V3 ear={.001f,.784f,s*.082f};
        ellipsoid(m,ear,{.02f,.033f,.012f},SKIN,9,6,0xe69778);
        tube(m,{{ear+V3{.006f,-.015f,s*.012f},.005f},
                {ear+V3{.01f,.011f,s*.011f},.006f},
                {ear+V3{-.009f,.014f,s*.008f},.005f}},SKIN,6,0xffd3b6);
        tube(m,{{{-.109f,.821f,.017f*s},.006f},{{-.106f,.825f,.037f*s},.007f},
                {{-.091f,.818f,.058f*s},.003f}},HAIR,6,0xbf9d80);
        tube(m,{{{-.111f,.798f,.019f*s},.002f},{{-.107f,.799f,.035f*s},.004f},
                {{-.098f,.797f,.052f*s},.002f}},HAIR,6);
    }
    tube(m,{{{-.107f,.732f,-.02f},.002f},{{-.113f,.73f,0},.005f},
            {{-.108f,.734f,.021f},.002f}},SKIN,7,0xb05d45);
    Tint hair=k%3==1?0xd6ae95:k%3==0?0x957f65:0x685855;
    contour(m,{{.738f,.047f,.036f,.054f,.043f},{.812f,.032f,.069f,.084f,.061f},
               {.861f,-.006f,.109f,.098f,.05f},{.916f,-.009f,.103f,.096f,.051f},
               {.951f,-.012f,.083f,.081f,.05f},{.968f,-.01f,.063f,.061f,.037f},
               {.978f,-.013f,.028f,.03f,.031f}},
            HAIR,hair,26,q);
    for(int j=0;j<37;j++) {
        float a=TAU*j/37,b=a+g.range(.03f,.41f),t=cosf(a),r=g.range(.009f,.02f);
        V3 crown={-.016f,.969f,0};
        V3 fall=V3{-.006f,.822f-.051f*t,0}+ring(b)*.093f;
        if(t>-.01f)fall.y-=g.range(.009f,k%3?.081f:.011f);
        if(k%3==0) {fall.y=mix(.821f,fall.y,.37f);r*=.71f;}
        tube(m,{{crown+ring(a)*.019f,r*.63f},{crown+ring(a)*.074f-Y*.038f,r*.91f},
                {crown+ring(b-.04f)*.096f-Y*.089f,r},{fall,r*.78f},
                {fall-ring(b)*.013f-Y*.017f,r*.22f}},HAIR,7,shade(hair,g.range(.62f,.98f)));
    }
    if(k%5==1) {
        // A small twist tied high enough to stay off the nape.
        for(int j=0;j<13;j++) {
            V3 a={.088f,.871f,0},b={.129f,.897f,0};
            V3 u=ring(TAU*j/13);
            V3 r=Y*u.x+Z*u.z;
            tube(m,{{a+r*.017f,.011f},{b+r*.044f,.016f},
                    {b+r*.037f+X*.032f,.014f},{b+r*.009f+X*.042f,.011f}},
                 HAIR,8,shade(hair,.54f+.42f*g.unit()));
        }
        bind(m,{.111f,.887f,0},X+Y*.5f,.039f,.005f,2,0xd69973,FABRIC);
    }
    if(k%3) {
        contour(m,{{k%2?.65f:.676f,-.069f,.031f,.03f,.13f},{.682f,-.052f,.061f,.056f,.055f},
                   {.711f,-.046f,.069f,.072f,.079f},{.737f,-.026f,.08f,.077f,.071f}},
                HAIR,hair,24,q);
        for(int j=-11;j<=11;j++) {
            float a=PI+j*.117f;
            V3 root={-.034f,.718f+fabsf(j)*.005f,0};
            V3 beard=root+ring(a)*.078f;
            tube(m,{{beard+Y*(j*j*.00032f+.004f),.005f},{beard,.008f},
                    {beard+X*.006f-Y*(k%2?.034f:.021f),.01f},
                    {beard+X*.019f-Y*(k%2?.06f:.034f),.003f}},
                 HAIR,7,shade(hair,g.range(.55f,1)));
        }
    }
    if(k%4==1||k%4==2) {
        std::vector<Knot> band;
        for(int j=0;j<=25;j++) {
            float a=TAU*(j%25)/25;
            band.push_back({V3{-.01f,.864f-.018f*cosf(a),0}+ring(a)*V3{.119f,0,.113f},.012f});
        }
        tube(m,band,FABRIC,8,k%2?0xca9966:0xf6dab9);
        tube(m,{{{.09f,.851f,0},.019f},{{.12f,.833f,.013f},.016f},{{.12f,.762f,-.01f},.008f}},
             FABRIC,8,0xceaa80);
    }
}
Mesh chest(int k,Tint fabric,Tint trim,float phase) {
    Rng g(seed+21+k);
    Mesh m,b;
    contour(m,{{.158f,0,.091f,.124f},{.34f,.003f,.102f,.131f},
               {.495f,-.006f,.122f,.168f},{.585f,-.004f,.118f,.207f},
               {.62f,.005f,.104f,.211f},{.644f,.004f,.089f,.192f},{.657f,.002f,.08f,.147f},
               {.669f,.003f,.073f,.078f},{.735f,.001f,.066f,.063f},{.778f,.012f,.042f,.05f}},SKIN,WHITE,20);
    contour(m,{{.093f,.014f,.123f,.164f,.061f},{.147f,.004f,.139f,.176f,.072f},
               {.186f,-.006f,.132f,.163f,.094f},{.231f,-.006f,.114f,.146f,.066f},
               {.256f,-.002f,.12f,.143f,.083f},{.28f,.002f,.149f,.178f,.099f},
               {.322f,.002f,.138f,.165f,.114f},{.403f,.001f,.131f,.181f,.114f},
               {.478f,.001f,.139f,.19f,.101f},{.521f,-.006f,.14f,.193f,.079f},
               {.544f,-.008f,.135f,.187f,.064f}},
            FABRIC,fabric,44,phase);
    for(float s:{-1.f,1.f}) {
        if(k%2&&s>0)continue;
        std::vector<V3> drape;
        for(int i=0;i<=18;i++)for(int j=0;j<=8;j++) {
            float t=i/18.f,v=j/8.f,phi=t*PI,depth=.129f+.008f*sinf(13*v+6*t+phase);
            drape.push_back({-cosf(phi)*depth,.495f+sinf(phi)*(.178f+.011f*sinf(11*v-4*t)),
                     s*(.033f+.088f*v+.054f*sinf(phi)+.021f*sinf(5*t+v))});
        }
        sheet(m,9,19,drape,.014f,FABRIC,fabric);
        float z=s*.137f;
        tube(m,{{{-.083f,.64f,z-.028f},.009f},{{-.011f,.681f,z},.011f},
                {{.069f,.655f,z+.022f},.008f}},FABRIC,7,trim);
        post(m,{-.062f,.64f,z},{-.062f,.673f,z},.017f,.014f,BRONZE,10,.004f);
    }
    contour(m,{{.196f,-.003f,.14f,.18f,.036f},{.226f,-.003f,.139f,.174f,.049f},
               {.255f,0,.136f,.167f,.039f},{.266f,.001f,.139f,.173f,.051f}},
            FABRIC,trim,24,phase);
    tube(m,{{{-.122f,.234f,.054f},.016f},{{-.134f,.24f,.029f},.021f},
            {{-.162f,.194f,.018f},.015f},{{-.181f,.15f,.03f},.009f}},
         FABRIC,8,trim);
    head(b,g,k,phase);
    append(m,b,translate(Y*.726f)*rotY(g.range(-.39f,.42f))*rotZ(g.range(-.07f,.181f))*translate(-Y*.726f));
    return m;
}
Mesh upperArm() {
    Mesh m;
    contour(m,{{-.067f,0,.012f,.014f},{-.057f,0,.039f,.04f},{-.033f,0,.057f,.058f},
               {0,.001f,.069f,.067f},{.033f,.002f,.067f,.065f},
               {.089f,.004f,.054f,.058f},{.147f,.007f,.059f,.051f},{.203f,.004f,.053f,.049f},
               {.26f,.001f,.039f,.037f},{.297f,-.003f,.039f,.042f},{.324f,-.002f,.025f,.027f}},
            SKIN,0xfde9d8,16);
    return m;
}
Mesh forearm() {
    Mesh m;
    contour(m,{{-.034f,-.003f,.023f,.021f},{-.011f,0,.043f,.04f},{.048f,.004f,.047f,.046f},
               {.085f,.003f,.048f,.042f},{.143f,.004f,.04f,.037f},{.217f,.002f,.029f,.026f},
               {.256f,0,.027f,.031f},{.283f,0,.029f,.034f},{.307f,0,.024f,.029f},
               {.327f,.003f,.016f,.017f}},SKIN,WHITE,15);
    return m;
}
Mesh fingers(float s) {
    Mesh m;
    // Palm faces the loom, fingers close over the top and thumb under.
    contour(m,{{-.05f,.025f,.013f,.016f},{-.032f,.034f,.021f,.029f},
               {.012f,.039f,.028f,.032f},{.038f,.034f,.023f,.029f},{.05f,.03f,.011f,.015f}},
            SKIN,WHITE,13);
    for(int i=0;i<4;i++) {
        float y=s*(-.029f+i*.019f);
        tube(m,{{{.036f,y,-.021f},.013f},{{.008f,y,-.029f},.012f},
                {{-.017f,y,-.022f},.011f},{{-.029f,y,-.003f},.01f},{{-.023f,y,.016f},.008f}},
             SKIN,7,0xffecda);
    }
    tube(m,{{{.047f,-s*.018f,.012f},.019f},{{.014f,-s*.039f,.025f},.016f},
            {{-.006f,-s*.056f,.021f},.011f}},SKIN,8);
    return m;
}

Mesh sweep(Tier t) {
    Mesh m;
    float stop=-t.lever-.23f;
    lathe(m,{},{{stop,.021f},{stop+.009f,.026f},{stop+.022f,.026f},
          {stop+.029f,.022f},{stop+.401f,.022f},{stop+.43f,.031f},
          {-.431f,.045f},{-.15f,.04f},{.16f,.04f},{.763f,.037f},
          {t.outer-.83f,.03f},{t.outer-.41f,.026f}},WOOD,15,0xffdfa8);
    lathe(m,{},{{-.095f,.041f},{-.087f,.046f},{.064f,.046f},{.074f,.042f}},
          LEATHER,15,0x724d3a);
    for(float p:{-.123f,.097f})bind(m,Y*p,Y,.042f,.0056f,4,0xaf9068);
    bind(m,Y*(stop+.462f),Y,.034f,.0055f,5);
    // A short, interrupted painted band below the handle and darkened
    // scuffing over the shoulder and the working edge of the blade.
    lathe(m,{},{{.234f,.04f},{.239f,.041f},{.287f,.041f},{.289f,.04f}},RED_PAINT,13);
    blade(m,t.outer-.775f,.775f,.094f,.032f,0xe4c8a7);
    bind(m,Y*(t.outer-.77f),Y,.034f,.0046f,5,0xc4a579);
    return m;
}
struct Stroke {
    Affine body,loom;
    Affine arm[2],fore[2],hand[2];
    V3 toe;
};
float timeOffset(int i,int k,int d) {
    return .0017f*i+.007f*d+.029f*sinf(3.1f*i+5.2f*k+1.33f*d);
}
// A single 2.4 second cycle fills bar five. The pin and butt never slide.
// The loom sweeps aft on the drive, lifts and feathers on the return. The
// two hands travel different arcs. Solve the elbow triangle independently
// at each hand rather than rotating the arms with the whole figure.
Stroke stroke(Tier t,float a,float stature=1) {
    Stroke k;
    // All three tiers bury 750 mm of blade at mid-drive even though
    // their tholes stand at different heights. At mid-recovery the toe
    // clears still water by 228 mm. Contact is at cos(a) = 0.
    float s=sinf(a),c=cosf(a);
    float depth=.75f*t.h/(t.outer-.75f);
    float plunge=.5f*c*((depth+.228f)+(depth-.228f)*c);
    float dx=-.828f*s/t.outer,dy=-(t.h+plunge)/t.outer;
    V3 d={dx,dy,sqrtf(std::max(0.f,1-dx*dx-dy*dy))};
    V3 p=t.pin(0)-t.sit(0);
    V3 x=normalize(cross(Y,d));
    k.loom=Affine{x,d,cross(x,d),p}*rotY(.82f*eased((.05f-c)*1.34f));
    k.toe=p+d*t.outer;
    k.body=translate(Y*.14f)*rotZ(-.339f*s+.05f)*scale({1,stature,1})*translate(-Y*.14f);
    for(int i=0;i<2;i++) {
        float sideSign=2*i-1;
        V3 shoulder=point(k.body,{-.006f,.595f,.182f*sideSign});
        k.hand[i]=k.loom*translate(Y*(-t.lever+.134f*sideSign));
        V3 palm=point(k.hand[i],X*.041f);
        V3 u=normalize(palm-shoulder);
        float D=length(palm-shoulder);
        constexpr float humerus=.299f,forearm=.319f;
        if(D>=humerus+forearm)throw std::logic_error("galley handle outside reach");
        float alongArm=(sq(humerus)+sq(D)-sq(forearm))/(2*D);
        V3 bend={.44f,-1,.367f*sideSign};
        V3 b=normalize(bend-u*dot(bend,u));
        V3 elbow=shoulder+u*alongArm+b*sqrtf(sq(humerus)-sq(alongArm));
        k.arm[i]=along(shoulder,elbow-shoulder);
        k.fore[i]=along(elbow,palm-elbow);
    }
    return k;
}
void movePart(Scene& scene,MeshId id,Affine pose,Label tag,Tint c,const Cycle& keys,float phase) {
    uint32_t idx=scene.place(id,pose,INHERIT,c,underway,tag);
    scene.animate(idx,keys,1.f/2.4f,phase);
}
void Yard::crew() {
    constexpr Tint cloth[]={0xe6c698,0x9f7145,0xbfc6b8,0xd7d2ae,0x725943,0x33485d,
                            0xffecbd,0xd6b682,0x883920,0xe2d6b7,0xbab495,0x536766};
    constexpr Tint belt[]={0x8a3219,0x583926,0x253956,0x7e5729,0xc49a6b};
    MeshId seated[2][12],bodies[12];
    for(int i=0;i<12;i++) {
        float u=i*1.091f;
        for(int j=0;j<2;j++) seated[j][i]=stock(rowers,lowerBody(cloth[i],belt[i%5],u,j==0));
        bodies[i]=stock(rowers,chest(i,cloth[i],belt[i%5],u));
    }
    MeshId upper=stock(rowers,upperArm()),fore=stock(rowers,forearm());
    MeshId grip[]={stock(rowers,fingers(-1)),stock(rowers,fingers(1))};
    for(int tier=0;tier<3;tier++) {
        auto t=ranks[tier];
        MeshId loom=stock(oars,sweep(t));
        Cycle bodiesAt[3],paddles,arms[3][2],forearms[3][2],hands[2];
        for(int size=0;size<3;size++)for(int j=0;j<cycle;j++) {
            auto k=stroke(t,TAU*j/cycle,.943f+size*.054f);
            bodiesAt[size][j]=k.body;paddles[j]=k.loom;
            for(int h=0;h<2;h++) {
                arms[size][h][j]=k.arm[h];forearms[size][h][j]=k.fore[h];hands[h][j]=k.hand[h];
            }
        }
        for(int d:{1,-1}) {
            Rng g(seed+36+7*tier+d);
            for(int i=-t.count/2;i<=t.count/2;i++) {
                int variant=int(g.index(12));
                int size=int(g.index(3));
                Affine pose=translate(origin)*(d<0?port:Affine{})*translate(t.sit(i));
                Tint c=tint(V3{1,g.range(.76f,1),g.range(.72f,1)}*g.range(.66f,1));
                float phase=timeOffset(i,tier,d);
                w.s.place(seated[tier>0][variant],pose,INHERIT,c,underway,rowers);
                movePart(w.s,bodies[variant],pose,rowers,c,bodiesAt[size],phase);
                for(int j=0;j<2;j++) {
                    movePart(w.s,upper,pose,rowers,c,arms[size][j],phase);
                    movePart(w.s,fore,pose,rowers,c,forearms[size][j],phase);
                    movePart(w.s,grip[j],pose,rowers,c,hands[j],phase);
                }
                movePart(w.s,loom,pose,oars,shade(WHITE,g.range(.75f,1)),paddles,phase);
            }
        }
    }
}

// A removable shore. The face of the pad follows the tangent of the
// fifth strake, while the foot bears on the side way at Z 1.95.
Mesh prop(Mesh& crossGrain) {
    Mesh m;
    V3 p=bilge(0,4,.5f),t=normalize(side[5]-side[4]),n=cross(X,t);
    V3 foot={0,keel+.103f,1.951f};
    block(crossGrain,{0,keel+.052f,1.947f},{.761f,.104f,.301f},WOOD,.009f,0xad8765);
    beam(crossGrain,p-t*.112f+n*.055f,p+t*.112f+n*.055f,.444f,.11f,DARK_WOOD,.006f,0xe1c196,n);
    V3 shoulder=p+n*.077f;
    beam(m,foot,shoulder,.282f,.193f,WOOD,.014f,0xf0cc91);
    for(float s:{-.227f,.227f}) {
        V3 a=foot+X*s;
        beam(m,a,a+V3{0,.209f,-.201f},.119f,.124f,WOOD,.009f,0xa27e58);
        peg(m,a+Z*.13f-Y*.042f,Z,.019f,BRONZE);
        peg(m,shoulder+X*(s*.947f),X*signNZ(s),.018f);
    }
    V3 a=foot+V3{-.19f,0,.108f};
    slab(crossGrain,a,a+Y*.147f,a+Y*.042f-Z*.186f,a-Z*.187f,.379f,WOOD,.007f,0xffdeac);
    post(m,foot-Z*.111f,foot+Z*.137f,.032f,.032f,DARK_WOOD,11,.006f);
    V3 bolt=foot+V3{0,.111f,-.098f};
    post(m,bolt-X*.323f,bolt+X*.323f,.026f,.029f,DARK_WOOD,12,.005f);
    for(float s:{-.304f,.304f})
        block(m,bolt+X*s,{.023f,.048f,.098f},WOOD,.006f,0xeac38d);
    for(float x:{-.327f,.327f})peg(m,{x,keel+.104f,1.931f},Y,.021f,DARK_WOOD);
    return m;
}
void Yard::ways() {
    Mesh endCuts;
    V3 grain=normalize(Y*.38f-Z*.648f);
    MeshId cradle=stock(shores,prop(endCuts),grain);
    MeshId wedges=stock(shores,std::move(endCuts),X);
    Mesh shoreEnd;
    // Two cheeks key round the shoe. Both land within the half-metre way.
    block(shoreEnd,{0,keel+.055f,.17f},{.794f,.11f,.102f},DARK_WOOD,.006f,0x997655);
    for(float x:{-.298f,.286f}) {
        post(shoreEnd,{x,keel-.073f,.17f},{x,keel+.134f,.17f},.021f,.02f,WOOD,10,.004f);
        block(shoreEnd,{x,keel+.128f,.17f},{.113f,.017f,.041f},WOOD,.003f,0xb58866);
    }
    MeshId key=stock(shores,std::move(shoreEnd),X);
    for(auto& b:dry) {
        Rng g(seed+74+b.index);
        for(int d:{-1,1}) {
            Affine f=b.vessel*(d==1?Affine{}:port);
            for(int j=-3;j<=3;j++) {
                float x=j*3.432f+.046f;
                Tint c=shade(WHITE,g.range(.61f,.99f));
                w.s.place(cradle,f*translate(X*x)*along({},grain),INHERIT,c);
                w.s.place(wedges,f*translate(X*x)*along({},X),INHERIT,c);
                if(abs(j)==3)w.s.place(key,f*translate(X*x)*along({},X));
            }
            // A belaying pin at the quarter, two turns on the uphill stop
            // and a short seizing. Build the fall in its own vessel frame.
            Mesh pin;
            V3 p=faceAt(-15.35f,1.71f,.16f);
            post(pin,p-Z*.345f,p+Z*.138f,.094f,.084f,DARK_WOOD,14,.01f,0xe5c59d);
            post(pin,p+Z*.084f,p+Z*.128f,.139f,.122f,WOOD,13,.008f,0xc4905b);
            bind(pin,p,Z,.11f,.023f,3);
            V3 lead=p+V3{-.087f,.075f,.019f};
            Affine local=inverse(f)*b.way;
            auto halt=[&](float x,float y,float t){return point(local,{-d*(.88f+x),y,-41.18f+t});};
            V3 lower=halt(.166f,.424f,.221f);
            tie(pin,lead,lower,.026f,.033f);
            tie(pin,p+V3{-.064f,.081f,-.029f},halt(-.168f,.423f,.217f),.024f,.05f);
            std::vector<Knot> turns{{lower,.026f}};
            for(int j=0;j<2;j++) {
                float y=.425f-j*.05f;
                turns.push_back({halt(.165f,y,-.207f),.025f});
                turns.push_back({halt(.129f,y,-.257f),.025f});
                turns.push_back({halt(-.125f,y,-.257f),.025f});
                turns.push_back({halt(-.166f,y,-.204f),.025f});
                turns.push_back({halt(-.166f,y,.216f),.025f});
                turns.push_back({halt(-.123f,y,.259f),.025f});
                turns.push_back({halt(.124f,y,.259f),.025f});
                turns.push_back({halt(.166f,y,.21f),.025f});
            }
            tube(pin,turns,ROPE,8,0xb19b76);
            bind(pin,mix(lead,lower,.114f)-Y*.015f,lower-lead,.059f,.011f,8,0x9f8062);
            w.s.place(stock(shores,std::move(pin)),f);
        }
    }
}
// Closest approach of two blade centrelines in the coordinated stroke.
// Clip to both segments. A corner pair can be closer than the endpoints
// at the same distance from the loom.
float bladeGap(V3 a,V3 u,V3 b,V3 v) {
    float q=dot(u,v),x=dot(a-b,u),y=dot(a-b,v),det=1-q*q;
    float s=det>.000001f?clamp((q*y-x)/det,0,.775f):0;
    float t=clamp(y+q*s,0,.775f);
    s=clamp(q*t-x,0,.775f);
    return length(a+u*s-b-v*t);
}
void Yard::contacts() {
    // The stern is the last crossing of the wearing shoe and still water.
    float end=12.f+(half-12.f)*cbrtf(-keel/1.67f);
    float wl=2*bilge(0,6,.195f/.229f).z;
    w.s.wakes.push_back({origin-X*end,wl,speed,27.2f});
    w.occupy(-103.7f,203.77f,3.7f,216.23f);
    // Check the whole route including the two blade-tip alleys, the keel
    // just before it starts its rise, and the inner edge of each mole.
    for(int i=0;i<=214;i++)for(int j=-12;j<=12;j++) {
        float x=-103.5f+.5f*i,z=origin.z+j*.5f;
        if(ground(x,z)>keel-.6f) throw std::logic_error("insufficient galley depth");
    }
    for(int i=288;i<360;i++) {
        Camera c=sampleFilm(i);
        if(c.eye.z-origin.z<27)throw std::logic_error("lens inside galley lane");
    }
    for(int j=0;j<cycle*2;j++)for(int d:{-1,1}) {
        struct Oar {V3 toe,dir;};
        Oar bank[3][31];
        for(int k=0;k<3;k++) {
            auto t=ranks[k];
            for(int i=-t.count/2;i<=t.count/2;i++) {
                Stroke s=stroke(t,PI*j/cycle+timeOffset(i,k,d));
                bank[k][i+15]={t.sit(i)+s.toe,-s.loom.y};
            }
        }
        for(int k=0;k<3;k++)for(int m=k+1;m<3;m++)
            for(int i=-ranks[k].count/2;i<=ranks[k].count/2;i++)for(int l=i-1;l<=i+1;l++) {
                if(abs(l)>ranks[m].count/2)continue;
                auto a=bank[k][i+15],b=bank[m][l+15];
                if(bladeGap(a.toe,a.dir,b.toe,b.dir)<.193f)
                    throw std::logic_error("insufficient separation between galley blades");
            }
    }
    for(auto& b:dry) {
        auto inv=inverse(b.way);
        for(float x:{-12.f,-7.f,0.f,7.f,12.f})for(float z:{-1.95f,0.f,1.95f}) {
            V3 p=point(b.vessel,{x,keel,z});
            if(fabsf(point(inv,p).y)>.0001f||p.y<ground(p.x,p.z))
                throw std::logic_error("galley misses way");
        }
    }
}
void Yard::views() {
    auto see=[&](std::string name,V3 p,V3 q,float angle) {
        w.view("galleys-"+name,origin+p,origin+q,angle);
    };
    see("hull-face",{1.5f,6,43},{0,4.6f,0},30);
    see("hull-oblique",{26,13,24},{3,2,0},34);
    see("hull-join",{19.4f,1.43f,4.02f},{15.31f,1.53f,.7f},36);
    see("hull-detail",{17.56f,2.59f,2.79f},{15.55f,2.05f,.89f},31);
    see("hull-keel",{-20,-3.35f,3.8f},{-11,-.52f,.3f},31);
    see("hull-stern",{-20,4.02f,5.14f},{-16.2f,3,0},36);
    see("hull-wake",{-29,14.1f,17},{-20,.5f,0},41);
    see("banks-face",{4,3.41f,18},{.2f,1.37f,0},38);
    see("banks-oblique",{12.4f,5.14f,8.94f},{5.4f,1.28f,.87f},33);
    see("banks-join",{3.37f,.959f,3.271f},{2.37f,1.113f,1.927f},33);
    see("banks-detail",{.968f,.58f,2.17f},{.413f,.43f,1.585f},32);
    see("steering-face",{-18.6f,3.42f,7.41f},{-15.51f,1.75f,.58f},40);
    see("steering-oblique",{-20.24f,5.83f,2.02f},{-14.88f,1.71f,.4f},40);
    see("steering-join",{-15.96f,2.65f,3.47f},{-14.6f,2.31f,1.775f},32);
    see("steering-detail",{-15.39f,3.84f,1.25f},{-14.12f,3.18f,1.48f},26);
    see("rig-face",{15.3f,5.2f,4.89f},{.67f,6.51f,0},43);
    see("rig-oblique",{6.08f,11.35f,9.7f},{.82f,7.55f,0},39);
    see("rig-join",{2.44f,9.56f,1.6f},{.74f,7.61f,.09f},36);
    see("rig-detail",{-1.95f,7.05f,4.68f},{.44f,7.42f,3.495f},30);
    see("rig-tackle",{5.25f,3.86f,3.96f},{3.44f,2.48f,2.32f},37);
    see("rowers-face",{2.2f,4.52f,6.38f},{-.76f,1.75f,1.21f},33);
    see("rowers-oblique",{-4.21f,4.94f,2.99f},{-.58f,1.43f,1.14f},35);
    see("rowers-join",{.79f,4.48f,3.92f},{.114f,1.407f,1.58f},29);
    see("rowers-detail",{-.829f,2.571f,2.188f},{-.216f,2.18f,1.699f},32);
    see("rowers-floor",{-12.381f,.425f,.402f},{-10.76f,.204f,.62f},33);
    see("oars-face",{4.8f,9.07f,22.92f},{1,.79f,2.56f},38);
    see("oars-oblique",{-13.37f,4.223f,7.64f},{-4.8f,.666f,2.803f},35);
    see("oars-join",{2.305f,2.876f,4.874f},{1.346f,1.409f,2.265f},35);
    see("oars-detail",{1.105f,1.823f,3.24f},{.651f,1.66f,2.562f},27);
    see("oars-blades",{2.75f,1.6f,7.407f},{1.041f,0,4.705f},30);
    see("oars-water",{3.6f,-.545f,5.809f},{1.254f,-.165f,4.85f},27);
    see("rowers-cycle",{4.144f,4.286f,5.44f},{2.41f,1.894f,1.384f},25);
    see("oars-cycle",{5.3f,1.594f,7.701f},{2.14f,.108f,4.681f},24);
    for(int i:{288,306,324,342,359}) w.s.addCamera("galleys-film-"+std::to_string(i),sampleFilm(i));
    auto drySee=[&](std::string name,V3 p,V3 q,float angle,int i=2) {
        w.view("galleys-"+name,point(dry[i].vessel,p),point(dry[i].vessel,q),angle);
    };
    drySee("hauled-face",{40,4.95f,11.87f},{13,1.36f,12.34f},43);
    drySee("hauled-oblique",{23,2.43f,2.96f},{12,1.28f,.47f},32);
    drySee("hauled-join",{18.916f,.02f,2.536f},{15.87f,.422f,.504f},39);
    drySee("hauled-detail",{18.5f,2.326f,.945f},{15,1.29f,.233f},40);
    drySee("hauled-frames",{12.99f,1.97f,.611f},{10.449f,.259f,1.086f},45);
    drySee("hauled-bilge",{-11.845f,.596f,.675f},{-9.443f,.361f,.88f},38);
    drySee("hauled-seats",{11.23f,4.5f,1.32f},{8.86f,.84f,1.14f},43);
    drySee("hauled-aft",{-18.791f,2.38f,2.227f},{-14.096f,.48f,.524f},35);
    drySee("shores-face",{16.04f,-.122f,2.411f},{10.626f,-.573f,.34f},27);
    drySee("shores-oblique",{12.211f,-.161f,2.438f},{10.415f,-.632f,1.149f},32);
    drySee("shores-join",{11.78f,-.958f,1.016f},{10.324f,-.964f,.134f},19);
    drySee("shores-detail",{11.614f,-.403f,2.728f},{10.34f,-.698f,1.641f},30);
    drySee("shores-line",{-19.52f,1.618f,2.31f},{-17.538f,.771f,.953f},47,1);
    drySee("shores-post",{-18.588f,.03f,1.377f},{-20.033f,-.595f,.923f},31,1);
    drySee("shores-pin",{-17.128f,2.311f,2.139f},{-15.363f,1.71f,1.233f},27,1);
    drySee("hauled-overhead",{.86f,34.16f,25.86f},{1,0,11.21f},57);
}
void buildGalleys(World& w) {
    Yard y(w);
    y.shell();y.gallery();y.extremities();y.decks();y.rigging();y.steeringGear();
    y.crew();y.ways();y.contacts();y.views();
}
const WorldModule module{"galleys",66,buildGalleys};
} // namespace
} // namespace polis
