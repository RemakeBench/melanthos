// Melanthos. The west half of the port is a cut into the shore, the
// cargo berth a pile-borne extension of the eastern arm.
#include "architecture.hpp"
#include "cameras.hpp"
#include "geom.hpp"
#include "props.hpp"
#include "terrain.hpp"
#include "world.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace polis {
namespace {
using namespace geo;
using Label = std::string_view;
using Item = props::Item;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr uint32_t seed=0x57a7e005;
constexpr float deck=1.50f, pitch=.085f, angle=PI/12;
const Affine bank=translate({-130,.05f,150})*rotY(angle);
const Affine down=bank*Affine{X,Y,Z-Y*pitch,{}};
constexpr Label quay="harbour.quay", stair="harbour.steps", arms="harbour.moles",
    toe="harbour.armour", ways="harbour.slip", hall="harbour.shed",
    cover="harbour.roof", berth="harbour.berth", pile="harbour.piles",
    tie="harbour.bollard", coil="harbour.coil", shade="harbour.awning",
    net="harbour.net", hang="harbour.mending", freight="harbour.freight",
    crate="harbour.crates", bale="harbour.bales", basket="harbour.baskets",
    rack="harbour.racks";

Tint fade(Tint t,float v) { return tint(untint(t)*v); }
V3 at(float x,float z) { return {x,deck,z}; }
float rail(float x) { return 226+(145-x)*24.f/102; }
V3 way(float s,float y,float t) { return point(down,{s,y,t}); }
Affine grain(V3 a,V3 b,V3 up=Y) {
    V3 y=normalize(b-a);
    if(fabsf(dot(y,up))>.999f) up=Z;
    V3 x=normalize(cross(y,up));
    return {x,y,cross(x,y),(a+b)*.5f};
}
template<class F>
void divisions(Rng& rng,float a,float b,float step,F f) {
    int n=std::max(1,int(std::round((b-a)/step)));
    float c=a;
    for(int i=0;i<n;i++) {
        float d=i+1==n?b:mix(a,b,(i+rng.range(.80f,1.20f))/n);
        f(c,d); c=d;
    }
}

// A dressed stone has level beds. Along each arris the chisel can take a
// deeper bite. Salt breaks the thin lip at one corner and exposes the
// darker section beneath it. The largest variation is on the sea face.
Mesh dressing(uint32_t id,bool paving,bool salt=false) {
    Mesh m; Rng rng(id);
    constexpr int spans=11,count=spans*4;
    std::array<V3,count> ring[6];
    const float height=paving?.18f:.53f;
    const V3 tangent[]={X,Z,-X,-Z};
    float notch=rng.range(.4f,3.8f), sideLoss=rng.range(.5f,3.7f);
    float corners[4];
    for(float& a:corners) a=salt?rng.range(.015f,.038f):rng.range(.010f,.049f);
    for(int i=0;i<count;i++) {
        int d=i/spans;
        V3 u=tangent[d],v=tangent[(d+3)%4];
        float t=(i%spans)/float(spans-1);
        if(i%spans && i%spans+1!=spans) t+=rng.range(-.033f,.033f);
        float s=mix(-.50f+corners[d],.50f-corners[(d+1)%4],t);
        float a=saturate(1-10*fabsf(notch-(d+t)));
        float c=saturate(1-7*fabsf(sideLoss-(d+t)));
        V3 p=u*s+v*(.50f-rng.range(0,.005f));
        float scuff=rng.range(.008f,.021f)+rng.range(.018f,.075f)*a, spall=rng.range(.012f,.042f)*c;
        if(salt) {
            // The mason dresses both beds flat and the ends square
            // before the face is pitched. Restrict salt loss to short
            // pockets along the arris. A continuous land behind each
            // hollow prevents an undercut from reaching the next joint.
            float chip=saturate(1-4.9f*fabsf(notch-(d+t)));
            float hollow=saturate(1-5.8f*fabsf(sideLoss-(d+t)));
            float loss=chip*chip+.66f*hollow*hollow;
            float split=saturate(1-4.2f*fabsf(t-(.5f+.46f*sinf(notch*3+d*4.5f))));
            float w=rng.range(.015f,.031f)+(paving?.021f:.039f)*loss;
            float h=rng.range(.016f,.032f)+(paving?.032f:.069f)*loss;
            V3 bed=u*s+v*(.499f-rng.range(0,.003f));
            float spall=.010f+.029f*split*split;
            ring[0][i]=bed*(.993f-spall);
            ring[1][i]=bed+Y*(spall+rng.range(.004f,.011f))-v*spall*.23f;
            ring[2][i]=bed+Y*height*rng.range(.42f,.54f)-v*(.016f*hollow+rng.range(-.006f,.014f));
            ring[3][i]=bed+Y*(height-h)-v*rng.range(0,.003f);
            ring[4][i]=bed*(1-.57f*w)+Y*(height-h*.241f);
            ring[5][i]=bed*(1-1.44f*w)+Y*height;
            continue;
        }
        ring[0][i]=p*.97f;
        ring[1][i]=p+Y*rng.range(.009f,.031f)-v*(spall*.5f);
        ring[2][i]=p+Y*height*rng.range(.33f,.58f)-v*(spall+rng.range(-.003f,.005f));
        ring[3][i]=p+Y*(height-scuff)-v*rng.range(0,.004f);
        ring[4][i]=p*(1-scuff*.86f)+Y*(height-scuff*.26f);
        ring[5][i]=p*(1-scuff*1.85f)+Y*(height-(salt?.005f*a:0));
    }
    for(int i=0;i<count;i++) {
        int k=(i+1)%count;
        m.tri({},ring[0][i],ring[0][k],LIMESTONE);
        for(int j=0;j<5;j++) {
            auto a=ring[j],b=ring[j+1];
            Tint t=fade(j==0?0xbaa997:j<3?0xe2dcd7:WHITE,rng.range(j==2?.91f:.85f,1));
            auto normal=[&](int q,int h){
                int l=(q+count-1)%count,r=(q+1)%count;
                V3 v=ring[std::min(5,h+1)][q]-ring[std::max(0,h-1)][q];
                V3 u=ring[h][r]-ring[h][l];
                return normalize(cross(v,u));
            };
            auto tri=[&](V3 p,V3 q,V3 r,V3 u,V3 v,V3 w){
                V3 n=normalize(cross(q-p,r-p));
                auto soft=[&](V3 d){ return dot(n,d)<.45f?n:normalize(d+n*.34f); };
                m.smooth(p,q,r,soft(u),soft(v),soft(w),LIMESTONE,t);
            };
            V3 n0=normal(i,j),n1=normal(i,j+1),n2=normal(k,j+1),n3=normal(k,j);
            tri(a[i],b[i],b[k],n0,n1,n2);
            tri(a[i],b[k],a[k],n0,n2,n3);
        }
        m.tri(Y*height,ring[5][k],ring[5][i],LIMESTONE);
    }
    return m;
}

// Intersect bedding planes and joints. Split each face independently,
// retaining common edge vertices across the eroded oblique stratum.
Mesh breaker(uint32_t id) {
    Rng rng(id); Mesh m;
    std::vector<V3> joint;
    // Limestone spalls, steeply jointed upright slabs and compact
    // rubble occupy different beds. Incline the pair of main faces
    // together so single stones read as sections of those strata.
    int kind=id%4;
    V3 rake{rng.range(-.51f,.45f),0,rng.range(-.47f,.67f)};
    for(V3 v:{X,-X,Y,-Y,Z,-Z}) {
        V3 dev{rng.range(-.28f,.27f),rng.range(-.31f,.37f),rng.range(-.29f,.27f)};
        if(v.y) dev=rake*v.y+dev*.35f;
        joint.push_back(normalize(v+dev)*rng.range(.99f,1.31f));
    }
    bool cleft=(id%5)==0 || id%7==2;
    int cuts=kind==0?4:kind==1?7:kind==2?12:17;
    float offset=rng.range(0,TAU);
    for(int j=0;j<cuts;j++) {
        float a=offset+2.39996f*j+rng.range(-.37f,.38f);
        V3 v{cosf(a),rng.range(.09f,1.41f)*((j&1)?-1:1),sinf(a)};
        joint.push_back(normalize(v)*rng.range(.77f,kind==1?1.53f:1.29f));
    }
    // Break the acute points where two near-parallel joint sets would
    // leave a needle rather than a rock capable of supporting its bed.
    for(float x:{-1.f,1.f}) for(float y:{-1.f,1.f}) for(float z:{-1.f,1.f})
        joint.push_back(normalize(V3{x,y,z})*.682f);
    int n=joint.size();
    std::vector<std::vector<V3>> faces(n);
    for(int i=0;i<n;i++) for(int j=i+1;j<n;j++) for(int k=j+1;k<n;k++) {
        V3 a=joint[i],b=joint[j],c=joint[k];
        float det=dot(a,cross(b,c));
        if(fabsf(det)<.0001f) continue;
        V3 v=(cross(b,c)+cross(c,a)+cross(a,b))/det;
        bool inside=true;
        for(V3 u:joint) if(dot(v,u)>1.0001f) inside=false;
        if(inside) for(int q:{i,j,k}) faces[q].push_back(v);
    }
    // A through fracture exposes two matching broken edges. One of
    // the halves has tipped into the packing, opening the fissure.
    V3 fault=normalize(V3{rng.range(-.93f,.83f),rng.range(-1.45f,1.36f),1});
    int whole=n;
    float drop=rng.range(.096f,.29f);
    float plane=rng.range(-.46f,.49f);
    if(cleft) {
        std::vector<V3> lip;
        for(int i=0;i<whole;i++) {
            std::vector<V3> face=faces[i],a,b;
            if(!face.empty()) {
                V3 c{};
                for(V3 p:face) c+=p;
                c/=face.size();
                V3 u=normalize(face[0]-c),v=cross(normalize(joint[i]),u);
                auto order=[&](V3 p){return atan2f(dot(p-c,v),dot(p-c,u));};
                std::sort(face.begin(),face.end(),[&](V3 p,V3 q){return order(p)<order(q);});
                for(size_t j=0;j<face.size();j++) {
                    V3 p=face[j],q=face[(j+1)%face.size()];
                    float h=dot(p,fault)-plane,k=dot(q,fault)-plane;
                    (h<0?a:b).push_back(p);
                    if(h*k>=0) continue;
                    V3 r=mix(p,q,h/(h-k));
                    a.push_back(r); b.push_back(r);
                    if(h<0) lip.push_back(r);
                }
            }
            faces[i]=std::move(a); faces.push_back(std::move(b));
            V3 norm=joint[i]; joint.push_back(norm);
        }
        faces.push_back(lip); faces.push_back(lip);
        joint.push_back(fault); joint.push_back(-fault);
        n=faces.size();
    }
    float phase=rng.range(0,TAU),level=rng.range(-.43f,.35f);
    V3 split{rng.range(-.31f,.29f),1,rng.range(-.20f,.26f)};
    auto band=[&](V3 v){
        return dot(split,v)-level+.053f*sinf(v.x*5+phase)+.024f*cosf(v.z*11+.81f*phase);
    };
    auto seam=[&](V3 v){return saturate(1-6*fabsf(band(v)));};
    auto wash=[&](V3 v) {
        // The brow overhangs a weak chalk seam. Local shell pockets
        // dissolve faster than the hard beds either side of that seam.
        float stratum=band(v);
        float f=.036f*sinf(dot(v,{5,9,-6})+phase)+.019f*cosf(dot(v,{14,7,11}))
                      +.012f*sinf(dot(v,{-9,23,13})+phase);
        float pock=saturate(1.29f*sinf(phase+dot(v,{8,5,10}))+.86f*cosf(dot(v,{-5,-9,8}))-.82f);
        float cleave=saturate(1-11*fabsf(stratum-.34f))*(.52f+.45f*sinf(6.12f*v.z+phase));
        float loss=f*(kind==0?.63f:1)-(.070f+.067f*pock)*seam(v)-.052f*cleave
                      -.062f*pock*pock-.096f*saturate(2*(length(v)-.93f));
        V3 p=v*(1+loss*(cleft?.87f:1.f));
        if(cleft) {
            float along=dot(v,{2.7f,1.4f,3.04f});
            float depth=saturate(1-3*fabsf(dot(v,fault)-plane));
            float ledge=.052f*sinf(1.81f*along+phase)+.017f*sinf(3.3f*along-.43f*phase)
                       +.013f*cosf(5*along);
            p+=fault*(depth*ledge);
        }
        return p;
    };
    for(int i=0;i<n;i++) {
        auto& face=faces[i];
        if(face.size()<3) continue;
        V3 centre{};
        for(V3 p:face) centre+=p;
        centre/=face.size();
        V3 norm=normalize(joint[i]),u=normalize(face[0]-centre),v=cross(norm,u);
        auto angle=[&](V3 p){return atan2f(dot(v,p-centre),dot(u,p-centre));};
        std::sort(face.begin(),face.end(),[&](V3 a,V3 b){return angle(a)<angle(b);});
        bool fallen=cleft&&((i>=whole&&i<2*whole)||i==n-1);
        float grain=rng.range(.78f,1)*(i>=2*whole?.64f:1);
        V3 shift=fallen?fault*.039f-(Y-fault*fault.y)*drop:V3{};
        auto displace=[&](V3 v) {
                V3 p=wash(v)+shift;
                if(fallen) p+=fault*(.071f*saturate(v.y+.32f)*(.83f+.41f*sinf(v.x*11)));
                return p;
        };
        auto tri=[&](V3 a,V3 b,V3 c) {
            V3 p=displace(a),q=displace(b),r=displace(c);
            V3 N=normalize(cross(q-p,r-p));
            if(dot(N,norm)<.01f) N=norm;
            N=normalize(N+norm*.32f);
            float streak=seam((a+b+c)/3);
            auto arris=[&](V3 v) {
                V3 u=normalize(cross(norm,fabsf(norm.y)<.93f?Y:Z)),w=cross(norm,u);
                V3 r=displace(v+u*.062f)-displace(v-u*.062f);
                V3 s=displace(v+w*.062f)-displace(v-w*.062f);
                V3 p=normalize(cross(r,s));
                if(dot(p,N)<.3f) return N;
                return normalize(mix(p,norm,.19f)+N*.84f+normalize(v)*(kind<2?.27f:.44f));
            };
            m.smooth(p,q,r,arris(a),arris(b),arris(c),CRAG,fade(WHITE,grain*(1-.29f*streak)));
        };
        for(size_t e=0;e<face.size();e++) {
            V3 a=face[e],b=face[(e+1)%face.size()];
            int count=cleft?7:6;
            auto at=[&](int j,int k){
                float f=j/float(count);
                V3 p=mix(centre,mix(a,b,k/float(std::max(1,j))),f);
                return p;
            };
            for(int j=0;j<count;j++) for(int k=0;k<=j;k++){
                tri(at(j,k),at(j+1,k),at(j+1,k+1));
                if(k<j) tri(at(j,k),at(j+1,k+1),at(j,k+1));
            }
        }
    }
    return m;
}

// Spalls knocked off larger stones have no turned or centred symmetry.
// A common contour is sheared on the bedding planes with irregular facets.
Mesh fragment(uint32_t id) {
    Mesh m; Rng rng(id);
    int n=8+rng.index(6);
    std::array<V3,16> row[6];
    float skew=rng.range(-.29f,.25f),tilt=rng.range(-.23f,.21f);
    for(int i=0;i<n;i++) {
        float a=TAU*(i+rng.range(-.29f,.29f))/n;
        V3 v=V3{cosf(a),0,sinf(a)}*rng.range(.80f,1.04f);
        for(int j=0;j<6;j++) {
            float y=(j-2.5f)*.34f;
            float f=j==0?.56f:j==5?.40f:j==4?.85f:.97f;
            row[j][i]=v*(f*rng.range(.86f,1.13f))+Y*(y+rng.range(-.13f,.13f)+tilt*v.x)+X*(y*skew);
        }
    }
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        m.tri(-Y*.93f,row[0][i],row[0][k],CRAG);
        for(int j=0;j<5;j++) m.quad(row[j][i],row[j+1][i],row[j+1][k],row[j][k],CRAG,
                                           fade(WHITE,rng.range(j<3?.66f:.81f,1)));
        m.tri(Y*.89f,row[5][k],row[5][i],CRAG);
    }
    return m;
}

// Dress the contact beds first. Pitch the boss clear of each margin
// and break one or two corners below the top face. These solids run
// above the waterline, where wind and spray reach the cap and cheeks.
Mesh pitched(uint32_t id) {
    Rng g(id);
    Mesh m;
    constexpr int intervals=21, span=intervals*4, rows=10;
    V3 edge[rows][span];
    float corner[4];
    for(auto& r:corner) r=g.range(.014f,.043f);
    corner[g.index(4)]=g.range(.084f,.141f);
    if(g.chance(.46f))corner[g.index(4)]=g.range(.060f,.103f);
    V3 tangent[]={X,Z,-X,-Z};
    float bank=g.range(-.045f,.019f);
    for(int side=0;side<4;side++) {
        V3 u=tangent[side],v=tangent[(side+3)%4];
        float loss=g.range(.14f,.87f),pocket=g.range(.16f,.87f);
        float d=g.range(.035f,.149f),sink=g.range(.026f,.096f);
        for(int j=0;j<intervals;j++) {
            float t=(j+(j==0||j==intervals-1?0:g.range(-.23f,.23f)))/(intervals-1);
            int i=side*intervals+j;
            float left=corner[side]*saturate(1-5.8f*t);
            float right=corner[(side+1)%4]*saturate(1-5.8f*(1-t));
            float c=left+right;
            float bruise=saturate(1-7.3f*fabsf(t-loss))*d;
            float hole=saturate(1-8.3f*fabsf(t-pocket))*sink;
            float notch=(c*.69f+bruise)*g.range(.73f,1.16f);
            float reveal=saturate(6*std::min(t,1-t));
            float lip=g.range(.015f,.031f)+.64f*notch;
            float gash=g.range(.006f,.028f)+1.05f*notch;
            V3 p=u*((t-.5f)*.953f)+v*(.498f-g.range(0,.005f));
            V3 cut=u*((left-right)*.46f)-v*(.50f*c);
            V3 a=p-v*g.range(.006f,.021f);
            float depth=g.range(.011f,.021f)*reveal;
            float ridge=(.014f+.021f*sinf(side*3+4.68f*t))+g.range(-.008f,.007f);
            edge[0][i]=a*.969f;
            edge[1][i]=a+Y*g.range(.018f,.043f);
            edge[2][i]=p-v*(depth+.21f*hole)+Y*(.065f+hole*.42f);
            edge[3][i]=p+v*(ridge*reveal-.47f*hole)+Y*(.109f+hole*.56f+g.range(-.012f,.014f));
            edge[4][i]=p+v*(ridge*reveal-hole)+Y*(.222f+hole*.52f+g.range(-.027f,.029f));
            edge[5][i]=p+v*((ridge+g.range(-.013f,.014f))*reveal-.18f*hole)
                       +cut*.17f+Y*(.337f+g.range(-.021f,.014f)-.4f*gash);
            edge[6][i]=p-v*depth+cut*.36f+Y*(.451f-.74f*gash);
            edge[7][i]=p+cut*.75f-v*(.21f*lip)+Y*(.509f-gash);
            edge[8][i]=p+cut-v*(.71f*lip)+Y*(.525f-.24f*gash);
            edge[9][i]=(p+cut-v*lip)*.966f+Y*(.530f-.09f*notch+bank*bruise);
        }
    }
    for(int i=0;i<span;i++) {
        int k=(i+1)%span;
        m.tri({},edge[0][i],edge[0][k],LIMESTONE);
        for(int j=0;j<rows-1;j++) {
            V3 a=edge[j][i],b=edge[j+1][i],c=edge[j+1][k],d=edge[j][k];
            Tint stone=fade(j<2?0xafa390:j==2||j==5?0xcfc4b5:0xefe8dc,g.range(.89f,1));
            auto normal=[&](int line,int pos) {
                V3 dx=edge[line][(pos+1)%span]-edge[line][(pos+span-1)%span];
                V3 dh=edge[std::min(line+1,rows-1)][pos]-edge[std::max(0,line-1)][pos];
                return normalize(cross(dh,dx));
            };
            auto put=[&](V3 a,V3 b,V3 c,V3 u,V3 v,V3 w) {
                V3 n=normalize(cross(b-a,c-a));
                auto rough=[&](V3 t){return dot(n,t)<.51f?n:normalize(n*.88f+t);};
                m.smooth(a,b,c,rough(u),rough(v),rough(w),LIMESTONE,stone);
            };
            auto x=normal(j,i),y=normal(j+1,i),z=normal(j+1,k),w=normal(j,k);
            put(a,b,c,x,y,z); put(a,c,d,x,z,w);
        }
        m.tri(Y*.53f,edge[rows-1][k],edge[rows-1][i],LIMESTONE);
    }
    return m;
}

// Planks and baulks. Run the grain up +Y. A tapering radial split at
// either saw cut opens only on the windward face. Narrow undercut sides
// carry a little tar. Top surfaces remain at the specified tread level.
Mesh board(uint32_t id,float span) {
    Mesh m; Rng rng(id);
    constexpr int n=20;
    std::array<V3,n> row[9];
    const float station[]={0,.003f,.019f,.083f,.42f,.82f,.93f,.998f,1};
    const V3 tangent[]={X,Z,-X,-Z};
    for(int d=0;d<4;d++) {
        V3 u=tangent[d],v=tangent[(d+3)%4];
        float loc=rng.range(-.064f,.064f),extent=rng.range(.078f,.31f);
        bool head=rng.chance(.5f);
        for(int j=0;j<9;j++) {
            int i=d*5;
            float q=station[j],b=rng.range(.003f,.011f)+(j==2&&d==1?.009f:0.f);
            float check=saturate(1-(head?1-q:q)/extent);
            float w=.00065f+.0034f*check;
            float cut=(j==0||j==8)?.005f:0;
            V3 a=Y*((q-.5f)*span)+v*(.125f-cut);
            V3 p=a+u*(loc+rng.range(-.0012f,.0012f));
            row[j][i]=a-u*(.125f-b-cut);
            row[j][i+1]=p-u*w;
            row[j][i+2]=p-v*(check*.024f);
            row[j][i+3]=p+u*w;
            row[j][i+4]=a+u*(.125f-b-cut);
        }
    }
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        m.tri(-Y*(span*.5f),row[0][i],row[0][k],WOOD,0xcac0b4);
        for(int j=0;j<8;j++) {
            bool deep=(i%5==1||i%5==2) && length(row[j][i]-row[j][k])>.006f;
            m.quad(row[j][i],row[j+1][i],row[j+1][k],row[j][k],WOOD,
                   deep?0x6e5745:i%5==4?0xe2d8ce:WHITE);
        }
        m.tri(Y*(span*.5f),row[8][k],row[8][i],WOOD,0xbca693);
    }
    return m;
}

