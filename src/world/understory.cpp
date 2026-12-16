#include "world.hpp"
#include "geom.hpp"
#include "terrain.hpp"
#include "houses.hpp"
#include "cameras.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>

namespace polis {
namespace {
using geo::Rng;
using geo::Knot;
constexpr V3 X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr uint64_t seed=0x434150504152ull;
constexpr float golden=2.39996323f;
const bool report=std::getenv("POLIS_UNDERSTORY")!=nullptr;
float sq(float x) {return x*x;}
V3 dir(float a) {return {sinf(a),0,cosf(a)};}
Tint fade(Tint c,float t) {return tint(untint(c)*t);}
float ease(float a,float b,float x) {
    float u=saturate((x-a)/(b-a));
    return u*u*(3-2*u);
}

// A set of cupped cross sections. The blade twists around its midrib.
// The returned point is at the apex, where the husks sometimes bear awns.
V3 blade(Mesh& m,V3 base,V3 axis,V3 face,float width,float droop,float twist,
         Tint top,Tint lining,Mat material=LEAF,int n=5,float taper=0,
         float cup=.25f,float thickness=.00039f,bool rib=false) {
    float L=length(axis);
    V3 d=axis/L, across=normalize(cross(d,face)), up=cross(across,d);
    V3 old[6],oldN[6],mid{};
    for(int j=0;j<=n;j++) {
        float t=float(j)/n, a=t*twist;
        V3 p=base+axis*t+up*(L*droop*t*(1-t));
        V3 tangent=normalize(d+up*(droop*(1-2*t)));
        V3 w=across*cosf(a)+cross(across,tangent)*sinf(a), v=cross(w,tangent);
        float h=.5f*width*mix(.025f+.975f*powf(sinf(PI*t*.999f),.63f),1-.968f*t,taper);
        V3 next[6],norms[6];
        for(int k=0;k<3;k++) {
            float f=k-1;
            V3 q=p+w*(f*h)+v*(f*f*h*cup);
            V3 normal=normalize(v-w*(2*cup*f));
            next[k]=q; next[k+3]=q-v*thickness;
            norms[k]=normal; norms[k+3]=-normal;
        }
        if(j) {
            for(int k=0;k<2;k++) {
                int i=k+3;
                m.smooth(old[k],old[k+1],next[k+1],oldN[k],oldN[k+1],norms[k+1],material,top);
                m.smooth(old[k],next[k+1],next[k],oldN[k],norms[k+1],norms[k],material,top);
                m.smooth(old[i],next[i+1],old[i+1],oldN[i],norms[i+1],oldN[i+1],material,lining);
                m.smooth(old[i],next[i],next[i+1],oldN[i],norms[i],norms[i+1],material,lining);
            }
            m.quad(old[0],next[0],next[3],old[3],material,lining);
            m.quad(next[2],old[2],old[5],next[5],material,lining);
            if(rib&&j<n)
                geo::tube(m,{{mid,.00071f*(1.08f-t)},{p,.00071f*(1-t)}},material,4,fade(top,1.34f));
        }
        if(j==0 || j==n) for(int k=0;k<2;k++) {
            if(j) m.quad(next[k],next[k+1],next[k+4],next[k+3],material,lining);
            else m.quad(next[k+1],next[k],next[k+3],next[k+4],material,lining);
        }
        mid=p;
        std::copy_n(next,6,old); std::copy_n(norms,6,oldN);
    }
    return mid;
}

void ligament(Mesh& m,V3 a,V3 b,float r,float s,Mat mat,Tint c,int sides=6) {
    geo::tube(m,{{a,r},{b,s}},mat,sides,c);
}

void bent(Mesh& m,std::initializer_list<Knot> joints,Mat mat,int sides,Tint c,int steps=4) {
    std::vector<Knot> path;
    auto a=joints.begin(), end=joints.end()-1;
    for(auto i=a;i<end;i++) {
        V3 p=i->p,q=i[1].p;
        V3 u=i==a?q-p:(q-i[-1].p)*.5f,v=i+1==end?q-p:(i[2].p-p)*.5f;
        for(int k=0;k<steps;k++) {
            float t=float(k)/steps, s=1-t;
            path.push_back({mix(p,q,t*t*(3-2*t))+u*(t*s*s)-v*(s*t*t),
                            mix(i->radius,i[1].radius,t)});
        }
    }
    path.push_back(*end);
    geo::tube(m,path,mat,sides,c);
}

// The field vine is winter-pruned to a low, open cup. A split stake
// holds the head. A crossed rush tie keeps the wood off the trunk.
struct Vines {
    struct Stock {
        MeshId mesh;
        struct Spur {V3 p;float yaw;};
        std::vector<Spur> eyes;
        V3 tie,cut;
    };
    std::vector<Stock> old;
    std::vector<MeshId> lateral,bunch;
    V3 leaf,tendril;
    static constexpr auto woody="understory.vine", growing="understory.shoots",
                          harvest="understory.grapes";
    static Mesh support(Stock& s,Rng& r) {
        Mesh m;
        V3 a{.018f,0,.015f},b{-.018f,.113f,.025f},c{0,.234f,0},d{0,.36f,0};
        V3 e{r.range(-.031f,.037f),.448f,-.014f};
        auto trunk=[=](float t) {
            V3 knots[]={a-Y*.166f,a,b,c,d,e};
            int k=std::min(4,int(t));
            V3 u=knots[k+1]-knots[std::max(k-1,0)],v=knots[std::min(k+2,5)]-knots[k];
            float b=t-k,a=1-b;
            return mix(knots[k],knots[k+1],b*b*(3-2*b))+(u*(a*a*b)-v*(b*b*a))*.5f;
        };
        // Growth ridges spiral across the waist and spread into buried roots.
        float widths[]={.061f,.074f,.056f,.038f,.039f,.064f};
        auto skin=[&](float q,float t) {
            int k=std::min(4,int(t));
            float twist=q+.413f*t+.139f*sinf(2*t+q);
            float f=1+.111f*sinf(q*4)+.084f*cosf(q*9)+.046f*sinf(q*21+t)+.045f*sinf(4*t+q*15);
            return trunk(t)+dir(twist)*(mix(widths[k],widths[k+1],ease(k,k+1,t))*f);
        };
        constexpr int n=83;
        for(int i=0;i<n;i++) {
            float q=i*TAU/n,p=(i+1)*TAU/n;
            Tint color=fade(i%5?0xab7657:0x69402f,r.range(.71f,1.21f));
            for(int j=0;j<40;j++) {
                float v=j*.125f,w=(j+1)*.125f;
                m.quad(skin(q,v),skin(p,v),skin(p,w),skin(q,w),BARK,color);
            }
            m.tri(e,skin(q,5),skin(p,5),BARK,0x946641);
            m.tri(trunk(0),skin(p,0),skin(q,0),BARK,color);
        }
        for(int i=0;i<7;i++) {
            float q=i*TAU/7+r.range(-.21f,.19f);
            V3 u=dir(q),v=dir(q+.28f);
            float k=.041f+.013f*cosf(7.8f*q);
            bent(m,{{b+v*.021f,.013f},{a+v*.056f+Y*k,.023f},
                    {a+u*.096f+Y*(k-.036f),.019f},{a+u*.152f-Y*.037f,.012f},
                    {a+v*.219f-Y*.111f,.004f}},BARK,13,0x916447);
            std::vector<Knot> seam;
            for(int k=0;k<=24;k++) {
                float t=1.41f+3.58f*k/24;
                seam.push_back({skin(q+.022f*sinf(k*.384f),t),.0022f+.0016f*sinf(q+k*.31f)});
            }
            geo::tube(m,seam,BARK,6,0x805439);
        }
        float reach=r.range(.818f,1.07f);
        V3 post{0,0,-.119f}, top=post+Y*reach;
        geo::post(m,post-Y*.264f,top,.031f,.024f,WOOD,11,.0034f,0xe6c8a9);
        bent(m,{{top-Y*.153f,.014f},{top+X*.02f-Y*.119f,.01f},
                {top+X*.034f-Y*.097f,.009f}},BARK,9,0xf4b579);
        for(int j=0;j<3;j++) {
            float q=r.range(.2f,5.81f);
            V3 u=dir(q);
            bent(m,{{top+u*.0215f,.0029f},{top+u*.022f-Y*.044f,.0023f},
                    {top+u*.022f-Y*.099f,.00017f}},BARK,5,0xa7693b);
        }
        // Two overlapping bights. The flat turn binds the stake,
        // the wider turn presses the bark ridges. Whip over the waist.
        for(int lap=0;lap<3;lap++) {
            std::vector<Knot> coil;
            for(int j=0;j<=72;j++) {
                float angle=TAU*j/72;
                V3 p={.005f+.043f*sinf(2*angle)+.01f*sinf(angle),.28f+.0091f*lap+.0044f*sinf(angle),
                      -.052f+.101f*cosf(angle)};
                coil.push_back({p,.0047f});
            }
            coil.back()=coil.front();
            geo::tube(m,coil,ROPE,8,lap==1?0xfce394:0xd5af70);
        }
        s.tie={0,.288f,-.049f};
        std::vector<Knot> whip;
        for(int j=0;j<=45;j++) {
            float a=j*.556f;
            whip.push_back({{.005f+.021f*cosf(a),.289f+.017f*sinf(a),-.045f-.00089f*j},.0045f});
        }
        V3 end=whip.back().p;
        geo::tube(m,whip,ROPE,9,0xd9ad70);
        bent(m,{{end,.0043f},{{.031f,.296f,-.074f},.0046f},{{.02f,.272f,-.058f},.0046f},
                {{.038f,.276f,-.057f},.0041f},{{.064f,.235f,-.068f},.0036f},
                {{.071f,.183f,-.055f},.0021f}},ROPE,9,0xceb17a);
        int count=4+r.index(3);
        float turn=r.unit()*TAU;
        geo::ellipsoid(m,e-Y*.008f,{.069f,.041f,.064f},BARK,26,12,0x945b3e);
        for(int k=0;k<count;k++) {
            float yaw=k*TAU/count+turn+r.range(-.16f,.16f);
            V3 u=dir(yaw),v=dir(yaw+PI*.5f);
            V3 p=e+u*.083f+Y*r.range(.005f,.069f);
            V3 q=p+u*r.range(.058f,.121f)+v*r.range(-.042f,.046f)+Y*r.range(.028f,.093f);
            V3 tip=q+Y*.081f+u*.022f;
            bent(m,{{d,.029f},{e,.035f},{p,.027f},{q,.022f},{tip,.015f},
                     {tip+u*.009f+Y*.009f,.011f}},BARK,10,fade(0xb28b67,r.range(.62f,1.23f)));
            ligament(m,tip,tip+u*.0091f+Y*.0096f,.012f,.01f,WOOD,0xf3c073,11);
            s.cut=tip;
            s.eyes.push_back({mix(tip,q,.36f),yaw-.49f});
            s.eyes.push_back({q,yaw+.87f});
            if(k%3==1) s.eyes.push_back({mix(p,q,.6f),yaw});
        }
        return m;
    }

