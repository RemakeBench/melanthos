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

// Unequal, worn blocks. Each ring carries a different set of chisel
// cuts. Keep a true flat in the middle for the foot or the load.
enum Dress {Rubble, Paver, Tread, Cap};
Mesh dressed(Dress kind,unsigned variant) {
    Mesh m;
    Rng g(seed+3949*kind+variant);
    constexpr int n=32, rows=7;
    V3 ring[rows][n];
    float height[]={-1,-.8f,-.42f,-.17f,-.056f,-.015f,0};
    float taper[]={.072f,.012f,.004f,0,.006f,.021f,.06f};
    float extent=kind==Rubble?1.7f:kind==Tread?1.25f:.9f;
    int bruise=g.index(n);
    for(int i=0;i<n;i++) {
        int j=i%8;
        float edge[]={-.472f,-.384f,-.225f,-.08f,.099f,.238f,.388f,.466f};
        float u=edge[j]+g.range(-.024f,.024f);
        bool corner=j==0||j==7;
        float damage=g.range(.052f,.121f)*std::max(0.f,1-std::min(std::abs(i-bruise),n-std::abs(i-bruise))*.51f);
        float q=(corner?g.range(.009f,.042f):g.range(.001f,.014f))*extent;
        int side=i/8;
        V3 a[]={X,Z,-X,-Z},b[]={-Z,X,Z,-X};
        V3 axis=a[side],face=b[side];
        for(int k=0;k<rows;k++) {
            float r=(taper[k]+(k>2?damage:0)+g.range(-.008f,.008f))*extent;
            float drop=k==6?0:k==5?damage*.37f:k==4?damage*.78f:0;
            float y=height[k]-(drop+(k>0&&k<5?g.range(.001f,.021f):0));
            if(kind==Rubble) y+=g.range(-.038f,.035f);
            if(kind==Tread&&side==2&&k>=3) y-=.042f*(1-4*u*u);
            ring[k][i]=(axis*u+face*(.5f-q))*(1-2*r)+Y*y;
        }
    }
    for(int i=0;i<n;i++) {
        int j=(i+1)%n;
        m.tri(-Y,ring[0][i],ring[0][j],LIMESTONE);
        m.tri(kind==Tread?-Y*.031f:V3{},ring[rows-1][j],ring[rows-1][i],LIMESTONE);
        for(int k=0;k<rows-1;k++) {
            V3 a=ring[k][i],b=ring[k+1][i],c=ring[k+1][j],d=ring[k][j];
            V3 f=normalize(cross(b-d,c-a));
            auto norm=[&](int u,int h) {
                V3 sum{};
                for(int t=std::max(h-1,0);t<=h&&t<rows-1;t++)
                    for(int v:{(u+n-1)%n,u}) {
                        V3 normal=normalize(cross(ring[t+1][v]-ring[t][(v+1)%n],
                            ring[t+1][(v+1)%n]-ring[t][v]));
                        if(dot(normal,f)>.53f) sum+=normal;
                    }
                if(h==rows-1&&f.y>.67f) sum+=Y*2;
                return normalize(sum);
            };
            V3 na=norm(i,k),nb=norm(i,k+1),nc=norm(j,k+1),nd=norm(j,k);
            Tint colour=fade(WHITE,g.range(k<3?.83f:.93f,1));
            if(kind==Tread && k>=4 && i>=16 && i<24) colour=WHITE;
            auto facet=[&](V3 u,V3 v,V3 w,V3 x,V3 y,V3 z) {
                auto ng=normalize(cross(v-u,w-u));
                m.smooth(u,v,w,dot(ng,x)>.48f?x:ng,dot(ng,y)>.48f?y:ng,dot(ng,z)>.48f?z:ng,
                    LIMESTONE,colour);
            };
            if(length2(a-c)<length2(b-d)) {facet(a,b,c,na,nb,nc);facet(c,d,a,nc,nd,na);}
            else {facet(a,b,d,na,nb,nd);facet(b,c,d,nb,nc,nd);}
        }
    }
    return m;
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
    void pot(Item item,const Affine& f,Label label,V3 pos,float yaw=0,float size=1) {
        pots.place(item,f*translate(pos)*rotY(yaw)*scale(size),label,g.next());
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
    // A worn line across the centre of the way. Fine gravel and
    // fragments of fired clay collect in the shadows at the sides.
    void scatter(const Affine& f,float a,float b,float depth,float height,int count) {
        for(int i=0;i<count;i++) {
            float u=g.unit(),x=mix(a,b,g.unit());
            float z=depth*(.48f-.96f*u);
            float r=.005f+g.range(0,.034f)*g.unit();
            if(fabsf(x)<1.39f&&u<.75f) r*=.53f;
            float h=r*g.range(.18f,.68f);
            if(depth<.39f) continue;
            bool fired=g.chance(.067f);
            block(grit,f*at(x,height,z)*rotY(g.range(0,PI))*rotZ(g.range(-.38f,.38f)),
                Rubble,{0,h*.87f,0},{2*r,h+.026f,r*g.range(.89f,1.81f)},
                fade(WHITE,g.range(.57f,.93f)),fired?TERRACOTTA:LIMESTONE);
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
            // A flat, unbroken strip clears a 2.35 mm pinch at the
            // north lip of the central landing.
            float toe=cross?.58f:0;
            if(cross) solid(crossway,f,{-2,-.25f,-.5f*length},{2,0,-.5f*length+toe},LIMESTONE,0xcebaa4);
            auto label=cross?crossway:ascent;
            float lip=-.5f*length+toe;
            float height=level?-.008f:-.038f;
            solid(label,f,{-2,-.47f,lip},{2,height,.5f*length-.028f},SOIL,0xf5e6d3);
            int n=std::max(1,int(roundf((length-toe)/.57f)));
            float row=(length-toe)/n;
            for(int i=0;i<n;i++) {
                bool nose=i==n-1;
                float x=-2,z=lip+(i+.5f)*row;
                bool flags=level || nose || length<.82f || g.chance(.215f);
                if(flags) {
                    while(x<1.999f) {
                        float len=g.range(.32f,1.08f);
                        if(2-x-len<.28f) len=2-x;
                        float dim=level?g.range(.003f,.010f):g.range(.006f,.068f);
                        float centre=midpoint(x,x+len);
                        float groove=(1-saturate(fabsf(centre)/1.7f))*(level?0:.025f);
                        float face=nose && !level?g.range(.012f,.051f):0;
                        float surface=level?0:-groove+g.range(-.011f,.011f);
                        auto frame=f*at(centre,surface,z+face*.5f);
                        if(!level) frame=frame*rotY(g.range(-.049f,.049f))*rotX(g.range(-.05f,.012f));
                        bool worn=nose&&!level;
                        block(label,frame,worn?Tread:Paver,{},
                            {len-dim,nose?.248f:.167f,row-dim+face},
                            fade(worn?0xfff6f2:0xf2e0cd,g.range(worn?.80f:.60f,.99f)));
                        if(!level && fabsf(centre)>1.32f) scatter(frame,-.42f*len,.42f*len,
                            row-.076f,-.003f,int(len*19));
                        x+=len;
                    }
                } else {
                    // Individual patch stones rise through the packed earth.
                    for(int j=-2;j<=2;j++) if(g.chance(.65f)) {
                        float x=.71f*j+g.range(-.11f,.11f);
                        block(label,f,Paver,{x,g.range(-.022f,-.013f),z},{g.range(.3f,.49f),.13f,row*.85f},
                            fade(0xe7d3bf,g.range(.71f,.93f)));
                    }
                }
            }
            if(!level) {
                scatter(f,-1.93f,1.93f,length,height,int(length*17));
                for(int sign:{-1,1}) scatter(f,sign*1.39f,sign*1.92f,length,height,int(length*36));
            }
        }
        path.points.front().z=4; path.points.back().z=124;
        w.paths.push_back(std::move(path));
        Path lower{"lane",{},3.2f};
        for(int side:{-1,1}) {
            auto base=street(side);
            for(int j=0;j<2;j++) {
                float x0=j?1.38f:0,x1=j?14:1.38f,y=j?17.84f:17.67f;
                int n=j?19:2;
                auto f=base*at(x0,y,48);
                float dx=(x1-x0)/n;
                for(float x=x0;x<=x1;x+=.075f) for(float z=46.4f;z<=49.601f;z+=.05f)
                    if(ground(base.p.x+x*side,z)>y-.008f) throw std::logic_error("potters crossing");
                solid(crossway,f,{.018f,-.54f,-1.6f},{x1-x0,-.017f,1.6f},SOIL);
                for(int i=0;i<n;i++) {
                    float u=-1.6f;
                    while(u<1.599f) {
                        float len=g.range(.37f,.88f);
                        if(1.6f-u-len<.29f) len=1.6f-u;
                        block(crossway,f,Tread,{(i+.5f)*dx,0,u+len*.5f},
                            {dx-.007f,.25f,len-.007f},fade(0xfff2e4,g.range(.74f,1)));
                        u+=len;
                    }
                }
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
    void courses(Label name,const Affine& f,float span,float low,float high,float depth,bool cap=false) {
        if(high-low<.02f || span<.02f) return;
        solid(name,f,{0,low,-depth},{span,high-.014f,-.047f},MUD_BRICK,0x9c967c);
        int n=std::max(1,int(roundf((high-low)/(cap?.18f:.24f))));
        float base=low;
        for(int layer=0;layer<n;layer++) {
            float h=(high-low)/n;
            float next=layer+1==n?high:low+(layer+1)*h+g.range(-.035f,.035f);
            float x=0;
            while(x<span-.001f) {
                float width=g.range(.188f,.714f)*(cap?1.31f:1);
                if(span-x-width<.19f) width=span-x;
                float front=g.range(.002f,.057f);
                auto rock=[&](float b,float t,float span,float centre) {
                    float sun=g.range(.62f,1);
                    auto face=f*at(centre,t,-depth*.5f+front*.5f);
                    if(!cap) face=face*rotZ(g.range(-.056f,.056f))*rotY(g.range(-.039f,.046f));
                    block(name,face,cap?Cap:Rubble,{},{span-.002f,t-b+(cap?.005f:.025f),depth+front},
                        tint(V3{1,g.range(.86f,.999f),g.range(.83f,.99f)}*sun));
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
    // The skirts of the hand-trowelled plaster reach irregularly
    // across the highest course, with a return above each broken lip.
    void skirt(const Affine& f,float span,float y,float height,Mat mat,Tint coat) {
        if(height<.10f||span<.09f) return;
        int n=std::max(3,int(span/.078f));
        float phase=g.range(0,TAU);
        Mesh m;
        struct Edge {V3 a,b,c,d,e;};
        Edge l{};
        for(int i=0;i<=n;i++) {
            float u=i*span/n;
            float loss=std::max(0.f,sinf(u*5.5f+phase))*.124f;
            float flare=std::min(1.f,std::min(u,span-u)*11);
            float h=y-(loss+g.range(.017f,.113f))*flare;
            float z=(.028f+g.range(-.006f,.009f))*flare;
            Edge r{{u,h+.003f,-.073f},{u,h-.006f,z*.88f},
                {u,h+.011f,z+.007f},{u,y+.03f,z+.004f},{u,y+height,-.006f}};
            if(i) {
                m.quad(l.a,r.a,r.b,l.b,mat,fade(coat,.71f));
                m.quad(l.b,r.b,r.c,l.c,mat,fade(coat,.91f));
                m.quad(l.c,r.c,r.d,l.d,mat,coat);
                m.quad(l.d,r.d,r.e,l.e,mat,coat);
                m.quad(l.e,r.e,r.a,l.a,mat,coat);
            } else {
                m.tri(r.a,r.b,r.c,mat,coat);
                m.tri(r.a,r.c,r.d,mat,coat);
                m.tri(r.a,r.d,r.e,mat,coat);
            }
            l=r;
        }
        m.tri(l.a,l.c,l.b,mat,coat);
        m.tri(l.a,l.d,l.c,mat,coat);
        m.tri(l.a,l.e,l.d,mat,coat);
        use(repair,f,std::move(m));
    }
    void patch(const Affine& f,V3 centre,float rx,float ry,Mat mat,Tint coat) {
        Mesh m;
        const int n=34;
        V3 outer[n],edge[n],back[n];
        for(int i=0;i<n;i++) {
            float angle=TAU*i/n;
            float r=g.range(.63f,1.f);
            V3 p{rx*cosf(angle)*r,ry*sinf(angle)*r,0};
            outer[i]=p+Z*.001f;
            edge[i]=p*.94f+Z*g.range(.004f,.008f);
            back[i]=p-Z*.012f;
        }
        for(int i=0;i<n;i++) {
            int j=(i+1)%n;
            m.tri(Z*.004f,edge[i],edge[j],mat,coat);
            m.quad(edge[i],outer[i],outer[j],edge[j],mat,coat);
            m.quad(outer[i],back[i],back[j],outer[j],mat,fade(coat,.81f));
            m.tri(-Z*.012f,back[j],back[i],mat,coat);
        }
        use(repair,f*translate(centre),std::move(m));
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
            else arch.door(f*at(h.x,h.y,0),door,o);
            if(line && h.y<2) {
                if(lo>.32f) fault(f,{lo,h.y+h.h-.019f,0},-1,std::min(.54f,lo-.091f));
                if(span-hi>.36f) fault(f,{hi,h.y+h.h-.033f,0},1,std::min(.64f,span-hi-.11f));
            }
        }
        float socle=line?g.range(.39f,.56f):.0f;
        for(auto [l,r,b,t]:pieces) {
            float lower=std::max(socle,b),upper=std::min(t,socle);
            if(upper>b) courses(stone,f*at(l,0,0),r-l,b-.024f,upper+.011f,thick);
            if(t>lower+.001f) {
                solid(walls,f,{l,lower,-thick},{r,t,0},coat.material,coat.wash);
                if(line && lower==socle)
                    skirt(f*at(l,0,0),r-l,socle,std::min(.26f,t-lower-.08f),coat.material,coat.wash);
            }
            if(line && t-lower>.88f && r-l>.88f) {
                float radius=std::min(.46f,.29f*(r-l));
                V3 pos{g.range(l+radius,r-radius),t-g.range(.24f,.47f),0};
                patch(f,pos,radius,g.range(.118f,.225f),coat.material,fade(coat.wash,g.range(.71f,.91f)));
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
        solid(yard,f,{r.x0+.038f,lo,r.z0+.04f},{r.x1-.038f,y,r.z1-.04f},SOIL,0xeedbc4);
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
        for(int i=0;i<count;i++) {
            float z=(count-i)*depth/count;
            float d=depth/count;
            float y=mix(base,top,float(i+1)/count);
            float height=(top-base)/count;
            if(y>base+.09f) solid(paving,f,{-.5f*width,base-.39f,z-d},{.5f*width,y-.089f,z-.021f},SOIL);
            int n=std::max(2,int(roundf(width/.51f)));
            for(int j=0;j<n;j++) {
                float dx=width/n;
                block(paving,f,Tread,{((j+.5f)/n-.5f)*width,y,z-d*.5f+.013f},
                    {dx-.005f,height+.08f,d+.038f},fade(0xfbeee0,g.range(.76f,.97f)));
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
            geo::ashlar(m,{0,.072f,0},{.44f,.145f,.47f},LIMESTONE,3266,.024f);
            geo::lathe(m,{},{{.137f,.144f},{.152f,.151f},{.189f,.131f},{.201f,.121f},
                {.205f,.08f},{.164f,.073f}},LIMESTONE,40);
            geo::lathe(m,{},{{.15f,.064f},{.17f,.068f},{.227f,.067f},{.256f,.091f},
                {.47f,.097f},{.5f,.125f},{.515f,.124f}},WOOD,36,0x978476);
            geo::lathe(m,{},{{.212f,.086f},{.218f,.094f},{.231f,.095f},{.241f,.087f}},BRONZE,36);
            geo::lathe(m,{},{{.354f,.126f},{.391f,.16f},{.445f,.196f},{.462f,.326f},
                {.47f,.339f},{.485f,.345f},{.506f,.345f},{.517f,.339f},{.522f,.319f},
                {.522f,.183f},{.52f,.178f},{.522f,.172f}},TERRACOTTA,64,0xb1a19b);
            geo::lathe(m,{},{{.521f,.088f},{.531f,.097f},{.539f,.118f},{.553f,.113f},
                {.558f,.09f},{.568f,.096f},{.594f,.123f},{.63f,.133f},{.647f,.137f},
                {.652f,.138f},{.67f,.136f},{.685f,.134f},{.699f,.129f},{.708f,.125f},
                {.711f,.117f},{.708f,.108f},{.684f,.113f},{.648f,.118f},{.607f,.106f},
                {.577f,.067f},{.571f,.044f}},MUD_BRICK,56,0xae8671);
            for(int i=0;i<6;i++) {
                float a=TAU*i/6;
                V3 c{.213f*cosf(a),.531f,.213f*sinf(a)};
                geo::ellipsoid(m,c,{.016f,.015f,.02f},MUD_BRICK,9,4,0xcfa388);
            }
            return m;
        });
        pot(Item::Bowl,f,bowl,{.43f,0,-.14f},.36f,1.18f);
        Mesh m;
        geo::lathe(m,{.43f,0,-.14f},{{.076f,.081f},{.103f,.133f},{.107f,.134f},{.104f,.119f}},
            MUD_BRICK,40,0x927f77);
        use(bowl,f,std::move(m));
        timber(bowl,f,{.392f,.094f,-.214f},{.55f,.17f,-.062f},.025f,.012f);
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
        // Pointed vessels on a flag, shoulders resting against a low
        // socket wall. Their toes sit inside thin rings of twisted straw.
        auto lead=at(104.338f,21.20f,12.858f);
        for(int sign:{-1,1}) {
            float z=sign*.288f;
            block(paving,lead,Tread,{0,0,z},{.632f,.647f,.574f},0xdbd1be);
            auto c=lead*at(-.114f,.006f,z);
            pot(Item::OpenAmphora,c*rotZ(-.225f)*rotY(.177f+.64f*sign),thrown,{},0,1.247f);
            Mesh m;
            for(int row=0;row<3;row++) {
                std::vector<geo::Knot> cord;
                for(int i=0;i<28;i++) {
                    float a=TAU*i/28;
                    cord.push_back({{.079f*cosf(a),.005f+.016f*row,.079f*sinf(a)},.010f});
                }
                cord.push_back(cord.front());
                geo::tube(m,cord,ROPE,7,0xb1a297);
            }
            use(thrown,c,std::move(m));
        }
    }
    // Split billets retain bark on the convex face. Cracked sapwood
    // and overburnt ends break up the bright inner surface of a split.
    void billet(Affine f,V3 p,V3 q,float size,bool charred=false) {
        V3 y=normalize(q-p),x=normalize(cross(y,Y));
        unsigned kind=g.index(5);
        part(fuel,f*Affine{x*size,q-p,cross(x,y)*size,p},666+kind,[=] {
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
                if(!j||j==6) c*=.89f;
                if(i==11) c.z+=.144f*sinf(fy*PI);
                ring[j][i]=c+V3{.028f*sinf(fy*3),fy+r.range(-.008f,.007f),.021f*cosf(fy*4)};
            }
            for(int i=0;i<n;i++) {
                int k=(i+1)%n;
                m.tri({},ring[0][i],ring[0][k],WOOD,0x967452);
                m.tri(Y,ring[6][k],ring[6][i],WOOD,0xc9a372);
                for(int j=0;j<6;j++)
                    m.quad(ring[j][i],ring[j+1][i],ring[j+1][k],ring[j][k],i<7?BARK:WOOD,
                        i==10||i==11?0x5b3a1d:fade(WHITE,r.range(.67f,.97f)));
            }
            return m;
        },INHERIT,charred?0x532e18:0xf8dfcd);
    }
    void cinders(Affine f,float radius,float level,int count) {
        for(int j=0;j<count;j++) {
            float a=g.range(0,TAU),r=radius*sqrtf(g.unit());
            float s=g.range(.022f,.069f);
            auto frame=f*at(r*cosf(a),level,r*sinf(a))*rotY(a)*rotZ(g.range(-.344f,.571f));
            block(fuel,frame,Rubble,Y*(s*.61f),{s,g.range(.84f,1.17f)*s,s*1.43f},
                g.chance(.33f)?0x746a5c:0x3c3933,SOIL);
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
            auto wedge=[&](float a,float b,float y,float h,float r1,float r2,Mat mat,Tint colour) {
                V3 lower[8],upper[8];
                for(int i=0;i<8;i++) {
                    float u=i==0||i==3||i==4||i==7?.046f:0;
                    float angle=i<4?a+u:b-u;
                    float depth=i%4==0||i%4==3?.188f:0;
                    float r=(i%4<2?r1:r2)-depth;
                    V3 d{cosf(angle),0,sinf(angle)};
                    lower[i]=d*(r+.014f*(depth?1:-1))+Y*(y+(i%4<2?0:h));
                    upper[i]=d*r+Y*(y+(i%4<2?.013f:h-.013f));
                    lower[i]+=Y*(i%4<2?.001f:-.001f);
                }
                // Build both face loops as a small chamfered prism.
                auto face=[&](V3 a,V3 b,V3 c,V3 d,V3 centre) {
                    if(dot(cross(b-a,d-a),a-centre)<0) std::swap(b,d);
                    m.quad(a,b,c,d,mat,colour);
                };
                V3 centre{};
                for(auto v:upper) centre+=v*.125f;
                for(int j:{0,4}) {
                    face(upper[j],upper[j+1],upper[j+2],upper[j+3],centre);
                    for(int i:{0,2}) face(upper[j+i],lower[j+i],lower[j+i+1],upper[j+i+1],centre);
                }
                for(int i:{0,2}) {
                    face(lower[i],lower[i+1],lower[i+5],lower[i+4],centre);
                    int j=(i+3)%4;
                    face(upper[i],upper[j],upper[j+4],upper[i+4],centre);
                    face(upper[i],lower[i],lower[i+4],upper[i+4],centre);
                    face(upper[j],lower[j],lower[j+4],upper[j+4],centre);
                }
            };
            float profile[]={radius,.808f,.79f,.785f,.804f,.803f,.78f,.76f,.718f,
                .658f,.571f,.47f,.36f,.23f,.24f};
            for(int j=0;j<14;j++) {
                bool mouth=j<3;
                float start=PI*.5f+(mouth?.355f:.14f*(j%2));
                float sweep=TAU-(mouth?.710f:0);
                int n=std::max(7,int(roundf(sweep*profile[j]/.281f)));
                for(int i=0;i<n;i++)
                    wedge(start+i*sweep/n,start+(i+1)*sweep/n,.127f+j*.102f,.105f,
                        profile[j],profile[j+1],j<3?TERRACOTTA:MUD_BRICK,
                        fade(j<6?0xc29475:0xc38d64,g.range(.78f,1)));
            }
            geo::ashlar(m,{0,.483f,.721f},{.742f,.125f,.326f},MUD_BRICK,765,.013f,0x886145);
            geo::lathe(m,{},{{.54f,.622f},{.58f,.62f},{.61f,.61f}},MUD_BRICK,48,0x473630);
            geo::lathe(m,{},{{.124f,.519f},{.142f,.537f},{.177f,.411f}},SOIL,36,0x2a2219);
            return m;
        });
        cinders(f,.407f,.17f,68);
        for(int i=-1;i<=1;i++)
            billet(f,{i*.125f,.234f,.227f},{i*.119f,.146f,.97f+.15f*i},.121f,true);
        if(firing) w.anchors.push_back({"forge",point(f,{0,1.57f,0})});
        for(int i=0;i<3;i++) for(int j=0;j<4-i;j++) {
            float x=-1.217f+.116f*(j+.5f*i);
            float y=.055f+.108f*i;
            billet(f,{x,y,-.497f},{x,y,g.range(.39f,.68f)},.129f);
        }
    }
    void cook(Affine f) {
        part(hearth,f,337,[&]{
            Mesh m;
            geo::lathe(m,{},{{-.153f,.459f},{.157f,.469f},{.188f,.443f},{.192f,.326f},
                {.142f,.287f}},MUD_BRICK,36,0x896042);
            geo::lathe(m,{},{{.133f,.332f},{.179f,.305f},{.186f,.26f}},SOIL,40,0x392b21);
            for(int i=0;i<14;i++) {
                float a=TAU*i/14;
                geo::append(m,dressed(Rubble,i),rotY(a)*at(0,.24f,.414f)*scale({.188f,.252f,.183f}),
                    LIMESTONE,g.chance(.32f)?0x5d4135:0x967355);
            }
            for(int i=0;i<3;i++) {
                float a=TAU*i/3;
                V3 d{cosf(a),0,sinf(a)};
                geo::tube(m,{{d*.381f+Y*.152f,.069f},{d*.369f+Y*.228f,.066f},
                    {d*.35f+Y*.291f,.058f},{d*.279f+Y*.361f,.044f},
                    {d*.215f+Y*.388f,.034f}},MUD_BRICK,13,0x86563c);
            }
            return m;
        });
        cinders(f,.276f,.181f,89);
        billet(f,{-.217f,.215f,.007f},{.126f,.225f,.145f},.062f,true);
        billet(f,{.057f,.251f,-.206f},{-.043f,.262f,.195f},.073f,true);
        billet(f,{.173f,.223f,.092f},{.035f,.22f,-.21f},.056f,true);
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
        for(int i=0;i<5;i++) {
            float z=1.411f+.019f*i;
            Mesh m;
            std::vector<geo::Knot> loop;
            for(int j=0;j<28;j++) {
                float angle=TAU*j/28;
                auto curve=[](float x) {return copysignf(powf(fabsf(x),.55f),x);};
                loop.push_back({{.062f*curve(cosf(angle)),z+.019f*cosf(angle),.118f*curve(sinf(angle))},.010f});
            }
            loop.push_back(loop.front());
            geo::tube(m,loop,ROPE,8,0xba977e);
            use(hook,f,std::move(m));
        }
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
            geo::lathe(m,{},{{.17f,.151f},{.259f,.148f},{.295f,.14f},{.303f,.098f}},SOIL,36,0x786644);
            Rng soil(seed^3144);
            for(int i=0;i<46;i++) {
                float a=soil.range(0,TAU),r=soil.range(.026f,.129f);
                float width=soil.range(.007f,.019f);
                geo::ellipsoid(m,{r*sinf(a),.302f,r*cosf(a)},{width,width*.48f,width*.73f},
                    SOIL,7,4,soil.chance(.4f)?0x706452:0x8c6544);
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
            geo::lathe(m,{},{{-.21f,.493f},{.08f,.491f},{.105f,.458f},
                {.121f,.454f},{.14f,.448f},{.52f,.412f},{.549f,.421f},{.565f,.454f},
                {.616f,.457f},{.64f,.444f},{.651f,.422f},{.646f,.341f},{.631f,.325f},
                {.59f,.323f},{.481f,.329f},{.071f,.309f},{.04f,.251f}},LIMESTONE,48,0xd5bb9e);
            geo::lathe(m,{},{{.044f,.299f},{.376f,.326f},{.38f,.305f}},WATER,36,0x817762);
            for(int i=0;i<6;i++) {
                float t=TAU*i/6;
                V3 r{cosf(t),0,sinf(t)},p=r*.327f+Y*.632f;
                geo::tube(m,{{p,.008f},{p+r*.017f+Y*.011f,.009f},
                    {p+r*.099f+Y*.012f,.011f},{p+r*.121f-Y*.011f,.008f}},WET_ROCK,7,0xa18671);
            }
            return m;
        });
        // Hollow half-pipes lie on their broad feet. Joints are lapped
        // in the direction of drainage and stained at the waterline.
        for(int i=0;i<4;i++) {
            float z=.52f+.366f*i;
            part(sill,f*at(0,.099f-i*.009f,z)*rotX(.025f),431,[] {
                Mesh m;
                for(int j=0;j<14;j++) {
                    auto point=[](int index,float z,float r) {
                        float a=PI*index/14;
                        return V3{r*cosf(a),-r*sinf(a),z};
                    };
                    auto qa=point(j,0,.104f),qb=point(j+1,0,.104f);
                    auto a=point(j,0,.081f),b=point(j+1,0,.081f);
                    V3 d=Z*.381f;
                    m.quad(a,b,b+d,a+d,TERRACOTTA,0x9f897a);
                    m.quad(qb,qa,qa+d,qb+d,TERRACOTTA,0xc29773);
                    m.quad(qa,qb,b,a,TERRACOTTA);
                    m.quad(b+d,qb+d,qa+d,a+d,TERRACOTTA);
                    if(!j) m.quad(qa,a,a+d,qa+d,TERRACOTTA);
                    if(j==13) m.quad(b,qb,qb+d,b+d,TERRACOTTA);
                }
                return m;
            });
        }
        for(float sign:{-1,1}) for(int i=0;i<4;i++)
            block(sill,f,Rubble,{sign*.132f,.084f-.009f*i,.709f+.368f*i},
                {.113f,.194f,.357f},0xa19a8d);
        Mesh spout;
        geo::lathe(spout,{},{{0,.045f},{.035f,.052f},{.063f,.055f},{.068f,.049f},
            {.221f,.038f},{.226f,.045f},{.242f,.046f},{.25f,.041f},{.251f,.029f},
            {.241f,.027f},{.074f,.033f},{.04f,.022f}},TERRACOTTA,24,0xc7ae8d);
        use(water,f*at(0,.393f,.375f)*rotX(PI*.5f+.10f),std::move(spout));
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