struct Port {
    World& w; Scene& s; arch::Kit roofs; props::Kit goods;
    MeshId rock[23],stone[16],flag[16],wood[13],peg,quarry[68];
    MeshId battered[25],walk[25],washed[26];
    Port(World& v) : w(v),s(v.s),roofs(s),goods(s) {
        Rng g(seed);
        for(auto& id:rock) id=s.addMesh(toe,fragment(g.next()));
        for(auto& id:stone) id=s.addMesh(arms,dressing(g.next(),false));
        for(auto& id:flag) id=s.addMesh(quay,dressing(g.next(),true));
        for(auto& id:wood) id=s.addMesh(pile,board(g.next(),3.4f));
        Rng fracture(seed+851);
        for(auto& id:quarry) id=s.addMesh(toe,breaker(fracture.next()));
        for(int i=0;i<25;i++) g.next();
        for(auto& id:battered) id=s.addMesh(arms,dressing(g.next(),false,true));
        for(auto& id:walk) id=s.addMesh(quay,dressing(g.next(),true,true));
        for(auto& id:washed) id=s.addMesh(arms,pitched(g.next()));
        Mesh pin;
        lathe(pin,{},{{-.125f,.014f},{.10f,.016f},{.114f,.018f},{.125f,.015f}},
              DARK_WOOD,10);
        slab(pin,{-.0021f,.103f,.013f},{.0021f,.103f,.013f},{.0021f,.131f,.013f},
                 {-.0021f,.126f,.013f},.026f,WOOD,.0007f);
        peg=s.addMesh(pile,std::move(pin));
    }
    void put(MeshId id,Label name,Affine pose,Tint t=WHITE,Mat mat=INHERIT,Motion motion={}) {
        s.place(id,pose,mat,t,motion,name);
    }
    void install(Mesh m,Label name,Affine pose={}) {
        put(s.addMesh(name,std::move(m)),name,pose);
    }
    void pin(Label name,V3 a,V3 b,float r=.016f) {
        put(peg,name,grain(a,b)*scale({r/.016f,length(b-a)*4,r/.016f}));
    }
    void beamAt(Rng& g,Label name,V3 a,V3 b,float width,float h,
                Mat mat=WOOD,V3 up=Y,Tint t=WHITE) {
        put(wood[g.index(13)],name,grain(a,b,up)*scale({width*4,length(b-a)/3.4f,h*4}),
            fade(t,g.range(.65f,1)),mat);
    }
    void lay(Rng& g,Label name,Affine pose,float width,float height,float depth,
             Mat mat=LIMESTONE,Tint tone=WHITE) {
        bool thin=height<.27f;
        MeshId id=(thin?flag:stone)[g.index(16)];
        float f=g.range(.76f,1);
        if(name==arms||name==quay||name==stair) {
            id=(thin?walk:battered)[g.index(25)];
            V3 p=pose.p;
            float salt=.058f*sinf(.36f*p.x+.72f*p.z)+.046f*cosf(p.x*.87f-.4f*p.z);
            f=g.range(.797f,.933f)+salt;
        }
        bool salt=name==arms||name==quay||name==stair;
        Tint color=tint(untint(tone)*V3{f,f*g.range(salt?.963f:.93f,salt?1.02f:1.04f),
                                        f*g.range(salt?.922f:.88f,salt?1.017f:1.04f)});
        if((name==stair&&pose.p.y>-.87f)||(name==arms&&pose.p.y>=deck)) {
            int slot=int(13.51f*pose.p.x+36.12f*pose.p.z+16.7f*pose.p.y);
            id=washed[std::abs(slot)%26];
            thin=false;
        }
        put(id,name,pose*scale({width,height/(thin?.18f:.53f),depth}),color,mat);
    }
    void chips(Rng& g,Label name,V3 p,int count,float length,float width,float size) {
        for(int i=0;i<count;i++) {
            float r=size*g.range(.14f,1);
            V3 a=p+X*g.range(-length,length)+Z*g.range(-width,width)+Y*(r*.084f);
            put(rock[g.index(23)],name,translate(a)*rotY(g.range(0,TAU))*scale({r,r*.27f,r*g.range(.4f,1)}),
                fade(WHITE,g.range(.55f,1)),g.chance(.14f)?TERRACOTTA:LIMESTONE);
        }
    }
    void apron();
    void moles(int sign);
    void packing(uint32_t first,Affine pose,float span,uint32_t key);
    void slips();
    void pier();
    void posts();
    void awnings();
    void nets();
    void cargo();
    void access();
    void inspection();
};

// A narrow groove in the walking line breaks into the front arris.
// Its two shoulders stand proud of the rounded lip worn by footfall.
// Sample the nosing as a succession of sections rather than pulling
// down the end of a single top polygon.
Mesh tread(uint32_t id,float l,float r,float width,float depth,bool tidal) {
    Mesh m; Rng rng(id);
    constexpr int N=59,K=16;
    V3 row[N+1][K];
    float crush=rng.range(.66f,1.15f),chip=rng.range(.13f,.86f);
    auto bell=[](float x){return expf(-x*x);};
    float centre=rng.range(-.047f,.032f);
    float shell=rng.range(.08f,.94f),breakAt=rng.chance(.5f)?.027f:.973f;
    float scar=rng.range(.24f,.74f);
    for(int i=0;i<=N;i++) {
        float u=(i+(i==0||i==N?0:rng.range(-.29f,.28f)))/float(N),x=mix(l,r,u),s=x/width;
        float run=crush*(.72f*bell((s-centre-.106f)*9.2f)+bell((s-centre+.105f)*8.6f));
        float notch=saturate(1-10*fabsf(u-chip))*rng.range(.7f,1)
                    +.89f*saturate(1-7.7f*fabsf(u-breakAt))*rng.range(.65f,1);
        float loss=saturate(notch+.51f*saturate(1-22*fabsf(u-scar)));
        float pit=saturate(1-12*fabsf(u-shell))*rng.range(.51f,1);
        float gap=rng.range(0,.002f)+.009f*saturate(1-45*std::min(u,1-u));
        float spall=std::min(.119f,.007f+.045f*run+.102f*loss+rng.range(-.003f,.004f));
        float crushDepth=.034f*run;
        float bevel=std::min(.108f,.012f+.039f*run+.068f*loss);
        V3 a{x,0,-depth*.5f}, b{x,0,depth*.5f-rng.range(.0009f,.005f)};
        row[i][0]=a-Y*.306f+Z*.006f;
        row[i][1]=a-Y*.293f;
        row[i][2]=a-Y*(.009f+gap);
        row[i][3]=a+Z*.010f-Y*gap;
        row[i][4]=a+Z*.061f-Y*(gap+.004f*run+rng.range(0,.004f));
        row[i][5]=a+Z*.117f-Y*(gap+.011f*run+.006f*pit);
        row[i][6]=b-Z*(.119f+spall*.54f)-Y*(gap+.022f*run+.009f*pit);
        row[i][7]=b-Z*(.039f+spall*.92f)-Y*(gap+.028f*run+.009f*loss);
        row[i][8]=b-Z*spall-Y*(gap+crushDepth+.018f*loss+.003f);
        row[i][9]=b-Z*(spall*(.68f-.19f*loss))-Y*(gap+crushDepth*.77f+.51f*bevel);
        row[i][10]=b-Z*(spall*.24f)-Y*(.84f*bevel+crushDepth*.39f+.007f);
        row[i][11]=b-Z*(spall*.09f+.009f*pit)-Y*(.087f+.32f*bevel);
        row[i][12]=b-Z*(.020f*pit+rng.range(-.002f,.004f))-Y*(.122f+.012f*pit);
        row[i][13]=b-Z*.006f-Y*.177f;
        row[i][14]=b-Y*.294f;
        row[i][15]=b-Y*.309f-Z*.012f;
    }
    Mat mat=tidal?WET_ROCK:LIMESTONE;
    for(int i=0;i<=N;i++) for(int k=0;k<K;k++) {
        int j=(k+1)%K;
        V3 a=row[i][k],b=row[i][j];
        if(i==0||i==N) {
            V3 centre{a.x,-.151f,0};
            m.tri(centre,i? a:b,i? b:a,mat);
        }
        if(i==0) continue;
        V3 c=row[i-1][j],d=row[i-1][k];
        auto n=[&](int i,int k){
            V3 v=normalize(row[i][(k+1)%K]-row[i][k])+normalize(row[i][k]-row[i][(k+K-1)%K]);
            return normalize(cross(v,row[std::min(N,i+1)][k]-row[std::max(0,i-1)][k]));
        };
        Tint col=fade(k>10?0xc8b7a0:WHITE,rng.range(.91f,1)*(k>=12?.74f:k<3?.77f:1));
        V3 face=normalize(cross(c-d,b-d)+cross(b-d,a-d));
        // A shell lens breaks out of the softer stone where the worn
        // surface rolls over the riser. Keep the shared perimeter of
        // the patch as the rim so the adjacent section remains closed.
        if(k>=5&&k<=12&&rng.chance((.052f+.033f*cosf(.77f*i+shell*15+k))*(k==11?1.8f:1))) {
            V3 v[4]={d,c,b,a},mid=(a+b+c+d)*.25f,lip[12],foot[12];
            mid=mix(mid,v[rng.index(4)],rng.range(.03f,.23f));
            float depth=rng.range(.0025f,.008f);
            float size=rng.range(.49f,.93f);
            for(int k=0;k<12;k++) {
                int i=k/3;
                float t=(k%3)/3.f;
                V3 outer=mix(v[i],v[(i+1)%4],t);
                V3 ray=(outer-mid)*(t>.1f?1.f:.70f);
                lip[k]=mid+ray*(size*rng.range(.63f,1));
                foot[k]=mix(mid,lip[k],rng.range(.41f,.66f))-face*depth;
            }
            for(int k=0;k<12;k++) {
                int j=(k+1)%12;
                // At the middle sector of each side, span the whole
                // outer edge before starting the fan at its far end.
                V3 base=v[((k+2)/3)%4];
                if(k%3==1)m.tri(v[k/3],base,lip[k],mat,col);
                m.tri(base,lip[j],lip[k],mat,col);
                m.quad(lip[k],lip[j],foot[j],foot[k],mat,0xcfbfa6);
                m.tri(mid-face*depth,foot[k],foot[j],mat,0xa79a83);
            }
            continue;
        }
        auto soft=[&](V3 p){return dot(p,face)>.53f?normalize(p+face*.64f):face;};
        m.smooth(d,c,b,soft(n(i-1,k)),soft(n(i-1,j)),soft(n(i,j)),mat,col);
        m.smooth(d,b,a,soft(n(i-1,k)),soft(n(i,j)),soft(n(i,k)),mat,col);
    }
    return m;
}

void Port::apron() {
    // The projecting coping covers the buried break in slope at Z150.
    // The entire paving is cut back on both diagonals of the shipshed.
    Rng g(seed+10), salt(seed+11);
    for(int sign:{-1,1}) {
        auto edge=[&](float z) {
            return -130.f+((sign<0?-.27f:37.47f)+(z-150)*sinf(angle))/cosf(angle);
        };
        Mesh fit;
        float z=136;
        for(int j=0;j<18;j++) {
            float back=j==17?150:j==16?149.16f:136+.773f*(j+1)+g.range(-.079f,.079f);
            float far=sign*150.f, lip=edge((z+back)*.5f), shoulder=lip+sign*g.range(.9f,1.55f);
            float h=j==17?.39f:.18f;
            // A deeper bed returns the cut into the sloped rock at each side.
            if(sign>0)
                slab(fit,{edge(z),deck,z},{edge(back),deck,back},{shoulder,deck,back},{shoulder,deck,z},
                     2.55f,LIMESTONE,.018f,0xd9c7b2);
            else
                slab(fit,{edge(z),deck,z},{shoulder,deck,z},{shoulder,deck,back},{edge(back),deck,back},
                     2.15f,LIMESTONE,.018f,0xd9c7b2);
            float a=std::min(shoulder,far), b=std::max(shoulder,far);
            // Fine packing inside each joint leaves a narrow recessed
            // line between flags even where the arris has broken away.
            block(fit,{(a+b)*.5f,deck-(j>12?.166f:.074f),(z+back)*.5f},
                  {b-a-.002f,.118f,back-z+.004f},CRAG,.002f,0x8e7e61);
            auto course=[&](float left,float right) {
                divisions(g,left,right,j==17?1.32f:g.range(.87f,1.39f),[&](float l,float r){
                    float worn=j==17?g.range(0,.064f):0,step=h;
                    float cx=(l+r)*.5f;
                    float front=back;
                    if(j==17 && fabsf(cx+10)>2.35f && fabsf(cx-62)>2.35f && fabsf(cx)<140)
                        front=150.282f;
                    if(j==17&&g.chance(.26f)) {
                        step=g.range(.184f,.245f);
                        lay(g,quay,translate({(l+r)*.5f,deck-h,(z+front)*.5f-.035f}),
                            r-l-.004f,h-step,front-z-.04f,CRAG);
                    }
                    lay(g,quay,translate({cx,deck-step,(z+front-worn)*.5f}),
                        r-l-.006f,step,front-z-worn-.005f,LIMESTONE,worn>.042f?0xb9b9ad:WHITE);
                    if(salt.chance(j==17?.83f:.134f)) {
                        // Rubbish collects by the joint as the softer stone wears.
                        for(int k=0;k<6;k++) {
                            float w=salt.range(.027f,.143f);
                            put(rock[salt.index(23)],quay,translate({r+salt.range(-.08f,.08f),1.495f,
                                (z+back)*.5f+salt.range(-.18f,.18f)})*rotY(salt.range(-.35f,.35f))
                                *scale({w*.74f,.012f,w*1.37f}),fade(WHITE,salt.range(.5f,.8f)),SAND);
                        }
                        chips(salt,quay,at(r,(z+back)*.5f),14,.10f,.24f,.029f);
                    }
                });
            };
            // Recessed stone channels fall through the last four metres
            // of the apron, between the moorings. The projecting spout
            // casts the water clear of the exposed bedding.
            if(j>12&&sign>0) for(float x:{-55.f,-21.f,1.42f,29.25f,55.3f,86.6f,110.4f,137.75f}) {
                course(a,x-.29f); a=x+.29f;
                float end=j==17?150.465f:back;
                float drop=.013f+.018f*(j-13);
                lay(g,quay,translate({x,deck-h,(z+end)*.5f}),.574f,h-drop,end-z-.004f,CRAG,0xb9b5a6);
                for(int side:{-1,1}) {
                    lay(g,quay,translate({x+side*.179f,deck-drop,(z+end)*.5f}),
                        .208f,drop,end-z-.003f,LIMESTONE);
                }
                if(j==17) {
                    block(fit,{x,1.231f,150.176f},{.55f,.239f,.263f},CRAG,.009f,0x918067);
                    for(int side:{-1,1}) for(int k=0;k<3;k++)
                        lay(g,quay,translate({x+side*.136f,.254f+.285f*k,150.22f+.059f*k}),
                            .268f,.286f,.232f,LIMESTONE,k==0?0x796854:0xb9b495);
                    // A lower corbel projects from a header wedged in
                    // the retaining wall. Runoff has darkened its bed.
                    lay(salt,quay,translate({x,.061f,149.976f}),.67f,.197f,.708f,CRAG,0x9e8770);
                    chips(salt,quay,{x,deck-drop,149.57f},23,.05f,.32f,.028f);
                }
            }
            course(a,b);
            block(fit,{lip+sign*1.72f,-.37f,(z+back)*.5f},{2.69f,3.45f,back-z},
                  CRAG,.01f);
            z=back;
        }
        if(!fit.tris.empty()) install(std::move(fit),quay);
        // Return the exposed western foot down to the toe of the slip cut.
        float a=std::min(150.f*sign,edge(150)), b=std::max(150.f*sign,edge(150));
        Mesh core;
        block(core,{(a+b)*.5f,-1.935f,148.65f},{b-a,6.06f,2.20f},CRAG);
        block(core,{(a+b)*.5f,-1.770f,149.886f},{b-a-.053f,5.80f,.556f},CRAG,.015f,0x756c5b);
        install(std::move(core),quay);
        float levels[]={-4.96f,-3.94f,-3.f,-2.21f,-1.34f,-.54f,.16f,.65f,1.11f};
        for(int j=0;j<8;j++) divisions(g,a,b,1.54f,[&](float l,float r){
            float z=150.218f+g.range(-.033f,.039f)+.036f*(7-j);
            if(fabsf(.5f*(l+r)+10)<2.63f||fabsf(.5f*(l+r)-62)<2.63f) z=150.26f;
            float h=levels[j+1]-levels[j];
            bool repair=j>4&&g.chance(.235f);
            if(repair) {
                float split=h*g.range(.38f,.48f);
                lay(g,quay,translate({(l+r)*.5f,levels[j],z-.57f}),
                    r-l-.005f,split,1.16f,CRAG,0x9d9183);
                h-=split;
            }
            lay(g,quay,translate({(l+r)*.5f,levels[j+1]-h,z-.56f}),
                r-l-.006f,h,1.12f,j<6?WET_ROCK:j==6?CRAG:LIMESTONE,j==6?0xaca696:WHITE);
        });
    }
    // Broad treads laid between projecting cheeks. Two courses continue
    // below water so a tender can beach alongside the bottom stair.
    for(float x:{-10.f,62.f}) {
        Mesh m; Path walk{"steps",{at(x,149.79f)},2.92f};
        for(int i=-1;i<=1;i++) lay(g,stair,translate({x+1.022f*i,1.109f,150.14f}),1.015f,.391f,.276f);
        for(int i=1;i<=11;i++) {
            float y=deck-.163f*i, z=150.28f+.33f*(i-.5f);
            block(m,{x,.5f*(y-5.3f)-.15f,z-.044f},{3.022f,5.f+y,.336f},WET_ROCK,.019f);
            divisions(g,-1.53f,1.53f,1.31f,[&](float l,float r){
                append(m,tread(g.next(),l+.002f,r-.002f,3.06f,.329f,i>=8),translate({x,y,z}));
            });
            if(y>.1f) walk.points.push_back({x,y,z});
        }
        Rng fit(seed+119+int(x));
        for(int q=0;q<4;q++) {
            float top=deck-.163f*11-.305f-.547f*q;
            divisions(fit,-1.53f,1.53f,q&1?.82f:1.05f,[&](float a,float b){
                lay(fit,stair,translate({x+(a+b)*.5f,top-.549f,153.748f}),b-a-.006f,.549f,.319f,WET_ROCK);
            });
        }
        for(int sign:{-1,1}) for(int j=0;j<4;j++) {
            float top=j<1?deck+.24f:deck+.24f-.42f*j;
            float z=150.5f+j*.98f;
            float cx=x+sign*1.815f;
            for(int k=0;k<10;k++) {
                float y=top-.57f*(k+1);
                lay(g,stair,translate({cx,y,z}),.57f,.57f,.974f,y<0?WET_ROCK:LIMESTONE);
            }
            // The cover was raised in short pieces so the boatman
            // could replace a damaged lip without taking up the bed.
            float thickness=fit.range(.147f,.193f);
            if(j==0||j==2) {
                float cut=fit.range(-.194f,.157f);
                lay(fit,stair,translate({cx,top,z+(cut-.49f)*.5f}),.627f,thickness,.485f+cut);
                lay(g,stair,translate({cx,top,z+(cut+.49f)*.5f}),.591f,thickness-.027f,.484f-cut);
            } else lay(g,stair,translate({cx,top,z}),.614f,thickness,.974f);
            for(int h=0;h<3;h++) {
                int t=3*j+h;
                if(t<11) chips(fit,stair,{x+sign*1.467f,deck-.163f*(t+1)-.004f,150.321f+.33f*t},
                             8,.05f,.021f,.032f);
            }
        }
        install(std::move(m),stair);
        w.paths.push_back(std::move(walk));
    }
    for(int i=0;i<125;i++)
        chips(g,quay,at(g.range(-84,148),g.chance(.65f)?g.range(136.3f,141.f):g.range(145.5f,148.8f)),
              12,.64f,.22f,g.range(.012f,.046f));
}

// A cluster of broken calcareous shells with radial ribs. Each lip is
// hollow, in two or three older cases fractured down its seaward side.
Mesh encrustation(uint32_t key) {
    Rng g(key);Mesh m;
    for(int off=-1;off<=1;off++) {
        float r=g.range(.18f,.36f)*(off==0?1:.74f);
        V3 root{.48f*off,0,(off==1?.35f:0)+g.range(-.21f,.16f)};
        int teeth=12+2*g.index(3);
        V3 edge[5][18];
        float turn=g.range(0,TAU);
        for(int i=0;i<teeth;i++) {
            float angle=i*TAU/teeth+turn;
            V3 u{cosf(angle)*r,0,sinf(angle)*r*.87f};
            V3 lip=root+Y*r*(i<=2?.38f:g.range(.53f,.81f))+X*(r*.12f);
            edge[0][i]=root+u*.85f-Y*r*.71f;
            edge[1][i]=root+u*((i&1)?.873f:.962f)+Y*.07f*r;
            edge[2][i]=lip+u*.44f;
            edge[3][i]=lip+u*.32f;
            edge[4][i]=root+u*.27f;
        }
        for(int i=0;i<teeth;i++) {
            int k=(i+1)%teeth;
            for(int j=0;j<4;j++) m.quad(edge[j][i],edge[j+1][i],edge[j+1][k],edge[j][k],
                                          LIMESTONE,j==3?0x675343:0xdbc4a2);
            m.tri(root,edge[4][k],edge[4][i],WET_ROCK);
            m.tri(root-Y*r*.71f,edge[0][i],edge[0][k],WET_ROCK);
        }
    }
    return m;
}

// Project the skin of the placed boulders into a local bed survey.
// Test triangles, not their bounding box. A flake placed in a low
// saddle can lean on both shoulders. Leave the exposed crowns bare.
void Port::packing(uint32_t first,Affine pose,float span,uint32_t key) {
    Rng g(key);
    constexpr int nx=37;
    constexpr float step=.197f;
    int nz=int(span/step);
    struct Seat {float h=-.57f; V3 n;};
    std::vector<Seat> grid(nx*nz);
    const Affine back=inverse(pose);
    for(auto i=first;i<s.placementCount();i++) {
        if(s.label(i)!=toe) continue;
        auto obj=s.placementInstance(i);
        Affine f=back*inverse(obj.inv);
        if(f.p.y<-1.6f||f.p.x<3) continue;
        auto cell=[&](V3 p) {
            V3 q=point(f,p);
            return V3{(q.x-4.65f)/step,q.y,(q.z-.2f)/step};
        };
        auto gather=[&](auto&& gather,uint32_t id)->void {
            auto &node=s.blas[id];
            if(!node.count) {
                gather(gather,node.first);gather(gather,node.first+1);return;
            }
            for(uint32_t h=0;h<node.count;h++) {
                auto& tri=s.tris[node.first+h];
                V3 a=cell(tri.a),b=cell(tri.a+tri.e1),c=cell(tri.a+tri.e2);
                V3 lo=minv(a,minv(b,c)),hi=maxv(a,maxv(b,c));
                if(hi.y<-.57f) continue;
                V3 u=b-a,v=c-a;
                float det=u.x*v.z-u.z*v.x;
                if(det>=-.00001f) continue;
                for(int x=std::max(0,int(ceilf(lo.x)));x<nx&&x<=hi.x;x++)
                    for(int z=std::max(0,int(ceilf(lo.z)));z<nz&&z<=hi.z;z++) {
                        auto& r=grid[x+z*nx];
                        float s=((x-a.x)*v.z-(z-a.z)*v.x)/det;
                        float t=((z-a.z)*u.x-(x-a.x)*u.z)/det;
                        float y=a.y+u.y*s+v.y*t;
                        if(s<0||t<0||s+t>1||y<=r.h) continue;
                        V3 scale{step,1,step};
                        r={y,normalize(cross(u*scale,v*scale))};
                    }
            }
        };
        gather(gather,obj.root);
    }
    MeshId shell=s.addMesh(toe,encrustation(g.next()));
    float best=0;
    V3 focus{};
    for(int z=1;z+1<nz;z++) for(int x=1;x+1<nx;x++) {
        int i=x+z*nx;auto [y,n]=grid[i];
        if(y<-.51f||n.y<.15f) continue;
        V3 p{4.65f+step*x,y,.2f+step*z};
        V3 along=normalize(cross(n,Z));
        Affine face=pose*Affine{along,n,cross(along,n),p};
        float pocket=0;
        for(int j:{-1,1,-nx,nx})pocket+=clamp(grid[i+j].h-y,-.19f,.31f);
        if(pocket>.135f&&n.y>.50f&&g.chance(.84f)) {
            float r=g.range(.076f,.146f)+.163f*std::min(pocket,.56f);
            Affine at=face*rotY(g.range(0,TAU));
            put(rock[g.index(23)],toe,at*translate(Y*(.146f*r))*scale({r,r*.54f,r*.73f}),
                fade(WHITE,g.range(.49f,.94f)),y<.09f?WET_ROCK:CRAG);
        } else if(y<.52f&&y>-.09f&&g.chance(.35f)) {
            float size=g.range(.038f,.105f);
            put(shell,toe,face*rotY(g.range(0,TAU))*scale(size),fade(WHITE,g.range(.41f,.84f)));
            float weight=4*size+n.x*.23f+.55f*y+.08f*p.x;
            if(weight>best&&p.z>10&&p.z<span-10&&y>.21f&&n.y>.55f) {
                focus=p;
                best=weight;
            }
        }
    }
    if(best>0&&pose.p.x>0&&pose.p.z>200) {
        w.view("harbour-armour-shell",point(pose,focus+V3{.49f,.47f,.04f}),point(pose,focus),34);
        w.view("harbour-armour-ledge",point(pose,focus+V3{1.84f,1.61f,-1.94f}),point(pose,focus),42);
    }
}