    // Five distinct veins and two shorter ears around the petiole.
    // Two angular scales shape the large folds and the toothed edge.
    static void grapeLeaf(Mesh& m,Rng& r,const Affine& f,float size) {
        float curl=r.range(-.36f,.075f), tilt=r.range(-.118f,.113f);
        auto sample=[&](float q,float v) {
            float k=v*size*(1-.043f*q*q+.139f*cosf(6.69f*q));
            float fold=.059f*(1-cosf(6.69f*q))+.021f*sinf(13*q);
            return point(f,dir(q)*k+Y*(k*(curl*v+tilt*sinf(q)+fold)));
        };
        constexpr int N=70;
        std::array<V3,5*(N+1)> grid;
        for(int j=0;j<5;j++) for(int i=0;i<=N;i++) {
            float q=4.81f*(i/float(N)-.5f),k=j?.25f*j:.007f;
            float t=j==4?r.range(.958f,1.035f)*(i%2?.876f:1):1;
            grid[(4-j)*(N+1)+i]=sample(q,k*t);
        }
        Tint c=tint({r.range(.48f,.923f),r.range(.685f,1),r.range(.22f,.615f)});
        geo::sheet(m,N+1,5,grid,.00049f,LEAF,c);
        for(int i=-2;i<=2;i++) {
            float q=i*.939f;
            bent(m,{{f.p,.00136f},{sample(q,.25f),.00104f},{sample(q,.50f),.00082f},
                     {sample(q,.75f),.00038f}},LEAF,5,0xf1e389,2);
            for(float sign:{-1.f,1.f}) {
                ligament(m,sample(q,.25f),sample(q+sign*.166f,.5f),.00054f,.00022f,LEAF,0xd1d874,4);
            }
        }
    }

