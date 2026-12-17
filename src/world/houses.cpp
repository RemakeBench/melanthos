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
constexpr Label stores="houses.stock";
constexpr Label arcade="houses.arcade";

Tint shade(Tint t,float amount) { return tint(untint(t)*amount); }
Affine at(float x,float y,float z) { return translate({x,y,z}); }
Affine leftSide(V3 p) { return {Z,Y,-X,p}; }
Affine rightSide(V3 p) { return {-Z,Y,X,p}; }
Affine back(V3 p) { return {-X,Y,-Z,p}; }
Affine turn(Affine f,V3 p) { return f*translate(p); }

// Stone silhouettes are dressed against five successive beds. Overlong
// stones in a rough bed sometimes split in two with packing at the break.
// The outer flats of a tread meet the neighbouring landing at exactly Y=1.
enum Kind { Rubble, Block, Flag, Tread, Kerb, Foot };
// One station function for facing stones, mortar, packing and headers.
// The margins of a bay stay plumb to receive the timber door jambs.
V3 rubbleBed(V3 q,float rake,float length) {
    float x=q.x,y=q.y/.59f,z=q.z;
    float seat=sinf(PI*y),stopped=saturate(10*std::min(x,length-x));
    q.y+=seat*(.029f*sinf(7.23f*x+rake)+.016f*cosf(12.13f*x-1.93f*rake)
                +.007f*sinf(27*x+3.77f*z+rake)+.024f*sinf(rake+4.74f*z));
    q.x+=stopped*(.023f*sinf(y*5.731f+3.23f*x+rake)+.011f*cosf(14*y+5*x-rake)
                   +.009f*sinf(26*y+7*x+rake)+.034f*(z-.21f));
    return q;
}
void rock(Mesh& m,Rng& g,Kind kind,V3 p,V3 size,Tint color,float rake=0,float span=1) {
    float damage=kind==Rubble?1.66f:kind==Block?1.46f:kind==Flag?1.26f:1.f;
    if(kind==Foot) damage=g.range(1.08f,1.92f);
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
    auto local=[&](V3 v){
        V3 q=p+(v+V3{.5f,0,.5f})*size;
        return kind==Foot?rubbleBed(q,rake,span):q;
    };
    const float heights[]={0,ry*.39f,ry*1.35f,.54f,1-ry*1.52f,1-ry*.47f,1};
    for(int j=0;j<=H;j++) {
        auto& upper=rings[j];
        float y=heights[j];
        int edge=std::min(j,H-j);
        for(int s=0;s<4;s++) {
            int prev=(s+3)%4,next=(s+1)%4;
            float trim=edge==0?1.f:(edge==1?.31f:.023f);
            if(kind==Foot) trim*=.61f;
            auto shift=[&](int side) {
                return .003f+trim*(.005f+loss[side]*.36f)+bias[side]*(y-.5f);
            };
            for(int i=0;i<N;i++) {
                float u=float(i)/(N-1),xt=s%2?bz:bx,zt=s%2?bx:bz;
                float a=-.5f+(shift(prev)+corner[prev]*(1+.25f*trim))*xt/.014f,
                      b=.5f-(shift(next)+corner[s]*(1+.25f*trim))*xt/.014f;
                float notch=saturate(1.22f-6*fabsf(pick[s]-u-(.5f-y)*.29f));
                float inset=shift(s)+trim*loss[s]*notch+g.range(-.0018f,.0018f)*
                            damage*(.21f+.79f*trim);
                if(kind==Rubble) inset+=.0028f*sinf(6.1f*(u-.36f*y+pick[s]))*sinf(PI*y);
                if(kind==Foot&&s%2==0)
                    inset+=.0037f*sinf(6.7f*(u-.36f*y+pick[s]))*sinf(PI*y);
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
                    if(dot(normals[a][b],q)>(kind==Foot?.965f:.61f)) sum+=normals[a][b];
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

// Recessed packing, wedged hearts and stones of unequal thickness.
// Each yard of bonded work includes both courses and its binding
// through-stones. The ends turn back into the adjacent wall.
Mesh bond(int n,int variant) {
    Mesh m;
    Rng g(townSeed+11274*n+3187*variant);
    float phase=g.range(0,TAU),length=.53f*n;
    int start=g.index(2);
    // A coarse bedding behind the dressed faces fills all the joints
    // to within a thumb's depth of the exterior arris. Small diagonal
    // chips are pressed into it where the stretchers leave a hollow.
    geo::block(m,{length*.5f,.296f,.187f},{length-.002f,.584f,.365f},
               MUD_BRICK,.003f,0xe6d6bc);
    Rng keys(110720+variant+31*n);
    float header=n>1&&keys.chance(.63f)?keys.range(.248f,.348f):0;
    if(header>0)
        rock(m,g,Foot,{0,0,-.014f},{header,.59f,.411f},0xb19c80,phase,length);
    // Dress the joints to a small recess below the neighbouring
    // arrises. The mortar swells locally around the wedged spalls.
    for(int side:{-1,1}) {
        int count=21*n;
        std::vector<V3> last(count+1);
        for(int j=0;j<=19;j++) {
            V3 previous{},diagonal{};
            for(int i=0;i<=count;i++) {
                float x=length*(i+.12f)/(count+.24f);
                float y=.005f+.58f*j/19;
                float z=.187f+side*(.189f+keys.range(-.004f,.004f)+
                    .0035f*cosf(24*x-31*y+phase));
                V3 p=rubbleBed({x,y,z},phase,length);
                if(i&&j) {
                    V3 a=diagonal,b=last[i],c=p,d=previous;
                    if(side<0) {std::swap(a,b);std::swap(c,d);}
                    m.quad(a,b,c,d,LIMESTONE,shade(0xbfa987,keys.range(.582f,.762f)));
                }
                diagonal=last[i]; last[i]=previous=p;
            }
        }
        for(float t=header+.044f;t<length-.064f;t+=keys.range(.03f,.17f)) {
            float z=.187f+side*keys.range(.185f,.191f);
            float y=.295f+keys.range(-.015f,.013f);
            V3 p=rubbleBed({t,y,z},phase,length);
            Tint tint=keys.chance(.476f)?0xbfa98a:0x917052;
            geo::ellipsoid(m,p,{keys.range(.012f,.048f),keys.range(.005f,.015f),
                        keys.range(.006f,.011f)},LIMESTONE,7,4,tint);
        }
    }
    for(int j=0;j<2;j++) {
        int count=n+(n>1&&j==start)-(header>0);
        float a=header;
        for(int k=0;k<count;k++) {
            float b=mix(header,length,k+1==count?1.f:(k+g.range(.78f,1.22f))/count);
            auto stone=[&](float a,float b,float low,float high) {
                float out=g.range(.012f,.032f),inner=g.range(.012f,.027f);
                float l=g.range(.404f,.917f);
                Tint c=tint({l,l*g.range(.86f,1.018f),l*g.range(.726f,.962f)});
                rock(m,g,Foot,{a,low,-inner},{b-a,high-low,.374f+out+inner},c,phase,length);
            };
            float y=.295f*j;
            if(b-a>.391f && g.chance(.594f)) {
                float lift=y+g.range(.094f,.205f);
                float x=mix(a,b,g.range(.405f,.654f));
                if(g.chance(.5f)) {
                    stone(a,x,y,lift);
                    stone(x,b,y,lift);
                    stone(a,b,lift,y+.295f);
                } else {
                    stone(a,b,y,lift);
                    stone(a,x,lift,y+.295f);
                    stone(x,b,lift,y+.295f);
                }
            } else stone(a,b,y,y+.295f);
            if(k+1<count) for(float sign:{-1,1}) {
                V3 p=rubbleBed({b,y+keys.range(.059f,.231f),.187f+sign*.189f},phase,length);
                geo::ashlar(m,p,{.021f,keys.range(.031f,.083f),.016f},LIMESTONE,
                      keys.next(),.003f,shade(0x947860,keys.range(.771f,1.126f)));
            }
            a=b;
        }
    }
    Mesh result;
    geo::append(result,m,scale({1/length,1/.59f,1/.374f}));
    return result;
}

// Saddle-shaped limestone coping with a weathered nose, undercut
// drip, drafted joint and embedded chinking. The ridge sheds to both
// faces of the wall. Each length has its own fall and damaged edge.
Mesh saddle(int n,int variant) {
    Rng r(townSeed+7821*n+47*variant);
    Mesh m;
    float start=0;
    for(int i=0;i<n;i++) {
        float finish=i+1==n?1.f:(i+r.range(.79f,1.23f))/n;
        float dent=r.range(.15f,.87f),rear=r.range(.14f,.92f);
        float lip=r.range(.964f,1.053f),rise=r.range(.901f,1.043f);
        float pitch=r.range(-.098f,.098f),shift=r.range(-.047f,.041f);
        Tint c=shade(0xecd9bc,r.range(.76f,1.f));
        using Row=std::array<V3,15>;
        Row last{};
        for(int j=0;j<=16;j++) {
            float t=j/16.f;
            bool end=!j||j==16;
            float x=mix(start+.003f/n,finish-.003f/n,t);
            float loss=saturate(1.f-8*fabsf(t-dent))*r.range(.035f,.34f);
            float chip=saturate(1.f-6*fabsf(t-rear))*r.range(.017f,.21f);
            float y=rise+pitch*(t-.5f)-(end?.094f:0)+r.range(-.015f,.012f);
            float a=1-lip+shift+r.range(-.005f,.004f)+chip*.212f;
            float b=lip+shift+r.range(-.003f,.004f)-loss*.154f;
            Row p{{{x,.013f,.113f},{x,.14f,.075f},{x,.014f,.047f},{x,.082f,a},
                  {x,y-.371f-chip,a},{x,y-.216f-chip*.54f,a+.033f},
                  {x,y-.117f,a+.133f},{x,y,.487f},
                  {x,y-.114f,b-.126f},{x,y-.223f-loss*.47f,b-.028f},
                  {x,y-.32f-loss,b},{x,.087f,b},{x,.013f,b-.038f},
                  {x,.141f,b-.062f},{x,.012f,b-.099f}}};
            if(j) for(int k=0;k<15;k++) {
                int q=(k+1)%15;
                m.quad(last[k],last[q],p[q],p[k],LIMESTONE,k==5||k==9?shade(c,.86f):c);
            }
            if(end) for(int k=0;k<15;k++) {
                V3 u=p[k],v=p[(k+1)%15]; if(!j) std::swap(u,v);
                m.tri({x,.371f,.49f},u,v,LIMESTONE,shade(c,.84f));
            }
            last=p;
        }
        if(i) geo::block(m,{start,.34f,.5f},{.057f/n,.751f,.819f},MUD_BRICK,.002f,0xb79877);
        start=finish;
    }
    return m;
}

// Powder settles in shallow hollows and smears along the traffic flow.
// Patch edges emerge from under the paving. Large chips collect against
// the sheltered edge, with crushed fines out in the lane.
Mesh gravel(int v) {
    Rng r(townSeed+6452*v);
    Mesh m;
    for(int j=0;j<5;j++) {
        float w=r.range(.143f,.339f),d=r.range(.064f,.183f);
        V3 c{r.range(w,1-w),0,r.range(d,.243f)};
        float slope=r.range(-.054f,.054f),phase=r.range(0,TAU);
        std::vector<V3> grid;
        for(int z=0;z<=9;z++) for(int x=0;x<=17;x++) {
            float u=1-x/8.5f,v=z/4.5f-1;
            float y=.010f-.017f*(u*u+v*v)+r.range(-.0027f,.0027f)+
                .0034f*sin(7*u+3*v+phase)*cosf(3*u-6*v+phase);
            grid.push_back(c+V3{w*u,y,d*v+slope*u});
        }
        geo::sheet(m,18,10,grid,.008f,SOIL,shade(0xe3c4a3,r.range(.8f,1.12f)));
    }
    for(int j=0;j<125;j++) {
        float x=r.range(.054f,.946f),z=r.range(.013f,.449f);
        float s=.003f+.018f*std::pow(r.unit(),2.f);
        if(j%11==0) {s*=2.1f;z=.047f+.31f*z;}
        V3 p{x,r.range(-.113f,.142f)*s,z};
        float roll=r.range(0,TAU),pitch=r.range(-.22f,.23f);
        V3 axis=V3{cosf(roll),pitch,sinf(roll)}*s*r.range(.61f,1.59f);
        V3 width=V3{-sinf(roll),0,cosf(roll)}*s;
        V3 top=p+Y*(s*r.range(.37f,.81f)),base=p-Y*s*.74f;
        Tint col=shade(j%4==1?0xb48764:0xb9a78f,r.range(.46f,1.33f));
        std::array<V3,7> lower,upper;
        for(int i=0;i<7;i++) {
            float t=i*TAU/7;
            V3 v=(axis*cosf(t)+width*sinf(t))*r.range(.821f,1.16f);
            lower[i]=p+v+Y*s*r.range(-.25f,.1f);
            upper[i]=mix(lower[i],top,r.range(.17f,.74f))+Y*(.183f*s);
        }
        for(int i=0;i<7;i++) {
            int k=(i+1)%7;
            m.tri(top,upper[k],upper[i],LIMESTONE,col);
            m.quad(lower[i],upper[i],upper[k],lower[k],LIMESTONE,col);
            m.tri(base,lower[i],lower[k],LIMESTONE,col);
        }
    }
    return m;
}

Mesh yard(int variant) {
    Mesh m;
    Rng r(townSeed+883*variant);
    // The line of traffic between stair and gate. Fresh sand catches
    // on the high rims of worn patches and in the footprint hollows.
    for(int i=0;i<15;i++) {
        float a=r.range(.111f,.89f),b=r.range(-.382f,.393f);
        float w=r.range(.083f,.244f),d=r.range(.046f,.184f);
        float phase=r.range(0,TAU);
        std::vector<V3> grid;
        for(int j=0;j<=10;j++) for(int k=0;k<=16;k++) {
            float u=k*.125f-1,v=1-.2f*j;
            float depth=u*u+v*v;
            float y=.0022f-.0056f*depth+.0029f*sinf(14*u+7*v+phase)*cosf(v*5+phase)
                    +.0026f*sinf(5*u+phase)+r.range(-.0022f,.0022f);
            grid.push_back({a+u*w,y,b+v*d+.012f*sinf(6*u+phase)});
        }
        geo::sheet(m,17,11,grid,.007f,SOIL,shade(i%3?0xf1d1a8:0xfff9ea,r.range(.69f,1.053f)));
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
            float lip=r.range(.012f,.025f)+.018f*saturate(1-u);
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

// Siena rewash at the damp margin. The lower arris takes the form
// of the masonry, with ragged islands of the old layer left visible.
Mesh skirting(int v) {
    Mesh m;
    Rng r(townSeed+152*v);
    std::vector<V3> grid;
    std::array<float,69> edge{};
    float phase=r.range(0,TAU),phase2=r.range(0,TAU);
    float centre=r.range(.19f,.82f);
    for(int i=0;i<69;i++) {
        float x=i/68.f;
        edge[i]=.326f+.027f*sinf(17*x+phase)+.011f*sinf(46*x+phase2)+r.range(-.009f,.009f)
            -saturate(1.f-fabsf(x-centre)*5.f)*(.121f+.031f*sinf(x*99)+r.range(-.01f,.063f));
    }
    for(int j=0;j<=6;j++) for(int i=0;i<69;i++) {
        float x=i/68.f,y=mix(.018f,edge[i],j*.16666667f);
        float a=.0048f+.0013f*sinf(17*x-14*y+phase2)+r.range(-.0008f,.0008f);
        if(j==6) a*=r.range(.031f,.62f);
        if(j==5) a+=r.range(.0002f,.0032f);
        if(j==3||j==4) a-=.0061f*saturate(1.f-fabsf(x-centre)*7.f);
        grid.push_back({x,y,a});
    }
    geo::sheet(m,69,7,grid,.009f,PLASTER);
    return m;
}

// A load crack fans out into friable brick at the head of the jamb.
// The backing fills this piece of the wall. Follow its split up through
// the old skin, an irregular chase, a feathered margin of newer lime and
// the deeper, narrow fissure down the middle. All exposed edges return.
Mesh repair(unsigned pattern,Mat groundCoat) {
    Mesh m;
    Rng r(townSeed^pattern*1993);
    using Row=std::array<V3,14>;
    Row prev{};
    float drift=r.range(.15f,.31f),phase=r.range(0,TAU);
    constexpr int n=107;
    float bend=0;
    // The new coat has pulled away from a timber key and two broken
    // edges of the older stone packing. Project the head of the lath
    // between two beds and lock it at the surviving lintel return.
    for(int j=0;j<3;j++) {
        float y=.069f+j*.122f;
        geo::ashlar(m,{.264f,y,-.114f},{.471f,.119f,.182f},LIMESTONE,
                    1133+pattern+29*j,.005f,j==1?0xbfb39f:0xb7a183);
    }
    // Return the mud bed over the stone, furrow the surface before
    // pressing the slats in and build up the shoulders against them.
    // The washed-out middle of each slot exposes only part of its slat.
    Rng rough(837246+pattern*87);
    auto band=[&](float x,float y) {
        return y+.015f*x+.003f*sinf(28*x+phase+41*y);
    };
    auto daub=[&](float x,float y) {
        float v=.073f+drift*y/.548f;
        float d=x-v;
        float u=sinf(54*x+phase)*sinf(47*y-3*x);
        float z=-.0176f+.0031f*u+.0022f*sinf(x*97+32*y+phase)
                +.0017f*sinf(184*x+35*y)*sinf(y*143+2*x);
        for(float b:{.156f,.219f}) {
            float t=(y-band(x,b))*45;
            z+=.0076f*expf(-t*t)*saturate((fabsf(d)-.004f)*32);
        }
        return std::min(-.0042f,z+.0062f*saturate(24*fabsf(d)));
    };
    constexpr int nx=36,ny=44;
    std::array<V3,nx> under{};
    for(int j=0;j<=ny;j++) {
        std::array<V3,nx> row{};
        for(int i=0;i<nx;i++) {
            float x=.019f+.368f*(i+rough.range(-.25f,.25f))/(nx-1);
            float y=.033f+.321f*(j+rough.range(-.32f,.32f))/ny;
            row[i]={x,y,daub(x,y)+rough.range(-.0012f,.0012f)};
            if(i&&j) {
                auto col=shade(0xecc69b,rough.range(.951f,1.021f));
                auto gradient=[&](V3 v) {
                    constexpr float d=.0015f;
                    float x=daub(v.x-d,v.y)-daub(v.x+d,v.y);
                    float y=daub(v.x,v.y-d)-daub(v.x,v.y+d);
                    return normalize(V3{x,y,2*d});
                };
                V3 a=under[i-1],b=under[i],c=row[i],d=row[i-1];
                V3 na=gradient(a),nb=gradient(b),nc=gradient(c),nd=gradient(d);
                m.smooth(a,b,c,na,nb,nc,MUD_BRICK,col);
                m.smooth(a,c,d,na,nc,nd,MUD_BRICK,col);
            }
        }
        under=row;
    }
    for(float y:{.156f,.219f}) {
        V3 a{.031f,y,-.026f};
        for(int j=1;j<=18;j++) {
            float x=.031f+.021f*j;
            float u=saturate((fabsf(x-.073f-drift*y/.548f)-.018f)*28);
            V3 b{x,band(x,y),-.0261f-.0051f*u+.0007f*sinf(x*96)};
            geo::beam(m,a-X*.002f,b+X*.002f,.028f,rough.range(.019f,.023f),
                      WOOD,.0018f,shade(0xdea96b,rough.range(.91f,1.08f)));
            a=b;
        }
        float x=.073f+drift*y/.548f;
        float cy=band(x,y);
        geo::post(m,{x,cy,-.079f},{x,cy,-.0098f},.0039f,.0034f,DARK_WOOD,9);
        geo::ellipsoid(m,{x,cy,-.010f},{.0048f,.0044f,.0023f},DARK_WOOD,9,4);
    }
    // Narrow straw and tile inclusions penetrate the same displaced
    // bed. Leave powdered lime and undercoat at the edges of the loss.
    for(int j=0;j<135;j++) {
        float y=rough.range(.094f,.299f);
        float x=.073f+drift*y/.548f+rough.range(-.053f,.062f);
        float z=daub(x,y);
        V3 v{x,y,z-.00265f};
        if(j%3) {
            V3 u=normalize(V3{rough.range(-1.f,1.f),rough.range(-1.f,1.f),0});
            V3 t=v+u*rough.range(.007f,.019f);
            t.z=std::min(-.005f,daub(t.x,t.y)+.0014f);
            geo::post(m,v-Z*.002f,t,.0013f,.00053f,ROPE,7,0,shade(0xe9c985,rough.range(.69f,1.18f)));
        } else {
            float l=rough.range(.0029f,.0086f);
            geo::ellipsoid(m,v,{l,l*rough.range(.32f,.8f),l*.87f},
                j%4?LIMESTONE:TERRACOTTA,10,6,shade(0xddc79e,rough.range(.49f,.876f)));
        }
    }
    // Old lime on the room side. A recent patch sits over the far
    // ends of the keys, with a small sunk margin and dragged lip.
    for(int j=0;j<3;j++) {
        V3 c{.198f+.054f*j,.151f+.057f*j,-thick-.0052f-j*.0012f};
        V3 first{},last{};
        for(int i=0;i<=71;i++) {
            float a=TAU*i/71;
            float radius=1+.105f*sinf(a*8+phase)+rough.range(-.072f,.075f);
            V3 p=c+V3{(.112f*cosf(a)+.04f*sinf(a))*radius,.067f*sinf(a)*radius,
                        .0024f+.0014f*sinf(a*3+phase)+.001f*sinf(a*19)};
            if(!i) first=p;
            if(i==71) p=first;
            if(i) {
                m.tri(c,p,last,PLASTER,j==1?0xe2d3b5:0xf0eddb);
                m.quad(last,p,p+Z*.009f,last+Z*.009f,PLASTER,0xccbd9e);
            }
            last=p;
        }
    }
    std::array<Row,n+1> surface{};
    for(int i=0;i<=n;i++) {
        float t=float(i)/n,y=t*.548f;
        float inset=saturate(14*std::min(t,1-t));
        bend=clamp(.89f*bend+r.range(-.0026f,.0026f),-.011f,.011f);
        float u=.073f+drift*t+.015f*sinf(19*t+phase)+.005f*sinf(43*t)+bend;
        float crack=.00041f+.0021f*(1-t)*r.range(.5f,1.02f);
        float gape=saturate(1.29f-4.92f*fabsf(t-.35f)+.116f*sinf(t*47+phase));
        float wound=gape*(.134f+.021f*sinf(t*23)+r.range(.001f,.009f));
        crack+=wound*(.385f+.043f*cosf(t*63));
        float marginL=r.range(.047f,.063f)+.034f*sinf(15*t+phase)+.02f;
        float marginR=r.range(.091f,.119f)+.065f*sinf(10*t+phase);
        float l=std::max(.003f,u-marginL),h=std::min(.512f,u+marginR+wound);
        l=std::max(.002f,std::min(l,u-crack-.052f));
        h=std::min(.509f,std::max(h,u+crack+.041f));
        float a=std::max(l+.008f,u-crack-.031f+.007f*sinf(phase+35*t));
        float b=std::min(h-.008f,u+crack+.022f+.009f*cosf(phase-39*t));
        Row row{{{0,y,0},{l,y,0},{mix(l,a,.55f),y,.0014f*inset},
             {a,y,.0022f*inset},{mix(a,u-crack,.744f),y,.0023f*inset},
             {u-crack,y,-.0032f*inset},{u-crack*.88f,y,-.031f*inset},
             {u+crack*.77f,y,-.036f*inset},{u+crack,y,-.0037f*inset},
             {mix(b,u+crack,.713f),y,.001f*inset},{b,y,.0017f*inset},
             {mix(h,b,.39f),y,.00103f*inset},{h,y,0},{.52f,y,0}}};
        // The trowel was drawn away from the lintel at a slant.
        // Displace in both directions along the tool marks and blend
        // the ridge into the original wash at the head of the split.
        for(int j=1;j<=12;j++) {
            float d=row[j].x-u;
            row[j].y+=inset*(.005f*sinf(11*d+phase+7*t)+r.range(-.0011f,.0011f));
            if(j<5 || j>8) {
                float strength=(1-t)*inset*saturate(1-6*fabsf(d));
                float mark=.0008f*sinf(83*d-31*t+phase)+.00052f*sinf(143*d+18*t);
                row[j].z+=mark*strength;
            }
        }
        surface[i]=row;
        if(i) {
            if(i==n) m.quad(row.front(),row.back(),row.back()-Z*thick,row.front()-Z*thick,PLASTER);
            for(int j:{0,13}) {
                V3 a=prev[j],b=row[j]; if(j) std::swap(a,b);
                m.quad(a,b,b-Z*thick,a-Z*thick,PLASTER);
            }
            m.quad(prev[13]-Z*thick,prev[0]-Z*thick,row[0]-Z*thick,row[13]-Z*thick,groundCoat);
        } else m.quad(row[0],row[0]-Z*thick,row[13]-Z*thick,row[13],PLASTER);
        prev=row;
    }
    for(int i=0;i<n;i++) for(int j=0;j<13;j++) {
        Tint c=j==0||j==12?WHITE:j==1||j==11?0xf5f2ec:j==2||j==10?0xe6e1d5:
            j==3||j==9?0xedece3:j==4||j==8?0xb7a67f:0x826f5a;
        V3 a=surface[i][j],b=surface[i][j+1],d=surface[i+1][j],e=surface[i+1][j+1];
        if(j==6) {
            m.quad(a,b,e,d,MUD_BRICK,c);
            continue;
        }
        auto normal=[&](int k,int l) {
            if(l==0||l==13) return Z;
            if(j==5||j==7) {
                auto dx=surface[k][j+1]-surface[k][j];
                auto dy=surface[std::min(k+2,n)][l]-surface[std::max(k-2,0)][l];
                return normalize(cross(dx,dy));
            }
            V3 dx=surface[k][l==5?5:l+1]-surface[k][l==8?8:l-1];
            V3 dy=surface[std::min(k+1,n)][l]-surface[std::max(k-1,0)][l];
            return normalize(cross(dx,dy));
        };
        V3 na=normal(i,j),nb=normal(i,j+1),nd=normal(i+1,j),ne=normal(i+1,j+1);
        Mat coat=(j<2||j>10)?groundCoat:PLASTER;
        m.smooth(a,b,e,na,nb,ne,coat,c);
        m.smooth(a,e,d,na,ne,nd,coat,c);
    }
    return m;
}

// Runoff at the projecting side of a sill strips the upper wash
// back to the coarser coat. The thin tongue becomes discontinuous
// below the drip, with a few lifted curls against the backing.
Mesh runoff(int style) {
    Rng r(139708+style);
    Mesh m;
    for(int k=0;k<12;k++) {
        float cx=k?r.range(-.31f,.31f):0,depth=k?r.range(.16f,.88f):.279f;
        float w=k?r.range(.012f,.063f):.176f,h=k?r.range(.03f,.136f):.272f;
        float phase=r.range(0,TAU);
        float lip=k?.0047f+k*.00031f:.004f;
        constexpr int n=49;
        std::array<V3,n> outside,inside;
        for(int i=0;i<n;i++) {
            float u=i*TAU/n;
            float radius=(1+.21f*sinf(5*u+phase)+.15f*cosf(9*u)) *r.range(.847f,1.096f);
            V3 v{w*cosf(u)*radius,h*sinf(u)*radius,0};
            V3 p{cx,-depth,.0f};
            outside[i]=p+v;
            outside[i].y=std::min(outside[i].y,.002f);
            inside[i]=p+v*r.range(.79f,.942f)+Z*(lip+r.range(-.0007f,.001f));
            inside[i].y=std::min(inside[i].y,.001f);
        }
        V3 centre{cx,-depth,lip+.001f};
        auto col=shade(k%3?0xcda986:0x966849,r.range(.67f,1.f));
        for(int i=0;i<n;i++) {
            int j=(i+1)%n;
            auto a=outside[i],b=outside[j];
            a.z=b.z=-.001f;
            m.quad(a,b,inside[j],inside[i],PLASTER,0xe5c89f);
            m.tri(centre,inside[i],inside[j],PLASTER,col);
            m.tri({cx,-depth,-.001f},b,a,PLASTER,col);
        }
    }
    return m;
}

struct Hole {
    float x,bottom,w,h;
    Label name;
    float left=0,right=0;
    bool single=false;
    bool unlit=false;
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
    int trained=0,porches=0,benches=0,kitchens=0,decks=0,tracery=0;
    int returns=0,lights=0,offset=0,slopes=0,screens=0;
    int endfall=0,rooms=0,frontages=0,recessed=0,porchRoof=0;
    int lotNo=0,pairs=0;
    std::vector<Anchor> newTrees;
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
            auto id=t==border?mesh(443000+100*n+pattern,[&]{return saddle(n,pattern);}):
                mesh(300000+1000*k+100*n+pattern,[&] {return stones(k,n,pattern);});
            place(t,id,turn(f,{a,0,0})*scale({b-a,h,d}),shade(c,r.range(.91f,1.f)));
            a=b;
        }
    }
    // Local X along the wall, origin at the outside lower left arris.
    void masonry(Rng& r,Label t,Affine f,float l,float h,float d,Kind k=Rubble,Tint c=WHITE) {
        if(l<.03f||h<.04f) return;
        bool base=t==stone;
        block(t,f,{.5f*l,.5f*h,-.5f*d},{l-.009f,h+(base?.006f:-.004f),d-(base?.098f:.049f)},
              MUD_BRICK,base?0x998675:0x928877,.003f);
        int rows=std::max(1,int(roundf(h/(k==Rubble?.264f:.344f))));
        if(base) {
            // The survey gives each course its own projected count
            // and station offsets. Pool all the cuts to choose one
            // interlocked bond, allowing short repairs by the jambs.
            unsigned seed=0;
            int total=0;
            for(int i=1;i<=rows;i++) {
                if(i<rows) seed^=r.next();
                int count=std::max(1,int(roundf(l*r.range(.86f,1.13f)/.523f)));
                total+=count;
                int sections=(count+4)/5;
                for(int j=0;j<sections;j++) {
                    if(j+1<sections) seed^=r.next();
                    seed^=r.next(); seed^=r.next();
                }
            }
            Rng stonework(seed);
            int count=std::max(1,int(roundf(float(total)/rows)));
            int sections=(count+4)/5;
            float a=0;
            for(int i=0;i<sections;i++) {
                int n=count/sections+(i<count%sections);
                float b=i+1==sections?l:(i+1)*l/sections+stonework.range(-.217f,.222f);
                int v=stonework.index(11);
                auto id=mesh(421000+n*100+v,[&]{return bond(n,v);});
                place(t,id,turn(f,{a,0,-d})*scale({b-a,h,d}),shade(c,stonework.range(.78f,1.f)));
                a=b;
            }
            return;
        }
        float a=0;
        for(int i=1;i<=rows;i++) {
            float b=i==rows?h:h*(i+r.range(-.14f,.14f))/rows;
            course(r,t,turn(f,{0,a,-d}),k,l,b-a,d,shade(c,mix(.78f,1,b/h)));
            a=b;
        }
    }
    void cap(Rng& r,Affine f,float l,float y,float d=thick) {
        block(border,f,{.5f*l,y+.021f,-.5f*d},{l,.064f,d+.016f},MUD_BRICK,0xc1ac8a);
        course(r,border,turn(f,{0,y+.038f,-d-.037f}),Kerb,l,.134f,d+.074f,0xdfcebf);
    }
    void wall(Rng&,Affine,float,float,Finish,float,std::vector<Hole>,Tint,
              float openLeft=0,float openRight=0,bool screen=false);
    void pintles(Affine,const Hole&);
    void shadeVine(Rng&,Affine,float,float,int);
    void scatter(Rng& r,Affine f,float span,float chance=.92f,float opening=-1,float depth=1) {
        int n=std::max(1,int(roundf(span/1.16f)));
        for(int i=0;i<n;i++) if(r.chance(chance)) {
            int variant=r.index(34);
            auto id=mesh(410000+variant,[&]{return gravel(variant);});
            auto size=scale({span/n,r.range(.67f,1.31f),std::min(depth*2.02f,r.range(.54f,1.31f))});
            if(opening+.192f>i*span/n && opening-.192f<(i+1)*span/n) continue;
            place(heap,id,turn(f,{i*span/n,0,0})*size);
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

// House the socket flange in a narrow shoe before fitting the leaf.
// The outer tongue turns back into the end grain of the jamb. On the
// opposite face, two dogs restrain each iron strap across the split
// between the stile and its first board. The collar turns with the leaf.
void Town::pintles(Affine base,const Hole& hole) {
    bool win=hole.bottom>0;
    float w=hole.w,h=hole.h;
    float low=clamp(.045f*h,.047f,.092f),high=h-clamp(.079f*h,.067f,.2f);
    float half=w*.5f-clamp(w*.095f,.044f,.178f);
    float k=win?.75f:1.f,face=win?1.f:-1.f;
    auto seat=mesh(452001,[]{
        Mesh m;
        // The anchoring plate ends in the two feathers driven below
        // the surface of the stone or into the lintel above.
        geo::slab(m,{-.043f,.0021f,.027f},{.047f,.0021f,.024f},
            {.056f,.0021f,-.023f},{-.048f,.0021f,-.028f},.006f,IRON,.0012f);
        for(float x:{-.037f,.038f}) {
            geo::post(m,{x,-.033f,0},{x,.003f,0},.0027f,.0041f,IRON,8,.0005f);
            geo::ellipsoid(m,{x,.0022f,0},{.0067f,.0023f,.0066f},BRONZE,12,5,0xc5916a);
        }
        geo::lathe(m,{},{{.003f,.029f},{.005f,.0288f},{.0062f,.0273f},
             {.0067f,.024f},{.0062f,.022f},{.003f,.022f}},BRONZE,21,0xd29a71);
        geo::lathe(m,{},{{.0092f,.018f},{.0102f,.0191f},{.0136f,.0191f},
             {.014f,.0181f},{.014f,.012f},{.0092f,.012f}},IRON,24,0xc19a63);
        return m;
    });
    auto band=mesh(452002,[]{
        Mesh m;
        geo::lathe(m,{},{{.022f,.02f},{.026f,.0216f},{.03f,.0207f},
            {.031f,.0191f},{.032f,.0197f},{.034f,.0211f},{.035f,.0207f},
            {.037f,.018f},{.022f,.018f}},BRONZE,20,0xc58962);
        geo::lathe(m,{},{{.066f,.019f},{.068f,.021f},{.071f,.0207f},
            {.073f,.019f},{.066f,.018f}},BRONZE,20,0xc58962);
        // The strap sits on a thin hardwood packer against the stile.
        // Turn the end of each dog over the small washer on its head.
        geo::slab(m,{.013f,.015f,-.008f},{.137f,.026f,-.008f},
             {.135f,.071f,-.008f},{.013f,.078f,-.008f},.015f,WOOD,.002f,0x89593e);
        for(float x:{.043f,.111f}) {
            geo::post(m,{x,.049f,-.057f},{x,.049f,.003f},.0039f,.0042f,IRON,9,.0005f);
            geo::post(m,{x,.049f,-.004f},{x,.049f,.0004f},.012f,.011f,BRONZE,14,.001f);
            geo::ellipsoid(m,{x,.049f,.002f},{.007f,.007f,.0035f},IRON,9,6);
        }
        return m;
    });
    for(int side:{1,-1}) {
        if(side<0&&hole.single) continue;
        ++pairs;
        float angle=side>0?hole.left:hole.right;
        float x=side*(-half+(win?.0235f:.033f));
        float z=win?-.034f:-thick+.047f;
        for(int s:{1,-1}) {
            auto pivot=turn(base,{x,s>0?low:high,z});
            place(hole.name,seat,pivot*scale({side*k,float(s),k}));
            auto leaf=pivot*rotY(-face*angle*side)*scale({side*k,float(s),face*k});
            place(hole.name,band,leaf);
        }
    }
    // All six assembly studies use actual operating positions. Keep
    // the views close to the hardware and on its exposed side.
    if(lotNo<1||(win?hole.w!=.894f:hole.w!=1.11f)) return;
    auto a=hole.left;
    if((a>.01f&&a<.46f)||(a>.79f&&a<1.18f)||a>1.397f) return;
    std::string tag=win?"light":"upperdoor";
    tag+=a<.01f?"-shut":a<.8f?"-ajar":"-wide";
    if(views[tag]) return;
    views[tag]=lotNo;
    float x=-half+(win?.0235f:.033f),z=win?-.034f:-thick+.047f;
    if(audit) std::fprintf(stderr,"hinge %s lot %d angle %.6f axis %.5f %.5f %.5f %.5f\n",
        tag.c_str(),lotNo,a,x,z,low,high);
    view(tag+"-face",base,{.021f,h*.49f,win?1.36f:1.11f},{0,h*.48f,-.065f},win?54:96);
    view(tag+"-inside",base,{.316f,h*.482f,win?-1.598f:-2.244f},
         {-.077f,h*.534f,-.189f},win?49:71);
    for(int s:{1,-1}) {
        auto axis=turn(base,{x,s>0?low:high,z})*scale({1,float(s),face});
        auto exposed=axis*rotY(-a);
        // Look first at the complete hanging, then along the face of
        // the strap into the clearance under the lintel or above the sill.
        view(tag+(s>0?"-sill":"-lintel"),axis,{.176f,.17f,.343f},{.016f,.058f,0},47);
        view(tag+(s>0?"-foot":"-head"),exposed,
              a<.8f?V3{.169f,.079f,.132f}:V3{.223f,.069f,.042f},
              {.034f,.042f,0},34);
        view(tag+(s>0?"-low":"-high"),exposed,
             a<.8f?V3{.049f,.025f,.104f}:V3{.149f,.041f,.029f},{0,.035f,0},33);
        view(tag+(s>0?"-socket":"-shoe"),axis,
             {.131f,.0065f,-.003f},{0,.0058f,0},18);
        view(tag+(s>0?"-heel":"-crown"),exposed,
             a<.8f?V3{.06f,.013f,.103f}:V3{.154f,.012f,.037f},{0,.013f,0},21);
    }
}

// A hole cuts through the backing as well as the surface coat. Carry
// the corner coats to the jamb locally, with no false joints above the
// head or below a sill. A fitted stone base underlies the mudbrick.
void Town::wall(Rng& r,Affine f,float l,float h,Finish wash,float base,
                std::vector<Hole> holes,Tint wood,float openLeft,float openRight,bool screen) {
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
    float scar=0,extent=0;
    int damage=0;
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
        float y=base;
        if(base>.01f) {
            // A rammed earth fillet along the interior face closes the
            // bedding joint and protects the lime from sweeping.
            block(sill,f,{(a+b)*.5f,.061f,-thick-.007f},
                {b-a,.143f,.058f},MUD_BRICK,0xd4bf98,.013f);
            y-=.007f;
        }
        if(openLeft>a && openRight<b && openRight>openLeft) {
            // The masonry continues beneath an open selling window.
            // The worktop bears on the last 8 cm of the earth lift.
            lime(a,openLeft,y,top,ends&1);
            lime(openRight,b,y,top,ends&2);
            lime(openLeft,openRight,y,screen?1.237f:.772f,0);
            if(screen) lime(openLeft,openRight,2.172f,top,0);
        } else if(scar>0 && b-a>.312f) {
            float height=std::min(.548f,top-scar-.011f),w=std::min(b-a-.037f,extent);
            lime(a,b,y,scar,ends);
            lime(a+w,b,scar,scar+height,ends);
            lime(a,b,scar+height,top,ends);
            auto id=mesh(340000+damage+32*int(wash.mat),[&] {return repair(damage,wash.mat);});
            auto g=turn(f,{a,scar,0})*scale({w/.52f,height/.548f,1});
            place(patch,id,g,wash.tint);
            if(lotNo==117&&holes.size()==1&&holes[0].w==1.187f) {
                Rng movement(townSeed^(damage*1993));
                float drift=movement.range(.15f,.31f);
                float x=.073f+drift*.35f;
                auto v=turn(g,{x,.192f,0});
                view("key-inside",v,{-.421f,.008f,-1.227f},{.006f,.032f,-thick},46);
                view("key-back",v,{.234f,.223f,-.677f},{.03f,.009f,-thick},41);
                view("key-face",v,{-.004f,.007f,.229f},{.006f,0,-.012f},53);
                view("key-oblique",v,{.099f,.043f,.136f},{-.006f,.008f,-.01f},47);
                view("key-join",v,{-.077f,-.04f,.076f},{.005f,.034f,-.011f},36);
                view("key-detail",v,{.043f,-.054f,.082f},{-.011f,-.023f,-.011f},38);
                if(audit) std::fprintf(stderr,"scar lot 117 pattern %d width %.5f height %.5f\n",
                                      damage,w,height);
            }
        } else lime(a,b,y,top,ends);
        if(base>.36f&&b-a>.812f&&top>base+.426f&&
           wash.tint%5<=1&&openLeft==0) {
            int v=int(fabsf(311*f.p.x+82*f.p.z+923*a))%23;
            float length=b-a-.036f;
            Tint coat=wash.tint%3==1?0xca8755:wash.tint%3==2?0xd59d6d:0xb88164;
            auto id=mesh(423000+v,[&]{return skirting(v);});
            place(mortar,id,turn(f,{a+.018f,base,0})*scale({length,1,1}),coat);
        }
        scar=0;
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
        pintles(pos,hole);
        if(hole.bottom>0) {
            kit.window(pos,hole.name,o);
            // Seat on the flat inner sill, clear of both the rail stop
            // and the outward shutter swing. The flame faces the lane.
            if(hole.left>0&&!hole.unlit) anchor(pos,"lamp-window",{0,clamp(.045f*hole.h,.047f,.092f),-.239f});
        }
        else {
            kit.door(pos,hole.name,o);
            if(hole.name==sill&&hole.w>1.18f&&hole.w<1.19f) {
                // An inlet of worn flags level with the inner lip.
                // The inward leaf sweeps above the flags, then the
                // paving falls away before the occupied end of the bay.
                auto flag=mesh(446001,[]{
                    Mesh m;
                    for(int j=0;j<3;j++) {
                        float left=-.582f+j*.388f;
                        geo::ashlar(m,{left+.192f,.041f,-.594f},{.383f,.094f,.466f},
                                    LIMESTONE,8178+j,.008f,0xcbbaa4);
                        geo::slab(m,{left,.084f,-.826f},{left+.382f,.084f,-.826f},
                           {left+.382f,.006f,-1.215f},{left,.006f,-1.215f},.092f,
                           LIMESTONE,.005f,0xc7ad8a);
                    }
                    return m;
                });
                place(sill,flag,pos);
            }
        }
        if(r.chance(.56f) && b+.39f<l && t+.235f<h) {
            damage=r.index(24);
            scar=t-r.range(.002f,.017f);
            extent=.52f*r.range(.73f,1.35f);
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
    Rng wear(townSeed+int(195*width+17*run+125*f.p.y));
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
        if(publicWay && going>.214f && wear.chance(.64f)) {
            float w=wear.range(.495f,1.166f);
            int v=wear.index(34);
            auto id=mesh(410000+v,[&]{return gravel(v);});
            place(heap,id,turn(start,{wear.range(side,width-w-side),-.003f,.013f})*
                  scale({w,.51f,going*1.51f}));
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
    Rng patching(townSeed+int(120.f*(width+f.p.y)));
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
        } else if(!paved) {
            // Embedded short kerbs and lower runnels. In stretches
            // where the cartway has eroded into the kerb the edge was
            // lifted on packing or reset with a different sized stone.
            float band=(end-z)*.36f;
            float kerbZ=k?end-band:z;
            float gutterZ=k?z:z+band;
            course(r,t,turn(f,{0,-edge-.016f,gutterZ}),Flag,width,edge,end-z-band,0xb3a28d);
            float x=0;
            while(x<width-.001f) {
                float stop=std::min(width,x+patching.range(.71f,3.87f));
                if(stop>width-.52f) stop=width;
                float h=patching.chance(.18f)?-.004f:patching.range(.008f,.031f);
                course(patching,t,turn(f,{x,-.117f,kerbZ}),Kerb,stop-x,.117f+h,
                       band,shade(0xdcc7b3,patching.range(.67f,1.086f)));
                x=stop;
            }
        } else course(r,t,turn(f,{0,-edge,z}),Flag,width,edge,end-z,0xeee6d8);
        z=end;
    }
    if(t==paving||t==roadside) {
        scatter(r,turn(f,{0,-.001f,.019f}),width,.93f);
        scatter(r,f*back({width,.001f,depth-.002f}),width,.85f);
        int trails=paved?3:2;
        for(int i=0;i<trails;i++) {
            float centre=(i+1.f)/(trails+1);
            float x=0;
            while(x<width-.481f) {
                float w=std::min(width-x,patching.range(.483f,1.828f));
                if(patching.chance(paved?.54f:.84f)) {
                    int v=patching.index(34);
                    auto id=mesh(410000+v,[&]{return gravel(v);});
                    float side=(centre+patching.range(-.106f,.106f))*depth;
                    place(heap,id,turn(f,{x,patching.range(-.0038f,-.0006f),side-.168f})*
                        scale({w,patching.range(.34f,.59f),patching.range(.68f,1.19f)}));
                }
                x+=w;
            }
        }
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
        // A road is level along its centreline, but the terrain falls
        // to the south across the cart tracks. Carry that crossfall
        // into the fill and lose it gradually before the first flags.
        V3 shoulder=point(f,{2.85f,0,0});
        float camber=(ground(shoulder.x,shoulder.z)-17.5f)/1.25f;
        auto slope=[&](float u,float t) {return u*camber*(1-t);};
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
                float rise=.34f*t+rough+slope(u,t);
                float y=std::max(rise,bed+.003f*std::min(1.f,t*18));
                if(i==32&&j%3==0) path.points.push_back(p+Y*y);
                grid.push_back({1.6f+u,y,t*run});
            }
        }
        Mesh m;
        geo::sheet(m,nx,nz,grid,.047f,SOIL,0xffecd4);
        // A thicker subgrade reaches the original bed beneath the
        // cambered top. Keep the two meshes overlapped at the joint.
        std::vector<V3> earth;
        for(int j=0;j<=7;j++) for(int i=0;i<=8;i++) {
            float u=(4-i)*.4f,t=j/7.f;
            earth.push_back({1.6f+u,.34f*t+slope(u,t)-.039f,t*run});
        }
        geo::sheet(m,9,8,earth,.261f,SOIL,0xd7c3a6);
        place(roadside,w.s.addMesh("houses.gateway",std::move(m)),f);
        Affine incline=f*Affine{X,Y,Z+Y*(.34f/run),{}};
        block(roadside,incline,{1.60f,-.376f,run*.5f},{3.18f,.40f,run},SOIL,0xd7c3a6);
        for(float a:{0.f,2.90f}) for(int j=0;j<7;j++) {
            float z=j*run/7;
            float sink=j==0?.064f:j==1?.043f:j==6?.023f:.009f+.009f*cosf(z*8);
            float u=a-1.6f;
            auto seat=incline*Affine{X+Y*(camber*(1-j/7.f)),Y,Z-Y*(camber*u/run),
                                     {a,slope(u,j/7.f)-.27f-sink,z}};
            course(r,roadside,seat,Kerb,.30f,.301f,run/7,0xd8c8b4);
        }
        Mesh fines;
        auto spread=[&](int variant,Affine pose) {
            auto chips=gravel(variant);
            auto lay=[&](V3 v) {
                V3 p=point(pose,v);
                float x=clamp(64-p.x*20,0,64),z=clamp(p.z*45/run,0,45);
                int i=std::min(63,int(x)),j=std::min(44,int(z)),k=j*nx+i;
                p.y+=mix(mix(grid[k].y,grid[k+1].y,x-i),mix(grid[k+nx].y,grid[k+nx+1].y,x-i),z-j);
                return p;
            };
            for(auto& t:chips.tris)
                fines.tri(lay(t.a),lay(t.a+t.e1),lay(t.a+t.e2),t.mat,t.tint);
        };
        // Face the low toes of the bank with a battered apron of earth
        // and packing pitched back from the slightly projecting stones.
        Rng rubble(townSeed+int(f.p.z));
        for(int s:{-1,1}) {
            // Follow the actual bank onto the verge. Where the ground
            // falls away more steeply, deepen and widen the stone toe.
            auto outer=[&](float u,float t) {
                float z=t*run;
                float width=1.102f-.133f*cosf(4*t)+.044f*sinf(35*t+s)+.021f*cosf(t*127);
                float x=1.6f+s*(1.478f+width*u);
                V3 q=point(f,{x,0,z});
                float rib=.011f*cosf(49*t-13*u)+.014f*sinf(25*t+18*u)+.008f*cosf(109*t+27*u);
                float y=mix(.34f*t+slope(x-1.6f,t)+.012f,ground(q.x,q.z)-17.533f,
                            saturate(u*1.292f-u*u*.292f));
                return V3{x,y+rib*std::min(u*6,1.f),z};
            };
            std::vector<V3> bed;
            for(int j=0;j<67;j++) {
                float t=j/66.f,z=t*run;
                for(int i=0;i<21;i++) {
                    float u=(s<0?i:20-i)/20.f;
                    bed.push_back(outer(u,t));
                }
                if(j>0 && j%9==4) {
                    int v=rubble.index(34);
                    spread(v,at(rubble.range(.485f,1.611f),-.002f,z-.173f)*
                        scale({rubble.range(.64f,1.027f),.66f,.83f}));
                }
            }
            Mesh bank;
            geo::sheet(bank,21,67,bed,.106f,SOIL,0xddc3a9);
            for(int j=0;j<148;j++) {
                float t=rubble.range(.04f,.96f);
                float u=rubble.range(.56f,1.34f);
                auto p=outer(u,t);
                auto world=point(f,p);
                p.y=std::max(p.y,ground(world.x,world.z)-17.5f)-.011f;
                float w=rubble.range(.044f,.211f);
                geo::ellipsoid(bank,p,{w,.013f+w*.079f,w*rubble.range(.32f,.95f)},SOIL,10,5,
                               shade(0xa9926f,rubble.range(.58f,1.24f)));
            }
            for(int n=0;n<512;n++) {
                float u=rubble.range(.123f,.937f);
                if(n<24) u=rubble.range(.21f,.406f);
                float t=n<24?(n+.61f)/25:rubble.range(.013f,.98f);
                V3 p=outer(u,t);
                float rough=n<24?rubble.range(.126f,.236f):
                            (.024f+.092f*powf(rubble.unit(),4.f))*(1.03f-.63f*u);
                if(n>=24&&n<90) rough*=1.77f;
                float length=rough*rubble.range(.71f,1.29f);
                if(p.z<length||p.z>run-length) continue;
                auto v=rubble.index(21);
                auto id=mesh(422000+v,[&]{
                    Mesh m;Rng rng(v*1987+993);
                    rock(m,rng,Rubble,{-.14f,-.086f,-.116f},{.28f,.173f,.232f},WHITE);
                    return m;
                });
                Tint colour=shade(0xbca47f,rubble.range(.31f,.972f));
                place(n<24?roadside:heap,id,turn(f,p-Y*rough*.063f)*
                      rotY(rubble.range(-.497f,.679f))*rotZ(-s*rubble.range(.07f,.72f))*
                      scale({rough/.28f,rough/.204f,length/.232f}),colour);
            }
            place(roadside,w.s.addMesh("houses.gateway",std::move(bank)),f);
        }
        int n=int(roundf(run/1.16f));
        for(auto bank:{rightSide({.289f,0,run}),leftSide({2.886f,0,0})}) {
            for(int j=0;j<n;j++) if(r.chance(.92f)) {
                int v=r.index(34);
                spread(v,turn(bank,{j*run/n,-.0024f,0})*scale({run/n,r.range(.63f,1.07f),r.range(.54f,1.31f)}));
            }
        }
        // Broad cart tyres drag powder from the earth ramp onto the
        // first two flags. Leave broken stone visible between the ruts.
        std::vector<V3> dust;
        for(int j=0;j<=16;j++) for(int i=0;i<=72;i++) {
            float u=i/72.f,x=.285f+u*2.63f;
            float l=j/16.f;
            float rut=expf(-31*powf(fabsf(x-1.6f)-.71f,2));
            float d=mix(.41f+.27f*(.54f*cosf(24*u)+.46f*sinf(7*u)+.62f*rut),-.32f,l);
            float y=.34f+std::min(d,0.f)*(.34f/run-(x-1.6f)*camber/run);
            float edge=saturate(26*std::min(u,1-u))*saturate(4*std::min(l,1-l));
            y+=mix(-.015f,.002f+.009f*rut+.004f*sinf(25*u+9*l)+rubble.range(-.003f,.003f),edge);
            dust.push_back({x,y,run+d});
        }
        geo::sheet(fines,73,17,dust,.021f,SOIL,0xd3b792);
        for(int j=0;j<285;j++) {
            float width=rubble.range(.005f,.023f),x=rubble.range(.249f,2.914f);
            geo::ellipsoid(fines,{x,.34f-width*.076f,run+rubble.range(.01f,1.19f)},
                {width,.46f*width,.74f*width},SOIL,11,6,shade(0x977358,rubble.range(.61f,1.27f)));
        }
        place(heap,w.s.addMesh("houses.gravel",std::move(fines)),f);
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
            member({x,-.003f,z},{x,leg+.026f,z},.073f,.086f);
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
            // Fitted thick boards, with the outer arris worn down where
            // the hands brace the work and small losses around the pegs.
            using Loop=std::array<V3,10>;
            Loop last{};
            Tint color=shade(0xe1c2a6,r.range(.70f,1.12f));
            float scar=r.range(-.426f,.566f);
            for(int k=0;k<=40;k++) {
                float x=(k-20)*.0412f;
                float notch=(j==0||j==3)?saturate(1-14*fabsf(x-scar)):0;
                float chamfer=.003f+r.range(0,.0024f)+.008f*notch;
                float l=z-.0937f,rgt=z+.0937f;
                float chip=.009f*notch*r.range(.35f,1.3f);
                if(j==0) l+=chip;
                if(j==3) rgt-=chip;
                if(k==0 || k==40) x+=r.range(-.006f,.006f);
                float top=.6795f-((k==0||k==40)?.006f:0);
                Loop now{{{x,.6285f,l+.004f},{x,.6285f,rgt-.006f},
                    {x,.635f,rgt},{x,top-chamfer,rgt},{x,top-.001f,rgt-chamfer*.56f},
                    {x,top,rgt-chamfer*1.71f},{x,top,l+chamfer*1.54f},
                    {x,top-.001f,l+.52f*chamfer},{x,top-chamfer,l},{x,.634f,l}}};
                if(k) for(int i=0;i<10;i++) {
                    int next=(i+1)%10;
                    m.quad(last[i],now[i],now[next],last[next],WOOD,
                           i==3||i==7?shade(color,1.125f):color);
                }
                if(!k||k==40) for(int i=0;i<10;i++) {
                    V3 a=now[i],b=now[(i+1)%10];
                    if(k) std::swap(a,b);
                    m.tri({x,.651f,z},a,b,WOOD,color);
                }
                last=now;
            }
            for(float i:{-half,half}) geo::post(m,{i,.58f,z},{i,.681f,z},.009f,.009f,DARK_WOOD,8);
        }
    } else {
        // Interleaved tapes go over the bearer and turn under it.
        // At each crossing the two systems have opposite crimp.
        for(bool warp:{false,true}) for(int i=0;i<(warp?18:6);i++) {
            float p=warp?(i-8.5f)*.098f:(i-2.5f)*.124f;
            float reach=warp?d:half, pitch=warp?.124f:.098f;
            auto at=[&](float t,float y,float w) {
                return warp?V3{p+w,y,t}:V3{t,y,p+w};
            };
            std::vector<V3> band;
            auto pair=[&](float t,float y) {
                for(float w:{-.022f,.022f}) band.push_back(at(t,y,w));
            };
            for(int side:{-1,1}) {
                constexpr float path[][2]={{-.017f,.249f},{.035f,.249f},{.045f,.259f},
                                            {.045f,.328f},{.036f,.34f},{.001f,.34f}};
                if(side>0) for(int k=1;k<55;k++) {
                    float u=k/27.5f-1,t=u*reach;
                    float crossing=sinf(PI*t/pitch)*(i%2?-1:1)*(warp?1:-1);
                    pair(t,.34f-(1-u*u)*(.042f-.004f*crossing));
                }
                for(int k=0;k<6;k++) {
                    auto& a=path[side<0?k:5-k];
                    pair(side*(reach+a[0]),a[1]);
                }
                geo::post(m,at(side*reach,.292f,0),at(side*reach,.243f,0),
                          .006f,.009f,DARK_WOOD,8);
            }
            geo::sheet(m,2,int(band.size()/2),band,.006f,ROPE,warp?0xdfbb87:0x87583c);
        }
        std::vector<V3> cloth;
        std::vector<geo::Knot> hem;
        for(int j=0;j<=40;j++) for(int i=0;i<=68;i++) {
            float u=1-i/34.f,v=j/20.f-1,x=u*.931f,z=v*.419f;
            float crease=.012f*sinf(26*x+4*z+pattern)+.007f*cosf(46*z+7*x);
            float roll=saturate((fabsf(v)-.79f)*4.77f);
            float edge=.041f*powf(fabsf(u),11.f);
            float y=.466f+.006f*sinf(x*14+z*7)+crease*(.42f+roll)
                  -.022f*cosf(4*z)*cosf(1.67f*x)-edge-.102f*roll*roll;
            V3 point{x-.038f*powf(u,9)*v*v,y,z+roll*(crease-.006f*v)};
            cloth.push_back(point);
            if(j==40) hem.push_back({point,.004f});
        }
        geo::sheet(m,69,41,cloth,.007f,FABRIC,pattern%2?0x884535:0x9d8456);
        geo::tube(m,hem,ROPE,6,0xae6a46);
        // Stuffing is compressed against the low centre of the web.
        for(int i=0;i<9;i++) {
            float x=(i-4)*.189f;
            geo::ellipsoid(m,{x,.37f+.018f*x*x,0},{.155f,.077f,.382f},FABRIC,24,12,0xa48159);
        }
        // A sewn headrest settles into the rolled mattress. Uneven
        // ticking pulls the corners towards a pressed hollow in the top.
        constexpr int n=44;
        auto tick=[&](int i,int j,bool top) {
            float u=i/22.f-1,v=j/22.f-1;
            float w=(1-u*u)*(1-v*v);
            float puff=powf(std::max(0.f,w),.52f);
            float d=expf(-9*((u+.18f)*(u+.18f)+.51f*v*v));
            float seam=.483f+.007f*sinf(v*5+2*u+pattern)+.004f*cosf(u*4-4*v)-.024f*v*v;
            float fold=(.004f*sinf(11*u+7*v)+.003f*sinf(14*v-4*u))*(1-puff);
            float h=top?.105f*puff-.054f*d+.005f:-.066f*puff-.005f;
            return V3{.663f+u*(.208f-.037f*v*v)+.013f*v,seam+h+fold,
                      v*(.342f-.036f*u*u)+.005f*sinf(7*u)};
        };
        for(int j=0;j<n;j++) for(int i=0;i<n;i++) {
            m.quad(tick(i,j,true),tick(i,j+1,true),tick(i+1,j+1,true),tick(i+1,j,true),FABRIC,0xd4bf96);
            m.quad(tick(i,j,false),tick(i+1,j,false),tick(i+1,j+1,false),tick(i,j+1,false),FABRIC,0xc4ab85);
        }
        std::vector<geo::Knot> thread;
        auto stitch=[&](int i,int j,int u,int v) {
            V3 a=tick(i,j,false),b=tick(i,j,true);
            m.quad(a,b,tick(u,v,true),tick(u,v,false),FABRIC,0xb99c71);
            thread.push_back({mix(a,b,.47f),.0039f});
        };
        for(int i=0;i<n;i++) stitch(i,0,i+1,0);
        for(int i=0;i<n;i++) stitch(n,i,n,i+1);
        for(int i=n;i>0;i--) stitch(i,n,i-1,n);
        for(int i=n;i>0;i--) stitch(0,i,0,i-1);
        thread.push_back(thread.front());
        geo::tube(m,thread,FABRIC,6,0x91683b);
    }
    return m;
}

// The vessels bear on a dressed central flat. Dress the leading edge
// down where knees and handles rub against the stone, especially
// beside the old shell cavities and the end damaged in levering.
Mesh sittingStone(int style) {
    Mesh m;
    Rng g(18317+style);
    float chip=g.range(-.47f,.51f),scar=g.range(-.52f,.56f);
    using Loop=std::array<V3,11>;
    Loop last{};
    for(int i=0;i<=88;i++) {
        float x=(i-44)*1.412f/88;
        float edge=powf(fabsf(x)/.706f,25);
        float nick=saturate(1-15*fabsf(x-chip)),loss=saturate(1-21*fabsf(x-scar));
        float z=.43f-.039f*edge-.012f*sinf(8*x+style)-.044f*loss+g.range(-.001f,.001f);
        float h=.42f-.008f*edge;
        float wear=.024f+.025f*nick+.009f*edge;
        float low=.315f+g.range(-.006f,.002f);
        Loop now{{{x,low,.011f},{x,low,z-.02f},{x,.329f+.013f*loss,z-.005f},
           {x,h-wear-.014f,z},{x,h-wear*.38f,z-.012f},{x,h-.005f,z-.027f},
           {x,h-.001f,z-.057f},{x,h,.306f},{x,h,.037f},{x,h-.018f,-.005f},{x,.321f,.003f}}};
        if(i) for(int j=0;j<11;j++) {
            int k=(j+1)%11;
            m.quad(last[j],last[k],now[k],now[j],LIMESTONE,
                  j<3?0xc3ab91:j<6?0xecd8b7:0xf7e9d3);
        }
        if(!i||i==88) for(int j=0;j<11;j++) {
            V3 a=now[j],b=now[(j+1)%11]; if(i) std::swap(a,b);
            m.tri({x,.364f,.192f},a,b,LIMESTONE,0xc9bba5);
        }
        last=now;
    }
    geo::ashlar(m,{0,.309f,.194f},{1.219f,.027f,.356f},MUD_BRICK,g.next(),.003f,0xc7b89a);
    return m;
}

Mesh bracket() {
    Mesh m;
    // Hand-forged through eye, flush rose, keeper and tenon wedged
    // into the post. The captive ring stays centred on the cloth path.
    geo::post(m,{0,0,.04f},{0,0,.048f},.027f,.024f,BRONZE,23,.002f,0x9f8164);
    geo::block(m,{0,-.049f,-.045f},{.062f,.19f,.128f},DARK_WOOD,.003f);
    geo::post(m,{0,-.129f,.029f},{0,-.129f,.045f},.019f,.019f,BRONZE,17,.002f);
    geo::block(m,{0,-.054f,.017f},{.109f,.26f,.035f},WOOD,.004f,0x987a64);
    geo::block(m,{0,0,.039f},{.062f,.111f,.009f},BRONZE,.003f);
    for(float y:{.038f,-.036f,-.131f}) {
        geo::post(m,{0,y,-.049f},{0,y,.051f},.006f,.007f,BRONZE,10);
        geo::ellipsoid(m,{0,y,.051f},{.012f,.012f,.006f},BRONZE,12,6);
    }
    geo::post(m,{0,0,-.11f},{0,0,.056f},.011f,.014f,BRONZE,24,.002f);
    geo::post(m,{0,0,.053f},{0,0,.069f},.012f,.007f,BRONZE,24,.001f);
    geo::post(m,{0,0,.067f},{0,0,.076f},.007f,.0061f,BRONZE,24,.001f);
    for(float sign:{-1,1})
        geo::tube(m,{{{0,0,.063f},.006f},{{0,.003f*sign,.071f},.0058f},
                     {{0,.009f*sign,.076f},.0054f},{{0,.014f*sign,.08f},.004f}},BRONZE,16);
    std::vector<geo::Knot> ring;
    for(int j=0;j<56;j++) {
        float t=j*TAU/56;
        ring.push_back({{0,.031f*sinf(t),.108f+.031f*cosf(t)},.0065f});
    }
    ring.push_back(ring.front());geo::tube(m,ring,BRONZE,18);
    for(float y:{-.011f,.011f})
        geo::post(m,{0,y-.004f,.078f},{0,y+.005f,.078f},.008f,.009f,BRONZE,15,.001f);
    return m;
}

// Mesh the two softened lips of a segment around a well, hearth or
// tree. The angles are set out as one ring, then dressed individually.
// A low chipped stone can stand next to the broad side of a taller one.
void rimPiece(Mesh& m,Rng& r,float a,float b,float low,float high,float d,float e,
              float chip,Tint col) {
    constexpr int n=7;
    using Loop=std::array<V3,8>;
    Loop prev{};
    float damage=r.range(.09f,.91f);
    float rake=r.range(-chip,chip);
    float incline=r.range(-chip,chip);
    for(int i=0;i<=n;i++) {
        float t=i/float(n),k=(i==0||i==n)?1:0;
        float spall=saturate(1-6*fabsf(damage-t));
        float h=high+rake*(t-.5f)-k*.012f+r.range(-.12f,.12f)*chip;
        float outer=e+chip*(.182f*sinf(9*t)+r.range(-.14f,.14f));
        float inner=d+chip*(.182f*cosf(7*t)+r.range(-.11f,.11f));
        float y=h-incline;
        float x=mix(a,b,t);
        V3 v{cosf(x),0,sinf(x)};
        Loop now{v*(outer-.016f)+Y*low,
            v*outer+Y*(low+.017f),v*(outer-.126f*chip)+Y*(h-.019f-chip*spall),
            v*(outer-.021f-chip*spall)+Y*h,v*(inner+.022f)+Y*y,
            v*inner+Y*(y-.019f),v*(inner+.004f)+Y*(low+.013f),
            v*(inner+.017f)+Y*low};
        if(i) for(int j=0;j<8;j++) {
            int l=(j+1)%8;
            m.quad(prev[j],prev[l],now[l],now[j],LIMESTONE,
                   j==3?col:shade(col,j==5?.762f:.93f));
        }
        if(k) {
            V3 centre=v*(.5f*(outer+inner))+Y*(.5f*(h+low));
            for(int j=0;j<8;j++) {
                V3 p=now[j],q=now[(j+1)%8];
                if(!i) std::swap(p,q);
                m.tri(centre,p,q,LIMESTONE,shade(col,.86f));
            }
        }
        prev=now;
    }
}

void kindling(Mesh& m,Rng& r,V3 a,V3 b,float rad) {
    // A hatchet split follows the grain between the two ragged lips
    // of the bark. Char runs down the spoke nearest the heart.
    V3 along=normalize(b-a);
    V3 side=normalize(cross(Y,along)),up=cross(along,side);
    float arc=r.range(2.12f,3.01f),phase=r.range(-2.4f,1.94f);
    constexpr int bark=17,n=bark+11;
    bool hot=length(b-a)<.4f;
    std::array<float,n> radius{},ends{};
    for(int i=0;i<n;i++) {
        radius[i]=rad*r.range(.974f,1.089f);
        ends[i]=r.range(.076f,.142f);
    }
    std::array<V3,n> prev{};
    for(int j=0;j<=12;j++) {
        float t=j/12.f;
        V3 base=mix(a,b,t)+side*(.11f*rad*sinf(4*t));
        V3 heart=base-(side*cosf(phase+.5f*arc)+up*sinf(phase+.5f*arc))*(rad*.421f);
        auto now=prev;
        for(int i=0;i<=bark;i++) {
            float u=phase+arc*i/bark;
            V3 v=side*cosf(u)+up*sinf(u);
            V3 p=base+v*radius[i]*(1-.079f*t+r.range(-.024f,.024f));
            if(j==0 || j==12) p+=along*((2*t-1)*rad*ends[i]);
            now[i]=p;
        }
        for(int i=1;i<11;i++) {
            float u=std::abs(i-5.5f)/5.5f;
            auto p=mix(heart,now[i<6?bark:0],u);
            p+=up*(rad*(.035f*cosf(9*i)+.015f*cosf(i+6*t)));
            if(j==0||j==12) p+=along*((2*t-1)*rad*(ends[bark+i]+(i==4?.193f:0)));
            now[bark+i]=p;
        }
        if(j) for(int i=0;i<n;i++) {
            int k=(i+1)%n;
            bool split=i>=bark;
            auto mat=split?WOOD:BARK;
            Tint c=split?0xf3c994:0x75563c;
            if(hot && j>1+i%3 && j<11-i%2) c=split?0x322628:0x272421;
            m.quad(prev[i],prev[k],now[k],now[i],mat,shade(c,(i%3?.95f:.71f)*r.range(.82f,1.09f)));
            if((i==2||i==9||i==14) && j>2 && j<11)
                geo::post(m,prev[i],now[i],rad*.054f,rad*.063f,BARK,5,0,hot?0x251c16:0x7b6050);
        }
        if(j==0 || j==12) for(int i=0;i<n;i++) {
            V3 p=now[i],q=now[(i+1)%n];
            V3 root=base+along*((2*t-1)*rad*.113f);
            if(j==0) std::swap(p,q);
            for(int k=1;k<=4;k++) {
                float f=(k-1)*.25f,g=k*.25f;
                Tint color=hot&&i%4==1?0x49322a:k==4&&i<bark?0x7c5436:k%2?0xc4a372:0xb09364;
                if(k==1) m.tri(root,mix(root,p,g),mix(root,q,g),WOOD,color);
                else m.quad(mix(root,p,f),mix(root,p,g),mix(root,q,g),mix(root,q,f),WOOD,color);
            }
        }
        prev=now;
    }
}

Mesh ringwork(bool fire,bool water,int pattern) {
    Rng r(18000+pattern);
    Mesh m;
    float radius=water?.48f:fire?.48f:.835f;
    float h=water?.569f:fire?.184f:.167f;
    float bore=radius-.19f;
    geo::lathe(m,{},{{-.068f,radius-.046f},{.016f,radius-.032f},{h-.039f,radius-.037f},
        {h-.037f,bore+.017f},{.033f,bore+.011f},{.033f,.019f}},
        MUD_BRICK,36,0x79614e);
    int rows=water?3:1;
    for(int j=0;j<rows;j++) {
        float phase=r.range(-.68f,.68f);
        int n=fire?9+r.index(4):water?10+r.index(3):14+r.index(5);
        float a=phase;
        for(int i=0;i<n;i++) {
            float b=phase+TAU*(i+1+(i+1==n?0:r.range(-.227f,.227f)))/n;
            float d=bore-(water?.015f:r.range(.004f,.057f));
            float e=radius+(water?.016f:r.range(-.023f,.048f));
            float y=h*(j+1)/rows+(water?r.range(-.006f,.002f):r.range(-.022f,.063f));
            float chip=water?.015f:r.range(.039f,.064f);
            float gap=water?r.range(.002f,.012f):r.range(.004f,.034f);
            auto col=shade(fire?0x867564:water?0xdecaad:0xb49a78,r.range(.65f,1.091f));
            rimPiece(m,r,a+gap,b-.003f,h*j/rows-.023f,y,d,e,chip,col);
            a=b;
        }
    }
    if(fire) {
        geo::ellipsoid(m,{0,.052f,0},{.314f,.082f,.31f},SOIL,26,12,0x464344);
        for(int i=0;i<91;i++) {
            float a=r.range(0,TAU),d=sqrtf(r.unit())*.253f;
            float h=.052f+.082f*sqrtf(1-d*d/.096f);
            float size=r.range(.015f,.053f);
            V3 p{d*cosf(a),h-.005f,d*sinf(a)};
            geo::ellipsoid(m,p,{size,.017f,size*.73f},SOIL,10,6,
                    r.chance(.53f)?0xb2aaa8:0x888893);
        }
        // Place charred ends on the ash and let the lighter, crossing
        // splits lie against them, with air between them for the fire.
        float phase=r.range(0,TAU);
        for(int j=0;j<7;j++) {
            float angle=phase+(j>=3?1.34f:0)+r.range(-.181f,.181f);
            float y=j<3?.138f:.179f;
            float rad=j<3?r.range(.029f,.041f):r.range(.019f,.032f);
            float slide=(j<3?(j-1)*.102f:(j-4.5f)*.077f)+r.range(-.012f,.014f);
            V3 u{cosf(angle),0,sinf(angle)},v=cross(u,Y);
            V3 a=Y*(y-.018f)+v*slide-u*r.range(.119f,.184f);
            V3 b=Y*(y+r.range(-.021f,.031f))+v*slide+u*r.range(.125f,.201f);
            kindling(m,r,a,b,rad);
        }
        for(int j=0;j<89;j++) {
            float a=r.range(0,TAU),d=r.range(.108f,.258f);
            V3 c{d*cosf(a),.052f+.082f*sqrtf(1-d*d/.096f),d*sinf(a)};
            V3 size{r.range(.008f,.034f),r.range(.007f,.026f),r.range(.013f,.033f)};
            geo::ashlar(m,c+Y*.007f,size,SOIL,r.next(),.002f,r.chance(.6f)?0x1f1f21:0xb7aca5);
            if(j%3==0) geo::ellipsoid(m,c+Y*.012f,size*.37f,SOIL,9,5,0xa09489);
        }
    } else if(water) {
        // Seepage stains and a wet dark band immediately above the
        // water. The lip of the well has been worn down by the rope.
        geo::lathe(m,{},{{.037f,.298f},{.41f,.301f},{.422f,.259f},{.41f,.255f},
                        {.33f,.248f},{.313f,.258f},{.04f,.259f}},LIMESTONE,52,0x645a4d);
        float a=0;
        for(int j=0;j<7;j++) {
            float b=(TAU/7)*(j+1+(j==6?0:r.range(-.181f,.182f)));
            rimPiece(m,r,a+.003f,b-.006f,.553f,r.range(.65f,.664f),
                     r.range(.232f,.252f),r.range(.536f,.554f),.014f,0xe2d2b7);
            a=b;
        }
        // Pressed clay dipper with a small bail, half submerged. The
        // lifting cord is belayed on a peg set on the far side.
        geo::lathe(m,{0,.271f,.113f},{{0,.053f},{.032f,.074f},{.098f,.081f},
            {.141f,.053f},{.146f,.058f},{.153f,.057f},{.154f,.044f},
            {.135f,.045f},{.097f,.069f},{.035f,.063f},{.014f,.045f}},CERAMIC,32,0xb17d58);
        geo::tube(m,{{{-.056f,.396f,.113f},.008f},{{-.077f,.432f,.113f},.007f},
                     {{-.048f,.468f,.113f},.007f},{{0,.482f,.113f},.008f},
                     {{.048f,.469f,.113f},.007f},{{.072f,.443f,.113f},.006f},
                     {{.056f,.396f,.113f},.008f}},BRONZE,9);
        geo::post(m,{.015f,.57f,.446f},{.015f,.767f,.446f},.021f,.026f,DARK_WOOD,12,.004f);
        std::vector<geo::Knot> line{{{.046f,.509f,.131f},.007f},{{-.013f,.493f,.119f},.007f},
           {{-.01f,.47f,.113f},.007f},{{.009f,.475f,.107f},.007f},
           {{.007f,.51f,.123f},.007f},{{.009f,.593f,.179f},.007f},
           {{.01f,.654f,.227f},.007f},{{.013f,.663f,.25f},.007f},
           {{.028f,.668f,.314f},.007f},{{.042f,.675f,.395f},.007f}};
        for(int j=0;j<36;j++) {
            float u=j*TAU/14;
            line.push_back({{.015f+.032f*cosf(u),.683f+.00112f*j,.446f+.032f*sinf(u)},.007f});
        }
        line.push_back({{-.081f,.673f,.471f},.007f});
        line.push_back({{-.119f,.652f,.52f},.007f});
        line.push_back({{-.127f,.516f,.575f},.007f});
        geo::tube(m,line,ROPE,10,0xaf895e);
        std::vector<V3> surface;
        for(int z=0;z<=40;z++) for(int x=0;x<=40;x++) {
            float u=(20-x)*.013f,v=(z-20)*.013f;
            float d=hypotf(u,v-.113f);
            float y=.371f+.0028f*sinf(d*166.f)*expf(-5*d)+.0011f*sinf(24*u+81*v);
            surface.push_back({u,y,v});
        }
        geo::sheet(m,41,41,surface,.027f,WATER,0x5e9698);
    } else {
        // An irrigation bowl with the root flare on a raised crown.
        // A roughly hoed outer bank rises around it to retain water.
        float phase=r.range(0,TAU);
        auto ground=[&](float d,float a) {
            float f=saturate((d-.128f)*4.8f);
            return .199f+f*(-.074f+.051f*expf(-82*(d-.586f)*(d-.586f))+
                    .017f*sinf(7*a+phase+12*d)*cosf(4*a-32*d)+.011f*cosf(16*a+13*d));
        };
        constexpr int n=84;
        std::array<V3,n> last{};
        last.fill(Y*.199f);
        for(int j=1;j<=22;j++) {
            auto row=last;
            float d=j*.032f;
            for(int i=0;i<n;i++) {
                float a=i*TAU/n;
                float y=ground(d,a)+(d>.14f?r.range(-.007f,.007f):0);
                row[i]={d*cosf(a),y,d*sinf(a)};
            }
            for(int i=0;i<n;i++) {
                int k=(i+1)%n;
                Tint c=j<10?0xa28056:j<15?0x705938:0x967852;
                if(j==1) m.tri(last[i],row[k],row[i],SOIL,c);
                else m.quad(last[i],last[k],row[k],row[i],SOIL,c);
                if(j==22) {
                    auto p=row[i],q=row[k]; p.y=q.y=.007f;
                    m.quad(row[i],row[k],q,p,SOIL,0x755336);
                    m.tri(.007f*Y,p,q,SOIL,0x604833);
                }
            }
            last=row;
        }
        for(int i=0;i<138;i++) {
            float a=r.range(0,TAU),d=r.range(.178f,.639f);
            V3 p{d*cosf(a),ground(d,a)-.001f,d*sinf(a)};
            float s=r.range(.008f,.036f);
            auto col=shade(0xa57a50,r.range(.56f,1.12f));
            if(i%6==0) geo::ashlar(m,p,{s*1.4f,s,s*.871f},LIMESTONE,r.next(),.005f,col);
            else geo::ellipsoid(m,p,{s,s*r.range(.32f,.78f),s*.72f},SOIL,7,4,col);
        }
        for(int i=0;i<13;i++) {
            float a=r.range(0,TAU),d=r.range(.548f,.576f);
            V3 p{d*cosf(a),ground(d,a)-.021f,d*sinf(a)};
            for(int j=0;j<6;j++) {
                float t=r.range(0,TAU),h=r.range(.072f,.112f);
                V3 v{cosf(t),0,sinf(t)},u=cross(Y,v)*.009f;
                V3 q=p+v*.024f+h*.69f*Y,w=q+v*.039f+h*r.range(-.08f,.36f)*Y;
                geo::sheet(m,3,3,{p-u*.13f,p,p+u*.13f,q-u,q-Y*.003f,q+u,
                    w-u*.31f,w-Y*.0008f,w+u*.31f},.0009f,LEAF,shade(0xb0b349,r.range(.51f,1.f)));
            }
        }
        for(int i=0;i<23;i++) {
            float a=r.range(0,TAU),d=r.range(.278f,.551f);
            V3 u{cosf(a),0,sinf(a)},p=u*d+Y*(ground(d,a)-.006f);
            geo::post(m,p-.012f*u,p+.024f*u+Y*.011f,.0045f,.0021f,BARK,6,0,0xb39c72);
        }
    }
    return m;
}

// A torn round of bread beside lightly crushed pulses and brined
// olives. The lower surface follows the bowl from foot to shoulder.
Mesh supper(int style) {
    Mesh m;
    Rng r(7091+style);
    geo::lathe(m,{},{{.029f,.02f},{.032f,.063f},{.042f,.093f},{.061f,.112f},
                 {.085f,.118f},{.088f,.111f},{.092f,.065f},{.095f,.001f}},BULB,38,0xaa8248);
    for(int k=0;k<168;k++) {
        float a=r.range(0,TAU),d=sqrtf(r.unit())*.109f;
        V3 p{d*cosf(a),.094f-.061f*d+r.range(-.002f,.002f),d*sinf(a)};
        float size=r.range(.004f,.009f);
        geo::ellipsoid(m,p,{size,.69f*size,size*.88f},BULB,7,4,
                       r.chance(.66f)?0xc6a061:0x827032);
    }
    for(int i=0;i<5;i++) {
        float x=(i-2)*.029f,z=r.range(.014f,.055f);
        geo::ellipsoid(m,{x,.103f,z},{.012f,.012f,.018f},RIND,14,8,
                       i%2?0x3b2020:0x77772f);
        geo::ellipsoid(m,{x,.106f,z+.0174f},{.003f,.002f,.001f},RIND,6,4,0x3e2e1d);
    }
    // Raised torn edge, darker outer crust and crumbs on the dip.
    std::vector<V3> grid;
    float yaw=r.range(-.18f,.21f);
    auto roll=translate({-.003f,.092f,-.012f})*rotY(yaw)*rotX(.307f);
    for(int j=0;j<=10;j++) for(int i=0;i<=24;i++) {
        float t=i/12.f-1,v=j/10.f;
        float x=(.095f-.029f*v*v)*t;
        float z=-(.093f-.047f*t*t)*v+.006f*cosf(9*t)*(1-v)+r.range(-.001f,.001f);
        float y=.012f+.014f*(1-t*t)+.013f*sinf(v*PI)+r.range(-.002f,.002f);
        grid.push_back(point(roll,{x,y,z}));
        if(i>2&&i<22&&j>1&&j<10&&r.chance(.283f))
            geo::ellipsoid(m,grid.back(),{.004f,.0018f,.004f},BULB,7,4,
                           r.chance(.47f)?0x9b5b33:0xe9bd72);
    }
    geo::sheet(m,25,11,grid,.023f,BULB,0xc28344);
    for(int k=0;k<29;k++) {
        float x=r.range(-.08f,.08f);
        geo::ellipsoid(m,point(roll,{x,r.range(.004f,.021f),.006f*cosf(x*9/.095f)}),
                       {.005f,.004f,.003f},BULB,7,4,0xe9d898);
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
    int serving=int(width*177)%4;
    place(bowl,mesh(432000+serving,[&]{return supper(serving);}),turn(f,{tx+.18f,.6795f,tz}));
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
        if(end>d) {
            // Fox-wedged joist ends, borne by the outside plate.
            block(deck,f,{x,h-.169f,end+.016f},{.084f,.109f,.056f},WOOD,wood,.006f);
            block(deck,f,{x,h-.168f,end+.042f},{.013f,.091f,.009f},DARK_WOOD,0xcbad7a,.002f);
        }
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
        for(int i=1;i<n;i++) {
            float x=mix(.173f,w-.173f,float(i)/n);
            if(x<a+.036f || x>b-.036f) continue;
            float step=(end-.27f)/strips;
            int count=x<head-.13f?strips:std::min(strips,int((d-.33f)/step+.5f));
            int variant=i%3;
            auto pins=mesh(434000+count*3+variant,[&] {
                Mesh m;
                for(int j=0;j<count;j++) {
                    float o=.014f*sinf(8.736f*variant+3.171f*j);
                    V3 p{o,0,(j+.5f)*.21f+o};
                    geo::post(m,p-Y*.114f,p+Y*.002f,.007f,.011f,DARK_WOOD,9,.001f);
                    geo::block(m,p,{.002f,.006f,.015f},WOOD,.0006f,0xcc9857);
                }
                return m;
            });
            place(deck,pins,turn(f,{x,h,.27f})*scale({1,1,step/.21f}));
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
// Smooth the individual bends while keeping every collar and the
// positions of the two cross ties on the original cordon.
void stem(Mesh& m,std::initializer_list<geo::Knot> points,Mat mat,int sides,Tint col=WHITE) {
    std::vector<geo::Knot> knots(points),path;
    for(int j=1;j<int(knots.size());j++) {
        V3 a=knots[j-1].p,b=knots[j].p;
        V3 u=.5f*(b-knots[std::max(0,j-2)].p);
        V3 v=.5f*(knots[std::min(int(knots.size()-1),j+1)].p-a);
        for(int i=0;i<5;i++) {
            float t=i*.2f;
            V3 p=mix(a,b,t*t*(3-2*t))+(u*(1-t)-v*t)*(t*(1-t));
            path.push_back({p,mix(knots[j-1].radius,knots[j].radius,t)});
        }
    }
    path.push_back(knots.back());
    geo::tube(m,path,mat,sides,col);
}

Mesh foliage(int variant) {
    Mesh m;
    Rng r(townSeed+variant*701);
    auto origin=[&](float x) {
        return V3{x,.035f*sinf(7*x+variant),.039f*sinf(4*x+variant)};
    };
    std::vector<geo::Knot> branch;
    for(int i=0;i<=46;i++) branch.push_back({origin(i*2.096f/46),.019f-.000298f*i});
    geo::tube(m,branch,BARK,8);
    int nleaves=39+r.index(10);
    for(int i=0;i<nleaves;i++) {
        float x=(i+r.range(.03f,.965f))*2.08f/nleaves;
        if(i>0 && i+1<nleaves && r.chance(.07f)) continue;
        V3 a=origin(x);
        float side=r.chance(.53f)?1.f:-1.f;
        V3 b=a+V3{r.range(-.069f,.077f),r.range(.022f,.111f),side*r.range(.023f,.115f)};
        V3 c=b+V3{r.range(-.09f,.09f),r.range(.006f,.062f),side*r.range(.036f,.15f)};
        stem(m,{{a,.004f},{b,.0031f},{c,.0021f}},LEAF,6,0x9b9a56);
        Mesh leaf;
        std::vector<V3> nodes;
        constexpr int n=52;
        float size=r.range(.063f,.181f),bend=r.range(-.812f,.453f);
        float lobe=r.range(.162f,.519f), phase=r.range(-.5f,.5f);
        Tint color=tint({r.range(.49f,.965f),r.range(.63f,1.f),r.range(.319f,.72f)});
        float twist=r.range(-.316f,.27f),fold=r.range(-.14f,.26f);
        auto cut=[&](float u,float k) {
            float tooth=.5f-.5f*cosf(6.72f*u+phase);
            float l=k*size*(1-.191f*fabsf(u)-lobe*tooth*tooth+.089f*cosf(u*4.33f));
            float y=k*k*bend+.171f*std::abs(sinf(u*3.35f))+twist*sinf(u)+fold*sinf(k*4+u);
            return V3{l*sinf(u),l*y,l*cosf(u)};
        };
        for(int j=4;j>=0;j--) for(int i=0;i<=n;i++) {
            float u=4.81f*(i/float(n)-.5f);
            float k=j?.25f*j:.023f;
            if(j==4) k*=r.range(.954f,1.078f)*(i%2?.887f:1);
            nodes.push_back(cut(u,k));
        }
        geo::sheet(leaf,n+1,5,nodes,.00104f,LEAF,color);
        for(int j=-2;j<=2;j++) {
            float u=j*.91f;
            geo::tube(leaf,{{{},.00161f},{cut(u,.39f),.00117f},{cut(u,.775f),.00043f}},
                      LEAF,4,0xf6ec9d);
            for(int side:{-1,1}) {
                float K=u+side*.253f;
                geo::tube(leaf,{{cut(u,.38f),.00074f},{cut((u+K)*.5f,.552f),.00061f},
                          {cut(K,.727f),.00027f}},LEAF,4,0xc6c089);
            }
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
    float tilt=r.range(-.022f,.026f),shape=r.range(0,TAU);
    auto axis=[&](float t) {
        return V3{tilt*t+.006f*sinf(t*7+shape),-.084f-.111f*t,.004f*cosf(t*5+shape)};
    };
    stem(m,{{{},.0046f},{axis(0),.0036f},{axis(.6f),.0032f},{axis(1),.0014f}},BARK,8);
    std::vector<V3> grown;
    // Each shoulder bears a spray of pendant berries. The outermost
    // sprays are broad and loosely spaced, the last tapers to a tip.
    for(int j=0;j<16;j++) {
        float t=(j+r.range(-.28f,.25f))/16.f;
        V3 c=axis(t);
        float a=2.39996f*j+shape+r.range(-.311f,.31f);
        V3 out{cosf(a),0,sinf(a)},side=cross(Y,out);
        float w=(.043f-.026f*t)*r.range(.674f,1.171f);
        V3 fork=c+out*w-Y*r.range(.007f,.022f);
        stem(m,{{c,.0021f},{mix(c,fork,.54f)+Y*.005f,.0019f},{fork,.0015f}},BARK,6);
        int n=0;
        for(int i=0;i<18 && n<4;i++) {
            float theta=i*2.39996f;
            V3 p=fork+side*(.021f*cosf(theta))+out*(.021f*sinf(theta))-Y*r.range(.011f,.037f);
            if(i==17&&!n) p=fork-Y*.014f;
            bool crowded=false;
            for(V3 q:grown) if(length2(q-p)<.000525f) crowded=true;
            if(crowded && (i!=17 || n)) continue;
            grown.push_back(p);
            ++n;
            geo::post(m,fork,p,.0014f,.0011f,BARK,6);
            float s=r.range(.0101f,.0136f);
            Tint col=r.chance(.134f)?0x55293e:v%4?0x171126:0x36213f;
            geo::ellipsoid(m,p,{s,s*r.range(1.03f,1.21f),s},PIGMENT,12,7,
                shade(col,r.range(.552f,1.391f)));
            V3 end=p-Y*s*1.064f;
            geo::ellipsoid(m,end,{.0018f,.0009f,.0018f},BARK,6,3,0x806248);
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
        stem(m,{{{-.131f,-.03f,.132f},.069f},{{-.096f,.32f,.148f},.061f},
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
        stem(m,{{{0,0,0},.035f},{{.036f,-.012f,.267f},.034f},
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
                stem(m,{{{},.0051f},{{.011f,.014f,.069f},.0048f},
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
    lotNo=p.id;
    Rng r(p.seed);
    Rng site(townSeed^p.seed);
    // Independent of furniture and the apertures used by other trades.
    Rng build(0x68ca9549^p.seed);
    const bool dense=p.row.north>=82, inland=p.row.south<0;
    const bool quay=p.row.south==136;
    Rng renewal(0xf12a4127^p.seed);
    auto finish=[&](bool green) {
        float value=r.range(.731f,1.24f);
        Tint c=tint({value,value*r.range(.895f,1.01f),value*r.range(.772f,1.012f)});
        if(green) {
            // Iron oxides in a thick wash of lime. Protect this layer
            // behind the verge or the overhang of the entrance porch.
            c=build.chance(.38f)?0xc68161:build.chance(.61f)?0xeca468:0xfae3a2;
        }
        return Finish{PLASTER,c};
    };
    Finish house=finish(r.chance(.106f)),face=r.chance(.521f)?finish(r.chance(.139f)):house;
    Tint timberTint=shade(0xe2c5a3,r.range(.76f,1.17f));
    float firing=r.range(.585f,.799f);
    Tint clay=tint({firing,firing*r.range(1.04f,1.23f),firing*r.range(1.26f,1.58f)});
    if(build.chance(.192f)) clay=shade(0xebaf91,build.range(.64f,1.f));
    // Grey marine lime, pale marls, buffered ochres and the darker
    // red clay from the upper cutting. A room added later in the
    // courtyard does not always match the house behind it.
    constexpr Tint coats[]={0xfff5de,0xf2fff8,0xd2d5ce,0xe0dcd3,0xfff9ee,
        0xe6d4b6,0xc6af94,0xd39e7d,0xffcd76,0xdbaf89,0xc38567,0xa87156};
    auto limeTint=[&] {return shade(coats[renewal.index(std::size(coats))],renewal.range(.81f,1.08f));};
    if(quay||renewal.chance(.312f)) face.tint=limeTint();
    if(quay||renewal.chance(.417f)) house.tint=limeTint();
    // Several hill houses retain the darker, exposed earth lift. The
    // pale skirting and new render of a recent repair sit over it.
    if(p.id==28||p.id==8||p.id==26||p.id==66||p.id==72||p.id==154||
       p.id==192||p.id==218||p.id==222||p.id==242)
        house={MUD_BRICK,0xf4e1c5};
    if((p.seed^4325)%9==4) face={OCHRE,0xdecdbf};
    if(renewal.chance(.46f)) {
        constexpr Tint tile[]={0x978b80,0xaebdd2,0x798286,0xcbd0e9,0xc6f5ff,0x9b9aab};
        clay=tile[renewal.index(std::size(tile))];
    }
    // A red body, dark reduction batches, salt-faded surfaces and the
    // pale mineral slip on a few roofs. These multiply the colour of
    // fired clay. Adjacent rooms may have a different date of repair.
    Rng firingDay(0x6518ac77^p.seed);
    auto kiln=[&] {
        constexpr Tint slip[]={0xffd6a6,0xa78e9c,0x9aeaff,0x346eb7,0x427ec8,
            0xb5e6ec,0x477397,0x6492ba,0xe9eeff,0xc7dfff,0x724951,0xae7063,
            0x918394,0xe5b78d,0x815151,0x636372,0xbcb2bd,0x6699be};
        return shade(slip[firingDay.index(std::size(slip))],firingDay.range(.823f,1.04f));
    };
    if(firingDay.chance(.842f)) clay=kiln();
    if(p.id==245||p.id==147||p.id==31||p.id==22||p.id==32||p.id==16) clay=0x4280cb;
    if(p.id==241||p.id==150||p.id==143||p.id==28||p.id==66) clay=0xe0faff;
    // Older roofs along the coast are salted and fired unevenly. The
    // next addition can have an entirely different clay body and wash.
    Rng mason(p.seed^0x857bdc41);
    auto salt=[&] {
        constexpr Tint aged[]={0x7ceafb,0x729ca5,0x4a91bb,0xa8f6ff,
            0x5b6372,0x535566,0x875340,0x9cabb1,0x6e849f,0xf3e0c4};
        return shade(aged[mason.index(std::size(aged))],mason.range(.8f,1.03f));
    };
    if(mason.chance(dense?.584f:.381f)) clay=salt();
    if(house.mat==PLASTER&&mason.chance(.37f))
        house.tint=mason.chance(.78f)?0xe3f2ff:0xbecacf;
    if(face.mat==PLASTER&&mason.chance(.33f)) face.tint=0xedffff;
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
    transverse=transverse || build.chance(.335f);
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
    // Leave the entire chase through the floor open. The cut follows
    // the fall line even where a gate wall is askew to the lane.
    float runX=left+.9f;
    float runZ=front+shift+skew*runX;
    float mouth=runZ-.793f;
    auto pad=[&](float a,float b,float end) {
        block(revet,p.f,{(a+b)*.5f,-.051f,(.009f+end)*.5f},
              {b-a,.102f,end-.009f},SOIL,0xf9efde,.003f);
    };
    pad(.009f,runX-.139f,p.d-.176f);
    pad(runX+.139f,p.w-.009f,p.d-.176f);
    pad(runX-.139f,runX+.139f,mouth);
    Rng yards(p.seed^0x54bf48aa);
    for(int i:{0,1}) {
        float a=i?runX+.139f:.006f,b=i?p.w-.006f:runX-.139f;
        course(yards,revet,turn(p.f,{a,-.153f,p.d-.184f}),Kerb,b-a,.154f,.182f,0xb29e82);
    }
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
    float postZ=edge-.12f,first=1.42f;
    float last=tall?head-.136f:width-.24f;
    std::vector<float> posts;
    if(shadeCourt) {
        posts.push_back(first);
        float end=std::min(last,a+1.21f);
        posts.push_back(end);
        int more=int(ceilf((last-end)/3.23f));
        if(last-end<1.f) {posts.back()=last;more=0;}
        for(int i=1;i<=more;i++) posts.push_back(mix(end,last,float(i)/more));
        if(end-first>3.69f) posts.insert(posts.begin()+1,a-1.24f);
    }
    float aim=shadeCourt?clamp(a+build.range(-.31f,.31f),3.435f,a+.32f):
        mix(3.465f,clear-1.692f,build.range(.16f,.94f));
    aim=std::min(aim,gateX-1.03f);
    if(shadeCourt && yards.chance(.69f)) {
        for(size_t i=1;i<posts.size();i++) {
            float centre=.5f*(posts[i-1]+posts[i]);
            if(centre>3.52f && centre<gateX-1.21f && centre>aim+.79f &&
               posts[i]-posts[i-1]>stepWidth+.48f) aim=centre;
        }
    }
    if(fabsf(aim-a)>.52f) ++offset;
    stairs(r,turn(f,{aim-.5f*stepWidth,drop,edge}),stepWidth,going*steps,
           drop,steps,stair,-drop-.127f);

    // A pair of rooms with independent outer access around a shared
    // spine wall. Its lintelled opening also allows internal circulation.
    float doorA=std::min(split-1.f,2.77f);
    float doorB=tall?split+1.085f:mix(split,width,.52f);
    float highSill=std::max(1.36f,housing::street(p.row.north)-high.p.y+.812f);
    float crown=annex?head+site.range(-.12f,.42f):width;
    const bool hillside=(p.id<=34 || (p.id>=63&&p.id<=68));
    Rng repairs(0xea8546f7^p.seed);
    bool lit=false;
    Rng craft(p.seed^0xadbfe78);
    // Cut into the masonry itself. A raised, lattice-screened light
    // admits air to the court while sheltering the living quarters.
    auto wicket=[&](Affine origin,float l,float h) {
        ++tracery;
        float d=h-l;
        auto g=turn(origin,{(l+h)*.5f,1.237f,0});
        bool shadeRoof=craft.chance(.79f);
        for(int s:{-1,1}) {
            float x=s*(d*.5f-.038f);
            timber(shutter,g,{x,0,-.18f},{x,.911f,-.18f},.219f,.092f,timberTint);
            timber(shutter,g,{x,-.196f,-.05f},{x,.033f,.152f},.074f,.091f,timberTint);
            block(shutter,g,{x,-.123f,-.018f},{.108f,.239f,.063f},DARK_WOOD);
        }
        for(float y:{.035f,.895f})
            timber(shutter,g,{-.5f*d-.133f,y,-.085f},{.5f*d+.133f,y,-.085f},
                   y<.1f?.549f:.574f,.091f,timberTint);
        for(float y:{.208f,.472f,.733f})
            timber(shutter,g,{-.5f*d,y,-.151f},{.5f*d,y,-.151f},.041f,.041f,timberTint);
        int n=int(ceilf((d-.108f)/.281f));
        for(int i=0;i<n;i++) {
            float a=mix(-d*.5f+.054f,d*.5f-.054f,float(i)/n);
            float b=a+(d-.108f)/n;
            for(int j=0;j<3;j++) {
                float y=.072f+j*.262f;
                timber(shutter,g,{a,y,-.114f},{b,y+.27f,-.114f},.033f,.037f,timberTint);
                timber(shutter,g,{b,y,-.117f},{a,y+.27f,-.117f},.041f,.034f,timberTint);
            }
        }
        if(shadeRoof) {
            auto e=turn(g,{0,1.031f,0})*rotX(.245f);
            for(float x=-.5f*d;x<.5f*d+.026f;x+=d/ceilf(d/.749f)) {
                timber(shutter,e,{x,-.039f,-.175f},{x,-.039f,.319f},.078f,.084f,timberTint);
                block(shutter,e,{x,-.039f,.324f},{.025f,.029f,.023f},DARK_WOOD);
            }
            int count=int(ceilf((d+.334f)/.353f));
            float u=(d+.334f)/count;
            for(int j=0;j<count;j++) {
                float x=(j+.5f-.5f*count)*u;
                block(shutter,e,{x,.013f,.16f},{u-.001f,.043f,.46f},TERRACOTTA,
                      shade(clay,craft.range(.86f,1.1f)));
                block(shutter,e,{x+.5f*u,.043f,.168f},{.057f,.041f,.475f},
                      TERRACOTTA,clay,.013f);
            }
        }
        auto plant=mesh(445501+craft.index(5),[&]{
            Mesh m;
            Rng q(71+p.id);
            geo::lathe(m,{},{{0,.064f},{.026f,.059f},{.08f,.096f},{.132f,.091f},
                       {.147f,.103f},{.16f,.098f},{.16f,.084f},{.133f,.079f},{.131f,0}},
                       TERRACOTTA,17);
            geo::ellipsoid(m,{0,.133f,0},{.08f,.022f,.08f},SOIL,12,5);
            for(int j=0;j<26;j++) {
                float a=q.range(0,TAU),h=q.range(.088f,.316f);
                V3 v{cosf(a),0,sinf(a)},u=cross(Y,v)*q.range(.012f,.027f);
                V3 b=v*.037f+Y*.135f,c=b+v*.039f+Y*(h*.71f);
                V3 top=c+v*q.range(.037f,.092f)+Y*q.range(-.082f,.106f);
                geo::sheet(m,3,3,{b-u*.16f,b,b+u*.16f,c-u,c-Y*.007f,c+u,
                       top-u*.09f,top-Y*.001f,top+u*.09f},.001f,LEAF,
                       shade(0x939c39,q.range(.52f,1.09f)));
                if(j%5==0) {
                    geo::post(m,c,top,.0022f,.0019f,LEAF,6,0);
                    for(int k=0;k<5;k++)
                        geo::ellipsoid(m,top+V3{cosf(k*TAU/5),0,sinf(k*TAU/5)}*.007f,
                            {.006f,.005f,.007f},FABRIC,6,3,0xffcd91);
                }
            }
            return m;
        });
        float x=-.5f*d+.268f;
        place(shutter,plant,turn(g,{x,.0805f,.061f}));
        if(d>1.51f) place(shutter,plant,turn(g,{x+.341f,.0805f,.042f})*rotY(.968f)*scale(.768f));
        if(shadeRoof&&!views["wicket"]&&p.id>=82) {
            views["wicket"]=p.id;
            view("wicket-face",g,{0,.458f,2.003f},{0,.437f,0},44);
            view("wicket-oblique",g,{.756f,.517f,-1.308f},{x,.331f,0},47);
            view("wicket-join",g,{x-.472f,-.329f,.715f},{x-.184f,.01f,.05f},31);
            view("wicket-detail",g,{x+.33f,.45f,.561f},{x,.249f,.064f},43);
        }
    };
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
            if(apertures.back().left>0&&p.id%3==1)
                apertures.back().left=.476f+.055f*(p.id%6);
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
        Affine uphill=foot*back({span,0,0});
        Finish rear=house;
        if(hillside) {
            constexpr Tint lime[]={0xa58f78,0xdbc7ad,0xca915e,0xeedfc2,0xffedce,0xcdc3ad,0xc99675};
            rear.tint=shade(lime[repairs.index(7)],repairs.range(.812f,1.08f));
            if(up&&p.id%3==1) rear={OCHRE,0xf6e9d7};
            for(auto& q:outer) {
                if(q.left==0 && (up||p.id==29||p.id==30||repairs.chance(.355f))) {
                    q.unlit=true;
                    q.left=repairs.range(.746f,1.54f);
                    if(!q.single) q.right=repairs.range(.262f,1.384f);
                }
                if(up) {
                    // Retain sill centres for oil lamps. The upper
                    // sleeping rooms have room for wider paired leaves.
                    q.w*=q.single?repairs.range(.76f,1.07f):repairs.range(1.15f,1.76f);
                    q.h=std::min({1.04f,h-q.bottom-.281f,q.h+repairs.range(.082f,.329f)});
                }
                auto base=turn(uphill,{q.x,q.bottom,0});
                if(p.id>0&&up&&q.single&&q.left>1.086f&&!views["pivot"]) {
                    views["pivot"]=p.id;
                    float centre=-.405f*q.w+.0235f;
                    V3 pin{centre,.047f,-.034f};
                    view("pivot-face",base,{.58f,.407f,1.484f},{0,.401f,.051f},46);
                    view("pivot-oblique",base,{.368f,.316f,-.972f},{0,.28f,-.152f},48);
                    view("pivot-join",base,pin+V3{.254f,.108f,.16f},pin,33);
                    view("pivot-detail",base,pin+V3{.104f,.038f,.064f},pin,31);
                }
                float width=q.w+.251f;
                float dz=repairs.range(.113f,.259f);
                bool lead=repairs.chance(.44f);
                if(lead) timber(shutter,base,{-.5f*width,-.041f,dz-.055f},
                           {.5f*width,-.041f,dz-.055f},.162f,.091f,timberTint);
                else block(shutter,base,{0,-.037f,.04f},{width,.082f,dz+.122f},
                           LIMESTONE,0xc9ad8e,.013f);
                for(int side:{-1,1}) {
                    float x=side*(q.w*.5f-.029f);
                    block(shutter,base,{x,-.1f,.014f},{.122f,.142f,dz*1.53f},
                          lead?WOOD:LIMESTONE,lead?timberTint:0xc6b69f,.012f);
                    if(lead) {
                        timber(shutter,base,{x,-.22f,-.024f},{x,-.069f,dz-.019f},.066f,.068f,timberTint);
                        block(shutter,base,{x,-.029f,dz+.021f},{.029f,.03f,.022f},DARK_WOOD,WHITE,.004f);
                    }
                    if(repairs.chance(.725f)) {
                        int v=repairs.index(13);
                        auto id=mesh(432310+v,[&]{return runoff(v);});
                        place(mortar,id,turn(base,{x,-.047f,0})*
                            scale({repairs.range(.52f,1.67f),repairs.range(.33f,.79f),1}));
                    }
                }
                if((p.id+(int)q.single)%3==1&&q.bottom+q.h+.281f<h) {
                    // A local hood bedded in the header and the two
                    // projecting brackets. Short pins retain the pans.
                    auto tilt=turn(base,{0,q.h+.167f,0})*rotX(.227f);
                    for(float s:{-1,1}) {
                        float x=s*(q.w*.5f+.022f);
                        timber(shutter,tilt,{x,-.062f,-.189f},{x,-.062f,.299f},
                               .114f,.109f,timberTint);
                    }
                    timber(shutter,tilt,{-.5f*width,-.033f,.21f},{.5f*width,-.033f,.21f},
                           .087f,.072f,timberTint);
                    int count=int(ceilf(width/.341f));
                    for(int j=0;j<count;j++) {
                        float x=width*((j+.5f)/count-.5f);
                        block(shutter,tilt,{x,.012f,.134f},
                              {width/count-.002f,.038f,.443f},TERRACOTTA,clay);
                        block(shutter,tilt,{x,.027f,.219f},{.017f,.063f,.016f},DARK_WOOD,WHITE,.003f);
                    }
                }
            }
        }
        bool ventilate=hillside&&up&&span>8.21f&&!outer.empty()&&annex;
        float xlight=.5f*span;
        if(ventilate) {
            wall(r,uphill,span,h,rear,base,outer,timberTint,xlight-.65f,xlight+.65f,true);
            wicket(uphill,xlight-.65f,xlight+.65f);
        } else wall(r,uphill,span,h,rear,base,outer,timberTint);
        if(hillside) {
            for(float x=repairs.range(.75f,2.153f);x<span-.41f;x+=repairs.range(1.21f,4.12f)) {
                int v=repairs.index(13);
                auto id=mesh(432310+v,[&]{return runoff(v);});
                float depth=repairs.range(.37f,.997f);
                for(auto& q:outer) if(fabsf(q.x-x)<1.47f) depth=std::min(depth,h-q.h-q.bottom-.07f);
                place(mortar,id,turn(uphill,{x,h-.023f,0})*scale({repairs.range(.899f,1.74f),depth,1}));
            }
        }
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
    if(hillside&&(p.id==19||p.id==9||p.id==27||p.id==32||p.id==4||p.id==11)) {
        // A raised ventilating strip under the west ridge, on top
        // of the continuous bearing wall. Rear openings admit light
        // above eye level while the side walls take the truss loads.
        float add=repairs.range(.479f,1.042f);
        if(p.id==27||p.id==19) add*=.521f;
        if(p.id==9||p.id==11) add*=1.519f;
        for(float x:{.18f,crown-.18f})
            block(mortar,high,{x,top+add*.5f,depth*.5f},{.36f,add+.008f,depth-.714f},
                  PLASTER,house.tint,.004f);
        block(mortar,high,{crown*.5f,top+add*.5f,depth-.18f},{crown,add+.007f,.36f},
              PLASTER,house.tint,.004f);
        float h=add-.152f;
        timber(lean,high,{0,top+add-.076f,.18f},{crown,top+add-.076f,.18f},.356f,.153f,timberTint);
        float edge=0;
        for(float t:{.134f,.454f,.627f,.831f}) {
            float x=crown*t,half=repairs.range(.25f,.5f);
            block(mortar,high,{(edge+x-half)*.5f,top+h*.5f,.18f},
                  {x-half-edge,h+.006f,.36f},PLASTER,house.tint,.005f);
            for(float s:{-half,half})
                block(lean,high,{x+s,top+h*.5f,.182f},{.124f,h+.016f,.371f},WOOD,timberTint,.005f);
            for(float u=-half+.16f;u<half-.094f;u+=.149f)
                timber(lean,high,{x+u,top-.006f,.117f},{x+u,top+h+.006f,.117f},.059f,.072f,timberTint);
            edge=x+half;
        }
        block(mortar,high,{(edge+crown)*.5f,top+h*.5f,.18f},
              {crown-edge,h+.006f,.36f},PLASTER,house.tint,.005f);
        top+=add;
    }
    Affine crest=turn(high,{crown*.5f,top,depth*.5f});
    float pitch=crossRoof?r.range(.208f,.258f):r.range(.246f,.408f);
    float verge=r.range(.269f,.331f);
    auto batch=r.next();
    // A clerestory over a workroom. High and low bearing walls are
    // continuous with the rooms below. The new seats lie exactly over
    // the return of the partition. Sloping shutters shed rain from the
    // ventilation slots and take the weight of a single thin plate.
    // Close the spaces above a plate with clay and chopped straw
    // between inclined heels. The outward arris ends at a narrow drip.
    auto barrier=[&](Affine frame,Label t,float length,float pitch,bool head) {
        float y=head?.187f:.201f+.19f*pitch;
        float crown=y+.115f+(head?-.078f:.173f)*pitch;
        block(t,frame,{0,.5f*crown,-.146f},{length-.243f,crown+.003f,.197f},
              MUD_BRICK,0xebd7ad,.006f);
        timber(t,frame,{-.5f*length-.024f,y-.018f,.008f},
              {.5f*length+.039f,y-.018f,.008f},.083f,.079f,timberTint);
        auto dog=mesh(445101,[]{
            Mesh m;
            geo::post(m,{0,0,-.196f},{0,0,.058f},.014f,.016f,DARK_WOOD,11,.003f);
            geo::block(m,{0,0,.055f},{.009f,.044f,.012f},WOOD,.002f);
            return m;
        });
        int n=int(ceilf(length/1.92f));
        for(int j=0;j<=n;j++)
            place(t,dog,turn(frame,{mix(-length*.5f+.132f,length*.5f-.119f,float(j)/n),
                                  y-.015f,0}));
    };
    bool shuttered=false;
    auto highBay=[&](Affine foot,float span,float length,float lift,Finish paint,Label label) {
        bool hinged=lift>1.394f&&yards.chance(.46f);
        if(label==sheds) shuttered=hinged;
        float sill=.32f*lift, opening=std::min(hinged?.867f:.56f,.47f*lift);
        auto end=[&](Affine g) {
            int n=std::max(1,int(span/(hinged?2.36f:2.04f)));
            float bay=span/n;
            auto bed=[&](float x,float w,float y,float h) {
                block(label,g,{x,.5f*h+y,-.18f},{w,h,.36f},paint.mat,paint.tint,0);
            };
            bed(.5f*span,span,-.011f,sill+.011f);
            bed(.5f*span,span,sill+opening,lift-sill-opening);
            float a=0;
            for(int i=0;i<n;i++) {
                float x=(i+.5f)*bay,w=build.range(.68f,1.11f),b=x-w*.5f;
                bed((a+b)*.5f,b-a,sill,opening);
                a=x+w*.5f;
                if(hinged) {
                    kit.window(turn(g,{x,sill,0}),label,
                        {w,opening,.36f,0,0,w<.766f,yards.next(),timberTint});
                    continue;
                }
                float top=sill+opening;
                timber(label,g,{b-.123f,top-.038f,-.126f},{a+.123f,top-.038f,-.126f},
                        .304f,.091f,timberTint);
                block(label,g,{x,sill,-.143f},{w+.09f,.079f,.489f},LIMESTONE,0xdcccc4);
                for(float j:{a-.038f,b+.038f})
                    timber(label,g,{j,sill,-.117f},{j,top,-.117f},.081f,.158f,timberTint);
                Rng hewer(townSeed+unsigned(std::abs(73.53f*g.p.x+68*g.p.z+x*11)));
                int count=std::max(2,int(opening/hewer.range(.109f,.161f)));
                for(int j=0;j<count;j++) {
                    float y=sill+.023f+(opening-.09f)*(j+.5f)/count;
                    float turnUp=hewer.range(.286f,.532f);
                    Affine rot=turn(g,{x,y,-.111f})*rotX(turnUp);
                    float breadth=hewer.range(.171f,.205f);
                    float dip=hewer.range(-.009f,.007f);
                    timber(label,rot,{-w*.5f+.018f,dip,0},{w*.5f-.016f,-dip,0},breadth,.032f,
                           shade(timberTint,build.range(.76f,1.02f)));
                    auto dowel=mesh(419050,[]{
                        Mesh m;
                        geo::post(m,{0,0,-.109f},{0,0,.113f},.009f,.007f,DARK_WOOD,11,.001f);
                        geo::block(m,{0,.005f,.103f},{.009f,.038f,.011f},WOOD,.002f);
                        return m;
                    });
                    for(float s:{-1,1}) {
                        float u=s*(w*.5f-.051f);
                        place(label,dowel,turn(g,{x+u,y-s*dip,-.117f}));
                    }
                }
                // A short weather lip seats into the head, held by
                // two keys running through to the interior stop.
                auto drip=turn(g,{x,top-.019f,-.031f})*rotX(.261f);
                timber(label,drip,{-w*.5f-.141f,0,0},{w*.5f+.125f,0,0},
                       .247f,.046f,shade(timberTint,1.11f));
                for(float u:{b+.039f,a-.039f}) {
                    timber(label,g,{u,top-.073f,-.252f},{u,top-.073f,.063f},
                           .053f,.052f,timberTint);
                }
            }
            bed((span+a)*.5f,span-a,sill,opening);
        };
        end(turn(foot,{0,0,length}));
        end(foot*back({span,0,0}));
        for(float x:{.18f,span-.18f}) {
            block(label,foot,{x,.5f*lift-.006f,length*.5f},
                  {.36f,lift+.012f,length-.717f},paint.mat,paint.tint,.003f);
        }
    };
    // Roof a lower sleeping chamber against a deeper and taller bay,
    // or turn the plan to the other hand and raise the workroom. Leave
    // the skyline above the approach to the sanctuary open.
    bool sacred=fabsf(f.p.x)<45 && p.row.south>=-14 && p.row.south<=14;
    bool broken=!annex && !sacred && build.chance(tall?.324f:dense?.71f:.612f);
    bool descending=!sacred && renewal.chance(dense?.36f:.282f);
    bool towardCourt=renewal.chance(.603f);
    if(quay) {
        descending=p.id==142||p.id==161||p.id==163||p.id==239||p.id==241||
                   p.id==244||p.id==258||p.id==259;
        towardCourt=p.id!=239&&p.id!=244;
        broken=p.id==164||p.id==243||p.id==257;
    }
    if(p.id==194||p.id==195) {broken=false;descending=false;crossRoof=false;}
    // At the four narrow terraces beside the theatre the gables
    // are seen end on. Turn successive slopes away from one another
    // and pair unequal high rooms above the uppermost two terraces.
    if(p.id>=63&&p.id<=68) {
        broken=p.id==63||p.id==65||p.id==66||p.id==68;
        descending=p.id==67;
        house.tint=coats[p.id-62];
    }
    if((p.id==17||p.id==28||p.id==30||p.id==32)&&!annex) {
        descending=false;broken=true;
    }
    if(descending) broken=false;
    if(!sacred) {
        if(crossRoof&&(quay||renewal.chance(.62f))) crossRoof=false;
        if(!crossRoof&&!quay&&crown<12.7f&&renewal.chance(.101f)) crossRoof=true;
        pitch=crossRoof?renewal.range(.18f,.284f):renewal.range(.213f,.372f);
    }
    if(p.id==64||p.id==29||p.id==21||p.id==239||p.id==240) {
        crossRoof=true;
        pitch=.187f;
    }
    if(hillside) {
        if(p.id==19||p.id==8||p.id==22||p.id==29||p.id==63) {
            broken=false;descending=false;crossRoof=false;
            pitch=repairs.range(.319f,.413f);
        }
        if(p.id==18||p.id==9) {
            broken=false;descending=true;towardCourt=p.id==18;
        }
        if(p.id==20||p.id==27||p.id==30||p.id==31||p.id==10||p.id==17) {
            broken=!annex;descending=false;
        }
        if(p.id==29||p.id==20) clay=shade(0x6ba3e3,.841f);
        verge=repairs.range(.182f,.365f);
    }
    if(!broken&&!descending&&!sacred&&!crossRoof&&crown<13.88f&&p.seed%6==1) {
        crossRoof=true;
        pitch=craft.range(.174f,.225f);
    }
    if(!sacred&&p.id!=194&&p.id!=195) {
        if(!broken&&!descending&&crown<11.9f&&mason.chance(.27f)) {
            crossRoof=!crossRoof;
            pitch=crossRoof?mason.range(.175f,.233f):mason.range(.255f,.389f);
        }
        verge=mason.range(.188f,.355f);
    }
    if(p.id==19||p.id==8||p.id==143||p.id==241) {
        crossRoof=true;
        pitch=p.id==19?.218f:.179f;
    }
    if(crossRoof&&!descending) crest=crest*rotY(PI*.5f);
    bool west=width-split<6.41f && build.chance(.55f);
    float highWidth=west?split+.18f:width-split+.18f;
    float lowWidth=width-highWidth;
    float highX=west?0:lowWidth;
    float lowX=west?highWidth:0;
    float lift=0;
    // Beaten clay over a bed of reeds has a small but positive fall.
    // The raised kerb returns both sides of the outlet. A second,
    // transverse fall carries rain away from the foot of the kerb.
    auto clayDeck=[&](Affine g,float span,float length,int abutment=0,float oldSpan=0.f) {
        ++decks;
        float out=.927f;
        Tint color=shade(craft.chance(.52f)?0xe0d1b8:0xc5b08c,craft.range(.77f,1.1f));
        float slope=craft.range(.023f,.036f),cross=.011f;
        auto surface=g*Affine{X+Y*cross,Y,Z-Y*slope,Y*(.322f+slope*length-cross*out)};
        auto small=g*Affine{X-Y*cross,Y,Z-Y*slope,Y*(.322f+slope*length+cross*out)};
        Rng plaster(p.seed^0x2193u);
        if(plaster.chance(.5f)) color=plaster.chance(.5f)?0x999486:0xe0edf2;
        int count=int(ceilf((span-.32f)/.552f));
        for(int j=0;j<=count;j++) {
            float x=mix(.16f,span-.16f,float(j)/count);
            timber(roof,g,{x,.084f,-.083f},{x,.084f,length+.116f},
                   .153f,.191f,timberTint);
        }
        int boards=int(ceilf((length+.179f)/.287f));
        float width=(length+.179f)/boards;
        for(int j=0;j<boards;j++)
            block(roof,g,{span*.5f,.2f,-.078f+width*(j+.5f)},
                  {span+.172f,.043f,width-.002f},WOOD,timberTint,.003f);
        // Back the joists over the wall plate with clay and straw.
        for(float z:{.111f,length-.111f})
            block(roof,g,{span*.5f,.09f,z},{span,.184f,.198f},MUD_BRICK,0xdcbb8e);
        for(float x:{.115f,span-.115f})
            block(roof,g,{x,.09f,length*.5f},{.22f,.186f,length-.36f},MUD_BRICK,0xdcbb8e);
        Mesh bed;
        // Splay both falls towards the mouth. Pack the invert below
        // the projecting channel so no strip of earth crosses its bore.
        auto vertex=[&](float x,float z) {
            float u=fabsf(x-out),v=z-length;
            float groove=saturate((.149f-u)/.046f)*saturate((v+.239f)*25.4f);
            float y=.322f-slope*v+cross*u;
            return V3{x,y-groove*(.019f+.086f*v),z};
        };
        float xs[]={-.078f,out-.149f,out-.103f,out,out+.103f,out+.149f,span+.077f};
        float zs[]={length+.102f,length-.197f,length-.239f,-.073f};
        for(int i=0;i<6;i++) for(int j=0;j<3;j++) {
            V3 a=vertex(xs[i],zs[j]),b=vertex(xs[i+1],zs[j]),
               c=vertex(xs[i+1],zs[j+1]),d=vertex(xs[i],zs[j+1]);
            bed.quad(a,b,c,d,SOIL,color);
            auto close=[&](V3 l,V3 r) {
                bed.quad({l.x,.215f,l.z},{r.x,.215f,r.z},r,l,MUD_BRICK,color);
            };
            if(!i) close(d,a);
            if(i==5) close(b,c);
            if(!j) close(a,b);
            if(j==2) close(c,d);
        }
        bed.quad({-.078f,.215f,-.073f},{span+.077f,.215f,-.073f},
                 {span+.077f,.215f,length+.102f},{-.078f,.215f,length+.102f},MUD_BRICK,color);
        place(roof,w.s.addMesh("houses.deck",std::move(bed)),g);
        float lip=craft.range(.104f,.298f);
        auto edge=[&](Affine a,float d,bool rear=false,float original=0) {
            float height=lip;
            if(rear&&plaster.chance(.42f)) height+=plaster.range(.14f,.372f);
            if(!rear&&plaster.chance(.39f)) height*=.59f;
            block(roof,a,{d*.5f,.5f*height-.015f,0},{d,height+.025f,.213f},PLASTER,color,.013f);
            int n=int(ceilf(d/.593f));
            auto id=mesh(446117+n%7,[&]{return saddle(1,n%7);});
            for(int j=0;j<n;j++) {
                float y=craft.range(.067f,.081f);
                place(roof,id,turn(a,{d*j/n,height-.016f,-.136f})*
                      scale({d/n-.002f,1.49f*y,.272f}),shade(color,craft.range(.89f,1.07f)));
            }
            // Preserve the craft stream for the rest of the property
            // when a portion of an old deck has been replaced.
            for(int j=n;j<int(ceilf(original/.593f));j++) (void)craft.next();
        };
        edge(turn(surface,{0,0,.096f}),span,true,oldSpan);
        edge(turn(small,{0,0,length-.086f}),out-.093f);
        edge(turn(surface,{out+.093f,0,length-.086f}),span-out-.093f,false,oldSpan-out-.093f);
        for(float x:{.099f,span-.099f})
            edge(turn(x<out?small:surface,{x,0,.195f})*rotY(-PI*.5f),length-.379f);
        if(abutment) {
            // Run the foot of the wall along the actual fall of the
            // deck. Bury the inner edge of each short patch of flashing
            // in the wall. The drip edge projects past the clay kerb.
            float q=abutment,x=q>0?0:span;
            Affine a=turn(q>0?small:surface,{x,0,0});
            block(lean,a,{q*.096f,.194f,length*.5f},{.225f,.417f,length+.009f},
                  MUD_BRICK,0xdcc39d,.011f);
            block(lean,a,{q*.108f,.403f,length*.5f},{.248f,.086f,length+.014f},
                  PLASTER,0xebd6bc,.012f);
            int n=int(ceilf(length/.456f));
            for(int i=0;i<n;i++) {
                auto cap=turn(a,{q*.116f,.459f,length*(i+.5f)/n})*rotZ(-q*.372f);
                block(lean,cap,{},{.398f,.054f,length/n-.002f},TERRACOTTA,
                      shade(clay,plaster.range(.83f,1.17f)),.009f);
                block(lean,cap,{q*.183f,-.025f,0},{.029f,.038f,length/n-.003f},
                     TERRACOTTA,clay,.005f);
            }
        }
        auto spout=turn(surface,{out,0,length});
        auto trough=turn(spout,{0,-.019f,0})*rotX(.085f);
        auto conduit=mesh(446127,[] {
            Mesh m;
            std::vector<V3> grid;
            // A bedded apron at the intake, rolled rims on the cheeks
            // and a thicker free end with a hanging drip below it.
            for(int j=0;j<=25;j++) {
                float z=mix(.554f,-.242f,j/25.f);
                float t=saturate((z+.236f)*13);
                float bead=.006f*expf(-4800*(z-.525f)*(z-.525f));
                float cheek=.011f+.066f*t;
                for(float s:{-1.f,1.f}) for(int k=0;k<8;k++) {
                    int u=s>0?k:7-k;
                    float x[]={.012f,.039f,.048f,.062f,.072f,.078f,.083f,.091f};
                    float y[]={.006f,.009f,.013f,.019f,.039f,.054f,cheek,cheek-.003f};
                    float spread=saturate((-z-.182f)*17.f)*.042f;
                    grid.push_back({s*(x[u]+bead+spread),u<6?y[u]*(.18f+.82f*t):y[u],z});
                }
            }
            geo::sheet(m,16,26,grid,.022f,TERRACOTTA);
            geo::beam(m,{-.061f,-.009f,.531f},{.06f,-.009f,.531f},.03f,.029f,TERRACOTTA,.006f);
            return m;
        });
        place(roof,conduit,trough,clay);
        timber(roof,spout,{0,-.171f,-.241f},{0,-.123f,.425f},.132f,.111f,timberTint);
        timber(roof,trough,{0,-.044f,.063f},{0,-.027f,.422f},.105f,.043f,timberTint);
        if(!views["deck"]&&p.id>=70) {
            views["deck"]=p.id;
            view("deck-face",g,{.5f*span,4.523f,length+6.81f},{.5f*span,-.881f,length-.58f},49);
            view("deck-oblique",g,{-.78f,4.23f,.721f},{span*.29f,0,.47f*length},58);
            view("deck-join",spout,{.472f,.062f,1.062f},{0,-.071f,.188f},41);
            view("deck-detail",spout,{-.386f,.312f,.669f},{0,.006f,.019f},36);
            view("outlet-face",spout,{.151f,.203f,-.784f},{0,.029f,.086f},33);
            view("outlet-oblique",spout,{-.251f,.547f,-.141f},{0,.014f,-.059f},45);
            view("outlet-join",spout,{.284f,-.249f,.753f},{0,-.104f,.273f},33);
            view("outlet-detail",spout,{-.086f,.041f,.817f},{0,-.03f,.253f},31);
        }
    };
    bool plasterRoof=!sacred&&(p.id==27||p.id==64||p.id==68||p.id==21||p.id==32||
        p.id==147||p.id==152||p.id==221||p.id==242||p.id==240||p.id==149||
        (p.id!=28&&p.id!=30&&craft.chance(hillside?.31f:dense?.243f:.189f)));
    // The room at the narrow end of a range can continue above its
    // neighbours as a tall ventilated workroom. Raise the return wall
    // directly on the spine. A light timber band runs between the
    // solid ends. The windward panels are screened with split poles.
    auto fanlight=[&](Affine g,float span,float d,float h) {
        if(audit) std::fprintf(stderr,"fanlight %d %.3f x %.3f lift %.3f\n",p.id,span,d,h);
        Tint wash=mason.chance(.54f)?0xfff7ed:0xb2a598;
        Tint oak=shade(timberTint,mason.range(.66f,.93f));
        float sill=std::min(h*.285f,mason.range(.218f,.556f));
        for(float x:{.18f,span-.18f}) {
            block(lean,g,{x,h*.5f-.003f,d*.5f},{.36f,h+.012f,d-.703f},PLASTER,wash);
            for(float z:{.471f,d-.471f}) {
                block(lean,g,{x,h-.107f,z},{.387f,.222f,.237f},LIMESTONE,0xc4b49c,.015f);
                timber(lean,g,{x,.011f,z},{x,h-.18f,z},.174f,.177f,oak);
            }
        }
        for(int dir:{-1,1}) {
            auto a=dir>0?turn(g,{0,0,d}):g*back({span,0,0});
            float end=mason.range(.42f,.81f);
            for(float x:{end*.5f,span-end*.5f})
                block(lean,a,{x,.5f*h-.106f,-.18f},{end,h-.193f,.36f},PLASTER,wash,.008f);
            int count=std::max(2,int(ceilf((span-end*2)/mason.range(1.55f,2.21f))));
            float bay=(span-2*end)/count;
            timber(lean,a,{0,h-.102f,-.172f},{span,h-.102f,-.172f},.35f,.211f,oak);
            block(lean,a,{span*.5f,sill*.5f-.006f,-.18f},{span-end*2+.007f,sill+.011f,.36f},
                  MUD_BRICK,0xe0ccbb,.006f);
            timber(lean,a,{end-.144f,sill+.035f,-.135f},{span-end+.144f,sill+.035f,-.135f},
                   .344f,.102f,oak);
            for(int j=0;j<=count;j++) {
                float x=end+bay*j;
                float b=sill+.091f,t=h-.205f;
                block(lean,a,{x,b+.019f,-.138f},{.251f,.07f,.284f},LIMESTONE,0xdaced1,.009f);
                timber(lean,a,{x,b-.064f,-.133f},{x,h-.111f,-.133f},.204f,.179f,oak);
                block(lean,a,{x,t-.028f,-.135f},{.29f,.083f,.272f},WOOD,timberTint,.009f);
                for(float y:{b-.045f,t+.061f}) {
                    timber(lean,a,{x,y,-.35f},{x,y,.042f},.032f,.031f,oak);
                    block(lean,a,{x,y,.043f},{.037f,.055f,.012f},DARK_WOOD,WHITE,.002f);
                }
                if(!j) continue;
                if(t-b>.786f&&bay>1.11f)
                    for(int s:{-1,1}) {
                        float u=s>0?x-bay:x;
                        timber(lean,a,{u,t-.417f,-.084f},{u+.384f*s,t+.017f,-.084f},
                               .103f,.091f,oak);
                    }
                if(dir>0&&mason.chance(.61f)) continue;
                for(float y:{b+.088f,t-.092f})
                    timber(lean,a,{x-bay,y,-.214f},{x,y,-.214f},.077f,.061f,timberTint);
                int l=int(bay/mason.range(.104f,.182f));
                for(int i=1;i<l;i++) {
                    float u=x-bay+i*bay/l;
                    timber(lean,a,{u,b-.031f,-.194f},{u+mason.range(-.022f,.022f),t+.024f,-.194f},
                           .054f,.043f,shade(timberTint,mason.range(.7f,1.18f)));
                }
            }
            if(dir<0&&!views["fan"]) {
                views["fan"]=p.id;
                auto seat=turn(a,{end+bay,h-.21f,0});
                view("fan-face",a,{span*.5f,5.52f,6.16f},{span*.5f,1.11f,0},61);
                view("fan-oblique",a,{-3.81f,6.749f,5.91f},{span*.43f,.25f,-1},51);
                view("fan-join",seat,{.59f,-.54f,1.287f},{.05f,-.04f,-.081f},38);
                view("fan-detail",seat,{-.415f,-.57f,-.839f},{.013f,-.083f,-.227f},41);
            }
        }
    };
    // Let the earlier footprint keep its inclined clay catchment
    // and its own spout. One end was subsequently re-roofed across
    // the old ridge. Elsewhere a continuous tiled rake steps down
    // alongside the new outer wall.
    bool dividedRoof=!annex&&!sacred&&!broken&&crown>9.49f&&p.id!=194&&p.id!=195&&p.id!=64&&
        (p.id==21||p.id==29||p.id==10||p.id==143||p.id==242||
         (!descending&&mason.chance(hillside?.79f:quay?.52f:.388f)));
    if(dividedRoof&&plasterRoof&&!descending) {
        float w=highWidth,l=lowWidth;
        float y=mason.range(1.08f,2.26f);
        auto upper=turn(high,{highX,top,0});
        fanlight(upper,w,depth,y);
        bool along=mason.chance(.28f);
        kit.roof(turn(upper,{w*.5f,y,depth*.5f})*rotY(along?0:.5f*PI),lean,
            {along?w:depth,along?depth:w,mason.range(.211f,.357f),verge,false,
             house.mat,.234f,-1,batch,salt(),timberTint,house.tint});
        clayDeck(turn(high,{lowX,top,0}),l,depth,west?1:-1,crown);
        // The lead-free seal laps the raised clay edge at this wall.
        auto seam=turn(high,{west?highWidth:lowWidth,top,0});
        float q=west?1:-1;
        if(!views["halfdeck"]) {
            views["halfdeck"]=p.id;
            view("halfdeck-face",seam,{q*5.681f,5.81f,depth+9.341f},{0,.482f,depth*.46f},54);
            view("halfdeck-oblique",seam,{q*3.413f,4.471f,-6.28f},{0,.481f,depth*.38f},54);
            view("halfdeck-join",seam,{q*1.272f,1.321f,.424f},{0,.755f,1.2f},44);
            view("halfdeck-detail",seam,{q*.832f,.695f,1.921f},{q*.15f,.813f,1.19f},41);
        }
    } else
    if(descending) {
        // A long one-way rake over both rooms. The upper course and
        // timber bond rise with the high side. End infills have the
        // same slope as the tile support. A drip clears the low edge.
        ++endfall;
        float run=depth;
        float fall=renewal.range(.168f,.286f);
        float step=run*fall;
        Affine foot=towardCourt?high:high*back({crown,0,depth});
        block(lean,foot,{.5f*crown,top+.5f*step-.005f,.18f},
              {crown,step+.01f,.36f},house.mat,house.tint,.003f);
        timber(lean,foot,{0,top+.063f,.104f},{crown,top+.063f,.104f},.214f,.129f,timberTint);
        for(float x:{.15f,crown-.15f}) {
            timber(lean,foot,{x,top-.123f,.144f},{x,top+step,.144f},.173f,.178f,timberTint);
            timber(lean,foot,{x,top+.063f,.11f},{x,top+.063f,run-.103f},.154f,.132f,timberTint);
        }
        kit.roof(turn(foot,{.5f*crown,top,.5f*depth}),lean,
             {crown,depth,fall,verge,true,house.mat,.26f,.227f,batch,clay,timberTint,house.tint});
        barrier(turn(foot,{.5f*crown,top,depth}),lean,crown,fall,false);
        barrier(foot*back({.5f*crown,top+step,0}),lean,crown,fall,true);
        if(p.id==244) {
            auto g=turn(foot,{crown,top,depth});
            view("shoe-face",g,{.781f,.229f,1.007f},{-.119f,.219f,0},39);
            view("shoe-join",g,{-.531f,-.102f,.582f},{-.139f,.209f,.009f},39);
            view("shoe-detail",g,{-.352f,.127f,.237f},{-.119f,.227f,.027f},28);
            auto b=foot*back({crown,top+step,0});
            view("shoe-oblique",b,{.436f,-.053f,.801f},{.206f,.153f,.024f},43);
        }
    } else if(broken||dividedRoof) {
        auto previousBuild=build,previousRenewal=renewal;
        ++returns;
        float fall=build.range(.164f,.292f);
        if(dividedRoof) fall=mason.range(.159f,.221f);
        if(p.id==29) fall=.169f;
        float rise=fall*lowWidth;
        lift=rise+build.range(.688f,1.213f);
        if(dividedRoof) {
            lift=rise+mason.range(.628f,1.312f);
            if(p.id==29) lift=rise+.593f;
            fanlight(turn(high,{highX,top,0}),highWidth,depth,lift);
        } else {
            highBay(turn(high,{highX,top,0}),highWidth,depth,lift,house,lean);
            if(!tall&&(p.id==30||p.id==17||p.id==32||(!hillside&&mason.chance(.332f)))) {
                float add=p.id==30?.652f:mason.range(.172f,.568f);
                auto collar=turn(high,{highX,top+lift,0});
                for(float z:{.18f,depth-.18f})
                    block(lean,collar,{.5f*highWidth,.5f*add-.002f,z},
                          {highWidth,add+.005f,.36f},PLASTER,0xe4d1b4);
                for(float x:{.18f,highWidth-.18f})
                    block(lean,collar,{x,.5f*add-.002f,depth*.5f},
                          {.36f,add+.005f,depth-.707f},PLASTER,0xe4d1b4);
                lift+=add;
            }
        }
        bool along=build.chance(.72f);
        if(p.id==30) along=false;
        if(p.id==63||p.id==65||p.id==28||p.id==32) along=false;
        auto rafters=turn(high,{highX+.5f*highWidth,top+lift,.5f*depth});
        bool leanBay=renewal.chance(.48f);
        if(dividedRoof) { leanBay=false; along=mason.chance(.248f); }
        if(p.id==29||p.id==143||p.id==245||p.id==63) along=true;
        if(p.id==30) leanBay=false;
        if(p.id==63||p.id==65||p.id==28||p.id==32) leanBay=false;
        float upperPitch=leanBay?0:build.range(.232f,.344f);
        if(!leanBay&&p.id!=28) upperPitch=mason.range(.185f,.382f);
        if(p.id==29) upperPitch=.182f;
        if(p.id==30) upperPitch=.405f;
        if(leanBay) {
            ++rooms;
            float slope=renewal.range(.174f,.261f);
            block(lean,rafters,{0,.5f*slope*depth,.18f-.5f*depth},
                  {highWidth,slope*depth,.36f},house.mat,house.tint,.003f);
            kit.roof(rafters,lean,{highWidth,depth,slope,verge,true,house.mat,
                      .255f,.21f,batch,clay,timberTint,house.tint});
            barrier(turn(rafters,{0,0,depth*.5f}),lean,highWidth,slope,false);
            barrier(turn(rafters,{0,depth*slope,-depth*.5f})*rotY(PI),lean,highWidth,slope,true);
        } else if(plasterRoof) {
            clayDeck(turn(high,{highX,top+lift,0}),highWidth,depth);
        } else kit.roof(rafters*rotY(along?0:.5f*PI),lean,
            {along?highWidth:depth,along?depth:highWidth,upperPitch,
             verge,false,house.mat,.27f,-1,batch,clay,timberTint,house.tint});
        float q=west?1:-1,x=west?highWidth:lowWidth;
        float ledger=top+rise;
        timber(lean,high,{x+.1f*q,ledger-.082f,.018f},{x+.1f*q,ledger-.082f,depth-.018f},
               .201f,.164f,timberTint);
        for(int j=0;j<=3;j++) {
            float z=mix(.19f,depth-.19f,j/3.f);
            timber(lean,high,{x-.27f,ledger-.132f,z},{x+.27f,ledger-.132f,z},
                   .131f,.137f,timberTint);
        }
        kit.roof(turn(high,{lowX+.5f*lowWidth,top,.5f*depth})*rotY(q*.5f*PI),lean,
            {depth,lowWidth,fall,.277f,true,house.mat,.173f,0,build.next(),
             shade(dividedRoof||mason.chance(.438f)?salt():clay,build.range(.74f,1.14f)),timberTint,house.tint});
        barrier(high*(west?rightSide({width,top,.5f*depth}):leftSide({0,top,.5f*depth})),
                lean,depth,fall,false);
        // Counterflash the tiled return into the bearing pier. Overlap
        // the lower pan heads with the downward-facing edge of the lip.
        auto tuck=turn(high,{x,ledger,.5f*depth})*rotY(q*.5f*PI);
        timber(lean,tuck,{-.5f*depth-.082f,.277f,.013f},{.5f*depth+.092f,.277f,.013f},
               .157f,.21f,timberTint);
        int n=int(ceilf(depth/.516f));
        for(int j=0;j<n;j++) {
            auto cap=turn(tuck,{mix(-.5f*depth-.115f,.5f*depth+.115f,(j+.5f)/n),.396f,.08f})*
                       rotX(.301f);
            block(lean,cap,{},{(depth+.23f)/n-.002f,.043f,.331f},
                   TERRACOTTA,shade(clay,1.07f),.008f);
        }
        if(!along&&!leanBay&&!plasterRoof) {
            // A shaped corbel and twin cheek pins support the nose
            // of the ridge where the two spandrels meet.
            for(int dir:{-1,1}) {
                auto nose=turn(rafters,{0,0,.5f*depth*dir})*rotY(dir<0?PI:0);
                timber(lean,nose,{-.5f*highWidth,.057f,.013f},{.5f*highWidth,.057f,.013f},
                       .068f,.124f,timberTint);
                float apex=.5f*highWidth*upperPitch;
                auto support=turn(nose,{0,apex,0});
                block(lean,support,{0,-.217f,.018f},{.273f,.121f,.251f},LIMESTONE,0xc4ae91,.012f);
                timber(lean,support,{0,-.19f,.039f},{0,.068f,.173f},.157f,.136f,timberTint);
                timber(lean,support,{0,.05f,-.163f},{0,.05f,.238f},.211f,.098f,timberTint);
                for(float x:{-.057f,.057f})
                    block(lean,support,{x,.052f,.234f},{.029f,.028f,.027f},DARK_WOOD,WHITE,.004f);
                if(dir==1&&p.id==28) {
                    views["nose"]=p.id;
                    view("nose-face",support,{.374f,.408f,2.451f},{0,-.219f,.178f},45);
                    view("nose-join",support,{.467f,-.374f,.674f},{0,-.131f,.093f},42);
                }
            }
        }
        if(dividedRoof) {build=previousBuild;renewal=previousRenewal;}
    } else if(plasterRoof) {
        clayDeck(turn(high,{0,top,0}),crown,depth);
    } else {
        kit.roof(crest,crossRoof?altRoof:roof,{crossRoof?depth:crown,crossRoof?crown:depth,
                 pitch,verge,false,house.mat,.294f,-1,batch,clay,timberTint,house.tint});
        // Parge the wall plate on the bedroom side between the feet
        // of the rafters. Pack the top edge against the roof boards.
        float length=crossRoof?depth:crown,span=crossRoof?crown:depth;
        for(float sign:{-1,1}) {
            float h=.269f+.227f*pitch;
            block(mortar,crest,{0,.5f*h-.005f,sign*(span*.5f-.221f)},
                {length-.37f,h+.01f,.048f},house.mat,house.tint,.006f);
        }
    }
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
    float beamTop=tall?upper-.24f:height-.734f-.249f*veranda;
    if(shadeCourt) {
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

    // A seaward shade above the upper gallery. Posts bear over the
    // lower line on the foot of the guard. House the high rail in a
    // row of wall sockets, shoulder the near beam and pin both cheeks.
    bool balcony=tall&&height>=2.868f&&!sacred&&
        (p.id==240||p.id==242||p.id==234||p.id==231||p.id==158||p.id==27);
    bool secondRoof=!balcony&&tall&&!sacred&&height>2.981f&&
        (hillside||dense||mason.chance(.473f));
    // Keep the existing broad-crown envelopes above these three beds.
    if(p.id==47||p.id==87||p.id==147) secondRoof=false;
    balcony|=secondRoof;
    float bx0=0,bx1=0,by=0;
    if(balcony) {
        ++porchRoof;
        bx0=p.id==240?2.754f:secondRoof?mason.range(.31f,2.38f):.28f;
        bx1=head-.158f;
        float span=bx1-bx0;
        float slope=p.id==242?.233f:.173f;
        float highSeat=height-.432f;
        float lowSeat=highSeat-slope*(veranda-.095f);
        by=drop+upper+lowSeat;
        float z=edge-.12f;
        Affine deck=turn(f,{0,upper+drop,0});
        auto wood=shade(timberTint,.718f);
        timber(landing,deck,{bx0-.162f,highSeat-.091f,eave+.091f},
               {bx1+.191f,highSeat-.091f,eave+.091f},.18f,.182f,wood);
        timber(landing,deck,{bx0-.119f,lowSeat-.083f,z},
               {bx1+.124f,lowSeat-.083f,z},.212f,.166f,wood);
        int bays=std::max(2,int(ceilf(span/(p.id==242?1.684f:2.312f))));
        for(int i=0;i<=bays;i++) {
            float x=mix(bx0,bx1,float(i)/bays);
            timber(landing,deck,{x,highSeat-.125f,eave-.205f},
                   {x,highSeat-.125f,eave+.236f},.113f,.128f,wood);
            block(landing,deck,{x,.051f,z},{.182f,.111f,.213f},DARK_WOOD,wood,.008f);
            timber(landing,deck,{x,.061f,z},{x,lowSeat-.039f,z},.138f,.15f,wood);
            for(int s:{-1,1}) if(s==1?i<bays:i>0) {
                timber(landing,deck,{x,lowSeat-.623f,z},
                       {x+s*.423f,lowSeat-.113f,z},.094f,.089f,timberTint);
            }
            auto pin=mesh(419200,[]{
                Mesh m;
                geo::post(m,{0,0,-.117f},{0,0,.136f},.013f,.011f,DARK_WOOD,12,.002f);
                geo::block(m,{0,.009f,.117f},{.012f,.061f,.012f},WOOD,.002f);
                return m;
            });
            for(float y:{.087f,.816f,lowSeat-.091f}) place(landing,pin,turn(deck,{x,y,z}));
        }
        kit.roof(turn(deck,{.5f*(bx0+bx1),lowSeat,eave+.5f*(veranda-.095f)}),cover,
              {span+.218f,veranda-.095f,slope,.215f,true,INHERIT,.176f,0,
               secondRoof?mason.next():renewal.next(),secondRoof?salt():shade(clay,.816f),wood,house.tint});
    }

    // A separately fired tiled wing turns the corner of the court.
    // The inner leaf opens against a clear side wall, leaving the outer
    // plastered screen and the offset door unobstructed.
    // Several shore households have given up the outer end of their
    // store to make a sheltered loading space. The older lane wall
    // retains its door and its drain. Narrower jamb returns fit the
    // shorter wing. Preserve the sill of every working lamp.
    float recess=p.id==142?1.44f:p.id==161?1.031f:p.id==240?1.168f:
                 p.id==242?1.027f:p.id==258?1.166f:p.id==260?1.063f:0;
    float end=front-recess;
    float oldDepth=wingDepth;
    wingDepth=end-start;
    if(recess>0) ++recessed;
    float wx=clear+wing*.5f,midZ=.5f*(start+end);
    auto shop=window(wing*.5f,r.range(1.23f,1.45f),r.range(.74f,.995f),.921f);
    if(!shop.left&&mason.chance(.494f)) {
        shop.left=mason.range(.483f,1.527f);
        shop.right=mason.range(.091f,1.498f);
        shop.unlit=true;
    }
    wall(r,turn(f,{clear,0,end}),wing,wingHeight,face,sillH,{shop},timberTint);
    // A light shade for the front workroom. The brackets are socketed
    // into the jambs outside the shutter sweep. Leave the head clear
    // and turn the split battens into the outer rail.
    if(!recess&&!sacred&&wingHeight>shop.bottom+shop.h+.542f&&mason.chance(.63f)) {
        float y=shop.bottom+shop.h+.402f;
        float span=shop.w+mason.range(.942f,1.813f);
        float slope=mason.range(.224f,.339f),reach=mason.range(.549f,.766f);
        auto hood=turn(f,{wx,y,end})*rotX(slope);
        auto shadeWood=shade(timberTint,.797f);
        for(float s:{-1,1}) {
            float x=s*(span*.5f-.204f);
            timber(shutter,hood,{x,-.058f,-.271f},{x,-.058f,reach-.093f},
                   .099f,.108f,shadeWood);
            timber(shutter,hood,{x,-.595f,.042f},{x,-.078f,reach-.217f},
                   .084f,.086f,shadeWood);
            block(shutter,hood,{x,-.536f,.113f},{.152f,.171f,.239f},WOOD,timberTint);
            timber(shutter,hood,{x,-.046f,reach-.162f},{x,.108f,reach-.162f},
                   .027f,.031f,DARK_WOOD);
        }
        for(float z:{.009f,reach-.162f})
            timber(shutter,hood,{-.5f*span,.019f,z},{.5f*span,.019f,z},
                   .091f,.061f,timberTint);
        int n=int(ceilf(span/.09f));
        for(int i=0;i<n;i++) {
            float x=span*((i+.5f)/n-.5f);
            timber(shutter,hood,{x,.064f,-.05f},{x,.064f,reach+mason.range(-.026f,.026f)},
                   span/n-.013f,.035f,shade(timberTint,mason.range(.733f,1.18f)));
        }
        if(!views["slats"]&&p.id>60) {
            views["slats"]=p.id;
            view("slats-face",hood,{.218f,-1.37f,2.366f},{0,-.673f,.228f},54);
            view("slats-oblique",hood,{-1.892f,.44f,1.664f},{0,-.221f,.163f},54);
            auto seat=turn(hood,{span*.5f-.204f,-.058f,reach-.162f});
            view("slats-join",seat,{.346f,-.562f,.458f},{0,-.125f,-.153f},48);
            view("slats-detail",seat,{.229f,.298f,.358f},{0,.119f,.013f},41);
        }
    }
    wall(r,f*back({width,0,start}),wing,wingHeight,face,sillH,{},timberTint);
    float ratio=(wingDepth-.72f)/(oldDepth-.72f);
    auto fit=scale({ratio,1,1});
    wall(r,f*leftSide({clear,0,start+thick})*fit,oldDepth-.72f,wingHeight,face,sillH,
         {doorway(.5f*oldDepth-.36f,1.187f,sill,true)},timberTint);
    wall(r,f*rightSide({width,0,end-thick})*fit,oldDepth-.72f,wingHeight,face,sillH,
         {window(oldDepth*.49f-.36f,1.49f,.674f,.674f,true)},timberTint);
    if(recess>0) {
        // Return the court boundary only as far as the door wall.
        wall(renewal,f*leftSide({clear,0,end}),recess-.36f,
             std::min(wingHeight,gateHeight),face,sillH,{},timberTint);
        cap(renewal,f*leftSide({clear,0,end}),recess-.36f,std::min(wingHeight,gateHeight));
        int n=p.id==161||p.id==260?2:3;
        for(int i=0;i<n;i++) {
            V3 pos{clear+.76f+.595f*i,0,end+.387f};
            prop(renewal,f,pos,i==1?Item::Freight:i==0?Item::Sack:Item::Bale,
                 stores,renewal.range(-.35f,.38f));
        }
    }
    float wingRise=sacred || !build.chance(dense?.61f:.34f)?0.f:build.range(.89f,1.731f);
    if(quay) {
        wingRise=p.id==162?1.639f:p.id==240?1.174f:p.id==244?1.771f:0;
        transverse=p.id!=164&&p.id!=244;
    }
    if(wingRise>0) {
        ++lights;
        highBay(turn(f,{clear,wingHeight,start}),wing,wingDepth,wingRise,face,sheds);
    }
    float wingPitch=r.range(.26f,.396f);
    uint32_t wingSeed=r.next();
    Tint wingClay=shade(clay,r.range(.81f,1.17f));
    if(firingDay.chance(.587f)) wingClay=kiln();
    if(mason.chance(.466f)) wingClay=salt();
    bool lowShed=!wingRise && !sacred && yards.chance(.49f);
    if(!sacred&&renewal.chance(.429f)) wingPitch=renewal.range(.177f,.255f);
    bool shedToStreet=!sacred&&!wingRise&&(quay?recess>0||p.id==243:renewal.chance(.363f));
    if(shedToStreet) {
        ++endfall;
        lowShed=false;
        float rise=wingDepth*(wingPitch=renewal.range(.185f,.256f));
        block(sheds,f,{wx,wingHeight+.5f*rise-.005f,start+.18f},
              {wing,rise+.01f,.36f},face.mat,face.tint,.004f);
        kit.roof(turn(f,{wx,wingHeight,midZ}),sheds,{wing,wingDepth,wingPitch,
              recess>0?.59f:.281f,true,face.mat,.247f,.212f,wingSeed,wingClay,timberTint,face.tint});
        barrier(turn(f,{wx,wingHeight,end}),sheds,wing,wingPitch,false);
        barrier(f*back({wx,wingHeight+rise,start}),sheds,wing,wingPitch,true);
    } else
    if(lowShed) {
        ++slopes;
        float h=wing*wingPitch;
        block(sheds,f,{width-.18f,wingHeight+.5f*h-.004f,midZ},
              {thick,h+.008f,wingDepth},face.mat,face.tint,.008f);
        kit.roof(turn(f,{wx,wingHeight,midZ})*rotY(-PI*.5f),sheds,
             {wingDepth,wing,wingPitch,.322f,true,face.mat,.228f,.215f,
              wingSeed,wingClay,timberTint,face.tint});
        barrier(f*leftSide({clear,wingHeight,midZ}),sheds,wingDepth,wingPitch,false);
        barrier(f*rightSide({width,wingHeight+h,midZ}),sheds,wingDepth,wingPitch,true);
        if(p.id>95&&!views["heel"]) {
            views["heel"]=p.id;
            auto g=f*leftSide({clear,wingHeight,midZ});
            float side=.5f*wingDepth-.119f;
            view("heel-face",g,{.057f,-.044f,1.715f},{0,.108f,.044f},43);
            view("heel-oblique",g,{side+.531f,-.179f,.99f},{side,.209f,0},44);
            view("heel-join",g,{side-.42f,-.003f,.51f},{side,.226f,.017f},34);
            view("heel-detail",g,{side-.144f,.241f,.258f},{side,.237f,.059f},36);
        }
    } else if(!sacred&&craft.chance(quay?.391f:.273f)) {
        clayDeck(turn(f,{clear,wingHeight+wingRise,start}),wing,wingDepth);
    } else kit.roof(turn(f,{wx,wingHeight+wingRise,midZ})*rotY(transverse?0.f:PI*.5f),sheds,
             {transverse?wing:wingDepth,transverse?wingDepth:wing,wingPitch,
              .255f,false,face.mat,.228f,-1,wingSeed,wingClay,timberTint,face.tint});
    // A pinned heel on a rough stone pad covers each joint between
    // the end of a gable tie and the longitudinal timber bond.
    for(float s:{-1,1}) {
        float x=wx+s*(wing*.5f-.188f);
        float y=wingHeight+wingRise;
        if(lowShed&&s>0) y+=wing*wingPitch;
        int v=renewal.index(8);
        auto id=mesh(423200+v,[&]{
            Mesh m;
            Rng rng(47+v);
            geo::ashlar(m,{0,-.063f,-.084f},{.265f,.128f,.251f},LIMESTONE,rng.next(),.009f,0xcdbda8);
            geo::beam(m,{0,.064f,-.285f},{0,.064f,rng.range(.083f,.17f)},.178f,.137f,WOOD,.008f);
            geo::post(m,{0,-.101f,.041f},{0,.165f,.041f},.014f,.012f,DARK_WOOD,10,.002f);
            geo::block(m,{0,.149f,.042f},{.088f,.013f,.014f},WOOD,.002f);
            return m;
        });
        place(sheds,id,turn(f,{x,y,end}));
    }
    prop(r,f,{width-.856f,0,start+1},Item::Jar,pottery,r.unit(),1.05f);
    prop(r,f,{width-.781f,0,start+1.57f},Item::Jar,pottery,r.unit(),.84f);
    prop(r,f,{width-(recess>0?1.565f:.902f),0,end-.966f},Item::Hydria,water,r.unit());
    // A narrow service aisle or a private corner behind a light
    // partition. Keep both door swings and the gable window clear.
    bool divided=wingDepth>4.93f && wing>3.44f && yards.chance(.76f);
    float screenZ=start+1.31f;
    if(divided) {
        ++screens;
        float tip=width-1.52f;
        float x=clear+.35f;
        float top=std::min(2.193f,wingHeight-.26f);
        for(float h:{.277f,.899f,top-.072f})
            timber(sill,f,{x,h,screenZ},{tip+.071f,h,screenZ},.124f,.127f,timberTint);
        for(float u:{tip,x+.065f}) {
            block(sill,f,{u,.097f,screenZ},{.192f,.207f,.211f},LIMESTONE,0xaaa090,.013f);
            timber(sill,f,{u,.186f,screenZ},{u,top+.063f,screenZ},.117f,.107f,timberTint);
            // Short feet let air below the boarding. Drawbore the
            // tenon from both sides and pin the knee across its face.
            block(sill,f,{u,.2f,screenZ},{.16f,.036f,.174f},DARK_WOOD,timberTint,.004f);
            float s=u==tip?-1:1;
            timber(sill,f,{u,.252f,screenZ+.112f},{u+s*.427f,.886f,screenZ+.112f},
                   .047f,.094f,timberTint);
            for(float y:{.282f,.882f,top-.075f}) {
                auto wedge=mesh(417002,[]{
                    Mesh m;
                    geo::post(m,{0,0,-.084f},{0,0,.149f},.014f,.016f,DARK_WOOD,12,.003f);
                    geo::block(m,{.002f,0,.15f},{.02f,.005f,.009f},WOOD,.001f);
                    return m;
                });
                place(sill,wedge,turn(f,{u+(y==.282f?s*.016f:0),y,screenZ}));
                if(y==.882f) place(sill,wedge,turn(f,{u+s*.417f,y,screenZ}));
            }
        }
        timber(sill,f,{x+.071f,top-.117f,screenZ-.077f},{tip-.031f,.313f,screenZ-.077f},
               .045f,.114f,timberTint);
        int boards=int(ceilf((tip-x)/.178f));
        for(int i=0;i<boards;i++) {
            float w=(tip-x)/boards,u=x+(i+.5f)*w;
            block(sill,f,{u,.5f*top+.099f,screenZ+.077f},{w-.004f,top-.252f,.036f},
                  WOOD,shade(timberTint,yards.range(.73f,1.27f)),.003f);
            auto pin=mesh(417000,[]{
                Mesh m;
                geo::post(m,{0,0,-.078f},{0,0,.098f},.008f,.011f,DARK_WOOD,10);
                return m;
            });
            for(float h:{.279f,.899f,top-.081f}) place(sill,pin,turn(f,{u,h,screenZ}));
        }
        prop(yards,f,{clear+.9f,0,start+.84f},Item::Sack,stores,yards.range(-.48f,.38f),.93f);
        prop(yards,f,{clear+1.49f,0,start+.767f},Item::Bale,stores,yards.range(-.29f,.21f),.85f);
    }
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
    // The low saddle runs into an upstand where it meets the taller
    // wall. The rolled fillet lies over the last coping, with a pointed
    // return under the projecting stone and lime carried up the pier.
    auto cove=[&](Affine f) {
        int v=p.seed%11;
        auto id=mesh(452131+v,[&] {
            Rng g(13537+v*94);
            Mesh m;
            std::array<V3,8> prev{};
            for(int i=0;i<=24;i++) {
                float u=i/24.f,x=.397f-.417f*u;
                float h=.097f+.037f*sinf(u*PI)+g.range(-.002f,.002f);
                float d=.082f+.005f*sinf(12*u+v)+g.range(-.003f,.003f);
                std::array<V3,8> row{{
                    {x,h-.072f,-d*.63f},{x,h-.019f,-d*1.21f},
                    {x,h+.017f,-d},{x,h+.041f,-d*.51f},
                    {x,h+.071f,-d*.234f},{x,h+.103f+g.range(-.008f,.009f),-.005f},
                    {x,h+.119f,.012f},{x,h-.065f,.029f}}};
                for(int j=0;j<8;j++) {
                    int k=(j+1)%8;
                    if(i) m.quad(prev[j],prev[k],row[k],row[j],PLASTER,
                                 j==1||j==4?0xd2b37a:0xe3cdad);
                    if(!i||i==24) {
                        auto a=row[j],b=row[k];if(!i) std::swap(a,b);
                        m.tri({x,h,.002f},a,b,PLASTER,0xc7ba9e);
                    }
                }
                prev=row;
            }
            return m;
        });
        place(border,id,f,face.tint);
    };
    if(gateHeight>sideH+.307f) {
        auto corner=turn(f,{0,sideH,front-thick});
        cove(corner);
        if(p.id==117) {
            view("cove-join",corner,{.734f,.423f,-.447f},{.21f,.147f,-.044f},33);
            view("cove-detail",corner,{.146f,.337f,-.379f},{.207f,.171f,-.024f},32);
        }
    }
    if(!recess&&wingHeight+wingRise>gateHeight+.316f) {
        auto corner=f*rightSide({clear,gateHeight,front});
        cove(corner);
        if(p.id>=90&&!views["cove"]) {
            views["cove"]=p.id;
            view("cove-face",corner,{.23f,.534f,-1.774f},{.152f,.181f,.05f},59);
            view("cove-oblique",corner,{-.735f,.591f,-.732f},{.127f,.162f,-.004f},41);
        }
    }
    // Pier widths leave the old jamb, the washing-line seat and
    // the inspection channel intact.
    bool trade=quay&&p.id!=142&&p.id!=164&&p.id!=241&&p.id!=259;
    float l=trade?(p.id==161?6.48f:p.id==163?3.34f:p.id==240?3.18f:2.55f):0;
    float h=trade?gateX-1.469f:0;
    bool light=!trade&&gateHeight>2.42f&&gateX>5.43f&&craft.chance(hillside?.81f:.372f);
    if(light) {
        l=craft.range(2.39f,2.682f);
        h=std::min(l+craft.range(1.319f,2.822f),gateX-1.64f);
        wicket(turn(f,{0,0,front}),l,h);
    }
    wall(r,turn(f,{0,0,front}),clear,gateHeight,face,sillH,
         {{.90f,0,.28f,.216f,grate},doorway(gateX,r.range(1.29f,1.516f),entry,gateOpen)},timberTint,l,h,light);
    if(!trade) cap(r,turn(f,{0,0,front}),clear,gateHeight);
    else {
        // One stopped drip course over the old threshold. Opposite
        // the sink and the display, the wall ends at elbow height.
        // Cut the original number of stones for these two returns.
        cap(r,turn(f,{h,0,front})*scale({(clear-h)/clear,1,1}),clear,gateHeight);
        cap(renewal,turn(f,{0,0,front}),l,gateHeight);
        ++frontages;
        // Plank shelf seated across the reduced socle. A wide bay
        // has a second pair of posts, with housed tenons in the sill.
        // Faces to the west have lost their roof to the wind. There
        // only the shelf and a weathered return of the screen remain.
        bool awning=p.id!=162&&p.id!=242&&p.id!=257&&p.id!=260;
        int n=std::max(1,int(ceilf((h-l)/2.69f)));
        float eave=renewal.range(2.161f,2.39f);
        float span=h-l;
        float fall=renewal.range(.167f,.287f);
        float backZ=front-.852f;
        float peak=eave+.86f*fall;
        for(int j=0;j<n;j++) {
            float a=mix(l,h,float(j)/n),b=mix(l,h,float(j+1)/n);
            for(int k=0;k<3;k++) {
                float z=front+.039f-.233f*k;
                timber(arcade,f,{a,.818f,z},{b-.003f,.818f,z},.231f,.092f,
                       shade(timberTint,renewal.range(.713f,.997f)));
            }
            V3 centre{.5f*(a+b),.864f,front-.168f};
            auto load=p.id%3==0?Item::Onions:p.id%3==1?Item::Pomegranates:Item::Jar;
            prop(renewal,f,centre,load,stores,renewal.range(-.713f,.714f));
            if(b-a>1.69f) {
                prop(renewal,f,centre-X*.523f,Item::Jug,pottery,-.72f,.923f);
                if(renewal.chance(.54f)) prop(renewal,f,centre+X*.575f,Item::Basket,stores,.43f,.81f);
            }
        }
        for(int j=0;j<=n;j++) {
            float x=mix(l+.112f,h-.112f,float(j)/n);
            timber(arcade,f,{x,.699f,front-.629f},{x,.699f,front+.154f},.131f,.15f,timberTint);
            timber(arcade,f,{x,.379f,front-.277f},{x,.687f,front-.549f},.116f,.105f,timberTint);
            if(!awning) continue;
            kit.post(turn(f,{x,0,backZ}),arcade,
                    {peak-.174f,.14f,j?.414f:0.f,j<n?.414f:0.f,renewal.next(),timberTint});
            timber(arcade,f,{x,.768f,front-.073f},{x,eave-.087f,front-.073f},
                     .143f,.154f,timberTint);
            timber(arcade,f,{x,eave-.581f,front-.072f},{x,peak-.139f,backZ},
                     .107f,.106f,timberTint);
            for(int dir:{-1,1}) if((dir<0&&j)||(dir>0&&j<n))
                timber(arcade,f,{x,eave-.677f,front-.072f},{x+dir*.457f,eave-.119f,front-.072f},
                         .103f,.095f,timberTint);
            auto joint=mesh(419000,[]{
                Mesh m;
                geo::post(m,{0,0,-.124f},{0,0,.122f},.013f,.011f,DARK_WOOD,10,.002f);
                geo::block(m,{0,.004f,.108f},{.011f,.065f,.013f},WOOD,.002f);
                return m;
            });
            for(float at:{.824f,eave-.123f}) place(arcade,joint,turn(f,{x,at,front-.065f}));
        }
        if(awning) {
            for(int k:{0,1}) {
                float z=k?backZ:front-.073f,y=k?peak:eave;
                timber(arcade,f,{l-.137f,y-.083f,z},{h+.137f,y-.083f,z},.22f,.17f,timberTint);
            }
            kit.roof(turn(f,{.5f*(l+h),eave,front-.422f}),arcade,
                     {span+.071f,.86f,fall,.407f,true,INHERIT,.112f,.216f,
                       renewal.next(),shade(clay,.806f),timberTint,face.tint});
        }
    }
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
            // The cross pin is visible on the wall cleat and the
            // outside shoulder, even looking straight up the street.
            auto joint=mesh(413001,[]{
                Mesh m;
                geo::post(m,{-.089f,0,0},{.089f,0,0},.013f,.014f,DARK_WOOD,13,.002f);
                for(float sign:{-1,1})
                    geo::block(m,{.088f*sign,0,.001f},{.008f,.026f,.005f},WOOD,.001f);
                return m;
            });
            place(lintel,joint,turn(f,{x,low-.634f,front+.069f}));
            place(lintel,joint,turn(f,{x,low-.289f,front+reach-.098f}));
            place(lintel,joint,turn(f,{x,low-.23f,front+.046f}));
            block(lintel,f,{x,low-.604f,front+.038f},{.166f,.131f,.112f},
                  WOOD,timberTint,.009f);
            block(lintel,f,{x,low-.243f,front+reach+.079f},{.091f,.073f,.042f},
                  WOOD,timberTint,.005f);
            block(lintel,f,{x,low-.23f,front+reach+.102f},{.063f,.013f,.008f},
                  DARK_WOOD,timberTint,.002f);
            for(float y:{low-.512f,low-.347f}) {
                auto anchor=mesh(413002,[]{
                    Mesh m;
                    geo::post(m,{0,0,-.208f},{0,0,.12f},.009f,.013f,DARK_WOOD,9,.002f);
                    geo::block(m,{0,0,.096f},{.06f,.044f,.018f},WOOD,.005f);
                    return m;
                });
                place(lintel,anchor,turn(f,{x,y,front}));
            }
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
    // The invert falls from 3 mm below the yard to 55 mm below its
    // edge and discharges straight over the revetment. Leave a lip on
    // each side for the bars. The underside of the cover seats on wider
    // rebates through the gate wall.
    float reach=p.d-mouth+.017f;
    Affine run=turn(p.f,{runX,-.003f,mouth})*Affine{X,Y,Z-Y*(.052f/reach),{}};
    block(grate,run,{0,-.026f,reach*.5f},{.278f,.052f,reach+.004f},
          LIMESTONE,0x9d8c6f,.003f);
    for(int sign:{-1,1}) {
        float a=sign*.118f;
        block(grate,run,{a,.006f,.216f},{.045f,.015f,.432f},LIMESTONE,0xa89378,.002f);
        block(grate,run,{sign*.135f,.023f,.216f},{.016f,.038f,.432f},
              LIMESTONE,0xcfb28f,.003f);
        block(grate,run,{a,.018f,(reach+.419f)*.5f},{.047f,.047f,reach-.414f},
              LIMESTONE,0xbba187,.005f);
        block(grate,f,{.9f+a,.063f,front-.159f},{.046f,.164f,.412f},
              LIMESTONE,0xbca88f,.006f);
    }
    auto bars=mesh(368000,[]{
        Mesh m;
        for(int k=0;k<6;k++) {
            float z=.031f+.065f*k;
            geo::post(m,{-.127f,.024f,z},{.127f,.024f,z},.0107f,.0107f,BRONZE,12,.001f);
            for(float x:{-.112f,.112f}) geo::post(m,{x,.007f,z},{x,.036f,z},
                .0049f,.0059f,DARK_WOOD,9,.001f);
        }
        return m;
    });
    place(grate,bars,run);
    block(grate,f,{.9f,.177f,front-.161f},{.337f,.084f,.433f},LIMESTONE,0xd4c3ad,.008f);
    float opening=p.d-front-.002f-shift-skew*(gateX+left)-fabsf(skew);
    course(r,entry,turn(f,{gateX-.918f,-.111f,front+.002f}),Tread,1.836f,.139f,
           std::min(.72f,opening));
    float shelfX=gateX-1.94f;
    float room=p.d-front-shift-skew*(left+shelfX)-.72f*fabsf(skew);
    bool seat=room>.417f && site.chance(.784f);
    if(trade) seat=false;
    if(seat) {++benches;
        masonry(site,doorstep,turn(f,{shelfX-.614f,-.044f,front+.382f}),1.228f,
                .359f,.367f,Rubble,0xb8a48b);
        int cut=site.index(10);
        auto slab=mesh(432200+cut,[&]{return sittingStone(cut);});
        place(doorstep,slab,turn(f,{shelfX,0,front}));
        prop(site,f,{shelfX-.357f,.419f,front+.238f},Item::Jar,pottery,site.range(-1,1),.91f);
        prop(site,f,{shelfX+.019f,.419f,front+.186f},Item::Jug,pottery,.431f);
        if(site.chance(.58f))
            prop(site,f,{shelfX+.364f,.419f,front+.216f},Item::Bowl,bowl,2,.855f);
    }
    float pavement=p.d-front-std::abs(drift)-.042f;
    // Goods awaiting pickup at the wider recesses between wall and
    // street. Keep the drain and gate clear and the outer lane free.
    float limit=std::min((seat?shelfX-.86f:gateX-1.233f),3.92f);
    int goodsCount=0;
    float centreX=0;
    if(!trade && yards.chance(dense?.91f:.33f)) {
        for(float x=1.653f;x<limit-.29f;x+=.646f) {
            float room=p.d-front-shift-skew*(x+left)-.32f*fabsf(skew);
            if(room<.735f) continue;
            centreX+=x;
            switch((goodsCount++)%3) {
                case 0: prop(yards,f,{x,0,front+.33f},Item::Freight,stores,yards.range(-1,1));break;
                case 1: prop(yards,f,{x,0,front+.38f},Item::Pomegranates,stores,yards.range(-1,1),.91f);break;
                default: prop(yards,f,{x,0,front+.36f},Item::Bale,stores,yards.range(-.25f,.25f),.97f);
            }
        }
    }
    scatter(site,turn(f,{.226f,0,front+.009f}),gateX-1.4f,.92f,.9f-.226f,pavement);
    scatter(site,turn(f,{clear+.107f,0,front+.018f}),wing-.17f,.92f,-1,pavement);
    scatter(site,f*back({clear-.067f,0,front-thick-.01f}),clear-.39f,.92f,clear-.967f);
    scatter(site,turn(f,{.382f,0,edge+.014f}),a-stepWidth*.57f-.41f);
    scatter(site,turn(f,{a+stepWidth*.51f,0,edge+.009f}),clear-a-stepWidth*.58f);
    a=aim;
    // The swept passage flares at the step. Stow surplus food against
    // the riser in the shade outside the narrower line of footfall.
    float length=front-.468f-(edge+going*steps);
    if(length>.66f) {
        float dx=gateX-aim;
        int v=renewal.index(11);
        Affine walk{V3{dx*.79f,0,length*.812f},Y,X,{aim+.087f*dx,0,edge+going*steps+.076f*length}};
        place(revet,mesh(423300+v,[&]{return yard(v);}),f*walk);
    }
    if(aim+stepWidth*.5f+1.449f<clear && renewal.chance(.672f)) {
        float x=aim+stepWidth*.5f+.43f;
        float z=edge+.415f;
        prop(renewal,f,{x,0,z},renewal.chance(.45f)?Item::Sack:Item::Freight,stores,renewal.unit());
        if(clear-x>1.664f) {
            prop(renewal,f,{x+.581f,0,z-.015f},Item::Jar,pottery,renewal.unit());
            if(renewal.chance(.72f)) prop(renewal,f,{x+.46f,0,z+.497f},Item::Onions,stores,renewal.unit());
        }
    }

    // Three different uses of the watered corner. The warm fire is open
    // to the sky. The cistern receives a lifting jar. In other courts a
    // young tree grows out of a ring of renewed soil and a stone bed.
    float centre=.5f*(edge+front)-.08f;
    V3 focus{1.68f,0,centre};
    int use=r.index(100);
    bool fire=use<10,tree=use>=10&&use<38,draw=use>=41&&use<73;
    bool washing=!tree&&!draw&&!fire&&shadeCourt&&r.chance(.52f);
    if(audit) std::fprintf(stderr,"court %03d X %.3f Z %.3f depth %.2f front %.3f drift %.3f edge %.3f use %s gate %.2f clear %.2f wing %.2f step %.2f top %.2f loft %.2f partial %d divided %d\n",
        p.id,f.p.x,f.p.z,depth,front,f.x.z,edge,tree?"tree":washing?"line":draw?"well":fire?"fire":"free",gateX,clear,wing,aim,top,upper,annex,divided);
    if(tree||draw||fire) {
        int variant=r.index(8);
        auto rim=mesh(370000+(tree?0:draw?100:200)+variant,[&]{return ringwork(fire,draw,variant);});
        place(tree?planters:draw?well:kitchen,rim,turn(f,focus)*rotY(r.range(-.3f,.3f)));
        if(tree) anchor(f,"tree-court",focus+Y*.199f);
        if(fire) {
            anchor(f,"hearth",focus+Y*.235f);
            // A short reserve of split wood on two skids, out of
            // the rain track and the traffic to the stone stair.
            int mode=yards.index(6);
            auto pile=mesh(418100+mode,[&]{
                Mesh m;
                Rng wood(0x61144+mode);
                for(float z:{-.173f,.173f})
                    geo::beam(m,{-.235f,.029f,z},{.235f,.029f,z},.068f,.071f,BARK,.008f,0x987150);
                for(int j=0;j<4;j++) for(int i=0;i<5-j;i++) {
                    float x=(i-2+j*.5f)*.081f;
                    float y=.099f+j*.066f;
                    kindling(m,wood,{x,y,-wood.range(.219f,.285f)},{x+.005f,y,wood.range(.20f,.289f)},
                             wood.range(.044f,.051f));
                }
                return m;
            });
            place(kitchen,pile,turn(f,{.709f,0,edge+.609f}));
        }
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
    bool fresh=!washing&&!fire&&!draw&&!tree&&
        (quay||(!grown&&(!tall||inland)&&!sacred&&p.id!=135&&p.id%3!=1));
    bool wideCourt=p.id==161||p.id==142||p.id==64||p.id==67;
    if(fresh||wideCourt) {
        V3 bed{wideCourt?5.34f:1.722f,0,front-(tall||p.id==67?1.565f:1.974f)};
        int v=renewal.index(8);
        place(planters,mesh(370000+v,[&]{return ringwork(false,false,v);}),turn(f,bed));
        auto pos=point(f,bed+Y*.199f);
        newTrees.push_back({"tree-court",pos,0});
        if(audit) std::fprintf(stderr,"new tree %03d %.5f %.5f %.5f\n",p.id,pos.x,pos.y,pos.z);
        if(fresh) grown=false;
    }
    if(grown) {++trained;shadeVine(site,f,edge+.422f,front-.826f,p.id);}
    bool work=!fire&&!draw&&!tree&&!fresh&&site.chance(.804f);
    if(work) {++kitchens;
        int variant=site.index(5);
        auto bench=mesh(350000+variant,[&]{return trestle(false,variant);});
        Affine worktop=turn(f,{1.321f,0,centre})*rotY(.5f*PI);
        place(stool,bench,worktop);
        prop(site,worktop,{-.328f,.6795f,.047f},Item::Figs,fruit,.02f);
        prop(site,worktop,{.191f,.6795f,-.071f},Item::Jug,pottery);
        prop(site,worktop,{.499f,.6795f,.139f},Item::Bowl,bowl,.671f);
        place(bowl,mesh(432001,[]{return supper(1);}),turn(worktop,{.499f,.6795f,.139f}));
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
        railing(.234f,aim-.5f*stepWidth-.034f);
        railing(aim+.5f*stepWidth+.034f,tall?head-.026f:width-.213f);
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
    if(p.id==67) {
        V3 pos{5.34f,.199f,front-1.565f};
        four("towers",{half,8.114f,front+7.66f},{half,4.26f,centre},52,
             {-.51f,8.804f,front+2.27f},{half,3.115f,centre},56,
             pos+V3{1.674f,.836f,-1.63f},pos+Y*.22f,42,
             pos+V3{-.598f,.328f,-.633f},pos,31);
        views["towers"]=p.id;
    }
    if(trade&&p.id==239) {
        float mid=.5f*(l+h);
        four("arcade",{mid,1.863f,front+4.317f},{mid,1.51f,front},48,
             {l-1.48f,3.685f,front+1.934f},{mid,1.5f,front-.185f},55,
             {h-.62f,1.619f,front+.854f},{h-.11f,2.032f,front-.107f},43,
             {l+.619f,1.212f,front+.567f},{l+.138f,.845f,front-.091f},38);
        views["arcade"]=p.id;
    }
    if(p.id==162) {
        four("barter",{6.32f,1.69f,front+6.591f},{6.09f,1.632f,front},44,
             {2.38f,3.94f,front+2.12f},{4.681f,1.542f,front-.1f},51,
             {4.18f,.452f,front+.84f},{4.717f,.782f,front+.05f},34,
             {5.488f,1.58f,front+.682f},{5.547f,1.047f,front-.136f},44);
        views["barter"]=p.id;
    }
    if(p.id==240) {
        float x=clear+wing*.5f,z=front-recess;
        four("apron",{x-.536f,1.643f,front+4.283f},{x,2.03f,z},62,
             {x+3.542f,6.686f,front+3.25f},{x,2.11f,z-.341f},59,
             {x+.2f,.958f,front+.877f},{clear+.59f,.587f,z+.233f},49,
             {x+.078f,.356f,z+1.399f},{x-.568f,.123f,z+.47f},33);
        views["apron"]=p.id;
        if(balcony) {
            float at=.5f*(bx0+bx1);
            four("veranda",{at,by-.376f,front+3.263f},{at,by-.981f,edge},41,
                 {at+3.86f,by+1.823f,front+.372f},{at,by-.573f,edge-.638f},43,
                 {bx0+1.141f,by-1.085f,edge+1.233f},{bx0+.143f,by-.174f,edge-.096f},42,
                 {bx0-.623f,by-2.097f,edge+.544f},{bx0,by-2.023f,edge-.119f},35);
            views["veranda"]=p.id;
        }
    }
    if(p.id==161) {
        V3 pos{5.34f,.199f,front-1.565f};
        four("shorebed",{5.91f,7.614f,front+8.112f},{5.371f,3.331f,centre},48,
             {9.61f,8.71f,front+1.857f},{5.587f,2.72f,centre},56,
             pos+V3{1.14f,.653f,-1.76f},pos+Y*.12f,46,
             pos+V3{-.834f,.28f,-.516f},pos-Y*.023f,31);
        views["shorebed"]=p.id;
    }
    if(p.id==164) {
        four("yard",{a+.98f,7.544f,front+1.21f},{a,1.26f,centre},63,
             {clear-.732f,3.29f,front-1.12f},{a+.191f,1,edge+.517f},53,
             {a-1.223f,1.94f,front-1.042f},{a,.18f,edge+going*steps-.311f},49,
             {a+.815f,.531f,front-1.217f},{a+.031f,.028f,edge+going*steps+.041f},34);
        views["yard"]=p.id;
    }
    if(p.id==117) {
        auto inlet=f*leftSide({clear,0,midZ});
        view("inlet-face",inlet,{.152f,.913f,1.597f},{0,.627f,-.113f},51);
        view("inlet-oblique",inlet,{.416f,.567f,-1.602f},{-.17f,.237f,-.353f},44);
        view("inlet-join",inlet,{.132f,.174f,-.737f},{-.442f,.112f,-.65f},36);
        view("inlet-detail",inlet,{-.208f,.279f,.186f},{-.488f,.116f,-.306f},33);
        four("bond",{gateX-2.632f,.649f,front+1.873f},{2.234f,.528f,front},47,
             {1.716f,.876f,front+1.782f},{3.64f,.369f,front},44,
             {clear-.987f,.43f,midZ+1.194f},{clear,.26f,midZ+.712f},33,
             {clear-.386f,.339f,midZ+.718f},{clear,.335f,midZ+.887f},38);
        views["bond"]=p.id;
    }
    if(p.id==28&&broken) {
        float x=highX+highWidth*.5f;
        float ridge=drop+top+lift;
        four("brow",{half,ridge+1.341f,front+6.361f},{half,ridge-1.517f,eave-1.365f},49,
             {width+.194f,ridge+3.149f,front+1.09f},{half,ridge-1.526f,eave-.9f},52,
             {x-1.59f,ridge+.754f,eave+1.938f},{x,ridge+.164f,eave},41,
             {x+.626f,ridge+.497f,eave+.846f},{x,ridge+.461f,eave},31);
        views["brow"]=p.id;
    }
    if(p.id==244&&descending) {
        float peak=drop+top;
        four("slope",{half,peak+2.46f,front+5.547f},{half,peak-1.12f,eave-.869f},42,
             {half-6.941f,peak+4.287f,eave+3.336f},{half,peak,eave-1.591f},52,
             {width-2.378f,peak+1.253f,eave+.835f},{width-.18f,peak+.363f,eave-.077f},39,
             {width-.557f,peak+.261f,eave+.741f},{width-.155f,peak+.201f,eave-.012f},36);
        views["slope"]=p.id;
    }
    if(broken&&west&&selected("raised")) {
        float peak=drop+top+lift,x=highWidth;
        four("raised",{half,peak+2.083f,front+5.014f},{half,drop+2.23f,eave+.04f},57,
             {width-.33f,peak+3.115f,front+3.55f},{half,peak-2.33f,eave-1.211f},51,
             {x+2.131f,peak+.17f,eave+.568f},{x+.11f,peak-.58f,eave-.677f},46,
             {x-1.527f,peak-.255f,eave+1.275f},{x-1.167f,peak-lift*.52f,eave},48);
    }
    if(wingRise>1 && !shuttered && selected("vent")) {
        float h=wingHeight+wingRise;
        float x=clear+wing/(2*int(wing/2.04f));
        four("vent",{wx,2.385f,front+3.077f},{wx,h*.52f,front},87,
             {clear-2.71f,h+1.861f,front+3.55f},{wx,h-.939f,midZ},54,
             {x-.723f,wingHeight+.73f,front+1.286f},{x,wingHeight+wingRise*.5f,front},47,
             {x+.318f,wingHeight+wingRise*.44f,front+.535f},{x+.305f,wingHeight+wingRise*.41f,front-.122f},43);
    }
    if(shuttered && selected("upperwing")) {
        float h=wingHeight+wingRise*.54f;
        four("upperwing",{wx,h-.53f,front+1.858f},{wx,h-.31f,front},73,
             {clear-.914f,h+2.658f,front+1.724f},{wx,h-.387f,front-.83f},68,
             {wx-.542f,h+.421f,front+1.072f},{wx,h,front},44,
             {wx+.403f,h+.389f,front+.473f},{wx+.316f,h+.27f,front},37);
    }
    if(lowShed&&selected("lowwing")) {
        float y=wingHeight;
        four("lowwing",{wx,3.32f,front+3.379f},{wx,2,front},75,
             {clear-3.341f,y+3.632f,front+2.68f},{wx,y-.32f,midZ},57,
             {width-.673f,y+1.763f,front+.898f},{width-.119f,y+wingPitch*wing,front},49,
             {clear-1.096f,y-.458f,midZ+.158f},{clear+.013f,y,midZ},41);
    }
    if(divided&&selected("screen")) {
        float x=clear+1.256f,z=screenZ;
        four("screen",{x+.08f,1.125f,front-.792f},{x,1.27f,z},54,
             {width-.77f,1.386f,front-1.693f},{x,1.14f,z-.153f},63,
             {width-1.195f,1.016f,z+.712f},{width-1.474f,.273f,z+.032f},43,
             {width-1.327f,.581f,z+.611f},{width-1.612f,.328f,z+.079f},37);
        four("brace",{width-.844f,1.527f,z-.705f},{x,1.583f,z},53,
             {width-1.491f,1.728f,z-.621f},{x,1.167f,z},61,
             {width-.804f,.388f,z-.257f},{width-1.543f,.221f,z},39,
             {width-1.762f,1.009f,z+.537f},{width-1.934f,.891f,z+.107f},32);
        four("store",{width-1.069f,.724f,start+.81f},{x,.373f,start+.812f},57,
             {x+.683f,1.768f,start+.564f},{x,.339f,start+.816f},53,
             {x+.401f,.294f,start+.462f},{x+.173f,.112f,start+.795f},43,
             {x+.211f,.815f,start+.726f},{x-.266f,.491f,start+.764f},43);
    }
    if(goodsCount>=2 && dense&&selected("stock")) {
        float x=centreX/goodsCount;
        four("stock",{x,1.132f,front+2.384f},{x,.42f,front+.367f},47,
             {x-1.673f,.938f,front+1.031f},{x,.361f,front+.357f},43,
             {2.021f,.231f,front+1.073f},{1.661f,.172f,front+.341f},38,
             {2.384f,.767f,front+.766f},{2.272f,.241f,front+.367f},41);
    }
    if(annex&&selected("upperroom")) {
        float y=drop+upper;
        four("upperroom",{head-.912f,y+1.35f,eave-1.971f},{1.719f,y+.312f,north+1.96f},66,
             {1.04f,y+.966f,north+1.989f},{head-1.19f,y+.34f,eave-.227f},65,
             {head-1.007f,y+.632f,eave-1.419f},{head-1.231f,y,eave-.916f},46,
             {1.58f,y+.611f,north+2.027f},{1.121f,y,north+1.393f},38);
    }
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
    if(work&&selected("food")) {
        four("food",{3.058f,1.602f,centre},{1.312f,.826f,centre},54,
             {2.524f,1.071f,centre+1.34f},{1.455f,.736f,centre},45,
             {2.014f,.691f,centre+.992f},{1.367f,.641f,centre+.359f},33,
             {1.965f,1.37f,centre+.234f},{1.29f,.914f,centre+.381f},34);
        four("meal",{2.091f,1.635f,centre-.877f},{1.36f,.732f,centre-.187f},42,
             {1.97f,.993f,centre-.66f},{1.432f,.777f,centre-.465f},42,
             {1.754f,.733f,centre-.736f},{1.49f,.684f,centre-.49f},31,
             {1.564f,1.091f,centre-.335f},{1.462f,.771f,centre-.491f},39);
    }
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
             {.51f,.267f,front+.712f},{.9f,.054f,front+.048f},34,
             {1.245f,.46f,front-.836f},{.902f,.017f,front-.57f},32);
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
        four("web",{sx+.72f,drop+.081f,north+1.331f},{sx+.07f,drop+.296f,north+1.163f},36,
            {sx+.621f,drop+.063f,north+1.728f},{sx+.815f,drop+.24f,north+1.49f},34,
            {sx+.329f,drop+.139f,north+1.234f},{sx+.205f,drop+.307f,north+1.488f},38,
            {sx+.041f,drop+.095f,north+.903f},{sx-.098f,drop+.289f,north+1.148f},32);
    }
    if(p.id==19||p.id==29) {
        float y=drop+(tall?upper+1.25f:highSill);
        float x=(tall?crown:width)*.245f;
        four(tall?"raisedback":"private",
             {half,y+3.871f,north-6.78f},{half,y+.146f,north},55,
             {x+3.59f,y+1.361f,north-2.127f},{x,y+.431f,north},47,
             {x-.494f,y+.381f,north-1.076f},{x,y+.032f,north},42,
             {x+.114f,y-.368f,north-.862f},{x+.387f,y-.104f,north},39);
    }
    if(tall&&selected("loft")) {
        float x=.173f+(width-.346f)*2/int(ceilf(width/.56f)),h=drop+upper;
        four("purchase",{x+.891f,h+.83f,postZ-.463f},{x,h,postZ-.807f},49,
             {x-1.067f,h-1.109f,edge+.857f},{x,h-.198f,edge-.103f},39,
             {x+.187f,h-.556f,edge+.506f},{x,h-.194f,edge-.012f},33,
             {x+.234f,h+.426f,postZ-.383f},{x,h,postZ-.617f},31);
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
    if(draw&&selected("dipper")) {
        auto q=focus;
        four("dipper",q+V3{.19f,1.58f,.267f},q+Y*.421f,39,
             q+V3{.89f,1.668f,.3f},q+Y*.476f,42,
             q+V3{.386f,.856f,.899f},q+V3{0,.651f,.44f},40,
             q+V3{-.071f,.927f,-.06f},q+V3{0,.423f,.112f},40);
    }
    if(fire) corner("hearth");
    if(fire&&selected("fuel")) {
        auto p=V3{.709f,.172f,edge+.609f};
        four("fuel",p+V3{1.501f,.862f,.889f},p+V3{.32f,0,.62f},61,
             p+V3{1.022f,.658f,-.17f},p,50,
             p+V3{.41f,.034f,.655f},p+Z*.175f,47,
             p+V3{.157f,.367f,.548f},p+Z*.194f,38);
    }
    if(tree) corner("garden");
    if(p.id==121) {
        four("leaves",{2.77f,3.873f,centre+.76f},{1.591f,2.598f,centre},42,
             {1.76f,2.92f,centre+.98f},{1.612f,2.561f,centre},37,
             {1.807f,2.051f,centre+.341f},{1.626f,2.482f,centre},38,
             {1.782f,2.93f,centre+.103f},{1.691f,2.545f,centre},36);
    }
    if(fire&&fabsf(f.p.z-91)<16 && !views["embers"]) {
        V3 pos=point(f,focus);
        if((fabsf(pos.x+80)<.65f&&fabsf(pos.z-90)<.65f)||
           (fabsf(pos.x-36)<.65f&&fabsf(pos.z-91)<.65f)) {
            views["embers"]=p.id;
            four("embers",focus+V3{1.43f,.735f,.099f},focus+Y*.268f,49,
                 focus+V3{1.172f,1.483f,.532f},focus+Y*.381f,42,
                 focus+V3{.592f,.592f,.114f},focus+Y*.196f,46,
                 focus+V3{.027f,.673f,.13f},focus+Y*.203f,39);
        }
    }
    if(washing&&selected("line")) {
        four("line",{4.845f,2.72f,centre},{first,2.32f,centre},51,
             {1.141f,1.617f,centre+.455f},{first,2.33f,postZ},47,
             {1.775f,2.524f,front-1.132f},{first,2.302f,front-thick},31,
             {first+.322f,2.314f,postZ+.451f},{first,2.273f,postZ+.111f},30);
    }
}

void Town::cameras() {
    view("shore-face",{}, {-48,10.21f,169.662f},{-48,5.65f,130.32f},52);
    view("shore-oblique",{}, {-22,14.658f,155.028f},{-54,5.127f,126.541f},40);
    view("shore-join",{}, {43.1f,12.07f,169.842f},{43.1f,7.21f,123.932f},58);
    view("shore-detail",{}, {30.411f,13.16f,155.309f},{46.42f,5.052f,128.914f},39);
    view("hill-face",{}, {-208,59.12f,-84.82f},{-178,36.233f,-54.16f},47,7);
    view("hill-oblique",{}, {-122.12f,70.04f,-130.18f},{-124,48.82f,-101.12f},56,7);
    view("hill-join",{}, {-76.24f,53.47f,-74.5f},{-39,34.669f,-44.71f},52);
    view("hill-detail",{}, {-135.69f,32.14f,-10.11f},{-115.669f,19.443f,19.451f},43);
    view("bank-face",{}, {-194.426f,19.112f,52.766f},{-192.087f,17.54f,49.24f},42);
    view("bank-oblique",{}, {190.833f,18.32f,51.838f},{188.677f,17.594f,49.57f},45);
    view("bank-join",{}, {-192.269f,18.148f,50.274f},{-191.871f,17.701f,49.684f},39);
    view("bank-detail",{}, {188.424f,17.938f,50.127f},{188.043f,17.443f,49.743f},38);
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
    for(auto a:newTrees) {w.anchors.push_back(a);++anchors[a.tag];}
    if(audit) std::fprintf(stderr,"flat decks %d grilled lights %d\n",decks,tracery);
    if(audit) std::fprintf(stderr,"bearing pairs %d\n",pairs);
    if(audit) std::fprintf(stderr,"one-way %d smaller shoulders %d open fronts %d recessed wings %d extra beds %zu shaded lofts %d\n",
        endfall,rooms,frontages,recessed,newTrees.size(),porchRoof);
    std::fprintf(stderr,"Houses %zu open %d porch %d cross %d upper %d partial %d\n",plots.size(),classes[0],classes[1],classes[2],classes[3],classes[4]);
    if(audit) std::fprintf(stderr,"shaded entrances %d seats %d food benches %d vines %d\n"
        "double pitches %d vented wings %d stairs offset over 52cm %d\n",porches,benches,kitchens,trained,returns,lights,offset);
    if(audit) std::fprintf(stderr,"court-draining wings %d storeroom screens %d\n",slopes,screens);
    if(audit) for(auto& [tag,n]:anchors) std::fprintf(stderr,"%s %d\n",tag.c_str(),n);
    if(audit) for(auto& [name,n]:views) std::fprintf(stderr,"camera %s plot %d\n",name.c_str(),n);
}
void buildHomes(World& w){Town(w).run();}
const WorldModule module{"houses",70,buildHomes};
} // namespace
} // namespace polis