void Port::moles(int sign) {
    Rng g(seed+20+sign);
    const auto firstMember=s.placementCount();
    V3 knee{145.f*sign,0,sign<0?240.f:226.f},nose=sign<0?V3{-38,0,267}:V3{43,0,250};
    V3 direction=normalize(nose-knee);
    float mitre=fabsf(direction.x)/(1+direction.z);
    for(int reach:{0,1}) {
        const auto first=s.placementCount();
        V3 axis=reach?direction:Z;
        Affine pose{cross(Y,axis)*float(sign),Y,axis,reach?knee:V3{145.f*sign,0,150}};
        float L=reach?length(nose-knee):knee.z-150;
        auto start=[&](float x) { return reach?-mitre*x:0.f; };
        auto end=[&](float x) { return reach?L:L+mitre*x; };
        Mesh bedding;
        // Continuous packed core under the paving. Angled end cuts meet
        // on the mitre even at the outermost corner of the head.
        auto wedge=[&](float l,float r,float da,float db,float y,float h,Mat mat,float cut=.02f) {
            slab(bedding,{l,y,start(l)+da},{l,y,end(l)-db},{r,y,end(r)-db},{r,y,start(r)+da},
                 h,mat,cut);
        };
        wedge(-4.25f,4.25f,0,reach?.55f:0,1.207f,14.5f,WET_ROCK);
        wedge(-4.452f,4.452f,0,.05f,1.462f,.302f,CRAG,.007f);
        for(int j=0;j<10;j++) {
            float l=-4.50f+.90f*j,r=l+.90f;
            float a=std::max(start(l),start(r))+1.18f,b=std::min(end(l),end(r))-1.16f;
            slab(bedding,{l,deck,start(l)},{l,deck,a},{r,deck,a},{r,deck,start(r)},.30f,LIMESTONE,.022f);
            slab(bedding,{l,deck,b},{l,deck,end(l)},{r,deck,end(r)},{r,deck,b},.30f,LIMESTONE,.025f);
            divisions(g,a,b,g.range(1.27f,1.65f),[&](float p,float q){
                lay(g,arms,pose*translate({(l+r)*.5f,1.20f,(p+q)*.5f}),.894f,.30f,q-p-.006f);
            });
        }
        for(int side:{-1,1}) {
            for(int j=0;j<15;j++) {
                float top=j<3?1.2f-.54f*j:-.42f-(j-3)*.91f;
                float h=j<3?.54f:.91f;
                float x=side*(4.02f+.04f*j);
                float a=start(x)-.1f,b=end(x)+(reach?-.94f:.10f);
                divisions(g,a,b,j>2?1.88f:1.46f,[&](float p,float q){
                    lay(g,arms,pose*translate({x+g.range(-.028f,.028f),top-h,(q+p)*.5f}),
                        .99f,h,q-p-.008f,j<2?LIMESTONE:WET_ROCK,j==1?0xb1aa9b:WHITE);
                });
            }
            // The exposed side has a battered slope of irregular stone.
            // On the basin side it only starts well below the waterline.
            float a=start(4.5f*side),b=end(4.5f*side);
            for(int j=0;j<11;j++) {
                float x=side*(4.84f+.26f*j);
                float y=-.28f-j*.76f-(side<0?1.17f:0);
                Mesh core;
                block(core,{x-side*.44f,(y-13)*.5f,(a+b)*.5f},{1.14f,y+13,b-a},WET_ROCK,.065f);
                install(std::move(core),toe,pose);
                divisions(g,a,b,.77f+.07f*j,[&](float p,float q){
                    if(y<-2 && ground(point(pose,{x,0,p}).x,point(pose,{x,0,p}).z)>y+1) return;
                    float bulge=(side<0?.55f:1.f)*(.7f+.35f*sinf(.55f*p)+.28f*cosf(1.3f*p));
                    V3 c{x+g.range(-.065f,.14f),y+g.range(-.32f,.12f),(p+q)*.5f};
                    float r=(.74f+g.range(-.18f,.18f))*std::max(.77f,bulge);
                    put(j<2?quarry[g.index(68)]:rock[g.index(23)],toe,pose*translate(c)*rotY(g.range(-.62f,.65f))*rotZ(g.range(-.54f,.54f))
                        *scale({r*1.17f,r*1.05f,(q-p)*.98f}),
                        fade(WHITE,g.range(.61f,1)),j==0&&side>0&&g.chance(.55f)?CRAG:WET_ROCK);
                    if(j==0 && side>0) for(int k=0;k<3;k++) {
                        V3 c2=c+V3{g.range(.25f,.88f),g.range(-.46f,-.06f),g.range(-.6f,.6f)};
                        float t=g.range(.24f,.68f);
                        put(quarry[g.index(68)],toe,pose*translate(c2)*rotY(g.range(0,TAU))*scale({t,t*.9f,t*1.14f}),
                            fade(WHITE,g.range(.58f,1)),WET_ROCK);
                    }
                });
            }
        }
        // Seaward wash wall. Step up around the elbow and towards the head.
        float a=start(3.95f),b=end(3.95f);
        // A dry-laid toe built in transverse steps. The large armour
        // sits in pockets in the smaller packing. Rubble and the buried
        // spoil core follow the same sloping crest, down into the sea.
        Rng sea(seed+887+sign+reach*17),under(seed+799+sign+reach*31);
        auto swell=[&](float t) {
            float corner=saturate(1-(reach?t-a:b-t)*.057f);
            return .67f+.39f*cosf(.227f*t)+.42f*sinf(.42f*t)
                +.63f*cosf(.093f*t+sign)+1.43f*corner+.86f*saturate(1-(b-t)*.055f);
        };
        auto bed=[&](int k,float t) {return .89f+swell(t)*.53f-.485f*k;};
        for(int k=0;k<7;k++) {
            float x=5.05f+k*1.18f;
            float first=start(x),last=end(x);
            divisions(sea,first,last,1.96f,[&](float p,float q){
                float t=(p+q)*.5f,h=bed(k,t);
                float width=q-p;
                V3 bearing=point(pose,{x,0,t});
                if(ground(bearing.x,bearing.z)>h+.65f) return;
                // Continuous backing, entirely hidden within the heap.
                if(k>0) block(bedding,{x,(h-14.01f)*.5f,t},{1.17f,h+11.99f,width*.988f},WET_ROCK,.084f,0x5c5953);
                // Carry the rubble facing down to the floor on the
                // last bench. The first dry section exposed bare fill
                // immediately under the lowest band of wash stones.
                if(k==6) {
                    float base=ground(bearing.x,bearing.z);
                    for(float d=h-1.42f;d>base-.71f;d-=.85f) {
                        V3 off{x+.43f+.035f*(h-d),d,t+under.range(-.18f,.16f)};
                        put(quarry[under.index(68)],toe,pose*translate(off)*rotX(under.range(-.37f,.35f))
                            *rotY(under.range(-.37f,.38f))*scale({.71f,.74f,width*.80f}),
                            fade(WHITE,under.range(.47f,.86f)),WET_ROCK);
                    }
                }
                for(int j=0;j<2;j++) {
                    V3 c{x+.088f*(j-1),h-.44f-.72f*j,t};
                    put(quarry[sea.index(68)],toe,pose*translate(c)*rotY(sea.range(-.22f,.15f))
                            *scale({.80f,.64f,width*.71f}),fade(WHITE,sea.range(.31f,.58f)),WET_ROCK);
                }
                if(h<-.97f) return;
                // Thin shims occupy the seams at the shoulders of each
                // pocket. Let irregular corners project seaward.
                for(int j=0;j<10;j++) {
                    V3 c{x+sea.range(.22f,.78f),h-sea.range(.01f,.42f),mix(p,q,sea.unit())};
                    float r=sea.range(.15f,.39f);
                    put(quarry[sea.index(68)],toe,pose*translate(c)*rotZ(-.43f)
                        *rotY(sea.range(-1.6f,1.6f))*scale({r*1.26f,r*.63f,r*.85f}),
                        fade(WHITE,sea.range(.42f,.93f)),WET_ROCK);
                }
            });
            divisions(sea,first,last,sea.range(1.28f,2.02f),[&](float p,float q){
                float t=(p+q)*.5f,h=bed(k,t);
                if(h<-.76f) return;
                bool slab=sea.chance(.36f),stand=!slab&&sea.chance(.25f);
                float thick=slab?sea.range(.31f,.51f):stand?sea.range(.95f,1.29f):sea.range(.56f,.91f);
                float length=(q-p)*sea.range(.54f,.77f);
                float r=stand?sea.range(.46f,.69f):sea.range(.71f,1.03f);
                V3 c{x+sea.range(-.21f,.40f),h+thick*.31f-.17f,t};
                put(quarry[sea.index(68)],toe,pose*translate(c)*rotZ(sea.range(-.79f,.17f))*
                    rotY(sea.range(-1.12f,1.11f))*rotX(sea.range(-.52f,.57f))*scale({r,thick,length}),
                    fade(WHITE,sea.range(.30f,.84f)),CRAG);
                for(int j=0;j<3;j++) {
                    V3 off{sea.range(.15f,.66f),sea.range(-.17f,.13f),q-t-.045f};
                    float chip=sea.range(.18f,.42f);
                    put(quarry[sea.index(68)],toe,pose*translate(V3{x,h,t}+off)*rotZ(-.45f)
                        *rotY(sea.range(0,TAU))*scale({chip,chip*.89f,chip*.71f}),
                        fade(WHITE,sea.range(.36f,.84f)),CRAG);
                }
            });
        }
        // The joggled joint crosses the mitre in alternating directions.
        // A short tongue near the centre of each bed fits the opposite
        // quoin. At the two faces the ends remain flush with the wall.
        Rng pitchStone(seed+sign*101+43*reach);
        constexpr float rise=.584f;
        constexpr int headCourses=5;
        float seat=deck+rise*headCourses;
        auto crestWidth=[](int j){return 1.55f-.111f*j;};
        for(int j=0;j<7;j++) {
            float y=deck+rise*j,w=crestWidth(j),cx=4.49f-.5f*crestWidth(0);
            float l=cx-w*.5f,r=cx+w*.5f;
            float elbow=reach?start(l)+1.09f+j%2*.68f:end(l)-1.76f+j%2*.72f;
            Mesh quoin=pitched(pitchStone.next());
            auto dress=[&](V3 v) {
                float x=cx+v.x*w;
                float part=.5f+(reach?-1:1)*v.z;
                float bias=(j%2==0?.118f:-.118f)*saturate(1.39f-2.8f*fabsf(v.x))*w;
                float z=(reach?start(x):end(x))+bias;
                return V3{x+(reach?1:-1)*mitre*bias*part,y+v.y*(rise/.53f),mix(elbow,z,part)};
            };
            for(auto& tri:quoin.tris)
                bedding.tri(dress(tri.a),dress(tri.a+tri.e1),dress(tri.a+tri.e2),
                            LIMESTONE,tint(untint(tri.tint)*untint(0xd1c5b7)));
            bool lap=(j&1)!=0;
            auto course=[&](float lo,float hi,bool broken) {
                if(hi-lo<.22f)return;
                // The packed limestone heart is visible behind the
                // uneven outer margins, including the vertical joints.
                if(!broken)
                    block(bedding,{cx,y+.5f*rise,(lo+hi)*.5f},
                          {w-.188f,rise-.098f,hi-lo-.064f},CRAG,.032f,0x786859);
                divisions(g,lo,hi,g.range(1.21f,1.86f),[&](float p,float q){
                    float off=g.range(-.033f,.037f);
                    float h=broken?g.range(.33f,.68f):rise;
                    float along=(p+q)*.5f;
                    if(broken) {
                        float erosion=.81f*sinf(along*.43f+sign)+.31f*cosf(.81f*along);
                        if(erosion>.81f) return;
                        if(erosion>.52f) h*=.49f;
                    }
                    Affine at=pose*translate({cx+off,y,along});
                    float width=w+g.range(-.042f,.039f);
                    Mat mat=j<2&&g.chance(.38f)?CRAG:LIMESTONE;
                    if(g.chance(.17f)&&!broken) {
                        float h1=h*g.range(.35f,.54f);
                        lay(g,arms,at,width+.02f,h1,q-p-.004f,CRAG,0xc3b19b);
                        lay(g,arms,at*translate({-.019f,h1,0}),width,h-h1,q-p-.006f,mat);
                    } else lay(g,arms,at,width,h,q-p-.004f,mat,j<2?0xc0b5a2:WHITE);
                    if((broken&&h>.50f&&g.chance(.60f))||j==6) {
                        float top=g.range(.157f,.325f);
                        bool snap=q-p>1.18f&&pitchStone.chance(.67f);
                        float edge=snap?mix(p,q,pitchStone.range(.32f,.63f)):q;
                        lay(g,arms,at*translate({0,h,.5f*(edge-q)}),width+.088f,top,
                                 edge-p-.012f,LIMESTONE,0xe7dbca);
                        if(snap)
                            lay(pitchStone,arms,at*translate({-.044f,h,.5f*(edge-p)}),
                                width-.088f,top*pitchStone.range(.56f,1.24f),q-edge-.01f,CRAG);
                    }
                });
            };
            float u=reach?elbow:a,v=reach?b-(lap||j>=headCourses?0:w):elbow;
            float apron=reach?u+17-j*1.58f:v-17+j*1.58f;
            float tip=reach?v-14+j*1.82f:u+4.f;
            if(j<3) course(u,v,false);
            else if(j==3) {
                course(u,reach?apron:u+5,false);
                course(reach?apron:u+5,reach?tip:apron,true);
                course(reach?tip:apron,v,false);
            } else if(reach) {
                course(u,apron,false);
                if(j<headCourses) course(tip,v,false);
            } else course(apron,v,false);
            if(!reach||j>=headCourses) continue;
            // Alternate the end return and side stretcher. The inner
            // end stops at the walking edge, short of the dusk fittings.
            float left=-4.47f+.055f*j,right=lap?l:r;
            divisions(g,left,right,lap?1.61f:1.28f,[&](float p,float q){
                Affine bed=pose*translate({(p+q)*.5f,y,L-.5f*w});
                float cover=pitchStone.range(.144f,.247f);
                bool repair=pitchStone.chance(.292f);
                float body=repair?rise-cover:rise;
                lay(g,arms,bed,q-p-.007f,body,w-.012f,LIMESTONE,0xe2d3c2);
                if(repair) lay(pitchStone,arms,bed*translate({0,body,-.025f}),
                                q-p-.013f,cover,w-.047f,CRAG,0xd6c7b5);
                if(j==4&&(p>=2.05f||q<=-1.63f))
                    lay(g,arms,pose*translate({(p+q)*.5f,seat,L-.5f*w}),q-p-.011f,
                        g.range(.246f,.42f),w+.043f);
            });
        }
        // Timber ladders would rot here. Let the inner face down into
        // the water on short stone flights, away from the mooring leads.
        float landing=reach?21.f:sign<0?37.f:51.f;
        Path stairPath{"steps",{point(pose,{-4.23f,deck,landing})},1.64f};
        for(int i=0;i<11;i++) {
            float x=-4.664f-.328f*i,y=deck-.159f*(i+1);
            block(bedding,{x+.032f,(y-11.31f)*.5f,landing},{.328f,10.74f+y,2.39f},WET_ROCK,.006f);
            for(int row=0;row<5;row++) {
                float head=y-.306f-.531f*row;
                for(int side:{-1,1}) lay(under,stair,pose*translate({x,head-.532f,landing+side*1.137f}),
                                       .324f,.532f,.371f,WET_ROCK);
                if(i==10) divisions(under,-.962f,.962f,row&1?.53f:.93f,[&](float a,float b){
                    lay(under,stair,pose*translate({x-.048f,head-.532f,landing+(a+b)*.5f}),
                        .276f,.532f,b-a-.006f,WET_ROCK);
                });
            }
            append(bedding,tread(g.next(),-.939f,.939f,1.878f,.327f,i>=7),
                    translate({x,y,landing})*rotY(-PI*.5f));
            if(i<9) stairPath.points.push_back(point(pose,{x,y,landing}));
            for(int q:{-1,1}) {
                lay(g,stair,pose*translate({x,y-.306f,landing+1.136f*q}),.327f,.585f,.387f,
                    i<8?LIMESTONE:WET_ROCK);
            }
        }
        w.paths.push_back(std::move(stairPath));
        if(reach) {
            for(int j=0;j<15;j++) {
                float top=j<3?1.2f-.54f*j:-.42f-(j-3)*.91f;
                float h=j<3?.54f:.91f;
                divisions(g,-4.54f,4.54f,1.43f,[&](float p,float q){
                    lay(g,arms,pose*translate({(p+q)*.5f,top-h,L-.48f+.045f*j}),
                        q-p-.008f,h,1,j<2?LIMESTONE:WET_ROCK,j==1?0xb1aa9b:WHITE);
                });
            }
            // White seamark secured in a packed stone socket.
            lay(g,arms,pose*translate({.25f,seat,L-.58f}),1.86f,.39f,.97f);
            lay(g,arms,pose*translate({.25f,seat+.39f,L-.58f}),1.61f,.39f,.92f);
            lay(g,arms,pose*translate({.25f,seat+.78f,L-.58f}),1.74f,.16f,.985f);
            lay(g,arms,pose*translate({.25f,seat+.94f,L-.58f}),.73f,.18f,.71f);
            for(int side:{-1,1})
                lay(g,arms,pose*translate({.25f+1.32f*side,seat,L-.58f}),.77f,.43f,.943f);
            // A tapered hewn marker. Two mortised wedges bed the foot.
            Mesh mark;
            float h[]={-.13f,.04f,.126f,.81f,.90f,1.06f,1.245f,1.316f};
            V3 edge[8][8];
            for(int i=0;i<8;i++) {
                float t=(i/2)*PI*.5f+(i%2?.91f:.638f);
                V3 dir{cosf(t),0,sinf(t)};
                for(int j=0;j<8;j++) {
                    float dx=j==7?.041f:0,loss=sea.range(.003f,.021f);
                    float y=h[j]+(j==0?0:sea.range(-.016f,.009f));
                    edge[j][i]=dir*(.279f-.052f*y-dx-loss)+Y*(y-(j==7&&i==3?.061f:0));
                }
            }
            for(int i=0;i<8;i++) {
                int k=(i+1)%8;
                mark.tri(-Y*.13f,edge[0][i],edge[0][k],LIMESTONE);
                for(int j=0;j<7;j++)
                    mark.quad(edge[j][i],edge[j+1][i],edge[j+1][k],edge[j][k],
                        j==4&&i!=2?RED_PAINT:LIMESTONE,fade(WHITE,sea.range(.71f,1)));
                mark.tri(Y*1.314f,edge[7][k],edge[7][i],LIMESTONE);
            }
            for(int s:{-1,1}) ashlar(mark,X*(.237f*s)+Y*.066f,{.116f,.172f,.437f},CRAG,sea.next(),.022f);
            install(std::move(mark),arms,pose*translate({.25f,seat+1.12f,L-.58f}));
            // Project the toe in front of the head. Leave the last
            // two metres of its lee side clear for the mooring leads.
            for(int k=0;k<6;k++) divisions(g,-3.48f,6.4f,1.45f,[&](float p,float q){
                float x=(p+q)*.5f;
                float z=L+.57f+.94f*k;
                float h=1.27f-.47f*k+.31f*sinf(x*.92f)+.11f*x;
                for(int i=-2;i<=0;i++) {
                    float l=g.range(.71f,1.18f);
                    put(quarry[g.index(68)],toe,pose*translate({x,h+.95f*i,z})*rotY(g.range(0,TAU))*
                        rotX(g.range(-.62f,.56f))*rotZ(g.range(-.29f,.51f))*scale({l,.77f,l*.97f}),
                        fade(WHITE,g.range(.39f,.86f)),h+i<-.21f?WET_ROCK:CRAG);
                }
            });
            for(int k=0;k<9;k++) for(int i=-6;i<=6;i++) {
                float r=g.range(.58f,1);
                put(quarry[g.index(25)],toe,pose*translate({i*.68f,-.19f-.72f*k,L+.47f+.29f*k})
                     *rotY(g.range(-.66f,.66f))*scale({r,r*.87f,r*1.4f}),
                     fade(WHITE,g.range(.52f,.97f)),k==0&&g.chance(.43f)?CRAG:WET_ROCK);
            }
        }
        packing(first,pose,L,seed+257*reach+sign);
        install(std::move(bedding),arms,pose);
        for(int i=0;i<40;i++)
            chips(g,arms,point(pose,{g.range(2.6f,3.3f),deck,g.range(2,L-2)}),11,.18f,.46f,.046f);
        w.paths.push_back({"quay",{point(pose,{0,deck,0}),point(pose,{0,deck,reach?L-3:L})},3.9f});
    }
    if(std::getenv("POLIS_SHIPS_AUDIT")) {
        // Project the complete fittings, crossbeds and submerged toe
        // onto the entrance width, using all eight corners of every
        // root bound. Compare against the swept ship envelope in plan.
        float limit=1e4f,toSea=0;
        for(auto i=firstMember;i<s.placementCount();i++) {
            auto ob=s.placementInstance(i);
            auto f=inverse(ob.inv);
            const Node& b=s.blas[ob.root];
            for(float x:{b.lo.x,b.hi.x}) for(float y:{b.lo.y,b.hi.y}) for(float z:{b.lo.z,b.hi.z}) {
                V3 p=point(f,{x,y,z});
                limit=std::min(limit,sign*p.x); toSea=std::max(toSea,p.z);
            }
        }
        std::cerr<<(sign<0?"west":"east")<<" arm incl armour and steps, inner X "<<sign*limit
                 <<", outer Z "<<toSea<<" m\n";
    }
}