    Mesh shoot(Rng& r,int index) {
        Mesh m;
        float reach=r.range(.195f,.281f), arch=r.range(.157f,.321f);
        std::vector<Knot> cane;
        for(int i=0;i<=8;i++) {
            float t=i*.125f;
            V3 p{t*.031f*sinf(index+.9f*i),t*(arch-.095f*t),reach*t};
            cane.push_back({p,.0063f-.0049f*t});
            if(i) {
                float a=(i%2?1:-1)*r.range(.59f,1.55f);
                V3 tip=p+dir(a)*r.range(.048f,.089f)+Y*r.range(.021f,.081f);
                bent(m,{{p,.0028f},{mix(p,tip,.57f)+Y*.008f,.00194f},{tip,.00139f}},LEAF,6,0xcbbb6d,2);
                Affine f=translate(tip)*rotY(a+r.range(-.47f,.48f))*
                         rotX(r.range(-.61f,.5f))*rotZ(r.range(-.44f,.48f));
                float size=r.range(.094f,.151f)*(1-.38f*t*t*t);
                grapeLeaf(m,r,f,size);
                if(!index&&i==5) leaf=tip+f.z*.054f;
                if(i==7 || (i==3 && index%2)) {
                    V3 forward=normalize(dir(-a)+Y*.91f),u=normalize(cross(forward,Y)),v=cross(u,forward);
                    V3 start=p+forward*.084f;
                    std::vector<Knot> spring{{p,.00161f},{mix(p,start,.61f)+Y*.006f,.00147f}};
                    for(int j=0;j<=32;j++) {
                        float h=j/32.f,taper=.012f-.007f*h;
                        V3 bend=(u*cosf(j*.567f)+v*sinf(j*.567f))*taper;
                        spring.push_back({start+bend+forward*(h*.051f),.00117f-.00061f*h});
                    }
                    geo::tube(m,spring,LEAF,6,0xe7cc76);
                    if(!index) tendril=start+forward*.027f;
                }
            }
        }
        geo::tube(m,cane,LEAF,8,0xd1a654);
        return m;
    }
    static Mesh grapes(Rng& r,int index) {
        Mesh m;
        V3 bend{.019f,-.023f,.037f},base{.017f,-.084f,.069f};
        bent(m,{{{},.0045f},{bend,.0038f},{base,.0028f},{base-Y*.071f,.002f},
                {base-Y*.133f,.001f}},LEAF,7,0xb49539);
        float shift=r.unit()*TAU;
        for(int j=0;j<8;j++) {
            int n=std::min(11,13-j*2+(j>3?1:0)+(j>4?2:0));
            n=std::max(n,1);
            V3 centre=base-Y*(j*.0179f);
            for(int h=0;h<n;h++) {
                V3 u=dir(shift+h*TAU/n+j*1.017f);
                float radius=r.range(.0089f,.0118f);
                V3 p=centre+u*(.00334f*n+r.range(-.0016f,.0021f))-Y*r.range(.008f,.015f);
                V3 heel=p+Y*(radius*.996f)-u*.00385f;
                V3 start=centre+Y*.005f;
                geo::tube(m,{{start,.00169f},{mix(heel,start,.411f)+Y*.002f,.00143f},{p,.0008f}},
                          LEAF,5,0xbe8a43);
                Tint c=fade(index==2||r.chance(.081f)?0x3b1931:0x17112c,r.range(.53f,1.34f));
                float hgt=radius*r.range(1.02f,1.23f);
                geo::ellipsoid(m,p,{radius,hgt,radius},PIGMENT,23,14,c);
                geo::ellipsoid(m,p-Y*hgt,{.00084f,.00032f,.00082f},BARK,7,4,0x785243);
            }
        }
        return m;
    }
    void make(Scene& s) {
        Rng g(seed+91248);
        for(int i=0;i<6;i++) {
            Stock t;
            auto m=support(t,g);
            t.mesh=s.addMesh(woody,std::move(m));
            old.push_back(t);
            lateral.push_back(s.addMesh(growing,shoot(g,i)));
            if(i<4) bunch.push_back(s.addMesh(harvest,grapes(g,i)));
        }
    }
};


// A handled planting bowl, ring foot, rolled lip and slip trailing.
// A second impression in the throw marks the line of the two handles.
Mesh flowerpot(Rng& r,int index) {
    Mesh m;
    float waist=r.range(.164f,.183f);
    float middle=index%2?.172f:.222f;
    geo::lathe(m,{},{{.016f,.087f},{.012f,.089f},{0,.094f},{0,.111f},{.007f,.116f},
      {.021f,.116f},{.025f,.109f},{.032f,.107f},{.044f,.114f},{.061f,.124f},
      {.103f,.145f},{middle-.037f,waist-.009f},{middle-.018f,waist-.002f},{middle,waist},
      {middle+.024f,waist-.001f},{.261f,.162f},{.274f,.157f},{.281f,.158f},
      {.284f,.159f},{.287f,.158f},{.29f,.157f},{.294f,.157f},{.302f,.161f},
      {.313f,.169f},{.318f,.175f},{.337f,.175f},{.341f,.173f},{.347f,.168f},
      {.349f,.162f},{.347f,.157f},{.341f,.152f},{.337f,.15f},{.318f,.149f},
      {.304f,.142f},{.288f,.14f},{.251f,.148f},{middle,waist-.017f},
      {.121f,.132f},{.07f,.102f},{.042f,.085f}},TERRACOTTA,64,0xecbd99);
    for(float side:{-1.f,1.f}) {
        V3 p{side*.154f,.279f,0},q{side*(waist-.012f),middle,0};
        bent(m,{{p-X*side*.005f,.019f},{p+X*side*.016f+Y*.006f,.015f},
             {p+X*side*.044f,.011f},{mix(p,q,.4f)+X*side*.062f,.0118f},
                    {q+X*side*.037f,.012f},{q+X*side*.008f,.0164f},{q,.019f}},TERRACOTTA,19,0xf2bd93,7);
        geo::ellipsoid(m,p,{.021f,.017f,.024f},TERRACOTTA,18,8,0xd6a674);
    }
    if(index%3!=2) {
        geo::lathe(m,{},{{.319f,.174f},{.32f,.1753f},{.332f,.1754f},{.333f,.174f},
                        {.319f,.174f}},TERRACOTTA,64,0x692915);
    }
    geo::lathe(m,{},{{.267f,.15f},{.291f,.141f},{.312f,.148f},{.316f,.134f},
                         {.319f,.113f},{.32f,.062f}},SOIL,38,0x504031);
    for(int j=0;j<127;j++) {
        float a=r.unit()*TAU,d=.135f*sqrtf(r.unit());
        V3 p=dir(a)*d+Y*(.318f-.015f*d);
        float radius=r.range(.0021f,.011f);
        geo::ellipsoid(m,p,V3{1.2f,.74f,1}*radius,SOIL,6,4,
                       fade(r.chance(.18f)?0xa5774d:0x594337,r.range(.63f,1.35f)));
    }
    // Unequal pressure on the last turn of the wheel moves the edge of
    // the rim and leaves the foot on the same plane. Warp the handles
    // with the wall so that the clay does not pull away at the join.
    auto knead=[=](V3 p) {
        float a=atan2f(p.z,p.x)+index;
        float d=sinf(3*a)*.018f+.012f*cosf(a*5+.92f*p.y);
        float t=ease(.12f,.329f,p.y);
        return p+V3{p.x*d*t,.0037f*t*sinf(4*a),p.z*d*t};
    };
    for(auto& t:m.tris) {
        V3 p=knead(t.a);
        t.e1=knead(t.a+t.e1)-p;
        t.e2=knead(t.a+t.e2)-p;
        t.a=p;
    }
    return m;
}

// A four-petalled caper. Long magenta threads emerge from the central
// disk, cupped above the anthers. A few flowers are still tightly furled.
void flower(Mesh& m,Rng& r,V3 p,V3 u,float k) {
    V3 n=normalize(u+Y*.65f),w=normalize(cross(n,Y)),v=cross(n,w);
    geo::ellipsoid(m,p,V3(.0064f*k),LEAF,8,5,0x98af3b);
    for(int j=0;j<4;j++) {
        float a=j*PI*.5f;
        V3 d=w*cosf(a)+v*sinf(a);
        blade(m,p,d*(.023f*k)+n*(k*r.range(.008f,.018f)),n,.032f*k,-.52f,r.range(-.61f,.39f),
              0xfffacd,0xefe0b5,PIGMENT,7,0,.32f,.00018f);
    }
    for(int j=0;j<27;j++) {
        float a=r.unit()*TAU;
        V3 d=w*cosf(a)+v*sinf(a);
        V3 q=p+n*(k*r.range(.024f,.047f))+d*(k*r.range(.005f,.021f));
        V3 middle=mix(p,q,.45f)-d*.002f;
        geo::tube(m,{{p,.00036f},{middle,.00023f},{q,.00019f}},PIGMENT,4,
                  r.chance(.54f)?0xe980af:0xfbceb7);
        geo::ellipsoid(m,q,V3{.00064f,.00098f,.00062f},PIGMENT,6,4,0x6a294b);
    }
    ligament(m,p,p+n*.038f,.00078f,.0009f,LEAF,0xe0da61);
}

// Long shoots clear the rim before falling under fruit and flower.
// Direction of travel in local space is +Z, out across the coping.
Mesh capers(Rng& r,int variant,V3& bloom) {
    Mesh m;
    for(int i=0;i<10;i++) {
        float angle=i==0?0:(i%2?1:-1)*(i*.133f+r.range(.015f,.186f));
        float drop=i==0?.84f:r.range(.21f,.73f);
        V3 f=dir(angle), lateral=cross(f,Y);
        float advance=r.range(.055f,.184f);
        V3 p=Y*.083f+f*.041f;
        V3 q=f*.19f+Y*r.range(.076f,.178f);
        V3 a=Z*.264f+X*(f.x*.281f)+Y*.046f;
        V3 end=a-Y*drop+Z*advance;
        bent(m,{{-Y*.027f,.0064f},{p,.0047f},{q,.0036f},{a,.0031f}},BARK,8,0xc5974d);
        auto runner=[&](float t) {
            return mix(a,end,t)+X*(t*.053f*sinf(variant+i+11*t))+Y*(t*t*.041f);
        };
        std::vector<Knot> line;
        int n=int(16*drop)+4;
        for(int j=0;j<=n;j++) {
            float t=float(j)/n;
            line.push_back({runner(t),mix(.0034f,.00079f,t)});
        }
        geo::tube(m,line,LEAF,7,0x929441);
        if(i%2==0) {
            Rng side(seed+171*i+8107*variant);
            V3 start=runner(3.f/n),dir=Z*.115f+(i%4?1:-1)*X*.073f;
            V3 end=start+dir-Y*side.range(.19f,.34f);
            std::vector<Knot> branch{{start,.0021f}};
            for(int k=1;k<=8;k++) {
                float t=k*.125f;
                V3 root=mix(start,end,t)+Z*(t*(1-t)*.23f);
                branch.push_back({root,.0021f-.0013f*t});
                V3 u=normalize(X*(k%2?1:-1)+Z*side.range(.17f,.85f)+Y*side.range(-.62f,.52f));
                V3 point=root+u*.017f;
                ligament(m,root,point,.0013f,.00079f,LEAF,0xabc836);
                blade(m,point,u*.061f,Z+Y,.053f,.34f,side.range(-.46f,.29f),
                      0x96d45b,0xc7de76,LEAF,7,0,-.23f,.00046f,true);
            }
            geo::tube(m,branch,LEAF,6,0xbab64a);
        }
        for(int j=-2;j<=n;j++) {
            V3 at=j<0?(j==-1?q:p):runner(float(j)/n);
            V3 d=(j%2?1:-1)*lateral;
            V3 u=normalize(f*r.range(.15f,1.36f)+d+Y*r.range(-.72f,.52f));
            V3 tip=at+u*.022f;
            ligament(m,at,tip,.0017f,.00121f,LEAF,0xc2b458);
            float L=r.range(.046f,.084f)*mix(1,.59f,ease(.69f,1,float(j)/n));
            V3 face=j<0?Y:f+Y;
            blade(m,tip,u*L,face,.87f*L,.37f,r.range(-.48f,.45f),
                  fade(0x81bf4d,r.range(.65f,1.24f)),0xb8df75,LEAF,7,0,-.18f,.00053f,true);
            if((i==0&&j==0)||r.chance(.046f)) {
                V3 stem=at+Y*.037f+f*.071f;
                bent(m,{{at,.0019f},{mix(at,stem,.61f)-Y*.014f,.00165f},{stem,.0014f}},
                     LEAF,6,0xbeb865);
                if(!i&&!j) bloom=stem;
                flower(m,r,stem,f,r.range(.75f,1.12f));
            } else if(r.chance(.124f)) {
                V3 bud=at+f*.046f+Y*.012f;
                ligament(m,at,bud,.00132f,.001f,LEAF,0xd4bd67);
                geo::ellipsoid(m,bud,{.0094f,.013f,.0094f},LEAF,9,5,0x98aa3a);
            }
        }
    }
    return m;
}

// Woody Greek sage, paired leaves turning their felt to the light.
// The upper stems retain whorls of dry calyces and a few violet flowers.
Mesh sage(Rng& r,int variant,V3& detail) {
    Mesh m;
    for(int i=0;i<11;i++) {
        float a=i*golden;
        float h=i==0?.529f:r.range(.242f,.44f);
        V3 u=dir(a),w=cross(u,Y);
        float spread=i==0?.043f:r.range(.138f,.233f);
        auto stem=[&](float t) {
            return u*(spread*t*(1.56f-.59f*t))+Y*(h*t)+w*(.014f*t*sinf(5*t+i));
        };
        std::vector<Knot> cane{{-Y*.036f,.0082f}};
        for(int j=0;j<=9;j++) {
            float t=j/9.f;
            V3 p=stem(t);
            cane.push_back({p,mix(.0067f,.00134f,t)});
            if(j<2) continue;
            bool bract=(i<5&&j>=7);
            for(int side:{-1,1}) {
                V3 d=dir(a+j*1.57f+.12f*i)*float(side);
                V3 base=p+d*.011f+Y*.005f;
                ligament(m,p,base,.00184f,.00115f,LEAF,0xc3945c);
                if(bract) {
                    for(int k=-1;k<=1;k++) {
                        V3 v=cross(Y,d);
                        V3 tip=base+(d+Y)*.011f+v*(k*.009f);
                        ligament(m,base,tip,.0027f,.003f,GRASS,0xac824c);
                        if(r.chance(variant%2?.63f:.41f)||(i==0&&j==8)) {
                            blade(m,tip,(d+Y)*.011f+v*(k*.004f),Y,.012f,-.41f,.49f,0x9967d4,
                                  0xd6a8dd,PIGMENT,7,0,-.47f,.00023f);
                            for(float side:{-1.f,1.f}) {
                                blade(m,tip,d*.013f-Y*.003f+v*(side*.0036f),Y,.009f,.23f,
                                      .28f*side,0xe6b2f3,0xb983de,PIGMENT,7,0,.29f,.00017f);
                                V3 pollen=tip+d*.012f+Y*.003f+v*(side*.0015f);
                                ligament(m,tip,pollen,.00043f,.00028f,PIGMENT,0xffeccc,4);
                                geo::ellipsoid(m,pollen,{.00066f,.00091f,.00054f},PIGMENT,6,4,0xfeb331);
                            }
                            if(!i&&j==8) detail=tip;
                        }
                    }
                } else {
                    float l=r.range(.045f,.112f)*(1-.39f*t*t);
                    V3 axis=(d+Y*(.41f+.91f*t))*l;
                    float width=r.range(.021f,.037f);
                    blade(m,base,axis,Y,width,.37f,r.range(-.75f,.82f),
                          fade(0x99c381,r.range(.79f,1.23f)),0xa29eff,LEAF,8,0,.21f,.00052f,true);
                    if(j<5&&r.chance(.62f)) for(float hand:{-1.f,1.f}) {
                        blade(m,base,axis*.28f+cross(d,Y)*(width*hand*.61f),Y,width*.57f,
                              .52f,hand*1.82f,0xaab986,0xb8a2fc);
                    }
                }
            }
        }
        geo::tube(m,cane,BARK,7,0xcfaa6f);
    }
    return m;
}

// Stiff-leaved mastic. Compound leaves alternate on the red annual
// wood. New drupes turn first red then a dark blue-black.
Mesh lentisk(Rng& r,int variant,V3& detail) {
    Mesh m;
    int count=6+r.index(3);
    for(int j=0;j<count;j++) {
        float yaw=j*golden;
        V3 u=dir(yaw),v=cross(Y,u);
        V3 foot=u*.023f;
        V3 fork=u*r.range(.095f,.21f)+Y*r.range(.13f,.347f);
        V3 leader=fork+u*r.range(.064f,.274f)+Y*r.range(.125f,.369f)+v*r.range(-.084f,.173f);
        V3 p=mix(fork,leader,.48f)+u*.018f;
        bent(m,{{-Y*.15f,.027f},{foot+Y*.056f,.021f},{fork,.012f},{p,.008f},
                {leader,.004f}},BARK,10,fade(0xb3875a,r.range(.73f,1.17f)),4);
        bent(m,{{-Y*.087f,.019f},{foot*2+Y*.008f,.014f},{foot+Y*.065f,.016f},
                {mix(foot+Y*.056f,fork,.38f),.007f}},BARK,8,0xc09979,3);
        for(int i=0;i<5;i++) {
            V3 origin=i==0?leader:i<3?p:fork;
            float turn=i==0?yaw:yaw+(i%2?1:-1)*r.range(.64f,1.59f);
            V3 d=dir(turn),w=cross(Y,d);
            float rise=i==0?.21f:r.range(.088f,.263f);
            V3 shoot=d*r.range(.132f,.221f)+Y*rise;
            V3 q=origin+shoot;
            geo::tube(m,{{origin,.0051f},{origin+shoot*.51f,.0041f},{q,.00171f}},BARK,6,
                      r.chance(.24f)?0xff6545:0xa77443);
            for(int n=1;n<=5;n++) {
                V3 at=origin+shoot*(n*.2f);
                V3 axis=normalize((n%2?1.f:-1.f)*w+d*r.range(.1f,.56f)+Y*r.range(.37f,1.18f));
                axis*=r.range(.092f,.154f);
                V3 mid=at+axis*.43f;
                geo::tube(m,{{at,.0022f},{mid,.00148f},{at+axis,.00081f}},LEAF,5,0xe8843c);
                Tint c=fade(n==5?0xaac445:0x71954b,r.range(.56f,1.21f));
                for(int k=0;k<3;k++) for(float hand:{-1.f,1.f}) {
                    V3 from=at+axis*(.31f+.31f*k);
                    V3 a=normalize(d*hand+axis*7+Y*r.range(-.91f,.31f));
                    float l=r.range(.039f,.072f);
                    blade(m,from,a*l,Y,l*r.range(.29f,.48f),.26f,r.range(-.63f,.72f),
                          c,fade(c,1.21f),LEAF,4,0,.19f);
                }
                if((n==4&&!i&&!j)||(variant%3&&r.chance(.101f))) {
                    V3 a=at+d*.054f+Y*.019f;
                    ligament(m,at,a,.00168f,.0014f,LEAF,0xae6938);
                    for(int b=0;b<8;b++) {
                        V3 root=mix(at,a,r.range(.34f,1));
                        V3 tip=root+dir(b*golden)*.013f+Y*r.range(.004f,.027f);
                        ligament(m,root,tip,.00088f,.00061f,LEAF,0xcd6731,4);
                        geo::ellipsoid(m,tip,V3(r.range(.0038f,.0057f)),PIGMENT,11,7,
                                       r.chance(.63f)?0x871711:0x141222);
                        if(!i&&!j&&n==4) detail=tip;
                    }
                }
            }
        }
    }
    return m;
}


// Annual oats above curled leaves. A flowering culm has two swollen
// nodes. Pale paired glumes open away from bent, mostly spent awns.
Mesh oats(Rng& r,int variant,V3& detail) {
    Mesh m;
    int n=variant%3==0?3:5;
    for(int i=0;i<n;i++) {
        float yaw=golden*i;
        V3 u=dir(yaw),v=cross(Y,u);
        V3 root=u*r.range(.002f,.017f);
        float h=i?r.range(.217f,.558f):.517f;
        float tilt=i?r.range(.092f,.262f):.174f;
        V3 base=root+u*(tilt*.201f)+Y*(h*.356f);
        V3 node=root+u*(tilt*.564f)+Y*(h*.702f);
        V3 head=root+u*tilt+Y*h;
        V3 end=head+u*.087f+Y*r.range(.053f,.127f);
        Tint husk=fade(0xffdc85,r.range(.74f,1));
        bent(m,{{-Y*.069f,.0026f},{root,.0023f},{base,.00215f},
                {node,.00182f},{head,.0013f}},GRASS,6,husk,3);
        ligament(m,head,end,.0013f,.00037f,GRASS,husk);
        for(V3 p:{base,node}) {
            geo::ellipsoid(m,p,{.00225f,.0035f,.00225f},GRASS,6,4,0xc3934d);
            blade(m,p,(p.y>h*.6f?u:-u)*.088f+Y*r.range(-.022f,.091f),Y,.0087f,.83f,
                  r.range(-1.81f,1.72f),0xedc880,0xffebb1,GRASS,7,.77f,.51f,.00027f);
        }
        for(int j=0;j<4;j++) {
            float t=r.range(-.12f,.51f);
            V3 p=mix(head,end,.154f+.244f*j);
            V3 q=p+u*r.range(.019f,.052f)+v*((j%2?1:-1)*r.range(.012f,.04f))+Y*(t*.052f);
            V3 tip=q-Y*r.range(.016f,.028f)+u*.005f;
            geo::tube(m,{{p,.00083f},{q,.00056f},{tip,.00054f}},GRASS,5,0xfbd394);
            for(float side:{-1.f,1.f}) {
                V3 d=v*(side*.0061f)+u*.007f-Y*.022f;
                V3 awn=blade(m,tip,d,v,.0088f,.20f,side*.43f,0xffbd5d,0xe88b38,
                             PIGMENT,7,0,.41f,.00031f);
                if(r.chance(.66f)) geo::tube(m,{{awn,.00051f},{awn+d*.56f,.00035f},
                               {awn+d*.75f+u*.014f,.00006f}},GRASS,4,husk);
            }
            if(!i&&j==2) detail=tip;
        }
    }
    for(int j=0;j<61;j++) {
        float f=r.unit();
        float t=r.unit()*TAU;
        V3 u=dir(t);
        V3 origin=u*r.range(.003f,.043f)-Y*.074f;
        V3 axis=u*(.056f+.177f*f)+Y*(.069f+r.range(.161f,.493f)*(1-f));
        float curl=r.range(.33f,1.28f)+f*.27f;
        Tint base=fade(r.chance(.24f)?0x9b8040:0xffda87,r.range(.676f,1.08f));
        if(j%4==0) {
            blade(m,origin,axis,Y,r.range(.004f,.016f),curl,r.range(-2,2),
                  0xe69a42,0xc37224,PIGMENT,7,.82f,.51f,.0003f);
        } else blade(m,origin,axis,Y,r.range(.004f,.013f),curl,r.range(-2,2),
                     base,fade(base,1.13f),GRASS,7,.82f,.51f,.0003f);
    }
    return m;
}

// Rock everlasting. A low silver mat with short straw-coloured heads.
// Each capitulum is surrounded by overlapping papery bracts.
Mesh gold(Rng& r,int variant,V3& detail) {
    Mesh m;
    for(int i=0;i<11;i++) {
        V3 u=dir(golden*i),w=cross(Y,u);
        V3 base=u*.041f+Y*.043f;
        V3 node=u*r.range(.092f,.16f)+Y*r.range(.071f,.125f);
        V3 tip=node+Y*r.range(.043f,.233f)+u*r.range(.035f,.12f);
        geo::tube(m,{{-Y*.057f,.0051f},{base,.0042f},{node,.0031f},
                    {tip,.00146f}},BARK,6,0xd0a156);
        for(int j=0;j<18;j++) {
            float t=j/18.f;
            V3 p=t<.51f?mix(base,node,t/.51f):mix(node,tip,(t-.51f)/.49f);
            V3 a=u*r.range(-.022f,.043f)+w*((j%2?1:-1)*r.range(.013f,.064f))+Y*r.range(.029f,.087f);
            Tint c=fade(j<3?0xb2823b:0xbbb2ef,r.range(.84f,1.09f));
            blade(m,p,a,Y,.0091f,.26f,r.range(-.91f,.66f),c,0xa1a2ff,LEAF,5,.23f,.61f);
        }
        if(i&&r.chance(variant%2?.39f:.71f)) continue;
        for(int k=0;k<8;k++) {
            V3 d=dir(k*golden),q=tip+d*r.range(.008f,.044f)+Y*r.range(.01f,.046f);
            ligament(m,tip,q,.0012f,.00081f,GRASS,0xe0c171,5);
            geo::ellipsoid(m,q,{.0063f,.0061f,.0063f},PIGMENT,7,4,0xc36a0a);
            for(int j=0;j<7;j++) {
                V3 f=dir(j*TAU/7);
                blade(m,q-Y*.005f,f*.0078f+Y*.011f,Y,.0067f,-.55f,.17f,
                      0xffbd21,0xcf9b34,PIGMENT,4,0,.4f,.00026f);
            }
            if(!i&&k==3) detail=q;
        }
    }
    return m;
}

// Irrigated leeks. Leaf sheaths nest in a fan. Some plants have
// been left for seed, still carrying umbel stalks and torn spathes.
Mesh allium(Rng& r,int variant,V3& detail) {
    Mesh m;
    V3 centre=Y*.083f;
    geo::lathe(m,{},{{-.094f,.012f},{-.035f,.022f},{.03f,.018f},{.076f,.015f},
                   {.105f,.009f}},GRASS,15,0xcff5b3);
    for(int i=0;i<13;i++) {
        float t=i/13.f,a=PI*i+r.range(-.35f,.27f);
        V3 u=dir(a);
        V3 p=centre*t+u*(.016f-.0082f*t);
        V3 d=u*r.range(.114f,.239f)+Y*mix(.055f,.417f,t);
        Tint c=i<2?0xe1ba5a:fade(0x6abca8,r.range(.566f,1.143f));
        blade(m,p,d,Y,r.range(.029f,.052f),1.25f,r.range(-1.18f,1.22f),
              c,0x9dced9,LEAF,12,.48f,.44f,.00086f,true);
    }
    if(variant%3==0) {
        V3 tip{.054f,.713f,.068f};
        bent(m,{{centre,.011f},{{.015f,.371f,.033f},.0076f},{tip,.0044f}},LEAF,9,0xbde386);
        blade(m,tip,{.021f,-.066f,.022f},X,.021f,.35f,1.84f,0xf7d693,0xebcd91,GRASS);
        for(int j=0;j<185;j++) {
            float h=j/121.f-.551f;
            V3 d=dir(golden*j)*sqrtf(1-h*h)+Y*h;
            V3 q=tip+d*r.range(.034f,.041f);
            ligament(m,tip,q,.00094f,.00056f,GRASS,0xebd796,4);
            for(int k=0;k<3;k++)
                geo::ellipsoid(m,q+dir(k*TAU/3)*.00184f,{.0021f,.00271f,.0021f},PIGMENT,5,3,
                               r.chance(.62f)?0xc0a379:0x755438);
        }
        detail=tip;
    }
    return m;
}

// A hoed watering basin with a shallow retaining lip. Clods, shale and
// snapped stalks collect on the lee side. Fit the whole lip to local grade.
Mesh tillage(Rng& r,int variant) {
    Mesh m;
    constexpr int N=54;
    V3 p[N+1][N+1],n[N+1][N+1];
    float edge[N+1][N+1];
    for(int j=0;j<=N;j++) for(int i=0;i<=N;i++) {
        auto off=[&](int k) {return .018f*(k-N/2)+(k==0||k==N?0:r.range(-.004f,.004f));};
        float x=-off(i),z=off(j);
        float a=atan2f(x,z);
        float wave=.074f*cosf(3*a+variant)+.046f*sinf(5*a+3*variant);
        float d=hypotf(x,z)*(1+wave)+.012f*sinf(x*30-z*18+variant);
        float ridge=.036f+.009f*cosf(4*a+variant)+.005f*sinf(7*a-variant);
        float h=.019f+.0031f*cosf(53*x+6*z)*sinf(z*63+variant);
        h+=ridge*expf(-sq((d-.287f)/.07f))+r.range(-.0037f,.0037f);
        h-=.053f*ease(.285f,.408f,d);
        p[j][i]={x,h,z};
        edge[j][i]=ease(.127f,.354f,d);
    }
    for(int j=0;j<=N;j++) for(int i=0;i<=N;i++) {
        V3 across=p[j][std::min(i+1,N)]-p[j][std::max(0,i-1)];
        V3 down=p[std::min(j+1,N)][i]-p[std::max(0,j-1)][i];
        n[j][i]=normalize(cross(across,down));
    }
    for(int j=0;j<N;j++) for(int i=0;i<N;i++) {
        V3 c=mix(untint(0x885838),untint(0xd3b38f),edge[j][i]);
        Tint color=tint(c*r.range(.953f,1.051f));
        m.smooth(p[j][i],p[j][i+1],p[j+1][i+1],n[j][i],n[j][i+1],n[j+1][i+1],SOIL,color);
        m.smooth(p[j][i],p[j+1][i+1],p[j+1][i],n[j][i],n[j+1][i+1],n[j+1][i],SOIL,color);
    }
    auto close=[&](V3 a,V3 b) {
        V3 base{0,-.088f,0};
        m.tri(base,b,a,SOIL,0x715337);
    };
    for(int j=0;j<N;j++) {
        close(p[0][j],p[0][j+1]); close(p[N][j+1],p[N][j]);
        close(p[j][N],p[j+1][N]); close(p[j+1][0],p[j][0]);
    }
    for(int k=0;k<231;k++) {
        V3 off=dir(r.unit()*TAU)*(k%3?r.range(9,19):r.range(2,18));
        int i=N/2+int(off.x),j=N/2+int(off.z);
        V3 a=p[j][i];
        float d=.003f+.014f*sq(r.unit());
        if(k%6==0) {
            V3 q=p[j+int(r.index(6))-3][i+4];
            geo::tube(m,{{a,.0015f},{mix(a,q,.43f)+Y*r.range(.004f,.016f),.00128f},
                         {q,.00077f}},GRASS,5,0xe2bf70);
        } else {
            // Split angular clods. A shard sits in the earth up to its waist.
            V3 top=a+Y*(d*r.range(.36f,.91f)), base=a-Y*d;
            int sides=5+r.index(4);
            float turn=r.unit()*TAU;
            V3 ring[9];
            for(int h=0;h<sides;h++) {
                V3 u=dir(turn+h*TAU/sides);
                ring[h]=a+V3{1.41f*u.x,r.range(-.36f,.46f),u.z}*(d*r.range(.64f,1.19f));
            }
            ring[sides]=ring[0];
            Mat mat=k%7?SOIL:CRAG;
            Tint tint=fade(k%7?0xb39469:0xc99a70,r.range(.57f,1.14f));
            for(int h=0;h<sides;h++) {
                m.tri(top,ring[h],ring[h+1],mat,tint);
                m.tri(base,ring[h+1],ring[h],mat,tint);
            }
        }
    }
    return m;
}


// A narrow vertical probe against the terrain builder's placed rock.
// The bare survey omits these chips, beds and boulders. Use the actual
// highest triangle at a root, including tilted and overhanging surfaces.
struct Site {
    const World& w;
    struct Rock {Instance object; V3 lo,hi;};
    struct Keep {float x,z,r;};
    struct Cell {std::vector<int> stones; std::vector<Keep> keep;};
    std::vector<Rock> rocks;
    std::unordered_map<int,Cell> patch;
    static int bin(float v) {return int(floorf(v*.125f));}
    static int key(int x,int z) {return x+32768*z;}
    void avoid(V3 p,float radius) {
        float span=radius+2.8f;
        for(int x=bin(p.x-span);x<=bin(p.x+span);x++)
            for(int z=bin(p.z-span);z<=bin(p.z+span);z++)
                patch[key(x,z)].keep.push_back({p.x,p.z,radius});
    }
    explicit Site(const World& world):w(world) {
        const auto& s=w.s;
        for(uint32_t i=0;i<s.placementCount();i++) {
            auto label=s.label(i);
            bool shop=label=="potters.stair";
            if(!shop) {
                if(!label.starts_with("terrain.") || label.starts_with("terrain.sea") ||
                   label.starts_with("terrain.ridges") || label.starts_with("terrain.terraces.")) continue;
                if(!(label.ends_with(".beds")||label.ends_with(".talus")||label.ends_with(".lenses")||
                    label.ends_with(".shale")||label.ends_with(".gravel")||label=="terrain.polis")) continue;
            }
            Instance o=s.placementInstance(i);
            Affine f=inverse(o.inv);
            const auto& n=s.blas[o.root];
            V3 c=point(f,(n.hi+n.lo)*.5f),h=(n.hi-n.lo)*.5f;
            V3 d=absv(f.x)*h.x+absv(f.y)*h.y+absv(f.z)*h.z+V3(.001f);
            if(c.y+d.y<.1f || (label=="terrain.polis" && length2(f.p)<.001f)) continue;
            int index=int(rocks.size());
            rocks.push_back({o,c-d,c+d});
            for(int x=bin(c.x-d.x);x<=bin(c.x+d.x);x++)
                for(int z=bin(c.z-d.z);z<=bin(c.z+d.z);z++)
                    patch[key(x,z)].stones.push_back(index);
        }
        for(const auto& a:w.anchors) {
            if(a.tag=="tree-root") avoid(a.p,.69f);
            else if(a.tag=="person" || a.tag=="donkey" || a.tag=="porter") avoid(a.p,.98f);
        }
        for(const auto& path:w.paths) if(path.width>0 && !path.points.empty()) {
            float clear=path.width*.5f+.16f;
            if(path.tag=="farm-road") clear=1.68f;
            else if(path.tag=="vine-row") clear=2.18f;
            else if(path.tag=="olive-row") clear=4.2f;
            V3 last=path.points.front();
            avoid(last,clear);
            for(auto p:path.points) {
                int n=int(ceilf(length(p-last)/1.09f));
                for(int k=1;k<=n;k++) avoid(mix(last,p,float(k)/n),clear);
                last=p;
            }
        }
    }
    static bool enters(V3 p,V3 d,V3 lo,V3 hi,float bottom,float top) {
        V3 a=(lo-p)*d,b=(hi-p)*d;
        return fmaxf(bottom,maxcomp(minv(a,b)))<=fminf(top,mincomp(maxv(a,b)));
    }
    float hit(const Rock& r,float x,float z,float bed) const {
        if(x<r.lo.x||x>r.hi.x||z<r.lo.z||z>r.hi.z||bed>r.hi.y) return bed;
        const auto& f=r.object.inv;
        V3 p=point(f,{x,bed,z});
        V3 d=f.y, inv;
        for(int i=0;i<3;i++) inv[i]=d[i]==0?1.e24f:1.f/d[i];
        uint32_t stack[BLAS_DEPTH+2]={r.object.root};
        int count=1;
        float result=0;
        while(count) {
            auto& n=w.s.blas[stack[--count]];
            if(!enters(p,inv,n.lo,n.hi,result,r.hi.y-bed)) continue;
            if(!n.count) {
                stack[count++]=n.first;
                stack[count++]=n.first+1;
                continue;
            }
            for(uint32_t k=n.first;k<n.first+n.count;k++) {
                const auto& t=w.s.tris[k];
                V3 q=cross(d,t.e2);
                float det=dot(q,t.e1);
                if(fabsf(det)<1.e-15f) continue;
                V3 v=p-t.a;
                float a=dot(q,v)/det;
                if(a<0||a>1) continue;
                q=cross(v,t.e1);
                float b=dot(q,d)/det;
                if(b>=0&&a+b<=1) result=fmaxf(result,dot(q,t.e2)/det);
            }
        }
        return bed+result;
    }
    const Cell* cell(float x,float z) const {
        auto it=patch.find(key(bin(x),bin(z)));
        return it==patch.end()?nullptr:&it->second;
    }
    float skin(float x,float z,float y) const {
        if(auto c=cell(x,z)) for(int i:c->stones) y=hit(rocks[i],x,z,y);
        return y;
    }
    bool clear(float x,float z,float radius) const {
        if(auto c=cell(x,z)) for(auto p:c->keep)
            if(sq(x-p.x)+sq(z-p.z)<sq(radius+p.r)) return false;
        if(x< -199 && x> -865) {
            float d=z-farmRoadZ(x);
            if(fabsf(d)<1.68f+radius) return false;
            if(x< -217+radius&&x> -229-radius&&d> -4.6f-radius&&d<1.6f+radius) return false;
        }
        if(fabsf(x)>224||z< -172||z>159) return true;
        auto box=[&](float l,float a,float r,float b) {
            return x+radius>l&&x-radius<r&&z+radius>a&&z-radius<b;
        };
        if(box(-151,136,151,152)||box(-16,82,-4,141)||
           box(22,-126,140,-48)||box(-60,14,34,82)||box(38,-48,58,26)||
           box(34,26,54,44)||box(86,4,118,124)||box(100,0,104,136)||
           box(-216,46.15f,212,49.85f)) return false;
        for(const auto& p:housing::plan) if(box(p.left,p.north,p.right,p.south)) return false;
        V3 a{-194,0,142};
        for(V3 b:std::array<V3,5>{{{-211,0,-82},{-128,0,-157},{135,0,-163},
                                   {209,0,-95},{190,0,142}}}) {
            V3 g=V3{x,0,z}-a,v=b-a;
            if(length2(g-v*saturate(dot(g,v)/dot(v,v)))<sq(2.04f+radius)) return false;
            a=b;
        }
        // Work up to the flanking slope outside the last wall of each
        // shed. Keep a track through both yards to the quay and back.
        if(box(-145,99,-84,136)) {
            float s=.96592583f*(x+130)-.25881905f*(z-150);
            if(z+radius>135.4f||z-radius<99.6f) return false;
            if(s>38.29f+radius) {
                float centre=(-82.f-130.f+(39+.25882f*(z-150))/.965926f)*.5f;
                return x+radius< -83.5f&&fabsf(x-centre)>1.87f+radius;
            }
            return s< -1.23f-radius && x-radius> -145.96f;
        }
        // The two unworked corners outside the theatre's stone walk,
        // two banks beyond the entrances and the broken back of the cut.
        if(box(-173,-91,-81,-18)) {
            if(z+radius< -63)
                return hypotf(x+127,z+45)>46+radius && hypotf(x+155,z+87)>3+radius;
            return z-radius> -21.94f || (z-radius> -34.36f&&fabsf(x+127)>26+radius);
        }
        return !w.occupied(x-radius,z-radius,x+radius,z+radius);
    }
};

Motion wind(Rng& r,const Affine& f,float angle) {
    Motion m;
    V3 lee=normalize(V3{-.47f,0,-.88f});
    m.phase=dot(f.p,lee)*-.937f+r.range(-1.31f,1.27f);
    m.hz=r.chance(.81f)?r.range(.316f,.428f):r.range(.621f,.815f);
    m.angle=r.range(.65f,1.23f)*angle;
    m.axis=normalize(vector(inverse(f),cross(Y,lee)));
    return m;
}

enum Kind {Mastic,Grass,Strawflower,Sage,Caper,Leek,Pot,nKinds};
struct Sample {
    MeshId mesh; V3 detail;
};
struct Planting {
    World& w;
    Site site;
    Vines vines;
    std::vector<MeshId> soil;
    std::array<std::vector<Sample>,nKinds> forms;
    static constexpr const char* names[]={"mastic","oats","everlasting","sage","caper","leek","pot"};
    static constexpr float swing[]={.024f,.094f,.071f,.032f,.024f,.045f,0};
    int counts[nKinds]={},onStone=0,vineCount=0,shoots=0,fruitCount=0,rows=0;
    int placements=0;
    explicit Planting(World& world):w(world),site(world) {}
    void make() {
        auto base=w.s.tris.size();
        auto bank=[&](Kind kind,int n,auto grow) {
            auto start=w.s.tris.size();
            for(int i=0;i<n;i++) {
                Rng r(seed+kind*11917+i*743);
                V3 mark{};
                Mesh m=grow(r,i,mark);
                auto id=w.s.addMesh(std::string("understory.")+names[kind],std::move(m));
                forms[kind].push_back({id,mark});
            }
            if(report) std::fprintf(stderr,"plant forms %s %d %zu triangles\n",names[kind],n,w.s.tris.size()-start);
        };
        bank(Mastic,7,lentisk);
        bank(Grass,13,oats);
        bank(Strawflower,6,gold);
        bank(Sage,4,sage);
        bank(Caper,3,capers);
        bank(Leek,6,allium);
        bank(Pot,4,[](Rng& r,int i,V3& mark) {mark={.186f,.244f,0};return flowerpot(r,i);});
        vines.make(w.s);
        Rng r(seed+457033);
        for(int i=0;i<7;i++) soil.push_back(w.s.addMesh("understory.soil",tillage(r,i)));
        if(report) std::fprintf(stderr,"understory unique %zu\n",w.s.tris.size()-base);
    }
    void mound(Rng& r,Affine f,float size=1) {
        f=f*rotY(r.unit()*TAU)*scale({size*r.range(.84f,1.27f),r.range(.73f,1.09f),size});
        auto grade=[&](V3 axis) {
            auto p=f.p+axis*.31f,q=f.p-axis*.31f;
            return (ground(p.x,p.z)-ground(q.x,q.z))/.62f;
        };
        f.x.y=grade(f.x);
        f.z.y=grade(f.z);
        w.s.place(soil[r.index(soil.size())],f);
        ++placements;
    }
    void view(const std::string& key,V3 eye,V3 aim,float angle,int light=1) {
        w.view("understory-"+key,eye,aim,angle,light);
    }
    void inspect(Kind k,const Affine& f,V3 mark) {
        float height[]={.923f,.61f,.344f,.557f,.63f,.739f,.371f};
        float h=height[k];
        V3 goal{0,h*.46f,0};
        if(k==Caper) goal={0,-.226f,.157f};
        auto cam=[&](std::string part,V3 eye,V3 target,float angle) {
            view(std::string(names[k])+"-"+part,point(f,eye),point(f,target),angle);
        };
        float gap=k==Caper?1.92f:h*1.92f;
        cam("face",goal+Z*gap+Y*(gap*.16f),goal,43);
        cam("oblique",goal+(X*.99f+Y*.61f+Z*.86f)*gap,goal,38);
        float span=k==Pot?.378f:k==Caper?.28f:k==Strawflower?.26f:h*.56f;
        cam("join",V3{.33f,k==Caper?.62f:.23f,1}*span,{0,.014f,0},39);
        float focus[]={.141f,.123f,.065f,.095f,.143f,.168f,.236f};
        cam("detail",mark+V3{.46f,.35f,1}*focus[k],mark,k==Pot?36:47);
    }
    V3 grow(Kind k,Rng& r,const Affine& f,Tint color=WHITE,bool study=false) {
        int index=study?0:r.index(forms[k].size());
        Sample sc=forms[k][index];
        Motion m;
        if(k!=Pot) m=wind(r,f,swing[k]);
        w.s.place(sc.mesh,f,INHERIT,color,m);
        counts[k]++;placements++;
        if(study) inspect(k,f,sc.detail);
        return point(f,sc.detail);
    }
    void yards() {
        int jars=0,existing=0;
        for(auto& a:w.anchors) if(a.tag=="planter" || a.tag=="pot") {
            bool supply=a.tag=="planter";
            bool workshop=a.p.x>86&&a.p.x<118&&a.p.z>4&&a.p.z<124;
            bool first=workshop&&a.p.z<18&&a.p.x>104;
            float angle=workshop?(a.p.x>102?-1:1)*PI*.5f:a.yaw;
            Rng r(seed+41034+uint64_t(jars+existing)*923);
            float k=first?1.f:r.range(.83f,1.071f);
            Affine f=translate(a.p)*rotY(angle)*scale({k,k*r.range(.85f,1.34f),k});
            if(supply) {
                ++jars;
                grow(Pot,r,f,fade(0xffe0be,r.range(.781f,1.19f)),first);
                f=f*translate(Y*.32f);
            } else ++existing;
            float size=first?1.21f:workshop?r.range(.92f,1.21f):r.range(.65f,.93f);
            if(workshop&&!supply) f=translate(a.p)*rotY(angle)*scale(size);
            else f=f*scale(size);
            Kind herb=supply?Sage:Caper;
            if(!workshop && r.chance(.27f)) herb=Strawflower;
            else if(workshop&&!first&&r.chance(.27f)) herb=supply?Caper:Sage;
            if(!supply && !first && a.p.z>18) herb=Sage;
            if(herb==Caper) f=f*scale(first?V3{1.19f,1.18f,1.11f}:V3{1,1,1.06f});
            grow(herb,r,f,WHITE,first);
            if(first&&!supply) {
                grow(Strawflower,r,translate(a.p+Z*.032f)*rotY(.89f)*scale(1.14f));
            }
            if(!workshop&&jars==2)
                view("court",a.p+V3{1,1.57f,-1.56f},a.p+Y*.43f,43);
            if(report&&(workshop||jars<4))
                std::fprintf(stderr,"planting %s %.4f %.4f %.4f soil %.4f %s\n",a.tag.c_str(),a.p.x,a.p.y,a.p.z,
                             f.p.y,names[herb]);
        }
    }


