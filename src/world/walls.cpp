#include "world.hpp"
#include "geom.hpp"
#include "architecture.hpp"
#include "cameras.hpp"
#include "terrain.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace polis {
namespace {

using geo::Rng;
using Tag=std::string_view;
constexpr uint64_t seed=0x2106fea9;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr float half=1.65f,rise=.169f;
constexpr Tag curtain="walls.curtain", walk="walls.walk", crest="walls.parapet",
              stairs="walls.stair", tower="walls.tower", room="walls.gallery",
              shelter="walls.deck", stairwell="walls.hatch",
              gates="walls.land", market="walls.quay", doors="walls.leaves";
enum Cut { Hewn, Split, Quoin, Worn, Tread, Cuts };
float bed(V3 p){return ground(p.x,p.z);}
V3 site(float x,float z){return {x,ground(x,z),z};}

// Keep the bedding planes as reference faces. Cut corners at different
// angles and leave the rough packing blocks slightly bellied in front.
// Each lattice vertex is shared across the bevel and both adjacent faces.
template<int N=8>
Mesh stone(Cut kind,uint64_t key,V3 sw={},V3 se=X,V3 nw=Y,V3 ne=X+Y) {
    Rng g(key);
    Mesh m;
    constexpr bool exposed=N>8;
    constexpr int K=N+1;
    constexpr int stride[]={1,K,K*K};
    constexpr float stops[]={0,.029f,.092f,.293f,.504f,.701f,.908f,.971f,1};
    struct Vertex {V3 p,n;};
    Vertex lattice[K*K*K];
    struct CutPlane {V3 n;float d;};
    CutPlane plane[8];
    float loss=kind==Split?.054f:kind==Hewn?.033f:kind==Worn?.042f:kind==Quoin?.016f:.022f;
    float relief=kind==Split?.071f:kind==Hewn?.027f:kind==Worn?.019f:.009f;
    if(exposed){
        loss=g.range(.043f,.078f);
        relief=kind==Worn?.049f:g.range(.059f,.124f);
    }
    V3 metric={1,kind==Tread?.33f:.474f,.731f},box=metric*.5f;
    int broken=int(g.index(8));
    for(int i=0;i<8;++i){
        V3 n=normalize(V3{g.range(.45f,1),g.range(.54f,1),g.range(.38f,1)});
        n*=V3{i&1?1.f:-1.f,i&2?1.f:-1.f,i&4?1.f:-1.f};
        plane[i]={n,dot(absv(n),box)-loss*(broken==i?g.range(1.68f,2.72f):g.range(.69f,1.52f))};
    }
    float freqX=g.range(8,13),freqY=g.range(6,12),ph=g.range(0,TAU);
    float squash=g.range(.66f,1.05f);
    // On the exposed ridge, the outer face breaks back along bedding
    // planes. A tongue survives on one shoulder, with the opposite edge
    // scalloped by water. Leave the centre of each bed intact.
    float skew=.11f*sinf(ph),offset=.29f*cosf(ph);
    float edge=.11f+.056f*cosf(2*ph);
    auto ordinate=[&](int i){
        if constexpr(exposed){
            constexpr float bank[]={0,.023f,.065f,.132f,.233f,.376f,.501f,.612f,.771f,.857f,.927f,.969f,1};
            float shift=i==0 || i==N?0:i<=2 || i>=N-2?.003f:.022f;
            return bank[i]-.5f+shift*g.range(-1.f,1.f);
        }
        float shift=i==0 || i==N?0:i<=2 || i>=N-2?.004f:.058f;
        return stops[i]-.5f+shift*g.range(-1.f,1.f);
    };
    for(int z=0;z<K;++z)for(int y=0;y<K;++y)for(int x=0;x<K;++x){
        if(x && y && z && x!=N && y!=N && z!=N)continue;
        V3 p{ordinate(x),ordinate(y),ordinate(z)};
        float strata=sinf(ph+freqX*p.x+7*p.z)*sinf(.63f*ph+freqY*p.y);
        float bevel=loss*clamp(.68f+.34f*strata+g.range(-.33f,.39f),.39f,1.39f);
        V3 a=p*metric;
        V3 b=box-V3(bevel),base=minv(maxv(a,-b),b);
        a=base+normalize(a-base)*bevel;
        for(auto cut:plane) {
            float depth=dot(cut.n,a)-cut.d;
            if(depth>0)a-=cut.n*(depth*g.range(.78f,.933f));
        }
        // Freshly tooled margin around the boss. The top wears broad
        // and nearly level. Hairline bedding cracks stay off the tread.
        float boss=saturate((.5f-fabsf(p.x))*9)*saturate((.5f-fabsf(p.y))*9);
        float grain=relief*squash*(.59f+.28f*strata+g.range(-.24f,.24f)*(exposed?.26f:1.f));
        a.z+=p.z*2*boss*grain;
        a.x+=p.x*loss*(.39f*strata+g.range(-.29f,.29f));
        float dip=kind==Tread?.006f:g.range(.001f,.007f);
        a.y-=saturate(2*p.y)*dip*saturate((.5f-fabsf(p.z))*5)*saturate((.5f-fabsf(p.x))*5);
        V3 q=a/metric;
        if(exposed) {
            float margin=saturate((fabsf(p.z)-.22f)*5);
            float r=p.x+skew*p.y;
            float bite=saturate(1-5.42f*fabsf(r-offset));
            float back=saturate(1-6.19f*fabsf(r+offset));
            float wear=saturate((p.y-.12f)*3.66f);
            float low=saturate((-p.y-.16f)*3.41f);
            q.x+=margin*(skew*.37f*strata+.027f*p.y);
            q.y+=margin*(.027f*strata-edge*(wear*bite-low*.77f*back));
            q.z+=margin*signNZ(p.z)*(.039f*strata-.12f*bite*wear-.077f*back*low
                  -saturate((fabsf(p.x)-.203f)*3)*(.113f+.075f*strata));
        }
        lattice[x+K*y+K*K*z].p=mix(mix(sw,se,q.x+.5f),mix(nw,ne,q.x+.5f),q.y+.5f)
                                 -(X+Y)*.5f+Z*q.z;
    }
    if constexpr(exposed){
        // Weather back the ridges into connected beds. The undercut stays
        // sharp where a fresh break meets the worn surface.
        V3 rest[K*K*K];
        for(int z=0;z<K;++z)for(int y=0;y<K;++y)for(int x=0;x<K;++x){
            int index=x+y*K+z*K*K;
            V3 sum{};
            int count=0;
            for(int axis=0;axis<3;++axis)for(int side:{-1,1}){
                int i=x+(axis==0?side:0),j=y+(axis==1?side:0),k=z+(axis==2?side:0);
                if(i<0||i>N||j<0||j>N||k<0||k>N)continue;
                if(i && j && k && i!=N && j!=N && k!=N)continue;
                sum+=lattice[index+stride[axis]*side].p;
                ++count;
            }
            if(count)rest[index]=mix(lattice[index].p,sum/float(count),.536f);
        }
        for(int i=0;i<K*K*K;++i)lattice[i].p=rest[i];
    }
    struct Triangle {int a,b,c;V3 n;};
    std::vector<Triangle> parts;
    parts.reserve(12*N*N);
    auto add=[&](int a,int b,int c) {
        V3 n=normalize(cross(lattice[b].p-lattice[a].p,lattice[c].p-lattice[a].p));
        parts.push_back({a,b,c,n});
        for(int k:{a,b,c})lattice[k].n+=n;
    };
    for(int k=0;k<3;k++)for(int side:{0,1}){
        int di=stride[(k+1)%3],dj=stride[(k+2)%3];
        if(!side)std::swap(di,dj);
        for(int i=0;i<N;i++)for(int j=0;j<N;j++){
            int a=side*N*stride[k]+i*di+j*dj,b=a+di,c=b+dj,d=a+dj;
            if(length2(lattice[c].p-lattice[a].p)<length2(lattice[d].p-lattice[b].p)) {
                add(a,b,c);add(c,d,a);
            } else {add(a,b,d);add(b,c,d);}
        }
    }
    for(auto [a,b,c,n]:parts) {
        auto smooth=[&](int i) {
            V3 q=normalize(lattice[i].n);
            float join=dot(q,n);
            if(exposed)return join<.39f?n:normalize(q+n*.145f);
            return join<(kind==Split?.63f:.84f)?n:normalize(q+n*(kind==Split?.38f:.35f));
        };
        float y=(lattice[a].p.y+lattice[b].p.y+lattice[c].p.y)/3;
        float stain=std::max(0.f,-y-.19f);
        V3 tint0=V3(1)-V3{.134f,.188f,.243f}*stain;
        if(exposed){
            V3 p=(lattice[a].p+lattice[b].p+lattice[c].p)/3;
            float moisture=saturate((.07f-p.y)*2.7f);
            float shade=sinf(p.x*16+ph+6*p.z)*sinf(p.y*13+10*p.x);
            tint0*=V3(1)-V3{.446f,.381f,.49f}*(saturate(1.3f*shade+.49f*moisture-.55f)*moisture);
        }
        m.smooth(lattice[a].p,lattice[b].p,lattice[c].p,
                 smooth(a),smooth(b),smooth(c),LIMESTONE,tint(tint0));
    }
    return m;
}

// Thinner strata break across the course. Pack the missing edge with
// stones fitted to both slopes of the break. Vary which course contains
// the short pieces, and the depth of the recessed joint.
Mesh pinning(uint64_t key,bool exposed=false) {
    Rng g(key);
    V3 a=Y*g.range(.16f,.73f),b=X+Y*g.range(.32f,.84f);
    if(g.chance(.5f)) std::swap(a.y,b.y);
    V3 c=mix(a,b,g.range(.28f,.68f));
    Mesh group;
    auto part=[&](V3 sw,V3 se,V3 nw,V3 ne) {
        auto block=exposed?stone<12>(Split,g.next(),sw,se,nw,ne):stone(Split,g.next(),sw,se,nw,ne);
        float shift=g.range(-.032f,.032f);
        geo::append(group,block,translate(Z*shift),LIMESTONE,tint(V3(g.range(.69f,1.f))));
    };
    if(g.chance(.39f)){
        V3 d=X*g.range(.23f,.75f);
        part({},d,a,c);part(d,X,c,b);
        part(a,b,Y,X+Y);
    } else if(g.chance(.59f)) {
        V3 d=Y+X*g.range(.28f,.75f);
        part({},X,a,b);
        part(a,c,Y,d);part(c,b,d,X+Y);
    } else {
        part({},X,a,b);part(a,b,Y,X+Y);
    }
    return group;
}

// Flakes cleaved along the same bedding planes as the coarse facing.
// The blunt end remains buried. A nick in the low corner exposes a
// thinner lamination, which can fit under the next course.
Mesh chip(uint32_t key) {
    Rng g(key);
    Mesh m;
    constexpr int N=13;
    V3 last[N]{},ring[N],edge[N];
    float skew=g.range(-.179f,.21f);
    float split=g.range(-.16f,.29f);
    for(int i=0;i<N;++i){
        float a=(i+g.range(-.201f,.201f))*TAU/N;
        float r=g.range(.421f,.562f);
        float x=r*cosf(a),z=-r*sinf(a);
        edge[i]={x+z*skew,g.range(-.062f,.037f),z};
    }
    for(int j=0;j<=5;++j) {
        const float width[]={.6f,.965f,1,.973f,.821f,.447f};
        const float high[]={-.483f,-.336f,.118f,.269f,.413f,.449f};
        for(int i=0;i<N;++i) {
            V3 p=edge[i];
            float d=width[j]*g.range(.966f,1.032f);
            float h=high[j]+p.y+split*p.z;
            float cut=saturate((p.x-.02f)*4.f)*saturate((p.z+.183f)*3);
            if(j>=2){
                h-=cut*.197f;
                d*=1-cut*.27f;
                h-=p.x*(.29f+skew);
            }
            ring[i]={p.x*d-h*.051f,h,p.z*d};
        }
        for(int i=0;i<N;++i){
            int k=(i+1)%N;
            if(j)m.quad(last[i],last[k],ring[k],ring[i],CRAG,
                         j==1?0xb8ab9b:j==3?0xece4c5:0xf7ead2);
            if(!j)m.tri(-Y*.49f,ring[k],ring[i],CRAG,0x998372);
            if(j==5)m.tri(Y*.482f,ring[i],ring[k],CRAG,0xfffbf0);
        }
        std::copy(ring,ring+N,last);
    }
    return m;
}

// +X follows the circuit from the west cape round to the east. +Z points
// into town. Skews trim the work to both cheeks of a tower at a bend.
struct Span {
    Affine f;
    float extent=1,skew0=0,skew1=0;
    Affine at(V3 p) const {
        float k=mix(skew0,skew1,p.x/extent);
        return f*Affine{{1+p.z*(skew1-skew0)/extent,0,0},Y,{k,0,1},p+X*(k*p.z)};
    }
    V3 world(float x,float y,float z)const {return at({x,y,z}).p;}
};

struct Bastion {
    Affine frame;
    float across,deep,offset,exit,deck;
};

// Riven planks, braces and sliding bars. Plane across the rough arrises,
// following the wane of each piece. Open one or two drying checks in the
// broad face from one end. End grain and the lip of a check have different
// exposure. The timber shader recovers the long grain along local Y.
Mesh dress(uint64_t key,float width,float length,float depth,Mat mat,
           bool rub=false,float rake=0) {
    Rng g(key);
    Mesh m;
    float w=width*.5f,d=depth*.5f,L=length*.5f;
    float age=g.range(.68f,1.f),cut=std::min(w,d)*g.range(.141f,.23f);
    float missing=g.range(.08f,.79f),extent=g.range(.046f,.12f);
    float start=g.range(-.43f,.51f);
    bool top=g.chance(.5f);
    int corner=g.index(4);
    constexpr int n=16;
    const float t[]={0,.005f,.018f,.053f,.093f,.176f,.25f,.364f,
                     .474f,.57f,.694f,.8f,.893f,.941f,.978f,.995f,1};
    V3 last[20];
    for(int i=0;i<=n;++i) {
        float u=t[i],edge=i==0 || i==n;
        float x=w-cut*.65f*edge,z=d-cut*.65f*edge;
        float s=top?1-u:u;
        float split=saturate(1-s*L*7);
        float scar=saturate(1-fabsf(u-missing)/extent);
        float k[4];
        for(int j=0;j<4;++j){
            float nick=(corner==j?scar*1.56f:0);
            k[j]=std::min(.52f*std::min(x,z),cut*(g.range(.53f,1.13f)+nick+.4f*edge));
        }
        float drift=.023f*sinf(41*u)+g.range(-.017f,.017f);
        if(d>w)drift*=.52f;
        float offset=clamp(start+drift,-.31f,.31f);
        bool deck=width>.168f && depth<.09f;
        float fibre=deck?.5f+.5f*sinf(17*u+9*start):0;
        float open=.010f+split*.093f+fibre*.031f;
        float loss=cut*(.06f+split*1.42f+fibre*.38f);
        float lip=std::min(.38f*std::min(x,z),loss);
        float a=x*(offset-open),b=x*offset,c=x*(offset+open);
        float l=z*(offset-open),p=z*offset,q=z*(offset+open);
        // From the bottom edge of the cross section, counterclockwise.
        V3 profile[]={
            {-x+k[0],0,-z},{a,0,-z},{b,0,-z+(d<=w?lip:0)},{c,0,-z},{x-k[1],0,-z},
            {x,0,-z+k[1]},{x,0,l},{x-(d>w?lip:0),0,p},{x,0,q},{x,0,z-k[2]},
            {x-k[2],0,z},{c,0,z},{b,0,z-(d<=w?lip*.78f:0)},{a,0,z},{-x+k[3],0,z},
            {-x,0,z-k[3]},{-x,0,q},{-x+(d>w?lip*.66f:0),0,p},{-x,0,l},{-x,0,-z+k[0]}
        };
        for(auto& v:profile) {
            v.y=mix(-L,L,u)-rake*v.z+edge*g.range(-.0017f,.0017f);
            v.x+=g.range(-.00043f,.00043f);
            v.z+=g.range(-.00054f,.00054f);
        }
        for(int j=0;j<20;++j){
            int h=(j+1)%20;
            if(i) {
                bool bevel=j%5==4;
                bool check=(j%5==1 || j%5==2) && ((j/5)%2==(d>w));
                float shade=bevel?1:age;
                if(check)shade*=1-.72f*split-.37f*fibre*(1-split);
                if(edge || i==1)shade*=.74f;
                if(rub && (j/5==1 || j/5==3 || j/5==0))
                    shade=mix(shade,1.f,.66f);
                V3 tone=rub?V3{1,.985f,.922f}:V3{1,.958f,.906f};
                m.quad(last[j],profile[j],profile[h],last[h],mat,tint(tone*shade));
            }
            if(edge)m.tri(Y*(i?L:-L),profile[i?h:j],profile[i?j:h],mat,0xaa997a);
        }
        std::copy(profile,profile+20,last);
    }
    return m;
}

struct Yard {
    World& w;
    arch::Kit kit;
    std::array<std::array<MeshId,224>,Cuts> stones{};
    std::array<MeshId,76> pins{};
    std::array<MeshId,112> rag{};
    std::array<MeshId,36> ragKeys{};
    std::array<MeshId,73> chips{};
    std::array<MeshId,14> beams{};
    std::array<MeshId,46> planks{};
    std::array<MeshId,24> trenails{};
    MeshId heart,eyelet=NONE;
    bool survey=std::getenv("POLIS_WALL_BED");
    bool closed=std::getenv("POLIS_WALL_SHUT");
    bool halfway=std::getenv("POLIS_WALL_HALF");
    Yard(World& world):w(world),kit(w.s) {
        for(int k=0;k<Cuts;k++)for(int j=0;j<224;j++)
            stones[k][j]=w.s.addMesh("walls.stone",stone(Cut(k),seed+1000*k+j));
        for(size_t j=0;j<pins.size();j++)
            pins[j]=w.s.addMesh("walls.wedges",pinning(seed+37624+j));
        for(size_t j=0;j<rag.size();j++)
            rag[j]=w.s.addMesh("walls.stone",stone<12>(j<82?Split:Worn,seed+51241+j));
        for(size_t j=0;j<ragKeys.size();j++)
            ragKeys[j]=w.s.addMesh("walls.wedges",pinning(seed+48671+j,true));
        for(size_t j=0;j<chips.size();j++)
            chips[j]=w.s.addMesh("walls.spall",chip(seed+165709+j));
        Mesh m;
        geo::block(m,{},{1,1,1},CRAG,0,0x998174);
        heart=w.s.addMesh("walls.fill",std::move(m));
        for(int j=0;j<14;++j){
            Mesh beam;
            geo::ashlar(beam,{},{1,1,1},WOOD,seed+47631+j,.021f);
            beams[j]=w.s.addMesh("walls.beam",std::move(beam));
        }
        for(size_t j=0;j<planks.size();++j)
            planks[j]=w.s.addMesh("walls.plank",dress(seed+88371+j,.234f,3.5f,.082f,WOOD));
        Rng peg(seed+25348);
        for(auto& id:trenails){
            Mesh nail;
            float r=peg.range(.012f,.0195f),h=peg.range(.0026f,.0083f);
            int n=peg.index(5)+7;
            // Dark crush mark around the hole, tapering oak pin and
            // the cut-off end of a dry wedge across its grain.
            geo::post(nail,-Y*.007f,Y*.001f,r*1.58f,r*1.24f,DARK_WOOD,n,.0007f,0x795840);
            geo::post(nail,-Y*.204f,Y*h,r*.808f,r,WOOD,n,.0022f,0xb89869);
            if(peg.chance(.83f)) {
                geo::beam(nail,{-r*.81f,h-.002f,0},{r*.73f,h-.001f,0},
                          .004f,.0044f,DARK_WOOD,.0006f);
            }
            id=w.s.addMesh("walls.peg",std::move(nail));
        }
    }
    void place(Tag label,MeshId id,Affine pose,Tint col=WHITE,Mat mat=INHERIT){
        w.s.place(id,pose,mat,col,{},label);
    }
    void staticPart(Tag label,Mesh m,Affine f){
        w.s.place(w.s.addMesh(label,std::move(m)),f);
    }
    void view(Tag label,const Affine& f,V3 eye,V3 aim,float field,int light=1){
        w.view("walls-"+std::string(label),point(f,eye),point(f,aim),field,light);
    }
    void footprint(Affine f,V3 a,V3 b) {
        V3 lo(1e10f),hi(-1e10f);
        for(float x:{a.x,b.x})for(float z:{a.z,b.z}) {
            V3 p=point(f,{x,0,z});
            lo=minv(lo,p);hi=maxv(hi,p);
        }
        w.occupy(lo.x,lo.z,hi.x,hi.z);
    }
    void timber(Rng& g,Tag label,Affine f,V3 a,V3 b,float width,float height,Mat mat=WOOD){
        V3 y=normalize(b-a),x=normalize(cross(y,fabsf(y.y)>.99f?Z:Y));
        float l=length(a-b);
        place(label,beams[g.index(beams.size())],f*Affine{x*width,y*l,cross(x,y)*height,(a+b)*.5f},
              tint(V3{1,.96f,.9f}*g.range(.71f,1.f)),mat);
    }
    void laid(Rng& g,Tag label,Span S,V3 p,V3 sizes,Cut k,float age=1,float lean=0,float slope=0,
              float grade=0) {
        // Vertical seams drift with the courses. Some beds yield a dark
        // shelly stone, others a warmer ochre or chalk. No flat tint rows.
        if(mincomp(sizes)<=0)throw std::logic_error("walls: inverted bed");
        Affine pose=S.at(p);
        pose.y+=pose.x*lean+pose.z*slope;
        pose.x+=Y*grade;
        float fresh=k==Quoin?.78f:k==Worn?.69f:k==Tread?.68f:k==Split?.57f:.59f;
        float variation=g.range(.79f,1.24f)*(g.chance(.068f)?.73f:1.f);
        float weather=saturate((age-.63f)*1.9f);
        V3 tint0=mix({1,.86f,.76f},{.71f,.87f,1},g.range(.08f,.99f));
        if(k==Split && g.chance(.22f))tint0={1,.81f,.69f};
        tint0*=fresh*variation*age;
        tint0=mix(tint0*V3{1,.98f,.88f},tint0,weather);
        int type=g.index(stones[k].size());
        // Split the bed into shorter stretchers across staggered seams.
        // Long headers tie the two faces back into the core. Use a
        // separate stream to leave adjacent flights and landings alone.
        if((label==curtain || label==tower || label==room || label==crest) &&
           pose.p.x<-125 && pose.p.z<-17 && (label!=curtain || p.z<0)) {
            Rng cut(seed+type*653+int(128*(pose.p.y+12)));
            float sign=p.z<0?-1.f:1.f;
            bool dressed=k==Quoin || k==Worn;
            bool cap=k==Worn;
            bool bond=dressed || (sizes.z>1.1f && cut.chance(.62f));
            bool wall=label==curtain || label==tower;
            float strength=wall?.45f:.65f;
            float patch=.5f+.5f*sinf(.79f*pose.p.x-.37f*pose.p.z+.92f*pose.p.y)
                                    *cosf(1.18f*pose.p.y+.33f*pose.p.z);
            float value=cap?.695f:wall?.78f:.869f;
            if(label==room && dressed)value=.84f;
            V3 tone=mix({.893f,.933f,1.f},{1.f,.863f,.702f},.28f+.612f*patch);
            tint0=mix(tone*value*clamp(age,.84f,1.04f),tint0,.31f);
            float nudge=cap?.011f:bond?.034f:.087f;
            float pitch=cut.range(.45f,.72f);
            int lifts=!bond && wall && sizes.y>.387f && cut.chance(.571f)?2:1;
            float y=-sizes.y*.5f;
            for(int v=0;v<lifts;++v){
                float finish=v==lifts-1?.5f*sizes.y:sizes.y*cut.range(-.123f,.123f);
                float height=finish-y;
                auto piece=[&](float a,float b,int){
                    float x=.5f*(a+b);
                    float lip=cut.range(-.025f,nudge);
                    Affine rest=pose*translate({x,.5f*(finish+y),sign*lip});
                    rest.y+=pose.z*(sign*cut.range(-.27f,bond?.025f:.113f));
                    rest.x+=pose.z*(sign*cut.range(-strength*.21f,strength*.21f));
                    if(!bond)rest.x+=Y*cut.range(-.071f,.074f);
                    float depth=bond || !wall?sizes.z:std::min(sizes.z,cut.range(.445f,.662f));
                    rest.p+=pose.z*(sign*.5f*(sizes.z-depth));
                    V3 scale0{b-a+.008f,height+.007f,depth};
                    bool wedge=!bond && b-a>.398f && height>.22f && cut.chance(.46f);
                    MeshId id=wedge?ragKeys[cut.index(ragKeys.size())]:
                             bond?rag[82+cut.index(30)]:rag[cut.index(82)];
                    V3 col=tint0*cut.range(.846f,1.178f);
                    if(!bond && cut.chance(.139f))col*=V3{1.f,.858f,.721f};
                    bool rough=!bond && (wedge || cut.chance(.69f));
                    place(label,id,rest*scale(scale0),tint(rough?col*1.525f:col),rough?CRAG:LIMESTONE);
                };
                course(cut,-.5f*sizes.x,.5f*sizes.x,bond?2.f:pitch*cut.range(.76f,1.18f),piece);
                y=finish;
            }
            return;
        }
        bool pack=sizes.x>.57f && sizes.y>.26f &&
                  ((k==Split && type<101) || (k==Hewn && type<36 && label!=room));
        auto shape=pack?pins[type%pins.size()]:stones[k][type];
        place(label,shape,pose*scale(sizes),tint(tint0));
    }
    // Solid backing between the two stone leaves, buried below the flags.
    void core(Tag tag,Span S,float a,float b,float y0,float y1,float z,float depth){
        if(y1>y0 && b>a)place(tag,heart,S.at({(a+b)*.5f,(y0+y1)*.5f,z})*scale({b-a,y1-y0,depth}));
    }
    template<class Callback>
    void course(Rng& g,float a,float b,float target,Callback onStone){
        int n=std::max(1,int(std::round((b-a)/target)));
        float l=a,dx=(b-a)/n;
        for(int i=0;i<n;++i){
            float r=i+1==n?b:a+dx*(i+1+g.range(-.28f,.28f));
            onStone(l,r,i);
            l=r;
        }
    }
    void row(Rng& g,Tag tag,Span S,float a,float b,float y0,float y1,float z,float depth,
             Cut k,float pitch,float age=1,float lean=0,float slope=0) {
        course(g,a,b,pitch,[&](float l,float r,int){
            float c=k==Split?.022f:k==Hewn?.016f:.006f;
            float drift=g.range(-c,c);
            laid(g,tag,S,{(l+r)*.5f,(y0+y1)*.5f,z+drift},{r-l,y1-y0,depth},k,age,lean,slope);
        });
    }