// Drawn in the fibre frame, with -Z on the upper face of the rail.
// The lubricated strip down the centre carries the keel. Fibres crushed
// under that strip show long checks and a shallow pair of wheel marks.
Mesh skid(uint32_t id) {
    Rng g(id); Mesh m;
    constexpr float cuts[]={-.476f,-.422f,-.303f,-.266f,-.238f,-.217f,-.209f,-.198f,-.174f,
        -.117f,-.08f,-.034f,-.02f,-.013f,.002f,.077f,.127f,.158f,.167f,.179f,.196f,.258f,
        .271f,.292f,.391f,.478f};
    constexpr int a=std::size(cuts),n=a+6;
    std::array<V3,n> edge[25];
    float offset=g.range(-.057f,.046f),chip=g.range(-.40f,.4f);
    for(int j=0;j<25;j++) {
        float y=j==0?-1.996f:j==24?1.996f:mix(-1.98f,1.98f,float(j-1)/22);
        float w=.50f-g.range(.0f,.006f);
        float shift=offset+.006f*sinf(3*y)+.012f*cosf(4*y+offset);
        float lost=.065f*saturate(1-4*fabsf(y-chip));
        edge[j][0]={-w,y,-.069f+lost*.50f};
        for(int k=0;k<a;k++) {
            float u=cuts[k],x=u+shift*saturate((.45f-fabsf(u))*5);
            float stain=.0026f*saturate(1-4*fabsf(u));
            if(k==6||k==13||k==18) stain+=.008f*saturate(.5f+.66f*sinf(2*y+k))+.0017f;
            float scar=k<2?lost*(1-.87f*k):k>=a-2?.007f*saturate(cosf(5*y)):(j==0||j==24?.003f:0);
            edge[j][k+1]={x,y,-.082f+stain+g.range(0,.0006f)+scar*.33f};
        }
        edge[j][a+1]={w,y,-.069f};
        edge[j][a+2]={w,y,.069f};
        edge[j][a+3]={w-.017f,y,.082f};
        edge[j][a+4]={.017f-w,y,.082f};
        edge[j][a+5]={-w,y,.070f};
    }
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        m.tri({0,-1.996f,0},edge[0][i],edge[0][k],WOOD,0x94856e);
        m.tri({0,1.996f,0},edge[24][k],edge[24][i],WOOD,0xb19c75);
        for(int j=0;j<24;j++) {
            Tint dye=i<2||i>a?0x928d81:i==6||i==7||i==13||i==19?0x5f4b3f:
                     i<4||i>=22?0xcfb391:i<8||i>=18?0x9f8268:0xd8c198;
            m.quad(edge[j][i],edge[j+1][i],edge[j+1][k],edge[j][k],WOOD,fade(dye,g.range(.87f,1)));
        }
    }
    return m;
}

// Each way falls 85 mm per metre of horizontal run. Transform every
// bearing plane by the same shear so stone piers stand plumb. The two
// rail seats and king plank have precisely the same upper running plane.
void Port::slips() {
    Rng g(seed+30);
    MeshId skids[11]; Rng wear(seed+31);
    for(auto& id:skids) id=s.addMesh(ways,skid(wear.next()));
    for(int i=0;i<6;i++) {
        float s0=i*6.2f,mid=s0+3.1f;
        w.anchors.push_back({"slip",way(mid,0,0),angle});
        // Dressed strips on packed rock over buried transverse sleepers.
        Mesh core;
        block(core,{0,-2.71f,-13.5f},{6.2f,4.60f,57.f},CRAG,.016f);
        install(std::move(core),ways,down*translate({mid,0,0}));
        for(int j=0;j<6;j++) divisions(g,-42,15,1.56f,[&](float p,float q){
            float x=s0+6.2f*(j+.5f)/6;
            lay(g,ways,down*translate({x,-.675f,(p+q)*.5f}),1.029f,.31f,q-p-.005f,
                q>-.86f?WET_ROCK:LIMESTONE,q<-.86f&&q>-3?0x958c77:WHITE);
        });
        for(int j=0;j<=70;j++) {
            float t=-41+j*.8f;
            beamAt(g,ways,way(mid-2.36f,-.264f,t),way(mid+2.36f,-.264f,t),
                   .265f,.211f,t>-4?DARK_WOOD:WOOD);
            for(float dx:{-1.95f,0.f,1.95f}) {
                for(int side:{-1,1}) {
                    float u=mid+dx+side*((dx==0?.25f:.17f)+.054f);
                    // Oak dogs and wedged vertical pins stay below the sliding face.
                    lay(g,ways,down*translate({u,-.18f,t}),.114f,.126f,.165f,WOOD,0x997550);
                    pin(ways,way(u,-.29f,t),way(u,-.043f,t),.014f);
                }
            }
        }
        for(int j=0;j<14;j++) for(float dx:{0.f,-1.95f,1.95f}) {
            float p=-41+4*j,q=p+4;
            auto plane=down*translate({mid+dx,-.082f,(p+q)*.5f});
            float w=dx==0?.50f:.34f;
            put(skids[g.index(11)],ways,plane*Affine{X*w,Z,-Y,{}},
                fade(WHITE,g.range(.74f,1)),q>=0?DARK_WOOD:WOOD);
            // Peg the shoulders below the running surface, into the end sleepers.
            for(int side:{-1,1}) {
                float u=mid+dx+side*w*.398f;
                for(float t:{p+.04f,q-.04f}) pin(ways,way(u,-.30f,t),way(u,-.0009f,t),.015f);
            }
        }
        // Stop block shouldered into two of the sleepers, a timber buffer
        // against the last masonry course and two copper-headed cross pins.
        beamAt(g,ways,way(mid-1.3f,.131f,-40.74f),way(mid+1.3f,.131f,-40.74f),.438f,.339f,DARK_WOOD);
        for(int side:{-1,1}) {
            float u=mid+.88f*side;
            beamAt(g,ways,way(u,-.36f,-41.18f),way(u,.55f,-41.18f),.29f,.48f);
            pin(ways,way(u,.161f,-41.48f),way(u,.161f,-40.5f),.027f);
        }
        // Rear wall retains both the hillside and the end bearing.
        for(int row=0;row<11;row++)
            divisions(g,s0+.27f,s0+5.93f,1.31f,[&](float x,float y){
                lay(g,hall,down*translate({(x+y)*.5f,-.43f+row*.58f,-41.77f}),
                    y-x-.006f,.58f,.63f);
            });
        arch::Roof roof;
        roof.length=42; roof.depth=5.96f; roof.pitch=.326f;
        roof.overhang=.063f; roof.verge=.33f; roof.seed=g.next();
        roof.gable=INHERIT;
        roof.wall=fade(WHITE,g.range(.88f,1));
        roof.tile=tint({g.range(.85f,1),g.range(.76f,.95f),g.range(.67f,.94f)});
        roofs.roof(down*translate({mid,5.95f,-21})*rotY(PI*.5f),cover,roof);
        // Outboard gable string, sloping fascia and ventilating louvres.
        Mesh trim;
        ashlar(trim,{0,5.984f,.025f},{5.94f,.15f,.21f},LIMESTONE,g.next(),.016f);
        // Leave a real opening to circulate air between the louvres.
        for(int sign:{-1,1}) {
            Mesh half;
            slab(half,{.252f,6.038f,.008f},{2.842f,6.038f,.008f},
                  {2.842f,6.124f,.008f},{.252f,6.975f,.008f},.079f,PLASTER,.007f,roof.wall);
            append(trim,half,scale({float(sign),1,1}));
        }
        block(trim,{0,6.135f,-.034f},{.507f,.193f,.079f},PLASTER,.006f,roof.wall);
        block(trim,{0,6.836f,-.034f},{.507f,.283f,.079f},PLASTER,.006f,roof.wall);
        for(float x:{-2.798f,2.798f}) {
            ashlar(trim,{x,5.696f,0},{.458f,.104f,.32f},LIMESTONE,g.next(),.010f);
            beam(trim,{x,6.067f,.035f},{0,6.973f,.035f},.105f,.090f,LIMESTONE,.01f);
            beam(trim,{x,6.002f,.056f},{0,6.899f,.056f},.076f,.035f,RED_PAINT,.003f,0xa06a52);
        }
        for(int j=0;j<4;j++)
            beam(trim,{-.22f,6.28f+j*.101f,.047f},{.22f,6.28f+j*.101f,.047f},
                .086f,.057f,WOOD,.006f,0x927968,{0,1,.5f});
        for(int side:{-1,1}) block(trim,{side*.265f,6.438f,.055f},{.066f,.52f,.096f},WOOD,.008f);
        block(trim,{0,6.705f,.049f},{.678f,.082f,.10f},WOOD,.008f);
        block(trim,{0,6.193f,.063f},{.702f,.074f,.128f},LIMESTONE,.011f);
        install(std::move(trim),cover,down*translate({mid,0,0}));
    }
    // Each shared line carries the two opposing wall plates on one beam.
    // The principal roof frames are on the same 13 centres as these piers.
    for(int line=0;line<7;line++) {
        float x=line*6.2f;
        bool outer=line==0 || line==6;
        for(int j=0;j<=13;j++) {
            float t=-.1f-41.8f*j/13.f;
            for(int k=0;k<10;k++) {
                float h=k==0?.96f:.56f;
                float y=k==0?-.51f:.45f+.56f*(k-1);
                float d=k==0?.54f:.467f;
                lay(g,hall,down*translate({x,y,t}),d,h,k%2?.61f:.67f);
            }
            for(int k=0;k<3;k++)
                lay(g,hall,down*translate({x,5.49f+.081f*k,t}),.49f+.031f*k,.081f,.77f+.15f*k);
            if(j==13) continue;
            float t2=t-41.8f/13.f;
            beamAt(g,hall,way(x,5.827f,t+.09f),way(x,5.827f,t2-.09f),.534f,.25f,DARK_WOOD);
            pin(hall,way(x-.293f,5.81f,t),way(x+.293f,5.81f,t),.029f);
            if(outer) {
                // Ventilate the covered slips through the open strip
                // below the eaves. Raise the sill with the road behind.
                V3 soil=way(x+(line?1.f:-1.f)*1.16f,0,(t+t2)*.5f);
                int n=std::clamp(5+int((ground(soil.x,soil.z)-soil.y)*.74f),4,10);
                if(j%4==3) n=10;
                for(int k=0;k<n;k++) {
                    float y=-.54f+k*.626f;
                    divisions(g,t2+.296f,t-.296f,1.11f,[&](float l,float r){
                        lay(g,hall,down*translate({x,y,.5f*(l+r)}),.405f,.626f,r-l-.004f);
                    });
                }
                if(n<10) {
                    float ledge=-.54f+n*.626f;
                    lay(g,hall,down*translate({x,ledge,(t+t2)*.5f}),.488f,.147f,t-t2-.585f);
                    for(float offset:{.86f,1.60f,2.34f}) {
                        beamAt(g,hall,way(x,ledge+.132f,t-offset),way(x,5.736f,t-offset),
                               .139f,.166f,DARK_WOOD);
                    }
                }
            }
        }
        // A runnel between roofs receives the rain and discharges past
        // the projecting front wall. Channel segments lap downhill.
        if(!outer) for(int j=0;j<56;j++) {
            float t=-42.f+.76f*j;
            Mesh gutter;
            slab(gutter,{-.113f,.159f,0},{-.113f,.159f,.767f},{.113f,.159f,.767f},{.113f,.159f,0},
                 .038f,TERRACOTTA,.004f);
            for(int side:{-1,1}) block(gutter,{.10f*side,.223f,.38f},{.04f,.157f,.773f},TERRACOTTA,.008f);
            install(std::move(gutter),cover,down*translate({x,5.95f,t}));
        }
    }
    // A low kerb and retaining spine protect both loading walks until
    // the retaining edge dives out of sight beside the flooded portion.
    for(float x:{0.f,37.2f}) for(int k=0;k<4;k++) {
        divisions(g,-42,14,1.26f,[&](float l,float r) {
            float y=-1.89f+k*.458f;
            lay(g,ways,down*translate({x,y,(l+r)*.5f}),.53f,.458f,r-l-.006f,
                r>-.25f||k<2?WET_ROCK:LIMESTONE);
        });
    }
}

// Repeated unloading wears a shallow hollow in a flag. The edges do not
// follow courses all the way across the deck. Reworked blocks fit the
// adjacent bedding lines with individual shifts, bruises and flake scars.
Mesh paver(Rng& g,float x,float z,float width,float depth,int row) {
    constexpr int n=48;
    Mesh m;
    V3 ring[9][n];
    auto contour=[&](float dx,float dz) {
        float X0=x+dx,Z0=z+dz;
        float ex=saturate((14.25f-fabsf(X0-126.25f))*3.8f);
        float ez=saturate((3-fabsf(Z0-167))*3.8f);
        return V3{dx+ex*(.091f*sinf(3.1f*Z0+X0)+.047f*cosf(X0*4+1.44f*Z0)),0,
                  dz+ez*(.083f*cosf(X0*1.77f+Z0*2)+.057f*sinf(3.46f*X0-Z0))};
    };
    V3 c=contour(0,0);
    float cut[4],notch[4],roughed[4];
    for(int j=0;j<4;j++) {
        cut[j]=g.range(.041f,.146f);
        notch[j]=g.range(.16f,.71f);
        roughed[j]=g.range(.014f,.057f);
    }
    float y=g.range(.0001f,.0025f);
    float step=row==9?g.range(.001f,.054f):0.f;
    for(int i=0;i<n;i++) {
        int side=i/12;
        float v=(i%12)/11.f;
        if(i%12!=0&&i%12!=11) v+=g.range(-.026f,.026f);
        float u=mix(cut[side],1.f-cut[(side+1)%4],v);
        float x0=side==0?u:side==1?1:side==2?1-u:0;
        float z0=side==3?1-u:side==0?0:side==1?u:1;
        V3 p=contour(width*(x0-.5f),depth*(z0-.5f));
        p.z-=step*z0;
        V3 radial=normalize(p-c);
        float loss=roughed[side]*saturate(1.f-7.f*fabsf(notch[side]-u));
        float rim=g.range(.009f,.024f)+loss;
        if(row==9&&side==2) rim+=g.range(.005f,.029f);
        float s=g.range(.004f,.011f);
        p-=radial*(s+loss*.21f);
        rim=clamp(rim,.003f,.163f*length(p-c));
        ring[0][i]=p-radial*.013f-Y*.182f;
        ring[1][i]=p-Y*.158f;
        ring[2][i]=p-radial*g.range(-.001f,.006f)-Y*(.091f+.16f*loss);
        // The bottom of an edge stone fits behind the oak jaw.
        if(row==0||row==9) for(int r=0;r<=2;r++) {
            float& off=ring[r][i].z;
            off=clamp(off,164.06f-z,169.94f-z);
        }
        ring[3][i]=p+Y*(y-rim);
        ring[4][i]=p-radial*(rim*.45f)+Y*(y-rim*.26f);
        ring[5][i]=p-radial*rim+Y*(y+g.range(-.003f,.003f));
        for(int r=6;r<9;r++) {
            float f=.20f+(r-6)*.31f;
            ring[r][i]=mix(p,c,f)+Y*(y+g.range(-.002f,.002f)-f*.001f-loss*.094f*(r==6));
            if(r==8) ring[r][i].y=y-.001f;
        }
    }
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        m.tri(c-Y*.182f,ring[0][i],ring[0][k],LIMESTONE);
        for(int j=0;j<8;j++) {
            auto normal=[&](int a,int b) {
                if(b==8) return Y;
                V3 q=ring[std::min(8,b+1)][a]-ring[std::max(0,b-1)][a];
                return normalize(cross(q,ring[b][(a+1)%n]-ring[b][(a+n-1)%n]));
            };
            auto tri=[&](V3 p,V3 q,V3 r,V3 u,V3 v,V3 w) {
                V3 d=normalize(cross(q-p,r-p));
                auto blend=[&](V3 h) {return dot(d,h)>.58f?normalize(d*.18f+h):d;};
                Tint t=j<2?0xa09584:j==3?0xd6cebc:j>5?0xfaf9f4:0xf4ebdf;
                m.smooth(p,q,r,blend(u),blend(v),blend(w),LIMESTONE,t);
            };
            V3 a=normal(i,j),b=normal(i,j+1),d=normal(k,j+1),e=normal(k,j);
            tri(ring[j][i],ring[j+1][i],ring[j+1][k],a,b,d);
            tri(ring[j][i],ring[j+1][k],ring[j][k],a,d,e);
        }
        m.smooth(c+Y*(y-.001f),ring[8][k],ring[8][i],Y,Y,Y,LIMESTONE,0xfaf9f4);
    }
    return m;
}