    void seams() {
        // Short plants cling to the outside seam of the stone steps.
        // The taller, greener shoots are below the watered western pots.
        // Root within 16 mm of the ends of the flags, down in the joint,
        // clear of the stock on display, entries, line and the two landings.
        bool stair=false;
        for(const auto& p:w.paths) if(p.tag=="steps"&&p.width==4&&!p.points.empty()&&
                                    p.points.front().x==102) stair=true;
        if(!stair) return;
        Rng r(seed+52117);
        struct Crack {float x,z,h;};
        for(auto [x,z,h]:std::array<Crack,18>{{
            {104,12.4f,.31f},{104,12.855f,.42f},{104,13.48f,.64f},{104,13.71f,.32f},
            {104,14.19f,.39f},{104,15.05f,.48f},{104,15.66f,.39f},
            {104,17.47f,.48f},{104,18.12f,.36f},
            {100,12.41f,.35f},{100,12.71f,.28f},{100,13.517f,.48f},{100,14.48f,.76f},
            {100,14.72f,.56f},{100,15.296f,.79f},{100,15.57f,.47f},
            {100,17.661f,.64f},{100,18.38f,.44f}}}) {
            for(int k=0;k<11;k++) {
                float s=h*(k==0?1:r.range(.33f,.78f));
                float X=x+(x==100?1:-1)*r.range(.001f,.016f),Z=z+r.range(-.15f,.158f);
                V3 p{X,site.skin(X,Z,ground(X,Z))-.011f,Z};
                Kind kind=k==0&&h>.37f?Sage:k%2?Strawflower:Grass;
                auto f=translate(p)*scale({.689f*s,s,s})*rotY(r.unit()*TAU);
                grow(kind,r,f);
            }
        }
        view("crack",{103.24f,21.02f,12.84f},{104,20.576f,13.58f},37);
        view("sill",{100.96f,20.98f,13.53f},{100,20.31f,14.79f},41);
        view("verdurous",{102.13f,21.64f,12.49f},{100.15f,20.46f,15.27f},39);
        view("socket",{102.91f,21.04f,14.57f},{104.08f,20.52f,15.56f},46);
    }
    void vine(Rng& g,const Affine& f,bool study) {
        auto& tree=vines.old[study?0:g.index(vines.old.size())];
        w.s.place(tree.mesh,f);
        ++vineCount;++placements;
        int k=0;
        int reach=2+g.index(3);
        float q=g.range(.81f,1.17f);
        for(auto socket:tree.eyes) {
            int index=k++;
            bool sample=study&&index==1;
            if(g.chance(.088f)&&!sample) continue;
            auto toe=f*translate(socket.p);
            auto branch=toe*rotY(socket.yaw)*rotX(g.range(-.58f,.344f))*
                scale(g.range(.66f,.98f));
            if(sample) branch=toe*rotY(.11f)*rotX(-.32f);
            w.s.place(vines.lateral[sample?0:g.index(vines.lateral.size())],branch,INHERIT,
                      tint(V3{.96f,.98f,.95f}*q),wind(g,branch,.055f));
            ++shoots;++placements;
            if((index%3==0&&reach>0&&(!study||index>0))||sample) {
                --reach;
                Affine hanging=toe*rotY(socket.yaw)*scale(g.range(.87f,1.14f));
                if(sample) hanging=toe*rotY(.044f);
                w.s.place(vines.bunch[sample?0:g.index(vines.bunch.size())],hanging,
                          INHERIT,WHITE,wind(g,hanging,.032f));
                ++fruitCount;++placements;
                if(sample) {
                    V3 p=point(hanging,{.017f,-.134f,.066f});
                    view("grapes-face",p+f.z*.38f,p,41);
                    view("grapes-oblique",p+f.x*.21f+f.z*.251f-f.y*.061f,p,47);
                    view("grapes-join",hanging.p+f.z*.158f-f.y*.051f,hanging.p-f.y*.036f,43);
                    view("grapes-detail",p+f.z*.152f-f.y*.035f,p,38);
                    V3 u=point(branch,vines.leaf),a=point(branch,vines.tendril);
                    view("shoots-face",branch.p+f.z*.589f+f.y*.47f,branch.p+f.z*.14f+f.y*.11f,46);
                    view("shoots-oblique",branch.p+f.x*.463f+f.y*.481f+f.z*.189f,
                         branch.p+f.z*.12f+f.y*.14f,41);
                    view("shoots-join",u+f.y*.291f+f.z*.091f,u,42);
                    view("shoots-detail",a+f.y*.163f+f.z*.061f,a,45);
                }
            }
        }
        if(study) {
            auto show=[&](const char* n,V3 a,V3 b,float t) {
                view(std::string("vine-")+n,point(f,a),point(f,b),t);
            };
            show("face",{-.118f,.57f,1.61f},{0,.459f,0},46);
            show("oblique",{1.12f,1.41f,.93f},{0,.54f,0},45);
            show("join",{.21f,.24f,.43f},{0,.065f,0},34);
            show("detail",tree.tie+V3{.239f,.023f,.027f},tree.tie,33);
            view("soil-face",f.p+V3{.137f,.769f,.591f},f.p,52);
            view("soil-oblique",f.p+V3{.539f,.337f,.716f},f.p,38);
            view("soil-join",f.p+V3{.24f,.148f,.64f},f.p+V3{.11f,.03f,.21f},37);
            view("soil-detail",f.p+V3{.199f,.178f,.392f},f.p+V3{.171f,.046f,.258f},34);
            view("rows",f.p+V3{11,8,6},f.p,39);
            view("path",f.p+V3{-9,1.58f,.491f},f.p+V3{0,.491f,1.381f},46);
            if(report) std::fprintf(stderr,"vine sample %.3f %.3f %.3f\n",f.p.x,f.p.y,f.p.z);
        }
    }
    void fields() {
        int bedCount=0;
        for(auto& row:w.paths) if(row.tag=="vine-row"&&row.points.size()>1) {
            Rng g(seed+17303+1381*rows);
            Rng hoe(seed+98781+rows*621);
            auto& path=row.points;
            float x0=path[0].x,x1=path.back().x;
            float gap=g.range(1.658f,1.84f);
            int count=int((x1-x0)/gap);
            ++rows;
            auto follow=[&](float d,float dz) {
                float u=(path.size()-1)*d/(x1-x0);
                int n=std::clamp(int(u),0,int(path.size())-2);
                V3 a=path[n],b=path[n+1];
                V3 p=mix(a,b,u-n);
                p.z+=dz;
                p.y=ground(p.x,p.z);
                return translate(p)*rotY(-atan2f(b.z-a.z,b.x-a.x));
            };
            float offset=.31f+g.range(.06f,.45f);
            bool beds=(rows==1 || rows==9 || rows==12 || rows==21 || rows==37);
            if(beds) {
                int N=3, M=24;
                Rng garden(seed+311*rows);
                for(int k=0;k<N;k++) for(int j=0;j<M;j++) {
                    float d=.19f+j*.252f+garden.range(-.055f,.055f);
                    auto f=follow(d,(k-1)*.304f+garden.range(-.036f,.036f));
                    bool detail=rows==1&&k==2&&j==13;
                    if(garden.chance(.053f)&&!detail) continue;
                    auto pose=f*rotY(garden.range(-.71f,.78f))*scale(detail?1.f:garden.range(.596f,1.02f));
                    mound(hoe,f,.462f);
                    grow(Leek,garden,pose,WHITE,detail);
                    ++bedCount;
                }
                if(rows==1) {
                    auto p=follow(3,0).p;
                    view("beds",p+V3{-2.5f,2.81f,3},p,41);
                }
            }
            for(int k=beds?4:0;k<count;k++) {
                bool study=rows==1&&k==10;
                if(!study&&g.chance(.036f)) continue;
                auto f=follow(offset+k*gap+g.range(-.137f,.119f),g.range(-.082f,.082f));
                float size=g.range(.771f,1);
                if(!study) f=f*rotY(g.range(-PI,PI))*scale({size,size*g.range(.86f,1.27f),size});
                mound(hoe,f,1.12f);
                int n=hoe.index(7);
                for(int j=0;j<n;j++) {
                    auto p=f.p+dir(hoe.unit()*TAU)*hoe.range(.237f,.49f);
                    p.y=ground(p.x,p.z);
                    grow(Grass,hoe,translate(p)*rotY(hoe.unit()*TAU)*scale(hoe.range(.118f,.417f)));
                }
                vine(g,f,study);
            }
        }
        if(report) std::fprintf(stderr,"rows %d stocks %d canes %d bunches %d leeks %d\n",
                               rows,vineCount,shoots,fruitCount,bedCount);
    }

