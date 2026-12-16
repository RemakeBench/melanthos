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
    V3 leaf,tendril,node,shoulder;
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
        // Low, unequal buttresses swell out of the same skin as the trunk.
        // The grain runs around these ridges and separates at old wounds.
        float offset=r.range(-.8f,.86f);
        float widths[]={.061f,.074f,.056f,.038f,.039f,.064f};
        auto skin=[&](float q,float t) {
            int k=std::min(4,int(t));
            float twist=q+.336f*t+.146f*sinf(2*t+q)+offset;
            float u=q+.091f*sinf(2.87f*t+3*q)+.048f*cosf(4*t+2*q);
            float f=1+.09f*sinf(q*4)+.056f*cosf(u*9)+.029f*sinf(q*21+t)+.029f*sinf(4*t+u*15);
            float b=0;
            for(int j=0;j<4;j++) {
                float v=j*1.52f+.26f*cosf(j*3.4f+offset);
                float l=.103f+.037f*sinf(j*2.9f-.8f+offset);
                float fluke=expf((cosf(q-v+.23f*(t-1))-1)*(.5f+t)*12.f);
                b+=fluke*l*ease(1.92f+.27f*sinf(j+2.f),.49f,t);
            }
            return trunk(t)+dir(twist)*(mix(widths[k],widths[k+1],ease(k,k+1,t))*f+b);
        };
        constexpr int n=83;
        auto normal=[&](float q,float h) {
            V3 u=skin(q+.046f,h)-skin(q-.046f,h);
            V3 v=skin(q,fminf(5.f,h+.09f))-skin(q,fmaxf(0,h-.09f));
            return normalize(cross(u,v));
        };
        for(int i=0;i<n;i++) {
            float q=i*TAU/n,p=(i+1)*TAU/n;
            Tint color=fade(0xae8b73,r.range(.87f,1.07f));
            for(int j=0;j<40;j++) {
                float v=j*.125f,w=(j+1)*.125f;
                Tint c=fade(color,.91f+.13f*sinf(7*q+cosf(4*v+q))+.044f*sinf(17*q-v));
                auto a=skin(q,v),b=skin(p,v),d=skin(q,w),e=skin(p,w);
                auto na=normal(q,v),nb=normal(p,v),nd=normal(q,w),ne=normal(p,w);
                m.smooth(a,b,e,na,nb,ne,BARK,c);
                m.smooth(a,e,d,na,ne,nd,BARK,c);
            }
            m.tri(e,skin(q,5),skin(p,5),BARK,0x946641);
            m.tri(trunk(0),skin(p,0),skin(q,0),BARK,color);
        }
        for(int i=0;i<55;i++) {
            float q=r.range(0,TAU),toe=r.range(.76f,4.63f);
            float len=fminf(4.99f-toe,r.range(.17f,1.4f));
            std::array<V3,36> bark;
            for(int k=0;k<12;k++) {
                float t=toe+len*k/11;
                float bulge=sinf(PI*(.01f+.98f*k/11));
                float a=q+.081f*sinf(k*.52f+i)+.14f*k/11;
                for(int h=0;h<3;h++) {
                    float u=a+(h-1)*.079f*sqrtf(bulge);
                    V3 p=skin(u,t);
                    V3 normal=normalize(p-trunk(t));
                    float scale=h==1?.0062f:.0026f;
                    bark[k*3+h]=p+normal*(bulge*scale-.0017f);
                }
            }
            geo::sheet(m,3,12,bark,.0023f,BARK,r.chance(.32f)?0x70533d:0xc99b7e);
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
            for(auto origin:{mix(tip,q,.36f),q}) {
                auto eye=origin+u*.013f;
                bent(m,{{origin-Y*.016f,.015f},{eye,.011f},{eye+u*.009f+Y*.01f,.006f}},
                     BARK,9,0x96603e,3);
                geo::ellipsoid(m,eye+Y*.002f,V3{.012f,.009f,.011f},BARK,11,6,0xb88545);
            }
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
        float curl=r.range(-.49f,-.18f), tilt=r.range(-.158f,.147f);
        float asym=r.range(-.076f,.076f),depth=r.range(.072f,.163f);
        float curve=r.range(-.094f,.133f),wave=r.range(.015f,.044f);
        float spread=r.range(.84f,1.02f),phase=r.unit()*TAU;
        auto sample=[&](float q,float v) {
            float phi=q/spread+asym*sinf(q*3.f);
            float gap=1-cosf(6.62f*phi);
            float k=v*size*(1-.061f*q*q+depth*(1-.57f*gap*gap)+asym*sinf(q));
            float fold=.055f*gap+wave*sinf(14*q+phase+1.37f*v)*v;
            float sag=v*(curl+.19f*sinf(2*q)+.32f*(1-v));
            return point(f,dir(q+curve*v*v)*k+Y*(k*(sag+tilt*sinf(q)+fold)));
        };
        constexpr int N=96;
        std::array<V3,7*(N+1)> grid;
        int since=0,next=3;
        for(int i=0;i<=N;i++) {
            float q=4.99f*((i+r.range(-.27f,.29f))/N-.5f);
            float tooth=since++==next?r.range(.043f,.114f):r.range(-.013f,.025f);
            if(since>next) {since=0;next=1+r.index(4);}
            for(int j=0;j<7;j++) {
                float k=j?float(j)/6:.008f;
                grid[(6-j)*(N+1)+i]=sample(q,j==6?k-tooth:k);
            }
        }
        Tint c=tint({r.range(.61f,.974f),r.range(.762f,1),r.range(.23f,.549f)});
        geo::sheet(m,N+1,7,grid,.00042f,LEAF,c);
        for(int i=-2;i<=2;i++) {
            int column=std::clamp(int(48+i*18.15f*spread),4,N-4);
            auto vein=[&](int h,int k=0){return grid[(6-h)*(N+1)+column+k];};
            std::vector<Knot> mid{{f.p,.00122f}};
            for(int j=1;j<6;j++) mid.push_back({vein(j),.00128f-.000182f*j});
            geo::tube(m,mid,LEAF,5,0xe4cf79);
            for(int j=2;j<5;j++) for(int sign:{-1,1}) {
                ligament(m,vein(j),vein(j+1,3*sign),.00041f,.00012f,LEAF,0xc6d761,4);
            }
        }
    }

    Mesh shoot(Rng& r,int index) {
        Mesh m;
        float reach=r.range(.228f,.326f), arch=r.range(.206f,.319f);
        std::vector<Knot> cane;
        for(int i=0;i<=6;i++) {
            float t=i/6.f;
            V3 p{t*.026f*sinf(index+.9f*i),t*(arch-.123f*t*t),reach*t};
            cane.push_back({p,.0063f-.0049f*t});
            if(i) {
                float a=(i%2?1:-1)*(1.74f-.96f*t+r.range(-.19f,.24f));
                float joint=.0079f-.0038f*t;
                geo::ellipsoid(m,p,V3{joint,joint,joint*1.43f},LEAF,11,6,0x9e7d39);
                V3 tip=p+dir(a)*r.range(.047f,.068f)+Y*r.range(.019f,.07f);
                bent(m,{{p,.0028f},{mix(p,tip,.57f)+Y*.008f,.00194f},{tip,.00139f}},LEAF,6,0xcbbb6d,2);
                Affine f=translate(tip)*rotY(a+r.range(-.47f,.48f))*
                         rotX(r.range(-.61f,.5f))*rotZ(r.range(-.44f,.48f));
                float size=r.range(.082f,.119f)*(1-.41f*t*t*t);
                grapeLeaf(m,r,f,size);
                if(!index&&i==5) leaf=tip+f.z*.054f;
                if(i==6 || (i==3 && index%2)) {
                    V3 forward=normalize(dir(-a)+Y*.91f),u=normalize(cross(forward,Y)),v=cross(u,forward);
                    V3 start=p+forward*.103f;
                    V3 joint=p+forward*.054f+Y*.006f;
                    bent(m,{{joint,.0011f},{joint+u*.019f+Y*.016f,.00095f},
                        {start+u*.027f,.00071f},{start+u*.026f+Y*.017f,.0005f},
                        {start+u*.017f+Y*.012f,.00023f}},LEAF,5,0xc9cf58,5);
                    std::vector<Knot> spring{{p,.00161f},{joint,.00147f}};
                    for(int j=0;j<=32;j++) {
                        float h=j/32.f,taper=.011f-.006f*h+.0018f*sinf(10*h);
                        V3 bend=(u*cosf(j*.567f)+v*sinf(j*.567f))*taper;
                        spring.push_back({start+bend+forward*(h*.051f),.00117f-.00061f*h});
                    }
                    geo::tube(m,spring,LEAF,6,0xe7cc76);
                    if(!index) {tendril=start+forward*.027f;node=p;}
                }
            }
        }
        geo::tube(m,cane,LEAF,8,0xd1a654);
        return m;
    }
    // The shoulders flatten below the stem. A second dimple surrounds
    // the scar. Powdery bloom is rubbed away in irregular patches.
    static void berry(Mesh& m,V3 centre,float radius,float height,float shape,Tint c) {
        constexpr int count=22;
        float phase=centre.x*238+centre.y*361;
        auto sample=[&](float a,float t) {
            float h=cosf(t),r=sinf(t);
            float lobe=cosf(4*a+phase+h)+.47f*sinf(7*a-3*h);
            float k=r*(1+.029f*lobe-.054f*h);
            float pit=r<.43f?.119f*expf(-sq(r/.185f)):0;
            return V3{radius*(sinf(a)*k+.153f*h),height*h*(1-pit),
                      radius*(shape*cosf(a)*k-.119f*h)};
        };
        auto normal=[&](float a,float t) {
            if(t<.013f) return Y;
            if(t>3.13f) return -Y;
            return normalize(cross(sample(a,t+.034f)-sample(a,t-.034f),
                                   sample(a+.054f,t)-sample(a-.054f,t)));
        };
        // Let the abraded patches turn around the fruit and soften
        // towards the poles, where the dried calyx shades the skin.
        auto angle=[&](int i,int j) {return TAU*(i+.38f*j+.18f*sinf(i*TAU/count*5+j))/count;};
        for(int i=0;i<count;i++) for(int j=0;j<14;j++) {
            float a=angle(i,j),b=angle(i+1,j),t=PI*j/14,u=PI*(j+1)/14;
            float e=angle(i,j+1),f=angle(i+1,j+1);
            V3 p=centre+sample(a,t),q=centre+sample(b,t),v=centre+sample(e,u),w=centre+sample(f,u);
            V3 np=normal(a,t),nq=normal(b,t),nv=normal(e,u),nw=normal(f,u);
            float dust=.18f+.069f*sinf(phase)+sinf(t)*(.068f*sinf(3*t+phase)*cosf(2*a+t)
                                                      +.035f*sinf(4*a-5*t+phase));
            auto color=tint(mix(untint(c),V3{.166f,.149f,.209f},saturate(dust)));
            if(j>0) m.smooth(p,v,q,np,nv,nq,PIGMENT,color);
            if(j<13) m.smooth(q,v,w,nq,nv,nw,PIGMENT,color);
        }
        geo::ellipsoid(m,centre+sample(0,PI),{.00097f,.00042f,.00103f},BARK,8,5,0x68513f);
    }
    Mesh grapes(Rng& r,int index) {
        Mesh m;
        V3 bend{.019f,-.023f,.037f},base{.017f,-.084f,.069f};
        bent(m,{{{},.0054f},{bend,.0038f},{base,.0028f}},LEAF,9,0xb49539);
        struct Berry { V3 p;float r; };
        std::vector<Berry> fruit;
        auto grape=[&](V3 joint,V3 toward,float size) {
            for(int n=0;n<12;n++) {
                float rad=r.range(.0087f,.0119f)*size,hgt=rad*r.range(1.05f,1.49f);
                V3 p=joint+toward*r.range(.012f,.023f)-Y*r.range(.012f,.026f);
                bool clear=true;
                for(auto& f:fruit) {
                    V3 d=f.p-p;
                    if(length2(V3{d.x,d.y*.83f,d.z})<sq((f.r+rad)*.94f)) {clear=false;break;}
                }
                if(!clear) continue;
                V3 stem=joint*.56f+p*.44f+Y*.006f;
                V3 heel=p+normalize(stem-p)*(hgt*.86f);
                bent(m,{{joint,.0012f},{stem,.00108f},{heel,.0015f},{p,.00092f}},LEAF,6,0xb99b43,2);
                geo::ellipsoid(m,heel,{.00191f,.0021f,.00183f},LEAF,7,4,0xb58836);
                Tint c=fade(index==2||r.chance(.18f)?0x291121:0x100c1a,r.range(.52f,1.3f));
                berry(m,p,rad,hgt,r.range(.87f,1.08f),c);
                fruit.push_back({p,rad});
                return true;
            }
            return false;
        };
        float shift=index?r.unit()*TAU:.64f;
        std::vector<Knot> spine;
        int arms=17+r.index(5);
        for(int j=0;j<arms;j++) {
            float h=j/float(arms-1);
            V3 centre=base+dir(shift+h*4)*(.018f*h)-Y*(.128f*h);
            spine.push_back({centre,.0031f-.0021f*h});
            V3 u=dir(shift+j*golden+r.range(-.31f,.31f)),v=cross(u,Y);
            float l=r.range(.019f,.038f)*(.99f-.77f*h*h);
            if(j==0) l=.042f;
            V3 elbow=centre+u*l-Y*r.range(.001f,.009f);
            auto start=fruit.size();
            int n=4+r.index(3);
            for(int k=0;k<n;k++) {
                V3 direction=u*cosf(k*golden)+v*sinf(k*golden);
                grape(elbow,direction,r.chance(.12f)?.711f:1);
            }
            if(start==fruit.size()) continue;
            bent(m,{{centre,.00195f},{mix(centre,elbow,.64f)+Y*.0028f,.00133f},
                    {elbow,.00171f}},LEAF,6,0xa8963c,3);
            if(index==0&&j==0) shoulder=elbow;
        }
        geo::tube(m,spine,LEAF,7,0xa89943);
        grape(spine.back().p,Z*.21f,.92f);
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

// An old, coppiced stock swells around the bases of shoots of different
// ages. Groundward lobes merge rather than ending in a ring of cut stems.
void rootstock(Mesh& m,float radius,float height,float phase) {
    constexpr int N=61;
    V3 ring[20][N];
    for(int j=0;j<=19;j++) {
        float h=(j-7)/12.f;
        float taper=1-.39f*h-.43f*ease(.67f,1,h);
        V3 centre{.173f*radius*sinf(h*2.9f),height*h,.116f*radius*h};
        for(int i=0;i<N;i++) {
            float a=i*TAU/N;
            float b=a+.431f*h+.069f*sinf(h*6+3*a);
            float toe=ease(.74f+.19f*sinf(b),-.24f,h)*powf(.5f+.5f*cosf(4*b+phase),3);
            float fissure=.068f*cosf(7*b-phase)+.057f*sinf(2*h+11*b)+.042f*cosf(19*b-5*h);
            ring[j][i]=centre+dir(a)*(radius*(taper*(1+fissure)+toe));
        }
        if(!j || j==19) for(int i=0;i<N;i++) {
            if(j) m.tri(centre,ring[j][i],ring[j][(i+1)%N],BARK,0x926c46);
            else m.tri(centre,ring[j][(i+1)%N],ring[j][i],BARK,0x7b4731);
        }
    }
    auto normal=[&](int j,int i) {
        return normalize(cross(ring[j][(i+1)%N]-ring[j][(i+N-1)%N],
                       ring[std::min(j+1,19)][i]-ring[std::max(0,j-1)][i]));
    };
    for(int i=0;i<N;i++) for(int j=0;j<19;j++) {
        int k=(i+1)%N;
        Tint c=fade(0xb79973,.91f+.122f*cosf(37*i+.73f*j));
        m.smooth(ring[j][i],ring[j][k],ring[j+1][k],normal(j,i),normal(j,k),normal(j+1,k),BARK,c);
        m.smooth(ring[j][i],ring[j+1][k],ring[j+1][i],normal(j,i),normal(j+1,k),normal(j+1,i),BARK,c);
    }
    for(int j=0;j<16;j++) {
        std::vector<Knot> spur;
        for(int k=6;k<12+j%6;k++) {
            int index=(j*29+k/4)%N;
            spur.push_back({ring[k][index],radius*(.047f+.021f*cosf(j+k))});
        }
        geo::tube(m,spur,BARK,5,j%2?0x90684b:0xcc9e6e);
    }
}

// A two-lipped flower. A vaulted hood covers the paired stamens.
// The wider landing lip turns down and is split in three near its edge.
void corolla(Mesh& m,V3 tip,V3 u,float size,float pitch) {
    V3 w=cross(Y,u);
    for(bool hood:{true,false}) {
        std::array<V3,63> grid;
        for(int j=0;j<9;j++) for(int i=0;i<7;i++) {
            float h=j*.125f,t=i/3.f-1;
            float l=hood?.008f:.012f;
            float curl=hood?.015f*ease(0,.85f,h)-.004f*h*h*h*h:
                           -.0067f*h*h+.0022f*sinf(5*h);
            float width=hood?.0046f:.0074f;
            float r=width*(.28f+.72f*sinf(PI*(.038f+.935f*h)));
            float arch=(hood?-.86f:.43f)*r*t*t;
            float rim=hood?0:.0018f*cosf(t*5.8f)*h*h;
            V3 point=u*(h*l+rim)+Y*(pitch*h+curl+arch)+w*(r*t);
            grid[j*7+i]=tip+point*size;
        }
        geo::sheet(m,7,9,grid,.00014f,PIGMENT,hood?0x9b65ce:0xe0abee);
    }
    for(float s:{-1.f,1.f}) {
        V3 pollen=tip+(u*.0096f+Y*(pitch+.0041f)+w*(s*.0016f))*size;
        bent(m,{{tip,.00039f},{mix(tip,pollen,.62f)+Y*.002f,.00027f},{pollen,.00018f}},
            PIGMENT,4,0xffeaba,2);
        geo::ellipsoid(m,pollen,{.00072f,.00086f,.00062f},PIGMENT,7,4,0xe88b12);
    }
}

// Woody Greek sage, paired leaves turning their felt to the light.
// The upper stems retain whorls of dry calyces and a few violet flowers.
Mesh sage(Rng& r,int variant,V3& detail) {
    Mesh m;
    rootstock(m,.026f,.076f,variant);
    for(int i=0;i<11;i++) {
        float a=i*golden+r.range(-.36f,.41f);
        float h=i==0?.529f:r.range(.242f,.44f);
        V3 u=dir(a),w=cross(u,Y);
        float spread=i==0?.043f:r.range(.138f,.233f);
        float heel=r.range(.015f,.059f),bow=r.range(.012f,.038f),twist=r.range(-.92f,1.27f);
        auto stem=[&](float t) {
            return u*(.009f+spread*t*(1.55f-.558f*t))+
                   Y*(heel+(h-heel)*t+bow*sinf(t*5)*t)+w*(bow*t*sinf(5*t+i));
        };
        std::vector<Knot> cane;
        for(int n=0;n<=27;n++) {
            int j=n/3;
            float t=n/27.f;
            V3 p=stem(t);
            cane.push_back({p,mix(.0067f,.00122f,t)*(n%3?1:1.22f)});
            if(j<2 || n%3) continue;
            bool bract=(i<5&&j>=7);
            for(int side:{-1,1}) {
                V3 d=dir(a+j*1.57f+twist*t+.12f*i)*float(side);
                V3 base=p+d*.011f+Y*.005f;
                ligament(m,p,base,.00184f,.00115f,LEAF,0xc3945c);
                if(bract) {
                    for(int k=-1;k<=1;k++) {
                        V3 v=cross(Y,d);
                        V3 tip=base+d*r.range(.008f,.012f)+Y*r.range(.006f,.014f)+v*(k*.009f);
                        V3 axis=normalize(tip-base);
                        bent(m,{{base,.00161f},{mix(base,tip,.49f),.003f},{tip,.00276f}},
                             GRASS,7,0xac824c,2);
                        for(float s:{-1.f,1.f})
                            blade(m,tip-axis*.004f,axis*.007f+v*(.003f*s),Y,.003f,.52f,
                                  s*.31f,0xb79564,0xad734d,GRASS,3,.28f);
                        if(r.chance(variant%2?.63f:.41f)||(i==0&&j==8)) {
                            V3 throat=normalize(d+v*(k*.67f));
                            corolla(m,tip,throat,r.range(.76f,1.19f),r.range(-.002f,.006f));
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
    rootstock(m,.054f,.113f,variant);
    // Torn blades lodged against the root flare with one end buried.
    Rng ground(seed+variant*294);
    for(int k=0;k<36;k++) {
        auto radial=dir(ground.range(0,TAU));
        auto d=cross(radial,Y);
        V3 p=radial*ground.range(.025f,.082f)-Y*.017f;
        blade(m,p,d*ground.range(.019f,.053f)+radial*.024f+Y*ground.range(.031f,.051f),Y,
              ground.range(.009f,.021f),.45f,ground.range(-1.17f,.86f),
              0xaa622b,0xba7e40,GRASS,5,0,.28f);
    }
    int count=6+r.index(3);
    for(int j=0;j<count;j++) {
        float yaw=j*golden;
        V3 u=dir(yaw),v=cross(Y,u);
        V3 foot=u*r.range(.014f,.029f)+Y*r.range(.026f,.089f);
        V3 fork=u*r.range(.095f,.21f)+Y*r.range(.13f,.347f);
        V3 leader=fork+u*r.range(.064f,.274f)+Y*r.range(.125f,.369f)+v*r.range(-.084f,.173f);
        V3 p=mix(fork,leader,.48f)+u*.018f;
        V3 elbow=mix(foot,fork,r.range(.32f,.55f))+v*r.range(-.035f,.038f);
        bent(m,{{foot,.022f},{elbow,.016f},{fork,.012f},{p,.008f},
                {leader,.004f}},BARK,10,fade(0xb3875a,r.range(.73f,1.17f)),5);
        bent(m,{{foot,.017f},{mix(foot,elbow,.4f)+u*.011f,.011f},
                {elbow+u*.013f,.004f}},BARK,7,0x815a45,3);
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
                    V3 a=at+d*r.range(.037f,.068f)+Y*r.range(-.018f,.035f);
                    V3 elbow=mix(at,a,.56f)+Y*.004f;
                    geo::tube(m,{{at,.002f},{elbow,.00164f},{a,.0011f}},LEAF,6,0xae6938);
                    for(int b=0;b<8;b++) {
                        V3 root=b<3?mix(at,elbow,.32f*b):mix(elbow,a,(b-3)*.25f);
                        V3 tip=root+dir(b*golden)*.013f+Y*r.range(.004f,.027f);
                        bent(m,{{root,.0011f},{mix(root,tip,.57f)+Y*.003f,.00088f},
                            {tip,.00067f}},LEAF,5,0xcd6731,2);
                        float radius=r.range(.0038f,.0057f);
                        geo::ellipsoid(m,tip-normalize(tip-root)*radius,V3(.00155f),LEAF,6,4,0xb86e38);
                        geo::ellipsoid(m,tip,V3{1,1.17f,.94f}*radius,PIGMENT,11,7,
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
    geo::lathe(m,{},{{-.062f,.006f},{-.014f,.016f},{.017f,.014f},{.048f,.008f},
                      {.067f,.004f}},GRASS,13,0xb59447);
    int n=variant%3==0?3:5;
    for(int i=0;i<n;i++) {
        float yaw=golden*i;
        V3 u=dir(yaw),v=cross(Y,u);
        V3 root=u*r.range(.002f,.011f)+Y*.018f;
        float h=i?r.range(.217f,.558f):.517f;
        float tilt=i?r.range(.092f,.262f):.174f;
        V3 base=root+u*(tilt*.201f)+Y*(h*.356f);
        V3 node=root+u*(tilt*.564f)+Y*(h*.702f);
        V3 head=root+u*tilt+Y*h;
        V3 end=head+u*r.range(.039f,.123f)+Y*r.range(.042f,.127f);
        Tint husk=fade(0xffdc85,r.range(.74f,1));
        bent(m,{{-Y*.069f,.0026f},{root,.0023f},{base,.00215f},
                {node,.00182f},{head,.0013f}},GRASS,6,husk,3);
        std::vector<Knot> panicle{{head,.00134f}};
        for(V3 p:{base,node}) {
            geo::ellipsoid(m,p,{.00225f,.0035f,.00225f},GRASS,6,4,0xc3934d);
            blade(m,p,(p.y>h*.6f?u:-u)*.088f+Y*r.range(-.022f,.091f),Y,.0087f,.83f,
                  r.range(-1.81f,1.72f),0xedc880,0xffebb1,GRASS,7,.77f,.51f,.00027f);
        }
        for(int j=0;j<4;j++) {
            float t=.115f+.239f*j+r.range(-.051f,.044f);
            V3 p=mix(head,end,t)+Y*(.086f*t*(1-t));
            panicle.push_back({p,mix(.0013f,.00046f,t)});
            V3 q=p+u*r.range(.014f,.051f)+v*((j%2?1:-1)*r.range(.015f,.043f))+
                 Y*r.range(-.007f,.018f);
            V3 tip=q-Y*r.range(.011f,.026f)+u*r.range(.007f,.021f);
            bent(m,{{p,.00099f},{mix(p,q,.52f)+Y*.007f,.00074f},{q,.00054f},
                    {tip,.00051f}},GRASS,5,0xfbd394,3);
            geo::ellipsoid(m,p,V3(.00148f),GRASS,6,4,0xecbd70);
            V3 axis=u*r.range(.001f,.014f)-Y*r.range(.018f,.029f)+v*r.range(-.008f,.008f);
            geo::ellipsoid(m,tip+axis*.39f,{.0027f,.0062f,.00247f},GRASS,7,5,0xcd983c);
            for(float side:{-1.f,1.f}) {
                V3 d=axis+v*(side*r.range(.0021f,.0073f));
                V3 awn=blade(m,tip,d,v*side,.0076f,.374f,side*.47f,0xffcd74,0xe8a34d,
                             PIGMENT,7,0,-.31f,.00027f,true);
                if(r.chance(.79f)) bent(m,{{awn,.00046f},{awn+d*.52f,.00032f},
                        {awn+d*.96f+u*.013f,.000067f}},GRASS,4,husk,3);
            }
            if(!i&&j==2) detail=tip;
        }
        panicle.push_back({end,.00019f});
        geo::tube(m,panicle,GRASS,6,husk);
    }
    for(int j=0;j<48;j++) {
        float f=r.unit();
        float t=r.unit()*TAU;
        V3 u=dir(t);
        V3 origin=u*r.range(.002f,.008f)+Y*r.range(.008f,.033f);
        V3 axis=u*(.056f+.146f*f)+Y*(.084f+r.range(.108f,.389f)*(1-f));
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

// Rock everlasting. Staggered, overlapping rings of papery scales
// surround the florets. The outer scales turn back as the disk opens.
void capitulum(Mesh& m,V3 q,V3 axis,float scale,float age,Rng& r) {
    V3 across=normalize(cross(axis,Z)),up=cross(axis,across);
    V3 base=q-axis*(scale*.004f);
    geo::ellipsoid(m,q,V3{.0041f,.0047f,.0041f}*scale,PIGMENT,9,6,0xd18b23);
    float yaw=r.unit()*TAU;
    for(int tier=0;tier<3;tier++) {
        int count=7-tier;
        for(int i=0;i<count;i++) {
            float a=yaw+golden*tier+i*TAU/count+r.range(-.11f,.11f);
            V3 u=across*cosf(a)+up*sinf(a);
            float flex=age*(1-.31f*tier);
            V3 end=axis*(.0094f-.005f*flex)+u*(.00167f+.0062f*flex);
            V3 start=base+axis*(.00118f*tier*scale)+u*(scale*.0014f);
            Tint color=fade(tier==0?0xf1a931:0xffd352,r.range(.82f,1.11f));
            blade(m,start,end*(scale*r.range(.89f,1.11f)),u,.0041f*scale,
                .86f-.59f*flex,r.range(-.35f,.35f),color,0xe68a21,PIGMENT,5,.09f,-.36f,.00018f);
        }
    }
    if(age>.42f) for(int i=0;i<9;i++) {
        float a=i*golden;
        V3 p=q+(across*cosf(a)+up*sinf(a))*(scale*.00082f*sqrtf(i));
        V3 end=p+axis*(r.range(.0049f,.0063f)*scale);
        ligament(m,p,end,.0006f*scale,.00079f*scale,PIGMENT,i%2?0xb9651c:0xf4a717,5);
    }
}

Mesh gold(Rng& r,int variant,V3& detail) {
    Mesh m;
    rootstock(m,.017f,.043f,variant);
    for(int i=0;i<11;i++) {
        V3 u=dir(golden*i+r.range(-.31f,.29f)),w=cross(Y,u);
        V3 base=u*.041f+Y*r.range(.039f,.066f);
        V3 node=u*r.range(.092f,.16f)+Y*r.range(.071f,.125f);
        V3 tip=node+Y*r.range(.073f,.212f)+u*r.range(-.012f,.12f)+w*r.range(-.055f,.057f);
        std::vector<Knot> stem{{Y*.016f,.0051f}};
        for(int j=0;j<=16;j++) {
            float t=j/16.f;
            V3 p=mix(mix(base,node,t),mix(node,tip,t),t)+w*(.013f*sinf(t*TAU));
            stem.push_back({p,mix(.0043f,.0012f,t)});
            if(j==16) continue;
            V3 a=u*r.range(-.022f,.043f)+w*((j%2?1:-1)*r.range(.013f,.064f))+Y*r.range(.029f,.087f);
            Tint c=fade(j<3?0xb2823b:0xbbb2ef,r.range(.84f,1.09f));
            blade(m,p,a*(1-.44f*t),Y,.0082f,.41f,r.range(-.91f,.66f),c,0xa1a2ff,LEAF,5,.23f,.54f);
        }
        geo::tube(m,stem,BARK,7,0xd0a156);
        if(i&&r.chance(variant%2?.39f:.71f)) continue;
        int flowers=i?3+r.index(5):7;
        for(int k=0;k<flowers;k++) {
            V3 d=dir(k*golden);
            V3 root=stem[stem.size()-1-k/3].p;
            V3 q=tip+d*(.014f+.0036f*k)+Y*r.range(.021f,.041f);
            V3 axis=normalize(d*r.range(.04f,.75f)+Y);
            bent(m,{{root,.0011f},{mix(root,q,.49f)+d*.005f,.00082f},
                    {q-axis*.006f,.0006f},{q,.00111f}},GRASS,5,0xe0c171,3);
            float age=i==0?k/6.f:r.range(.07f,1.09f);
            capitulum(m,q,axis,r.range(.67f,1.22f),age,r);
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
template<int N,int M,bool leek=false,class Survey>
Mesh tillage(Rng& r,int variant,Survey fit) {
    Mesh m;
    V3 p[M+1][N+1],n[M+1][N+1];
    float edge[M+1][N+1];
    float notch=r.range(-2.6f,2.6f);
    float halfLength=leek?3.31f:r.range(.79f,1.06f);
    for(int j=0;j<=M;j++) for(int i=0;i<=N;i++) {
        auto off=[&](int k,int count) {
            return (2*k-count+(k==0||k==count?0:r.range(-.42f,.42f)))/count;
        };
        float x=-halfLength*off(i,N),z=.613f*off(j,M);
        float a=atan2f(x,z);
        float ripple=.78f*sinf(43*x+32*z+variant)+.42f*cosf(58*z-11*x);
        float t=z+.034f*sinf(5*x+variant)+.016f*sinf(18*x+variant*.7f);
        float wave=.12f*cosf(3*a+variant)+.074f*sinf(5*a+3*variant);
        float d=hypotf(x*.81f,t)*(1+wave)+.013f*ripple;
        float cut=ease(.91f,.42f,cosf(a-notch))*(.67f+.33f*sinf(14*x+19*z+notch));
        float drip=expf(-sq((t+.111f)/.092f));
        float height=.004f*ripple+r.range(-.006f,.006f);
        if constexpr(leek) {
            // Three continuous banks with runs between them, beaten
            // out in places by the hoe. Erode one side more than the other.
            float side=fabsf(t)-.39f-.023f*ripple;
            float wear=.76f+.12f*sinf(8*x)+.125f*cosf(12*x-7*z);
            height+=.014f+.041f*wear*(.54f+.46f*cosf(20.7f*t));
            height+=.009f*sin(22*x+variant)*cosf(13*t);
            height-=.071f*ease(.003f,.159f,side);
            edge[j][i]=.37f*ease(.04f,.37f,fabsf(t))+.34f+.23f*cosf(20.7f*t);
        } else {
            // A low crown may be cut open on the uphill side to feed it.
            // A side channel spills beyond the old lip into the next stock.
            float bank=(.021f+.041f*cut)*expf(-sq((d-.307f)/.081f));
            float floor=.008f+.01f*drip-.033f*ease(.28f,.52f,d);
            float strip=.005f-.023f*ease(.12f,.29f,fabsf(t+.091f));
            height+=fmaxf(floor,strip)+bank;
            height-=.014f*ease(.15f,.32f,d)*ease(.56f,.22f,d)*(1-cut)*drip;
            edge[j][i]=ease(.101f,.41f,d)*.74f+.23f*(1-drip);
        }
        float rim=ease(0,.139f,halfLength-fabsf(x))*ease(0,.093f,.613f-fabsf(z));
        height=mix(-.03f,height,rim);
        p[j][i]=fit(x,z)+Y*height;
    }
    for(int j=0;j<=M;j++) for(int i=0;i<=N;i++) {
        V3 across=p[j][std::min(i+1,N)]-p[j][std::max(0,i-1)];
        V3 down=p[std::min(j+1,M)][i]-p[std::max(0,j-1)][i];
        n[j][i]=normalize(cross(across,down));
    }
    for(int j=0;j<M;j++) for(int i=0;i<N;i++) {
        V3 c=mix(untint(0x805331),untint(0xb59e83),edge[j][i]);
        Tint color=tint(c*r.range(.953f,1.051f));
        m.smooth(p[j][i],p[j][i+1],p[j+1][i+1],n[j][i],n[j][i+1],n[j+1][i+1],SOIL,color);
        m.smooth(p[j][i],p[j+1][i+1],p[j+1][i],n[j][i],n[j+1][i+1],n[j+1][i],SOIL,color);
    }
    auto close=[&](V3 a,V3 b) {
        V3 base{0,-.39f,0};
        m.tri(base,b,a,SOIL,0x715337);
    };
    for(int j=0;j<N;j++) {
        close(p[0][j],p[0][j+1]); close(p[M][j+1],p[M][j]);
    }
    for(int j=0;j<M;j++) {
        close(p[j][N],p[j+1][N]); close(p[j+1][0],p[j][0]);
    }
    for(int k=0;k<(leek?688:294);k++) {
        int i=1+int(r.index(N-5)),j=3+int(r.index(M-6));
        V3 a=p[j][i];
        float d=.004f+.019f*sq(r.unit());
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
    float hit(const Rock& r,float x,float z,float bed,V3* normal) const {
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
                float depth=dot(q,t.e2)/det;
                if(b>=0&&a+b<=1 && depth>result) {
                    result=depth;
                    if(normal) {
                        auto f=inverse(r.object.inv);
                        *normal=normalize(cross(vector(f,t.e1),vector(f,t.e2)));
                        if(normal->y<0) *normal=-*normal;
                    }
                }
            }
        }
        return bed+result;
    }
    const Cell* cell(float x,float z) const {
        auto it=patch.find(key(bin(x),bin(z)));
        return it==patch.end()?nullptr:&it->second;
    }
    float skin(float x,float z,float y,V3* normal=nullptr) const {
        if(auto c=cell(x,z)) for(int i:c->stones) y=hit(rocks[i],x,z,y,normal);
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
    static constexpr float swing[]={.041f,.097f,.091f,.062f,.091f,.059f,0};
    int counts[nKinds]={},onStone=0,vineCount=0,shoots=0,fruitCount=0,rows=0;
    int placements=0,steep=0,cap=0,slopeSites[4]{},slopeStone[4]{};
    bool inspection[4]{};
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
        for(int i=0;i<9;i++) soil.push_back(w.s.addMesh("understory.soil",
            tillage<66,45>(r,i,[](float x,float z){return V3{x,0,z};})));
        if(report) std::fprintf(stderr,"understory unique %zu\n",w.s.tris.size()-base);
    }
    void mound(Rng& r,Affine f,float size=1) {
        f=f*rotY(r.range(-.151f,.169f)+(r.chance(.33f)?PI:0))*
            scale({size*r.range(.896f,1.19f),r.range(.51f,1.21f),size*r.range(.77f,.99f)});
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
        float gap=k==Caper?1.92f:h*2.13f;
        bool wild=k==Grass||k==Strawflower||k==Mastic;
        float rise=wild?.52f:.16f;
        cam("face",goal+Z*gap+Y*(gap*rise),goal,43);
        cam("oblique",goal+(X*.99f+Y*(wild?.89f:.61f)+Z*.86f)*gap,goal,38);
        float span=k==Pot?.378f:k==Caper?.28f:k==Strawflower?.26f:h*.56f;
        cam("join",V3{.33f,k==Caper?.62f:wild?.55f:.23f,1}*span,{0,.026f,0},39);
        float focus[]={.114f,.09f,.061f,.069f,.143f,.168f,.236f};
        cam("detail",mark+V3{.46f,.35f,1}*focus[k],mark,k==Pot?36:47);
        if(wild) cam("stock",V3{-.64f,.42f,1}*(.78f*span),{0,.029f,0},39);
        if(k==Sage) cam("spike",mark+V3{-.214f,.104f,.11f},mark,42);
        if(k==Strawflower) cam("disk",mark+V3{-.023f,.094f,.031f},mark,37);
        if(k==Grass) cam("awn",mark+V3{-.146f,.089f,.171f},mark,41);
        if(k==Caper) cam("runner",{.31f,.106f,1.43f},{.01f,-.385f,.317f},38);
    }
    V3 grow(Kind k,Rng& r,const Affine& f,Tint color=WHITE,bool study=false) {
        int index=study?0:r.index(forms[k].size());
        Sample sc=forms[k][index];
        Motion m;
        if(k!=Pot) m=wind(r,f,swing[k]);
        auto id=w.s.place(sc.mesh,f,INHERIT,color,m);
        counts[k]++;placements++;
        if(study) {
            Affine pose=f;
            pose.x.y=pose.z.y=0;
            auto contact=inverse(w.s.placementInstance(id).inv);
            inspect(k,pose,point(inverse(pose),point(contact,sc.detail)));
            if(report) std::fprintf(stderr,"wind %s %.5f Hz phase %.5f angle %.5f\n",
                                    names[k],m.hz,m.phase,m.angle);
        }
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
            auto breeze=wind(g,branch,.143f);
            auto id=w.s.place(vines.lateral[sample?0:g.index(vines.lateral.size())],branch,
                              INHERIT,tint(V3{.96f,.98f,.95f}*q),breeze);
            ++shoots;++placements;
            if((index%3==0&&reach>0&&(!study||index>0))||sample) {
                --reach;
                Affine hanging=toe*rotY(socket.yaw)*scale(g.range(.87f,1.14f));
                if(sample) hanging=toe*rotY(.044f);
                w.s.place(vines.bunch[sample?0:g.index(vines.bunch.size())],hanging,
                          INHERIT,WHITE,wind(g,hanging,.066f));
                ++fruitCount;++placements;
                if(sample) {
                    V3 p=point(hanging,{.017f,-.134f,.066f});
                    view("grapes-face",p+f.z*.38f,p,41);
                    view("grapes-oblique",p+f.x*.21f+f.z*.251f-f.y*.061f,p,47);
                    view("grapes-join",hanging.p+f.z*.158f-f.y*.051f,hanging.p-f.y*.036f,43);
                    view("grapes-detail",p+f.z*.152f-f.y*.035f,p,38);
                    V3 elbow=point(hanging,vines.shoulder);
                    view("shoulder",elbow+f.z*.084f+f.y*.109f,elbow,37);
                    view("axil",branch.p+f.z*.218f+f.x*.094f,branch.p+f.z*.033f,37);
                    auto pose=inverse(w.s.placementInstance(id).inv);
                    V3 u=point(pose,vines.leaf),a=point(pose,vines.tendril);
                    V3 n=point(pose,vines.node);
                    if(report) std::fprintf(stderr,"wind shoots %.5f Hz phase %.5f angle %.5f\n",
                                            breeze.hz,breeze.phase,breeze.angle);
                    view("shoots-face",branch.p+f.z*.589f+f.y*.47f,branch.p+f.z*.14f+f.y*.11f,46);
                    view("shoots-oblique",branch.p+f.x*.463f+f.y*.481f+f.z*.189f,
                         branch.p+f.z*.12f+f.y*.14f,41);
                    view("shoots-join",u+f.y*.291f+f.z*.091f,u,42);
                    view("shoots-detail",a+f.y*.163f+f.z*.061f,a,45);
                    view("node",n+f.y*.212f+f.z*.177f,mix(n,a,.36f),41);
                    view("spur-join",branch.p+f.z*.138f-f.x*.187f-f.y*.086f,
                         branch.p+f.z*.051f,35);
                    view("shoots-wind",branch.p+f.y*.582f+f.z*.721f,
                         point(branch,{0,.134f,.184f}),37);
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
            show("heel",{-.198f,.134f,.335f},{0,.044f,.019f},34);
            show("detail",tree.tie+V3{.239f,.023f,.027f},tree.tie,33);
            view("soil-face",f.p+V3{.137f,.769f,.591f},f.p,52);
            view("soil-oblique",f.p+V3{.539f,.337f,.716f},f.p,38);
            view("soil-join",f.p+V3{.24f,.148f,.64f},f.p+V3{.11f,.03f,.21f},37);
            view("soil-detail",f.p+V3{.256f,.216f,.408f},f.p+V3{.171f,.026f,.215f},43);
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
                auto middle=follow(3.11f,0).p;
                auto strip=tillage<186,43,true>(hoe,rows,[&](float x,float z){
                    return follow(x+3.11f,z).p-middle;
                });
                w.s.place(w.s.addMesh("understory.soil",std::move(strip)),translate(middle));
                ++placements;
                for(int k=0;k<N;k++) for(int j=0;j<M;j++) {
                    float d=.19f+j*.252f+garden.range(-.055f,.055f);
                    auto f=follow(d,(k-1)*.304f+garden.range(-.036f,.036f));
                    bool detail=rows==1&&k==2&&j==13;
                    if(garden.chance(.053f)&&!detail) continue;
                    auto pose=f*rotY(garden.range(-.71f,.78f))*scale(detail?1.f:garden.range(.596f,1.02f));
                    grow(Leek,garden,pose,WHITE,detail);
                    ++bedCount;
                }
                if(rows==1) {
                    auto p=follow(3,0).p;
                    view("beds",p+V3{-2.5f,2.81f,3},p,41);
                    view("drill",p+V3{2.65f,.46f,.68f},p+Z*.157f,26);
                    view("cut",p+V3{.39f,.164f,.74f},p+Z*.25f,35);
                }
            }
            for(int k=beds?4:0;k<count;k++) {
                bool study=rows==1&&k==10;
                if(!study&&g.chance(.036f)) continue;
                auto f=follow(offset+k*gap+g.range(-.137f,.119f),g.range(-.082f,.082f));
                float size=g.range(.771f,1);
                mound(hoe,f,1.06f);
                if(!study) f=f*rotY(g.range(-PI,PI))*scale({size,size*g.range(.86f,1.27f),size});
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
        V3 normal{};
        float seat=site.skin(x,z,y,&normal);
        if(x>54 && x<105 && z< -31 && z> -64 && seat+size*1.1f>82.9f-.54f*(z+63)) return false;
        if(fabsf(x+264)<12&&fabsf(z+170)<18&&seat+size*.97f>124.32f-.49f*hypotf(x+264,z+170)) return false;
        // Sample the actual contact plane. Roots can hold in a crack
        // beside an outcrop, but a stock cannot perch on an isolated
        // capstone. Keep the steepest, salt-washed faces bare.
        bool stone=seat-y>.021f;
        if(normal.y<=0) {
            float d=.068f*size;
            normal=normalize(V3{y-ground(x+d,z),d,y-ground(x,z+d)});
        }
        float maxLift=k==Mastic?.33f:k==Strawflower?.53f:.41f;
        if(!study && normal.y<(k==Mastic?.665f:k==Grass?.461f:.403f)) {++steep;return false;}
        if(!study && stone && seat-y>maxLift) {++cap;return false;}
        int region=z>1400?3:z>110&&fabsf(x)>224?2:
                   x>17&&x<160&&z< -19&&z> -150?1:0;
        if(!study && stone && k==Mastic) {
            float d=.088f*size;
            float p=site.skin(x+d,z,ground(x+d,z)),q=site.skin(x-d,z,ground(x-d,z));
            if(fabsf(p-seat)+fabsf(q-seat)>d*2.43f) {++cap;return false;}
        }
        float factor=stone&&k==Mastic?.78f:1;
        float yaw=study?0:g.unit()*TAU;
        float h=study?1:g.range(.78f,1.38f);
        if(sq(x+236)+sq(z+160)<sq(23)) {
            float along=.4f*(x+235.77f)+.916f*(z+160.19f);
            float crown=seat+(k==Grass?.83f:k==Mastic?1.37f:.53f)*h*size;
            if(along>-.86f && crown>105.13f-.68f*along) return false;
        }
        ++slopeSites[region];
        if(stone) {++onStone;++slopeStone[region];}
        V3 base{x,seat-(k==Grass?.004f:.012f)*size,z};
        auto f=translate(base)*rotY(yaw)*scale(V3{1,h,1}*(size*factor));
        // Sheaths fan out with the local grade. Leave the woody
        // leaders predominantly vertical on the scree.
        float adapt=(k==Grass?.89f:k==Strawflower?.73f:.41f)/fmaxf(.51f,normal.y);
        f.x.y-=dot(f.x,normal)*adapt;
        f.z.y-=dot(f.z,normal)*adapt;
        Tint c=k==Grass?tint({1,g.range(.71f,.983f),g.range(.61f,.981f)}):
                            tint({g.range(.716f,1),g.range(.78f,1),g.range(.892f,1)});
        if(study&&report) std::fprintf(stderr,"site %s %.3f %.3f %.3f bare %.3f\n",names[k],x,seat,z,y);
        grow(k,g,f,c,study);
        if(!study && !inspection[region] && stone && seat-y>.074f &&
           normal.y>.789f && seat>5 && k==Strawflower && size>.86f &&
           (region||x< -230) && (region!=1 || z> -46)) {
            inspection[region]=true;
            const char* title[]={"shale","cliff","coast","island"};
            std::string key=title[region];
            V3 toward=normalize(normal+X*.43f+Z*.86f);
            // The two maritime ledges are backed by overlapping shelves.
            // Look from the open end of the seam, under the mastic.
            V3 eye=toward*(1.36f*size),toe=toward*(.55f*size);
            if(region==2) {
                eye={-.6271f,.5579f,-.1136f};
                toe={-.3171f,.2979f,-.0436f};
            } else if(region==3) {
                eye={-.4807f,.7994f,-.4534f};
                toe={-.2307f,.4594f,-.3434f};
            }
            view(key,base+eye,base+Y*(.074f*size),39);
            view(key+"-join",base+toe,base,41);
            if(report) std::fprintf(stderr,"fissure %s %.4f %.4f %.4f bed %.4f normal %.4f %.4f %.4f\n",
                    title[region],x,seat,z,y,normal.x,normal.y,normal.z);
            site.avoid(base,size*.23f);
        }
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
        scatter(2,-782,106,-177,326,1601,5.81f,19,.48f,1.16f);
        scatter(3,185,85,751,346,1508,5.36f,18,.63f,1.1f);
        scatter(4,-1045,1480,-466,1920,953,6.37f,17,.46f,1.17f);
        scatter(5,-51,2030,995,2631,1248,7.95f,17,.51f,1.27f);
        scatter(21,-2101,168,-782,1356,1940,9.1f,13,.33f,1.22f);
        scatter(6,-318,-216,-192,68,968,3.68f,22,.34f,.94f);
        scatter(7,-212,-172,215,145,961,4.22f,19,.30f,.8f);
        scatter(8,-1,-149,160,-18,959,3.57f,24,.38f,1.11f);
        scatter(9,-173,-96,-79,-13,465,3.42f,22,.27f,.88f);
        scatter(10,-149,96,-80,135,229,3.74f,22,.23f,.92f);
        scatter(11,86,124,118,135,91,2.54f,19,.16f,.97f);
        scatter(12,-270,-170,-225,-137,197,2.38f,13,.086f,.81f);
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
        for(int i=0;i<391;i++) {
            float x=r.range(-251,-227),z=r.range(-158,-131);
            if(sinf(x*.93f+z*.67f)+.46f*sinf(z*1.31f)<.17f) continue;
            float height=r.range(.71f,1.77f);
            for(int j=0;j<11;j++) {
                float u=x+r.range(-.89f,.87f),v=z+r.range(-.48f,.52f);
                put(j==8?Strawflower:Grass,u,v,height*r.range(.53f,1.16f),r);
            }
        }
        if(report) {
            std::fprintf(stderr,"rock exclusions %d steep %d raised\n",steep,cap);
            for(int i=0;i<4;i++) std::fprintf(stderr,"survey %d roots %d raised %d\n",
                                             i,slopeSites[i],slopeStone[i]);
        }
    }
    void context() {
        view("study1",{12,46,466},{-42,-29,0},32.7f);
        view("study5",{-141,48,-75.5f},{-121,35.5f,-41},41.5f,5);
        view("study7",{-262,126.5f,-166},{-139,25,68},52,7);
        view("dry",{-235.77f,105.6f,-160.19f},{-235.1f,95.9f,-151},36,7);
        view("glint",{-233.45f,101.3f,-154.9f},{-238,96,-150},40,7);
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