// The return carries flags over a lime bed on close-set oak. Longitudinal
// joists end at the transoms and the inner transom keys into the mole.
void Port::pier() {
    Rng g(seed+40);
    Rng marine(seed+41);
    // A drive pile, with a weather check on the exposed side, a taper
    // at the shoe and a resin-darkened band above high water.
    MeshId logs[11];
    for(auto& id:logs) {
        Mesh trunk;
        constexpr int n=44;
        float width=marine.range(.185f,.207f),phase=marine.range(0,TAU);
        float sections[]={-5.f,-4.73f,-3.57f,-2.15f,-.84f,-.23f,.06f,.245f,.43f,.55f,.652f};
        std::array<V3,n> loops[11];
        for(int i=0;i<n;i++) {
            float a=TAU*i/n;
            V3 radial{cosf(a),0,sinf(a)};
            float r=width+.007f*sinf(5*a+phase)+marine.range(-.004f,.003f);
            float fissure=i==6||i==33?.024f:i==13?.012f:0;
            for(int j=0;j<11;j++) {
                float y=sections[j],stain=.055f*cosf(a*4+phase)+marine.range(-.021f,.026f);
                float R=r+marine.range(-.003f,.003f)-fissure*saturate((y+.52f)*1.3f);
                if(j==10) R*=.93f;
                if(j==0) R*=.42f;
                loops[j][i]=Y*(y+(j==7?stain:0))+radial*R+Z*(.008f*y);
            }
        }
        for(int i=0;i<n;i++) {
            int k=(i+1)%n;
            trunk.tri(-Y*5,loops[0][i],loops[0][k],DARK_WOOD);
            for(int j=0;j<10;j++) {
                bool crack=i==5||i==6||i==32||i==33;
                Tint color=crack?0x624b3c:j<6?0x858376:j==6?0x777f55:j==7?0xc8b597:0xf5ebd6;
                trunk.quad(loops[j][i],loops[j+1][i],loops[j+1][k],loops[j][k],
                        DARK_WOOD,fade(color,marine.range(.79f,1)));
            }
            trunk.tri(Y*.652f,loops[10][k],loops[10][i],DARK_WOOD);
        }
        id=s.addMesh(pile,std::move(trunk));
    }
    // Encrustations grow in clumps. A chalky ribbed rim surrounds a
    // dark mouth. Shell lips and trailing weed catch the light separately.
    MeshId growth[6];
    for(auto& id:growth) {
        Mesh m;
        for(int i=0;i<43;i++) {
            float a=marine.range(-.589f,.589f);
            float h=marine.range(-.131f,.126f)-.069f*a;
            float r=marine.range(.008f,.036f);
            V3 normal{cosf(a),0,sinf(a)},p=normal*.184f+Y*h;
            Mesh shell;
            float raised=r*marine.range(.53f,1.19f);
            float R[]={r*.66f,r*1.04f,r*.84f,r*.44f,r*.29f,r*.18f};
            float H[]={-.045f,-.002f,raised*.39f,raised,raised*.9f,raised*.42f};
            constexpr int n=12; std::array<V3,n> rings[6];
            for(int j=0;j<n;j++) {
                float t=TAU*j/n,q=marine.range(.86f,1)*(j%2?.84f:1);
                for(int k=0;k<6;k++) {
                    rings[k][j]=V3{cosf(t)*.82f,0,sinf(t)}*(q*R[k])
                       +Y*(H[k]+marine.range(-.07f,.09f)*r)+X*(r*k*.074f);
                }
            }
            Tint tone=marine.chance(.56f)?0xb1ac98:0x807245;
            for(int j=0;j<n;j++) {
                int k=(j+1)%n;
                for(int l=0;l<5;l++)
                    shell.quad(rings[l][j],rings[l+1][j],rings[l+1][k],rings[l][k],
                        l==3?LIMESTONE:CRAG,l==4?0x4c443e:l==3?0xe8dcc5:tone);
                shell.tri(Y*(raised*.33f),rings[5][k],rings[5][j],WET_ROCK,0x332620);
                shell.tri(-Y*.046f,rings[0][j],rings[0][k],WET_ROCK);
            }
            append(m,shell,Affine{Y,normal,cross(Y,normal),p}*rotY(marine.range(0,TAU)));
        }
        for(int i=0;i<27;i++) {
            float a=marine.range(-.49f,.49f);
            V3 normal{cosf(a),0,sinf(a)},u=cross(Y,normal),p=normal*.171f-Y*marine.range(.02f,.13f);
            std::vector<V3> blade;
            float h=marine.range(.036f,.17f);
            for(int q=0;q<=7;q++){
                float t=q/7.f;
                V3 c=p-Y*(h*t)+normal*(.047f*sinf(2*t)+.009f*t)+u*(.026f*sinf(a*t*7));
                V3 e=u*(.009f*(1-t*t)+.0013f);
                blade.insert(blade.end(),{c-e,c+e});
            }
            sheet(m,2,8,blade,.0013f,LEAF,0x595332);
        }
        id=s.addMesh(pile,std::move(m));
    }
    constexpr float stride=2.762f;
    for(int j=0;j<=10;j++) {
        float x=112.43f+j*stride;
        for(float z:{164.35f,166.94f,169.55f}) {
            float foot=ground(x,z)-.72f;
            float broad=marine.range(.965f,1.045f);
            put(logs[marine.index(11)],pile,translate({x,.652f,z})*rotY(g.range(0,TAU))
                *scale({broad,(.652f-foot)/5.652f,broad})*translate(-Y*.652f),
                fade(WHITE,marine.range(.74f,1)));
            int count=3+marine.index(6);
            for(int i=0;i<count;i++) {
                float a=TAU*(i+marine.range(-.28f,.31f))/count;
                put(growth[marine.index(6)],pile,translate({x,marine.range(-.141f,.151f),z})*rotY(a)
                    *scale({broad,marine.range(.6f,1.32f),broad}),fade(WHITE,marine.range(.59f,1)));
            }
            beamAt(g,pile,{x,.546f,z-.239f},{x,.546f,z+.239f},.446f,.151f,DARK_WOOD);
            pin(pile,{x-.249f,.553f,z},{x+.249f,.553f,z},.028f);
            // Side fishplates bring the shoulders of the split tie together.
            for(float side:{-1.f,1.f}) {
                float u=x+.192f*side;
                beamAt(g,pile,{u,.387f,z},{u,.876f,z},.065f,.19f,DARK_WOOD);
            }
            pin(pile,{x-.249f,.77f,z},{x+.249f,.77f,z},.024f);
            if(j<10 && z!=166.94f) {
                float k=z+(z>168?.201f:-.201f);
                V3 a{x,.416f,k},b{x+stride,-1.24f,k};
                if(j%2==1) std::swap(a.y,b.y);
                beamAt(g,pile,a,b,.128f,.18f,DARK_WOOD);
                for(V3 p:{a,b}) {
                    V3 seaward=z>168?Z:-Z;
                    pin(pile,p-seaward*.375f,p+seaward*.13f,.022f);
                    // A washer spreads the load over both brace ends.
                    // The cotter is driven across the headed pin.
                    beamAt(marine,pile,p+seaward*.086f-X*.076f,p+seaward*.086f+X*.076f,
                            .032f,.112f,WOOD,Y,0x988368);
                    V3 shoulder=p+seaward*.108f;
                    beamAt(marine,pile,shoulder-X*.034f-Y*.011f,shoulder+X*.045f+Y*.017f,
                        .012f,.014f,WOOD,Y,0xe0bc88);
                }
            }
        }
        beamAt(g,pile,{x,.77f,164.02f},{x,.77f,169.948f},.341f,.303f);
        if(j==10) continue;
        for(int i=0;i<9;i++) {
            float z=164.20f+.70f*i;
            float a=j==0?112.01f:x,b=j==9?140.50f:x+stride;
            beamAt(g,pile,{a,1.032f,z},{b,1.032f,z},.178f,.226f);
            pin(pile,{x,.82f,z},{x,1.167f,z},.018f);
        }
    }
    constexpr int count=117;
    for(int j=0;j<count;j++) {
        float x=112.f+(j+.5f)*28.5f/count;
        beamAt(g,berth,{x,1.207f,164.004f},{x,1.207f,169.996f},28.5f/count-.002f,.126f);
        for(float z:{164.2f,169.8f}) pin(berth,{x,.99f,z},{x,1.278f,z},.014f);
    }
    Mesh bed;
    block(bed,{126.25f,1.297f,167},{28.42f,.056f,5.788f},SAND,.018f,0xb5a69a);
    block(bed,{126.25f,1.396f,166.953f},{28.377f,.145f,5.793f},SAND,.021f,0x7f7662);
    install(std::move(bed),berth);
    // Pegged oak edging below the flags. The lip of each stone bears
    // on the inside rebate. The outer jaw leaves a narrow gap every
    // few metres so the bed can drain between the adjoining timbers.
    for(int side:{-1,1}) {
        float z=167+side*2.941f;
        for(int i=0;i<10;i++) {
            float l=i?112.43f+i*stride:112.02f,r=i==9?140.47f:112.43f+(i+1)*stride;
            beamAt(marine,berth,{l,1.294f,z},{r-.006f,1.294f,z},.114f,.055f,WOOD);
            beamAt(marine,berth,{l,1.353f,z+.029f*side},{r-(i%3?.004f:.066f),1.353f,z+.029f*side},
                    .055f,.112f,DARK_WOOD);
            for(int e=0;e<=3;e++) {
                float x=mix(l+.132f,r-.12f,e/3.f);
                pin(berth,{x,1.044f,z+.022f*side},{x,1.409f,z+.022f*side},.016f);
            }
        }
    }
    // West edge is a closing piece, pinned into the projecting joists.
    beamAt(marine,berth,{112.037f,1.293f,164.02f},{112.037f,1.293f,169.98f},.072f,.055f);
    for(int i=0;i<9;i++) {
        float z=164.20f+.70f*i;
        pin(berth,{112.042f,1.023f,z},{112.042f,1.332f,z},.019f);
    }
    float a=164;
    for(int j=0;j<10;j++) {
        float b=j==9?170:164+(j+1)*.584f+g.range(-.074f,.081f);
        divisions(g,112,140.5f,j==9?1.085f:g.range(.624f,.93f),[&](float l,float r){
            float x=.5f*(l+r),z=.5f*(a+b);
            auto id=s.addMesh(berth,paver(g,x,z,r-l,b-a,j));
            Tint tone=g.chance(.18f)?0xd0d7dc:g.chance(.21f)?0xc5ad91:WHITE;
            put(id,berth,translate(at(x,z)),fade(tone,g.range(.62f,1)));
        });
        a=b;
    }
    // Handle scuffs and spalls swept to the outside of the two lanes.
    for(int i=0;i<58;i++) {
        float z=i%3==0?169.84f:i%3==1?168.07f:165.75f;
        chips(g,berth,at(g.range(112.35f,139.93f),z),g.index(26)+5,.34f,.108f,g.range(.008f,.029f));
    }
    // Leavings sweep into low, wind-scoured pockets beside the stools,
    // along the coping, and against the wedges at the foot of each bitt.
    for(int i=0;i<162;i++) {
        float x=g.range(112.35f,140.12f);
        float z=g.range(164.46f,169.74f);
        if(i%4==0) z=g.range(169.68f,169.81f);
        if(i%4==1) { x=g.range(128.06f,133.59f); z=g.range(168.66f,169.28f); }
        if(i%4==2) z=g.range(167.93f,168.22f);
        if(x>122.73f&&x<125.36f&&z>168.58f) continue;
        float radius=g.range(.057f,.265f);
        for(int j=0;j<7;j++) {
            float r=radius*g.range(.17f,.78f);
            V3 p=at(x+g.range(-radius,radius),z+g.range(-.067f,.067f))-Y*.003f;
            put(rock[g.index(23)],berth,translate(p)*rotY(g.range(-.79f,.79f))*scale({r,g.range(.007f,.014f),r*.53f}),
                fade(WHITE,g.range(.51f,.92f)),g.chance(.28f)?SOIL:SAND);
        }
        chips(g,berth,at(x,z),g.index(35)+9,radius*1.45f,radius*.67f,g.range(.007f,.034f));
    }
    // Cinders and dissolved lime darken sheltered joints. Concentrate
    // pale salt crusts along the seaward edge. Avoid the plank landing.
    for(int i=0;i<210;i++) {
        float x=marine.range(112.13f,140.3f);
        if(x>122.66f&&x<125.53f) continue;
        float z=marine.range(169.451f,169.873f);
        for(int j=0;j<13;j++) {
            float r=marine.range(.018f,.098f);
            V3 p=at(x+marine.range(-.11f,.11f),z+marine.range(-.048f,.036f))-Y*.002f;
            put(rock[marine.index(23)],berth,translate(p)*rotY(marine.range(-.36f,.34f))
                *scale({r,.0068f,r*.38f}),fade(WHITE,marine.range(.66f,.95f)),
                z>169.71f?LIMESTONE:marine.chance(.64f)?CRAG:SAND);
        }
    }
    for(int i=0;i<8;i++) {
        float a=g.range(.13f,TAU);
        V3 p=at(133,169.6f)+V3{cosf(a),0,sinf(a)}*.219f;
        chips(g,berth,p,33,.068f,.045f,.037f);
    }
}

// Fair the line through the grip and onto the deck. Lay the successive
// loops down on earlier ones by testing the plan distance to every
// preceding segment. Allow a small contact patch as the strands bed.
std::vector<V3> smoothLine(const std::vector<V3>& points) {
    std::vector<V3> line;
    for(int i=0,n=int(points.size());i+1<n;i++) {
        V3 a=points[i],b=points[i+1];
        V3 u=.5f*(b-points[std::max(0,i-1)]),v=.5f*(points[std::min(i+2,n-1)]-a);
        int count=1+int(length(a-b)*69.f);
        for(int k=0;k<count;k++) {
            float t=k/float(count),s=1-t;
            line.push_back(mix(a,b,t*t*(3-2*t))+s*t*(s*u-t*v));
        }
    }
    line.push_back(points.back());
    return line;
}
float over(const std::vector<V3>& line,V3 p,size_t n,float width,float clearance) {
    float h=0;
    for(size_t i=1;i<n;i++) {
        V3 a=line[i-1],b=line[i];
        V3 d=b-a; d.y=0;
        V3 c=mix(a,b,saturate(dot(d,p-a)/std::max(.0000001f,length2(d))));
        float y=c.y; c.y=p.y;
        float d2=length2(c-p);
        if(d2>=width*width) continue;
        h=std::max(h,y+clearance*sqrtf(1-d2/(width*width)));
    }
    return h;
}
void settle(std::vector<V3>& line,float radius) {
    float floor=.86f*radius;
    for(size_t i=0;i<line.size();i++) {
        size_t j=i;
        float s=0;
        while(j&&s<radius*4) {
            V3 d=line[j]-line[j-1]; d.y=0;
            s+=length(d); j--;
        }
        line[i].y=std::max(floor,over(line,line[i],j,1.98f*radius,1.61f*radius));
    }
    // Relax the ramps leading up to every crossing.
    for(int pass:{1,-1}) {
        for(int i=1;i<int(line.size());i++) {
            int j=pass==1?i:int(line.size())-1-i;
            V3 d=line[j]-line[j-pass]; d.y=0;
            line[j].y=std::max(line[j].y,line[j-pass].y-.57f*length(d));
        }
    }
    for(int q=0;q<6;q++) for(size_t i=1;i+1<line.size();i++)
        line[i].y=mix(line[i].y,.5f*(line[i-1].y+line[i+1].y),.34f);
}

// Deposit the fall at constant arc intervals. Its earlier turns form
// the bed of the later ones. Let tension raise neighbouring vertices
// across each crossing and project back to the new contact envelope.
std::vector<V3> fallLine(const std::vector<V3>& path) {
    std::vector<V3> p;
    auto curve=smoothLine(path);
    float station=0;
    for(size_t i=1;i<curve.size();i++) {
        V3 a=curve[i-1],b=curve[i]; a.y=b.y=.0218f;
        float d=length(b-a);
        while(station<d) {
            p.push_back(mix(a,b,station/d));
            station+=.006f;
        }
        station-=d;
    }
    std::vector<std::vector<std::pair<int,float>>> contact(p.size());
    for(int i=0;i<int(p.size());i++) for(int j=0;j+16<i;j++) {
        float dd=length2(p[i]-p[j]);
        if(dd<.0504f*.0504f) contact[i].push_back({j,.044f*sqrtf(1-dd/(.0504f*.0504f))});
    }
    for(int k=0;k<240;k++) {
        for(int i=1;i<int(p.size());i++) {
            float h=.0218f;
            for(auto [j,rise]:contact[i]) h=std::max(h,p[j].y+rise);
            p[i].y=std::max(h,p[i-1].y-.0045f);
            if(k&&i+1<int(p.size()))
                p[i].y=std::max(p[i].y,.5f*(p[i-1].y+p[i+1].y)-.000126f);
        }
        for(int i=int(p.size())-2;i>=1;i--) {
            float y=.5f*(p[i-1].y+p[i+1].y)-.000126f;
            p[i].y=std::max({p[i].y,y,p[i+1].y-.0045f});
        }
    }
    return p;
}

// Shape one of the three strands over its complete length. The outer
// lobes are round and the inside is flattened where the fibres meet.
// The same vertices and normals serve both sides of the label boundary.
void layStrand(Mesh& post,Mesh& slack,const std::vector<V3>& p,
               const std::vector<V3>& radial,size_t join,Tint tone) {
    constexpr int n=15;
    using Section=std::array<V3,n>;
    std::vector<Section> band(p.size());
    for(size_t i=0;i<p.size();i++) {
        V3 d=normalize(p[std::min(p.size()-1,i+1)]-p[i?i-1:0]);
        V3 v=normalize(cross(d,radial[i])),u=cross(v,d);
        float height=mix(.973f,.864f,saturate((float(i)-join+8)/17));
        for(int j=0;j<n;j++) {
            float a=TAU*j/n;
            float r=.0116f+.00185f*cosf(a);
            V3 q=radial[i]*.01215f+u*(r*cosf(a))+v*(.01142f*sinf(a));
            q.y*=height;
            band[i][j]=p[i]+q;
        }
    }
    auto normal=[&](size_t i,int k){
        V3 a=band[i][(k+1)%n]-band[i][(k+n-1)%n];
        V3 b=band[std::min(p.size()-1,i+1)][k]-band[i?i-1:0][k];
        return normalize(cross(a,b));
    };
    for(size_t i=0;i+1<p.size();i++) {
        Mesh& m=i<join?post:slack;
        for(int j=0;j<n;j++) {
            int k=(j+1)%n;
            V3 a=band[i][j],b=band[i][k],c=band[i+1][k],d=band[i+1][j];
            V3 A=normal(i,j),B=normal(i,k),C=normal(i+1,k),D=normal(i+1,j);
            m.smooth(a,b,c,A,B,C,ROPE,tone);
            m.smooth(a,c,d,A,C,D,ROPE,tone);
            if(i==0) m.tri(p[i]+radial[i]*.012f,b,a,ROPE,tone);
            if(i+2==p.size()) m.tri(p[i+1]+radial[i+1]*.012f,d,c,ROPE,tone);
        }
    }
}

// Parallel transport along the entire working length. Split the meshes
// at the coil only after computing the strands across that joint.
void twisted(Mesh& m,const std::vector<V3>& line,float radius,float turns,
             Mesh* slack=nullptr,size_t cut=0) {
    std::array<std::vector<Knot>,3> strands;
    std::array<std::vector<V3>,3> radials;
    float arc=0,angle=0;
    V3 u{},old{};
    for(int i=0,n=int(line.size());i<n;i++) {
        V3 a=line[std::max(i-1,0)],p=line[i],b=line[std::min(i+1,n-1)];
        V3 d=normalize(normalize(p-a)+normalize(b-p));
        if(!i) u=normalize(cross(d,fabsf(d.y)<.90f?Y:Z));
        else {
            V3 axis=cross(old,d);
            u=normalize(u+cross(axis,u)+cross(axis,cross(axis,u))/(1+dot(old,d)));
            if(slack) u=normalize(u-d*dot(u,d));
        }
        old=d;
        float s=length(p-a); arc+=s;
        angle+=TAU*turns*s*(1+.10f*sinf(8*arc)+.054f*cosf(13*arc));
        for(int k=0;k<3;k++) {
            float t=angle+TAU*k/3;
            V3 v=u*cosf(t)+cross(d,u)*sinf(t);
            if(slack) {
                radials[k].push_back(v);
                continue;
            }
            v.y*=.71f;
            float w=radius*(1+.025f*sinf(14*arc+k*2));
            if(p.y<radius) v*=1.07f;
            strands[k].push_back({p+v*(w*.469f),w*.552f*(.61f+.39f*.85f)});
        }
    }
    for(int k=0;k<3;k++) {
        auto& v=strands[k];
        Tint t=k==0?0xc7bba8:k==1?0xdbcbb3:0xc0b4a8;
        if(slack) layStrand(m,*slack,line,radials[k],cut,t);
        else tube(m,v,ROPE,8,t);
    }
    // The end has been whipped short. A few fibres escape the binding.
    V3 p=line.back(),d=normalize(p-line[line.size()-2]),v=cross(d,u);
    std::vector<Knot> binding;
    for(int i=0;i<=128;i++) {
        float t=TAU*i/16.f;
        V3 band=u*cosf(t)+v*sinf(t);
        if(slack) band.y*=.84f;
        binding.push_back({p-d*(radius*(.31f+1.57f*i/128))+band*(radius*.93f),radius*.109f});
    }
    Mesh& end=slack?*slack:m;
    tube(end,binding,ROPE,6,0x74695b);
    Rng g(seed+99);
    for(int j=0;j<42;j++) {
        float t=g.range(0,TAU),r=radius*g.range(.14f,.73f);
        V3 q=p+(u*cosf(t)+v*sinf(t))*r;
        V3 tip=q+d*(radius*g.range(.26f,1.18f))+u*(radius*g.range(-.26f,.23f));
        tip.y=std::max(.002f,tip.y);
        tube(end,{{q-d*.006f,.0018f},{q+d*.005f,.0014f},{tip,.0007f}},ROPE,5,0xac9277);
    }
}

// Shape the bore into the trunk itself. Forty stitches around the
// mouth blend into a tapered tunnel, just wider than the through pin.
// A single long check follows a chord through the offset heartwood.
Mesh madeFast() {
    Mesh m; Rng g(seed+51);
    constexpr int n=128;
    float heights[]={-.35f,.0f,.048f,.136f,.205f,.25f,.31f,.38f,.43f,.478f,
                     .504f,.516f,.529f,.541f,.554f,.567f,.580f,.592f,.604f,
                     .629f,.651f,.661f,.667f};
    constexpr int count=std::size(heights);
    V3 rows[count][n];
    auto index=[&](int i){return (i+n)%n;};
    for(int i=0;i<n;i++) {
        float a=TAU*i/n;
        V3 dir{cosf(a),0,sinf(a)};
        bool crack=i==17||i==47;
        float w=g.range(-.0012f,.0012f)+.002f*cosf(5*a)-.001f*sinf(13*a);
        float cut=g.range(.004f,.010f)+.012f*saturate(cosf(2*a+.5f));
        for(int j=0;j<count;j++) {
            float h=heights[j];
            float r=(j<3?.168f:j<8?.156f:.16f)+w;
            r-=j==22?cut:j==21?.32f*cut:0;
            r-=crack?saturate((h-.38f)*3.73f)*.027f:i==95?.014f*saturate((h-.21f)*3):0;
            float y=h+.006f*sinf(a+.42f)*saturate((h-.53f)*10);
            rows[j][i]=dir*r+Y*y;
        }
    }
    // Ease each of the two mortise lips into the shank. No cap over
    // the hole. The dowel passes right through with a seated shoulder.
    for(int side:{-1,1}) {
        int centre=side>0?0:n/2;
        std::vector<V3> loop;
        for(int j=10;j<=18;j++) for(int k=-6;k<=6;k++) {
            if(abs(k)<6&&j>10&&j<18) continue;
            float y=(j-14)*.25f,z=k/6.f;
            V3& p=rows[j][index(centre+k)];
            V3 v=normalize(V3{0,y,z*side})*.042f;
            p={side*.154f,.554f+v.y,v.z};
        }
        for(int k=-6;k<6;k++) loop.push_back(rows[10][index(centre+k)]);
        for(int j=10;j<18;j++) loop.push_back(rows[j][index(centre+6)]);
        for(int k=6;k> -6;k--) loop.push_back(rows[18][index(centre+k)]);
        for(int j=18;j>10;j--) loop.push_back(rows[j][index(centre-6)]);
        for(size_t i=0;i<loop.size();i++) {
            V3 a=loop[i],b=loop[(i+1)%loop.size()];
            V3 c{side*.144f,.554f,0};
            V3 d=c+(a-X*a.x-Y*.554f)*.86f,e=c+(b-X*b.x-Y*.554f)*.86f;
            m.quad(a,b,e,d,WOOD,0x887365);
            m.quad(d,e,e-X*e.x,d-X*d.x,DARK_WOOD,0x574137);
        }
    }
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        m.tri(-Y*.35f,rows[0][i],rows[0][k],WOOD);
        for(int j=0;j+1<count;j++) {
            if(j>=10&&j<18&&(i%64<6||i%64>=58)) continue;
            bool check=i==16||i==17||i==46||i==47||i==94||i==95;
            Tint tone=check?0x4a382b:j<3?0x736865:j<5?0x988466:j<9?0xc3b198:0xaa9f8c;
            m.quad(rows[j][i],rows[j+1][i],rows[j+1][k],rows[j][k],WOOD,
                   fade(tone,g.range(.91f,1)));
        }
    }
    // Flatten the end cut except at a splintered crescent. Saw checks
    // open at one lip then taper along the fibres across the end grain.
    V3 c{.018f,.667f,-.013f};
    auto end=[&](int i,float f) {
        V3 p=mix(c,rows[count-1][i],f);
        p.y=c.y+.042f*p.x-.018f*p.z+.001f*sinf(117*length(p-c));
        float loss=saturate(1-216*fabsf(p.z-.088f+.03f*p.x));
        p.y-=.012f*loss;
        return p;
    };
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        V3 p=c,q=c;
        for(int j=1;j<=14;j++){
            V3 a=end(i,j/14.f),b=end(k,j/14.f);
            Tint tone=j%3==1?0xb9a182:0xc9b391;
            if(j==1) m.tri(c,b,a,WOOD,tone);
            else m.quad(p,q,b,a,WOOD,tone);
            p=a; q=b;
        }
        m.quad(rows[22][i],p,q,rows[22][k],WOOD,0x997d64);
    }
    tube(m,{{{-.118f,.663f,.09f},.0024f},{{-.083f,.6625f,.089f},.0037f},
        {{-.041f,.664f,.092f},.0015f},{{.073f,.667f,.086f},.0005f}},DARK_WOOD,6);
    return m;
}
Mesh dowel() {
    Mesh m;
    lathe(m,{},{{-.254f,.021f},{-.249f,.026f},{-.194f,.031f},{-.157f,.032f},
        {-.141f,.035f},{.139f,.035f},{.157f,.038f},{.16f,.046f},{.172f,.047f},
        {.184f,.041f},{.238f,.039f},{.25f,.033f}},DARK_WOOD,17,0xd7c0a6);
    // Wedge through the small end keeps the pin from working out.
    slab(m,{-.055f,-.193f,.012f},{-.057f,-.205f,.012f},{.068f,-.221f,.012f},
           {.064f,-.191f,.012f},.024f,WOOD,.002f,0xd8c7ab);
    return m;
}

void Port::posts() {
    Rng g(seed+52);
    Mesh post=madeFast(),fall;
    MeshId crossPin=s.addMesh(tie,dowel());
    std::vector<V3> turns;
    // Lead centre remains at radius .185 and .410 above deck. The next
    // turns bed on the trunk, and the slack end crosses the last turn.
    for(int i=0;i<=152;i++) {
        float u=i/48.f,t=TAU*u;
        float r=.179f+.006f*saturate(1-4*u)+.0013f*sinf(3*t);
        if(i>139) r+=.035f*saturate((i-139)/13.f);
        turns.push_back({r*sinf(t),.410f-.049f*u+.003f*sinf(t),r*cosf(t)});
    }
    turns.insert(turns.end(),{{.212f,.233f,.067f},{.222f,.212f,.019f},
           {.213f,.186f,-.029f},{.187f,.16f,-.073f},{.172f,.132f,-.105f},
           {.222f,.097f,-.135f},{.291f,.049f,-.142f},{.371f,.026f,-.123f},
           {.484f,.0218f,-.106f}});
    std::vector<V3> path=smoothLine(turns);
    std::vector<V3> loose{path.back(),{.59f,0,-.105f},{.705f,0,-.123f},{.799f,0,-.129f}};
    for(int i=0;i<=247;i++) {
        float u=i/54.f,t=TAU*u-.05f;
        float x=.92f+.029f*sinf(3.3f*u)+.028f*u;
        float z=-.443f+.023f*cosf(3.7f*u);
        float r=.343f-.035f*u+.022f*cosf(3.7f*u)+.006f*sinf(3*t-.74f*u);
        loose.push_back({x+r*sinf(t),0,z+(.76f*r+.018f*cosf(4.9f*u))*cosf(t)});
    }
    loose.insert(loose.end(),{{.91f,0,-.555f},{.874f,0,-.484f},{.91f,0,-.415f},
                {1.016f,0,-.371f},{1.138f,0,-.353f},{1.239f,0,-.323f},
                {1.34f,0,-.274f},{1.422f,0,-.248f},{1.513f,0,-.232f}});
    auto slack=fallLine(loose);
    size_t join=path.size()-1;
    path.insert(path.end(),slack.begin()+1,slack.end());
    twisted(post,path,.025f,5.13f,&fall,join);
    MeshId grip=s.addMesh(tie,std::move(post));
    MeshId tail=s.addMesh(coil,std::move(fall));
    auto add=[&](float x,float z,bool reversed=false,bool dusk=false) {
        V3 p=at(x,z);
        V3 front=dusk?-Z:Z;
        w.anchors.push_back({"bollard",p+front*.185f+Y*.41f,dusk?PI:0});
        Affine pose{reversed?-X:X,Y,front,p};
        Tint t=fade(WHITE,g.range(.76f,.99f));
        put(grip,tie,pose,t); put(tail,coil,pose,t);
        put(crossPin,tie,pose*translate(Y*.554f)*rotZ(-PI*.5f),t);
        for(float s:{-1.f,1.f}) {
            beamAt(g,tie,p+X*(s*.165f)+Y*.028f-Z*.145f,
                   p+X*(s*.165f)+Y*.028f+Z*.145f,.067f,.066f,DARK_WOOD);
            pin(tie,p+X*(s*.165f)-Y*.183f,p+X*(s*.165f)+Y*.078f,.014f);
        }
    };
    add(133,169.6f); add(112.65f,169.6f);
    for(float x:{-76,-64,-46,-35,-18,-5,14,26,41,52,72,83,95,106,121,134})
        // In the eastern pair the outer tail runs to the east of its
        // post, away from both the walker and the working end of the net.
        add(x,149.60f,g.chance(.5f)&&x!=83);
    for(float x:{45,50,59,67}) add(x,rail(x)-4.105f,x>58,true);
}