    // Older growth at the centre, low flowers and thinned-out wisps at the edges.
    // Mastic fans are allowed to spread on an earth slope, but spring from
    // smaller, broken stocks where a limestone seam is exposed.
    bool put(Kind k,float x,float z,float size,Rng& g,bool study=false) {
        float radius=size*(k==Mastic?.873f:k==Strawflower?.36f:.441f);
        if(!site.clear(x,z,radius)) return false;
        float dx=x+262,dz=z+166;
        // Exposed shoulder below the olive. The driest, windward part
        // of this bank goes to seed ahead of the sheltered hollows.
        if(sq(dx)+sq(dz)<sq(34) && dz> -5 && dx> -6 && k==Mastic) {
            float lee=.21f*sinf(.46f*x+.22f*z)+.23f*cosf(.71f*z);
            if(g.range(0,1)<.986f-lee*.176f) return false;
        }
        float y=ground(x,z);
        if(y<.693f||y>342.f) return false;
        float seat=site.skin(x,z,y);
        if(x>54 && x<105 && z< -31 && z> -64 && seat+size*1.1f>82.9f-.54f*(z+63)) return false;
        if(fabsf(x+264)<12&&fabsf(z+170)<18&&seat+size*.97f>124.32f-.49f*hypotf(x+264,z+170)) return false;
        bool stone=seat-y>.021f;
        if(stone) ++onStone;
        float factor=stone&&k==Mastic?.78f:1;
        float yaw=study?0:g.unit()*TAU;
        float h=study?1:g.range(.78f,1.38f);
        if(sq(dx)+sq(dz)<sq(34)&&k==Grass) h*=1.41f;
        V3 base{x,seat-.011f*size,z};
        auto f=translate(base)*rotY(yaw)*scale(V3{1,h,1}*(size*factor));
        Tint c=k==Grass?tint({1,g.range(.71f,.983f),g.range(.61f,.981f)}):
                            tint({g.range(.716f,1),g.range(.78f,1),g.range(.892f,1)});
        if(study&&report) std::fprintf(stderr,"site %s %.3f %.3f %.3f bare %.3f\n",names[k],x,seat,z,y);
        grow(k,g,f,c,study);
        return true;
    }

