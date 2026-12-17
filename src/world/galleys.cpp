// Melanthos. A departure on the oars, and three sisters hauled stern first.
// The ship's X runs forward, Z is starboard, Y zero is still water.
#include "cameras.hpp"
#include "geom.hpp"
#include "terrain.hpp"
#include "world.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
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
constexpr int cycle=72;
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
    Mesh wetShoe,runner;
    ribband(wetShoe,-half,half,[](float x){return V3{x,keel+.046f+rise(x),0};},
            .092f,.213f,DARK_WOOD,0x906f55,.012f,.127f);
    fitting(hull,std::move(wetShoe),X,false,false);
    // In the shed, the outer 26 mm of the shoe is a renewed sole.
    // Cut both sides full width, with the join above the bearing. The
    // two end scarfs sit beyond the last pair of sliding cheeks.
    ribband(runner,-half,half,[](float x){return V3{x,keel+.059f+rise(x),0};},
            .066f,.213f,DARK_WOOD,0x987452,.006f,.127f);
    constexpr float cuts[]={-half,-12.713f,-9.167f,-4.41f,-.644f,4.863f,9.521f,13.35f,half};
    for(int i=0;i<8;i++) {
        bend(runner,cuts[i],cuts[i+1],53,[&](float x) {
            float slope=.0042f+.0016f*sinf(x*22.5f);
            V3 s={x,keel+rise(x),0};
            V3 w=Z*.1065f,d=Y*.026f;
            return cutCorners(s+w,s+d+w,s+d-w,s-w,slope);
        },WOOD,i%3?0xe8bc7a:0xd7b387,.0012f);
    }
    for(int j=-13;j<=13;j++)for(float sideSign:{-1.f,1.f}) {
        float x=j*.952f+.056f*sideSign;
        V3 h={x,keel+.013f+rise(x),sideSign*.1065f};
        peg(runner,h,Z*sideSign,.0073f,DARK_WOOD,0xbf9465);
        tube(runner,{{h+X*.014f,.0007f},{h+X*.079f+Y*.002f,.0018f},
                  {h+X*(.138f+.033f*cosf(x*2))+Y*.001f,.0003f}},DARK_WOOD,6,0x996942);
    }
    auto dryShoe=stock(hauled,std::move(runner),X);
    for(const auto& b:dry)w.s.place(dryShoe,b.vessel*along({},X),INHERIT,b.wood);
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
    // The stop is let into the aft edge of the stretcher. The folded
    // facing is compressed at each toe. The two locking pegs go down
    // through the shoulders and board into the sole or its bearers.
    float level=lower?-.176f:-.388f;
    float front=lower?-.907f:-.693f;
    float length=lower?.265f:.269f;
    float width=lower?.20f:.252f;
    float inset=lower?.012f:.019f;
    float depth=lower?.021f:.051f;
    float pegZ=lower?.178f:.203f;
    float aft=front-.049f;
    auto board=[&](float x,float top) {
        V3 b={x,level-depth,width},h={x,level+top,width};
        return cutCorners(b,h,h-Z*(2*width),b-Z*(2*width),.003f);
    };
    bend(m,aft,front,2,[&](float x){return board(x,-inset);},WOOD,0xc8a374,.0007f);
    bend(m,front,front+length,11,[&](float x){return board(x,0);},WOOD,0xe4c497,.001f);
    // Loft along Z, with a lowered worn scallop under each sole.
    Mesh stop;
    float high=lower?.056f:.076f;
    auto wornAt=[](float z){return expf(-sq((fabsf(z)-.123f)*25));};
    bend(stop,-width+.004f,width-.004f,52,[&](float z) {
        float h=high-.018f*wornAt(z)+.0013f*sinf(z*40);
        V3 a={z,level-inset,-aft};
        V3 b={z,level-inset,-front};
        return cutCorners(a,a+Y*(inset+h)-Z*.004f,b+Y*(inset+h)-Z*.006f,b,.005f);
    },WOOD,0xd8a568,.003f);
    append(m,stop,{Z,Y,-X,{}});
    for(float s:{-1.f,1.f}) {
        float z=s*pegZ;
        V3 head={front-.024f,level+high-.018f*wornAt(z)+.0013f*sinf(z*40),z};
        post(m,head-Y*(high+depth+(lower?.029f:0)),head+Y*.004f,
             .012f,.0125f,DARK_WOOD,13,.002f,0x9e7449);
        post(m,head-Y*.001f,head+Y*.006f,.016f,.015f,WOOD,13,.002f,0xaf8052);
        plank(m,head+Y*.005f-X*.009f,head+Y*.005f+X*.009f,.004f,.005f,0xf7d296);
        // Blind cross peg locks the long dowel against lifting.
        post(m,{aft-.004f,level+.02f,z},{front-.011f,level+.02f,z},
             .009f,.009f,DARK_WOOD,12,.002f,0xaf825b);
        V3 anch={front+length*.61f,level,z};
        post(m,anch-Y*(depth+.024f),anch+Y*.002f,.01f,.009f,WOOD,12,.002f,0x845632);
        std::vector<V3> leather;
        for(int j=0;j<=20;j++) {
            float v=j/10.f-1,b=.123f*s+v*.046f;
            float h=high-.018f*wornAt(b)+.0013f*sinf(b*40);
            float x=front+.0062f+.0023f*sq(v);
            for(V3 p:{V3{front+.0038f,level+.0001f,b},V3{x,level+.015f,b},
                      V3{x+.002f,level+h-.003f,b},V3{front+.004f,level+h+.004f,b},
                      V3{front-.005f,level+h+.005f,b},V3{aft+.008f,level+h+.004f,b},
                      V3{aft,level+h-.001f,b},V3{aft-.002f,level+h-.011f,b},
                      V3{aft-.005f,level+.010f,b}})leather.push_back(p);
        }
        sheet(m,9,21,leather,.005f,LEATHER,0xac724a);
        for(float e:{-.033f,.033f})
            peg(m,{aft-.005f,level+.018f,.123f*s+e},-X,.004f,BRONZE,0xc09868);
    }
    peg(m,{front-.027f,level+high,0},Y,.011f,DARK_WOOD);
    peg(m,{aft,level+.016f,0},-X,.008f,WOOD,0xe7bf7a);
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
                    V3 top={x,s.y-.4655f,z};
                    beam(braces,top-X*.194f,top+X*.113f,.082f,.053f,DARK_WOOD,.005f,0xebcbb1);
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
    // Keep a close-boarded inner sole above mean sea level. The lowest row extends
    // both legs onto a batten on this sole beneath the next man's seat.
    auto sole=[](float x) {
        float h=std::max(.042f,rise(x)-.4f);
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
    V3 base={seat.x+.192f,seat.y-.134f,0};
    beam(bridge,base,base+Z*2.061f,.204f,.154f,WOOD,.013f,0xc29d71);
    beam(bridge,{base.x,.858f,1.465f},base+Z*1.986f,.112f,.124f,DARK_WOOD);
    for(float sideSign:{-1.f,1.f}) {
        V3 p=seat+Z*(sideSign*.162f);
        // Both cheek tenons sit on the forward ledge. The horns
        // project aft beyond the beam, one on each side of the sleeve.
        auto top=[&](float x) {
            float t=eased((x-p.x+.11f)/.38f);
            return .079f+.058f*sinf(t*PI)-.022f*t;
        };
        bend(upper,p.x-.119f,p.x+.263f,23,[&](float x) {
            float t=eased((x-p.x+.11f)/.38f);
            V3 o={x,p.y,p.z};
            V3 lo=o-Y*(.089f-.026f*t),hi=o+Y*top(x);
            V3 r=Z*(.045f+.012f*t);
            return cutCorners(lo+r,hi+r,hi-r,lo-r,.011f);
        },DARK_WOOD,0xefcc98,.007f);
        post(upper,p+V3{.172f,-.218f,0},p+V3{.172f,.114f,0},.023f,.024f,WOOD,14,.004f);
        peg(upper,p+V3{.172f,.114f,0},Y,.019f,BRONZE);
        for(float h:{-.042f,.035f})
            peg(upper,p+V3{.162f,h,.056f*sideSign},Z*sideSign,.012f,BRONZE);
        // Hide pads take the chafe between the seizing and the cheeks.
        bend(bridge,p.x-.103f,p.x+.031f,12,[&](float x) {
            V3 o={x,p.y+top(x),p.z},hi=o+Y*.016f,lo=o-Y*.004f,r=Z*.04f;
            return cutCorners(lo+r,hi+r,hi-r,lo-r,.004f);
        },LEATHER,0xa67547);
        for(float dx:{-.087f,.019f})peg(bridge,{p.x+dx,p.y+top(p.x+dx)+.016f,p.z},Y,.007f,BRONZE);
    }
    for(float dz:{-.032f,.009f,.048f})
        peg(bridge,base+Z*2.061f+V3{dz,.017f,0},Z,.014f,WOOD,0x936d42);
    // Leather bearing between the inboard beam arris and the shaft.
    beam(bridge,seat+V3{.087f,-.062f,-.106f},seat+V3{.087f,-.062f,.106f},
         .036f,.069f,LEATHER,.008f,0x957354);
    fitting(steering,std::move(bridge),Z,true);
    fitting(steering,std::move(upper),Y,true);
    V3 x=normalize(cross(d,X));
    Affine f={x,d,cross(x,d),a};
    float l=length(b-a);
    lathe(blades,{},{{.153f,.077f},{.196f,.082f},{.301f,.08f},
                     {.874f,.091f},{1.249f,.094f},{l-1.66f,.072f},{l-.869f,.057f}},WOOD,24,0xdcb381);
    blade(blades,l-1.43f,1.43f,.245f,.076f,0xbbaa8f);
    bind(blades,Y*(l-1.41f),Y,.075f,.009f,5);
    // Hide stretches over the shaft at the jaws. Two lashings bear
    // against the rolled edges. The wet side takes the most polish.
    float land=length(seat-a);
    lathe(blades,Y*land,{{-.209f,.092f},{-.193f,.098f},{-.164f,.101f},
          {-.148f,.098f},{-.074f,.096f},{.113f,.097f},{.165f,.1f},{.182f,.105f},
          {.195f,.103f},{.207f,.095f}},LEATHER,28,0x977755);
    for(float sign:{-1.f,1.f})bind(blades,Y*(land+sign*.169f),Y,.104f,.009f,3,0xb19a76);
    for(int i=0;i<9;i++) {
        float phi=.034f*i;
        tube(blades,{{Y*(land-.138f)+ring(phi)*.097f,.002f},
                     {Y*land+ring(phi+.039f)*.097f,.0017f},
                     {Y*(land+.118f)+ring(phi+.061f)*.097f,.0014f}},LEATHER,6,0xe1bf97);
    }
    auto id=stock(steering,std::move(blades));
    for(Affine sidePose:{Affine{},port})place(id,steering,sidePose*f,WHITE,false);

    // Axes at the head. +Y toward the cap, +Z outboard through the eye.
    // A rectangular tenon passes through the head and emerges on the
    // seaward side, where a descending key bears on the outer face.
    Mesh tiller,socket,fore;
    V3 grip{-14.43f,deck+.89f,.533f};
    V3 foreAxis=normalize(cross(-d,a-grip));
    Affine eye{foreAxis,-d,cross(foreAxis,-d),a};
    V3 handle=point(inverse(eye),grip);
    constexpr float gap=.041f;
    auto hew=[&](float h,float width,float depth,float chamfer) {
        float t=h<0?std::max(0.f,(-h-.145f)*1.21f):0;
        return cutCorners({h,-depth+t,-width},{h,-depth+t,width},
                          {h,depth-t,width},{h,depth-t,-width},chamfer);
    };
    // Four pieces give the slot an actual inner cheek on each side.
    // The top and bottom sections narrow gently to the round shaft.
    Mesh top;
    for(float s:{1.f,-1.f}) {
        float low=s<0?-.212f:gap,high=s<0?-gap:.201f;
        bend(top,low,high,14,[&](float h) {
            float t=eased((fabsf(h)-.105f)*10);
            return hew(h,.111f-.029f*t,.095f-.011f*t,.014f+.028f*t);
        },WOOD,s<0?0xb59875:0xc5aa88,.0025f);
        V3 c={s*.078f,0,0};
        block(socket,c,{.066f,.085f,.19f},WOOD,.004f,0xd5b58c);
        peg(socket,c+X*(s*.033f),X*s,.013f,BRONZE,0xba935c);
        for(float h:{-.069f,.067f}) {
            peg(socket,{s*.11f,h,0},X*s,.011f,DARK_WOOD);
            peg(socket,{s*.078f,h,.095f},Z,.008f,DARK_WOOD);
        }
    }
    // Local loft X,Y,Z correspond to upright, depth and breadth.
    append(socket,top,Affine{Y,Z,X,{}});
    for(float h:{-.124f,.129f}) {
        std::vector<Knot> strap;
        for(int i=0;i<=96;i++) {
            float t=i/32.f,u=t*TAU;
            float lx=cosf(u),lz=sinf(u),r=.108f/(powf(powf(lx,6)+powf(lz,6),1/6.f));
            strap.push_back({{lx*r*1.058f,h+(t-1.5f)*.0199f,lz*r*.942f},.0102f});
        }
        tube(socket,strap,ROPE,10,h>0?0xcaaa82:0x9c8764);
    }
    // Hardwood lever, turned under the helm hand but left square at
    // its root. The shoulder stops on the inboard face of the eye.
    V3 stop={0,0,-.096f};
    beam(fore,{0,0,-.17f},stop,.159f,.131f,DARK_WOOD,.012f,0xefd1a1);
    for(float s:{-1.f,1.f}) {
        peg(fore,{s*.058f,.065f,-.129f},Y,.008f,BRONZE);
        peg(fore,{s*.079f,0,-.135f},s*X,.008f,WOOD);
    }
    // Mortised tail with the peg cut out of both cheeks.
    beam(fore,stop,{0,0,.102f},.087f,.08f,WOOD,.004f,0xf4cc94);
    for(float s:{-1.f,1.f})
        block(fore,{s*.031f,0,.118f},{.026f,.079f,.043f},WOOD,.003f,0xe1b57f);
    beam(fore,{0,0,.135f},{0,0,.19f},.086f,.079f,WOOD,.006f,0xe3c192);
    post(fore,{-.008f,0,.182f},{-.008f,0,.194f},.011f,.01f,DARK_WOOD,14,.002f);
    // A driven tapered key, narrower at its foot, retains the tiller.
    Mesh key;
    bend(key,-.092f,.12f,6,[&](float h) {
        float t=saturate((h+.092f)/.212f),w=.011f+.01f*t;
        return hew(h,w,.012f+.008f*t,.003f);
    },DARK_WOOD,0xedbd7e,.002f);
    append(socket,key,Affine{Y,Z,X,{0,0,.117f}});
    post(socket,{- .03f,-.061f,.117f},{.035f,-.061f,.117f},.006f,.005f,BRONZE,12,.001f);
    // The shoulder blends into a gentle upward sweep. Keep the last
    // palm's width on the steering anchor supplied to the deck crew.
    V3 palmLine=normalize(vector(inverse(eye),Z));
    V3 near=handle+palmLine*.108f,far=handle-palmLine*.112f;
    V3 root={0,0,-.159f};
    std::vector<Knot> stem;
    for(int j=0;j<=42;j++) {
        float t=j/42.f;
        V3 p=bez(root,root+(near-root)*.4f+Y*.099f,near+palmLine*.154f,near,t);
        stem.push_back({p,mix(.058f,.031f,eased(t))});
    }
    stem.push_back({near-palmLine*.016f,.029f});
    stem.push_back({near-palmLine*.029f,.027f});
    stem.push_back({handle,.025f});
    stem.push_back({far,.023f});
    tube(fore,stem,WOOD,26,0xe1bd8d);
    bind(fore,near,palmLine,.031f,.0052f,6);
    bind(fore,far+palmLine*.013f,palmLine,.026f,.004f,3,0xb29364);
    post(fore,far-palmLine*.013f,far,.029f,.032f,DARK_WOOD,17,.004f);
    auto fixedId=stock(steering,std::move(socket));
    auto handleId=stock(steering,std::move(fore),Z);
    for(Affine sidePose:{Affine{},port}) {
        place(fixedId,steering,sidePose*eye,WHITE,false);
        place(handleId,steering,sidePose*eye*along({},Z),WHITE,false);
    }
    V3 p=yAt(seat.y);
    for(float dx:{-.031f,.012f,.055f}) {
        auto at=[&](float x,float dy,float dz){return p+V3{dx+x,dy,dz};};
        tube(tiller,{{at(.176f,-.224f,.164f),.016f},{at(.09f,-.215f,.159f),.016f},
            {at(-.128f,.032f,.158f),.017f},{at(-.121f,.088f,.126f),.017f},
            {at(-.093f,.116f,.073f),.017f},{at(-.074f,.131f,.011f),.017f},
            {at(-.082f,.127f,-.065f),.017f},{at(-.109f,.091f,-.117f),.017f},
            {at(-.12f,.031f,-.156f),.017f},{at(.095f,-.21f,-.157f),.017f},
            {at(.162f,-.225f,-.156f),.016f},{at(.161f,-.223f,.159f),.016f}},ROPE,12,0xb09980);
    }
    fitting(steering,std::move(tiller),Z,true,false);
    Mesh keeper;
    // Only the idle port tiller carries a keeper. Lead it clear of the
    // lever and take a second turn around the horn, with a tucked end.
    V3 horn=cleat(-1,1),tail=horn+V3{.076f,-.055f,.023f};
    bind(keeper,grip,Z,.032f,.009f,4,0xd4b78a);
    V3 end=grip+V3{-.025f,-.022f,.031f};
    tie(keeper,end,tail,.011f,.016f,0xcab688);
    bind(keeper,horn-Y*.078f,Y,.081f,.011f,2,0xd5b484);
    tube(keeper,{{tail,.011f},{horn+V3{.061f,-.063f,-.046f},.011f},
        {horn+V3{-.045f,-.047f,-.074f},.011f},{horn+V3{-.106f,.046f,-.037f},.011f},
        {horn+V3{-.113f,.102f,-.03f},.011f},{horn+V3{-.096f,.124f,.011f},.011f},
        {horn+V3{-.101f,.092f,.044f},.011f},{horn+V3{-.087f,.045f,.057f},.011f},
        {horn+V3{.019f,-.042f,.097f},.011f},{horn+V3{.087f,-.073f,.018f},.011f},
        {horn+V3{.096f,-.064f,-.079f},.011f},{horn+V3{.159f,-.168f,-.119f},.011f},
        {horn+V3{.222f,-.251f,-.112f},.011f},{horn+V3{.296f,-.263f,-.085f},.009f}},
        ROPE,9,0xdcc09b);
    bind(keeper,mix(end,tail,.066f)-Y*.004f,tail-end,.012f,.003f,6,0x8b624a);
    // Replaceable waxed rawhide shoes lining the port jaws. The shaft
    // compresses the high points, squeezing grease up to the eased ends.
    Rng grease(seed+801);
    for(float sideSign:{-1.f,1.f}) {
        V3 c=seat+Z*(.112f*sideSign);
        bend(keeper,-.109f,.148f,26,[&](float x) {
            float curve=.01f*sq((x+.009f)/.11f);
            V3 mid=c+X*x;
            V3 hi=mid+Y*(.079f+.012f*sinf(19*x)),lo=mid-Y*.069f;
            V3 inner=Z*(-sideSign*(.012f-curve)),outer=Z*(sideSign*.011f);
            if(sideSign>0)return cutCorners(lo+outer,hi+outer,hi+inner,lo+inner,.005f);
            return cutCorners(lo+inner,hi+inner,hi+outer,lo+outer,.005f);
        },LEATHER,0x875937,.004f);
        for(float dx:{-.089f,.108f}) {
            V3 at=c+X*dx+Y*(.079f+.012f*sinf(19*dx));
            peg(keeper,at,Y,.006f,BRONZE,0x8c7457);
        }
        Mesh glaze;
        for(int k=0;k<33;k++) {
            float phi=(sideSign>0?0:PI)+grease.range(-1.19f,1.14f);
            float start=grease.range(-.128f,.08f),len=grease.range(.029f,.083f);
            std::vector<Knot> mark;
            for(int i=0;i<=12;i++) {
                float t=i/12.f;
                float u=phi+(.024f*sinf(9*t+k)+.12f*t);
                float h=start+t*len;
                float wt=sinf(PI*t);
                mark.push_back({Y*(land+h)+ring(u)*(.096f+.002f*sq(h/.128f)),
                                .0006f+wt*grease.range(.0007f,.0034f)});
            }
            tube(glaze,mark,LEATHER,6,k%4==1?0xe8be79:0x593924);
        }
        append(keeper,glaze,f);
    }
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

    // Brail the linen into uneven handfuls. At each gasket the two
    // faces meet the same pinched cross section. Between them each
    // fold takes a different share of the hanging cloth. The upper
    // fold rolls back over the next, with a free hem laid over it.
    Rng g(seed+5);
    constexpr float stops[]={-5.438f,-4.538f,-3.274f,-2.633f,-1.342f,-.549f,
                             .476f,1.674f,2.538f,3.894f,4.599f,5.441f};
    constexpr int count=std::size(stops)-1,N=36,H=38;
    auto spar=[&](float z) { return .084f-.042f*sq((fabsf(z)+1.05f)/7.08f)
                                         +.041f*eased(1-fabsf(z)*1.05f); };
    auto pinch=[&](int i) { return .192f+.034f*sinf(1.7f*i+.14f); };
    auto skin=[&](int i) { return .096f+.009f*sinf(i*2.63f); };
    auto tieDepth=[&](int i) { return spar(stops[i])+pinch(i); };
    for(int i=0;i<=count;i++) {
        float a=stops[i],b=stops[std::min(i+1,count)];
        int turns=(i==3||i==8)?3:(i==2||i==5||i==10)?1:2;
        float tangent=g.range(-.041f,.038f);
        float halfWidth=skin(i)+.008f;
        float radius=spar(a),bottom=tieDepth(i);
        Tint yarn=shade(0xe5bf84,g.range(.56f,.92f));
        // Each round passes over the top of the yard, down the
        // pinched bundle and across its foot before the next round.
        std::vector<Knot> gasket;
        auto wrap=[&](float x,float y,float dz,float r=.012f){
            float z=a+dz+tangent*(y+radius)/bottom;
            gasket.push_back({yard(z)+V3{x,y,0},r});
        };
        float start=-(turns-.5f)*.013f;
        for(int j=0;j<turns;j++) {
            float dz=start+j*.026f;
            for(int k=0;k<=13;k++) {
                float angle=PI*k/13;
                wrap(-(radius+.009f)*cosf(angle),(radius+.009f)*sinf(angle),dz+.006f*k/13);
            }
            wrap(halfWidth,-radius-.023f,dz+.009f);
            wrap(halfWidth+.008f,-radius-pinch(i)*.49f,dz+.011f);
            for(int k=0;k<=16;k++) {
                float angle=.23f+(PI-.46f)*k/16;
                wrap(halfWidth*cosf(angle),-radius-pinch(i)*.5f-(pinch(i)*.5f+.017f)*sinf(angle),
                        dz+.012f+.008f*k/16);
            }
            wrap(-halfWidth-.008f,-radius-pinch(i)*.48f,dz+.022f);
            wrap(-halfWidth,-radius-.032f,dz+.025f);
        }
        tube(lines,gasket,ROPE,10,yarn);
        // Pinch the standing and returning ends together at a face,
        // then take the working end through a half hitch and down.
        V3 knot=gasket.back().p+.011f*Z;
        bind(lines,knot+X*.006f,Z,.021f,.007f,4,shade(yarn,.9f));
        V3 tail=knot-V3{g.range(.063f,.182f),g.range(.14f,.578f),g.range(.023f,.216f)};
        tube(lines,{{knot,.012f},{knot-X*.038f+Y*.009f,.012f},
                    {knot-X*.053f-Y*.017f,.011f},{mix(knot,tail,.46f)-X*.053f,.011f},
                    {mix(knot,tail,.71f)-X*.043f,.011f},{tail,.009f}},ROPE,10,yarn);
        bind(lines,tail+Y*.009f,tail-knot,.011f,.003f,3,0x9f7655);
        for(int j=-1;j<=1;j++)tie(lines,tail+Y*.006f,tail+V3{.009f*j,-.027f-.004f*j,.004f*j},
                                  .0028f,.004f,yarn,4);
        if(i==count) break;
        float fall=g.range(.188f,.457f)*sqrtf(b-a);
        float skew=g.range(-.34f,.33f),lift=g.range(-.028f,.074f),w=g.range(.068f,.142f);
        float waviness=g.range(2.21f,3.48f),phase=g.range(0,TAU);
        auto fold=[&](float t,float v,float side) {
            float z=mix(a,b,t),l=sinf(PI*t), f=std::max(0.f,l*(1+skew*(1-2*t)));
            float arc=sinf(PI*v),oval=sqrtf(std::max(0.f,arc));
            float warp=.16f*f*sinf(4.7f*t+phase)*arc;
            float wrinkle=TAU*(waviness*v+warp)+.53f*cosf(t*4+phase)+phase+side*.53f;
            float top=mix(-spar(a),-spar(b),t)-.022f*f;
            float bottom=-mix(tieDepth(i),tieDepth(i+1),t)-fall*f;
            float pinch=mix(skin(i),skin(i+1),t);
            float dx=(.037f*sinf(t*7+phase)-.069f)*f*(.37f+.63f*v);
            float torso=.028f*cosf(wrinkle)-.012f*cosf(2*wrinkle)
                       +.009f*sinf(t*24+5*v+phase)+.007f*sinf(t*47-9*v);
            float x=(pinch+f*(w+lift*(.5f-v)+torso))*oval;
            float y=mix(top,bottom,v)+f*arc*(.012f*sinf(wrinkle)
                    +.019f*cosf(4*v+phase)+.005f*sinf(27*t+13*v+phase));
            return yard(z)+V3{dx+side*x,y,0};
        };
        for(float sign:{-1.f,1.f}) {
            std::vector<V3> face;
            for(int j=0;j<=H;j++)for(int k=0;k<=N;k++)
                face.push_back(fold(float(sign<0?N-k:k)/N,j/float(H),sign));
            sheet(cloth,N+1,H+1,face,.0045f,SAIL,shade(0xf2e5d5,g.range(.79f,.99f)));
            // One rolled overlap is longer on the slack face. The
            // held edge disappears into the bundle just inside the tie.
            std::vector<V3> apron;
            float corner=g.range(.19f,.34f),drape=g.range(.21f,.44f);
            std::vector<Knot> selvage;
            for(int j=0;j<=11;j++)for(int k=0;k<=N;k++) {
                float t=float(sign<0?N-k:k)/N,f=sinf(PI*t),z=j/11.f;
                float v=corner+z*(.067f+drape*f)+.061f*f*sinf(6*t+phase);
                float out=(.061f+.043f*sinf(z*PI))*eased(z*3)*f;
                V3 p=fold(t,v,sign)+V3{sign*out,-.022f*f*z,0};
                if(j==11)selvage.push_back({p,.0065f});
                apron.push_back(p);
            }
            sheet(cloth,N+1,12,apron,.006f,SAIL,shade(0xfff2df,g.range(.69f,1)));
            tube(cloth,selvage,SAIL,8,0xe3d4b7);
            for(int j=0;j<(i%3==1?9:3);j++) {
                int k=2+int(g.index(N-4));
                V3 p=selvage[k].p;
                tie(cloth,p,p+V3{sign*g.range(.004f,.012f),-g.range(.009f,.033f),g.range(-.014f,.02f)},
                     .0011f,.003f,0xb79a70,4);
            }
            // Uneven joins and a few stitches over the carried cloth.
            if(i%3==1 || (i%2==0&&sign<0)) {
                std::vector<Knot> seam;
                float offset=g.range(.23f,.73f);
                for(int j=0;j<=H;j++) {
                    float v=j/float(H),t=offset+.115f*sinf(4*v+phase);
                    V3 p=fold(t,v,sign)+X*(.003f*sign);
                    seam.push_back({p,.005f});
                    if(j%2==0)tie(cloth,p-Z*.009f,p+Z*.012f,.002f,.001f,0x956839,2);
                }
                tube(cloth,seam,SAIL,8,0xcbbba0);
            }
        }
        // Carried foot rope and stitched tab around the yard.
        std::vector<Knot> footRope,header;
        for(int k=0;k<=N;k++)footRope.push_back({fold(k/float(N),1,1),.009f});
        tube(cloth,footRope,ROPE,8,0x9e7758);
        for(int k=0;k<=N;k++) header.push_back({fold(k/float(N),0,1),.008f});
        tube(cloth,header,ROPE,8,0xc19964);
        float tab=g.range(.25f,.79f),hook=mix(a,b,tab);
        V3 root=fold(tab,0,1);
        std::vector<Knot> loop{{root,.007f}};
        for(int j=0;j<=24;j++) {
            float phi=(j/24.f-.5f)*5.48f;
            V3 p=yard(hook)+V3{sinf(phi),cosf(phi),0}*(spar(hook)+.007f);
            loop.push_back({p,.007f});
        }
        loop.push_back({root,.007f});
        tube(lines,loop,ROPE,8,0x9e7344);
    }
    for(int i:{0,count}) {
        V3 centre=yard(stops[i])-Y*(spar(stops[i])+pinch(i)*.5f);
        for(int j=0;j<42;j++) {
            float t=TAU*(j%42)/42;
            V3 p=centre+V3{skin(i)*cosf(t),.5f*pinch(i)*sinf(t),0};
            V3 q=centre+V3{skin(i)*cosf(t+TAU/42),.5f*pinch(i)*sinf(t+TAU/42),0};
            if(i==0)cloth.tri(centre,q,p,SAIL,straw);
            else cloth.tri(centre,p,q,SAIL,straw);
        }
        float sign=i==0?-1.f:1.f;
        std::vector<Knot> selvage;
        for(int j=0;j<=97;j++) {
            float t=j/97.f,phi=TAU*t*3.53f;
            V3 p=centre+V3{skin(i)*cosf(phi),.5f*pinch(i)*sinf(phi),0}*(.11f+.79f*t)
                       +Z*(sign*(.019f+.004f*sinf(5*phi)));
            selvage.push_back({p,.014f+.003f*cosf(phi)});
        }
        tube(cloth,selvage,SAIL,8,0xe1c69c);
        V3 clew=centre-Y*.069f+Z*(sign*.012f);
        std::vector<Knot> loop;
        for(int j=0;j<=28;j++) {
            float a=TAU*(j%28)/28;
            loop.push_back({clew+V3{.043f*sinf(a),.057f*cosf(a)-.051f,.035f*sign},.013f});
        }
        tube(lines,loop,ROPE,9,0xac916c);
        bind(lines,clew+Z*(sign*.034f),Y,.036f,.007f,3);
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
             int slices=16,float phase=0,Affine f={},int muscle=0) {
    int count=int(section.size());
    std::vector<V3> p(slices*count),n(slices*count);
    auto atIndex=[&](int i,int j){return std::clamp(i,0,count-1)*slices+(j+slices)%slices;};
    for(int i=0;i<count;i++)for(int j=0;j<slices;j++) {
        auto r=section.begin()[i];
        float a=TAU*j/slices;
        float fold=1+r.pleat*(.62f*sinf(8*a+phase+2.66f*r.y)+.47f*cosf(11*a-2*phase-1.76f*r.y)
                            +.31f*sinf(5*a+6*r.y));
        // Deltoid over triceps. The two heads of the biceps come
        // together above the crook. A raised line follows the radius
        // from outside the elbow and winds along to the wrist.
        if(muscle) {
            auto belly=[&](float center,float run,float angle,float width){
                return expf(-sq((r.y-center)/run)-sq(sinf(.5f*(a-angle))/width));
            };
            if(muscle==3) {
                // A hollow above the collarbone with a long shallow
                // slope up the trapezius. The two sides differ in rest
                // height. Their leads and shrugs then follow the stroke.
                float shrug=sinf(phase)*sinf(a);
                float lift=.012f*shrug+.007f*cosf(2*a+phase);
                r.y+=lift*eased((r.y-.47f)*8)*eased((.72f-r.y)*16);
                fold+=.127f*belly(.623f,.018f,2.45f,.27f)
                    +.125f*belly(.625f,.018f,-2.45f,.26f)
                    -.112f*belly(.643f,.021f,PI,.45f)
                    +.139f*belly(.594f,.076f,.21f,.51f);
            } else if(muscle==1)
                fold+=.123f*belly(.047f,.057f,1.53f,.54f)
                    +.145f*belly(.164f,.066f,-.37f,.27f)
                    +.115f*belly(.169f,.053f,.52f,.28f)
                    +.149f*belly(.138f,.087f,2.58f,.38f)
                    -.072f*belly(.119f,.053f,1.46f,.26f);
            else
                fold+=.143f*belly(.087f,.082f,1.57f-5*r.y,.31f)
                    +.131f*belly(.093f,.071f,-1.74f-4*r.y,.36f)
                    +.056f*belly(.216f,.057f,.66f,.17f)
                    +.048f*belly(.223f,.075f,2.37f,.15f)
                    +.124f*belly(.264f,.016f,-1.59f,.27f);
        }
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
        V3 ankle={lower?-.72f:-.506f,lower?-.093f:-.305f,.126f*s};
        contour(m,{{0,0,.068f,.069f},{.076f,0,.081f,.07f},{.206f,0,.069f,.061f},
                   {.319f,0,.061f,.057f},{.363f,0,.062f,.056f},{.382f,.002f,.062f,.055f},
                   {.397f,.003f,.057f,.049f},{.413f,.003f,.048f,.042f},
                   {.425f,.002f,.032f,.03f},{.432f,.001f,.016f,.013f}},
                SKIN,WHITE,20,0,along(hip,knee-hip));
        contour(m,{{-.044f,.006f,.039f,.034f},{-.013f,.002f,.056f,.052f},
                   {.044f,.002f,.056f,.047f},{.103f,.012f,.058f,.049f},
                   {.161f,.019f,.062f,.052f},{.232f,.016f,.048f,.044f},
                   {.346f,.009f,.032f,.029f},{.402f,.002f,.03f,.031f},
                   {.445f,0,.034f,.032f},{.461f,0,.023f,.022f}},
                SKIN,0xf7e6d4,16,0,along(knee,ankle-knee)*scale({1,length(ankle-knee)/.445f,1}));
        // Layered sandal sole on the foot stretcher with a leather Y strap.
        V3 foot={lower?-.782f:-.568f,lower?-.176f:-.388f,s*.123f};
        contour(m,{{0,-.004f,.114f,.043f},{.002f,-.004f,.116f,.047f},
                   {.007f,-.003f,.117f,.048f},{.009f,-.003f,.116f,.048f}},
                LEATHER,0x754932,28,0,translate(foot));
        contour(m,{{.008f,-.003f,.115f,.047f},{.012f,-.003f,.115f,.048f},
                   {.015f,-.002f,.113f,.046f},{.017f,-.001f,.109f,.045f}},
                LEATHER,0xb37e52,28,0,translate(foot));
        contour(m,{{.016f,.012f,.096f,.04f},{.023f,.008f,.094f,.045f},
                   {.033f,.008f,.091f,.044f},{.04f,.018f,.084f,.043f},
                   {.053f,.032f,.067f,.04f},{.078f,.059f,.043f,.034f},{.11f,.058f,.026f,.027f}},
                SKIN,0xffeddb,24,0,translate(foot));
        for(int i=0;i<5;i++) {
            float w=i==0?.0115f:.0085f-i*.0005f;
            V3 toe=foot+V3{-.088f+.0011f*i*i,.024f,s*(.0135f*i-.023f)};
            ellipsoid(m,toe,{.022f-.001f*i,w*.91f,w},SKIN,12,6,0xffedde);
        }
        for(float z:{-.044f,.044f}) {
            tube(m,{{foot+V3{-.043f,.009f,z*.84f},.005f},{foot+V3{-.043f,.015f,z},.006f},
                    {foot+V3{-.049f,.031f,z*.97f},.007f},{foot+V3{-.052f,.042f,z*.66f},.007f},
                    {foot+V3{-.049f,.046f,0},.007f},{foot+V3{.019f,.068f,z*.69f},.007f},
                    {foot+V3{.057f,.088f,z*.83f},.006f}},LEATHER,9,0x9a6c52);
            peg(m,foot+V3{-.043f,.014f,z*.89f},Z*(z<0?-1.f:1.f),.004f,BRONZE);
        }
        float height=.088f+.006f*cosf(fold*3.21f+s);
        Tint strap=shade(0xbe8860,.71f+.17f*cosf(5*fold+s));
        bind(m,foot+V3{.061f,height,0},Y,.037f,.0055f,2,strap,LEATHER);
        // Return the hind strap behind the tendon, secured to both
        // layers of leather under the heel.
        std::vector<V3> heelBand;
        std::vector<Knot> edge;
        for(int j=0;j<=24;j++) {
            float theta=(j-12)*PI/24.f,up=cosf(theta);
            V3 direction={up,0,sinf(theta)};
            V3 p=foot+V3{.064f+.038f*up,.015f+(height-.029f)*up,.035f*sinf(theta)};
            V3 end=normalize(V3{-.98f*sq(sinf(theta)),.67f+up,.41f*sinf(theta)})*.009f;
            for(float v:{-1.f,0.f,1.f})heelBand.push_back(p+v*end+direction*(.0018f*(1-v*v)));
            edge.push_back({p+end,.0012f});
            if(j==0||j==24)peg(m,p,Z*(j==0?-1.f:1.f),.004f,BRONZE);
        }
        sheet(m,3,25,heelBand,.0034f,LEATHER,strap);
        tube(m,edge,LEATHER,6,shade(strap,1.27f));
    }
    // One unbroken cloth from the weight-bearing seat to the rolled
    // edge over the knees. The loose outer folds pull diagonally up to
    // the girdle. The thighs hold up two distinct crowns of fabric.
    constexpr int around=76,run=29,heel=18;
    std::vector<V3> lap;
    std::vector<Knot> rim,stitch;
    float hang=.303f+.026f*cosf(2.81f*fold+.33f);
    for(int i=-heel;i<=run;i++)for(int j=0;j<=around;j++) {
        float a=-TAU*(j%around)/around,t=std::max(0.f,i/float(run));
        float u=cosf(a),v=sinf(a),edge=eased((t-.73f)/.27f);
        float phi=std::min(0.f,i/float(heel))*(PI*.49f);
        float heelX=-.142f*sinf(phi),width=cosf(phi);
        float f=t-.37f*sinf(-phi);
        float flare=sinf(7*a+fold-3.4f*f)+.38f*sinf(15*a-2*fold+6*f)
                      +.43f*cosf(5*a-3*fold+4*f);
        // Tension runs from the tucked side of the girdle to the
        // opposite knee. Under the hip it dies away.
        float arc=16.8f*f+6.3f*u+1.32f*cosf(2*a+fold)+fold;
        float gather=.0059f*expf(-sq((f-.28f)/.44f))*(sinf(arc)-.29f*sinf(2*arc+.76f));
        float ripple=eased((u+.88f)*1.4f)*((.0024f+.0026f*edge)*flare+gather);
        float sag=.039f*expf(-sq(v/.328f))*eased(t*3.6f);
        float up=.095f-.005f*t+.003f*cosf(2*fold)-sag;
        float dz=.184f+.006f*sq(u)+.002f*sinf(8*f+fold)+ripple;
        float dy=mix(.081f-.006f*t,up,eased(.5f+3.6f*u))+ripple;
        float soften=.021f*edge*(.62f*sinf(4*a+fold)+.36f*cosf(9*a+fold)
                       +.33f*sinf(14*a-2*fold)+.21f*cosf(11*a+fold));
        V3 p={heelX-hang*t+soften+.018f*sinf(fold+1)*v*t+.017f*t*sq(v),
              .107f+width*(u*dy+.009f*(1-t)+.003f*v*cosf(fold)+.0023f*cosf(6*a+8*f)),
              width*v*dz};
        // Carry the side directly up into the belt. Keep the sag in
        // the hollow of the knees and an unbroken seat across the pad.
        float tuck=eased((.164f-fabsf(p.x))/.109f)*width;
        p.y+=tuck*eased((u+.21f)*1.48f)*(.034f+.003f*cosf(8*a+fold));
        p.z*=1-.048f*tuck*eased(u*2);
        // Flatten the underside where the leather cushion carries
        // weight. Leave excess fabric to curl up just outside its edge.
        float load=eased((.157f-fabsf(p.x))/.092f)*eased((.194f-fabsf(p.z))/.087f);
        p.y-=.074f*load*std::max(0.f,-u);
        if(p.x<.018f) {
            float centre=.106f-.04f*p.x;
            float thigh=.086f+.033f*p.x;
            float offset=fabsf(p.z)-(.091f-.048f*p.x);
            float outer=sqrtf(std::max(0.f,sq(thigh)-sq(offset)));
            float side=u>0?1.f:-1.f;
            float span=side*(p.y-centre);
            p.y=centre+side*.5f*(span+outer+sqrtf(sq(span-outer)+sq(.008f)));
        }
        p.y=.0015f+.5f*(p.y-.0015f+sqrtf(sq(p.y-.0015f)+sq(.004f)));
        if(i==-heel)p.x+=.0011f*u;
        lap.push_back(p);
        if(i==run)rim.push_back({p,.0038f+.00082f*cosf(7*a+fold)});
        if(i==run-1)stitch.push_back({p+V3{0,u,v}*.0017f,.0021f});
    }
    sheet(m,around+1,run+heel+1,lap,.0033f,FABRIC,fabric);
    for(int j=0;j<around;j++)m.tri({.1425f,.115f,0},lap[j+1],lap[j],FABRIC,fabric);
    tube(m,rim,FABRIC,8,shade(fabric,.79f));
    tube(m,stitch,FABRIC,6,trim);
    return m;
}
// The short turn of the tunic below the belt takes up part of the
// bend between fixed lap and chest. Folds flatten as the hip closes.
Mesh bight(Tint fabric,float phase) {
    Mesh m;
    constexpr int pieces=62,rings=14;
    std::vector<V3> cloth;
    for(int r=0;r<=rings;r++)for(int j=0;j<=pieces;j++) {
        float a=-TAU*(j%pieces)/pieces,t=r/float(rings);
        float h=.096f+t*.157f;
        float wave=7.8f*t+phase+3.9f*cosf(a+.07f*phase);
        float drag=.0037f*sinf(7*a+4.3f*t+phase)+.0028f*cosf(12*a-6*t);
        float curl=.0036f*(sinf(wave)+.22f*sinf(2*wave+.4f));
        float w=drag+curl-.029f*sq(2*t-1);
        cloth.push_back({(.125f+w)*cosf(a)-.007f,
            h+.004f*sinf(3*a+phase)+.003f*sinf(wave-PI*.46f),(.149f+w)*sinf(a)});
    }
    sheet(m,pieces+1,rings+1,cloth,.0032f,FABRIC,fabric);
    return m;
}
void head(Mesh& m,Rng& g,int k,float q) {
    // Vary the jaw taper and projection, angle of the nose, cheeks,
    // mouth and outer canthi. Keep the sockets sunk into the brow.
    float jaw=g.range(.043f,.069f),chin=g.range(-.014f,.012f),j=g.range(-.01f,.01f);
    float skull=g.range(-.009f,.007f),temple=g.range(-.007f,.005f);
    float brow=g.range(-.006f,.005f),arch=g.range(-.007f,.006f);
    float nostril=g.range(-.01f,.007f),flare=g.range(.009f,.016f);
    float mouth=g.range(.018f,.026f),lip=g.range(-.004f,.002f);
    contour(m,{{.683f+j,-.075f+chin,.023f,.034f},
               {.691f+j,-.069f+chin,.039f,jaw*.88f},
               {.709f+.51f*j,-.044f+chin*.43f,.065f,jaw+.011f},
               {.728f,-.039f,.073f,.071f+temple},{.747f,-.032f,.08f,.074f+temple},
               {.767f,-.03f,.082f,.08f+temple},{.78f,-.022f,.094f,.085f+temple*.8f},
               {.797f,-.02f,.089f,.084f},{.808f,-.019f,.092f,.084f},
               {.821f,-.017f,.102f,.086f},{.836f,-.014f,.101f,.087f},
               {.858f,-.01f,.097f,.087f+skull*.6f},{.88f,-.009f,.095f,.087f+skull},
               {.92f,-.01f,.086f,.079f+skull},{.941f,-.012f,.074f,.068f+skull},
               {.956f,-.013f,.061f,.059f},{.968f,-.012f,.044f,.043f},
               {.974f,-.012f,.023f,.023f},{.976f,-.012f,.011f,.011f}},
            SKIN,0xfdf3ec,34);
    contour(m,{{.756f+brow,-.113f,.01f,flare},{.762f+brow,-.123f,.015f,flare+.002f},
               {.77f+brow,-.125f,.019f+nostril,flare},{.78f,-.12f,.016f+nostril*.7f,.011f},
               {.803f,-.114f,.012f,.01f},{.825f,-.11f,.009f,.01f}},SKIN,WHITE,14);
    for(float s:{-1.f,1.f}) {
        V3 ear={.001f,.784f+arch,s*.082f};
        ellipsoid(m,ear,{.019f,.029f-brow,.011f},SKIN,11,8,0xc98467);
        tube(m,{{ear+V3{-.003f,-.02f,s*.009f},.006f},
                {ear+V3{.01f,-.009f,s*.01f},.005f},
                {ear+V3{.016f,.014f,s*.01f},.006f},
                {ear+V3{.006f,.025f,s*.009f},.006f},
                {ear+V3{-.009f,.024f,s*.008f},.005f},
                {ear+V3{-.014f,.008f,s*.008f},.005f}},SKIN,8,0xffd3b6);
        ellipsoid(m,{-.119f,.766f+brow,s*flare},{.011f,.008f,.0073f},SKIN,9,6,0xeeb593);
        ellipsoid(m,{-.103f,.797f,.033f*s},{.005f,.0044f,.013f},SKIN,10,6,0x86544a);
        ellipsoid(m,{-.109f,.797f,.033f*s},{.0026f,.0036f,.0047f},HAIR,8,5);
        tube(m,{{{-.116f,.818f,.011f*s},.003f},{{-.114f,.82f,.024f*s},.005f},
                {{-.106f,.821f+arch,.04f*s},.0055f},{{-.098f,.821f+arch,.051f*s},.004f},
                {{-.087f,.812f+arch,.061f*s},.0017f}},HAIR,7,0xbf9d80);
        tube(m,{{{-.11f,.797f,.018f*s},.0014f},{{-.108f,.801f,.031f*s},.0022f},
                {{-.103f,.8f,.041f*s},.0017f},{{-.092f,.797f,.052f*s},.001f}},HAIR,6);
    }
    tube(m,{{{-.107f,.733f+lip,-mouth},.002f},{{-.112f,.735f,-.008f},.0036f},
            {{-.113f,.734f,0},.003f},{{-.112f,.735f,.008f},.0037f},
            {{-.107f,.733f+lip,mouth},.002f}},SKIN,7,0xba634e);
    tube(m,{{{-.108f,.732f+lip,-mouth},.0015f},{{-.113f,.729f,0},.004f},
            {{-.108f,.732f+lip,mouth},.0015f}},SKIN,7,0xe68e73);
    constexpr Tint hairColours[]={0xb26735,0xfec69b,0x8b6857,0x926355,0xd2bdac,
                                  0x604841,0xc87e41,0x716b63};
    Tint hair=shade(hairColours[k%8],g.range(.51f,1.16f));
    bool thinning=k%7==3,shortCrop=k%5==2||k%5==0,bunched=k%5==1;
    bool curly=k%4==0||k%4==2;
    float drop=shortCrop?.028f:bunched?.054f:g.range(.097f,.15f);
    if(!thinning)
        contour(m,{{.753f,.052f,.031f,.044f,.041f},{.806f,.043f,.052f,.067f,.069f},
                   {.86f,-.006f,.104f,.094f,.039f},{.908f,-.009f,.105f,.093f,.036f},
                   {.951f,-.012f,.083f,.081f,.043f},{.968f,-.01f,.063f,.061f,.037f},
                   {.978f,-.013f,.028f,.03f,.031f}},HAIR,hair,31,q);
    int locks=curly?37:32;
    if(shortCrop||thinning)locks=42;
    if(k%13==6)locks=0;
    float lift=g.range(-.019f,.017f),part=g.range(.012f,.041f);
    for(int j=0;j<locks;j++) {
        float a=TAU*(j+.3f*g.unit())/locks;
        if(thinning&&cosf(a)<-.51f)continue;
        float b=a+g.range(-.035f,.23f);
        float r=(shortCrop?.54f:.9f)*g.range(.008f,.015f),s=cosf(a);
        float h=eased((s+.68f)*.95f);
        V3 crown={-.018f+part*sinf(q),.947f+(shortCrop?-.008f:lift),part*cosf(q)};
        V3 heel=V3{-.005f,.879f-h*drop,0}+ring(b)*g.range(.088f,.102f);
        heel.y+=g.range(-.026f,.027f)+.013f*sinf(2*a+q);
        if(thinning) { heel.y-=.034f*h;r*=.81f; }
        std::vector<Knot> wisp;
        float wiggle=g.range(.005f,.016f);
        int pieces=curly?11:8;
        for(int l=0;l<=pieces;l++) {
            float t=float(l)/pieces;
            if(thinning)t=.52f+.48f*t;
            if(shortCrop)t=.12f+.88f*t;
            V3 p=bez(crown+ring(a)*.028f,crown+ring(a+.37f)*(shortCrop?.093f:.121f),
                     heel+Y*(shortCrop?.041f:.089f)+ring(b+.21f)*.015f,heel,t);
            float w=wiggle*(.59f+t)*(curly?1:.52f);
            float turn=t*(curly?16.9f:9.f)+a*3.33f;
            p+=V3{cosf(turn),.6f*sinf(turn),sinf(turn)}*w;
            if(l==pieces)p-=ring(b)*.005f;
            wisp.push_back({p,r*(.4f+.76f*sinf(t*PI)+.23f*t-.39f*eased((t-.83f)*6))});
        }
        tube(m,wisp,HAIR,6,shade(hair,g.range(.51f,1)));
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
    if((k%3&&k%5!=3)||k%9==3) {
        for(float s:{-1.f,1.f})for(int i=0;i<6;i++){
            float f=i*.0019f;
            tube(m,{{{-.117f,.752f-f,.006f*s},.003f},{{-.12f,.751f-f,.018f*s},.004f},
                    {{-.111f,.742f-f,.032f*s},.004f},
                    {{-.104f,.722f-f,.037f*s},.0014f}},HAIR,6,shade(hair,g.range(.44f,.95f)));
        }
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
    if(k%4==1||k%4==2||k==7) {
        float angle=g.range(-.027f,.018f);
        float width=g.range(.006f,.017f);
        std::vector<Knot> band;
        for(int j=0;j<=25;j++) {
            float a=TAU*(j%25)/25;
            band.push_back({V3{-.01f,.873f-.014f*cosf(a)+angle*sinf(a),0}
                            +ring(a)*V3{.106f,0,.099f},width*(1+.09f*cosf(6*a+q))});
        }
        Tint tie=k%3==1?0xaf7244:k%3?0x744631:0xeee2c4;
        tube(m,band,FABRIC,9,tie);
        V3 tail={.105f,.864f,.001f};
        tube(m,{{tail-X*.008f,.015f},{tail+X*.014f,.013f},
                {tail+V3{.022f,-.039f,-angle},.011f},{tail+V3{.032f,-.084f,angle},.007f}},
             FABRIC,8,tie);
    }
}
Mesh chest(int k,Tint fabric,Tint trim,float phase) {
    Mesh m;
    contour(m,{{.196f,0,.091f,.124f},{.34f,.003f,.102f,.131f},
               {.495f,-.006f,.122f,.168f},{.585f,-.004f,.118f,.207f},
               {.607f,.002f,.111f,.198f},{.62f,.005f,.103f,.188f},{.632f,.004f,.093f,.165f},
               {.644f,.004f,.087f,.148f},{.656f,.004f,.079f,.122f},
               {.667f,.003f,.077f,.103f},{.69f,.003f,.074f,.076f},
               {.715f,.002f,.068f,.064f},{.739f,.002f,.063f,.061f},
               {.772f,.012f,.042f,.05f}},SKIN,WHITE,40,phase,{},3);
    // Cloth pulls diagonally to one clasp. The extra length turns
    // back above a tight girdle and spills over it in broken pleats.
    constexpr Form sections[]={{.157f,.001f,.098f,.117f,.02f},{.185f,.003f,.112f,.136f,.029f},
        {.214f,-.002f,.121f,.141f,.033f},{.258f,0,.122f,.146f,.021f},
        {.269f,0,.134f,.158f,.04f},{.276f,.003f,.141f,.163f,.052f},
        {.291f,.001f,.146f,.174f,.057f},{.309f,0,.144f,.17f,.062f},
        {.332f,.003f,.137f,.164f,.071f},{.363f,0,.13f,.166f,.076f},
        {.415f,-.003f,.139f,.184f,.079f},{.467f,-.008f,.14f,.198f,.078f},
        {.501f,-.009f,.144f,.204f,.082f},{.529f,-.008f,.137f,.198f,.072f},
        {.534f,-.008f,.142f,.202f,.069f},{.545f,-.008f,.142f,.202f,.068f}};
    std::vector<V3> gathered;
    constexpr int count=66;
    for(auto band:sections)for(int i=0;i<=count;i++) {
        float a=TAU*(1-float(i)/count),x=cosf(a),z=sinf(a);
        float rise=eased((band.y-.24f)*3.25f);
        float twist=a+(k%2?.47f:-.28f)*rise;
        float crease=8*twist+phase+.17f*sinf(19*band.y+3*a);
        float r=band.pleat*(.66f*sinf(crease)+.42f*cosf(13*twist-2*phase-4*band.y)
                 +.23f*sinf(21*a-phase+9*band.y)+.35f*sinf(42*band.y+phase+4*a));
        float offset=.009f*sinf(3*a+phase)+.008f*sinf(5*a+2*phase);
        float h=band.y+offset-.009f*cosf(crease);
        h-=rise*z*(k%2?.051f:k%3?.015f:-.042f);
        h+=rise*(.019f*sinf(2*a+phase)+.011f*cosf(phase));
        gathered.push_back({band.x+x*(1+r)*band.depth,h,z*(1+r)*band.width});
    }
    sheet(m,count+1,std::size(sections),gathered,.005f,FABRIC,fabric);
    std::vector<Knot> seam;
    for(int i=0;i<=count;i++)seam.push_back({gathered[gathered.size()-count-1+i],.0038f});
    tube(m,seam,FABRIC,7,k%4==2?trim:shade(fabric,.78f));
    for(float s:{-1.f,1.f}) {
        if((k%2&&s>0)||(!(k%2)&&!(k%3)&&s<0))continue;
        std::vector<V3> drape;
        std::vector<Knot> selvedge;
        for(int i=0;i<=32;i++)for(int j=0;j<=14;j++) {
            float t=i/32.f,v=s>0?j/14.f:1-j/14.f,phi=t*PI;
            float z=(.044f+.051f*sinf(phi))+(v-.28f)*(.091f+.023f*cosf(phase));
            float depth=.133f+.005f*sinf(12*v+5*t+phase)-.014f*v;
            V3 p={-cosf(phi)*depth,.474f+sinf(phi)*(.211f-.03f*v+.007f*sinf(10*v-6*t)),
                  s*(z+.014f*sinf(4*t+phase))};
            drape.push_back(p);
            if(v==1)selvedge.push_back({p,.0034f});
        }
        sheet(m,15,33,drape,.007f,FABRIC,fabric);
        tube(m,selvedge,FABRIC,7,k%3==1?trim:shade(fabric,.76f));
        float z=s*(.116f+.013f*sinf(phase+1.49f));
        V3 clasp={-.05f,.657f,z};
        tube(m,{{clasp+V3{.004f,-.018f,0},.007f},{{-.011f,.669f,z},.009f},
                {{.052f,.639f,z-.004f},.005f}},FABRIC,9,trim);
        post(m,clasp-Y*.012f,clasp+Y*.006f,.015f,.013f,BRONZE,16,.004f);
        ellipsoid(m,clasp+Y*.005f,{.012f,.006f,.012f},BRONZE,13,6);
    }
    contour(m,{{.211f,-.003f,.126f,.15f,.028f},{.229f,-.003f,.131f,.156f,.023f},
               {.245f,0,.128f,.155f,.029f},{.26f,.001f,.131f,.159f,.031f}},
            FABRIC,trim,36,phase);
    tube(m,{{{-.122f,.234f,.054f},.016f},{{-.134f,.24f,.029f},.021f},
            {{-.162f,.194f,.018f},.015f},{{-.181f,.15f,.03f},.009f}},
         FABRIC,8,trim);
    return m;
}
// Oblique from the outer collar bone to the head of the humerus.
// A moving span lets the arm come forward under the pinned linen.
Mesh shoulderCap() {
    Mesh m;
    contour(m,{{-.018f,.008f,.046f,.049f},{0,.008f,.058f,.071f},
              {.024f,.004f,.061f,.082f},{.049f,.002f,.061f,.08f},
              {.074f,0,.059f,.073f},{.086f,0,.056f,.07f},
              {.098f,-.001f,.053f,.062f},{.108f,-.002f,.047f,.055f},
              {.117f,-.004f,.038f,.046f},{.125f,-.006f,.027f,.035f},
              {.131f,-.008f,.016f,.021f},{.134f,-.009f,.008f,.011f}},
            SKIN,0xfff8f3,26);
    return m;
}
Mesh upperArm() {
    Mesh m;
    // Upper arm in the frontal plane. Roll the biceps forward, tuck
    // the medial head of the triceps back into the elbow.
    contour(m,{{-.076f,.001f,.008f,.009f},{-.073f,0,.021f,.022f},
               {-.067f,-.002f,.033f,.033f},{-.059f,-.004f,.045f,.045f},
               {-.046f,-.005f,.053f,.051f},{-.031f,-.006f,.057f,.054f},
               {-.016f,-.005f,.061f,.057f},{.002f,-.004f,.064f,.059f},
               {.019f,-.003f,.066f,.063f},{.039f,-.002f,.066f,.063f},
               {.062f,.001f,.064f,.061f},{.091f,.003f,.059f,.055f},
               {.121f,.004f,.061f,.052f},{.151f,.006f,.062f,.05f},
               {.174f,.005f,.059f,.048f},{.203f,.002f,.053f,.047f},
               {.231f,-.003f,.044f,.043f},{.253f,-.008f,.038f,.036f},
               {.273f,-.008f,.039f,.037f},{.292f,-.006f,.041f,.041f},
               {.304f,-.003f,.039f,.039f},{.311f,-.002f,.035f,.036f},
               {.327f,-.002f,.025f,.027f},{.334f,-.004f,.011f,.012f}},
            SKIN,0xfff8f3,36,0,{},1);
    return m;
}
Mesh forearm() {
    Mesh m;
    contour(m,{{-.033f,.001f,.013f,.016f},{-.024f,.001f,.028f,.029f},
               {-.013f,0,.036f,.038f},{.005f,0,.042f,.042f},
               {.031f,.003f,.045f,.046f},{.056f,.006f,.048f,.047f},
               {.083f,.006f,.048f,.043f},{.117f,.005f,.044f,.04f},
               {.154f,.004f,.037f,.035f},{.195f,.002f,.029f,.029f},
               {.227f,.001f,.024f,.027f},{.246f,-.001f,.023f,.029f},
               {.261f,-.002f,.024f,.033f},{.274f,-.001f,.022f,.034f},
               {.286f,0,.022f,.034f},{.299f,.002f,.022f,.032f},
               {.31f,.002f,.021f,.029f},{.32f,.002f,.019f,.026f},
               {.33f,.003f,.015f,.02f},{.339f,.003f,.006f,.009f}},SKIN,WHITE,32,0,{},2);
    return m;
}
// Each fingertip returns under the shaft. Widen and flatten the
// loaded pads, indent the creases, then close the last phalanx.
void digit(Mesh& m,int i,float sideSign) {
    constexpr int around=16;
    struct Joint { float arc,r,span; };
    constexpr Joint profile[]={{.11f,.018f,.0135f},{-.35f,.018f,.0125f},
        {-.73f,.014f,.0115f},{-.99f,.0106f,.0101f},{-1.25f,.009f,.0098f},
        {-1.53f,.0097f,.0102f},{-1.73f,.0113f,.0106f},{-1.89f,.0107f,.0103f},
        {-2.02f,.009f,.0095f},{-2.12f,.0096f,.0098f},{-2.37f,.0086f,.009f},
        {-2.56f,.0084f,.0088f},{-2.73f,.0093f,.0091f},{-2.86f,.0087f,.0087f},
        {-2.94f,.0078f,.0082f},{-3.06f,.0081f,.0083f},{-3.29f,.0076f,.0082f},
        {-3.46f,.0059f,.0072f},{-3.53f,.0037f,.0053f},{-3.6f,.0016f,.0027f}};
    constexpr int count=std::size(profile);
    float size=i==3?.82f:i==1?1.05f:i==0?.958f:.984f;
    std::array<V3,around*count> p,n;
    auto idx=[](int r,int j) { return std::clamp(r,0,count-1)*around+(j+around)%around; };
    for(int r=0;r<count;r++) {
        Joint h=profile[r];
        float phi=h.arc*(.53f+.47f*size);
        V3 radial=ring(phi);
        V3 mid=radial*(.0221f+h.r*size)+Y*(sideSign*((i-1.48f)*.0203f
                                          +.0015f*sinf(1.7f*i+h.arc)))+X*(.019f*eased((4-r)*.25f));
        for(int j=0;j<around;j++) {
            float a=TAU*j/around;
            p[idx(r,j)]=mid+size*(radial*(h.r*cosf(a))+Y*(h.span*sinf(a)));
        }
    }
    for(int r=0;r<count;r++)for(int j=0;j<around;j++) {
        V3 tangent=p[idx(r+1,j)]-p[idx(r-1,j)],across=p[idx(r,j+1)]-p[idx(r,j-1)];
        n[idx(r,j)]=normalize(cross(tangent,across));
    }
    for(int r=0;r<count;r++)for(int j=0;j<around;j++) {
        int a=idx(r,j),b=idx(r+1,j),d=idx(r,j+1),e=idx(r+1,j+1);
        Tint c=(r==8||r==13)?0xeec4b2:r>13&&(j<3||j>=13)?0xfff9ec:0xffe8dc;
        if(r<count-1) {
            m.smooth(p[a],p[b],p[e],n[a],n[b],n[e],SKIN,c);
            m.smooth(p[a],p[e],p[d],n[a],n[e],n[d],SKIN,c);
        } else m.tri(mix(p[a],p[idx(r,j+around/2)],.5f),p[d],p[a],SKIN,c);
    }
}
Mesh fingers(float s) {
    Mesh m;
    contour(m,{{-.047f,.039f,.011f,.012f},{-.042f,.043f,.018f,.02f},
               {-.034f,.048f,.025f,.025f},{-.026f,.05f,.03f,.027f},
               {-.01f,.051f,.033f,.026f},{.011f,.051f,.03f,.026f},
               {.026f,.046f,.024f,.025f},{.038f,.041f,.018f,.022f},
               {.042f,.036f,.011f,.014f}},SKIN,WHITE,24);
    // The heel of the hand narrows into the radial and ulnar styloids.
    contour(m,{{0,0,.021f,.032f},{.013f,-.001f,.025f,.037f},
               {.027f,-.001f,.023f,.034f},{.041f,-.002f,.022f,.031f},
               {.049f,-.001f,.019f,.028f},{.055f,-.001f,.013f,.019f},
               {.059f,0,.006f,.008f}},SKIN,0xfff6e9,26,0,along(X*.044f,X,Y));
    for(int i=0;i<4;i++)digit(m,i,s);
    // The thumb opposes the first two fingers. Its root rounds over
    // the inside of the wrist, tapering back to touch the wood.
    tube(m,{{{.065f,-s*.019f,.004f},.017f},{{.054f,-s*.027f,.013f},.019f},
            {{.042f,-s*.034f,.022f},.018f},{{.032f,-s*.039f,.029f},.015f},
            {{.021f,-s*.044f,.033f},.013f},{{.013f,-s*.049f,.033f},.012f},
            {{.005f,-s*.053f,.033f},.0115f},{{-.001f,-s*.055f,.032f},.011f},
            {{-.009f,-s*.054f,.03f},.009f},{{-.012f,-s*.053f,.028f},.006f}},
            SKIN,14,0xffeddf);
    ellipsoid(m,{-.009f,-s*.061f,.032f},{.006f,.0024f,.005f},SKIN,10,6,0xfff5e9);
    return m;
}

Mesh sweep(Tier t,int sort) {
    Mesh m;
    float stop=-t.lever-.253f;
    lathe(m,{},{{stop,.021f},{stop+.009f,.026f},{stop+.022f,.026f},
          {stop+.032f,.022f},{stop+.406f,.022f},{stop+.479f,.027f},
          {-.431f,.045f},{-.15f,.04f},{.16f,.04f},{.763f,.037f},
          {t.outer-.83f,.03f},{t.outer-.41f,.026f}},WOOD,15,0xffdfa8);
    lathe(m,{},{{-.095f,.041f},{-.087f,.046f},{.064f,.046f},{.074f,.042f}},
          LEATHER,15,0x724d3a);
    for(float p:{-.123f,.097f})bind(m,Y*p,Y,.042f,.0056f,4,0xaf9068);
    bind(m,Y*(stop+.52f),Y,.031f,.0055f,5);
    // Uneven pale edges and darker, hand-rubbed sections of the loom.
    for(float a:{-.141f,.136f}) {
        V3 p=Y*(a-t.lever);
        lathe(m,p,{{-.076f,.022f},{-.066f,.0229f},{-.028f,.0227f},{.05f,.0225f},
              {.071f,.022f}},WOOD,24,0xae8056);
        for(int j=0;j<9;j++) {
            float phi=j*2.17f;
            tube(m,{{p+ring(phi)*.0222f-Y*.057f,.0007f},
                    {p+ring(phi+.04f)*.02265f,.0009f},
                    {p+ring(phi+.01f)*.0225f+Y*(.036f+.013f*sinf(j)),.0002f}},
                 WOOD,4,j%3?0xa9825e:0xf9d59c);
        }
    }
    // A short, interrupted painted band below the handle and darkened
    // scuffing over the shoulder and the working edge of the blade.
    float mark=.213f+.013f*sort;
    lathe(m,Y*mark,{{0,.04f},{.004f,.041f},{.056f,.041f},{.058f,.04f}},
          sort%3?RED_PAINT:PIGMENT,13,sort%3?0xbb7859:0xe2c595);
    constexpr Tint blades[]={0xe6cba4,0xc49773,0x977155,0xf2ddbd,0xbf996f,0xd6b498};
    blade(m,t.outer-.775f,.775f,.094f,.032f,blades[sort]);
    bind(m,Y*(t.outer-.77f),Y,.034f,.0046f,4+sort%3,sort%2?0xc4a579:0x8d7454);
    return m;
}
struct Stroke {
    Affine body,head,loom,waist;
    Affine arm[2],fore[2],hand[2],cap[2];
    V3 toe;
};
float timeOffset(int i,int k,int d) {
    return .0017f*i+.007f*d+.029f*sinf(3.1f*i+5.2f*k+1.33f*d);
}
// A single 2.4 second cycle fills bar five. The pin and butt never slide.
// The loom sweeps aft on the drive, lifts and feathers on the return. The
// two hands travel different arcs. Solve the elbow triangle independently
// at each hand rather than rotating the arms with the whole figure.
// A body can arrive a little early or late above the pin. The oar is
// still driven by its own thole and water clock. Independent spans,
// shoulder leads, elbow planes and two wrists carry that constraint.
struct Pull {
    float stature=1,width=1,reach=.348f,lead=0,rake=.055f,rock=0,twist=0;
    float high=.4f,abduction=.39f,grip=.128f,slide=0,roll=.1f;
    float look=0,nod=.06f,wind=0,strength=1,build=1;
};
Pull individual(Rng& g) {
    return {g.range(.902f,1.087f),g.range(.913f,1.11f),g.range(.267f,.438f),
            g.range(-.234f,.274f),g.range(-.029f,.161f),g.range(-.083f,.092f),
            g.range(-.12f,.106f),g.range(.094f,.88f),g.range(.143f,.81f),
            g.range(.103f,.142f),g.range(-.026f,.017f),g.range(-.01f,.207f),
            g.range(-.53f,.59f),g.range(-.081f,.183f),g.range(0,TAU),
            g.range(.973f,1.035f),g.range(.858f,1.098f)};
}
Stroke stroke(Tier t,float a,const Pull& man={}) {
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
    // Fore-and-aft lean follows the blade. Shoulder roll and the
    // phase of the pull differ between men on the same thranite bench.
    float recovery=.5f*(1-c),give=sinf(man.wind+.44f);
    float draw=sinf(a+man.lead+.116f*sinf(2*a+man.wind)+.29f*give*recovery);
    float turn=sinf(2*a+man.wind),catching=eased((-s-.33f)*1.56f);
    float finish=eased((s-.14f)*1.14f);
    float lean=man.rake-man.reach*draw+.063f*s*c+.052f*turn+.081f*give*recovery;
    float rock=man.rock+.087f*sinf(a-man.wind)-.038f*draw;
    float twist=man.twist+.098f*draw-.058f*c+.224f*catching+.072f*give*recovery;
    float neck=.73f*man.nod+.085f*cosf(a+man.lead);
    V3 hips=Y*.157f;
    auto torso=[&] {return translate(hips)*rotZ(lean)*rotX(rock)*rotY(twist)*
                     scale({.51f+.49f*man.build,man.stature+.021f*c,man.width})*translate(-hips);};
    float humerus=.302f*man.strength,forearm=.306f*man.strength;
    auto shoulderAt=[&](float sideSign) {
        float lead=man.lead*sideSign;
        return point(torso(),{-.002f-.032f*catching+.017f*finish+.046f*lead,
                     .59f+.012f*c+.009f*turn*sideSign,.179f*sideSign});
    };
    Affine knuckles[2];
    constexpr float wrist=.083f;
    for(int i=0;i<2;i++) {
        float sideSign=2*i-1;
        float grip=-t.lever+man.grip*sideSign+man.slide;
        knuckles[i]=Affine{x,d,cross(x,d),p+d*grip};
        float roll=man.roll+.23f*c+sideSign*.104f*draw-.068f*turn+.305f*finish;
        k.hand[i]=knuckles[i]*rotY(roll);
    }
    // During the catch, stretch right through the back and present an
    // almost straight pair of arms. The shoulder farther from its handle
    // sets the last few centimetres. As each elbow bends, rotate the
    // hand around the handle until the wrist follows the approaching arm.
    for(int pass=0;pass<4;pass++) {
        for(int j=0;j<5;j++) {
            float longest=0;
            for(int i=0;i<2;i++) {
                V3 shoulder=shoulderAt(2*i-1);
                longest=std::max(longest,length(point(k.hand[i],X*wrist)-shoulder));
            }
            float slack=.008f+.006f*(1+sinf(man.wind))+.004f*(1+turn);
            float extra=longest-humerus-forearm+slack;
            lean+=2.16f*std::max(extra,0.f);
            if(!pass&&!j)lean+=2.1f*catching*std::min(0.f,extra);
        }
        k.body=torso();
        for(int i=0;i<2;i++) {
            float sideSign=2*i-1;
            V3 shoulder=shoulderAt(sideSign);
            float grip=-t.lever+man.grip*sideSign+man.slide;
            V3 palm=point(k.hand[i],X*wrist);
            V3 u=normalize(palm-shoulder);
            float D=length(palm-shoulder);
            if(D>=humerus+forearm || D<=fabsf(humerus-forearm))
                throw std::logic_error("galley handle outside reach at "+std::to_string(a)+
                                       " radians, distance "+std::to_string(D));
            float alongArm=(sq(humerus)+sq(D)-sq(forearm))/(2*D);
            // Lead the inboard elbow aft at the finish. The outboard one
            // drops lower or opens wide, depending on the individual.
            float lift=man.high+.13f*draw+.146f*c+.235f*turn;
            float wide=man.abduction+.16f*finish+.12f*c-.146f*turn+.064f*sideSign+
                       recovery*(.137f+.186f*give*sideSign);
            // Transport an elbow plane with the reach, avoiding a pole
            // flip when the forearm folds back close to the shoulder.
            V3 down=cross(Z,V3{std::min(-.241f,u.x),u.y,0});
            V3 outer=normalize(cross(u,down));
            float sweep=clamp(wide+.61f*lift*finish,.17f,1.212f);
            V3 b=normalize(cross(outer,u)+outer*(sweep*sideSign));
            V3 elbow=shoulder+u*alongArm+b*sqrtf(sq(humerus)-sq(alongArm));
            if(pass<3) {
                V3 elbowDir=elbow-k.hand[i].p;
                float roll=atan2f(-dot(elbowDir,knuckles[i].z),std::max(.062f,dot(elbowDir,x)));
                float curl=.116f*turn+.18f*sideSign*man.roll+.069f*c;
                k.hand[i]=knuckles[i]*rotY(clamp(.84f*roll+curl,-.72f,1.28f));
                continue;
            }
            float girth=man.build*(1+.088f*eased(.61f+.43f*c));
            V3 hinge=normalize(cross(palm-elbow,elbow-shoulder));
            k.arm[i]=along(shoulder,elbow-shoulder,hinge)*scale({girth,humerus/.299f,girth});
            V3 collar=point(k.body,{-.003f,.593f,sideSign*.085f});
            V3 span=shoulder-collar+(elbow-shoulder)*.037f;
            k.cap[i]=along(collar,span,normalize(k.body.x)*sideSign)*
                     scale({.67f+.33f*girth,length(span)/.089f,.51f+.49f*girth});
            k.fore[i]=along(elbow,palm-elbow,-hinge)*scale({man.build,forearm/.319f,man.build});
            if(length(point(k.loom,Y*grip)-k.hand[i].p)>.00001f ||
               length(point(k.fore[i],Y*.319f)-palm)>.00001f ||
               length(point(k.arm[i],Y*.299f)-elbow)>.00001f)
                throw std::logic_error("galley lost its grip");
        }
    }
    k.waist=translate(hips)*rotZ(.54f*lean)*rotX(.48f*rock)*rotY(.51f*twist)*
            scale({1-.063f*lean,1-.16f*fabsf(lean),.65f+.35f*man.width})*translate(-hips);
    k.head=k.body*translate({-.009f+.009f*c,.719f,0})*
           rotZ(-.66f*lean+neck+.097f*sinf(a+man.wind))*
           rotY(man.look+.234f*sinf(a+man.wind-.41f)+.063f*turn+.13f*give*recovery)*
           rotX(-.79f*rock+.09f*turn);
    return k;
}
void movePart(Scene& scene,MeshId id,Affine pose,Label tag,Tint c,const Cycle& keys,float phase) {
    uint32_t idx=scene.place(id,pose,INHERIT,c,underway,tag);
    scene.animate(idx,keys,1.f/2.4f,phase);
}
// Bound the deviation of a rotating endpoint from its straight chord
// half way between successive poses. On an orthogonal frame the arc
// radius in the rotation plane is half the chord over sin(angle/2).
// The elbow, grip centre and wrist each have a fixed length lever.
float between(const Cycle& keys,int j,V3 lever) {
    const auto& a=keys[j];
    const auto& b=keys[(j+1)%cycle];
    auto aligned=[](V3 u,V3 v){return dot(normalize(u),normalize(v));};
    float trace=aligned(a.x,b.x)+aligned(a.y,b.y)+aligned(a.z,b.z);
    float angle=acosf(clamp((trace-1)*.5f,-1.f,1.f));
    return .5f*length(vector(a,lever)-vector(b,lever))*tanf(angle*.25f);
}
void Yard::crew() {
    constexpr Tint cloth[]={0xe6c698,0x9f7145,0xbfc6b8,0xd7d2ae,0x725943,0x33485d,
                            0xffecbd,0xd6b682,0x883920,0xe2d6b7,0xbab495,0x536766};
    constexpr Tint belt[]={0x8a3219,0x583926,0x253956,0x7e5729,0xc49a6b};
    constexpr int coiffures=170;
    MeshId seated[2][12],bodies[12],waists[12],heads[coiffures];
    for(int i=0;i<12;i++) {
        float u=i*1.091f;
        for(int j=0;j<2;j++) seated[j][i]=stock(rowers,lowerBody(cloth[i],belt[i%5],u,j==0));
        bodies[i]=stock(rowers,chest(i,cloth[i],belt[i%5],u));
        waists[i]=stock(rowers,bight(cloth[i],u));
    }
    for(int i=0;i<coiffures;i++) {
        Rng hair(seed+235+i);
        Mesh b,h;
        head(b,hair,i,1.13f*i);
        append(h,b,scale({hair.range(.91f,1.024f),hair.range(.808f,.93f),
                          hair.range(.911f,1.025f)})*translate(-Y*.719f));
        heads[i]=stock(rowers,std::move(h));
    }
    MeshId upper=stock(rowers,upperArm()),fore=stock(rowers,forearm());
    MeshId cap=stock(rowers,shoulderCap());
    MeshId grip[]={stock(rowers,fingers(-1)),stock(rowers,fingers(1))};
    // One draw without replacement across all six ranks, independent
    // of clothing, muscular build and the timing of the stroke.
    std::array<int,coiffures> hats;
    for(int h=0;h<coiffures;h++)hats[h]=h;
    Rng allot(seed+928);
    int selected=0;
    for(int tier=0;tier<3;tier++) {
        auto t=ranks[tier];
        MeshId loom[6];
        for(int sort=0;sort<6;sort++)loom[sort]=stock(oars,sweep(t,sort));
        for(int d:{1,-1}) {
            Rng g(seed+36+7*tier+d);
            int lastCloth=-1;
            for(int i=-t.count/2;i<=t.count/2;i++) {
                int variant=int(g.index(12));
                std::swap(hats[selected],hats[selected+allot.index(coiffures-selected)]);
                int hat=hats[selected++];
                if(lastCloth==variant)variant=(variant+5)%12;
                lastCloth=variant;
                Pull profile=individual(g);
                Cycle bodiesAt,waistsAt,paddles,headsAt,arms[2],forearms[2],hands[2],caps[2];
                for(int j=0;j<cycle;j++) {
                    auto k=stroke(t,TAU*j/cycle,profile);
                    bodiesAt[j]=k.body;paddles[j]=k.loom;headsAt[j]=k.head;
                    waistsAt[j]=k.waist;
                    for(int h=0;h<2;h++) {
                        arms[h][j]=k.arm[h];forearms[h][j]=k.fore[h];hands[h][j]=k.hand[h];
                        caps[h][j]=k.cap[h];
                    }
                }
                for(int j=0;j<cycle;j++)for(int h=0;h<2;h++) {
                    float station=-t.lever+profile.grip*(2*h-1)+profile.slide;
                    float elbow=between(arms[h],j,Y*.299f);
                    float wrist=between(forearms[h],j,Y*.319f)+between(hands[h],j,X*.083f);
                    float handle=between(paddles,j,Y*station);
                    if(elbow>.00075f||wrist>.00075f||handle>.00031f)
                        throw std::logic_error("galley midpoint gap on bench "+std::to_string(i)+
                            " phase "+std::to_string(j)+", elbow "+std::to_string(elbow)+
                            ", wrist "+std::to_string(wrist)+", grip "+std::to_string(handle));
                }
                Affine pose=translate(origin)*(d<0?port:Affine{})*translate(t.sit(i));
                Tint c=tint(V3{1,g.range(.76f,1),g.range(.72f,1)}*g.range(.56f,1));
                float phase=timeOffset(i,tier,d);
                w.s.place(seated[tier>0][variant],pose,INHERIT,c,underway,rowers);
                movePart(w.s,bodies[variant],pose,rowers,c,bodiesAt,phase);
                movePart(w.s,waists[variant],pose,rowers,c,waistsAt,phase);
                movePart(w.s,heads[hat],pose,rowers,c,headsAt,phase);
                for(int j=0;j<2;j++) {
                    movePart(w.s,cap,pose,rowers,c,caps[j],phase);
                    movePart(w.s,upper,pose,rowers,c,arms[j],phase);
                    movePart(w.s,fore,pose,rowers,c,forearms[j],phase);
                    movePart(w.s,grip[j],pose,rowers,c,hands[j],phase);
                }
                movePart(w.s,loom[hat%6],pose,oars,shade(WHITE,g.range(.67f,.99f)),paddles,phase);
            }
        }
    }
}

// A removable shore. The face of the pad follows the tangent of the
// fifth strake, while the foot bears on the side way at Z 1.95.
Mesh prop(Mesh& crossGrain,Mesh& pins,int kind) {
    Rng g(seed+908+kind);
    Mesh m;
    V3 p=bilge(0,4,.5f),t=normalize(side[5]-side[4]),n=cross(X,t);
    V3 foot={0,keel+.103f,1.951f};
    float width=g.range(.129f,.144f);
    // A hewn foot, with a broad unbroken flat on the running timber.
    bend(crossGrain,-.388f,.389f,28,[&](float x) {
        V3 c={x,keel+.052f,1.947f};
        V3 low=c-Y*.052f,high=c+Y*.052f;
        V3 w=Z*(.149f+.002f*sinf(12*x+kind));
        float chip=.004f+.016f*eased((fabsf(x)-.29f)*11);
        return cutCorners(low+w,high+w-Z*chip,high-w,low-w,.008f+chip*.43f);
    },WOOD,0xb19d81,.009f);
    // Pair of hooked oak dogs at each end of the foot. The lower
    // returns clasp the two faces of the running timber while a cross
    // pin below the sliding surface prevents the whole foot lifting.
    for(float end:{-1.f,1.f}) {
        float at=end*.306f;
        V3 bolt={at,keel-.061f,1.95f};
        post(pins,bolt-Z*.272f,bolt+Z*.272f,.023f,.022f,DARK_WOOD,18,.004f,0x846140);
        for(float s:{-1.f,1.f}) {
            V3 out=Z*s;
            auto section=[&](float x) {
                float taper=eased((fabsf(x-at)-.043f)*49);
                V3 inner={x,keel-.102f,1.95f+s*.168f};
                V3 outer=inner+out*(.048f+.006f*cosf(9*x+kind)-.007f*taper);
                V3 shoulder=inner+Y*(.201f-.019f*taper)-out*.027f;
                V3 heel=outer+Y*(.174f-.016f*taper)-out*.008f;
                // Keep a flat against the side of the runner.
                V3 b=inner+Y*.102f;
                V3 a=inner+out*.037f;
                Section points{{outer+Y*.008f,heel,shoulder,shoulder-Y*.076f,
                                    b,b-Y*.095f,inner+out*.007f,a}};
                if(s<0)std::reverse(points.begin(),points.end());
                return points;
            };
            bend(crossGrain,at-.064f,at+.064f,17,section,WOOD,
                 shade(0xb68856,g.range(.72f,1.04f)),.004f);
            V3 upper={at,keel+.064f,1.95f+.193f*s};
            post(pins,upper-out*.108f,upper+out*.015f,.017f,.016f,WOOD,14,.003f,0x856144);
            V3 endcap=bolt+out*.213f;
            post(pins,endcap-out*.005f,endcap+out*.014f,.036f,.033f,LEATHER,17,.004f,0x945a33);
            V3 wedge=bolt+out*.24f;
            V3 rake=normalize(Y+X*(.19f*end+g.range(-.11f,.11f)));
            post(crossGrain,wedge-rake*.044f,wedge+rake*.063f,.009f,.014f,WOOD,10,.003f,0xedd39d);
            for(int j=0;j<8;j++) {
                float x=at+g.range(-.045f,.044f);
                auto rim=section(x);
                V3 a=rim[s<0?7:0],b=rim[s<0?6:1];
                float start=g.range(0,.7f),stop=std::min(1.f,start+g.range(.08f,.49f));
                tube(crossGrain,{{mix(a,b,start),.0005f},
                      {mix(a,b,.5f*(start+stop))+.001f*out,.0019f},
                      {mix(a,b,stop)+X*.002f,.0004f}},j%3?DARK_WOOD:WOOD,6,j%3?0x835d3c:0xf1ce88);
            }
        }
    }
    // Replaceable packing between the strake and the saddle. The pad
    // follows the angle of the plank, including both compressed edges.
    bend(crossGrain,-.245f,.246f,32,[&](float x) {
        V3 centre=p+X*x;
        float free=eased((fabsf(x)-.21f)*31);
        V3 lo=centre-t*(.116f+.003f*sinf(26*x+kind));
        V3 hi=centre+t*(.114f+.002f*sinf(39*x-kind));
        V3 back=n*(.018f+.012f*free);
        return cutCorners(lo,lo+back,hi+back,hi,.004f);
    },LEATHER,0x925c3e,.003f);
    // Grease squeezed from beneath the loaded leather. Raised breaks,
    // wiped patches and striations face the open lower end of the slip.
    for(float sideSign:{1.f,-1.f}) {
        std::vector<Knot> rim;
        float start=g.range(-.114f,-.045f),end=g.range(.03f,.11f);
        for(int i=0;i<=22;i++){
            float u=i/22.f;
            V3 o=p+X*(.246f*sideSign)+t*mix(start,end,u)+n*.002f;
            float r=.001f+g.range(.002f,.007f)*sinf(PI*u);
            rim.push_back({o,r});
        }
        tube(crossGrain,rim,LEATHER,9,0x53372b);
        for(int j=0;j<7;j++) {
            float k=g.range(-.092f,.094f),stretch=g.range(.006f,.051f);
            V3 o=p+X*(.244f*sideSign)+t*k;
            tube(crossGrain,{{o+n*.015f,.0014f},{o+n*.003f,.0029f},
                             {o+X*(sideSign*stretch*.43f),.0027f},
                             {o+X*(sideSign*stretch)-t*.002f,.0004f}},
                             LEATHER,6,j%3?0x503725:0xbc9764);
        }
    }
    bend(crossGrain,-.227f,.227f,22,[&](float x) {
        V3 c=p+X*x+n*.018f;
        V3 thick=n*(.085f-.012f*eased((fabsf(x)-.17f)*18));
        V3 lip=t*(.111f+.002f*sinf(x*28));
        return cutCorners(c-lip,c-lip+thick,c+lip+thick,c+lip,.009f);
    },DARK_WOOD,0xedcf9d,.009f);
    // The heel cut matches the way. The shoulders take the sloping
    // saddle and leave an eased lip at the head of this particular prop.
    V3 shoulder=p+n*.102f;
    auto face=[&](float u,float dx,float z) {
        V3 b=mix(foot+Z*(z*.124f),shoulder+t*(z*.094f),u);
        float cham=.011f*(1-eased(std::min(u,1-u)*12));
        float edge=width+u*.007f+.0017f*sinf(u*12)-cham;
        float facet=.007f*sinf(u*5+kind)+.003f*sinf(u*18+2*kind);
        return b+X*(dx*edge+facet*u*(1-u));
    };
    bend(m,0,1,32,[&](float u) {
        float cut=.013f+.004f*sinf(u*19+kind)+.003f*sinf(u*36);
        return cutCorners(face(u,-1,-1),face(u,1,-1),face(u,1,1),face(u,-1,1),cut);
    },WOOD,shade(0xddc499,g.range(.76f,.98f)),.003f);
    // Worn knife edges and a few deep checks run with the grain.
    for(float sign:{-1.f,1.f}) {
        for(int j=0;j<9;j++) {
            std::vector<Knot> split;
            float z=g.range(-.77f,.78f),from=g.range(.12f,.94f);
            float to=j<2?.992f:std::min(.973f,from+g.range(.084f,.242f));
            float radius=g.range(.0007f,.0026f);
            for(int k=0;k<=8;k++) {
                float u=k*.125f;
                V3 pt=face(mix(from,to,u),sign,z+.031f*sinf(2.58f*u+j));
                split.push_back({pt,radius*(.1f+.91f*sinf(u*PI))});
            }
            tube(m,split,j%4?DARK_WOOD:WOOD,5,j%4?0x785842:0xf5deab);
        }
        // Short cheeks are housed into the base on either side. Each
        // has a raised nose tapering towards the inclined timber.
        float off=sign*(width+.057f);
        auto flank=[&](float u,float side,float top) {
            float high=.163f+.087f*sinf(2.46f*u)+.023f*kind/4;
            return foot+V3{off+side*.051f,high*top,.113f-.282f*u-.087f*top};
        };
        bend(m,0,1,17,[&](float u) {
            return cutCorners(flank(u,-1,0),flank(u,1,0),flank(u,1,1),flank(u,-1,1),
                              .009f+.002f*sinf(8*u+kind));
        },WOOD,shade(0xb19068,g.range(.65f,.95f)),.012f);
        V3 cleat=shoulder+X*(sign*.182f);
        peg(pins,cleat,n,.019f,WOOD,0xe1be8a);
        V3 stop=foot+X*(sign*.078f);
        post(pins,stop+Z*.082f,stop+Z*.151f,.021f,.018f,WOOD,11,.003f,0x957050);
    }
    // The horizontal through-pin extends beyond both cheek faces.
    // A collar and tapered cross key hold each end against the shear.
    V3 bolt=foot+V3{0,.094f,-.138f};
    post(pins,bolt-X*.326f,bolt+X*.329f,.036f,.033f,DARK_WOOD,17,.005f,0xb69d79);
    for(float sign:{-1.f,1.f}) {
        V3 c=bolt+X*(sign*(width+.106f));
        post(pins,c-X*(sign*.011f),c+X*(sign*.013f),.062f,.053f,WOOD,18,.005f,0xb78a56);
        for(int j=0;j<7;j++) {
            std::vector<Knot> smear;
            float start=g.range(0,TAU),len=g.range(.24f,1.8f);
            float r=g.range(.036f,.048f);
            for(int k=0;k<=9;k++) {
                float u=k/9.f,angle=start+len*u;
                V3 p=c+X*(sign*.013f)+(Z*cosf(angle)+Y*sinf(angle))*r;
                smear.push_back({p,.0003f+.0017f*sinf(PI*u)});
            }
            tube(pins,smear,LEATHER,6,0x664128);
        }
        V3 key=c+X*(sign*.033f);
        V3 turn=normalize(Y+Z*(.25f+kind*.071f));
        post(m,key-turn*.065f,key+turn*.077f,.009f,.019f,WOOD,10,.003f,0xf0c888);
        post(pins,bolt+X*(sign*.321f),bolt+X*(sign*.334f),.027f,.021f,WOOD,12,.003f,0xbd9769);
        V3 p=foot+X*(sign*.306f);
        post(pins,p-Y*.141f,p+Y*.024f,.021f,.023f,DARK_WOOD,15,.004f);
        beam(crossGrain,p-X*.046f+Y*.018f,p+X*.043f+Y*.018f,.021f,.017f,
             WOOD,.004f,0xdeb68c);
        for(int j=-2;j<=2;j++)
            tube(crossGrain,{{p+X*(sign*.012f)+Z*(j*.011f),.0011f},
                             {p+X*(sign*.038f)+Z*(j*.014f),.0018f},
                             {p+X*(sign*.064f)+Z*(j*.018f),.0006f}},DARK_WOOD,5,0x75573f);
    }
    return m;
}
void Yard::ways() {
    V3 grain=normalize(Y*.38f-Z*.648f);
    struct Set { MeshId cradle,wedges,bolts; };
    Set cut[5];
    for(int i=0;i<5;i++) {
        Mesh endCuts,pins;
        cut[i].cradle=stock(shores,prop(endCuts,pins,i),grain);
        cut[i].wedges=stock(shores,std::move(endCuts),X);
        cut[i].bolts=stock(shores,std::move(pins),X);
    }
    Mesh shoreEnd;
    // Two removable cheeks, cut to the bevel of the keel and shoe.
    // Both land on the half-metre way. The central wearing shoe stays
    // in direct contact with the runner for the full length of the flat.
    bend(shoreEnd,-.414f,.394f,25,[&](float x) {
        V3 bottom={x,keel,.118f},outer=bottom+Z*.113f;
        float h=.109f-.019f*eased((fabsf(x)-.315f)*12);
        return cutCorners(outer,outer+Y*h,bottom+Y*h+Z*.014f,bottom,.009f);
    },DARK_WOOD,0xc9a379,.008f);
    bend(shoreEnd,-.389f,.39f,29,[&](float x) {
        V3 shoe={x,keel+.01f,.1063f},fore=shoe+Z*.013f;
        V3 upper=shoe+Y*.073f;
        return cutCorners(fore,upper+Z*.023f,upper,shoe,.002f);
    },LEATHER,0xb2764f,.003f);
    for(float x:{-.298f,.286f}) {
        V3 seat={x,keel+.108f,.178f};
        post(shoreEnd,seat-Y*.181f,seat+Y*.045f,.021f,.022f,WOOD,12,.004f,0xd7ad79);
        // The driven key bears on a washer against the cheek. Its
        // feather end is narrow enough to start in the peg's slot.
        post(shoreEnd,seat,seat+Y*.009f,.037f,.034f,LEATHER,18,.002f,0xb1774d);
        bend(shoreEnd,x-.064f,x+.067f,7,[&](float s) {
            float u=(s-x+.064f)/.131f;
            V3 a=seat+X*(s-x)+Y*.008f;
            V3 w=Z*(.010f+.006f*u),h=Y*(.009f+.017f*u);
            return cutCorners(a+w,a+w+h,a-w+h,a-w,.002f);
        },WOOD,0xe8bd82,.001f);
        peg(shoreEnd,seat+Z*.053f-Y*.047f,Z,.014f,WOOD,0xe9ba80);
    }
    // The replaceable cheek lining folds out and lies on the way.
    // Build a continuous welt at the corner and a worn return on
    // both ends. The central flat of the shoe still takes the load.
    bend(shoreEnd,-.465f,.442f,47,[&](float x) {
        float tip=eased((fabsf(x)-.383f)*13.f);
        V3 b={x,keel-.0017f,.102f};
        V3 w=Z*(.0165f+.004f*tip);
        return cutCorners(b+w,b+w+Y*(.026f-.017f*tip),
                          b+Y*(.012f-.007f*tip),b,.0015f);
    },LEATHER,0xd49d61,.001f);
    for(float sign:{-1.f,1.f}) {
        float end=sign<0?-.414f:.394f;
        bend(shoreEnd,end-.039f,end+.043f,9,[&](float x) {
            V3 a={x,keel-.0017f,.103f};
            float h=.004f+.0047f*eased(sign*(x-end)*33.f);
            V3 w=Z*(.108f+.006f*sinf(76*x));
            return cutCorners(a+w,a+w+Y*h,a+Y*h,a,.001f);
        },LEATHER,0xc18954,.001f);
    }
    // Witness marks on the shoe stop where the wedges bear against it.
    // A darker heel of grease follows each keyed end down onto the way.
    Mesh wear;
    for(float sign:{-1.f,1.f}) {
        Rng scratches(seed+(sign<0?39:40));
        for(int i=0;i<14;i++) {
            float start=scratches.range(.364f,.46f),stop=scratches.range(.48f,1.225f);
            if(i<3)stop=1.46f;
            V3 c={0,keel+scratches.range(.013f,.079f),.106f};
            tube(wear,{{c+X*(sign*start),.0009f},{c+X*(sign*.476f),.0028f},
                    {c+X*(sign*stop)-Y*.002f,.0004f}},i%4?DARK_WOOD:WOOD,6,
                 i%4?0x765134:0xd8a675);
        }
        std::vector<Knot> bead;
        for(int i=0;i<=26;i++) {
            float u=i/26.f;
            bead.push_back({V3{sign*(.324f+u*.369f),keel+.003f,.101f+.002f*sinf(18*u)},
                          .001f+sinf(PI*u)*scratches.range(.004f,.009f)});
        }
        tube(shoreEnd,bead,LEATHER,8,0x603524);
    }
    MeshId rub=stock(hauled,std::move(wear),X);
    MeshId key=stock(shores,std::move(shoreEnd),X);
    // A thin tallow dressing under the flat of the shoe fills scoring
    // in the way. Under a broad foot the layer is squeezed still thinner.
    Mesh tallow;
    auto dressing=[&](float x,float z,float halfLength,float w,float film) {
        bend(tallow,x-halfLength,x+halfLength,24,[&](float s) {
            V3 top={s,keel+.0003f,z};
            V3 side=Z*(w+.0017f*sinf(13*s+5*z));
            V3 lower=top-Y*(film+.0003f);
            return cutCorners(lower+side,top+side,top-side,lower-side,.0006f);
        },LEATHER,0x58462c,.0004f);
    };
    for(int j=-3;j<=3;j++) {
        float x=j*3.432f+.046f;
        dressing(3.428f*j,0,1.714f,.095f,.0035f);
        for(float sign:{-1.f,1.f}) {
            dressing(x,1.947f*sign,.376f,.136f,.0029f);
            if(abs(j)==3)dressing(x,.175f*sign,.39f,.048f,.0017f);
        }
    }
    // A compressed band at the turn of each lower arris. The free
    // outer lip is notched and feathered by dragging over the rail.
    for(float sign:{-1.f,1.f}) {
        Rng g(seed+(sign<0?42:43));
        for(int i=-6;i<=6;i++) {
            float y=g.range(.009f,.016f),j=i*1.843f;
            bend(tallow,j-.9215f,j+.9215f,65,[&](float x) {
                float rough=.0023f*sinf(41*x)+.0013f*cosf(19*x);
                V3 a={x,keel-.0035f,.087f*sign};
                V3 out=Z*sign;
                V3 b=a+out*(.029f+rough);
                V3 c=a+out*.019f+Y*(y+rough);
                V3 p=b+Y*(.006f+rough);
                return sign>0?cutCorners(b,p,c,a,.0009f):cutCorners(a,c,p,b,.0009f);
            },LEATHER,i%3==0?0xc08a51:0xb67b47,.0006f);
        }
    }
    auto grease=stock(shores,std::move(tallow),X);
    for(auto& b:dry) {
        w.s.place(grease,b.vessel*along({},X));
        Rng g(seed+74+b.index);
        for(int d:{-1,1}) {
            Affine f=b.vessel*(d==1?Affine{}:port);
            for(int j=-3;j<=3;j++) {
                float x=j*3.432f+.046f;
                Tint c=shade(WHITE,g.range(.61f,.99f));
                auto& kit=cut[(j+3+2*b.index+(d+1))%5];
                w.s.place(kit.cradle,f*translate(X*x)*along({},grain),INHERIT,c);
                w.s.place(kit.wedges,f*translate(X*x)*along({},X),INHERIT,c);
                w.s.place(kit.bolts,f*translate(X*x)*along({},X),INHERIT,c);
                if(abs(j)==3) {
                    auto pos=f*translate(X*x)*along({},X);
                    w.s.place(key,pos);
                    w.s.place(rub,pos,INHERIT,c);
                }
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
// Intersect lines normal to the slip with its actual rail triangles
// before the scene TLAS is built. Include the worn and sloping arrises.
void bearingAudit(const Scene& scene,const Berth& b) {
    struct Contact {V3 p; float film,gap=1; int part;};
    std::vector<Contact> test;
    for(int j=-3;j<=3;j++)for(int i=-5;i<=5;i++) {
        float x=3.432f*j+.046f+.072f*i;
        for(float z:{-.08f,-.042f,0.f,.042f,.08f})test.push_back({{x,keel,z},.0035f,1,0});
        for(float side:{-1.f,1.f}) {
            for(float z:{-.123f,-.07f,0.f,.07f,.123f})
                test.push_back({{x,keel,side*(1.947f+z)},.0029f,1,1});
            if(abs(j)==3)for(float z:{.145f,.175f,.206f})
                test.push_back({{x,keel,side*z},.0017f,1,2});
        }
    }
    auto vessel=inverse(b.vessel);
    for(uint32_t i=0;i<scene.placementCount();i++) {
        if(scene.label(i)!="harbour.slip")continue;
        auto inst=scene.placementInstance(i);
        Affine local=vessel*inverse(inst.inv);
        const auto& root=scene.blas[inst.root];
        if(root.hi.y-root.lo.y<3.98f||fabsf(local.p.z)>2.3f||fabsf(local.p.x)>14)continue;
        auto visit=[&](auto& self,uint32_t id)->void {
            const auto& n=scene.blas[id];
            if(!n.count) {self(self,n.first);self(self,n.first+1);return;}
            for(uint32_t j=n.first;j<n.first+n.count;j++) {
                const auto& f=scene.tris[j];
                V3 a=point(local,f.a),e=vector(local,f.e1),d=vector(local,f.e2);
                float det=e.x*d.z-d.x*e.z;
                if(fabsf(det)<1e-10f || a.y<keel-.02f)continue;
                for(auto& c:test) {
                    V3 h=c.p-a;
                    if(fabsf(h.x)>.21f||fabsf(h.z)>.14f)continue;
                    float s=(h.x*d.z-d.x*h.z)/det,t=(e.x*h.z-h.x*e.z)/det;
                    if(s>=0&&t>=0&&s+t<=1)c.gap=std::min(c.gap,h.y-e.y*s-d.y*t);
                }
            }
        };
        visit(visit,inst.root);
    }
    for(int k=0;k<3;k++) {
        int hits=0,count=0,joints=0;float mn=1,mx=0;
        for(auto& t:test)if(t.part==k) {
            if(t.gap==1) {joints++;continue;}
            count++;
            if(t.gap<=t.film)hits++;
            mn=std::min(mn,t.gap);
            mx=std::max(mx,t.gap);
        }
        std::cerr<<"way "<<b.index<<", part "<<k<<", timber gap mm "<<1000*mn
                 <<" to "<<1000*mx<<", through tallow "<<hits<<"/"<<count
                 <<", open joints "<<joints<<"\n";
    }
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
        // Bound the hull, yards, and entire moving sweep in the frame
        // of the ship. An oblique track can run nearer the channel.
        V3 offset=c.eye-(origin+speed*(i/30.f));
        if(fabsf(offset.z)<8 && fabsf(offset.x)<19 && offset.y<13)
            throw std::logic_error("lens inside galley lane");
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
        if(std::getenv("POLIS_GALLEYS_AUDIT"))bearingAudit(w.s,b);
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
    see("steering-detail",{-14.773f,3.582f,2.217f},{-14.12f,3.21f,1.54f},29);
    see("steering-key",{-14.33f,3.54f,2.425f},{-14.10f,3.23f,1.605f},23);
    see("steering-grip",{-13.88f,3.977f,.584f},{-14.418f,3.16f,.895f},45);
    see("steering-pad",{-14.04f,2.413f,2.63f},{-14.626f,2.247f,1.774f},31);
    see("steering-collar",{-15.515f,2.243f,2.228f},{-14.679f,2.224f,1.725f},29);
    see("port-face",{-19.36f,3.39f,-7.42f},{-15.58f,1.661f,-.99f},37);
    see("port-oblique",{-12.35f,2.93f,-6.63f},{-14.752f,1.696f,-1.787f},44);
    see("port-span",{-16.711f,3.837f,-3.894f},{-14.57f,2.716f,-1.417f},35);
    see("port-path",{-13.063f,4.451f,-3.317f},{-14.561f,2.761f,-1.472f},43);
    see("port-low",{-14.282f,1.404f,-3.694f},{-14.648f,1.892f,-1.663f},37);
    see("port-join",{-15.800f,2.61f,-3.329f},{-14.626f,2.237f,-1.734f},32);
    see("port-lining",{-15.332f,2.585f,-2.182f},{-14.606f,2.239f,-1.766f},23);
    see("port-flank",{-13.955f,2.501f,-2.291f},{-14.589f,2.219f,-1.803f},29);
    see("port-detail",{-14.561f,3.551f,-2.18f},{-14.112f,3.188f,-1.426f},33);
    see("port-head",{-13.911f,3.891f,-.512f},{-14.26f,3.177f,-.994f},45);
    see("port-tail",{-14.57f,4.471f,-1.047f},{-14.963f,2.983f,-.582f},41);
    see("port-horn",{-15.04f,2.906f,-.968f},{-15.453f,2.631f,-.516f},39);
    see("rig-face",{15.3f,5.2f,4.89f},{.67f,6.51f,0},43);
    see("rig-oblique",{6.08f,11.35f,9.7f},{.82f,7.55f,0},39);
    see("rig-join",{2.44f,9.56f,1.6f},{.74f,7.61f,.09f},36);
    see("rig-detail",{-1.95f,7.05f,4.68f},{.44f,7.42f,3.495f},30);
    see("rig-linen",{2.8f,7.44f,1.56f},{.52f,7.28f,2.91f},24);
    see("rig-clew",{1.323f,6.975f,-6.33f},{.711f,7.098f,-5.34f},31);
    see("rig-gasket",{-.307f,7.826f,-2.307f},{.63f,7.443f,-2.654f},32);
    see("rig-fold",{-2.391f,7.94f,1.18f},{.653f,7.184f,-2.844f},27);
    see("rig-tackle",{5.25f,3.86f,3.96f},{3.44f,2.48f,2.32f},37);
    see("rowers-face",{2.2f,4.52f,6.38f},{-.76f,1.75f,1.21f},33);
    see("rowers-oblique",{-4.21f,4.94f,2.99f},{-.58f,1.43f,1.14f},35);
    see("rowers-join",{.79f,4.48f,3.92f},{.114f,1.407f,1.58f},29);
    see("rowers-detail",{-.829f,2.571f,2.188f},{-.216f,2.18f,1.699f},32);
    see("rowers-floor",{-12.381f,.425f,.402f},{-10.76f,.204f,.62f},33);
    see("rowers-water",{-11.685f,.741f,.156f},{-10.38f,.119f,.278f},36);
    see("rowers-collar",{5.218f,3.245f,4.905f},{4.227f,2.179f,1.588f},26);
    see("rowers-catch",{-7.017f,3.413f,6.099f},{-5.34f,1.883f,1.477f},27);
    see("rowers-sandal",{-12.107f,.276f,.614f},{-10.949f,.139f,.582f},28);
    see("rowers-seat",{.712f,1.783f,2.142f},{.216f,1.649f,1.709f},29);
    see("rowers-sash",{.577f,2.042f,2.404f},{.113f,1.799f,1.699f},31);
    for(int j=0;j<8;j++) {
        std::string mark=std::to_string(j);
        V3 d=speed*(.3f*j);
        see("backs-"+mark,d+V3{4.924f,3.364f,5.06f},d+V3{3.593f,2.066f,1.785f},25);
        see("reach-"+mark,d+V3{-4.962f,3.318f,5.194f},d+V3{-4.402f,2.057f,1.672f},23);
        see("hands-"+mark,d+V3{5.49f,2.465f,2.246f},d+V3{5.783f,2.129f,1.729f},42);
        see("knees-"+mark,d+V3{-.199f,2.006f,2.231f},d+V3{.031f,1.752f,1.739f},36);
        see("thumb-"+mark,d+V3{-4.739f,2.193f,1.209f},d+V3{-4.483f,2.145f,1.728f},41);
        see("bottom-"+mark,d+V3{-12.487f,.673f,.231f},d+V3{-10.765f,.509f,.609f},38);
        see("feet-"+mark,d+V3{-12.381f,.425f,.402f},d+V3{-10.76f,.204f,.62f},33);
        see("blades-"+mark,d+V3{5.3f,1.594f,7.701f},d+V3{2.14f,.108f,4.681f},24);
        if(j%2==0) {
            see("waist-"+mark,d+V3{.459f,1.985f,2.324f},d+V3{.15f,1.816f,1.713f},36);
            see("neck-"+mark,d+V3{-1.407f,2.637f,2.626f},d+V3{-.504f,2.138f,1.729f},34);
            see("load-"+mark,d+V3{-1.983f,2.94f,3.16f},d+V3{-.812f,2.125f,1.66f},36);
            see("pull-"+mark,d+V3{2.444f,3.946f,4.097f},d+V3{3.029f,2.031f,1.579f},27);
            see("ride-"+mark,d+V3{-3.573f,2.82f,4.395f},d+V3{-.856f,2.12f,1.56f},24);
            see("wake-"+mark,d+V3{10.764f,3.832f,8.683f},d+V3{4.806f,1.12f,2.86f},28);
        }
    }
    V3 stepAt=speed*1.8f+ranks[0].sit(-13);
    auto foot=[&](std::string name,V3 p,V3 q,float angle) {
        see("stop-"+name,stepAt+p,stepAt+q,angle);
    };
    foot("wide",{-1.482f,.263f,-.342f},{-.634f,-.079f,0},31);
    foot("front",{-1.286f,-.048f,.076f},{-.871f,-.131f,.014f},32);
    foot("heel",{-.67f,-.073f,-.016f},{-.901f,-.147f,.117f},32);
    foot("toe",{-.873f,-.142f,-.309f},{-.855f,-.148f,-.128f},28);
    foot("peg",{-1.057f,-.078f,-.248f},{-.887f,-.148f,-.143f},32);
    foot("board",{-.863f,-.074f,-.43f},{-.797f,-.161f,-.124f},27);
    see("heel-grip",{.087f,1.374f,1.697f},{-.248f,1.285f,1.817f},32);
    see("heel-sole",{-.066f,1.292f,1.713f},{-.251f,1.264f,1.807f},26);
    see("heel-lock",{-.587f,1.394f,2.152f},{-.428f,1.282f,1.835f},34);
    see("heel-step",{.157f,1.463f,2.329f},{-.351f,1.299f,1.766f},36);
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
    drySee("shores-bolt",{11.177f,-.613f,2.135f},{10.57f,-.818f,1.876f},23);
    drySee("shores-seat",{11.124f,-.335f,1.544f},{10.344f,-.536f,1.374f},22);
    drySee("shores-foot",{9.64f,-.478f,2.408f},{10.229f,-.873f,1.846f},36);
    drySee("shores-loaded",{7.983f,-.297f,2.12f},{6.936f,-.713f,1.632f},32);
    drySee("shores-underside",{11.622f,-1.25f,2.833f},{10.382f,-.756f,1.617f},32);
    drySee("shores-line",{-19.52f,1.618f,2.31f},{-17.538f,.771f,.953f},47,1);
    drySee("shores-post",{-18.588f,.03f,1.377f},{-20.033f,-.595f,.923f},31,1);
    drySee("shores-pin",{-17.128f,2.311f,2.139f},{-15.363f,1.71f,1.233f},27,1);
    drySee("hauled-overhead",{.86f,34.16f,25.86f},{1,0,11.21f},57);
    drySee("side-east",{3.136f,.653f,-27.845f},{0,.944f,0},40);
    drySee("side-west",{18.627f,.714f,23.991f},{3.791f,.847f,0},38,0);
    drySee("channel-west",{22.46f,.336f,2.211f},{13.771f,.536f,.219f},38,0);
    drySee("channel-east",{20.448f,.116f,-2.377f},{13.492f,.433f,-.296f},39);
    drySee("keel-fall",{14.716f,-.941f,1.493f},{11.999f,-.889f,.102f},22,0);
    drySee("keel-block",{11.191f,-1.111f,.687f},{10.337f,-.963f,.159f},26);
    drySee("keel-pair",{12.458f,-.831f,-2.475f},{10.466f,-.746f,-.977f},31);
    drySee("keel-key",{9.494f,-1.031f,-.8f},{10.309f,-.949f,-.148f},24,0);
    drySee("keel-edge",{11.516f,-.974f,.674f},{10.877f,-1.009f,.132f},15,0);
    drySee("keel-scarf",{10.974f,-.938f,-.622f},{10.705f,-.974f,-.131f},19,0);
    drySee("way-span",{16.301f,-.19f,1.659f},{10.45f,-.455f,.31f},28,1);
    drySee("way-seat",{14.63f,-.53f,-1.987f},{10.431f,-.793f,-.1f},28,1);
    drySee("way-full",{19.1f,1.774f,-20.918f},{2.8f,.417f,0},42);
    drySee("way-sides",{13.511f,-.51f,-2.421f},{10.437f,-.814f,-.799f},26);
    drySee("way-end",{11.576f,-1.067f,.426f},{10.496f,-.948f,.15f},22);
    drySee("way-lip",{11.029f,-.993f,.429f},{10.799f,-1.001f,.143f},21);
    drySee("way-edging",{11.439f,-.946f,-.589f},{11.197f,-1.012f,-.104f},18);
    drySee("way-under",{11.986f,-1.072f,-1.33f},{10.394f,-.94f,-.233f},24);
    drySee("way-key",{11.057f,-.866f,-.489f},{10.575f,-.933f,-.17f},21);
    drySee("way-peg",{11.551f,-.89f,-2.467f},{10.611f,-.91f,-1.902f},28);
    drySee("way-nose",{10.996f,-.985f,.293f},{10.721f,-.965f,.153f},27);
    drySee("way-sole",{11.004f,-.97f,.313f},{10.807f,-1.011f,.126f},16);
    drySee("way-gap",{11.21f,-.941f,-.493f},{10.828f,-1.017f,-.143f},17);
    drySee("way-foot",{11.86f,-.387f,2.586f},{10.286f,-.737f,1.242f},32,1);
    drySee("way-face",{11.78f,-.923f,1.266f},{10.526f,-.914f,.11f},22,1);
    drySee("cut-load",{12.926f,-.783f,.034f},{10.05f,-.909f,0},47);
    drySee("cut-span",{11.902f,-.572f,-1.237f},{10.048f,-.926f,-.93f},42);
    drySee("cut-keel",{10.756f,-.955f,-.034f},{10.035f,-.991f,0},35);
    drySee("cut-core",{10.371f,-.901f,.176f},{10.032f,-1.004f,.036f},34);
    drySee("cut-end",{10.528f,-1.066f,-.231f},{10.025f,-1.005f,-.064f},27);
    drySee("cut-yoke",{10.821f,-.896f,2.126f},{10.037f,-1.049f,1.95f},32);
    drySee("cut-heel",{10.924f,-.672f,-2.558f},{10.034f,-.953f,-1.865f},31);
    drySee("clamp-pair",{11.495f,-.667f,2.613f},{10.399f,-.868f,1.897f},32);
    drySee("clamp-face",{10.87f,-.92f,2.81f},{10.371f,-.966f,1.964f},33);
    drySee("clamp-pin",{11.122f,-.903f,2.508f},{10.645f,-1.029f,2.166f},27);
    drySee("clamp-thrust",{10.966f,-1.074f,2.423f},{10.682f,-1.025f,2.05f},30);
    drySee("clamp-return",{11.347f,-1.064f,-2.474f},{10.323f,-.884f,-1.89f},32);
    drySee("clamp-lock",{9.699f,-.847f,2.56f},{10.04f,-.989f,2.118f},29);
    drySee("clamp-foot",{11.203f,-.821f,1.281f},{10.544f,-.932f,1.823f},29);
    drySee("clamp-sole",{11.386f,-.959f,.66f},{10.829f,-.991f,.106f},21);
    drySee("heel-east",{11.758f,-.663f,-2.607f},{10.387f,-.778f,-1.582f},33);
    drySee("heel-west",{11.759f,-.804f,2.291f},{10.367f,-.774f,1.627f},38,0);
    drySee("pad-east",{11.084f,-.436f,-1.56f},{10.446f,-.529f,-1.31f},28);
    drySee("pad-west",{9.656f,-.733f,1.969f},{10.326f,-.551f,1.285f},28,0);
}
// Inspection cutaway. Copy the actual static ways before adding the
// vessels. Retain the six foundations, anchors and survey cameras.
// Only for --only harbour,galleys with POLIS_GALLEYS_OPEN_WAYS=1.
void exposeWays(Scene& scene) {
    Scene open;
    std::unordered_map<uint32_t,MeshId> meshes;
    constexpr Label label="harbour.slip";
    for(uint32_t i=0;i<scene.placementCount();i++) {
        if(scene.label(i)!=label)continue;
        auto item=scene.placementInstance(i);
        if(!meshes.contains(item.root)) {
            Mesh kit;
            auto copy=[&](auto& self,uint32_t id)->void {
                const Node& n=scene.blas[id];
                if(!n.count) {self(self,n.first);self(self,n.first+1);return;}
                for(uint32_t j=n.first;j<n.first+n.count;j++) {
                    Tri f=scene.tris[j];
                    if(f.smooth!=NONE) {
                        kit.normals.push_back(scene.smooth[f.smooth]);
                        f.smooth=uint32_t(kit.normals.size()-1);
                    }
                    kit.tris.push_back(f);
                }
            };
            copy(copy,item.root);
            meshes[item.root]=open.addMesh(label,std::move(kit));
        }
        open.place(meshes.at(item.root),scene.placementPose(i),item.mat,item.tint);
    }
    if(meshes.empty())throw std::logic_error("open ways require harbour");
    open.cameras=std::move(scene.cameras);
    scene=std::move(open);
}
// Section the actual assembled timber and packing. Step the plane
// slightly between the rail, cheek kit and hull to reveal their seams
// even in clay. The original vertical and athwartship positions remain
// fixed. The caps use the materials from the intersected surfaces.
void sectionWays(Scene& scene,const Berth& berth,bool yoke) {
    Scene cut;
    struct Edge { V3 a,b; Mat mat; Tint dye; };
    const Affine local=inverse(berth.vessel);
    for(uint32_t i=0;i<scene.placementCount();i++) {
        auto label=scene.label(i);
        if(label!=hauled && label!=shores && label!="harbour.slip")continue;
        auto inst=scene.placementInstance(i);
        Affine pose=scene.placementPose(i),frame=local*pose,back=inverse(frame);
        const auto& shape=scene.blas[inst.root];
        bool rail=shape.hi.y-shape.lo.y>3.98f && fabsf(frame.y.x)>.9f;
        float x=label==hauled?10.017f:label==shores?10.035f:rail?10.054f:10.081f;
        if(yoke)x+=.307f;
        std::vector<Edge> edges;
        Mesh m;
        auto visit=[&](auto& self,uint32_t id)->void {
            const auto& n=scene.blas[id];
            V3 c=point(frame,(n.lo+n.hi)*.5f),d=(n.hi-n.lo)*.5f;
            V3 r=absv(frame.x)*d.x+absv(frame.y)*d.y+absv(frame.z)*d.z;
            if(c.x-r.x>x||c.x+r.x<7.3f||fabsf(c.z)-r.z>2.65f||c.y-r.y>.5f)return;
            if(!n.count){self(self,n.first);self(self,n.first+1);return;}
            for(uint32_t j=n.first;j<n.first+n.count;j++) {
                const auto& f=scene.tris[j];
                V3 vertex[]{f.a,f.a+f.e1,f.a+f.e2};
                V3 hit[2],keep[4];
                int cuts=0,count=0;
                for(int k=0;k<3;k++) {
                    V3 a=vertex[k],b=vertex[(k+1)%3];
                    float da=point(frame,a).x-x,db=point(frame,b).x-x;
                    if(da<=0)keep[count++]=a;
                    if((da<=0)!=(db<=0)) {
                        V3 p=mix(a,b,da/(da-db));
                        keep[count++]=p;
                        hit[cuts++]=point(frame,p);
                    }
                }
                for(int k=2;k<count;k++)m.tri(keep[0],keep[k-1],keep[k],f.mat,f.tint);
                if(cuts==2 && fabsf(hit[0].z-hit[1].z)>1e-7f)
                    edges.push_back({hit[0],hit[1],f.mat,f.tint});
            }
        };
        visit(visit,inst.root);
        if(m.tris.empty())continue;
        // Intersect the true cross section at each lateral break.
        // Each successive pair of crossings bounds solid material.
        std::vector<float> breaks;
        for(const auto& e:edges) {breaks.push_back(e.a.z);breaks.push_back(e.b.z);}
        std::sort(breaks.begin(),breaks.end());
        std::vector<std::pair<float,int>> order;
        auto at=[&](const Edge& e,float z) {
            return V3{x,mix(e.a.y,e.b.y,(z-e.a.z)/(e.b.z-e.a.z)),z};
        };
        for(size_t j=1;j<breaks.size();j++) {
            float a=breaks[j-1],b=breaks[j],mid=(a+b)*.5f;
            if(b-a<.000003f)continue;
            order.clear();
            for(int k=0;k<int(edges.size());k++) {
                const auto& e=edges[k];
                if((e.a.z<mid)!=(e.b.z<mid))order.push_back({at(e,mid).y,k});
            }
            std::sort(order.begin(),order.end());
            for(size_t h=1;h<order.size();h+=2) {
                const auto& lo=edges[order[h-1].second];
                const auto& hi=edges[order[h].second];
                m.quad(point(back,at(lo,a)),point(back,at(hi,a)),
                       point(back,at(hi,b)),point(back,at(lo,b)),lo.mat,lo.dye);
            }
        }
        cut.place(cut.addMesh(label,std::move(m)),pose,inst.mat,inst.tint);
    }
    cut.cameras=std::move(scene.cameras);
    scene=std::move(cut);
}
void buildGalleys(World& w) {
    if(auto flag=std::getenv("POLIS_GALLEYS_OPEN_WAYS");flag&&Label(flag)=="1")
        exposeWays(w.s);
    Yard y(w);
    y.shell();y.gallery();y.extremities();y.decks();y.rigging();y.steeringGear();
    y.crew();y.ways();y.contacts();y.views();
    if(auto flag=std::getenv("POLIS_GALLEYS_SECTION");flag&&(Label(flag)=="1"||Label(flag)=="2"))
        sectionWays(w.s,y.dry[2],Label(flag)=="2");
}
const WorldModule module{"galleys",66,buildGalleys};
} // namespace
} // namespace polis