// Three horizontal turns and a pair of diagonal frappings bite into
// a notched standard. The corner lines pass over this knot.
void binding(Mesh& m,V3 p,float radius=.066f) {
    std::vector<Knot> path;
    for(int j=0;j<=84;j++) {
        float a=TAU*j/24.f;
        path.push_back({p+V3{radius*cosf(a),-.028f+j*.00071f,radius*sinf(a)},.009f});
    }
    tube(m,path,ROPE,6);
    for(int j=0;j<2;j++) {
        std::vector<Knot> cross;
        for(int i=0;i<=26;i++) {
            float a=TAU*i/26;
            cross.push_back({p+V3{.055f*cosf(a),.076f*cosf(a),radius*1.32f*sinf(a)+.016f*j},.009f});
        }
        tube(m,cross,ROPE,6,0xceba99);
    }
}
constexpr float hp=2.67f;
constexpr float hpole(float z) { return hp+.121f*(2.78f-z); }
V3 clothPoint(float u,float v) {
    float z=2.78f*v,x=4.8f*u-2.4f;
    float U=sinf(PI*u),V=sinf(PI*v);
    float catenary=.325f*U*(.69f+.44f*V)+.134f*V;
    float fold=.057f*sinf(52*u+1.9f*V-3*v)*(.42f+.71f*V)*U+
               .025f*cosf(35*v+8*u)*V+.041f*sinf(31*u+8*v)*V+
               .012f*cosf(123*u+6*v)*U+.056f*cosf(18*PI*u)*U*(1-V);
    return {x+.129f*V*(1-2*u),hpole(z)-catenary+fold,z};
}

// Hew the bark off the uprights but keep a few high ridges of sapwood.
// Mortises receive the lintels and braces below the lashed head.
Mesh stave(Rng& g,float h) {
    Mesh m;
    constexpr int n=18;
    float levels[]={.18f,.246f,.31f,.56f,1.53f,h-.42f,h-.13f,h-.028f,h+.033f,
                    h+.137f,h+.187f,h+.197f};
    V3 loop[12][n];
    for(int j=0;j<n;j++) {
        float a=TAU*(j+g.range(-.19f,.19f))/n;
        V3 v{cosf(a),0,sinf(a)};
        float r=g.range(.057f,.061f);
        for(int k=0;k<12;k++) {
            float broad=k<3?.019f:k==3?.015f:k<6?.007f:k==11?-.006f:0.f;
            float w=r+broad+g.range(-.003f,.002f);
            if(j==3&&k>=7) w-=.012f;
            loop[k][j]=v*w+Y*(levels[k]+(k==11?g.range(-.004f,.008f):0))
                +X*(k==4?.015f:k==5?.008f:0);
        }
    }
    for(int j=0;j<n;j++) {
        int i=(j+1)%n;
        for(int k=0;k<11;k++) {
            Tint t=k<3?0x746356:k>6?0xbbaf9b:j==8||j==12?0xa1adb3:0xc2ccda;
            m.quad(loop[k][j],loop[k+1][j],loop[k+1][i],loop[k][i],WOOD,fade(t,g.range(.73f,1)));
        }
        m.tri(Y*.18f,loop[0][j],loop[0][i],DARK_WOOD);
        m.tri(Y*(h+.197f),loop[11][i],loop[11][j],WOOD);
    }
    return m;
}

// The larger shade bays hold exports a step back from the lights.
// Leave the central road, the cross passage at the gate and the
// strips at the prow and stern clear for carriers.
struct TradingBay { float x,z,w,d,h; Tint cloth; bool stacked; };
constexpr TradingBay marketBays[]={
    {-87.4f,137.32f,6.52f,3.21f,3.82f,0xe8cfaf,true},
    {-78,136.73f,5.83f,3.91f,3.08f,0xa66545,false},
    {-68,144.52f,5.96f,2.98f,3.07f,0xdac6a2,true},
    {-56,144.11f,7.27f,3.11f,3.74f,0xc99963,true},
    {-54,137.41f,5.04f,2.94f,3.14f,0xe8d7bc,false},
    {-48,136.61f,5.02f,2.58f,2.88f,0x88989b,false},
    {-42,143.91f,5.56f,2.79f,3.37f,0xf3ddae,true},
    {-26,144.16f,6.28f,3.28f,3.92f,0xe9ba81,true},
    {-20,136.76f,5.13f,3.76f,2.83f,0xb38566,false},
    {-.42f,144.15f,6.34f,3.25f,3.48f,0xe5bd87,true},
    {6,137.22f,6.87f,3.27f,3.84f,0xd1ac74,true},
    {12,144.12f,5.21f,2.81f,2.94f,0x88989b,false},
    {25,136.72f,6.41f,3.75f,3.37f,0xb98b65,true},
    {31.74f,144.23f,6.55f,2.92f,3.71f,0xf6d797,true},
    {38.29f,144.22f,4.64f,2.96f,2.79f,0xb07650,false},
    {44,137.76f,4.62f,2.91f,2.94f,0xe3cfb7,false},
    {56.96f,144.23f,6.22f,3.01f,3.61f,0xf2d992,true},
    {63,136.6f,5.33f,3.17f,3.04f,0x879698,false},
    {69,136.87f,5.13f,2.83f,2.61f,0xc7a779,false},
    {78,137.55f,5.81f,2.93f,3.17f,0xe0c99b,true},
    {92.73f,144.72f,4.92f,2.61f,2.82f,0x985542,false},
    {110,136.87f,5.13f,2.81f,2.93f,0xe1ceaa,false},
    {116,137.33f,5.21f,2.89f,2.97f,0xb68751,false},
    {131,144.41f,6.42f,3.29f,3.38f,0xe2c69c,true}
};

void Port::awnings() {
    Rng g(seed+60);
    Mesh poles;
    Rng stitch(seed+61);
    for(int side:{-1,1}) {
        float x=side*2.4f;
        for(float z:{0.f,2.78f}) {
            // Oak standards keyed into stone sockets, with a tether hole
            // just beneath the crossed lintels. Feet are kept above splash.
            V3 p{x,0,z}; float h=hpole(z);
            ashlar(poles,p+Y*.071f,{.327f,.142f,.343f},LIMESTONE,g.next(),.013f);
            ashlar(poles,p+Y*.19f,{.245f,.106f,.252f},LIMESTONE,g.next(),.010f);
            append(poles,stave(stitch,h),translate(p));
            post(poles,p+Y*.235f,p+Y*.297f,.101f,.093f,DARK_WOOD,14,.005f);
            for(int k=0;k<3;k++) {
                float z1=.039f*(k-1);
                beam(poles,p+X*.067f+Y*.231f+Z*z1,p+X*.11f+Y*.264f+Z*z1,.024f,.021f,WOOD,.003f);
            }
            V3 top=p+Y*h;
            binding(poles,top+Y*.06f);
            // Offset the knee to the back of the lintel. This frees the
            // forward hem and puts the draw peg through both timbers.
            V3 back=Z*(z>1?.072f:-.062f);
            beam(poles,top-X*(.52f*side)+Y*.077f-back,top-Y*.456f-back,.056f,.075f,WOOD,.01f);
            post(poles,top-Y*.39f-Z*.122f,top-Y*.39f+Z*.112f,.013f,.014f,DARK_WOOD,8,.002f);
            V3 pin=top-X*(side*.482f)+Y*.067f;
            post(poles,pin-Z*.12f,pin+Z*.042f,.011f,.013f,DARK_WOOD,10,.002f);
            for(int k=0;k<3;k++) {
                // Figure-of-eight turns hug the intersecting spars.
                std::vector<Knot> lashing;
                for(int i=0;i<=68;i++) {
                    float a=TAU*i/68;
                    V3 p=top+V3{.106f*cosf(a),.057f+.102f*sinf(2*a),.105f*sinf(a)};
                    lashing.push_back({p+X*((k-1)*.016f),.0084f});
                }
                tube(poles,lashing,ROPE,7,0xd8c7aa);
            }
            tube(poles,{{top+V3{.062f,.06f,.041f},.008f},{top+V3{.091f,.01f,.085f},.008f},
                {top+V3{.056f,-.071f,.098f},.007f},{top+V3{.058f,-.152f,.083f},.006f}},ROPE,7);
            for(int j=0;j<5;j++) {
                float u=side>0?1-j*.013f:j*.013f;
                rope(poles,top+Y*.019f,clothPoint(u,z>1?1:0),.006f,.006f,ROPE,6);
            }
        }
        post(poles,{x,hpole(-.21f)+.015f,-.21f},{x,hpole(3.f)+.015f,3.f},
             .041f,.046f,WOOD,14,.009f,0xc1a68b);
    }
    for(float z:{0.f,2.78f}) {
        post(poles,{-2.58f,hpole(z)+.093f,z},{2.58f,hpole(z)+.093f,z},
             .05f,.046f,WOOD,15,.007f,0xae9a81);
        for(int i=1;i<9;i++) {
            V3 p=clothPoint(i/9.f,z>1?1:0);
            std::vector<Knot> stitches;
            for(int q=0;q<=22;q++) {
                float a=TAU*q/22.f;
                V3 b{p.x+.013f*cosf(a),hpole(z)+.093f+.057f*cosf(a),z+.057f*sinf(a)};
                stitches.push_back({b,.006f});
            }
            tube(poles,stitches,ROPE,6);
            for(int k:{-1,1}) rope(poles,stitches[11].p,p+X*(k*.019f),.005f,.008f,ROPE,8,5);
        }
    }
    // Divide each main panel across its span. The two edges of every
    // strip share their motion with their neighbours. The first and
    // last edges stay fixed on the ropes. Motion is continuous along Z,
    // with the upper corners and their lashings on the stationary frame.
    constexpr int bands=18;
    MeshId panels[bands],flaps[4];
    Tint canvas[8];
    for(Tint& c:canvas) c=fade(WHITE,stitch.range(.78f,1));
    for(int row=0;row<bands;row++) {
        float offset=2.78f*(row+.5f)/bands;
        Mesh cloth;
        for(int j=0;j<8;j++) {
            std::vector<V3> strip;
            for(int k=0;k<=3;k++) for(int i=0;i<=16;i++)
                strip.push_back(clothPoint((16*j+i)/128.f,(row+k/3.f)/bands)-Z*offset);
            sheet(cloth,17,4,strip,.0032f,SAIL,canvas[j]);
            std::vector<Knot> seam;
            for(int k=0;k<=3;k++) seam.push_back({strip[k*17],.0061f});
            tube(cloth,seam,SAIL,6,0xb1a797);
            if(j==7) {
                seam.clear();
                for(int k=0;k<=3;k++) seam.push_back({strip[k*17+16],.008f});
                tube(cloth,seam,SAIL,6,0xc6b296);
            }
            // A doubled patch over a tear. Slip stitches run round the
            // edge of the repair and travel with the cloth beneath them.
            if(j==2&&row>8&&row<13) {
                std::vector<V3> patch;
                for(int k=0;k<=3;k++) for(int i=2;i<=14;i++)
                    patch.push_back(strip[k*17+i]+Y*.009f);
                sheet(cloth,13,4,patch,.0037f,FABRIC,0xc2b497);
                for(int x:{0,12}) for(int k=0;k<3;k++) {
                    V3 a=patch[13*k+x],b=patch[13*(k+1)+x];
                    rope(cloth,a-Y*.009f,mix(a,b,.47f)+Y*.006f,.0017f,0,ROPE,3,5);
                }
            }
        }
        panels[row]=s.addMesh(shade,std::move(cloth));
    }
    for(int j=0;j<2;j++) {
        std::vector<Knot> seam;
        for(int i=0;i<=128;i++) seam.push_back({clothPoint(i/128.f,float(j)),.009f});
        tube(poles,seam,ROPE,7,0xceba95);
    }
    // Four scraps are hemmed over the forward bearer. Wind in the lee
    // lifts the shorter, less weighted pieces sooner than the others.
    float hems[]={-2.228f,-1.25f,.219f,1.453f,2.226f};
    for(int i=0;i<4;i++) {
        Mesh flap;
        float phase=stitch.range(0,TAU),length=stitch.range(.177f,.344f);
        int n=47;
        std::vector<V3> valance;
        for(int t=0;t<=12;t++) for(int j=0;j<=n;j++) {
            float u=float(j)/n,v=t/12.f;
            float span=sinf(PI*u),crease=cosf(17*u+phase-1.36f*v)*sinf(7*u+phase);
            float y=(length+.065f*span+.021f*sinf(19*u+phase))*v+v*v*stitch.range(-.008f,.010f);
            float z=(.073f*crease+.041f*sinf(32*u+2*v))*v+.057f*v*v;
            valance.push_back({mix(hems[i]+.005f,hems[i+1]-.005f,u)+.035f*v*(1-2*u)-.021f*v,-y,z});
        }
        sheet(flap,n+1,13,valance,.0036f,SAIL);
        std::vector<Knot> bindingLine;
        for(int j=0;j<=n;j++) {
            V3 p=valance[j+(n+1)*12];
            bindingLine.push_back({p,.004f});
            if(stitch.chance(.46f)) {
                float v=stitch.range(.017f,.123f);
                tube(flap,{{p,.0028f},{p-Y*(v*.65f)-Z*.012f,.0016f},
                        {p-Y*v-Z*stitch.range(.01f,.049f)-X*.012f,.0009f}},SAIL,5);
            }
        }
        tube(flap,bindingLine,SAIL,6,0x987253);
        for(int k=0;k<4;k++) {
            V3 p{mix(hems[i],hems[i+1],.1f+.267f*k),hp+.093f,2.78f};
            std::vector<Knot> loop;
            for(int q=0;q<=26;q++) {
                float t=TAU*q/26.f;
                loop.push_back({p+Z*(.054f*cosf(t))+Y*(.056f*sinf(t))+X*(.011f*sinf(t)),.0044f});
            }
            tube(poles,loop,ROPE,6);
        }
        flaps[i]=s.addMesh(shade,std::move(flap));
    }
    auto frame=s.addMesh(shade,std::move(poles));
    auto place=[&](float x,float z,float width,float depth,float h,Tint color) {
        Affine atSite=translate(at(x,z))*scale({width/4.8f,h/hp,depth/2.78f});
        put(frame,shade,atSite,fade(WHITE,g.range(.78f,1)));
        float phase=g.range(0,TAU),hz=g.range(.32f,.53f);
        for(int j=0;j<bands;j++) {
            float dz=2.78f/bands;
            auto id=s.place(panels[j],atSite*translate(Z*(dz*(j+.5f))),INHERIT,color,{},shade);
            std::array<Affine,40> cycle;
            for(int k=0;k<int(cycle.size());k++) {
                auto lift=[&](float v){
                    float t=TAU*k/cycle.size()+4.36f*v;
                    float blow=sinf(t)+.32f*sinf(2*t+1.11f)+.14f*cosf(3*t-.24f);
                    return (X*(.029f*cosf(t))+Y*(.079f*blow))*sinf(PI*v);
                };
                V3 a=lift(j/float(bands)),b=lift((j+1)/float(bands));
                cycle[k]={X,Y,Z+(b-a)/dz,.5f*(a+b)};
            }
            s.animate(id,cycle,hz,phase);
        }
        for(int k=0;k<4;k++) {
            Motion wave;
            wave.axis=X; wave.angle=.273f+.037f*k; wave.phase=phase+.84f*k;
            wave.hz=hz*2;
            put(flaps[k],shade,atSite*translate({0,hp+.093f,2.832f})*rotX(.226f),
                fade(color,stitch.range(.74f,1)),INHERIT,wave);
        }
    };
    place(116.35f,164.27f,5.28f,1.61f,2.58f,0xe8d7b8);
    place(129.26f,164.28f,4.67f,2.71f,2.49f,0xf6edd8);
    place(136.45f,164.24f,4.78f,2.91f,2.63f,0xe9dccb);
    for(auto site:marketBays) place(site.x,site.z,site.w,site.d,site.h,site.cloth);
}

// Follow opposite diagonals across one shared lifted surface. At each
// diamond the two legs meet a raised knot. The weighted footrope curls
// in the dust while the corked headrope hangs in a catenary.
Mesh seine(bool drying) {
    Mesh m; Rng g(seed+70+drying);
    int nx=drying?58:50,ny=drying?22:28;
    // Settle the loose line first. Sample its upper envelope across a
    // fine grid, then pass tension from the high points to the adjacent
    // knots. The foot rope stays on the stones below the last row.
    constexpr int nxg=132,nyg=68;
    float bed[nyg][nxg]{};
    if(!drying) {
        std::vector<V3> basket{{-.72f,0,.22f},{-.63f,0,.193f},{-.54f,0,.153f}};
        for(int i=0;i<362;i++) {
            float u=i/56.f,t=TAU*u-.96f;
            float r=.504f+.047f*sinf(3.52f*u)-u*.024f+.035f*sinf(4*t+u);
            float x=-.078f+.118f*cosf(u*2.5f),z=-.021f+.049f*sinf(u*3.61f);
            basket.push_back({x+r*sinf(t),0,z+.43f*r*cosf(t)+.031f*sinf(t*4)});
        }
        basket.insert(basket.end(),{{.374f,0,-.114f},{.461f,0,.039f},{.566f,0,.094f},
                        {.719f,0,.119f},{.802f,0,.207f}});
        auto stock=smoothLine(basket);
        settle(stock,.032f);
        Mesh heap;
        twisted(heap,stock,.032f,4.35f);
        append(m,heap,{},INHERIT,0x968875);
        for(int j=0;j<nyg;j++) for(int i=0;i<nxg;i++) {
            V3 p{(i-66)*.016f,0,(j-34)*.016f};
            bed[j][i]=std::max(.012f,over(stock,p,stock.size(),.044f,.033f)+.0055f);
        }
        for(int q=0;q<27;q++) for(int j=1;j+1<nyg;j++) for(int i=1;i+1<nxg;i++) {
            float peak=std::max(std::max(bed[j][i+1],bed[j][i-1]),std::max(bed[j-1][i],bed[j+1][i]));
            float mean=(bed[j+1][i]+bed[j-1][i]+bed[j][i-1]+bed[j][i+1])*.25f;
            bed[j][i]=std::max(bed[j][i],std::max(peak-.021f,mean-.00074f));
        }
    }
    auto pointAt=[&](float u,float v) {
        float U=sinf(PI*u),V=sinf(PI*v);
        if(drying)
            return V3{(u-.5f)*3.72f+.12f*V*(1-2*u),2.03f-1.422f*v-.354f*U,
                      .12f*V+.075f*sinf(32*u)*v+.034f*cosf(42*u+9*v)*V};
        float x=(u-.5f)*1.77f+.045f*sinf(15*v+19*u)+.023f*cosf(21*u+.9f*V);
        float z=(v-.52f)*.863f+.028f*cosf(31*u+6*v)*U+.032f*V*sinf(12*v+8*u);
        float a=x/.016f+66,b=z/.016f+34;
        int i=int(a),j=int(b);
        float y=mix(mix(bed[j][i],bed[j][i+1],a-i),mix(bed[j+1][i],bed[j+1][i+1],a-i),b-j);
        return V3{x,y+.009f*U*V*sinf(8*u+14*v)*sinf(81*u+3*v),z};
    };
    for(int j=0;j<=ny;j++) for(int i=0;i<=nx;i++) {
        if((i+j)%2) continue;
        V3 p=pointAt(float(i)/nx,float(j)/ny);
        float t=TAU*g.unit();
        V3 v=drying?Z:Y;
        if(drying) ellipsoid(m,p,{.009f,.008f,.009f},ROPE,5,4,0x9e8463);
        else tube(m,{{p+V3{-.009f,0,-.006f},.0035f},{p+V3{-.004f,.006f,.003f},.0045f},
             {p+V3{.006f,.003f,.004f},.0045f},{p+V3{.005f,0,-.005f},.0036f}},ROPE,6,0xb6a288);
        for(int q:{-1,1}) if(i+q>=0&&i+q<=nx&&j<ny) {
            V3 b=pointAt(float(i+q)/nx,float(j+1)/ny);
            V3 c=pointAt((i+q*.5f)/nx,(j+.5f)/ny)+v*(.0034f*sinf(t));
            tube(m,{{p,.0048f},{c,.00355f},{b,.0044f}},ROPE,5,
                        fade(0xcebd9a,g.range(.66f,1)));
        }
    }
    for(int side=0;side<4;side++) {
        std::vector<Knot> border;
        int count=side<2?nx:ny;
        for(int i=0;i<=count;i++) {
            float u=i/float(count);
            V3 p=side<2?pointAt(u,float(side)):pointAt(float(side-2),u);
            border.push_back({p,side<2?.012f:.0082f});
            if(side==0 && i%7==3) {
                // Cylindrical bark floats retained by two short seizings.
                V3 dir=normalize(pointAt(u+.01f,0)-pointAt(u-.01f,0));
                float r=drying?.041f:g.range(.019f,.030f);
                if(!drying) p.y=r+.002f;
                V3 start=p-dir*(r*1.78f), end=p+dir*(r*1.75f);
                post(m,start,end,r,r*.89f,BARK,11,.008f,0xd0b98f);
                for(float a:{.22f,.79f}) {
                    V3 c=mix(start,end,a);
                    post(m,c-dir*.005f,c+dir*.005f,r*1.04f,r*1.05f,ROPE,11,.002f);
                }
                if(!drying) {
                    V3 v=normalize(cross(dir,Y));
                    std::vector<Knot> lace;
                    for(int j=0;j<=18;j++) {
                        float a=TAU*j/18;
                        lace.push_back({p+(v*cosf(a)+Y*sinf(a))*(r*.99f),.0027f});
                    }
                    tube(m,lace,ROPE,5);
                    tube(m,{{lace[0].p,.003f},{p+v*r+Y*.009f,.004f},
                            {pointAt(u,.04f),.003f}},ROPE,5);
                }
            }
            if(side==1 && i%6==3) {
                V3 a=drying?p-Y*.075f:p+Z*.048f+Y*.012f;
                ellipsoid(m,a,{.021f,.024f,.033f},WET_ROCK,10,5,drying?WHITE:0x78756a);
                if(!drying) {
                    V3 b=a+Y*.018f;
                    tube(m,{{p-X*.012f,.004f},{a-X*.021f,.004f},{b-X*.011f,.004f},
                            {b+Y*.007f,.004f},{b+X*.011f,.004f},{a+X*.021f,.004f},
                            {p+X*.012f,.004f}},ROPE,6);
                }
                tube(m,{{p,.005f},{a+X*.021f,.005f},{a-Y*.018f,.005f},
                        {a-X*.021f,.005f},{p,.005f}},ROPE,5);
            }
        }
        tube(m,border,ROPE,7,0xbda986);
    }
    if(drying) {
        for(int side:{-1,1}) {
            V3 p=X*(side*1.88f);
            ashlar(m,p+Y*.112f,{.369f,.224f,.416f},LIMESTONE,g.next(),.026f);
            post(m,p+Y*.18f,p+Y*2.19f,.072f,.056f,WOOD,14,.008f);
            binding(m,p+Y*2.05f);
            for(int k:{-1,1})
                beam(m,p+Y*.82f,p+V3{0,.022f,.58f*k},.064f,.072f,WOOD,.006f);
            post(m,p+Y*.75f-X*.095f,p+Y*.75f+X*.094f,.015f,.015f,DARK_WOOD,9);
        }
    }
    return m;
}