    void scatter(int region,float x0,float z0,float x1,float z1,int seeds,float spread,
                 int attempts,float density,float size=1) {
        Rng g(seed+189109+region*3191);
        int before=placements;
        for(int i=0;i<seeds;i++) {
            float x=g.range(x0,x1),z=g.range(z0,z1);
            float a=g.unit()*TAU;
            float fan=spread*g.range(.46f,1.42f),narrow=g.range(.25f,.91f);
            float canopy=size*g.range(.61f,1.34f);
            int n=int(attempts*g.range(.32f,1.72f));
            float shrubs=g.chance(.25f)?.012f:density*g.range(.67f,1.57f);
            for(int j=0;j<n;j++) {
                float t=float(j)/n;
                float q=a+golden*j+g.range(-.66f,.63f);
                V3 off=(dir(a)*cosf(q)+dir(a+PI*.5f)*(narrow*sinf(q)))*(sqrtf(t)*fan);
                bool mature=g.chance(shrubs*(1.31f-t));
                Kind k=mature?Mastic:g.chance(.179f)?Strawflower:Grass;
                float s=canopy*g.range(.64f,1.37f)*(1.22f-.542f*t);
                if(mature) s=fminf(2.26f,1.494f*s);
                put(k,x+off.x,z+off.z,s,g);
            }
        }
        if(report) std::fprintf(stderr,"population %d +%d\n",region,placements-before);
    }
    void scrub() {
        // A clearing where the new stems emerge from the trampled verge.
        Rng r(seed+43845);
        for(int i=0;i<3;i++) {
            float x=-234.45f-i*2.96f,z=farmRoadZ(x)-3.179f;
            put(i==0?Mastic:i==1?Grass:Strawflower,x,z,1,r,true);
            site.avoid({x,0,z},i?.443f:.38f);
        }
        for(int i=0;i<9280;i++) {
            float x=r.range(-817,-209);
            float side=r.chance(.5f)?1:-1;
            float z=farmRoadZ(x)+side*r.range(2.106f,6.17f);
            Kind k=r.chance(.13f)?Mastic:r.chance(.817f)?Grass:Strawflower;
            put(k,x,z,r.range(.27f,.911f),r);
        }
        scatter(1,-609,-351,556,208,3740,7.3f,21,.61f,1.22f);
        scatter(2,-511,106,-177,263,970,5.81f,19,.48f,1.16f);
        scatter(3,185,85,552,269,870,5.36f,18,.63f,1.1f);
        scatter(4,-987,1539,-539,1875,498,6.37f,17,.46f,1.17f);
        scatter(5,26,2153,929,2519,766,7.95f,17,.51f,1.27f);
        scatter(6,-318,-216,-192,68,968,3.68f,22,.34f,.94f);
        scatter(7,-212,-172,215,145,961,4.22f,19,.30f,.8f);
        scatter(8,-1,-149,160,-18,959,3.57f,24,.38f,1.11f);
        scatter(9,-173,-96,-79,-13,465,3.42f,22,.27f,.88f);
        scatter(10,-149,96,-80,135,229,3.74f,22,.23f,.92f);
        scatter(11,86,124,118,135,91,2.54f,19,.16f,.97f);
        scatter(12,-270,-170,-244,-137,408,1.68f,18,.086f,.92f);
        scatter(13,-224,-86,-199,126,318,3.16f,21,.26f,.83f);
        scatter(14,192,-122,218,137,349,3.42f,17,.32f,.86f);
        scatter(15,-157,-164,160,-150,303,3.16f,16,.33f,.84f);
        scatter(16,2,-49,156,-29,268,2.63f,13,.34f,1.1f);
        scatter(17,-254,-160,-213,-81,325,3.65f,20,.36f,1.03f);
        scatter(18,-148,-22,-102,-15,106,2.28f,15,.48f,.97f);
        scatter(19,-142,111,-84,133,185,2.6f,19,.38f,.84f);
        scatter(20,-177,-37,-81,-24,138,2.56f,16,.29f,.92f);
        // The goats crop the bank right back to the stems.
        for(int i=0;i<394;i++) {
            float x=r.range(-230,-216),z=farmRoadZ(x)+(i%2?-1.f:1.f)*r.range(4.77f,5.87f);
            put(i%3?Grass:Strawflower,x,z,r.range(.19f,.71f),r);
        }
        // Golden culms form a broken band along the shale shelves,
        // growing down the lee of each ridge.
        for(int i=0;i<945;i++) {
            float x=r.range(-273,-234),z=r.range(-162,-133);
            if(sinf(x*.84f+z*.63f)+.46f*sinf(z*1.31f)<-.47f) continue;
            for(int j=0;j<12;j++) {
                float u=x+r.range(-1.22f,1.32f),v=z+r.range(-.89f,.72f);
                put(Grass,u,v,r.range(1.18f,2.16f),r);
            }
        }
    }
    void context() {
        view("study1",{12,46,466},{-42,-29,0},32.7f);
        view("study5",{-141,48,-75.5f},{-121,35.5f,-41},41.5f,5);
        view("study7",{-262,126.5f,-166},{-139,25,68},52,7);
        view("fields",{-324,78,84},{-293,31,-5},39);
        view("farms",{-220,41,20},{-282,31,9},34);
        view("spur",{47,87,65},{83,57,-48},29);
        view("crown",{107,76,-20},{117,68,-37},26);
        view("shore",{-76,21,152},{-92,7,114},32);
        view("sheds",{-170,21,144},{-140,4,124},36);
        view("landing",{87,11,148},{102,5,124},34);
        view("theatre",{-155,68,-4},{-126,36,-38},40);
        view("north",{-159,81,-154},{-137,46,-88},42);
        view("east",{261,81,43},{196,29,52},33);
        view("west",{-263,73,-15},{-208,38,-4},36);
        view("road",{-203,23,49},{-238,20,52},34);
        view("verge",{-219,20,52},{-224,18,48},41);
        view("wild",{-238,132,21},{-308,92,-162},37);
        view("lookout",{-262,124,-166},{-256,112,-151},32,7);
        view("lip",{-264,126,-162},{-257,114,-158},38,7);
        view("potter",{101.2f,22.45f,11.4f},{104.29f,21.44f,14.9f},37);
        view("street",{102.12f,22.31f,11.55f},{99.64f,21.5f,15.92f},42);
        view("wall",{103.27f,21.69f,13.05f},{104.37f,21.16f,15.58f},52);
        view("western",{-789,98,1933},{-746,46,1718},34);
        view("eastern",{421,136,2036},{474,69,2370},32);
        for(int frame:{504,575,576,864,990,1080,1296,1512,1764})
            w.s.addCamera("understory-f"+std::to_string(frame),sampleFilm(frame));
    }
};
void plant(World& w) {
    Planting beds(w);
    beds.make();
    beds.fields();
    beds.yards();
    beds.seams();
    beds.scrub();
    beds.context();
    if(report) {
        for(int i=0;i<nKinds;i++) std::fprintf(stderr,"%s population %d\n",Planting::names[i],beds.counts[i]);
        std::fprintf(stderr,"understory placements %d of which on stone %d\n",beds.placements,beds.onStone);
    }
}
const WorldModule module{"understory",91,plant};
} // namespace
} // namespace polis