    void shell(Bastion t,int index,bool first,bool last);
    void footing(Bastion t,int index,const std::vector<float>& beds);
    void spread(Affine f,float left,float right,Tag label,int index);
    void gallery(Bastion t,int index);
    void ladder(Bastion t,int index);
    void span(Bastion left,Bastion right,int index);
    void stair(const Span& S,float x,float y,int dir,int index);
    void gate(Affine f,int index);
    void leaves(Affine f,int index,float opening,float height,float pivotZ);
    void make();
};

// Batter the foot of the rubble curtain into close-set banks. Measure
// each end of a bed independently. Exposed rock tongues step out of
// the ground, shedding grit into the short fans beneath the ledges.
void Yard::spread(Affine f,float left,float right,Tag label,int index) {
    Rng trench(seed+127453+index*413+(label==tower?747:309));
    auto level=[&](float x,float z){return bed(point(f,{x,0,z}))-f.p.y;};
    Mesh earth;
    bool wall=label==curtain;
    float phase=trench.range(0,TAU);
    float inner=wall?-.041f:-.29f;
    int n=std::max(2,int((right-left)/.085f));
    constexpr int N=17;
    V3 row[N+1],last[N+1];
    for(int i=0;i<=n;++i) {
        float t=float(i)/n,x=mix(left,right,t);
        float rim=saturate(std::min(t,1-t)*11);
        float wave=sinf(1.47f*x+phase)+.58f*cosf(3.43f*x-.33f*phase)+.23f*sinf(9.92f*x);
        float width=(wall?1.52f:1.16f)+wave*.32f;
        float lift=(wall?.44f:.172f)+wave*(wall?.189f:.083f);
        for(int j=0;j<=N;++j) {
            float u=j/float(N);
            float z=inner-width*u;
            float grain=trench.range(-.024f,.035f);
            float m=level(x,z);
            float bank=(lift*(1-u)*(1-u)+.032f*sinf(x*7.84f+u*9)+grain)*rim;
            float y=m+bank-.047f;
            V3 p{x,y,z};
            row[j]=p;
            if(i&&j){
                V3 a=last[j-1],b=row[j-1],c=last[j];
                V3 normal=normalize(cross(b-a,c-a));
                V3 normal2=normalize(cross(c-p,b-p));
                V3 q=normalize(normal+normal2);
                earth.smooth(a,b,c,normal,q,q,SOIL,0xd5b591);
                earth.smooth(p,c,b,normal2,q,q,SOIL,0xd5b591);
            }
            if(!i || !j || i==n)continue;
            bool sliver=wall && j==4 && i%6==1;
            float pocket=sinf(x*9+u*19)*sinf(x*2.8f-u*5);
            bool tongue=(i%13==3||i%19==2)&&j==(wave>0?5:7);
            if(!sliver && !tongue && !trench.chance(.133f+.23f*pocket+.097f*(1-u)))continue;
            float r=tongue?trench.range(.46f,.97f):sliver?trench.range(.42f,.64f):
                    trench.range(.029f,.113f)*(trench.chance(.23f)?1.57f:.728f);
            float h=r*trench.range(.275f,.64f);
            float dip=clamp((p.y-row[j-1].y)/(.0001f+row[j-1].z-z),-.716f,.72f);
            float lean=clamp((y-last[j].y)*n/(right-left),-.431f,.43f);
            p.y=std::max(m,y)-(r>.31f?.184f:.074f)*h;
            Affine seat{X+Y*lean,Y,Z-Y*dip,p};
            float angle=trench.range(-.89f,1.13f);
            V3 col=mix({.568f,.498f,.446f},{1,.964f,.908f},trench.unit());
            if(r>.3f && trench.chance(.29f))col*=V3{.678f,.808f,.546f};
            place(label,chips[trench.index(chips.size())],f*seat*rotY(angle)*
                  rotZ(trench.range(-.224f,.242f))*scale({r,h,r*trench.range(.48f,.92f)}),tint(col));
        }
        std::copy(row,row+N+1,last);
    }
    staticPart(label,std::move(earth),f);
    if(!wall)return;
    // The broad heads of the low headers lean into the core. Shorter
    // infill above is only needed where the grade drops away.
    course(trench,left,right,.692f,[&](float a,float b,int){
        float x=.5f*(a+b);
        float z=trench.range(-.403f,-.242f);
        float m=level(x,z),l=level(a,z),r=level(b,z);
        float tilt=clamp((r-l)/(b-a),-.495f,.54f);
        float top=std::max({l,r,m})+.758f+.257f*sinf(x*1.62f+phase);
        float y=std::min({l,r,m})-.19f;
        for(int i=0;i<2;++i){
            float h=i?top-y:(top-y)*trench.range(.489f,.72f);
            Affine seat{X+Y*(tilt*(i?.379f:.645f)),Y+Z*.255f,Z,
                        {x,y+.5f*h,z+.162f*i}};
            auto block=trench.chance(.53f)?rag[trench.index(82)]:ragKeys[trench.index(ragKeys.size())];
            V3 c=mix({.641f,.604f,.56f},{.994f,.954f,.873f},trench.unit());
            place(label,block,f*seat*scale({b-a+.008f,h+.024f,i?.713f:.925f}),tint(c),CRAG);
            y+=h;
        }
    });
}

// Stepped wall-walk. Lay out the flights between surveyed landings, then
// bring the masonry up in *continuous* courses underneath. A change of
// grade therefore never runs a vertical joint right through the wall.
void Yard::span(Bastion a,Bastion b,int index){
    Rng g(seed+153*index);
    auto station=[](Bastion t){ return t.frame.p-t.frame.z*t.offset; };
    V3 p=station(a),q=station(b);p.y=q.y=0;
    V3 x=normalize(q-p),z=cross(x,Y);
    float start=a.across/dot(x,a.frame.x),end=b.across/dot(x,b.frame.x);
    Span S{{x,Y,z,p+x*start},length(q-p)-start-end,-dot(a.frame.x,z)/dot(a.frame.x,x),
                                                    -dot(b.frame.x,z)/dot(b.frame.x,x)};
    float L=S.extent;
    for(float k=0;k<L;k+=4)
        footprint(S.f,{k-.9f,0,-2},{std::min(L,k+4)+.9f,0,2.13f});
    struct Bay {float a,b,y; bool access=false;};
    std::vector<Bay> beds;
    int n=std::max(2,int(std::round(L/7.6f)));
    int access=(index%2==0 && L>23 && index!=14 && index!=16)?n/2:-1;
    int dy=int(std::round((b.frame.p.y-a.frame.p.y)/rise));
    int step=0;
    float last=0,land=0;
    for(int j=0;j<=n;++j) {
        float k=j==n?L:j==0?0:L*(j+g.range(-.145f,.145f))/n;
        int next=int(std::round(dy*(k/L)));
        float apron=j==n?1.45f:j==0?1.45f:j==access?1.27f:g.range(.48f,.99f);
        float lo=j==0?0:k-apron,hi=j==n?L:k+apron;
        int count=abs(next-step);
        float t=count?std::min(.39f,(lo-last)/count):0.f;
        float begin=last+(lo-last-t*count)*g.range(.32f,.68f);
        if(j) {
            if(count==0 && j!=access && j!=access+1) {
                beds.back().b=hi;
                last=hi;
                continue;
            }
            beds.back().b=begin;
            for(int i=1;i<count;++i){
                float u=begin+t*i;
                beds.push_back({u-t,u,a.frame.p.y+rise*(step+(dy>0?i:-i))});
            }
            lo=count?begin+t*(count-1):begin;
        }
        step=next;
        if(j==access)land=k;
        beds.push_back({lo,hi,a.frame.p.y+rise*next,j==access});
        last=hi;
    }
    float floor=1e4f,top=-1e4f;
    for(auto d:beds){
        for(float u:{d.a,d.b})for(float v:{-1.8f,0.f,1.8f}){
            float h=bed(S.world(u,0,v));
            floor=std::min(floor,h-.58f);
            if(survey && d.y-h<2.7f)std::printf("low wall span %d at %.2f height %.2f\n",index,u,d.y-h);
        }
        top=std::max(top,d.y);
        core(curtain,S,d.a-.02f,d.b+.02f,floor,d.y-.215f,0,2.87f);
    }

    // Lower courses thicken outwards. Successive headers reach well back
    // into the fill. Some beds split naturally into two thinner stones.
    int layers=int(std::ceil((top-.20f-floor)/rise)),rowNumber=0;
    for(int j=0;j<layers;){
        int n0=std::min(layers-j,g.chance(.53f)?3:2);
        float y1=top-.21f-j*rise;
        for(float sign:{-1.f,1.f}){
            float lean=g.range(-.085f,.085f);
            for(int k=0;k<n0;++k){
                float base=y1-n0*rise,cap=y1-k*rise;
                // The first run extends the full length at this height.
                // Shorter runs fill the pockets below the lower nosings.
                float left=L,right=0;
                for(auto d:beds){
                    float spare=d.y-.21f-cap;
                    if(spare>-.01f && (!k || spare<.01f)){
                        left=std::min(left,d.a);right=std::max(right,d.b);
                    }
                }
                if(right-left<.04f)continue;
                float pitch=rowNumber<2?1.17f:g.range(.76f,1.26f);
                course(g,left-.08f*(left<=0),right+.08f*(right>=L),pitch,[&](float l,float r,int h){
                    float u=.5f*(l+r),level=bed(S.world(u,0,sign*half));
                    float front=sign*(half+.032f*clamp(level+2.82f-base,0,3));
                    if(base+.9f<level-.34f)return;
                    float wear=clamp(.73f+(base-level)*.086f,.64f,1.07f);
                    float depth=((h+rowNumber)%5==0)?1.32f:g.range(.55f,.86f);
                    float mid=front-sign*.5f*depth+g.range(-.026f,.029f);
                    bool split=cap-base>.45f && g.chance(.22f);
                    Cut kind=rowNumber<2?Hewn:g.chance(.61f)?Split:Hewn;
                    float y=base;
                    for(int j0=0;j0<=int(split);++j0) {
                        float next=split && !j0?base+(cap-base)*g.range(.36f,.61f):cap;
                        auto part=[&](float i0,float i1,int){
                            laid(g,curtain,S,{(i0+i1)*.5f,(y+next)*.5f,mid},
                                {i1-i0,next-y,depth},split?Split:kind,wear,k?0:lean,base<level+2?-.024f*sign:0);
                        };
                        if(split && !j0 && r-l>.8f)course(g,l,r,.44f,part);
                        else part(l,r,0);
                        y=next;
                    }
                });
            }
        }
        ++rowNumber;
        j+=n0;
    }
    // Cut long flags through to the inner curb. Faces of raised risers
    // stay exposed between successive flights.
    for(auto d:beds) {
        float h=d.y;
        course(g,d.a,d.b,g.range(.64f,.96f),[&](float l,float r,int){
            float cross=g.range(-.54f,.55f);
            for(auto [u,v]:{std::pair{-half,cross},std::pair{cross,half}})
                laid(g,walk,S,{(l+r)*.5f,h-.105f,(u+v)*.5f},{r-l,.21f,v-u},Tread,.99f);
        });
    }
    // Longer flags bridge two or three of the short treads. Break the
    // upright joints in their seats so no narrow post runs to the crest.
    bool ridge=index>=4 && index<=8;
    for(int sign:{-1,1}) {
        int crown=0,until=0;
        Rng shape(seed+48443+index*31+sign);
        for(size_t i=0;i<beds.size();) {
            bool outer=sign<0;
            float width=outer?.656f:.42f;
            float z0=sign*(half-width*.5f-.018f);
            auto d=beds[i];
            float h=d.y;
            size_t end=i+1;
            size_t count=2+(outer?g.index(2):0);
            while(end<beds.size() && end-i<count && d.b-d.a<1.04f &&
                  beds[end].b-beds[end].a<.51f && !beds[end].access && !d.access) {
                h=std::max(h,beds[end].y);
                d.b=beds[end++].b;
            }
            auto parapet=[&](float left,float right){
                if(right-left<.08f)return;
                if(ridge){
                    // Bridge short changes of level with inclined flags.
                    // At each landing the coping switches back to level.
                    float grade=0,centre=h;
                    if(end>i+1 && (!outer || shape.chance(.76f))){
                        grade=(beds[end-1].y-beds[i].y)/(d.b-d.a);
                        centre=.5f*(beds[end-1].y+beds[i].y);
                    }
                    auto level=[&](float x){return centre+grade*(x-.5f*(d.a+d.b));};
                    course(shape,left,right,shape.range(.52f,.92f),[&](float l,float r,int){
                        float x=.5f*(l+r);
                        float drop=grade==0?h-beds[i].y:0;
                        for(size_t k=i;k<end;k++)
                            if(beds[k].b>l&&beds[k].a<r)drop=std::max(drop,level(x)-beds[k].y);
                        float thick=.354f+std::max(.025f,drop);
                        laid(shape,crest,S,{x,level(x)+.295f-.5f*thick,z0},
                            {r-l,thick,width},Split,.968f,0,0,grade);
                    });
                    course(shape,left,right,shape.range(.58f,.954f),[&](float l,float r,int){
                        if(outer && --until<0){
                            crown=1-crown;
                            until=crown?int(shape.index(2)):1+int(shape.index(4));
                        }
                        float x=.5f*(l+r),y0=level(x)+.294f;
                        float rise0=outer?shape.range(.219f,.338f):shape.range(.132f,.196f);
                        float thickness=shape.range(.166f,.267f);
                        float w=width+shape.range(-.043f,.024f);
                        if(crown && outer) {
                            float height=shape.range(.19f,.329f);
                            if(shape.chance(.23f))rise0+=height;
                            else {
                                laid(shape,crest,S,{x,y0+rise0*.5f,z0},{r-l,rise0,w},Hewn,.989f,0,0,grade);
                                y0+=rise0;
                                rise0=height;
                            }
                        }
                        laid(shape,crest,S,{x,y0+rise0*.5f,z0},{r-l,rise0,w},Hewn,.978f,0,0,grade);
                        y0+=rise0;
                        float yaw=shape.range(-.035f,.032f);
                        laid(shape,crest,S,{x,y0+thickness*.5f,z0+yaw},
                            {r-l,thickness,w+shape.range(.039f,.125f)},Worn,
                            shape.range(.71f,1.075f),0,0,grade+shape.range(-.05f,.05f));
                    });
                    return;
                }
                for(size_t k=i;k<end;++k){
                    float a=std::max(left,beds[k].a),b=std::min(right,beds[k].b);
                    if(b-a<.01f)continue;
                    row(g,crest,S,a,b,beds[k].y,h+.306f,z0,width,Hewn,.89f);
                }
                course(g,left,right,g.range(.73f,1.15f),[&](float l,float r,int){
                    if(outer && --until<0){crown=1-crown;until=crown?int(g.index(2)):1+int(g.index(3));}
                    float y0=h+.306f,body=outer?.29f:.21f;
                    laid(g,crest,S,{(l+r)*.5f,y0+body*.5f,z0},{r-l,body,width},Hewn);
                    y0+=body;
                    if(outer && crown){
                        float h2=.324f+g.range(-.067f,.075f);
                        laid(g,crest,S,{(l+r)*.5f,y0+h2*.5f,z0},{r-l,h2,width-.04f},Hewn);
                        y0+=h2;
                    }
                    float cap=g.range(.158f,.217f);
                    laid(g,crest,S,{(l+r)*.5f,y0+cap*.5f,z0},{r-l,cap,width+.064f},Worn,1.1f);
                });
            };
            if(d.access && !outer){
                parapet(d.a,land-.82f);parapet(land+.82f,d.b);
                stair(S,land,d.y,dy>0?1:-1,index);
            } else parapet(d.a,d.b);
            i=end;
        }
    }
    if(index==5){
        auto p0=beds[beds.size()/2];
        Affine c=S.at({p0.a,p0.y,0});
        view("curtain-face",c,{-.6f,4.45f,-15},{0,-1.8f,0},46,7);
        view("curtain-oblique",c,{-11,5.6f,-12.8f},{2,-1.f,-1.32f},37,7);
        view("curtain-join",c,{6,-1.83f,-4.95f},{3,-2.13f,-1.65f},42,7);
        view("curtain-detail",c,{0,-2.17f,-3.22f},{-.36f,-2.2f,-1.66f},37,7);
        view("walk-face",c,{-6,3.95f,1.35f},{3,.5f,0},34,7);
        view("walk-oblique",c,{6,5.4f,8.66f},{0,.24f,.1f},38);
        view("walk-join",c,{2,1.93f,-.2f},{-1,-.51f,.01f},47);
        view("walk-detail",c,{0,1.86f,.28f},{.451f,.86f,-1.29f},39);
    }
    if(index>=5 && index<=8)spread(S.f*translate(-Z*half),.032f,L-.052f,curtain,index);
    if(index==6) {
        auto t=beds[beds.size()/2];
        Affine c=S.at({t.a,t.y,0});
        view("lip-face",c,{1.13f,7.74f,-18.2f},{1.f,-1.51f,0},36,7);
        view("lip-oblique",c,{-9.7f,3.49f,-6.29f},{-.21f,-.67f,-.98f},37,7);
        view("lip-join",c,{1.26f,1.9f,1.05f},{0,.52f,-1.21f},42,7);
        view("lip-detail",c,{-.68f,1.42f,-3.57f},{-.1f,.626f,-1.61f},39,7);
        float low=bed(point(c,-Z*2.22f))-c.p.y;
        view("bank-face",c,{-1.74f,low+3.67f,-8.59f},{0,low+.56f,-2.04f},34,7);
        view("bank-join",c,{2.84f,low+1.15f,-4.36f},{.481f,low+.378f,-2.22f},31,7);
        view("bank-detail",c,{.589f,low+.947f,-3.46f},{.177f,low+.27f,-2.184f},33,7);
    }
}

// Inside the circuit a short return crosses the curb before the flight
// runs *up* the natural slope, shortening the climb. Last blocks die into
// the sloping road. Keep the nearest landing open in the inner parapet.
void Yard::stair(const Span& S,float x,float y,int dir,int index){
    Rng g(seed+457*index);
    Span A{{S.f.x,Y,S.f.z,S.world(x,y,half)}};
    float going=.318f,drop=.174f,width=1.76f;
    struct Landing {float l,r,h;};
    std::vector<Landing> flights;
    Path path{"steps",{},1.14f};
    path.points.push_back(A.world(0,0,-.52f));
    float base=.84f,bottom=0;
    for(int i=0;i<46;++i) {
        float u0=i==0?-base:base+(i-1)*going,u1=base+i*going;
        float l=dir>0?u0:-u1,r=dir>0?u1:-u0,h=-drop*i;
        float low=1e4f,avg=0;
        for(float a:{l,r})for(float b:{0.f,.7f,width}) {
            float m=bed(A.world(a,0,b))-y;
            low=std::min(low,m);
            avg+=m/6;
        }
        bottom=std::min(bottom,low-.32f);
        flights.push_back({l,r,h});
        if(h>avg+.012f)path.points.push_back(A.world((l+r)*.5f,h,.68f));
        if(h<low-.03f)break;
    }
    std::reverse(path.points.begin(),path.points.end());
    w.paths.push_back(std::move(path));
    float end=dir>0?flights.back().r:flights.back().l;
    footprint(A.f,{-.84f*dir,0,0},{end+.48f*dir,0,width+.12f});
    float outer=width-.17f;
    // The downhill end of the landing can stand well above the lowest
    // riser. Continue both returns down to the low ground below it.
    float baseY=-.2f-.348f*((flights.size()+1)/2);
    for(float y0=baseY;y0>bottom-.174f;y0-=.348f) {
        row(g,stairs,A,std::min(-.84f*dir,end),std::max(-.84f*dir,end),
            y0-.348f,y0,width-.217f,.434f,Hewn,g.range(.64f,.93f));
        laid(g,stairs,A,{dir*(-.84f+.26f),y0-.174f,.661f},{.52f,.348f,1.322f},Hewn);
    }
    for(int i=0;i<int(flights.size());++i){
        auto [l,r,h]=flights[i];
        core(stairs,A,l,r,bottom,h-.18f,.69f,1.54f);
        float mid=(l+r)*.5f;
        // Pair risers in each thick course. Shift seams in the cheek.
        if(i%2==0) {
            float raised=h+.174f;
            if(i) {
                float u0=flights[i-1].l,u1=flights[i-1].r;
                laid(g,stairs,A,{.5f*(u0+u1),h-.113f,width-.235f},{u1-u0,.174f,.47f},Hewn);
            }
            float left=dir>0?-.84f:l,right=dir>0?r:.84f;
            auto side=[&](float a,float b,int){
                laid(g,stairs,A,{(a+b)*.5f,h-.374f,width-.215f},{b-a,.348f,.43f},Hewn);
            };
            course(g,left,right,g.range(.7f,1.16f),side);
            laid(g,stairs,A,{dir*(-.84f+.26f),raised-.548f,.661f},{.52f,.348f,1.322f},Hewn);
        }
        if(!i){
            row(g,stairs,A,l,r,h-.20f,h,width*.5f,width,Tread,.75f);
            for(int j=0;j<2;++j)
                laid(g,stairs,A,{dir*(-.84f+.159f),.16f+.32f*j,.705f},{.318f,.32f,1.41f},Hewn);
            laid(g,stairs,A,{dir*(-.84f+.159f),.735f,.705f},{.374f,.19f,1.41f},Worn);
        } else {
            laid(g,stairs,A,{mid,h-.1f,width*.5f},{r-l,.2f,width+.045f},Tread,1.08f);
        }
        for(int j=0;j<2;++j){
            row(g,stairs,A,l,r,h+.321f*j,h+.321f*(j+1),outer,.34f,Hewn,1.17f);
        }
        row(g,stairs,A,l,r,h+.642f,h+.813f,outer,.405f,Worn,.915f,1.07f);
    }
    if(index==4) {
        view("stairs-face",A.f,{2.43f*dir,3.98f,11.5f},{3.18f*dir,-1.92f,.9f},41);
        view("stairs-oblique",A.f,{end+4.37f*dir,-1.56f,6.21f},{2.53f*dir,-1.97f,.85f},37);
        view("stairs-join",A.f,{-2.93f*dir,3.12f,2.04f},{.31f*dir,0,.46f},46);
        view("stairs-detail",A.f,{end+2.27f*dir,flights.back().h+1.46f,.92f},
             {end-1.34f*dir,flights.back().h+.73f,.77f},34);
    }
}

// The first broad ledge steps down the front of the tower. Hew the
// packing to the forward bed at each end and incline the head into a
// horizontal joint in the pier behind. Return the foot round each corner.
void Yard::footing(Bastion t,int index,const std::vector<float>& beds){
    Rng g(seed+92301+index);
    Rng bedrock(seed+6761+index);
    float a=t.across,b=t.deep;
    auto pack=[&](Affine face,float left,float right) {
        auto level=[&](float x,float z){
            return bed(point(face,{x,0,z}))-face.p.y;
        };
        course(g,left,right,.846f,[&](float l,float r,int i){
            float x=(l+r)*.5f;
            float depth=g.range(.44f,.64f);
            float d=g.range(.36f,.57f);
            float z=-d+.5f*depth;
            float low0=level(l,-d),low1=level(r,-d);
            float inner=level(x,z+.5f*depth);
            float mid=level(x,-d);
            float low=std::min({low0,low1,mid,inner})-.215f;
            float base=std::max({low0,low1,mid});
            float high=base+.41f;
            // Expose course breaks and traces of earlier toe repairs.
            for(float y:beds)if(y>base+.18f && y<base+.792f)high=y;
            if(high>-.31f)return;
            float dx=clamp((low1-low0)/(r-l),-.6f,.6f);
            float slope=clamp((inner-mid)/depth,-.4f,.4f);
            auto block=[&](float u,float v,float y0,float y1,float d0,
                           float run,float dip,Cut cut) {
                float c=.5f*(u+v),height=y1-y0;
                V3 p{c,(y1+y0)*.5f+run*(c-x),z+d0};
                Affine skew{X+Y*run,Y+Z*g.range(.061f,.172f),Z+Y*dip,p};
                bool thin=height<.241f;
                MeshId id=!thin && cut==Split && g.chance(.57f)?
                    ragKeys[g.index(ragKeys.size())]:rag[g.index(82)];
                V3 tone=mix({.51f,.482f,.446f},{.94f,.879f,.821f},g.unit());
                place(tower,id,face*skew*scale({v-u+.014f,height+.012f,depth}),tint(tone),CRAG);
            };
            float h=high-low;
            if(h>.64f || (i%3==1 && h>.51f)) {
                float split=high-g.range(.243f,.361f);
                float tilt=std::min(.125f,(high-split)*.56f);
                float run=clamp(dx,-tilt,tilt);
                block(l,r,low,split,-.047f,run,slope*.38f,Split);
                block(l,r,split-.015f,high,0,run*.41f,slope*.24f,Hewn);
            } else block(l,r,low,high,0,dx*.242f,slope*.287f,Split);
            // The outer edge of the trench settles around the projecting
            // heel. Bank crushed fines into the edge and wedge individual
            // ledges down with overlapping flakes bedded across the fall.
            float toe=bedrock.range(.34f,.76f);
            float lip=bedrock.range(.086f,.228f);
            Mesh spoil;
            V3 row[9],last[9];
            for(int j=0;j<=14;++j) {
                float v=j/14.f;
                float xx=mix(l-.107f,r+.13f,v);
                float mound=lip*sinf(v*PI)*bedrock.range(.789f,1.20f);
                for(int k=0;k<=8;++k) {
                    float u=k/8.f;
                    float zz=-d+.128f-u*toe;
                    float y=level(xx,zz)+mound*(1-u)*(1-.42f*u)
                          +bedrock.range(-.022f,.021f)-.038f;
                    V3 p{xx,y,zz};row[k]=p;
                    if(j&&k)spoil.quad(last[k-1],row[k-1],p,last[k],SOIL,0xc3a688);
                    if(j&&k&&k<7&&bedrock.chance(k<4?.67f:.31f)) {
                        float size=bedrock.range(.038f,.119f)*(k==2?1.92f:1.f);
                        V3 q=p;
                        q.y=std::max(y,level(xx,zz))-.054f*size;
                        Affine shear{X+Y*dx,Y,Z+Y*slope,q};
                        Affine at=shear*rotY(bedrock.range(-1.27f,1.17f))*rotX(bedrock.range(-.28f,.69f));
                        V3 shade=mix({.461f,.339f,.255f},{.982f,.947f,.839f},bedrock.unit());
                        place(tower,chips[bedrock.index(chips.size())],
                            face*at*scale({size,size*bedrock.range(.249f,.631f),size*.76f}),tint(shade));
                    }
                }
                std::copy(row,row+9,last);
            }
            staticPart(tower,std::move(spoil),face);
            if(g.chance(.52f)){
                float u=g.range(l,r);
                for(int j=0;j<7;++j){
                    float size=g.range(.035f,.126f)*(j<2?1.47f:.65f);
                    float xx=clamp(u+g.range(-.231f,.213f),l,r);
                    float zz=-d-g.range(.042f,.293f);
                    float y=level(xx,zz);
                    Affine at=translate({xx,y+.063f*size,zz})*rotY(g.range(.11f,2.51f))
                              *rotX(g.range(.11f,.818f));
                    place(tower,chips[g.index(chips.size())],
                        face*at*scale({size,.437f*size,.673f*size}),0xae9674);
                }
            }
        });
    };
    Affine face=t.frame*translate(-Z*b);
    pack(face,-a-.126f,a+.126f);
    if((index>=5 && index<=8)||index==16||index==0)spread(face,-a-.113f,a+.107f,tower,index);
    bool wing=index==2 || index==3 || index==21 || index==22;
    if(!wing)for(int s:{-1,1}) {
        Affine turn=face*translate(X*(s*a))*rotY(-s*PI/2);
        pack(turn,s>0?-.09f:-1.69f,s>0?1.69f:.09f);
    }
    if(index==6 || index==16 || index==0 || index==7){
        std::string s=index==6?"bend":index==16?"crag":index==7?"western":"cape";
        float y=bed(point(face,-Z*.6f))-face.p.y;
        view(s+"-foot",face,{.45f,y+3.7f,-9.44f},{0,y+1.48f,0},39,7);
        view(s+"-angle",face,{a+2.66f,y+1.93f,-4.51f},{0,y+.3f,-.21f},29,7);
        view(s+"-pad",face,{.59f,y+1.117f,-2.41f},{0,y+.283f,-.32f},36,7);
        view(s+"-slope",face,{-a-1.92f,y+2.28f,-3.23f},{-a+.35f,y+.12f,0},37,7);
    }
}

// Quoin blocks turn alternately into the long and short faces. The
// gallery sits on a solid, slightly spreading foot, unlike the deck above.
void Yard::shell(Bastion t,int index,bool first,bool last){
    Rng g(seed+812*t.across+77*index);
    const float a=t.across,b=t.deep;
    const auto f=t.frame;
    footprint(f,{-a-.225f,0,-b-.23f},{a+.225f,0,b+.23f});
    float foot=0;
    for(float i:{-a,0.f,a})for(float j:{-b,0.f,b})
        foot=std::min(foot,bed(point(f,{i,0,j}))-f.p.y-.61f);
    core(tower,Span{f},-a+.3f,a-.3f,foot,-.237f,0,2*b-.59f);
    float y=-.238f;
    std::vector<float> levels;
    for(int k=0;y>foot;++k){
        levels.push_back(y);
        float h=k<2?.512f:g.range(.33f,.533f);
        float flare=clamp((-y-1.64f)*.044f,0,.196f);
        float width=a+flare,depth=b+flare;
        float turn=k%2?.83f:1.31f;
        float other=k%2?1.27f:.831f;
        for(int sign:{-1,1}){
            for(int edge:{-1,1}) {
                laid(g,tower,Span{f},{sign*(width-.5f*turn),y-.5f*h,edge*(depth-.5f*other)},
                    {turn,h,other},Quoin,clamp(1.21f+y*.056f,.68f,1.04f));
            }
            for(int k0:{0,1}) {
                Span A{f*rotY(k0?PI/2:0)};
                float reach=k0?depth-other:width-turn;
                float z=sign*(k0?width:depth);
                float lean=g.range(-.105f,.105f);
                course(g,-reach,reach,g.range(.71f,1.22f),[&](float l,float r,int i){
                    float thick=(i+k)%4==0?1.09f:.677f;
                    float mid=z-sign*(thick*.5f+g.range(.005f,.064f));
                    float age=clamp(1.07f+y*.055f,.61f,1.f);
                    bool pin=h>.429f && r-l>.7f && g.chance(.33f);
                    if(pin){
                        float h0=g.range(.17f,.245f);
                        row(g,tower,A,l,r,y-h,y-h0,mid,thick,Split,.51f,age);
                        row(g,tower,A,l,r,y-h0,y,mid,thick,Split,.93f,age);
                    } else laid(g,tower,A,{(l+r)*.5f,y-h*.5f,mid},
                        {r-l,h,thick},k<2?Hewn:Split,age,lean,sign*-.036f);
                });
            }
        }
        y-=h;
    }
    int slices=int(std::ceil(2*b/.93f));
    for(int j=0;j<slices;++j){
        float z=-b+b*(2*j+1)/slices;
        row(g,tower,Span{f},-a,a,-.238f,0,z,2*b/slices,Tread,g.range(.94f,1.53f));
    }
    // Splayed shell openings. Whole projecting headers span the small
    // lights. Taller walk openings on each side have deep stone lintels.
    float wall=.72f;
    float beds[]={0,.432f,.922f,1.173f,1.58f,1.92f,2.18f,t.deck-.45f};
    for(int j=0;j<7;++j) {
        float y0=beds[j],y1=beds[j+1];
        for(int sign:{-1,1})for(int side=0;side<2;++side) {
            bool passage=side && !(sign==-1 && first) && !(sign==1 && last);
            Span A{f*rotY(side?-PI/2:0)};
            float extent=(side?b:a)-((j%2==side)?0:wall);
            float mid=(side?-sign:sign)*((side?a:b)-wall*.5f);
            float location=passage?t.exit:side?0.f:index%3==1?.42f:index%3==2?-.34f:0.f;
            bool open=passage?j<6:j==3 || j==4;
            bool header=passage?j==6:j==5;
            bool sill=!passage && j==2;
            auto run=[&](float x0,float x1) {
                if(x1-x0>.01f)
                    row(g,room,A,x0,x1,y0,y1,mid,wall,j%2?Hewn:Quoin,g.range(.82f,1.37f));
            };
            if(open || header || sill) {
                float ledge=passage?.78f:side?.207f:.258f;
                if(header || sill)ledge+=passage?.37f:.31f;
                float jam=open?(j%2?.45f:.586f):0;
                float l=location-ledge,r=location+ledge;
                run(-extent,l-jam);run(r+jam,extent);
                if(header || sill){
                    laid(g,room,A,{location,(y0+y1)*.5f,mid},
                        {ledge*2,y1-y0,wall+(sill?.137f:.084f)},Quoin,1.08f);
                } else for(int s:{-1,1}){
                    laid(g,room,A,{location+s*(ledge+jam*.5f),(y0+y1)*.5f,mid},
                        {jam,y1-y0,wall+.05f},Quoin);
                }
            } else run(-extent,extent);
        }
    }
    if(index==6 || index==24 || index==16 || index==7){
        Tag name=index==6?"bend":index==24?"cape":index==7?"western":"spur";
        auto panel=[&](Tag role,V3 eye,V3 aim,float vfov){
            view(std::string(name)+"-"+std::string(role),f,eye,aim,vfov,index==6||index==7?7:1);
        };
        panel("face",{.7f,index==6?4.56f:1.58f,index==6?-13.f:-20.f},{0,-1.1f,0},index==6?55:39);
        panel("oblique",{-13,8.53f,-14},{0,-.74f,0},44);
        panel("join",{9.18f,2.12f,5.27f},{a,-.05f,t.exit},44);
        panel("detail",{-1.42f,2.36f,-b-2.43f},{.16f,1.38f,-b+.19f},38);
    }
    footing(t,index,levels);
    gallery(t,index);
    ladder(t,index);
}

// Two adjacent parapet courses turn into a single tall socket stone.
// Retain a pecked outer margin around the flat face under each plate.
void socket(Mesh& block,Rng& g) {
    constexpr float dims=.711f;
    auto stock=stone(Hewn,g.next());
    auto seat=[](V3 q){
        V3 p=q*V3{dims,.598f,.507f}+V3{0,-.061f,.2535f};
        // Dress both bearing faces flat where the iron bears.
        if(fabsf(p.x)<.267f && p.y>-.29f && p.y<.204f) {
            if(p.z<.095f)p.z=0;
            else if(p.z>.41f)p.z=.507f;
        }
        return p;
    };
    for(auto& t:stock.tris) {
        V3 a=seat(t.a),b=seat(t.a+t.e1),c=seat(t.a+t.e2);
        V3 centre=(a+b+c)/3;
        float tail=std::abs(centre.x+.02f*sinf(16*centre.y));
        float wash=centre.z>.1f?0:saturate((.26f-tail)*5.2f)*saturate((.10f-centre.y)*2.7f);
        block.tri(a,b,c,LIMESTONE,tint(mix({.68f,.625f,.56f},{.23f,.298f,.247f},wash)));
    }
}

// A wrought eye drawn out of the flattened shank. Keep the contact
// circle of the bore at 49 mm, allowing for the staff's end collars.
Mesh bracket() {
    Mesh m;
    constexpr Tint cast=0xbda77c,edge=0xe2c899,old=0x877e65;
    auto turn=[&](V3 p,std::initializer_list<geo::Ring> rs,Tint col){
        Mesh boss;
        geo::lathe(boss,{},rs,BRONZE,24,col);
        geo::append(m,boss,Affine{X,-Z,Y,p});
    };
    // Backing plates extend into the stone rebate. Four long, peened
    // bolts bear on washers on both faces of the parapet.
    geo::block(m,{0,-.028f,-.011f},{.252f,.404f,.029f},BRONZE,.012f,old);
    geo::block(m,{0,-.028f,.514f},{.238f,.39f,.019f},IRON,.007f);
    for(float side:{-1.f,1.f}) {
        geo::block(m,{side*.112f,-.028f,-.027f},{.012f,.348f,.01f},BRONZE,.004f,edge);
        for(float lift:{-.178f,.118f}) {
            V3 foot{side*.078f,lift,0};
            geo::post(m,foot-Z*.071f,foot+Z*.558f,.012f,.011f,IRON,14,.002f);
            turn(foot,{{.023f,.031f},{.026f,.035f},{.032f,.034f},{.036f,.029f},
                        {.036f,.017f},{.023f,.017f},{.023f,.031f}},edge);
            turn(foot,{{.025f,.016f},{.044f,.016f},{.045f,.023f},{.051f,.024f},
                        {.059f,.019f},{.062f,.012f}},cast);
            turn(foot,{{-.534f,.032f},{-.53f,.034f},{-.522f,.033f},
                       {-.522f,.014f},{-.534f,.014f},{-.534f,.032f}},old);
            geo::ellipsoid(m,foot+Z*.552f,{.017f,.018f,.009f},IRON,12,6);
            V3 k=foot+Z*.541f;
            geo::post(m,k-X*.035f,k+X*.032f,.006f,.004f,BRONZE,10);
        }
    }
    turn({},{{.019f,.082f},{.028f,.082f},{.033f,.077f},{.039f,.062f},
             {.061f,.049f},{.072f,.049f},{.076f,.054f},{.082f,.053f},
             {.086f,.046f},{.133f,.038f},{.304f,.033f},{.334f,.041f},
             {.367f,.042f},{.386f,.033f},{.409f,.028f}},cast);
    // The raised fillet seals the mouth, away from the end of the staff.
    turn({},{{.079f,.053f},{.082f,.055f},{.086f,.055f},{.089f,.041f}},edge);
    V3 eye=-Z*.512f;
    std::vector<geo::Ring> section;
    for(int j=0;j<=16;++j) {
        float a=(j%16)*TAU/16;
        section.push_back({.013f*sinf(a),.062f+.013f*cosf(a)});
    }
    Mesh ring;
    geo::lathe(ring,{},section,BRONZE,56,edge);
    geo::append(m,ring,Affine{Y,X,-Z,eye});
    // Forge an oval neck between the two end stops. Broaden it around
    // the heel of the eye, leaving the staff bore completely unobstructed.
    Mesh neck;
    geo::lathe(neck,{},{{.061f,.012f},{.072f,.014f},{.086f,.019f},
                        {.102f,.027f},{.116f,.032f},{.133f,.035f},
                        {.144f,.034f},{.155f,.031f}},BRONZE,24,cast);
    geo::append(m,neck,Affine{X,Z,-Y*1.18f,eye});
    // A tapered stay in a fork. The two ends are pinned across the
    // fork cheeks. Keep the heel of the strut clear of both lower bolts.
    V3 root{0,-.172f,-.061f},wrist{0,-.048f,-.331f};
    for(V3 p:{root,wrist}) {
        bool low=p.y<-.1f;
        V3 stop=low?V3{0,-.171f,-.023f}:V3{0,-.011f,-.347f};
        for(float s:{-1.f,1.f}) {
            V3 side=X*(.029f*s);
            geo::beam(m,p+side,stop+side,.018f,.062f,BRONZE,.006f,cast);
            geo::post(m,p+side-X*.009f,p+side+X*.009f,.033f,.033f,BRONZE,20,.003f,cast);
            geo::post(m,p+X*(.036f*s),p+X*(.044f*s),.023f,.021f,BRONZE,18,.003f,edge);
            geo::ellipsoid(m,p+X*(.045f*s),{.009f,.014f,.014f},IRON,16,8);
        }
        geo::post(m,p-X*.045f,p+X*.045f,.011f,.012f,IRON,14);
        geo::post(m,p-X*.019f,p+X*.019f,.028f,.028f,BRONZE,20,.003f,old);
    }
    geo::tube(m,{{root,.019f},{mix(root,wrist,.18f),.018f},{mix(root,wrist,.68f),.015f},
                 {wrist,.019f}},BRONZE,14,old);
    return m;
}

// Stone rim carries parapet loads directly into the walls. The timber
// grid spans between ledgers seated on the inner half of the wall head.
void Yard::gallery(Bastion t,int index){
    Rng g(seed+38841+index);
    float a=t.across,b=t.deep,h=t.deck;
    Span S{t.frame};
    float cx=1.66f-a,z0=.85f-b,z1=z0+1.61f;
    for(int s:{-1,1}){
        row(g,shelter,S,-a,a,h-.45f,h,s*(b-.194f),.388f,Quoin,1.04f);
        row(g,shelter,Span{S.f*rotY(PI/2)},.388f-b,b-.388f,h-.45f,h,s*(a-.194f),.388f,Quoin,1.11f);
        float z=s*(b-.56f),y=h-.372f;
        timber(g,shelter,S.f,{.4f-a,y,z},{a-.4f,y,z},.31f,.156f,DARK_WOOD);
    }
    for(int side=0;side<2;++side) {
        float u=side?cx+.625f:.472f-a,v=side?a-.472f:cx-.625f;
        int count=std::max(1,int(std::round((v-u)/.575f)));
        for(int j=0;j<=count;++j){
            float x=mix(u,v,j/float(count)),y=h-.188f;
            timber(g,shelter,S.f,{x,y,.446f-b},{x,y,b-.446f},.169f,.212f,DARK_WOOD);
        }
    }
    Mesh hardware;
    Rng drift(seed+18061+index);
    auto pin=[&](float x,float y,float z) {
        x+=drift.range(-.008f,.01f);
        z+=drift.chance(.5f)?drift.range(-.049f,-.026f):drift.range(.027f,.049f);
        Affine seat=translate({x,y,z})*rotY(drift.range(0,PI));
        place(shelter,trenails[drift.index(trenails.size())],S.f*seat,tint(V3(drift.range(.53f,1.f))));
    };
    float y=h-.188f;
    for(float z:{z0-.08f,z1+.08f}){
        timber(g,stairwell,S.f,{cx-.551f,y,z},{cx+.551f,y,z},.16f,.212f,DARK_WOOD);
        for(int s:{-1,1}) {
            float x=cx+s*.592f;
            geo::post(hardware,{x-.16f,y,z},{x+.16f,y,z},.023f,.026f,WOOD,10);
            geo::block(hardware,{x-s*.044f,y-.087f,z},{.224f,.046f,.222f},IRON,.004f);
        }
    }
    Rng saw(seed+79171+191*index);
    auto boards=[&](float l,float r,float near,float far,bool cut){
        int n=std::max(1,int(std::round((far-near)/.243f)));
        float previous=near;
        for(int i=0;i<n;++i){
            float right=mix(near,far,(i+1+(i+1<n?saw.range(-.137f,.137f):0))/n);
            float z=.5f*(right+previous),width=right-previous-.002f;
            previous=right;
            float y=h-.041f;
            int piece=g.index(planks.size());
            float patina=g.unit();
            auto plank=[&](float left,float end) {
                V3 tone=mix({.61f,.6f,.54f},{.97f,.975f,.94f},patina);
                if(saw.chance(.21f))tone*=V3{1,.77f,.62f};
                Affine pose{Z*(width/.234f),X*((end-left)/3.5f),Y,{(left+end)*.5f,y,z}};
                place(shelter,planks[piece],S.f*pose,tint(tone));
                // A loose tongue in matching side grooves closes the
                // seam above the gallery. Leave the hatch cutout open.
                if(i>0)
                    geo::beam(hardware,{left,y,right-width-.002f},{end,y,right-width-.002f},
                              .023f,.017f,DARK_WOOD,.003f,0xb58355);
            };
            // A butt repair always lands over an existing joist. A peg
            // on either side of the butt keeps the two ends from lifting.
            if(r-l>2.95f && i%2==index%2 && saw.chance(.88f)){
                float u=cx+.625f,v=a-.472f;
                int count=int(std::round((v-u)/.575f));
                float q=mix(u,v,(1+saw.index(count-1))/float(count));
                plank(l,q-.003f);
                piece=saw.index(planks.size());patina=saw.unit();
                plank(q+.003f,r);
                pin(q-.046f,h,z);pin(q+.046f,h,z);
            } else plank(l,r);
            if(!cut || l<cx)pin(.475f-a,h,z);
            if(!cut || r>cx)pin(a-.475f,h,z);
            for(int s:{-1,1})if(!cut || (s<0)==(l<cx))pin(cx+.625f*s,h,z);
        }
    };
    boards(.391f-a,a-.391f,.391f-b,z0,false);
    boards(.391f-a,cx-.535f,z0,z1,true);
    boards(cx+.535f,a-.391f,z0,z1,true);
    boards(.391f-a,a-.391f,z1,b-.391f,false);
    staticPart(shelter,std::move(hardware),S.f);
    bool flag=index==3 || index==10 || index==14;
    for(int s:{-1,1})for(int side=0;side<2;++side){
        Span T{S.f*rotY(side?PI*.5f:0)};
        float m=side?b:a,z=s*((side?a:b)-.253f);
        if(flag && s<0 && !side) {
            for(int layer:{0,1}) {
                float y0=h+(layer?.307f:0),y1=h+(layer?.598f:.307f);
                float end=m-.507f*layer;
                for(auto [l,r]:{std::pair{-end,-1.1155f},std::pair{-.4045f,.4045f},
                               std::pair{1.1155f,end}})
                    row(g,room,T,l,r,y0,y1,z,.507f,Hewn,layer?.88f:1.10f);
            }
        } else {
            row(g,room,T,-m+.507f*side,m-.507f*side,h,h+.307f,z,.507f,Hewn,.94f);
            row(g,room,T,-m+.507f*(1-side),m-.507f*(1-side),h+.307f,h+.598f,z,.507f,Hewn,1.02f);
        }
        float extent=m-.553f*side;
        course(g,-extent,extent,.904f,[&](float l,float r,int j){
            float cap=h+.598f;
            if((side==0 && (j==0 || r>extent-.04f)) || g.chance(.22f)){
                float d=g.range(.199f,.352f);
                laid(g,room,T,{(l+r)*.5f,cap+d*.5f,z},{r-l,d,.496f},Hewn);
                cap+=d;
            }
            laid(g,room,T,{(l+r)*.5f,cap+.103f,z},{r-l,.206f,.561f},Worn,1.09f);
        });
    }
    // A pair of projecting bronze eyes on masonry pins. Cloth owns
    // the horizontal staff, lashings and moving fabric between them.
    if(flag) {
        if(eyelet==NONE)eyelet=w.s.addMesh("walls.bracket",bracket());
        Mesh brackets;
        Path banner{"banner",{},1.96f};
        for(int s:{-1,1}) {
            V3 seat{.76f*s,h+.36f,-b};
            Mesh block;
            socket(block,g);
            geo::append(brackets,block,translate(seat));
            place("walls.eyes",eyelet,S.f*translate(seat),tint(V3(.80f+.035f*s)));
            V3 attachment=seat-Z*.512f;
            banner.points.push_back(point(S.f,attachment));
            if(survey) {
                V3 p=banner.points.back();
                std::printf("banner %d at (%.4f,%.4f,%.4f)\n",index,p.x,p.y,p.z);
            }
        }
        w.paths.push_back(std::move(banner));
        staticPart("walls.eyes",std::move(brackets),S.f);
    }
    if(index==3) {
        Affine f=S.f*translate({0,h,-b});
        view("eyes-face",f,{4,.6f,-9},{0,.26f,0},34,7);
        view("eyes-oblique",f,{-4,2.6f,-4},{0,.31f,-.22f},30,7);
        view("eyes-join",f,{.22f,.67f,-1.21f},{.76f,.36f,-.21f},36,7);
        view("eyes-detail",f,{1.45f,.51f,-.71f},{.76f,.36f,-.42f},36,7);
        view("shoe-face",f,{1.23f,.46f,-.58f},{.76f,.329f,0},37,7);
        view("shoe-oblique",f,{1.56f,.16f,-.33f},{.76f,.28f,-.246f},33,7);
        view("shoe-join",f,{.42f,.57f,1.20f},{.76f,.32f,.53f},37);
        view("shoe-detail",f,{1.09f,.084f,-.322f},{.772f,.198f,-.084f},33,7);
        view("staff-face",f,{.43f,.74f,-2.76f},{0,.26f,-.37f},35,7);
        view("staff-oblique",f,{-1.35f,.97f,-.96f},{-.72f,.31f,-.32f},40,7);
        view("staff-join",f,{1.032f,.48f,-.76f},{.76f,.35f,-.47f},32,7);
        view("staff-detail",f,{.513f,.458f,-.207f},{.76f,.363f,-.473f},34,7);
        view("cloth-wind",f,{3.97f,.06f,-2.13f},{.32f,-.5f,-.36f},37,7);
    }
}

// Finger hollow in the last board. Along the base of the scoop leave
// the marks of the gouge. The pivot is wedged into a pair of cheeks
// bolted through to individual washers under the board.
Mesh hollow(Rng g,float width,float length) {
    Mesh m;
    float w=width*.5f,h=length*.5f;
    constexpr int N=26,K=42;
    V3 last[N+1],back[N+1],row[N+1],foot[N+1];
    for(int j=0;j<=K;j++) {
        float y=j==0?-h:j==K?h:j==1?-h+.006f:j==K-1?h-.005f:
                j==2?-.439f:j==K-2?.456f:mix(-.198f,.198f,float(j-3)/(K-6));
        for(int i=0;i<=N;i++) {
            float x=i==0?-w:i==N?w:i==1?-w+.006f:i==N-1?w-.006f:
                    mix(-.076f,.076f,float(i-2)/(N-4));
            float d=std::min({h+y,h-y,w+x,w-x});
            float bevel=saturate(1-d/.006f)*g.range(.0037f,.0071f);
            float a=fabsf(x),b=std::max(0.f,fabsf(y)-.078f);
            float r=hypotf(a,b);
            float hollow=.038f*saturate((.069f-r)/.016f);
            float tool=hollow*(.013f*sinf(x*1164+y*12)+.007f*cosf(y*1406-5*x));
            float cut=bevel+g.range(-.00026f,.00026f);
            row[i]={x,y,.032f-cut-hollow+tool};
            foot[i]={x,y,-.032f+cut};
            if(i&&j){
                Tint col=r<.056f?0x9a7560:r<.073f?0xffe5b1:0xceb18b;
                m.quad(last[i-1],last[i],row[i],row[i-1],WOOD,col);
                m.quad(back[i-1],foot[i-1],foot[i],back[i],WOOD,0xd3b487);
            }
            if(i&&!j)m.quad(row[i],row[i-1],foot[i-1],foot[i],WOOD,0xa5825d);
            if(i&&j==K)m.quad(row[i-1],row[i],foot[i],foot[i-1],WOOD,0xa5825d);
            if(j&&!i)m.quad(last[i],row[i],foot[i],back[i],WOOD,0xbc9368);
            if(j&&i==N)m.quad(row[i],last[i],back[i],foot[i],WOOD,0xbc9368);
        }
        std::copy(row,row+N+1,last);std::copy(foot,foot+N+1,back);
    }
    return m;
}

Mesh liftingRing(bool raised) {
    Mesh fixed,grip;
    V3 pin{0,.072f,.016f};
    geo::block(fixed,{0,.076f,-.003f},{.103f,.043f,.008f},BRONZE,.003f,0x946d4c);
    for(int s:{-1,1}){
        V3 p{.042f*s,.072f,.009f};
        geo::block(fixed,p,{.013f,.024f,.027f},BRONZE,.004f);
        geo::post(fixed,pin+X*(.035f*s),pin+X*(.049f*s),.012f,.011f,BRONZE,14,.002f);
        geo::post(fixed,p-Z*.051f,p+Z*.005f,.0035f,.004f,IRON,10);
        geo::post(fixed,p-Z*.045f,p-Z*.04f,.011f,.009f,BRONZE,12,.001f,0xb6865a);
        geo::post(fixed,pin+X*(.049f*s),pin+X*(.053f*s),.006f,.005f,IRON,10,.001f);
    }
    geo::post(fixed,pin-X*.052f,pin+X*.052f,.0045f,.0045f,IRON,12);
    geo::post(grip,-X*.034f,X*.034f,.01f,.01f,BRONZE,16,.002f,0xcd975c);
    std::vector<geo::Knot> arc={{{-.024f,0,0},.007f},{{-.033f,-.033f,0},.006f}};
    for(int i=0;i<=18;++i) {
        float a=i*PI/18;
        arc.push_back({{-.039f*cosf(a),-.096f-.036f*sinf(a),0},.006f+.003f*sinf(a)});
    }
    arc.push_back({{.033f,-.033f,0},.006f});
    arc.push_back({{.024f,0,0},.007f});
    geo::tube(grip,arc,BRONZE,12,0xd6af82);
    geo::append(fixed,grip,translate(pin)*rotX(raised?-1.24f:0.f));
    return fixed;
}

void Yard::ladder(Bastion t,int index){
    Rng g(seed+8274+index);
    float h=t.deck;
    Affine f=t.frame*translate({1.66f-t.across,0,.85f-t.deep});
    Mesh mesh;
    for(int s:{-1,1}){
        float x=.335f*s;
        V3 toe{x,.015f,.952f},head{x,h+.129f,-.106f};
        geo::beam(mesh,toe,head,.082f,.101f,WOOD,.009f,0xb79472);
        geo::block(mesh,toe,{.116f,.052f,.135f},BRONZE,.013f);
        geo::block(mesh,{x,h+.015f,.002f},{.117f,.14f,.26f},IRON,.014f);
        geo::post(mesh,{x,h+.115f,-.079f},{x,h-.185f,-.079f},.019f,.019f,BRONZE,10);
        geo::post(mesh,{x,h+.071f,-.12f},{x,h+.75f,-.112f},.043f,.038f,WOOD,12);
        geo::post(mesh,{x,h+.73f,-.108f},{x,h+.74f,-.305f},.039f,.047f,WOOD,12);
        geo::post(mesh,{x,h+.55f,-.312f},{x,h+.82f,-.312f},.024f,.023f,DARK_WOOD,10);
        for(float k:{-.031f,0.f,.031f}) {
            std::vector<geo::Knot> loop;
            for(int i=0;i<=12;i++){
                float a=TAU*(i%12)/12;
                loop.push_back({{x+.055f*cosf(a),h+.738f+.055f*sinf(a),-.163f+k},.009f});
            }
            geo::tube(mesh,loop,ROPE,6);
        }
    }
    int n=std::round(h/.278f);
    for(int i=1;i<=n;++i) {
        float y=i*h/n-.065f,z=mix(.952f,-.106f,(y-.015f)/(h+.114f));
        geo::post(mesh,{-.419f,y,z},{.419f,y,z},.031f,.03f,WOOD,12,.004f,tint(V3(g.range(.65f,1.f))));
        for(int s:{-1,1}){
            float x=.39f*s;
            geo::post(mesh,{x,y-.051f,z},{x,y+.047f,z},.009f,.012f,DARK_WOOD,7);
        }
    }
    staticPart(stairwell,std::move(mesh),f);
    // Hatch laid back against its bronze pivots in dry weather. A raised
    // curb keeps runoff out. The handles stand outside the lid's sweep.
    Mesh lid,hinges;
    Affine roof=f*translate(Y*h);
    float axis=.629f,barrel=.154f;
    V3 spindle{axis,barrel,0};
    Affine turn=roof*translate(spindle)*rotZ(closed?PI:halfway?PI*.5f:0)*translate(-spindle);
    for(float s:{-1.f,1.f}){
        float x=s*.588f;
        timber(g,stairwell,roof,{x,.081f,-.02f},{x,.081f,1.687f},.102f,.164f,DARK_WOOD);
        for(auto [a,b]:{std::pair{.011f,.193f},std::pair{.352f,1.314f},std::pair{1.476f,1.629f}})
            geo::beam(hinges,{.568f*s,.166f,a},{.568f*s,.166f,b},.046f,.045f,DARK_WOOD,.004f);
    }
    for(float z:{-.054f,1.666f})
        timber(g,stairwell,roof,{-.539f,.081f,z},{.539f,.081f,z},.107f,.164f,DARK_WOOD);
    float centres[6];
    float first=.038f;
    for(int j=0;j<6;++j) {
        float end=.038f+(j+1)*.206f+(j==5?0:g.range(-.019f,.019f));
        float x=centres[j]=axis+(first+end)*.5f;
        float w=(end-first-.002f)/.234f;
        float length=g.range(1.747f,1.761f);
        V3 shade=mix({.57f,.51f,.42f},{.93f,.86f,.78f},g.unit());
        Affine frame{X*w,Z*(length/3.5f),-Y*(.064f/.082f),{x,.086f,.829f}};
        auto plank=planks[g.index(planks.size())];
        if(j<5){
            place(stairwell,plank,turn*frame,tint(shade));
            geo::beam(lid,{axis+end,.083f,-.038f},{axis+end,.083f,1.704f},.026f,.012f,DARK_WOOD,.002f);
        } else {
            Affine grip=turn*Affine{X,Z,-Y,frame.p};
            staticPart(stairwell,hollow(g,w*.234f,length),grip);
            staticPart(stairwell,liftingRing(halfway),grip);
            if(index==6){
                view("pull",grip,{.215f,-.22f,.321f},{0,0,.031f},41,7);
                view("pull-join",grip,{.123f,.129f,.169f},{0,.055f,.015f},36,7);
            }
        }
        first=end;
    }
    for(float z:{.272f,1.395f}){
        timber(g,stairwell,turn,{axis+.032f,.038f,z},{axis+1.271f,.038f,z},.128f,.067f,DARK_WOOD);
        for(float x:centres){
            float off=z+g.range(-.016f,.016f);
            geo::post(lid,{x,.001f,off},{x,.122f,off},.012f,.014f,BRONZE,10,.003f);
            geo::post(lid,{x,.003f,off},{x,-.002f,off},.019f,.017f,BRONZE,10,.001f,0xcba469);
        }
        geo::post(hinges,{axis,barrel,z-.109f},{axis,barrel,z+.109f},.016f,.016f,BRONZE,14);
        for(float s:{-1.f,1.f}){
            geo::block(hinges,{.593f,.122f,z+.097f*s},{.105f,.103f,.035f},BRONZE,.006f);
            geo::post(hinges,{axis,barrel,z+.08f*s},{axis,barrel,z+.121f*s},.028f,.026f,BRONZE,10);
        }
        geo::post(lid,{axis,barrel,z-.064f},{axis,barrel,z+.064f},.029f,.029f,BRONZE,16,.004f);
        geo::block(lid,{axis+.274f,.129f,z},{.55f,.026f,.087f},BRONZE,.007f);
        geo::block(lid,{axis+1.198f,.129f,z},{.145f,.026f,.084f},BRONZE,.007f,0xc9a871);
        for(float x:{axis+.13f,axis+.48f,axis+1.221f})
            geo::post(lid,{x,.019f,z},{x,.144f,z},.012f,.011f,IRON,8);
    }
    // The two bearing strips land on the curb when the lid is down.
    for(float z:{-.018f,1.672f})
        timber(g,stairwell,turn,{axis+.086f,.129f,z},{axis+1.244f,.129f,z},.045f,.031f,DARK_WOOD);
    staticPart(stairwell,std::move(lid),turn);
    staticPart(stairwell,std::move(hinges),roof);
    if(index==6) {
        view("ledge",roof,{1.108f,.526f,1.698f},{.633f,.173f,1.362f},36,7);
        view("bearing",roof,{.699f,.275f,.823f},{.588f,.154f,1.228f},32,7);
        view("lower",roof,{-.231f,-.491f,.578f},{.103f,.141f,.984f},47);
        view("lid",roof,{1.81f,2.62f,3.24f},{.466f,.17f,.79f},33,7);
        view("pin",roof,{.979f,.329f,2.228f},{.633f,0,2.018f},28,7);
        view("knuckle",roof,{.081f,.508f,1.819f},{.634f,.119f,1.348f},31,7);
        view("soffit",roof,{.104f,-.544f,1.333f},{.41f,.147f,.925f},49);
        view("wedge",roof,{.116f,.533f,2.31f},{.633f,0,2.018f},33,7);
        view("deck-face",t.frame,{1.24f,h+6.8f,-2.21f},{0,h-.16f,0},54,7);
        view("deck-oblique",f,{2.75f,h+1.09f,2.67f},{.12f,h+.01f,.54f},38,7);
        view("deck-join",f,{1.31f,h-.93f,.46f},{.535f,h-.125f,1.613f},46);
        view("deck-detail",f,{.16f,h+.49f,2.42f},{.625f,h,2.14f},33,7);
        view("gallery-face",t.frame,{-.74f,9.8f,5.22f},{0,h-.44f,0},53,7);
        view("gallery-oblique",t.frame,{1.9f,1.44f,2.01f},{-1.3f,1.32f,-1.1f},57);
        view("gallery-join",f,{1.53f,1.73f,1.53f},{.52f,h-.341f,.1f},43);
        view("gallery-detail",f,{1.19f,h+1.3f,1.43f},{.45f,h-.05f,.65f},44,7);
        view("hatch-face",f,{.88f,1.44f,3.81f},{0,h*.448f,.49f},62);
        view("hatch-oblique",f,{1.89f,h+2.95f,3.33f},{.51f,h-.17f,.67f},41);
        view("hatch-join",f,{1.02f,h+.71f,.85f},{.335f,h+.024f,.074f},36);
        view("hatch-detail",f,{1.19f,1.55f,1.03f},{.38f,1.34f,.64f},33);
    }
}

// Each stile bears in a bronze shoe in a slotted pavement block. Sample
// the actual leaf sweep, particularly the uphill leaf of the east gate.
// The quay pair open seawards across the flat apron, away from the stair.
void Yard::leaves(Affine f,int index,float opening,float height,float pivotZ){
    Rng g(seed+998*index);
    bool sea=index==2;
    float width=opening-.324f;
    float hinge=height-.08f;
    bool east=index==1;
    Affine local=inverse(f);
    // Worn transverse sill on the outer side of the crossing. The lane
    // keeps its original grade through the middle of the opening. The
    // grooves are shallow, matched to the cart tracks on the approach.
    auto crest=[&](float x,float z){
        float shoulder=saturate((fabsf(x)-1.331f)*2.93f);
        float d=fabsf(z-pivotZ);
        float tread=saturate((.255f-d)/.169f);
        float track=saturate(1-fabsf(fabsf(x)-.71f)*9);
        return (.022f+.019f*shoulder-.008f*track)*tread;
    };
    if(east){
        Mesh sill;
        Rng wear(seed+184761);
        float joints[]={-1.816f,-1.135f,-.298f,.368f,1.214f,1.817f};
        for(int i=0;i<5;++i) {
            std::vector<V3> surface;
            for(int row=0;row<=18;++row)for(int j=0;j<=28;++j){
                float x=mix(joints[i]+.002f,joints[i+1]-.002f,j/28.f);
                float z=pivotZ+(.5f-row/18.f)*.54f;
                float y=bed(point(f,{x,0,z}))-f.p.y+crest(x,z);
                float edge=(j==0||j==28||row==0||row==18)?wear.range(.007f,.016f):0;
                y-=edge+.002f*wear.unit();
                surface.push_back({x,y,z});
            }
            geo::sheet(sill,29,19,surface,.192f,LIMESTONE,tint(V3(.59f+.22f*wear.unit())));
        }
        staticPart(gates,std::move(sill),f);
        view("saddle",f,{1.149f,.397f,pivotZ-.953f},{.118f,.067f,pivotZ},35);
        view("saddle-heel",f,{-1.183f,.552f,pivotZ+1.144f},{-1.79f,.193f,pivotZ},31);
    }
    for(int side:{-1,1}){
        V3 at{side*width,0,pivotZ};
        auto level=[&](V3 p){return sea?0.f:bed(p)-f.p.y;};
        float foot=level(point(f,at));
        auto crossing=[&](V3 p){
            float y=level(p);
            if(!east)return y;
            V3 q=point(local,p);
            // Bound the crown above its worn vertices. Include the
            // projection of the bronze plinth at the edge of the swing.
            y+=crest(q.x,q.z)+.002f;
            if(fabsf(q.x-at.x)<.336f && fabsf(q.z-at.z)<.38f)
                y=std::max(y,foot+.052f);
            return y;
        };
        // A vertical high pivot would hold its meeting stile clear of
        // the ground by the full crossfall. Set that pivot perpendicular
        // to the fall. Opening now raises the outer end of the leaf.
        float pitch=east?std::max(0.f,(foot-level(point(f,Z*pivotZ)))/width+.006f):0;
        Affine axis=translate(Y*foot)*rotZ(-atanf(pitch))*translate(-Y*foot);
        auto rotate=[&](float a){
            return f*Affine{X*(-side),Y,Z,at}*axis*rotY(-a)*inverse(axis);
        };
        Affine folded=rotate(closed?0:halfway?PI/4:PI/2);
        float high=foot;
        for(int k=0;k<=24;++k)for(int j=0;j<=12;++j)for(int u:{-1,1}) {
            V3 p=point(rotate(k*PI/48),{float(j)*width/12,0,u*.10f});
            high=std::max(high,level(p));
        }
        float base=east?foot+.124f:high+.112f;
        Mesh fix;
        // Scour at the foot and a worn annulus where the shoe has
        // turned. A dry, level middle bears the bronze sole.
        Mesh block=stone(Worn,g.next());
        for(auto& t:block.tris) {
            auto plane=[&](V3 p) {
                if(p.y>.42f && fabsf(p.x)<.379f && fabsf(p.z)<.335f)p.y=.5f;
                return p*V3{.634f,.332f,.73f}+Y*(foot-.117f);
            };
            V3 c=t.a+(t.e1+t.e2)/3;
            float ring=saturate((.49f-length(c*V3{1,0,1})) * 3);
            float water=std::max(ring,saturate((.41f-c.y)*5.f));
            fix.tri(plane(t.a),plane(t.a+t.e1),plane(t.a+t.e2),LIMESTONE,
                tint(mix({.683f,.604f,.54f},{.28f,.281f,.225f},water)));
        }
        for(int s:{-1,1}){
            float y=s<0?foot+.048f:height;
            float x=(y-foot)*pitch;
            geo::block(fix,{x,y-.01f*s,0},{.368f,.027f,.393f},BRONZE,.008f);
            for(int i:{-1,1})for(int j:{-1,1}){
                V3 p{x+.153f*i,y-.025f*s,.158f*j};
                geo::post(fix,p,p+Y*(s*.135f),.012f,.011f,IRON,8,.002f);
                geo::ellipsoid(fix,p,{.019f,.01f,.019f},BRONZE,8,5);
            }
        }
        Mesh seats;
        geo::lathe(seats,{0,foot,0},{{.067f,.141f},{.079f,.141f},{.088f,.113f},{.098f,.111f},
                {.099f,.078f},{.055f,.078f},{.055f,.141f},{.067f,.141f}},BRONZE,20);
        float top=height+(height-foot)*(sqrtf(1+pitch*pitch)-1);
        geo::lathe(seats,{0,top,0},{{-.073f,.118f},{-.046f,.123f},{-.023f,.138f},
                {-.023f,.079f},{-.073f,.079f},{-.073f,.118f}},BRONZE,20);
        geo::append(fix,seats,axis);
        staticPart(doors,std::move(fix),f*translate(at));
        Mesh m;
        geo::post(m,{0,foot+.061f,0},{0,height+.042f,0},.075f,.074f,BRONZE,32,.006f);
        geo::lathe(m,{0,foot,0},{{.098f,.099f},{.103f,.106f},{.118f,.109f},
                   {.123f,.102f},{.123f,.074f},{.098f,.074f},{.098f,.099f}},BRONZE,32,0xedc68b);
        geo::post(m,{0,base,0},{0,hinge,0},.124f,.11f,DARK_WOOD,16,.009f);
        for(float y:{base+.06f,hinge-.06f})
            geo::lathe(m,{0,y,0},{{-.052f,.12f},{-.044f,.131f},{.045f,.131f},
                {.05f,.125f},{.05f,.109f},{-.052f,.109f},{-.052f,.12f}},BRONZE,20);
        if(base>foot+.12f)
            geo::post(m,{0,foot+.11f,0},{0,base+.027f,0},.102f,.105f,BRONZE,24);
        if(pitch>0){
            Mesh shaft;
            geo::append(shaft,m,axis);
            staticPart(doors,std::move(shaft),folded);
            m=Mesh{};
        }
        float end=width-(east?.0045f:.009f);
        float jamb=end-.209f;
        float least=1e4f,heel=1e4f,toe=0;
        auto cut=[&](float x,float d){
            float y=-1e5f;
            for(int k=0;k<=96;++k) {
                auto pose=rotate(k*PI/192);
                for(float u:{-.5f,0.f,.5f}) {
                    V3 p=point(pose,{x,0,u*d});
                    y=std::max(y,(crossing(p)-p.y+f.p.y+.017f)/pose.y.y);
                }
            }
            // Relieve the heel above the corner of the stone shoe.
            float meeting=level(point(f,Z*pivotZ))+.045f;
            // Clear the diagonal of the rectangular shoe as the heel
            // crosses the corner. Its furthest point is 508 mm out.
            return std::max({y,foot+.118f-.277f*std::max(0.f,x-.143f),
                             foot+.081f-.404f*std::max(0.f,x-.526f),
                             meeting-.27f*(end-x)});
        };
        auto upright=[&](float l,float r,float low,float d,Tint colour){
            float left=east?cut(l,d):low,right=east?cut(r,d):low;
            if(east){
                // The approach is convex under some boards. Transfer
                // the greatest intermediate rise to the dressed arris.
                float lift=0;
                for(int i=1;i<13;++i){
                    float t=i/13.f;
                    lift=std::max(lift,cut(mix(l,r,t),d)-mix(left,right,t));
                }
                left+=lift;
                if(r<end)right+=lift;
            }
            low=.5f*(left+right);
            if(r==end)toe=right;
            auto stock=dress(g.next(),r-l,hinge-low,d,WOOD);
            if(east){
                auto trim=[&](V3 v) {
                    float x=(l+r)*.5f+v.x;
                    float u=v.y/(hinge-low)+.5f;
                    v.y+=mix((right-left)*v.x/(r-l),-pitch*x,u);
                    return v;
                };
                for(auto& t:stock.tris){
                    V3 a=trim(t.a),b=trim(t.a+t.e1),c=trim(t.a+t.e2);
                    t.a=a;t.e1=b-a;t.e2=c-a;
                }
            }
            geo::append(m,stock,translate({(l+r)*.5f,(low+hinge)*.5f,0}),WOOD,colour);
            if(survey) {
                // Lower bound of this particular board, including checks
                // and tool damage. Sweep its full rectangular footprint.
                float err=0;
                for(auto& tri:stock.tris)for(V3 v:{tri.a,tri.a+tri.e1,tri.a+tri.e2}) {
                    float h=v.y+(low+hinge)*.5f;
                    err=std::min(err,h-low-(right-left)*v.x/(r-l));
                    heel=std::min(heel,h);
                }
                for(int k=0;k<=72;k++) {
                    auto pose=rotate(PI*k/144);
                    for(int j=0;j<=10;j++)for(float u:{-.5f,0.f,.5f}) {
                        float y=mix(left,right,j*.1f)+err;
                        float x=mix(l,r,j*.1f);
                        x+=pitch*(y-foot)*saturate(1-x/1.16f);
                        V3 q=point(pose,{x,y,u*d});
                        least=std::min(least,q.y-f.p.y-crossing(q));
                    }
                }
            }
        };
        upright(jamb,end,base,.158f,0xdec599);
        course(g,.074f,jamb,.251f,[&](float l,float r,int i) {
            float low=base+g.range(-.011f,.011f);
            Tint c=tint(V3{1,.89f,.77f}*g.range(.58f,1.f));
            upright(l+.002f,r-.002f,low,.119f+(i%3-1)*.003f,c);
        });
        float inward=sea?-1:1;
        if(east && side==1){
            // Cover the meeting gap on the weather side. The bar leaf
            // swings in first. Relieve the back behind the strap toes.
            float bottom=toe+.001f,cap=hinge-.177f;
            auto cover=dress(g.next(),.103f,cap-bottom,.052f,DARK_WOOD,true);
            geo::append(m,cover,translate({end-.006f,.5f*(cap+bottom),-.105f}));
            for(float y:{.39f,1.43f,2.38f,3.16f,4.01f}){
                V3 p{end-.032f,y,-.13f};
                geo::post(m,p-Z*.004f,p+Z*.207f,.008f,.007f,IRON,9,.001f);
                geo::post(m,p-Z*.012f,p,.017f,.019f,BRONZE,10,.002f,0xb8966d);
            }
        }
        float crossbars[]={east?.50f:base+.275f,1.43f,height*.668f,hinge-.29f};
        auto spar=[&](V3 a,V3 b,float w,float h,Mat mat,bool rub=false) {
            V3 y=normalize(b-a);
            float pitch=y.y>.01f?y.x/y.y:0;
            Mesh plank=dress(g.next(),w,length(b-a),h,mat,rub,pitch);
            Affine span{Z,y,cross(Z,y),(a+b)*.5f};
            V3 shade=rub?V3{1,.91f,.76f}:V3{1,.944f,.9f}*g.range(.68f,.995f);
            geo::append(m,plank,span,mat,tint(shade));
        };
        for(int j=0;j<4;++j) {
            float y=crossbars[j];
            spar({.039f,y,inward*.107f},{end-.024f,y,inward*.107f},.115f,.201f,DARK_WOOD);
            if(j<3) {
                // Rake the ends of the braces onto the ledges of the
                // rails, low end against the heel of the pivot stile.
                float thick=g.range(.118f,.163f);
                float shift=!j?(sea?.358f:.294f):.227f;
                V3 a{shift,y+.10f,inward*.099f};
                V3 b{end-shift,crossbars[j+1]-.1f,inward*.099f};
                spar(a,b,.094f,thick,WOOD);
                for(float t:{.108f,.509f,.892f}){
                    V3 p=mix(a,b,t); p.z=0;
                    geo::post(m,p-Z*(inward*.071f),p+Z*(inward*.16f),.015f,.019f,DARK_WOOD,12,.003f);
                    geo::post(m,p+Z*(inward*.141f),p+Z*(inward*.153f),.031f,.03f,BRONZE,14,.003f,0x9e774c);
                }
            }
            float steel=-inward*.073f;
            float span=end-g.range(.32f,.68f);
            geo::block(m,{span*.5f,y,steel},{span,.076f,.035f},BRONZE,.009f,0xa6a77c);
            geo::block(m,{end-.16f,y,steel},{.281f,.083f,.035f},BRONZE,.009f);
            for(float u:{span,end-.291f}){
                Tint metal=!east?WHITE:j==0?0x826145:j==1?0xb4a783:0x8d8367;
                geo::post(m,{u,y,steel},{u,y,-inward*.105f},.066f,.059f,BRONZE,16,.006f,metal);
                geo::ellipsoid(m,{u,y,-inward*.104f},{.034f,.033f,.018f},BRONZE,10,6,
                               east?(u==span?0xd3ac7f:0xb39566):WHITE);
            }
            for(float x=.174f;x<span;x+=.363f) {
                float head=j==1?.166f:.174f;
                geo::post(m,{x,y,inward*head},{x,y,-inward*.098f},.013f,.014f,IRON,10,.002f);
                geo::post(m,{x,y,inward*.16f},{x,y,inward*(head-.002f)},.026f,.023f,BRONZE,12,.002f,0x8b6b4a);
                geo::ellipsoid(m,{x,y,-inward*.099f},{.023f,.023f,.014f},BRONZE,10,5);
            }
        }
        if(pitch>0){
            // Taper the heel boards and the rail ends into the leaning
            // post. Keep the meeting edge and both staples plumb.
            auto fit=[&](V3 v){
                v.x+=pitch*(v.y-foot)*saturate(1-v.x/1.16f);
                return v;
            };
            for(auto& t:m.tris) {
                V3 a=fit(t.a),b=fit(t.a+t.e1),c=fit(t.a+t.e2);
                t.a=a;t.e1=b-a;t.e2=c-a;
            }
        }
        // Ring pull suspended from a turned escutcheon at hand height.
        float handle=end-.322f;
        V3 centre{handle,1.064f,-inward*.115f};
        geo::post(m,centre+Z*(inward*.064f),centre+Z*(inward*.038f),.118f,.104f,BRONZE,24,.006f,
                  east?(side==1?0x937959:0x748366):WHITE);
        geo::post(m,centre+Z*(inward*.041f),centre-Z*(inward*.041f),.027f,.021f,BRONZE,14);
        geo::ellipsoid(m,centre-Z*(inward*.047f),{.039f,.04f,.024f},BRONZE,14,8);
        std::vector<geo::Knot> loop;
        for(int i=0;i<=28;++i) {
            float k=TAU*(i%28)/28;
            loop.push_back({centre+V3{.109f*sinf(k),.114f*cosf(k)-.071f,0},.016f});
        }
        geo::tube(m,loop,BRONZE,9,east?0xd1ba88:WHITE);
        // Recessed twin staples and sliding wooden bolt at breast height.
        for(float u:{end-.155f,end-.697f}) {
            for(float s:{-1.f,1.f}) {
                float y=1.43f+s*.073f;
                geo::block(m,{u,y,inward*.208f},{.064f,.026f,.128f},BRONZE,.007f,0xca9e62);
                geo::post(m,{u,y,inward*.279f},{u,y,inward*.048f},.013f,.012f,IRON,12,.002f);
                geo::post(m,{u,y,inward*.153f},{u,y,inward*.178f},.032f,.023f,BRONZE,14,.004f,0xa99462);
                geo::post(m,{u,y,inward*.255f},{u,y,inward*.276f},.024f,.022f,BRONZE,14,.004f,0xedd39a);
            }
            geo::block(m,{u,1.43f,inward*.264f},{.058f,.173f,.017f},BRONZE,.006f,0xc6985d);
            // A shoe across the rail takes the underside of the bar.
            geo::block(m,{u,1.369f,inward*.213f},{.075f,.014f,.092f},BRONZE,.004f);
        }
        if(side==-1){
            // In the shut fit test the handle travels with the timber.
            // The far end runs through both staples on the opposite leaf.
            float x=end+(closed?.819f:0);
            float z=inward*.211f;
            spar({x-1.73f,1.429f,z},{x-.043f,1.429f,z},.082f,.106f,WOOD,true);
            V3 grip{x-1.65f,1.429f,z};
            geo::lathe(m,grip,{{-.104f,.014f},{-.098f,.021f},{-.071f,.022f},{-.066f,.026f},
                               {-.058f,.022f},{.059f,.024f},{.067f,.029f},{.076f,.031f},
                               {.089f,.026f},{.144f,.022f},{.171f,.03f},{.182f,.027f},
                               {.19f,.018f}},DARK_WOOD,18,0xf6c389);
            for(int s:{-1,1})geo::post(m,grip+Y*(s*.047f),grip+Y*(s*.063f),
                .037f,.034f,BRONZE,18,.003f,0xcb9962);
            V3 key=grip-Y*.081f;
            geo::post(m,key-X*.048f,key+X*.053f,.008f,.006f,IRON,10,.001f);
            geo::ellipsoid(m,key-X*.048f,{.006f,.011f,.012f},BRONZE,10,6);
            // Upset lip to stop the handle at full travel.
            geo::block(m,{end-.758f,1.358f,z},{.039f,.036f,.111f},BRONZE,.008f);
        }
        if(side==1) {
            std::string name=index==0?"west":index==1?"east":"quay";
            view(name+"-second",folded,{.745f,foot+.77f,-.996f},{.123f,foot+.168f,0},44,1);
            view(name+"-opposite",folded,{end*.21f,2.23f,-(sea?4.54f:3.33f)},
                {end*.48f,hinge*.497f,0},70,1);
        }
        staticPart(doors,std::move(m),folded);
        if(survey)std::printf("gate %d side %d pivot %.4f stile %.4f board_min %.4f "
                "sweep_clearance %.4f bar %.4f toe %.4f pitch %.5f\n",index,side,
                f.p.y+foot,f.p.y+base,f.p.y+heel,least,f.p.y+1.429f,f.p.y+toe,pitch);
        if(east && side==-1){
            view("swing",f,{.07f,2.25f,4.74f},{0,2.11f,pivotZ},54);
            view("overlap",f,{.407f,1.89f,pivotZ-1.069f},{0,1.302f,pivotZ},35);
            view("toe",f,{.12f,.58f,pivotZ+1.11f},{0,.116f,pivotZ},33);
            view("grade",f,{-.45f,.52f,2.98f},{0,.23f,pivotZ},43);
            view("rake",f,{-.12f,3.58f,1.27f},{-1.62f,4.22f,pivotZ},31);
        }
        if(index==0 && side==-1) {
            view("leaves-face",folded,{1.46f,2.26f,-3.41f},{.92f,2.24f,0},74);
            view("leaves-oblique",folded,{3.85f,1.39f,-1.47f},{.7f,1.86f,0},72);
            view("leaves-join",folded,{.65f,.62f,-1.01f},{0,.175f,0},36);
            view("leaves-detail",folded,{handle-.25f,1.13f,-1.11f},{handle,1.14f,0},42);
        }
        if(side==-1){
            std::string name=index==0?"west":index==1?"east":"quay";
            float direction=closed?inward:-1.f;
            view(name+"-bar",folded,{end*.7f,2.28f,direction*(sea?4.66f:3.31f)},
                {end*.51f,hinge*.496f,0},70,sea || index==0?1:7);
            view(name+"-rail",folded,{end-.53f,2.07f,direction*1.72f},
                {end-.439f,1.242f,direction*.114f},45,sea || index==0?1:7);
            view(name+"-brace",folded,{.51f,1.74f,direction*.844f},{.292f,1.56f,direction*.124f},36,sea?1:7);
            view(name+"-sill",folded,{.68f,foot+.64f,-.97f},{.17f,foot+.187f,0},42,1);
            view(name+"-shut",f,{0,2.33f,sea?-4.86f:4.56f},
                {0,2.f,pivotZ},sea?60:55,sea?1:7);
            view(name+"-lock",f,{1,1.92f,pivotZ+inward*1.34f},
                {0,1.42f,pivotZ+inward*.19f},30,sea?1:7);
        }
        if(index==1 && side==1) {
            view("bearings-face",folded,{1.41f,2.41f,-2.84f},{.01f,2.17f,0},79);
            view("bearings-oblique",folded,{.82f,foot+.72f,-.86f},{0,foot+.16f,0},40);
            view("bearings-join",folded,{.63f,hinge-.62f,-1.02f},{0,hinge,0},33);
            view("bearings-detail",folded,{.24f,foot+.39f,-.49f},{0,foot+.14f,0},33);
        }
        if(sea && side==-1) {
            view("latch-face",folded,{1.74f,1.47f,-2.6f},{end-1,1.43f,0},38);
            view("latch-oblique",folded,{end+.73f,1.69f,-.89f},{end-.74f,1.43f,0},41);
            view("latch-join",folded,{end-.45f,1.99f,-.91f},{end-.141f,1.43f,-.18f},31);
            view("latch-detail",folded,{end-1.94f,1.83f,-.75f},{end-1.61f,1.43f,-.23f},36);
        }
    }
}

void Yard::gate(Affine f,int index) {
    Rng g(seed+138*index);
    bool sea=index==2;
    Tag tag=sea?market:gates;
    float opening=sea?3.69f:2.39f;
    float outer=sea?5.36f:3.19f;
    float top=sea?5.54f:31*rise-.761f;
    float depth=sea?1.55f:half,pivotZ=sea?.695f:-.626f;
    Span S{f};
    if(sea) {
        w.occupy(-16,133.7f,-4,140.3f);
    } else {
        // Keep the 3.2 m road continuous. The sockets sit either side.
        float x=f.p.x;
        w.occupy(x-6,45.71f,x+6,50.29f);
        Path lane{"lane",{},3.2f};
        for(int j=0;j<=24;++j) {
            V3 p=site(x+signNZ(f.z.x)*(j-12)*.5f,48);
            if(survey && j%12==0)std::printf("lane %d (%.4f %.4f %.4f)\n",index,p.x,p.y,p.z);
            lane.points.push_back(p);
        }
        w.paths.push_back(std::move(lane));
        // Carry loose road metal to the back of the kerb on the
        // housing ramp. End each wash below the bank at both ends.
        Rng chip(seed+9234+index);
        float start=x+(index?-6:6),end=index?187:-191;
        float camber=ground(start,49.25f)-17.5f;
        for(int s:{-1,1}){
            Mesh edge;
            // Use the same camber as the upper road. The undercourse
            // crosses the shadow beneath the first projecting flags
            // and dies out where the bank meets the original ground.
            Rng block(seed+13777+index*21+s);
            course(block,.068f,1.f,.086f,[&](float a,float b,int){
                float t=.5f*(a+b),xx=mix(start,end,t);
                float z=48+s*1.634f;
                float roof=17.5f+.34f*t+s*camber*(1-t)*1.61f/1.25f-.036f;
                float y=ground(xx,z)-.053f;
                if(roof-y<.064f)return;
                Affine seat{X+Y*((.34f-s*camber*1.61f/1.25f)/(end-start)),Y-Z*(s*.18f),Z,
                             {xx,.5f*(roof+y),z}};
                float width=fabsf(end-start)*(b-a);
                V3 scale0{width+.007f,roof-y,.366f};
                place(gates,rag[block.index(82)],seat*scale(scale0),0xe5ccb0,CRAG);
                for(int j=0;j<4;++j){
                    V3 p=seat.p+X*block.range(-.33f*width,.33f*width)+Z*(.158f*s);
                    p.y=roof-block.range(.03f,.094f);
                    place(gates,chips[block.index(chips.size())],translate(p)*
                        rotY(block.range(-.48f,.47f))*scale({width*.47f,.084f,.208f}),0xc8b79d);
                }
            });
            V3 row[17],last[17];
            for(int i=0;i<=92;++i){
                float t=i/92.f;
                float xx=mix(start,end,t);
                float spread=.762f+.181f*sinf(27*t+s)+.174f*cosf(11*t-2*s);
                float erosion=.102f+.028f*cosf(52*t)+chip.range(-.021f,.018f);
                for(int j=0;j<=16;++j){
                    float u=j/16.f;
                    float d=1.611f+spread*u;
                    float zz=48+d*s;
                    float y=ground(xx,zz);
                    float kerb=17.5f+.34f*t+s*camber*(1-t)*d/1.25f;
                    float bank=mix(kerb,y,saturate((d-1.478f)*1.03f));
                    float ridge=erosion*sinf(PI*u)*saturate(18*std::min(t,1-t));
                    float lift=ridge-.026f+chip.range(-.019f,.013f);
                    V3 p{xx,std::max(y,bank)+lift,zz};row[j]=p;
                    if(i&&j){
                        if((s<0)==(index==0))edge.quad(last[j-1],row[j-1],p,last[j],SOIL,0xd6c1a9);
                        else edge.quad(last[j-1],last[j],p,row[j-1],SOIL,0xd6c1a9);
                    }
                    if(lift>.014f && chip.chance(.216f)){
                        float r=chip.range(.017f,.068f)*(chip.chance(.13f)?1.93f:1.f);
                        float tilt=(y-kerb)*s*1.02f;
                        Affine a{X,Y,Z+Y*tilt,p-Y*(r*.082f)};
                        V3 col=mix({.294f,.212f,.137f},{.669f,.529f,.397f},chip.unit());
                        place(gates,chips[chip.index(chips.size())],
                            a*rotY(chip.range(-1.4f,1.4f))*scale({r,.464f*r,.764f*r}),tint(col));
                    }
                }
                std::copy(row,row+17,last);
            }
            staticPart(gates,std::move(edge),{});
        }
    }
    float width=outer-opening,mid=(outer+opening)*.5f;
    for(int s:{-1,1}){
        Span pier{f*translate({s*mid,0,0})*rotY(PI/2)};
        int n=sea?12:10;
        for(int j=-2;j<n;++j){
            float y0=j*top/n,y1=(j+1)*top/n;
            float foot=j<=0?.073f:j>=n-1?.096f:0;
            if(j%2==0 && sea) {
                for(int k:{-1,1})
                    row(g,tag,pier,-depth-foot,depth+foot,y0,y1,k*width*.25f,width*.5f+foot,Quoin,1.26f);
            } else row(g,tag,pier,-depth-foot,depth+foot,y0,y1,0,width+foot,Quoin,1.06f);
            // Door stop receives the shoulder of the closed leaf.
            if(j>=0)
                laid(g,tag,S,{s*(opening-.201f),(y0+y1)*.5f,pivotZ-(sea?.361f:.313f)},
                    {.489f,y1-y0,.345f},Quoin);
        }
        if(sea){
            for(int k:{-1,1}) {
                laid(g,tag,S,{s*mid,top-.431f,k*(depth+.038f)},{width+.091f,.162f,.163f},Quoin);
                laid(g,tag,S,{s*mid,top-.124f,k*(depth+.061f)},{width+.16f,.243f,.189f},Quoin);
            }
        }
    }
    int count=sea?7:8;
    float h=sea?.584f:.513f;
    for(int j=0;j<count;++j) {
        float z=(2*j+1)*depth/count-depth;
        timber(g,tag,f,{-outer,top+h*.5f,z},{outer,top+h*.5f,z},2*depth/count,h,j%3==0?DARK_WOOD:WOOD);
    }
    Mesh ties;
    for(float sign:{-1.f,1.f})for(float k:{-1.f,1.f}) {
        float x=sign*mid,z=k*(depth+.013f);
        geo::block(ties,{x,top+h*.5f,z},{.128f,h+.012f,.04f},BRONZE,.006f);
        for(float u:{.127f,h-.127f})
            geo::post(ties,{x,top+u,z-.142f*k},{x,top+u,z+.045f*k},.016f,.025f,BRONZE,12);
        geo::block(ties,{x,top+h-.006f,z-.416f*k},{.128f,.03f,.85f},BRONZE,.005f);
    }
    staticPart(tag,std::move(ties),f);
    if(sea) {
        arch::Roof roof;
        roof.length=2*outer;roof.depth=2*depth;roof.pitch=.253f;
        roof.overhang=.38f;roof.verge=.34f;
        roof.gable=OCHRE;roof.seed=seed+9158;roof.tile=0xe6d9c4;roof.timber=0xc8a27c;
        kit.roof(f*translate({0,top+h,0}),"walls.quay.roof",roof);
        if(top-.25f*2.3f-.175f<4.5f || 2*(opening-.324f-.279f)<6)
            throw std::logic_error("walls: quay gate clearance");
    } else {
        for(int s:{-1,1}) {
            float z=s*.25f*depth;
            for(int j=0;j<2;++j)
                row(g,gates,S,-outer,outer,top+h,31*rise,z+j*s*depth*.5f,depth*.5f,Tread,1.14f);
            float d=s<0?.66f:.424f;
            z=s*(half-d*.5f);
            float y=31*rise;
            row(g,gates,S,-outer,outer,y,y+.31f,z,d,Hewn,1.16f);
            row(g,gates,S,-outer,outer,y+.31f,y+.58f,z,d,Hewn,.911f);
            course(g,-outer,outer,.89f,[&](float l,float r,int j){
                bool high=s<0 && j%2==0;
                if(high)laid(g,gates,S,{(l+r)*.5f,y+.775f,z},{r-l,.39f,d},Quoin);
                laid(g,gates,S,{(l+r)*.5f,y+(high?1.069f:.679f),z},{r-l,.198f,d+.056f},Worn);
            });
        }
    }
    leaves(f,index,opening,top,pivotZ);
    auto panel=[&](Tag role,V3 eye,V3 aim,float vfov){
        view(std::string(sea?"quay":index==0?"west":"east")+"-"+std::string(role),f,eye,aim,vfov,index==0?7:1);
    };
    if(sea) {
        panel("face",{.06f,2.4f,16},{0,3.32f,.04f},35);
        panel("oblique",{-9.77f,7.74f,12.75f},{0,3.68f,0},37);
        panel("join",{2.16f,1.76f,-4.41f},{3.95f,.51f,-.537f},36);
        panel("detail",{6.14f,4.29f,4.72f},{4.72f,5.58f,1.3f},34);
        view("roof-face",f,{13.22f,7.8f,.63f},{4.67f,6.52f,0},31);
        view("roof-oblique",f,{-8.41f,10.35f,8.18f},{-.55f,6.41f,0},31);
        view("roof-join",f,{2.34f,4.87f,-4.54f},{3.68f,6.16f,-1.51f},31);
        view("roof-detail",f,{5.7f,7.25f,3.69f},{5.27f,6.35f,1.69f},31);
    } else {
        panel("face",{.26f,2.16f,-25.51f},{0,4.32f,0},34);
        panel("oblique",{12.26f,11.56f,-16.11f},{0,3.75f,-.86f},44);
        panel("join",{.26f,1.56f,5.87f},{.19f,.67f,-1.32f},38);
        panel("detail",{-.39f,2.39f,-4.58f},{2.19f,4.33f,-1.38f},38);
    }
}

void Yard::make(){
    constexpr V3 p[]={{-194,0,142},{-211,0,-82},{-128,0,-157},{135,0,-163},{209,0,-95},{190,0,142}};
    std::array<V3,25> node;
    auto parallel=[&](int i,float z){return mix(p[i],p[i+1],(z-p[i].z)/(p[i+1].z-p[i].z));};
    auto meridian=[&](int i,float x){return mix(p[i],p[i+1],(x-p[i].x)/(p[i+1].x-p[i].x));};
    V3 west=parallel(0,48),east=parallel(4,48);
    V3 left=normalize(p[1]-p[0]),right=normalize(p[5]-p[4]);
    node={p[0],parallel(0,94.5f),west-left*6.55f,west+left*6.55f,
          parallel(0,5),parallel(0,-39),p[1],meridian(1,-187),meridian(1,-157),p[2],
          meridian(2,-83),meridian(2,-36),meridian(2,6),meridian(2,53),meridian(2,98),p[3],
          meridian(3,156),meridian(3,182),p[4],parallel(4,-49),parallel(4,-7),
          east-right*6.55f,east+right*6.55f,parallel(4,95.5f),p[5]};
    std::array<Bastion,25> sites;
    Rng g(seed);
    size_t before=w.s.tris.size();
    for(int i=0;i<=24;++i) {
        V3 a=normalize(node[std::max(1,i)]-node[std::max(0,i-1)]);
        V3 b=normalize(node[std::min(24,i+1)]-node[std::min(23,i)]);
        V3 x=normalize(a+b),z=cross(x,Y);
        bool bend=dot(a,b)<.96f;
        bool wing=i==2 || i==3 || i==21 || i==22;
        float w0=wing?3.36f:bend?3.86f:g.range(3.11f,3.66f);
        float depth=wing?3.56f:bend?3.88f:g.range(3.26f,3.8f);
        float offset=wing?-.45f:bend?.83f:g.range(-.91f,-.53f);
        float opening=w0*dot(b,z)/dot(b,x)-offset+.095f;
        float y=wing?17.5f+31*rise:bed(node[i])+g.range(4.82f,5.56f);
        if(i==16)y=62.66f;
        if(i==6)y=50.26f;
        y=17.5f+rise*std::round((y-17.5f)/rise);
        sites[i]={{x,Y,z,node[i]+z*offset+Y*y},w0,depth,offset,opening,g.range(2.938f,3.261f)};
        if(survey)std::printf("tower %d (%.2f %.2f), walk %.2f, aperture %.2f\n",i,node[i].x,node[i].z,y,opening);
    }
    for(int i=0;i<=24;++i) {
        shell(sites[i],i,i==0,i==24);
        if(i!=2 && i!=21 && i<24)span(sites[i],sites[i+1],i);
    }
    gate({left,Y,cross(left,Y),west+Y*17.5f},0);
    gate({right,Y,cross(right,Y),east+Y*17.5f},1);
    gate(translate({-10,1.5f,136}),2);
    for(int i:{0,215,1296,1440,1583,1656})
        w.s.addCamera("walls-film-"+std::to_string(i),sampleFilm(i));
    w.view("walls-plan-west",{-323,132,10},{-198,23,16},56,7);
    w.view("walls-plan-east",{311,133,18},{193,22,10},61);
    w.view("walls-plan-north",{-9,141,-325},{8,56,-154},53);
    w.view("walls-plan-sea",{0,133,352},{-10,14,27},45);
    w.view("walls-ridge",{-220.9f,74.67f,-121.6f},{-198.5f,51,-93.1f},20,7);
    w.view("walls-rise-west",{-193.49f,18.02f,50.66f},{-192.5f,17.641f,49.62f},37);
    w.view("walls-rise-east",{189.39f,18.139f,50.856f},{188.41f,17.619f,49.697f},33);
    if(survey)std::printf("walls unique %zu plus quarry\n",w.s.tris.size()-before);
}
void build(World& w){Yard(w).make();}
const WorldModule module{"walls",20,build};
} // namespace
} // namespace polis