void Port::nets() {
    auto loose=s.addMesh(net,seine(false)), upright=s.addMesh(hang,seine(true));
    for(V3 p:{at(133.78f,168.235f),at(119.19f,169.15f),at(-71,148.58f),
              at(84.88f,148.21f),at(89.52f,147.97f),at(-34,146.68f)})
        put(loose,net,translate(p));
    for(V3 p:{at(-72.84f,146),at(-36.5f,145.6f),at(85.12f,146.35f),at(89.63f,146.45f)})
        put(upright,hang,translate(p));
}

// Rolled wool is exported in cases. Keep the diameter inside the
// envelope of the carrying knots. Ties compress each roll beside the
// projecting wooden core. A folded flap tucks under the outer turn.
Mesh wool(uint32_t id,Tint dye) {
    Rng g(id); Mesh m;
    float h=g.range(.348f,.395f);
    lathe(m,{},{{0,.011f},{.012f,.012f},{h+.014f,.012f},{h+.018f,.009f}},WOOD,11,0xb1876a);
    lathe(m,{},{{.001f,.012f},{.001f,.054f},{.005f,.061f},{.031f,.062f},
        {.049f,.058f},{.069f,.058f},{.077f,.062f},{.17f,.064f},
        {h-.115f,.064f},{h-.089f,.059f},{h-.076f,.058f},{h-.059f,.062f},
        {h-.022f,.063f},{h-.004f,.057f},{h-.004f,.011f},{.001f,.012f}},FABRIC,29,dye);
    std::vector<V3> edge;
    std::vector<Knot> fold;
    for(int i=0;i<=173;i++) {
        float t=i/173.f,r=.015f+.044f*t,a=6.1f*TAU*t;
        V3 radial{cosf(a),0,sinf(a)};
        fold.push_back({radial*(r+.0006f*sinf(7*a))+Y*(h+.0012f*cosf(5*a)+.0017f*sinf(3*a)),.004f});
    }
    tube(m,fold,FABRIC,7,dye);
    for(int j=0;j<=24;j++) for(int i=0;i<=8;i++) {
        float t=j/24.f,u=i/8.f,a=1.63f*u+.033f*cosf(t*9);
        float y=t*(h-.012f)+.003f+.0024f*sinf(16*u);
        float squeeze=saturate(1-fabsf(y-.059f)*39)+saturate(1-fabsf(y-h+.087f)*35);
        float r=.063f-.005f*squeeze+.0037f*sinf(4*t+9*u)*u;
        edge.push_back({cosf(a)*r,y,sinf(a)*r});
    }
    sheet(m,9,25,edge,.0034f,FABRIC,dye);
    for(float y:{.058f,h-.082f}) {
        std::vector<Knot> twine;
        for(int i=0;i<=69;i++) {
            float a=TAU*i/31;
            twine.push_back({V3{cosf(a),0,sinf(a)}*.062f+Y*(y+.00018f*i-.006f),.0032f});
        }
        tube(m,twine,ROPE,6,0xac986d);
        V3 p=twine.back().p;
        tube(m,{{p,.0031f},{p+V3{-.009f,.006f,.007f},.0031f},
                {p+V3{-.012f,-.009f,.007f},.0028f},{p+V3{-.016f,-.025f,.005f},.0021f}},ROPE,6);
    }
    return m;
}

// A pair of cleats braces the lid, with a turn under the floor on each
// side of the load. The 27 mm gap between the runners clears the cord.
Mesh lid() {
    Mesh m; Rng g(seed+84);
    for(int i=-2;i<=2;i++) {
        V3 c{0,.471f,.096f*i};
        append(m,board(g.next(),.632f),grain(c-X*.316f,c+X*.316f)*scale({.37f,1,.102f}),
               WOOD,fade(0xd9caaa,g.range(.62f,1)));
    }
    for(float x:{-.155f,.143f}) {
        V3 c{x,.50f,0};
        append(m,board(g.next(),.463f),grain(c-Z*.2315f,c+Z*.2315f)*scale({.255f,1,.139f}),
               WOOD,0xb2a593);
        for(int side:{-1,1}) for(int i=0;i<2;i++) {
            V3 p=c+Z*(.193f*side)+X*(i==1?.018f:-.018f);
            post(m,p-Y*.036f,p+Y*.021f,.0056f,.0062f,DARK_WOOD,8,.0018f);
        }
        std::vector<Knot> line;
        for(V3 p:{V3{0,.527f,.085f},V3{0,.526f,.217f},V3{0,.519f,.237f},V3{0,.49f,.252f},
                  V3{0,.455f,.259f},V3{0,.115f,.258f},V3{0,.049f,.248f},V3{0,.027f,.225f},
                  V3{0,.017f,.209f},V3{0,.016f,-.201f},V3{0,.022f,-.223f},V3{0,.041f,-.242f},
                  V3{0,.459f,-.25f},V3{0,.49f,-.244f},V3{0,.518f,-.234f},
                  V3{0,.526f,-.211f},V3{0,.526f,.083f}})
            line.push_back({p+X*x,.009f});
        tube(m,line,ROPE,8,0xd2bd91);
        // Slipped hitch and the short returning end lie across the board.
        V3 p=line.back().p;
        std::vector<Knot> wrap;
        for(int i=0;i<=93;i++) {
            float t=TAU*i/28;
            wrap.push_back({p+V3{.015f*cosf(t),.011f*sinf(t),.00054f*i-.026f},.0079f});
        }
        tube(m,wrap,ROPE,7,0xa28d70);
        V3 tip=p+V3{x<0?.085f:.109f,-.036f,x<0?-.154f:-.079f};
        tube(m,{{wrap.front().p,.007f},{p+V3{.028f,.013f,-.033f},.007f},
            {p+V3{.042f,-.008f,-.054f},.007f},{p+V3{.059f,-.037f,-.086f},.007f},
            {tip,.006f}},ROPE,7,0xa78a6d);
        for(int j=0;j<9;j++) {
            V3 q=tip+V3{.013f,sinf(j*2)*.003f,.004f*cosf(j)};
            tube(m,{{tip,.0018f},{q,.0014f},{q+V3{.006f,-.003f,.002f*sinf(7*j)},.0006f}},
                     ROPE,5,0x92754d);
        }
    }
    return m;
}

// Pads under the water jugs. Straw is pushed down round the two feet.
// The loose edge of the wrapping falls over one ledge.
Mesh wrapping() {
    Mesh m; Rng g(seed+85);
    for(int k=0;k<6;k++) {
        std::vector<V3> cloth;
        for(int j=0;j<=16;j++) for(int i=0;i<=24;i++) {
            float x=(i-12)*.0205f,z=(j-8)*.0228f;
            float y=.052f+.010f*k+.0017f*cosf(9*i+j+k);
            cloth.push_back({x+g.range(-.004f,.005f),y,z});
        }
        sheet(m,25,17,cloth,.011f,SAIL,k%2?0xc6b898:0xb9b4a4);
    }
    for(int i=0;i<185;i++) {
        float side=g.chance(.5f)?1.f:-1.f;
        V3 p{g.range(-.211f,.213f),.102f,side*g.range(.127f,.18f)};
        float h=g.range(.07f,.27f);
        V3 end=p+V3{g.range(-.063f,.055f),h,g.range(-.016f,.008f)};
        tube(m,{{p,.003f},{mix(p,end,.67f)+X*.017f,.0036f},{end,.0016f}},
                ROPE,5,fade(0xe1c99b,g.range(.63f,1)));
    }
    std::vector<V3> cloth;
    for(int j=0;j<=28;j++) for(int i=0;i<=27;i++) {
        float u=i/27.f,t=j/28.f;
        float y=j<12?.213f+.236f*t*28/12:j<20?.451f+.023f*sinf((j-12)*PI/8):.451f-.169f*(j-20)/8;
        float z=j<12?.168f:j<20?.168f+.106f*(j-12)/8:.274f+.031f*(j-20)/8;
        float lift=(.016f*sinf(17*u+2*t)+.009f*sinf(38*u-3*t))*(.3f+.7f*t);
        cloth.push_back({mix(-.216f,.046f,u)+.022f*sinf(t*4),y+fabsf(lift),z+lift});
    }
    sheet(m,28,29,cloth,.005f,FABRIC,0x955043);
    for(int j:{24,26}) {
        std::vector<Knot> hem;
        for(int i=0;i<=27;i++) hem.push_back({cloth[j*28+i]+Z*.003f,.0031f});
        tube(m,hem,FABRIC,6,0xe5d3ac);
    }
    return m;
}

// Each load has its own packing pressure. A diagonal tuck runs into
// the triangular end flaps. Mark the two binding tracks on the shaped
// cloth, then walk the same sections again to lay the cords over it.
Mesh woolPack(int lot) {
    Rng g(seed+124+lot);
    Mesh m;
    float pressure[]={.26f,.97f,.73f,.02f,.53f};
    float tight=pressure[lot],power=3.45f+4.3f*tight;
    float phase=g.range(-PI,PI);
    float cords[]={g.range(-.64f,-.39f),g.range(.38f,.61f),g.range(-.22f,.18f)};
    float weave[]={g.range(-.04f,.04f),g.range(-.057f,.057f),g.range(-.08f,.08f)};
    V3 size{.272f+g.range(-.018f,.01f),.201f-.066f*tight,.201f-.019f*tight};
    auto bell=[](float x){return expf(-x*x);};
    auto norm=[&](V3 p){
        return powf(powf(fabsf(p.x),power)+powf(fabsf(p.y),power)+powf(fabsf(p.z),power),1/power);
    };
    auto cord=[&](int k,float y){return cords[k]+weave[k]*y;};
    auto surface=[&](V3 a){
        V3 p=a/norm(a); float u=p.x,v=p.y,w=p.z;
        float bite=bell(12*(u-cord(0,v)))+bell(10*(u-cord(1,v)))+bell(9*(w-cord(2,v)));
        float crush=(.010f+.004f*tight)*bite;
        float seam=.069f+.51f*fabsf(w)+.08f*sinf(w*4+phase);
        float tuck=bell((1-fabsf(u))*4.71f);
        float loose=.0039f*sinf(7*u-5*v+2*w+phase)+.0052f*cosf(6*v+5*w-2*u+phase);
        float wr=.0032f*sinf(16*u+12*v+phase)+.0021f*sinf(21*w+7*u-7*v-phase);
        float crease=tuck*(.0091f*cosf(18*w+5*v+phase)-.023f*bell(10*(fabsf(v)-seam)));
        float wrinkle=(loose+wr+crease)*(1-.67f*saturate(bite))*(1.23f-tight*.47f);
        V3 q=p*(size+V3(wrinkle-crush));
        q.x+=.010f*v*cosf(phase);
        q.y=std::max(-.0005f,q.y+size.y-.015f);
        return q;
    };
    constexpr int N=36;
    for(int k=0;k<3;k++) for(float sign:{-1.f,1.f}) {
        auto at=[&](float u,float v) {
            V3 a{}; a[k]=sign; a[(k+1)%3]=u; a[(k+2)%3]=v*sign;
            return surface(a);
        };
        V3 pt[N+1][N+1],nr[N+1][N+1];
        for(int j=0;j<=N;j++) for(int i=0;i<=N;i++) {
            float u=2.f*i/N-1,v=2.f*j/N-1;
            V3 a=at(u+.025f,v)-at(u-.025f,v),b=at(u,v+.025f)-at(u,v-.025f);
            V3 n=normalize(cross(a,b));
            pt[j][i]=at(u,v); nr[j][i]=n;
            if(!j||!i) continue;
            Tint col=fade(WHITE,1-.29f*bell(pt[j][i].y/.049f));
            m.smooth(pt[j-1][i-1],pt[j-1][i],pt[j][i],nr[j-1][i-1],nr[j-1][i],n,FABRIC,col);
            m.smooth(pt[j-1][i-1],pt[j][i],pt[j][i-1],nr[j-1][i-1],n,nr[j][i-1],FABRIC,col);
        }
    }
    for(float sign:{-1.f,1.f}) for(float hand:{-1.f,1.f}) {
        std::vector<V3> fold;
        std::vector<Knot> seam;
        for(int j=0;j<=26;j++) for(int i=0;i<=5;i++) {
            float w=(j/13.f-1)*.871f*sign*hand,t=i*.20f;
            float v=mix(.051f+.45f*fabsf(w)+.073f*sinf(w*5+phase),.92f,t);
            V3 p=surface({sign,v*hand,w});
            p.x+=sign*(.0052f-.0037f*t+.001f*sinf(12*w+phase));
            fold.push_back(p);
            if(!i) {
                seam.push_back({p,.0029f});
                if(j%2==1) {
                    V3 a=surface({sign,(v-.073f)*hand,w-.015f});
                    V3 b=surface({sign,(v+.071f)*hand,w+.026f});
                    tube(m,{{a,.0011f},{p+X*(.0032f*sign),.00135f},
                            {b+X*(sign*.004f),.00117f}},ROPE,5,0xc2996c);
                }
            }
        }
        sheet(m,6,27,fold,.0023f,FABRIC,0xe3d7c0);
        tube(m,seam,FABRIC,6,0xab9074);
    }
    // Project exact polar sections onto the compressed cloth. The
    // longitudinal cord rises over each hoop and doubles back at the knot.
    int knotAt=lot&1;
    V3 knot{};
    for(int k=0;k<3;k++) {
        std::vector<Knot> loop;
        for(int i=0;i<192;i++) {
            float a=i*TAU/192;
            V3 p=k==2?V3{sinf(a),cosf(a),0}:V3{0,cosf(a),sinf(a)};
            p=p/norm(p);
            V3 q=p;
            for(int r=0;r<3;r++) {
                float c=cord(k,q.y);
                q=p*powf(1-powf(fabsf(c),power),1/power);
                q[k==2?2:0]=c;
            }
            auto grad=[&](float x){return copysignf(powf(fabsf(x),power-1),x);};
            V3 n=normalize({grad(q.x)/size.x,grad(q.y)/size.y,grad(q.z)/size.z});
            float lift=.0055f;
            if(k==2) {
                lift+=.0109f*(bell(7*(q.x-cord(0,q.y)))+bell(7*(q.x-cord(1,q.y))));
                lift+=.0044f*bell((1-fabsf(q.x))*8);
            }
            V3 pos=surface(q)+n*lift;
            pos.y=std::max(.0058f,pos.y);
            loop.push_back({pos,.0059f});
            if(k==2&&q.y>.77f&&fabsf(q.x-cord(knotAt,q.y))<.021f) knot=pos;
        }
        loop.push_back(loop.front());
        tube(m,loop,ROPE,9,0x956e49);
    }
    if(knot.y==0) throw std::logic_error("harbour: missing tie");
    std::vector<Knot> hitch;
    for(int i=0;i<=84;i++) {
        float t=i/84.f,a=t*TAU*2.48f;
        hitch.push_back({knot+V3{.051f*(t-.5f),.0118f*cosf(a),.013f*sinf(a)},.0052f});
    }
    V3 from=hitch.back().p;
    for(int i=1;i<=26;i++) {
        float t=i/26.f;
        V3 p=from+V3{.042f*t,.023f*sinf(PI*t),-.057f*t};
        p.y=mix(p.y,surface({p.x/size.x,1,p.z/size.z}).y+.0049f,t*t);
        hitch.push_back({p,.0053f});
    }
    tube(m,hitch,ROPE,8,0x967642);
    V3 tail=hitch.back().p;
    for(int j=0;j<7;j++) {
        V3 a=tail+V3{g.range(.006f,.015f),g.range(-.005f,.004f),g.range(-.011f,0)};
        tube(m,{{tail,.0018f},{a,.0007f}},ROPE,5,0xbd9771);
    }
    return m;
}

void Port::cargo() {
    Rng g(seed+80);
    auto jar=[&](V3 p,float yaw) {
        goods.place(Item::Freight,translate(p)*rotY(yaw),freight,g.next());
    };
    auto coverId=s.addMesh(crate,lid()),pad=s.addMesh(crate,wrapping());
    Rng packing(seed+86);
    MeshId bolts[6];
    Tint dyes[]={0x8299b2,0xc2a977,0xa74432,0xd2ab85,0xe5dcc8,0x74675c};
    for(int i=0;i<6;i++) bolts[i]=s.addMesh(crate,wool(packing.next(),dyes[i]));
    auto box=[&](V3 p,float yaw,int load=-1) {
        if(load==-1) load=packing.index(5);
        Affine pose=translate(p)*rotY(yaw);
        uint32_t id=g.next();
        bool lower=load==2||load==1||(load==4&&id%3==0);
        goods.place(lower?Item::SlungCrate:Item::Crate,pose,crate,id);
        if(id&1) pose=pose*rotY(PI);
        if(load<=2) {
            for(int i=-1;i<=1;i++) for(int j:{-1,1}) {
                if(load==2&&j==-1&&i!=1) continue;
                V3 c{.139f*i,.052f,.076f*j+.008f};
                put(bolts[packing.index(6)],crate,pose*translate(c)*rotY(packing.range(0,TAU)),
                        fade(WHITE,packing.range(.84f,1)));
            }
            if(load==0) put(coverId,crate,pose);
        } else if(load==3) {
            put(pad,crate,pose);
            for(int side:{-1,1})
                goods.place(Item::Jug,pose*translate({.121f*side,.112f,-.014f})*rotY(.083f*side),
                    crate,packing.next());
        }
    };
    MeshId loads[5];
    int shipment=0;
    for(int k=0;k<5;k++) loads[k]=s.addMesh(bale,woolPack(k));
    auto roll=[&](V3 p,float yaw) {
        int i=shipment++%5;
        Tint lot[]={0xc9957c,0xcdb278,0xdfc498,0xc3b2a2,0xbf8b70};
        put(loads[i],bale,translate(p)*rotY(yaw+((g.next()&1)?PI:0)),lot[i]);
    };
    auto basketAt=[&](V3 p,float yaw) {
        goods.place(Item::Basket,translate(p)*rotY(yaw),basket,g.next());
    };
    // In the match cut the lens sees the lip between the handles.
    // Keep the first jar on its own reed foot directly on the stone.
    jar(at(132.5f,168.4f),1.303f);
    jar(at(132.29f,167.931f),2.32f);
    jar(at(131.912f,168.61f),1.08f);
    jar(at(131.85f,168.14f),.93f);
    jar(at(131.76f,167.66f),1.77f);
    jar(at(131.44f,168.48f),1.75f);
    basketAt(at(130.83f,168.48f),.36f);
    box(at(130.19f,168.10f),1.43f,0);
    box(at(129.47f,168.68f),1.92f,2);
    box(at(128.92f,167.84f),1.62f,3);
    // One roll is already out of the middle case. A pair of folded
    // cloths under it protects the wool against the rough stone.
    Mesh cloth;
    for(int k=0;k<4;k++) {
        std::vector<V3> panel;
        for(int i=0;i<=14;i++) for(int j=0;j<=16;j++) {
            float u=j/16.f,v=i/14.f;
            float y=.004f+.006f*k+.0015f*sinf(15*v+22*u)+.002f*cosf(13*u+2*k);
            panel.push_back({.504f*(u-.5f)+.012f*sinf(7*v+k),y,
                             .317f*(v-.5f)+.027f*sinf(7*u+2*k)});
        }
        sheet(cloth,17,15,panel,.0065f,FABRIC,k<2?0xa85547:0xe6dac6);
    }
    Affine padPose=translate(at(129.39f,169.42f))*rotY(.23f);
    install(std::move(cloth),crate,padPose);
    put(bolts[0],crate,padPose*translate({-.183f,.087f,.013f})*rotZ(-PI*.5f));
    basketAt(at(128.34f,168.55f),-.38f);
    basketAt(at(128.03f,168.01f),.05f);
    for(int j=0;j<4;j++) for(int i=0;i<2;i++) jar(at(127.53f+j*.48f,164.8f+i*.48f),g.range(.7f,1.7f));
    box(at(129.82f,164.91f),.04f);
    basketAt(at(130.28f,165.54f),-.6f);
    for(float x:{130.75f,131.41f}) for(int i=0;i<2;i++) roll(at(x,164.83f+.52f*i),g.range(-.04f,.04f));
    for(int j=0;j<5;j++) for(int i=0;i<2;i++)
        jar(at(134.7f+j*.51f,164.79f+i*.48f),g.range(0,TAU));
    box(at(114.49f,164.88f),-.17f,1);
    box(at(115.39f,165.07f),.031f,0);
    box(at(116.28f,164.76f),.14f,3);
    box(at(117.19f,165.09f),-.26f,2);
    for(float x:{114.9f,115.58f,116.26f}) roll(at(x,165.59f),g.range(-.09f,.09f));
    for(float x:{117.77f,118.23f,118.70f}) jar(at(x,165.66f),g.range(0,TAU));
    // Three shelves on a cross-braced timber frame leave the lower level
    // free of splash. Dry wool above cases. Splayed stone feet, braces
    // to the rear, headed pegs and low guard rails at both ends.
    Mesh stand;
    constexpr float shelf[]={.293f,1.067f,1.813f};
    Rng joiner(seed+258);
    for(int sign:{-1,1}) for(int side:{-1,1}) {
        V3 p{1.046f*sign,0,.315f*side};
        ashlar(stand,p+Y*.049f,{.182f,.098f,.189f},LIMESTONE,joiner.next(),.013f);
        beam(stand,p+Y*.089f,p+Y*1.955f,.089f,.082f,DARK_WOOD,.006f);
    }
    for(float h:shelf) {
        for(int side:{-1,1}) {
            float x=1.047f*side;
            beam(stand,{x,h-.156f,-.416f},{x,h-.156f,.416f},.082f,.088f,WOOD,.006f);
            float z=.208f*side;
            beam(stand,{-1.141f,h-.081f,z},{1.141f,h-.081f,z},.086f,.083f,WOOD,.007f);
            beam(stand,{x,h+.088f,-.319f},{x,h+.088f,.319f},.049f,.046f,WOOD,.006f);
            // A pair of driven oak keys stops the end tenons from
            // withdrawing as dry stock shrinks on the rack.
            for(int q:{-1,1}) {
                V3 p{x*1.043f,h-.081f,.208f*q};
                slab(stand,p+V3{-.009f,.072f,.016f},p+V3{.009f,.072f,.016f},
                    p+V3{.009f,.072f,-.016f},p+V3{-.009f,.072f,-.016f},.143f,WOOD,.002f,0xc79563);
            }
            for(int q:{-1,1}) {
                float z=.315f*q;
                post(stand,{x-.067f,h-.156f,z},{x+.065f,h-.156f,z},.012f,.012f,DARK_WOOD,8,.001f);
                post(stand,{x-.067f,h+.088f,z},{x+.065f,h+.088f,z},.008f,.009f,WOOD,8,.001f);
                post(stand,{x*.93f,h-.179f,.208f*q},{x*.93f,h+.001f,.208f*q},
                     .009f,.011f,DARK_WOOD,9,.002f);
            }
        }
        for(int j=-2;j<=2;j++) beam(stand,{-.994f,h-.021f,.165f*j},{.994f,h-.021f,.165f*j},
                    .159f,.042f,WOOD,.004f,fade(WHITE,joiner.range(.61f,.96f)));
    }
    for(int side:{-1,1}) {
        float z=side<0?-.394f:-.471f;
        beam(stand,{side*1.045f,.124f,z},{-side*1.045f,1.86f,z},.065f,.079f,DARK_WOOD,.006f,WHITE,Z);
        for(int j:{0,1}) {
            V3 p{side*(1-2*j)*1.031f,.145f+1.697f*j,-.26f};
            if(side>0) block(stand,{p.x,p.y,-.391f},{.086f,.091f,.087f},WOOD,.004f);
            post(stand,p,{p.x,p.y,z-.073f},.011f,.016f,WOOD,10,.003f);
        }
    }
    post(stand,{0,.991f,-.336f},{0,.991f,-.531f},.012f,.017f,WOOD,10,.002f);
    // A flax cord keeps loose wool from walking forward in a gust.
    for(int q:{-1,1}) {
        V3 p{1.046f*q,1.273f,.315f};
        std::vector<Knot> turn;
        for(int i=0;i<=72;i++) {
            float a=i*TAU/24;
            float c=cosf(a),s=sinf(a),r=.050f/powf(c*c*c*c+s*s*s*s,.25f);
            turn.push_back({p+V3{r*s*q,.041f*i/72,r*c},.0072f});
        }
        tube(stand,turn,ROPE,8);
        tube(stand,{{p+V3{0,.041f,.05f},.006f},{p+V3{.04f*q,.02f,.043f},.006f},
                    {p+V3{.057f*q,-.04f,.057f},.006f},{p+V3{.057f*q,-.17f,.075f},.0045f}},
                    ROPE,7,0xb18568);
    }
    rope(stand,{-1.046f,1.283f,.365f},{1.046f,1.283f,.365f},.0072f,.056f,ROPE,28,8);
    MeshId support=s.addMesh(rack,std::move(stand));
    int order=0;
    for(auto site:marketBays) {
        float x=site.x,z=site.z;
        int idx=order++;
        // A high row ends beside a lower one, leaving an open panel
        // through which a carrier can approach the foot of the stand.
        if(site.stacked) {
            V3 p=at(x+.58f+.19f*cosf(2.6f*idx),z+.931f);
            put(support,rack,translate(p),fade(WHITE,g.range(.71f,.98f)));
            box(p+V3{-.475f,shelf[0],0},.04f,idx%3);
            box(p+V3{.385f,shelf[0],0},-.042f,(idx+2)%4);
            for(int j=-1;j<=1;j++) {
                if(idx%4==0&&j==1) basketAt(p+V3{.617f,shelf[1],.046f},.12f);
                else roll(p+V3{.653f*j,shelf[1],.112f},g.range(-.073f,.062f));
            }
            if(idx%3==0) {
                for(int j=-1;j<=1;j++) roll(p+V3{.65f*j,shelf[2],-.02f},g.range(-.069f,.066f));
            } else if(idx%3==1) {
                basketAt(p+V3{-.523f,shelf[2],0},-.43f);
                basketAt(p+V3{.158f,shelf[2],.017f},.212f);
            } else {
                box(p+V3{-.247f,shelf[2],.03f},-.053f,0);
                roll(p+V3{.518f,shelf[2],.049f},-.107f);
            }
        } else {
            box(at(x+.071f,z+.895f),g.range(-.18f,.18f));
            box(at(x+.96f,z+.875f),g.range(-.14f,.14f));
        }
        int n=site.stacked?2:3;
        for(int j=0;j<n;j++) for(int i=0;i<(idx%3==2?3:2);i++)
            jar(at(x-(site.stacked?1.85f:1.76f)+j*.502f,z+.71f+.507f*i),g.range(0,TAU));
        if(g.chance(.73f)) basketAt(at(x+.24f,z+1.917f),g.range(-.7f,.7f));
        if(g.chance(.75f)) roll(at(x+.97f,z+1.911f),g.range(-.16f,.16f));
        if(idx%3==0||site.stacked) box(at(x-.641f,z+2.044f),-.139f,idx%4);
    }
    for(float x:{-83.9f,-61.9f,-48.9f,-29.92f,-4.98f,18.41f,23.1f,43.85f,
                 49.2f,74.f,97.f,112.f,121.f,136.f}) {
        float z=g.range(145.3f,145.78f);
        int rows=1+g.index(3);
        for(int j=0;j<rows;j++) for(int i=0;i<3;i++)
            jar(at(x+.49f*i+.09f*j,z+.48f*j),g.range(0,TAU));
        if(x>10&&g.chance(.73f)) box(at(x+1.84f,z+.11f),g.range(-.25f,.17f));
    }
}

void Port::access() {
    w.occupy(-150,136,150,150);
    w.occupy(-145,99,-84,136);
    w.occupy(112,164,141,170);
    w.occupy(-150,150,-140,241); w.occupy(140,150,150,226);
    for(int sign:{-1,1}) {
        float a=sign<0?-145:145,b=sign<0?-38:43;
        float z=sign<0?240:226, end=sign<0?267:250;
        for(int i=0;i<12;i++) {
            float p=mix(a,b,i/12.f),q=mix(a,b,(i+1)/12.f);
            w.occupy(std::min(p,q)-3,mix(z,end,i/12.f)-5,std::max(p,q)+3,mix(z,end,(i+1)/12.f)+5);
        }
    }
    w.paths.push_back({"quay",{at(-85,142.30f),at(-10,142.30f),at(52,142.30f),at(145,142.30f)},2.6f});
    w.paths.push_back({"quay",{at(-10,136),at(-10,147)},5.8f});
    w.paths.push_back({"quay",{at(114.6f,167.4f),at(126.2f,167.4f)},1.24f});
    w.paths.push_back({"quay",{at(145,142.3f),at(145,150)},2.6f});
    w.paths.push_back({"quay",{at(-145,140.3f),at(-145,150)},2.6f});
    for(float x:{-58,-24,0,32,35,58,91,127}) w.anchors.push_back({"lamp",at(x,149),0});
    w.anchors.push_back({"lamp",at(114.8f,169),0});
    for(V3 p:{at(124,167.45f),at(120.7f,166.8f),at(116,168.9f)})
        w.anchors.push_back({"porter",p,p.x==124?PI:p.x<120?-.84f:1.71f});
    for(float x:{-74,-50,-23,10,24,38,56,81,105,119,132})
        w.anchors.push_back({"porter",at(x,143.02f),x>0?-PI*.5f:PI*.5f});
    for(float x:{-82,-57,-30,-15,2,21,37,55,67,81,101,116,130})
        w.anchors.push_back({"person",at(x,148.27f),x<40?-.61f:.57f});
    // Seaward clearance strip. The terrain interface is independent of
    // the order of scene selection, including a port-only inspection.
    for(float x=110;x<=130;x+=.5f) for(float z=173;z<=179;z+=.5f)
        if(ground(x,z)>-2.79f) throw std::logic_error("harbour: main berth changed");
}

void Port::inspection() {
    auto view=[&](std::string tag,V3 eye,V3 aim,float f) {
        w.view("harbour-"+tag,eye,aim,f);
    };
    view("quay-face",{-9,12,202},{-11,2,144},31);
    view("quay-oblique",{7,7,154},{-16,1,145},36);
    view("quay-join",{-13.45f,2.75f,143},{-11,1.5f,136},36);
    view("quay-detail",{2.84f,2.14f,152.59f},{1.33f,.91f,150.12f},39);
    view("quay-head",{.48f,2.76f,148.74f},{1.29f,1.53f,149.72f},40);
    view("quay-coping",{4.2f,2.47f,151.9f},{-.5f,1.213f,149.8f},32);
    view("quay-edge",{-6.93f,2.96f,151.83f},{1.35f,1.20f,149.78f},19);
    view("quay-lading",{-76.14f,6.25f,163},{-86.5f,2.41f,142.04f},29);
    view("racks-face",{32.76f,2.91f,147.71f},{32.24f,2.55f,145.19f},51);
    view("racks-oblique",{30.04f,3.64f,147.16f},{32.29f,2.47f,145.14f},45);
    view("racks-join",{33.98f,2.89f,145.27f},{33.21f,2.45f,145.14f},42);
    view("racks-detail",{32.97f,1.75f,144.01f},{33.35f,1.71f,144.86f},34);
    view("racks-second",{-27.19f,3.3f,147.7f},{-25.43f,2.56f,145.12f},41);
    view("racks-work",{-56.55f,3.37f,147.62f},{-55.41f,2.62f,145.04f},46);
    view("awning-high",{31.16f,4.02f,155.18f},{33.38f,3.29f,145.53f},34);
    view("awning-high-angle",{-.4f,7.21f,153.19f},{-3.57f,3.46f,144.91f},39);
    w.view("harbour-evening",{22.51f,3.87f,164.5f},{32.56f,2.92f,146.11f},24,8);
    w.view("harbour-evening-gate",{-8.13f,3.84f,163.69f},{-.21f,3.09f,146.04f},26,8);
    w.view("harbour-evening-west",{-44.36f,4.48f,172.22f},{-66.34f,3.34f,145.54f},27,8);
    w.view("harbour-evening-bank",{-5.52f,6.01f,182.34f},{-18.64f,3.45f,144.87f},19,8);
    view("steps-face",{-10,3.4f,162},{-10,.91f,152},26);
    view("steps-oblique",{66.2f,2.62f,154.74f},{62,.8f,151.74f},35);
    view("steps-join",{-12,4,148},{-10.19f,.74f,151.06f},42);
    view("steps-detail",{-10.95f,1.38f,153.41f},{-10.29f,.76f,151.81f},25);
    view("steps-wear",{-10.63f,1.88f,152.32f},{-10.06f,1.07f,151.18f},29);
    view("steps-nose",{-7.35f,1.56f,154.44f},{-8.31f,.82f,152.49f},41);
    view("steps-seat",{-7.78f,.83f,156.99f},{-10,-.52f,153.42f},38);
    view("steps-shore",{64.65f,.94f,155.53f},{62,.24f,152.44f},31);
    view("moles-face",{2,119,357},{0,0,213},45);
    view("moles-oblique",{-161,15,255},{-69,0,258},23);
    view("moles-join",{127,12,217},{145,1,226},34);
    view("moles-detail",{-25.7f,6.61f,261.5f},{-38,3.48f,267},34);
    view("moles-stair",{-117.2f,4.8f,233.74f},{-123.21f,.97f,239.36f},34);
    view("moles-arm",{-147,5.62f,273},{-116,1.88f,253},24);
    view("moles-band",{-31.6f,4.17f,268.79f},{-37.42f,2.52f,263.66f},27);
    view("moles-counter",{141.52f,6.28f,225.51f},{147.93f,4.38f,228.02f},38);
    view("moles-cap",{143.11f,8.26f,229.14f},{148.05f,5.18f,228.81f},33);
    view("moles-turn",{-109.4f,3.81f,267.85f},{-75,2.16f,262.28f},19);
    view("moles-traffic",{-94,11.8f,248},{-33,1.5f,276},29);
    view("moles-entry",{-7,24,357},{-1,3.21f,250},34);
    view("moles-exit",{1,19,187},{-4,2.9f,253},43);
    view("armour-face",{-74,4.84f,285},{-75,1.38f,262},26);
    view("armour-oblique",{77.7f,5.3f,254.84f},{52,1.35f,253.07f},23);
    view("armour-join",{-70,5.34f,270},{-66,2.08f,264.73f},34);
    view("armour-detail",{56,3.48f,260.32f},{56,1.20f,254.71f},33);
    view("armour-foot",{54.4f,1.24f,260.46f},{55.7f,.47f,256.14f},35);
    view("armour-seat",{52.23f,2.24f,269.7f},{49.81f,-1.81f,256.14f},42);
    view("armour-wash",{-76.25f,1.48f,272.91f},{-84,.61f,263.47f},28);
    view("armour-packed",{-78.1f,2.31f,271.89f},{-76.41f,1.08f,265.72f},35);
    auto local=[&](std::string tag,V3 a,V3 b,float f) {
        view(tag,point(bank,a),point(bank,b),f);
    };
    local("shed-face",{18,7,43},{18,4,-7},33);
    local("shed-oblique",{-16,18,20},{15,4,-19},41);
    local("shed-join",{14,4.6f,4},{12.4f,4,-1},46);
    local("shed-detail",{14.52f,6.23f,1.29f},{12.49f,5.73f,-.11f},38);
    local("roof-face",{21,11,16},{18,6,-2},36);
    local("roof-oblique",{41,22,9},{22,7,-15},39);
    local("roof-join",{31.8f,2.82f,.48f},{34.1f,6.78f,-3.5f},42);
    local("roof-detail",{9.87f,6.99f,2.73f},{9.27f,6.53f,-.12f},32);
    local("slip-face",{9.3f,3.03f,17},{9.3f,1.03f,-6},24);
    local("slip-oblique",{17.1f,4.03f,5.72f},{11.71f,.64f,-4},37);
    local("slip-join",{34.1f,4.75f,-35.1f},{34.1f,3.55f,-40.7f},32);
    local("slip-detail",{10.9f,1.45f,.76f},{9.38f,.07f,-.19f},35);
    local("slip-grease",{9.73f,.67f,-.24f},{9.24f,.12f,-.99f},31);
    local("slip-loaded",{8.21f,2.82f,8.6f},{3.1f,1.58f,-6.71f},35);
    local("slip-angle",{42.5f,3.46f,36},{18.55f,2.03f,-3.2f},31);
    local("slip-enter",{12,1.58f,5},{17.1f,1.75f,-8},33);
    local("slip-dry",{18.6f,2.15f,27},{18.6f,-.34f,4},31);
    local("slip-sleeper",{10,1.24f,12.49f},{9.26f,-.49f,8.52f},34);
    view("piles-dry",{114.7f,-1.48f,172.3f},{116,-.94f,169.3f},48);
    view("berth-bottom",{125.06f,-1.23f,178.46f},{116.4f,-.11f,169.88f},41);
    view("berth-face",{124,9.49f,193},{125,2,166},37);
    view("berth-oblique",{107,5,175.17f},{120,1.34f,166.52f},37);
    view("berth-join",{144,5.04f,170.8f},{140.3f,1.39f,168.77f},39);
    view("berth-detail",{122.89f,1.15f,171.35f},{123.64f,1.39f,169.82f},33);
    view("berth-peg",{113.77f,1.91f,170.74f},{114.63f,1.29f,169.82f},34);
    view("berth-flags",{132.37f,2.19f,170.98f},{130.65f,1.54f,169.36f},26);
    view("berth-pass",{127.86f,2.67f,169.29f},{122.54f,2.11f,167.32f},31);
    view("use-hawser",{134.39f,2.59f,169.16f},{132.90f,1.9f,169.77f},36);
    view("use-landing",{126.58f,2.49f,167.53f},{124.11f,1.51f,169.72f},33);
    view("use-pair",{52.8f,4.91f,248.69f},{48.58f,1.71f,243.37f},43);
    view("use-channel",{137.03f,4.17f,177.15f},{114.32f,.62f,170.64f},24);
    view("piles-face",{121,1.05f,177.92f},{121,.64f,169.8f},23);
    view("piles-oblique",{110.49f,.66f,171.59f},{115,.56f,169.1f},31);
    view("piles-join",{120.1f,.45f,168},{120.66f,.86f,169.57f},37);
    view("piles-detail",{121.08f,.37f,170.36f},{120.78f,.28f,169.62f},40);
    view("piles-brace",{115.942f,-.82f,170.77f},{115.219f,-1.103f,169.74f},32);
    view("bollard-face",{135.92f,2.42f,172.6f},{133.04f,1.82f,169.59f},22);
    view("bollard-oblique",{131.48f,2.44f,170.2f},{133.06f,1.87f,169.55f},36);
    view("bollard-join",{134.01f,1.81f,170.55f},{133.02f,1.72f,169.62f},28);
    view("bollard-detail",{133.7f,2.29f,169.65f},{133.03f,1.99f,169.61f},35);
    view("bollard-wedge",{132.485f,2.12f,169.863f},{132.805f,2.034f,169.6f},31);
    view("bollard-head",{133.259f,2.58f,169.22f},{133.04f,2.113f,169.6f},36);
    view("coil-face",{133.51f,2.91f,170.53f},{133.77f,1.58f,169.21f},32);
    view("coil-oblique",{135.45f,2.19f,169.86f},{133.71f,1.57f,169.13f},28);
    view("coil-join",{133.34f,2.48f,170.03f},{133.45f,1.63f,169.43f},30);
    view("coil-detail",{134.44f,1.96f,169.23f},{134.09f,1.55f,169.03f},31);
    view("coil-end",{134.812f,1.728f,169.62f},{134.437f,1.527f,169.321f},26);
    view("coil-underside",{134.31f,1.559f,169.88f},{133.91f,1.56f,169.16f},23);
    view("coil-lead",{133.643f,1.801f,169.25f},{133.21f,1.619f,169.525f},34);
    view("coil-safe",{81.74f,3.31f,151.49f},{83.12f,1.62f,149.14f},43);
    view("coil-work",{83.91f,3.67f,151.11f},{83.97f,1.51f,148.99f},38);
    view("awning-face",{116.28f,3.4f,172.77f},{116.33f,2.98f,165.16f},36);
    view("awning-oblique",{132.06f,5.66f,169.26f},{129.05f,3.36f,165.4f},41);
    view("awning-join",{128.54f,3.84f,168.32f},{126.97f,3.94f,166.98f},33);
    view("awning-detail",{118.48f,4.18f,166.77f},{118.99f,4.12f,165.88f},31);
    view("awning-move",{132.54f,4.94f,167.76f},{129.68f,3.91f,165.83f},26);
    view("awning-side",{127.92f,3.31f,167.73f},{129.18f,3.881f,166.46f},31);
    view("net-face",{135.71f,2.82f,170.56f},{133.75f,1.66f,168.34f},25);
    view("net-oblique",{132.76f,2.06f,169.04f},{133.89f,1.69f,168.19f},32);
    view("net-join",{133.73f,1.81f,169.19f},{133.81f,1.59f,168.58f},35);
    view("net-detail",{134.31f,2.02f,168.17f},{134.03f,1.54f,167.84f},30);
    view("mending-face",{85.15f,2.65f,151.39f},{85.16f,2.61f,146.3f},34);
    view("mending-oblique",{-33.11f,3.41f,148.1f},{-36.64f,2.56f,145.64f},39);
    view("mending-join",{84.5f,3.91f,147.44f},{83.26f,3.49f,146.4f},28);
    view("mending-detail",{89.73f,3.11f,147.14f},{89.68f,3.19f,146.48f},29);
    view("freight-face",{134.95f,2.6f,169.19f},{132.06f,1.91f,168.17f},27);
    view("freight-oblique",{131.1f,2.66f,170.75f},{132.08f,1.84f,168.2f},32);
    view("freight-join",{133.07f,1.81f,168.85f},{132.48f,1.68f,168.4f},33);
    view("freight-detail",{133.32f,2.52f,168.62f},{132.5f,2.18f,168.42f},26);
    view("freight-cut",{136.8064f,2.53157f,169.65f},{132.33f,1.91f,168.37f},16);
    view("freight-sole",{133.69f,1.639f,168.78f},{132.45f,1.631f,168.35f},18);
    view("freight-low",{132.96f,1.854f,169.235f},{132.27f,1.73f,168.44f},34);
    view("crates-face",{130.36f,3.57f,170.95f},{129.43f,1.67f,168.54f},36);
    view("crates-oblique",{127.67f,2.94f,169.8f},{129.52f,1.76f,168.26f},35);
    view("crates-join",{130.76f,1.783f,168.95f},{130.17f,1.657f,168.20f},34);
    view("crates-detail",{130.78f,2.423f,168.66f},{130.19f,1.982f,168.11f},31);
    view("crates-wool",{129.08f,2.657f,169.289f},{129.44f,1.86f,168.68f},39);
    view("crates-jugs",{128.4f,2.786f,167.31f},{128.96f,1.854f,167.83f},39);
    view("crates-runner",{130.179f,1.597f,169.231f},{129.552f,1.571f,168.848f},24);
    view("crates-lid",{130.593f,2.219f,167.45f},{130.13f,1.997f,167.927f},25);
    view("crates-bolt",{129.74f,1.848f,170.0f},{129.43f,1.58f,169.42f},28);
    view("bales-face",{131.14f,2.75f,167.3f},{131.06f,1.69f,165.12f},33);
    view("bales-oblique",{129.61f,2.4f,166.6f},{131.06f,1.72f,165.06f},31);
    view("bales-join",{131.85f,1.72f,166.3f},{131.37f,1.63f,165.36f},32);
    view("bales-detail",{131.49f,2.075f,165.77f},{131.42f,1.82f,165.34f},41);
    view("bales-binding",{131.02f,2.093f,165.48f},{130.718f,1.77f,165.336f},28);
    view("bales-exposed",{117.81f,2.13f,166.948f},{116.28f,1.735f,165.56f},24);
    view("baskets-face",{127.26f,2.63f,169.94f},{128.31f,1.67f,168.28f},27);
    view("baskets-oblique",{128.23f,2.2f,169.43f},{128.22f,1.65f,168.33f},33);
    view("baskets-join",{127.79f,1.62f,169.06f},{128.29f,1.55f,168.52f},28);
    view("baskets-detail",{128.77f,1.96f,168.92f},{128.39f,1.75f,168.59f},27);
    for(int f:{0,215,216,287,300,340,360,431,1296,1583,1584,1655,1656,1764})
        s.addCamera("harbour-frame-"+std::to_string(f),sampleFilm(f));
}
void makePort(World& w) {
    Port p(w);
    p.apron(); p.moles(-1); p.moles(1); p.slips(); p.pier(); p.posts();
    p.awnings(); p.nets(); p.cargo(); p.access(); p.inspection();
}
const WorldModule module{"harbour",60,makePort};
} // namespace
} // namespace polis
