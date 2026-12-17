// The lower civic terrace. All building frames face local +Z. Heights above
// ground are measured from the finished earthen walk, except inside the
// council chamber and fountain where they start at the top of the steps.
#include "architecture.hpp"
#include "cameras.hpp"
#include "geom.hpp"
#include "props.hpp"
#include "terrain.hpp"
#include "world.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace polis {
namespace {
using geo::Rng;
using Name = std::string_view;
constexpr uint32_t seed=0xa60aa421;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr float level=15;
constexpr float quarterTurn=PI/2;
constexpr Name floorName="agora.earth", edging="agora.aprons";
constexpr Name hall="agora.council", meeting="agora.assembly";
constexpr Name spring="agora.fountain", basin="agora.basin", mouths="agora.spouts",
               stream="agora.water", outfall="agora.drain", jars="agora.hydriae",
               feeder="agora.feeds";
constexpr Name north="agora.north",west="agora.west",shade="agora.benches";

Affine at(float x,float y,float z){return translate({x,y,z});}
Affine plan(float x,float z,float a){return at(x,level,z)*rotY(a);}
Tint tone(Tint t,float v){return tint(untint(t)*v);}
float hill(float u){return std::max(0.f,1-u*u);}
float sq(float u){return u*u;}
float sCurve(float x){x=saturate(x);return x*x*(3-2*x);}

struct Square {
    World& w;
    Scene& s;
    arch::Kit roof;
    props::Kit ware;
    Rng g{seed};
    MeshId stone[16],timber[8],column[3],postHead[3],lime[6];
    explicit Square(World& w);
    void put(Name name,MeshId shape,const Affine& frame,Tint paint=WHITE,Mat mat=INHERIT){
        s.place(shape,frame,mat,paint,{},name);
    }
    void add(Name name,Mesh& mesh,const Affine& frame){
        put(name,s.addMesh(name,std::move(mesh)),frame);
        mesh=Mesh{};
    }
    void block(Name name,const Affine& f,V3 p,V3 dim,Tint t=WHITE,Mat kind=LIMESTONE){
        put(name,stone[g.index(16)],f*translate(p)*scale(dim),t,kind);
    }
    void wood(Name name,const Affine& f,V3 a,V3 b,float wid,float h,Tint t=WHITE){
        V3 y=normalize(b-a);
        V3 x=normalize(cross(y,fabsf(y.y)>.96f?Z:Y));
        put(name,timber[g.index(8)],f*Affine{x*wid,y*(length(a-b)/2),cross(x,y)*h,(a+b)*.5f},t);
    }
    void flag(Name,const Affine&,float x0,float x1,float z0,float z1,float y,float depth,float dx,float dz);
    void plinth(Name,const Affine&,float span,float back,float front,int steps,float rise);
    void wall(Name,const Affine&,float l,float r,float h,float d,Tint colour,bool skirting=true);
    void portal(Name,const Affine&,float width,float h,float depth,Tint colour,float left,float right);
    void sunlight(Name,const Affine&,float width,float h,float depth,Tint colour,float sill);
    void colonnade(Name,const Affine&,int n,float spacing,float scale,float end);
    void benches(Name,const Affine&,float width,bool seating=true);
    void stores(const Affine&,int,int);
    void range(Name,const Affine&,int n,float spacing);
    void council();
    void fountain();
    void conduit(const Affine&);
    void fill(const Affine&,V3);
    void splash(const Affine&,V3,int,float,float,uint32_t);
    void runoff(const Affine&,V3,V3,int,float,uint32_t);
    void feed(const Affine&,int);
    void lion(const Affine&);
    void water(const Affine&);
    void earth();
    void handoff();
    void anchor(Name name,const Affine& f,V3 p,float offset=0){
        w.anchors.push_back({std::string(name),point(f,p),atan2f(f.z.x,f.z.z)+offset});
    }
};

// Work from a line of identical gauge. The weathered arris and the wear
// along each flute run continuously through the horizontal drum joints.
Mesh shaft(int variant,bool washed=false){
    Mesh m;
    Rng rng(seed+67*variant);
    const int flutes=18,n=8;
    const float joint[]={0,.88f,1.93f,2.91f,3.78f};
    for(int k=0;k<4;k++){
        float base=joint[k],height=joint[k+1]-base;
        Tint colour=tone(0xfff8ea,rng.range(.86f,1));
        int damage=rng.index(flutes);
        for(int i=0;i<flutes;i++){
            struct Vertex { V3 p,n; };
            auto profile=[&](int step,int j){
                float t=step/float(n);
                float a=(i+t)*TAU/flutes;
                float u=2*t-1;
                float f=j==0?0:j==1?.009f:j==9?.991f:j==10?1.f:(j-1)*.125f;
                float h=base+height*f, k=h/3.78f;
                float scar=.0015f*sinf(h*31+a*13)*std::abs(u);
                if(i==damage || i==(damage+1)%flutes)
                    scar+=.018f*hill((f-.13f)*6)*hill((t-(i==damage?1:0))*2.7f);
                float cut=j==0||j==10?.0055f:0;
                float volume=.352f-.073f*k+.012f*sinf(PI*k);
                float radius=volume-.017f*(1-u*u)-cut-scar;
                V3 axis{cosf(a),0,sinf(a)},side{-sinf(a),0,cosf(a)};
                float tilt=j==0?-.66f:j==10?.66f:.019f;
                return Vertex{axis*radius+Y*h,normalize(axis+Y*tilt-side*(.068f*u*flutes/(radius*TAU)))};
            };
            for(int s=0;s<n;s++){
                Vertex a=profile(s,0),d=profile(s+1,0);
                m.tri(Y*base,a.p,d.p,LIMESTONE,colour);
                for(int j=1;j<=10;j++){
                    auto b=profile(s,j),c=profile(s+1,j);
                    auto face=j==1||j==10?tone(colour,.84f):colour;
                    // Lime survives high on the shaft and in the flutes.
                    // Low flakes wear off at the arris exposed to carts.
                    float edge=std::abs((s-3.5f)*.25f);
                    bool chalk=washed && (k>0 || a.p.y>.07f+.26f*edge+
                                      .174f*sinf(.48f*i+variant)+.131f*cosf(.39f*s+i*2));
                    auto mat=chalk?PLASTER:LIMESTONE;
                    m.smooth(a.p,b.p,c.p,a.n,b.n,c.n,mat,face);
                    m.smooth(a.p,c.p,d.p,a.n,c.n,d.n,mat,face);
                    a=b;d=c;
                }
                m.tri(Y*(base+height),d.p,a.p,LIMESTONE,colour);
            }
        }
    }
    return m;
}

Mesh capital(int variant){
    Mesh m;
    geo::lathe(m,{},{{3.777f,.268f},{3.783f,.281f},{3.800f,.284f},{3.805f,.279f},
        {3.814f,.283f},{3.822f,.288f},{3.827f,.282f},{3.836f,.288f},{3.841f,.293f},
        {3.849f,.288f},{3.861f,.298f},{3.892f,.344f},{3.945f,.396f},{3.988f,.416f},
        {4.019f,.421f},{4.032f,.417f},{4.039f,.403f},{4.051f,.402f}},
        LIMESTONE,64,0xfdf4e9);
    geo::ashlar(m,{0,4.135f,0},{.885f,.171f,.885f},LIMESTONE,seed+variant*133,.009f);
    return m;
}

// Differential dressing. A smooth setting plane runs to a narrow rubbed
// perimeter. Knocked corners and conchoidal flake scars extend further
// down the edge, without changing the contact at either bed.
Mesh dressed(Rng& rng){
    Mesh m;
    constexpr int run=34,corner=5,count=4*(run+corner);
    struct Scar {float p,width,bias,depth;};
    Scar chips[16];
    for(int i=0;i<16;i++)
        chips[i]={i/4+rng.range(.02f,.99f),rng.range(.024f,.083f),rng.range(-.023f,.023f),
                  rng.range(.015f,.085f)};
    float shift=rng.range(0,TAU);
    float radius=rng.range(.012f,.028f);
    V3 basis[]={X,Z,-X,-Z};
    V3 cap[count];
    V3 last[count];
    for(int j=0;j<=12;j++){
        int e=std::min(j,12-j);
        float k=std::min(1.f,e/3.f),bend=1-sinf(quarterTurn*k);
        float sign=j<6?-1.f:1.f;
        for(int i=0;i<count;i++){
            int side=i/(run+corner),n=i%(run+corner);
            V3 u=basis[side],v=basis[(side+3)%4];
            float a=std::max(n-run,0)*quarterTurn/corner;
            float p=side+float(n)/(run+corner),s=p*TAU;
            float d=.0014f*sinf(5.2f*s+shift)+.0009f*cosf(13*s-shift+.43f*j);
            float loss=0;
            for(auto scar:chips){
                float x=fabsf(p-scar.p-k*scar.bias);
                x=std::min(x,4-x);
                float depth=hill(x/scar.width)*scar.depth;
                loss+=depth*(j<6?.26f:.97f);
            }
            float width=std::max(.002f,.008f+d+loss*.42f);
            float inset=.0028f+d*.68f+width*bend;
            float x=mix(-.5f+radius,.5f-radius,std::min(1.f,n/float(run)))+radius*sinf(a);
            float z=.5f-radius+radius*cosf(a);
            float h=(.037f+loss*.71f)*(1-cosf(k*quarterTurn));
            if(e>3)h=mix(.13f,.5f,(e-4)/2.f);
            V3 pos=(u*x+v*z)*(1-2*inset)+Y*(sign*(.5f-h));
            cap[i]=pos;
        }
        for(int i=0;i<count;i++){
            int next=(i+1)%count;
            if(j==0)m.tri(-Y*.5f,cap[i],cap[next],LIMESTONE);
            else m.quad(last[i],cap[i],cap[next],last[next],LIMESTONE,
                        e<3?tone(WHITE,rng.range(.85f,1.f)):0xf3eee6);
            if(j==12)m.tri(Y*.5f,cap[next],cap[i],LIMESTONE);
        }
        std::copy_n(cap,count,last);
    }
    return m;
}

Square::Square(World& world):w(world),s(w.s),roof(s),ware(s){
    Rng quarry(seed+111);
    for(auto& id:stone){
        id=s.addMesh("agora.dressed",dressed(quarry));
    }
    for(auto& id:timber){
        Mesh m;
        geo::ashlar(m,{},{1,2,1},WOOD,quarry.next(),.035f,tone(WHITE,quarry.range(.75f,1)));
        id=s.addMesh("agora.sawn",std::move(m));
    }
    for(int i=0;i<6;i++)lime[i]=s.addMesh("agora.lime",shaft(i+16,true));
    for(int i=0;i<3;i++){
        column[i]=s.addMesh("agora.shaft",shaft(i));
        postHead[i]=s.addMesh("agora.capital",capital(i));
    }
}

// A salvaged setting stone. A knock on a corner exposes a short facet
// on the edge below the tread. Keep the unseen setting bed flat and
// deep. The upper plane tips independently as each fragment settles.
void sett(Mesh& m,Rng& r,float x0,float x1,float z0,float z1,float y,float depth,Tint c){
    float halfW=(x1-x0)*.5f,halfD=(z1-z0)*.5f;
    float lean=r.range(-.003f,.003f),pitch=r.range(-.0027f,.0027f);
    float bevel=r.range(.004f,.012f);
    V3 p{(x1+x0)*.5f,y,(z1+z0)*.5f};
    constexpr int cuts=26,n=cuts*4;
    V3 edge[n],last[n];
    float notch[4],chisel[4],breaks[4];
    for(int i=0;i<4;i++){
        notch[i]=r.range(.011f,.058f);
        chisel[i]=r.range(.06f,.95f);
        breaks[i]=r.range(.008f,.033f);
    }
    float phase=r.range(0,TAU);
    for(int j=0;j<=5;j++){
        for(int k=0;k<n;k++){
            int side=k/cuts;
            float t=(k%cuts)/float(cuts);
            float ang=k*TAU/n;
            float u=2*t-1;
            float x=side==0?u:side==1?1:side==2?-u:-1;
            float z=side==0?-1:side==1?u:side==2?1:-u;
            float corner=notch[side]*hill(t*9.f)+notch[(side+1)%4]*hill((1-t)*9.f);
            float strike=breaks[side]*hill((t-chisel[side])*12.f);
            float drift=.0027f*cosf(5*ang+phase)+.0018f*sinf(11*ang-phase);
            float loss=.34f*corner+strike*(.71f+.24f*cosf(17*ang+phase))+.0045f+drift;
            float shift=j==0?.011f:j==1?0:j==2?.12f:j==3?.39f:j==4?.7f:1;
            float xz=loss*(.29f+.71f*shift)+shift*bevel;
            float down=j==0?depth:j==1?.058f:(1-shift)*(bevel+.9f*loss);
            float h=j==0?0:(lean*x+pitch*z-.0009f*(x*x+z*z));
            edge[k]=p+V3{x*(halfW-xz),h-down,z*(halfD-xz)};
        }
        for(int k=0;k<n;k++){
            int l=(k+1)%n;
            if(j==0)m.tri(p-Y*depth,edge[k],edge[l],LIMESTONE,c);
            else m.quad(last[k],edge[k],edge[l],last[l],LIMESTONE,j<4?tone(c,.82f):c);
            if(j==5)m.tri(p,edge[l],edge[k],LIMESTONE,c);
        }
        std::copy_n(edge,n,last);
    }
}

// Staggered ground courses, worn into the earth. A thin layer of backing
// lies below the top stones even where the public cut is very shallow.
void Square::flag(Name name,const Affine& f,float x0,float x1,float z0,float z1,
                  float y,float depth,float dx,float dz){
    float h=std::min(depth,.282f);
    Mesh pack;
    float setback=name==edging?0.f:.079f;
    geo::block(pack,{(x0+x1)*.5f,y-.044f-depth*.5f,(z0+z1)*.5f},
               {x1-x0-setback,depth,z1-z0-setback},SOIL,.009f,0xb39876);
    if(name==edging){
        Rng patch(seed+uint32_t((x0+61)*937.f));
        // Break bond at the stair, while keeping a single walking
        // height on both its interfaces and a bed of compacted fines.
        geo::block(pack,{(x0+x1)*.5f,-.034f,(z0+z1)*.5f},
                   {x1-x0-.003f,.061f,z1-z0-.002f},SAND,.002f,0xd6b58b);
        int rows=std::max(1,int(std::round((z1-z0)/dz)));
        float a=z0;
        for(int j=0;j<rows;j++){
            float end=j==rows-1?z1:mix(z0,z1,(j+1.f)/rows)+patch.range(-.128f,.107f);
            for(float x=x0;x<x1-.02f;){
                float b=x+dx*patch.range(.48f,1.24f);
                if(b>x1-.381f)b=x1;
                sett(pack,patch,x+.001f,b-.001f,a+.001f,end-.001f,
                     y+patch.range(-.0019f,.002f),h,tone(0xddc6a1,patch.range(.78f,1.f)));
                x=b;
            }
            a=end;
        }
        add(name,pack,f);
        return;
    }
    add(name,pack,f);
    int rows=std::max(1,int(std::round((z1-z0)/dz)));
    for(int i=0;i<rows;i++){
        float z=mix(z0,z1,i/float(rows)), end=mix(z0,z1,(i+1.f)/rows);
        for(float x=x0;x<x1-.02f;){
            float b=x+dx*g.range(.66f,1.34f);
            if(b>x1-dx*.43f)b=x1;
            float v=g.range(.65f,.96f);
            block(name,f,{(x+b)*.5f,y-h*.5f,(z+end)*.5f},{b-x-.003f,h,end-z-.003f},
                  tint({v,v*g.range(.92f,1.05f),v*g.range(.86f,1.09f)}));
            x=b;
        }
    }
}

void Square::plinth(Name name,const Affine& f,float span,float back,float front,int steps,float rise){
    for(int i=0;i<steps;i++){
        float over=.346f*(steps-1-i);
        float top=(i+1)*rise;
        float x=.5f*span+over;
        float z=front+over;
        if(i+1==steps)
            flag(name,f,-x,x,back,z,top,rise+.018f,1.31f,.853f);
        else {
            // Bond the ends into the return. Pack voids back to the bed.
            Mesh core;
            geo::block(core,{0,top-.045f-.5f*rise,(back+z)*.5f},{2*x-.08f,rise+.095f,z-back-.08f},
                       CRAG,.018f,0xbeb5ab);
            add(name,core,f);
            flag(name,f,-x,x,z-.395f,z,top,rise,1.41f,.5f);
            for(int side:{-1,1}){
                Affine edge=f*at(side*x,0,z-.395f)*rotY(quarterTurn);
                flag(name,edge,0,z-.395f-back,side==1?-.395f:0,side==1?0:.395f,
                     top,rise,1.12f,.4f);
            }
            flag(name,f,-x+.395f,x-.395f,back,back+.385f,top,rise,1.48f,.4f);
        }
    }
}

// Exterior plane z=0. Allow both walking faces to show the two different
// campaigns of limewash. Their skirts end raggedly over the top course.
void Square::wall(Name name,const Affine& f,float l,float r,float h,float d,Tint colour,bool skirting){
    Mesh m;
    float w=r-l,x=(r+l)*.5f;
    float base=skirting?.69f:0;
    if(skirting){
        geo::block(m,{x,.352f,-d*.5f},{w,.70f,d-.059f},CRAG,.009f,0x9e8b7a);
        for(int i=0;i<3;i++){
            for(float a=l;a<r-.01f;){
                float b=a+g.range(.44f,.98f);
                if(b>r-.268f)b=r;
                float j=g.range(-.006f,.006f);
                block(name,f,{(a+b)*.5f,.115f+.23f*i,-d*.5f+j},
                      {b-a-.001f,.23f,d+(i==0?.042f:.016f)},
                      tone(0xdcd3c6,g.range(.74f,.96f)));
                a=b;
            }
        }
    }
    // Continuous substrate and independent skins with a lower reveal.
    geo::block(m,{x,(base+h)*.5f,-d*.5f},{w,h-base,d-.031f},MUD_BRICK,.008f,0xd9c3b2);
    for(int side:{-1,1}){
        Mesh skin;
        Tint wash=side>0?colour:tone(0xfff6e4,g.range(.81f,.99f));
        int n=std::max(4,int(std::ceil(w/.11f)));
        std::vector<V3> band;
        float phase=g.range(0,TAU);
        for(int j=0;j<=2;j++)for(int k=0;k<=n;k++){
            float u=mix(-w*.5f,w*.5f,k/float(n));
            float v=.39f-.43f*cosf(u*3.24f+phase)+.16f*sinf(u*7.52f+phase)+g.range(0,.3f);
            float cut=base+(skirting?.137f*v*v:0);
            float y=j==0?cut:j==1?cut+.043f:h;
            band.push_back({u,y,j==0?-.003f:g.range(-.001f,.002f)});
        }
        geo::sheet(skin,n+1,3,band,.022f,PLASTER,wash);
        if(skirting){
            float y=1.019f;
            geo::block(skin,{0,y,-.002f},{w,.049f,.013f},RED_PAINT,.003f,0xc7a984);
            geo::block(skin,{0,y+.052f,-.002f},{w,.016f,.013f},OCHRE,.002f,0x91764c);
            // A plaster patch built up from the bottom, feathered top edge.
            if(g.chance(.69f)){
                std::vector<V3> patch;
                float d=std::min(w*.59f,g.range(.36f,1.15f));
                for(int j=0;j<=2;j++)for(int i=0;i<=15;i++){
                    float t=(i-7.5f)/7.5f;
                    float a=std::sqrt(hill(t));
                    float y=1.13f+(j==0?-.066f:j==2?.054f:.001f)
                                   *(.46f+a*g.range(1.f,2.6f));
                    patch.push_back({t*d,y,.004f+g.range(-.001f,.001f)});
                }
                geo::sheet(skin,16,3,patch,.009f,PLASTER,tone(wash,g.range(.68f,.87f)));
            }
        }
        if(g.chance(.62f)){
            float x=g.range(-.31f,.31f)*w,y=h+.003f;
            std::vector<geo::Knot> crack;
            for(int k=0;k<=10;k++){
                crack.push_back({{x,y,.0009f},(11-k)*.00039f});
                x+=g.range(-.04f,.046f);
                y-=g.range(.023f,.079f);
            }
            geo::tube(skin,crack,SOIL,5,0x716256);
        }
        geo::append(m,skin,at(x,0,side==1?0:-d)*rotY(side>0?0:PI));
    }
    add(name,m,f);
}

void Square::portal(Name name,const Affine& f,float width,float h,float depth,Tint colour,
                    float left,float right){
    float height=width<2?2.48f:3.42f;
    arch::Opening o{width,height,depth,left,right,false,g.next(),tone(WHITE,g.range(.72f,1))};
    bool office=(name==north||name==west);
    if(office){
        o.timber=(o.seed%3==0?0xba7454:o.seed%3==1?0x906452:0xffe1af);
    }
    roof.door(f,name,o);
    wall(name,f*at(0,height,0),-.5f*width,.5f*width,h-height,depth,colour,false);
    // Projecting stone cornice borne by two seated consoles.
    Mesh trim;
    geo::ashlar(trim,{0,height+.068f,.036f},{width+.441f,.136f,.127f},LIMESTONE,g.next(),.008f);
    for(float side:{-1,1}){
        float x=side*(width*.5f+.121f);
        geo::slab(trim,{x+.062f,height,.091f},{x+.062f,height-.201f,.023f},
                       {x+.062f,height-.201f,-.014f},{x+.062f,height,-.014f},.124f,LIMESTONE,.008f);
    }
    if(office){
        Rng wear(o.seed);
        if(o.seed%3!=0){
            // Drip course on repaired heads, with a narrow recessed
            // red fillet and wider stone ears at the bearing.
            geo::ashlar(trim,{0,height+.157f,.055f},{width+.507f,.053f,.161f},
                        MARBLE,wear.next(),.009f,0xf6dfaf);
            geo::ashlar(trim,{0,height+.126f,.103f},{width+.433f,.018f,.008f},
                        RED_PAINT,wear.next(),.002f,0xc8764d);
        }
        for(float sign:{-1,1}){
            for(int i=0;i<67;i++){
                float r=wear.range(.003f,.014f);
                float u=wear.range(.065f,.625f);
                V3 p{sign*(width*.5f+u),0,.02f+wear.range(.056f,.41f)*hill(u*1.25f)};
                geo::ashlar(trim,p,{r*1.87f,r*1.1f,r*1.16f},i%3?LIMESTONE:TERRACOTTA,
                            wear.next(),r*.208f,0xbd9d77);
            }
        }
    }
    add(name,trim,f);
}

void Square::sunlight(Name name,const Affine& f,float width,float h,float depth,Tint colour,float sill){
    float height=1.34f;
    wall(name,f,-width*.5f,width*.5f,sill,depth,colour);
    roof.window(f*at(0,sill,0),name,{width,height,depth,g.range(.88f,1.5f),g.range(1.06f,1.52f),
                                      false,g.next()});
    wall(name,f*at(0,sill+height,0),-width*.5f,width*.5f,h-sill-height,depth,colour,false);
}

// Single-storey Doric orders. The frieze alternates shallow incised
// triglyphs with recessed plain panels. Only the lower line takes colour.
void Square::colonnade(Name name,const Affine& f,int n,float step,float scaleFactor,float over){
    float h=scaleFactor;
    for(int i=0;i<=n;i++){
        float x=(i-.5f*n)*step;
        int j=g.index(3);
        auto t=f*at(x,0,0)*scale(h);
        bool washed=name==north||name==west;
        put(name,washed?lime[(i*5+j)%6]:column[j],t,tone(WHITE,g.range(washed?.913f:.84f,1)));
        put(name,postHead[j],t,tone(WHITE,g.range(.84f,1)),washed?PLASTER:INHERIT);
    }
    auto frieze=[&](int v){
        Mesh m;
        geo::ashlar(m,{0,4.891f,.281f},{.393f,.351f,.125f},LIMESTONE,seed+v,.005f,0xc7beb1);
        for(float strip:{-.128f,0.f,.128f})
            geo::ashlar(m,{strip,4.891f,.339f},{.096f,.332f,.066f},LIMESTONE,seed+v,
                        .011f,0xe7dccd);
        geo::ashlar(m,{0,5.064f,.311f},{.412f,.041f,.13f},LIMESTONE,seed+v,.005f);
        geo::ashlar(m,{0,4.609f,.32f},{.419f,.049f,.11f},LIMESTONE,seed+v,.005f);
        for(int i=0;i<6;i++){
            float x=(i-2.5f)*.063f;
            geo::post(m,{x,4.536f,.344f},{x,4.59f,.344f},.022f,.017f,LIMESTONE,10,.003f);
        }
        return s.addMesh(name,std::move(m));
    };
    MeshId row[2]={frieze(0),frieze(1)};
    for(int i=0;i<=2*n;i++){
        float x=(i-n)*.5f*step;
        put(name,row[g.index(2)],f*at(x,0,0)*scale(h));
    }
    for(int i=0;i<n;i++){
        float l=(i-.5f*n)*step-(i==0?over:0);
        float r=(i+1-.5f*n)*step+(i==n-1?over:0);
        Tint t=tone(0xfff7ee,g.range(.81f,.98f));
        auto lintel=[&](float a,float b,float depth,Tint tint,Mat mat=LIMESTONE){
            if((name==north||name==west)&&mat==LIMESTONE)mat=PLASTER;
            block(name,f,{(l+r)*.5f,h*.5f*(a+b),0},{r-l-.001f,h*(b-a),h*depth},tint,mat);
        };
        lintel(4.22f,4.63f,.63f,t);
        lintel(4.63f,4.68f,.76f,t);
        lintel(4.68f,4.716f,.724f,0xe4bd86,RED_PAINT);
        lintel(4.716f,5.08f,.581f,t);
        lintel(5.08f,5.135f,.82f,t);
        lintel(5.135f,5.27f,.98f,t);
    }
}

// A waiting bench and the longer council seats. Slabs over two dressed
// feet have a projecting lip and a draught through the bottom rail.
void Square::benches(Name name,const Affine& f,float width,bool seats){
    Mesh m;
    for(float side:{-1,1}){
        float x=side*(width*.5f-.27f);
        geo::ashlar(m,{x,.047f,0},{.31f,.094f,.463f},LIMESTONE,g.next(),.012f,0xb9ad9d);
        geo::slab(m,{x+.087f,.084f,-.176f},{x+.087f,.35f,-.214f},{x+.087f,.35f,.215f},
                   {x+.087f,.084f,.178f},.174f,LIMESTONE,.012f,0xece3d9);
        geo::ashlar(m,{x,.324f,0},{.329f,.072f,.448f},LIMESTONE,g.next(),.008f,0xe9ded0);
    }
    geo::ashlar(m,{0,.193f,-.11f},{width-.654f,.124f,.095f},LIMESTONE,g.next(),.01f,0xd0c1ad);
    // A hollow behind the seat nose and a rounded polished bullnose.
    // Repeated use burnishes the middle. The corners are knocked back.
    std::vector<V3> seat;
    for(int j=0;j<=16;j++)for(int k=0;k<=72;k++){
        float x=1-k/36.f;
        float a=clamp((j-.01f)/8.f,0,1)*quarterTurn;
        float h=std::min(1.f,j/8.f);
        float y=.482f-.056f*(1-cosf(a));
        float z=.218f+.055f*sinf(a);
        if(j>=9){
            float b=quarterTurn*(j-8)/8;
            y=.426f-.046f*sinf(b);z=.218f+.055f*cosf(b);
        }
        float chip=.005f*hill((x-.67f)*36)*hill((j-7)*.22f)
                   +.007f*hill((x+.39f)*47)*hill((j-12)*.27f);
        float trim=std::max(0.f,std::abs(x)-.97f);
        seat.push_back({x*(width*.5f-.009f),y+.0006f-.24f*trim-chip*(1-h),
                        z-trim-chip+g.range(-.00049f,.00049f)});
    }
    geo::sheet(m,73,17,seat,.012f,MARBLE,0xe8dac0);
    geo::ashlar(m,{0,.421f,-.006f},{width,.122f,.475f},LIMESTONE,g.next(),.009f,0xf2e9df);
    geo::ashlar(m,{0,.416f,.221f},{width-.044f,.085f,.061f},LIMESTONE,
                g.next(),.008f,0xdecdb2);
    add(name,m,f);
    if(seats)anchor("seat",f,{0,.482f,.045f});
}

// Loads awaiting issue by the stores. Stone blocks are too close to
// ground splash for the bales. Make low cribs for cloth, higher counters
// to handle the pots, with keys outside the legs and pegged top boards.
void Square::stores(const Affine& t,int type,int index){
    using enum props::Item;
    constexpr Name rack="agora.counters",stock="agora.goods";
    Rng wear(seed+8851+index);
    bool low=type==1;
    float y=low?.35f:.806f;
    float width=low?1.85f:2.31f;
    float a=width*.5f-.223f;
    Mesh joints;
    auto timber=[&](V3 p,V3 q,float w,float h){
        V3 axis=normalize(q-p),crossAxis=normalize(cross(axis,fabsf(axis.y)<.92f?Y:Z));
        auto frame=Affine{crossAxis*w,axis*(length(q-p)/2),cross(crossAxis,axis)*h,(p+q)*.5f};
        put(rack,this->timber[wear.index(8)],t*frame,tone(0xd3ab78,wear.range(.67f,1.f)));
    };
    for(float side:{-1,1}){
        float x=side*a;
        timber({x,y-.087f,-.391f},{x,y-.087f,.391f},.101f,.082f);
        for(float s:{-1,1}){
            float z=s*.27f;
            timber({x,.002f,z+s*(low?.028f:.083f)},{x,y-.055f,z},.092f,.087f);
            geo::post(joints,{x-.059f,y-.104f,z},{x+.059f,y-.104f,z},.011f,.008f,DARK_WOOD,11,.001f);
            if(!low){
                timber({x,.289f,z+.05f*s},{x*.627f,y-.087f,z},.069f,.066f);
                geo::post(joints,{x,.315f,z+s*.109f},{x,.315f,z-s*.02f},.009f,.012f,DARK_WOOD,11,.001f);
            }
        }
        timber({x,.158f,-.396f},{x,.158f,.396f},.084f,.084f);
        timber({x+side*.073f,.078f,0},{x+side*.073f,.247f,0},.028f,.046f);
    }
    timber({-a-.112f,.158f,0},{a+.112f,.158f,0},.07f,.075f);
    for(float s:{-1,1})timber({-a,y-.087f,s*.27f},{a,y-.087f,s*.27f},.071f,.068f);
    for(int k=-2;k<=2;k++){
        float z=k*.157f;
        timber({-width*.5f,y-.023f,z},{width*.5f,y-.023f,z},.155f,.046f);
        for(float s:{-a,a})
            geo::post(joints,{s,y-.069f,z},{s,y+.001f,z},.009f,.011f,WOOD,9,.001f,0x966d45);
    }
    add(rack,joints,t);
    auto item=[&](props::Item what,float x,float z,float height,float yaw,float size=1){
        ware.place(what,t*at(x,height,z)*rotY(yaw)*scale(size),stock,wear.next());
    };
    if(low){
        item(Bale,-.48f,.063f,y,-.128f);
        item(Bale,.255f,-.023f,y,.23f,1.106f);
        item(Sack,-1.32f,.017f,0,-.231f);
        if(index%2)item(Sack,-1.64f,-.283f,0,1.35f,.875f);
    }else if(type==2){
        item(Jar,-.74f,.04f,y,.27f,1.18f);
        item(Jug,-.31f,.119f,y,.79f);
        item(Jug,-.23f,-.15f,y,-2.6f,.926f);
        item(Bowl,.13f,.156f,y,.152f);
        item(Jar,.63f,-.064f,y,-.627f,.907f);
        item(Jar,1.461f,.079f,0,.95f,1.12f);
    }else{
        item(Freight,-.72f,-.02f,y,-.377f);
        item(Jug,.01f,.012f,y,.93f);
        item(Bowl,.481f,.15f,y,-.27f,1.1f);
        item(Bowl,.792f,-.07f,y,1.f,.814f);
        item(Freight,1.5f,-.117f,0,-.37f);
        item(Freight,1.776f,.296f,0,.2f,.944f);
    }
}

void Square::range(Name name,const Affine& f,int n,float step){
    bool isNorth=name==north;
    float span=step*n,half=span*.5f;
    float scaleOrder=isNorth?1.f:.944f;
    float h=5.27f*scaleOrder;
    float rise=.186f;
    plinth(name,f,span+1.94f,-11.96f,1.04f,2,rise);
    auto t=f*at(0,2*rise,0);
    float zWall=-7.75f,rear=-11.69f;
    float outer=half+.43f;
    float depth=.391f;
    Tint wash=isNorth?0xf9e5bf:0xffedcc;
    wall(name,t*at(0,0,rear)*rotY(PI),-outer,outer,h,depth,wash);
    // At either open end a tie over one extra shaft carries the gable.
    for(float sign:{-1,1}){
        auto back=t*at(sign*outer,0,rear+depth)*rotY(sign*quarterTurn);
        float end=(zWall-depth-rear-depth);
        wall(name,back,sign<0?0:-end,sign<0?end:0,h,depth,wash);
        auto shaft=t*at(sign*half,0,-3.84f)*scale(scaleOrder);
        put(name,column[g.index(3)],shaft);
        put(name,postHead[g.index(3)],shaft);
        float a=zWall-.11f,b=-.26f*scaleOrder;
        for(int j=0;j<2;j++){
            float z0=j==0?a:-3.84f,z1=j==0?-3.84f:b;
            block(name,t,{sign*half,4.657f*scaleOrder,(z0+z1)*.5f},
                  {.615f,.874f*scaleOrder,z1-z0},0xe8d8c4);
            block(name,t,{sign*half,5.182f*scaleOrder,(z0+z1)*.5f},
                  {.872f,.176f*scaleOrder,z1-z0});
        }
    }
    colonnade(name,t,n,step,scaleOrder,.43f);
    float z=-4.22f;
    float a=-outer;
    int rooms=n/2;
    float width=1.54f;
    for(int j=0;j<rooms;j++){
        float x=step*(2*j+1-.5f*n);
        auto face=t*at(0,0,zWall);
        wall(name,face,a,x-.5f*width,h,depth,wash);
        bool open=j%4==1||j%5==0;
        float right=open?g.range(.4f,1.46f):0;
        float left=open?(j%3==2?.96f:1.49f):0;
        if(j==3||j==(isNorth?6:4)){left=.632f;right=j==3?.137f:1.37f;}
        portal(name,face*at(x,0,0),width,h,depth,wash,left,right);
        if(j>0){
            float d=x-step;
            auto partition=t*at(d+.15f,0,rear+depth)*rotY(quarterTurn);
            wall(name,partition,-(zWall-rear-2*depth),0,h,.30f,0xe3d7bc);
            float side=g.chance(.5f)?1:-1;
            benches(shade,t*at(d+side*.22f,0,zWall+.411f),2.61f+.227f*sinf(j*3.7f),j%2==1);
        }
        // Leave the principal aisle and threshold free to be used.
        if(open){
            benches(shade,t*at(x+1.03f,0,rear+.851f),2.55f,false);
            anchor("person",t,{x-1.22f,0,zWall+.96f},g.range(-.72f,.19f));
        }
        a=x+width*.5f;
    }
    wall(name,t*at(0,0,zWall),a,outer,h,depth,wash);
    for(int j=1;j<rooms;j++){
        float x=step*(2*j-.5f*n);
        roof.post(t*at(x,0,z),name,{h-.411f,.324f,.91f,.91f,g.next()});
    }
    for(int j=0;j<rooms;j++){
        float a=(2*j-.5f*n)*step;
        wood(name,t,{a,h-.205f,z},{a+2*step,h-.205f,z},.32f,.412f);
    }
    // Short cross-bearers tie the open end returns to the inner beam.
    for(float sign:{-1,1})
        block(name,t,{sign*half,4.94f*scaleOrder,z},{.42f,.579f*scaleOrder,1.1f});
    roof.roof(t*at(0,h,(rear+.239f)*.5f),name,
        {span+.86f,.239f-rear,isNorth?.34f:.298f,.465f,false,PLASTER,.397f,-1,
         g.next(),isNorth?0xffffffu:0xe7d6cau,0xecd9c4,wash});
    // Keep the second rank, lamp plinths and the walking line free.
    // Stagger stock between the occupied columns on the front walk.
    for(int i:{2,6,8,n-2}){
        float x=(i-.5f*n)*step;
        int type=i==6?1:i==8?2:i==2?(isNorth?0:2):1;
        stores(t*at(x+(i==6?.41f:-.29f),0,i==8?-1.814f:-2.26f)
                *rotY(.083f*sinf(i+n)),type,i+(isNorth?41:64));
    }
    for(int i:{2,n-2})anchor("lamp",t,{step*(i-.5f*n),0, .68f});
    for(int i:{1,3,4,n-3,n-1})anchor("person",t,{step*(i-.5f*n)-.63f,0,-1.31f},.26f*i);
}

// Council portico facing the crossing. Three banks, separated by corner
// aisles, look towards a single speaker's step just inside the doorway.
void Square::council(){
    auto base=plan(21,68,-quarterTurn);
    plinth(hall,base,17.92f,-8.88f,9.42f,3,.178f);
    auto t=base*at(0,.534f,0);
    constexpr float d=.516f,b=-8.571f,p=8.42f,front=5.34f,h=5.27f;
    constexpr Tint colour=0xffe9c7;
    wall(hall,t*at(0,0,b)*rotY(PI),-p,p,h,d,colour);
    for(float side:{-1,1}){
        auto end=t*at(side*p,0,0)*rotY(side*quarterTurn);
        float a=side>0?-front:b+d;
        for(int i=0;i<3;i++){
            float x=(i-1)*3.8f+side*1.46f;
            wall(hall,end,a,x-.785f,h,d,colour);
            sunlight(hall,end*at(x,0,0),1.57f,h,d,colour,3.15f);
            a=x+.785f;
        }
        wall(hall,end,a,side>0?-b-d:front,h,d,colour);
        // The wall plate continues over a projecting anta at each corner.
        block(hall,t,{side*(p-.274f),4.741f,6.706f},{.531f,1.058f,2.91f},0xf3debd);
        block(hall,t,{side*(p-.274f),5.169f,6.706f},{.713f,.202f,2.91f},0xf3debd);
    }
    auto face=t*at(0,0,front);
    portal(hall,face,3.41f,h,d,colour,1.539f,1.55f);
    for(float sign:{-1,1}){
        auto span=[&](float l,float r){
            wall(hall,face,sign>0?l:-r,sign>0?r:-l,h,d,colour);
        };
        span(1.705f,4.29f);
        sunlight(hall,face*at(sign*5.08f,0,0),1.58f,h,d,colour,1.84f);
        span(5.87f,p-d);
        block(hall,face,{sign*1.92f,1.75f,.077f},{.32f,3.5f,.194f},0xddcebe);
        block(hall,face,{sign*1.92f,.14f,.101f},{.421f,.28f,.277f},0xe3dacf);
        anchor("lamp",face,{sign*3.31f,0,.431f});
    }
    colonnade(hall,t*at(0,0,8.31f),5,3.24f,1.f,.343f);
    // A central bay 8.9 m across leaves all three banks inside the
    // structural frame with sight of the same place on the floor.
    for(float side:{-1,1}){
        for(float x:{-4.45f,4.45f}){
            roof.post(t*at(x,0,side*3.84f-.91f),hall,
                      {h-.409f,.334f,1.135f,1.135f,g.next(),0xd8bfa7});
        }
        float z=side*3.84f-.91f;
        for(auto pair:std::array<std::array<float,2>,3>{{{-8.18f,-4.45f},{-4.45f,4.45f},{4.45f,8.18f}}})
            wood(hall,t,{pair[0],h-.205f,z},{pair[1],h-.205f,z},.41f,.412f,0xe9d4b5);
    }
    roof.roof(t*at(0,h,-.01f),hall,{p*2,17.12f,.294f,.564f,false,PLASTER,.429f,-1,
                                     g.next(),0xf0d1be,0xdfcab4,colour});
    // Raise successive rows on dressed risers. Return short half steps
    // into each corner aisle. Finish with the top landing against the wall.
    for(int bank=0;bank<3;bank++){
        auto row=bank==0?t*at(0,0,-5.21f):t*at((bank==1?-1:1)*5.05f,0,-.93f)
                                            *rotY((bank==1?1:-1)*quarterTurn);
        float span=bank==0?10.92f:8.72f;
        int count=bank==0?4:3;
        for(int i=0;i<3;i++){
            float high=(i+1)*.254f;
            float z=-i*.927f;
            flag(meeting,row,-span*.5f,span*.5f,z-.927f,z,high,high+.04f,1.35f,.91f);
            for(float side:{-1,1}){
                block(meeting,row,{side*(span*.5f+.35f),high*.5f,z-.69f},{.70f,high,.47f},0xe7d6be);
                block(meeting,row,{side*(span*.5f+.35f),(high-.127f)*.5f,z-.224f},
                      {.70f,high-.127f,.451f},0xe2cba9);
            }
            for(int k=0;k<count;k++){
                float pitch=span/count;
                float x=(k+.5f-count*.5f)*pitch;
                benches(meeting,row*at(x,high,z-.63f),pitch-.062f,(i+k)%3==1);
            }
        }
    }
    flag(meeting,t,-1.02f,1.02f,.68f,2.36f,.223f,.27f,1.01f,.83f);
    flag(meeting,t,-.73f,.73f,2.36f,2.69f,.114f,.19f,1.5f,.33f);
    anchor("person",t,{0,.223f,1.455f},PI);
    // The clerk sits to the left of the speaker. Jointed trestle table,
    // corded wax diptych, stylus and the bowl receiving the voting stones.
    auto desk=t*at(2.647f,0,1.514f);
    benches(meeting,desk*at(0,0,-.663f),1.42f,false);
    Mesh details;
    for(float side:{-1,1}){
        for(float leg:{-1,1}){
            float x=.565f*side;
            wood(meeting,desk,{x,0,.317f*leg},{x,.716f,.16f*leg},.071f,.084f);
            V3 p{x,.24f,.264f*leg};
            geo::post(details,p-X*.047f,p+X*.047f,.012f,.012f,DARK_WOOD,9,.002f);
        }
        wood(meeting,desk,{side*.565f,.243f,-.293f},{side*.565f,.243f,.293f},.062f,.078f);
        wood(meeting,desk,{side*.565f,.692f,-.332f},{side*.565f,.692f,.332f},.082f,.084f);
    }
    wood(meeting,desk,{-.655f,.241f,0},{.655f,.241f,0},.068f,.092f);
    for(int i=-2;i<=2;i++){
        wood(meeting,desk,{-.768f,.758f,.137f*i},{.768f,.758f,.137f*i},.136f,.048f);
        for(float sign:{-1,1}){
            V3 p{sign*.565f,.758f,.137f*i};
            geo::post(details,p-Y*.059f,p+Y*.025f,.007f,.008f,DARK_WOOD,8,.001f);
        }
    }
    for(int i=0;i<2;i++){
        V3 c{-.247f+i*.163f,.789f,.024f};
        geo::block(details,c,{.157f,.014f,.232f},WOOD,.003f);
        geo::block(details,c+Y*.008f,{.133f,.005f,.198f},LEATHER,.001f,0x9b7652);
        for(float sign:{-1,1}){
            geo::block(details,c+V3{sign*.073f,.01f,0},{.011f,.009f,.23f},WOOD,.001f);
            geo::block(details,c+V3{0,.01f,sign*.108f},{.137f,.009f,.015f},WOOD,.001f);
        }
        for(int line=0;line<(i?3:6);line++){
            V3 p=c+V3{-.052f,.0106f,-.079f+.023f*line};
            int n=(7*line+5*i+2)%11+1;
            for(int k=0;k<n;k++){
                V3 a=p+X*(.0081f*k);
                geo::tube(details,{{a,.00031f},{a+Z*.004f,.00078f},
                          {a+Z*.012f+X*.0016f,.00026f}},LEATHER,6,0x513524);
            }
        }
    }
    for(float sign:{-1,1}){
        V3 p{-.165f,.8f,sign*.077f+.024f};
        geo::tube(details,{{p-X*.017f-Y*.009f,.002f},{p-X*.012f+Y*.007f,.002f},
                           {p+X*.009f+Y*.009f,.002f},{p+X*.015f-Y*.009f,.002f}},LEATHER);
    }
    geo::post(details,{-.34f,.787f,-.161f},{-.127f,.787f,-.126f},.006f,.001f,BRONZE,10,.0005f);
    for(int k=0;k<3;k++)for(int i=0;i<(k==0?1:k==1?6:12);i++){
        float a=i*TAU/(6.f*std::max(1,k))+k*.38f;
        float r=k*.038f+.001f*sinf(i*3.6f);
        float floor=k==0?.03f:k==1?.0303f:.036f;
        geo::ellipsoid(details,{.381f+r*cosf(a),.782f+floor+.0106f,.031f+r*sinf(a)},
                       {.017f,.011f,.015f},i%3?MARBLE:CRAG,16,8);
    }
    add(meeting,details,desk);
    ware.place(props::Item::Bowl,desk*at(.381f,.782f,.031f),meeting,g.next());
}

// The bronze heads sit in two bored limestone panels under a continuous
// stone lintel. Construct a hollow sleeve and a complete open throat.
// In this coordinate system the nozzle is at (0,0,.39), facing +Z.
void Square::lion(const Affine& f){
    Mesh bronze;
    auto ring=[&](std::initializer_list<geo::Ring> section,Mat mat,Tint tone=WHITE){
        Mesh m;
        geo::lathe(m,{},section,mat,48,tone);
        geo::append(bronze,m,rotX(quarterTurn));
    };
    ring({{-.82f,.061f},{-.79f,.068f},{-.74f,.068f},{-.73f,.059f},{.04f,.059f},
          {.21f,.048f},{.359f,.041f},{.381f,.047f},{.397f,.046f},{.398f,.032f},
          {.382f,.029f},{.191f,.033f},{-.745f,.042f},{-.82f,.048f}},BRONZE);
    ring({{.01f,.191f},{.021f,.243f},{.034f,.259f},{.046f,.26f},{.061f,.251f},
          {.056f,.231f},{.081f,.228f},{.101f,.209f},{.123f,.058f},{.01f,.058f}},BRONZE);
    // Relief modelled from the drilled mouth outwards. Cut the two
    // eye sockets into a continuous brow, crease the muzzle above the
    // canines and turn the fluted beard under the lower lip.
    auto relief=[](float x,float y){
        float r=std::hypot(x/.182f,(y-.036f)/.218f);
        float ux=std::abs(x);
        auto mound=[&](float a,float b,float w,float h){
            return expf(-sq((ux-a)/w)-sq((y-b)/h));
        };
        float z=.116f+.119f*sqrtf(hill(r));
        z+=.043f*mound(.084f,.175f,.084f,.048f);
        z+=.048f*mound(0,.178f,.049f,.079f);
        z-=.048f*mound(.086f,.132f,.046f,.029f);
        z+=.068f*mound(.018f,.112f,.038f,.052f);
        z+=.085f*mound(.056f,.047f,.065f,.045f);
        z+=.037f*mound(.106f,.073f,.049f,.058f);
        z-=.028f*mound(.087f,.073f,.032f,.009f);
        z-=.038f*mound(.113f,.017f,.017f,.051f);
        z-=.049f*mound(.086f,-.021f,.052f,.028f);
        z+=.091f*mound(.014f,-.107f,.079f,.062f);
        z+=.045f*mound(.049f,-.066f,.051f,.018f);
        z+=.006f*mound(.052f,-.121f,.078f,.039f)*cosf(359*x-2.4f*y);
        z-=.015f*mound(0,.052f,.007f,.043f);
        z+=.006f*sinf(288*y-18*ux)*mound(.067f,.209f,.058f,.073f);
        z+=.0014f*sinf(249*x+39*y)*sinf(186*y-58*x);
        return z;
    };
    constexpr int segments=155,steps=66;
    auto face=[&](int i,int j){
        float a=i*TAU/segments,k=j/float(steps);
        float x=mix(.044f,.182f,k)*cosf(a);
        float y=.036f*k+mix(.044f,.218f,k)*sinf(a);
        float h=relief(x,y);
        return V3{x,y,h};
    };
    auto normal=[&](V3 p){
        return normalize(V3{relief(p.x-.0007f,p.y)-relief(p.x+.0007f,p.y),
                            relief(p.x,p.y-.0007f)-relief(p.x,p.y+.0007f),.0014f});
    };
    for(int i=0;i<segments;i++){
        V3 a=face(i,0),d=face(i+1,0);
        V3 u=a,v=d;u.z=v.z=.104f;
        bronze.quad(u,a,d,v,BRONZE,0x887766);
        for(int j=1;j<=steps;j++){
            V3 b=face(i,j),c=face(i+1,j);
            bronze.smooth(a,b,c,normal(a),normal(b),normal(c),BRONZE);
            bronze.smooth(a,c,d,normal(a),normal(c),normal(d),BRONZE);
            a=b;d=c;
        }
        V3 b=a,c=d;b.z=c.z=.104f;
        bronze.quad(a,b,c,d,BRONZE,0x887766);
        bronze.quad(u,v,c,b,BRONZE);
    }
    // The locks vary in depth, pitch, curvature and length. Pierce the
    // recesses beneath them so the lower ones cast separate shadows.
    for(int i=0;i<39;i++){
        float a=TAU*(i+g.range(-.08f,.09f))/39;
        float r=g.range(.236f,.283f);
        V3 axis{cosf(a),sinf(a),0},curve{-axis.y,axis.x,0};
        V3 d=curve*(axis.x>0?-.016f:.016f);
        geo::tube(bronze,{{axis*.127f+Z*.159f,.024f},{axis*.181f+Z*.139f+d,.029f},
                          {axis*.217f+Z*.111f+d*.72f,.019f},
                          {axis*r+Z*.074f-d,.003f}},BRONZE,11,tone(0xbfa379,g.range(.69f,1)));
    }
    auto detail=[&](V3 p,V3 size,Tint colour=0xeac698){
        geo::ellipsoid(bronze,p,size,BRONZE,23,14,colour);
    };
    geo::tube(bronze,{{{-.051f,.095f,.289f},.012f},{{-.024f,.086f,.304f},.026f},
                       {{0,.078f,.309f},.033f},{{.024f,.086f,.304f},.026f},
                       {{.051f,.095f,.289f},.012f}},BRONZE,20,0x806444);
    for(float side:{-1,1}){
        detail({side*.144f,.176f,.126f},{.057f,.052f,.033f},0x997554);
        geo::tube(bronze,{{{side*.107f,.179f,.153f},.021f},{{side*.136f,.212f,.148f},.016f},
                           {{side*.172f,.217f,.151f},.016f},{{side*.192f,.197f,.153f},.015f},
                           {{side*.19f,.164f,.164f},.014f},{{side*.136f,.135f,.172f},.022f}},BRONZE,14);
        detail({side*.03f,.089f,.323f},{.012f,.008f,.009f},0x4d3423);
        detail({side*.087f,.133f,.218f},{.036f,.023f,.028f},0xedd5af);
        detail({side*.087f,.134f,.245f},{.009f,.011f,.005f},0x59432e);
        geo::tube(bronze,{{{side*.022f,.132f,.221f},.013f},{{side*.048f,.138f,.247f},.013f},
                           {{side*.087f,.151f,.244f},.011f},{{side*.126f,.153f,.216f},.011f},
                           {{side*.143f,.146f,.153f},.009f}},BRONZE,13);
        geo::tube(bronze,{{{side*.034f,.126f,.216f},.009f},{{side*.048f,.131f,.243f},.008f},
                           {{side*.087f,.117f,.241f},.008f},{{side*.132f,.146f,.187f},.009f}},BRONZE,12);
        geo::tube(bronze,{{{side*.077f,.025f,.264f},.02f},{{side*.079f,-.025f,.272f},.013f},
                           {{side*.067f,-.051f,.272f},.002f}},BRONZE,12);
        for(int j=0;j<9;j++){
            float a=(j-3)*.039f;
            float wy=.098f*cosf(a*6.6f);
            geo::tube(bronze,{{{side*.107f,a,.201f},.011f},
                        {{side*.124f,a-.03f,.152f+wy*.73f},.012f},
                        {{side*.166f,a-.064f,.166f},.009f},
                        {{side*.198f,a-.080f,.105f},.001f}},BRONZE,9,0xc7b597);
        }
        for(int line=0;line<3;line++)for(int dot=0;dot<4;dot++){
            float x=side*(.047f+dot*.012f+.004f*(line%2));
            float y=.028f+line*.012f;
            detail({x,y,relief(x,y)-.0012f},{.0036f,.0036f,.004f},0x544331);
        }
    }
    add(mouths,bronze,f);
}

// The foot of the jar nests inside a dished stop, kept above water.
// A key turned in the shaft sockets into both stones. Two courses of
// bedding show at the neck. Grooves break the wet collar at the foot.
void jarSeat(Mesh& m,V3 p){
    Rng wear(seed+288);
    geo::lathe(m,p,{{.132f,.216f},{.148f,.227f},{.173f,.226f},
         {.183f,.209f},{.186f,.201f}},LIMESTONE,12,0xae9e7f);
    geo::lathe(m,p,{{.181f,.197f},{.188f,.192f},{.219f,.191f},
         {.231f,.171f},{.235f,.142f},{.247f,.141f}},MARBLE,12,0xcdba94);
    geo::lathe(m,p,{{.23f,.106f},{.244f,.118f},{.249f,.131f},
         {.258f,.135f},{.269f,.13f},{.273f,.12f},{.285f,.115f},
         {.424f,.092f},{.466f,.095f},{.489f,.1f},{.505f,.119f},
         {.508f,.125f},{.52f,.126f},{.529f,.119f},{.54f,.108f}},LIMESTONE,16,0xe1d3b2);
    geo::lathe(m,p,{{.524f,.111f},{.529f,.142f},{.536f,.165f},{.557f,.178f},
         {.579f,.179f},{.591f,.165f},{.599f,.135f},{.597f,.114f},
         {.591f,.105f},{.59f,.093f}},MARBLE,48,0xf0d7ae);
    for(int k=0;k<2;k++){
        std::vector<geo::Knot> edge;
        for(int i=0;i<=80;i++){
            float a=(i%80)*TAU/80;
            float r=k==0?.219f:.123f;
            edge.push_back({p+rotY(a).z*r+Y*(k==0?.15f:.529f),k==0?
                       wear.range(.013f,.023f):wear.range(.004f,.007f)});
        }
        edge.back()=edge.front();
        geo::tube(m,edge,LIMESTONE,9,k==0?0x807560:0x978363);
    }
    // The dish drains radially through rubbed channels in its lip.
    for(int i=0;i<6;i++){
        float a=TAU*(i+.25f)/6;
        V3 d=rotY(a).z;
        geo::tube(m,{{p+d*.112f+Y*.596f,.0027f},{p+d*.128f+Y*.598f,.0035f},
                     {p+d*.157f+Y*.593f,.004f},{p+d*.169f+Y*.585f,.0023f}},
                  LIMESTONE,9,0xb8a77d);
    }
}

// Copings rub through where people reach in repeatedly. The harder
// arrises at each joint survive while the middle develops a hollow.
void wornCap(Mesh& m,float x,float halfWidth,int row){
    Rng r(seed+1874+row);
    float shift=r.range(-.27f,.27f),phase=r.range(0,TAU);
    V3 profile[]={{0,.58f,-.101f},{0,.582f,-.116f},{0,.593f,-.129f},{0,.63f,-.132f},
                  {0,.657f,-.131f},{0,.671f,-.119f},{0,.676f,-.078f},
                  {0,.677f,.011f},{0,.676f,.081f},{0,.672f,.116f},
                  {0,.661f,.134f},{0,.62f,.137f},{0,.597f,.134f},
                  {0,.586f,.124f},{0,.58f,.089f}};
    constexpr int N=std::size(profile);
    V3 previous[N],q[N];
    for(int j=0;j<=54;j++){
        float u=j/27.f-1,dx=u*halfWidth;
        float worn=hill((dx-shift)/.31f)*hill(u);
        float flake=hill((dx+.174f)*26)+.91f*hill((dx-.093f)*38);
        float chamfer=sq(std::max(0.f,1-27*(1-std::abs(u))));
        for(int k=0;k<N;k++){
            q[k]=V3{x+dx,0,-2.044f}+profile[k];
            q[k].y-=(.011f*worn+.007f*chamfer)*hill((k-8)*.208f);
            q[k].y+=.0015f*sinf(13*dx+phase+k*.21f)+r.range(-.0009f,.0009f);
            q[k].z-=.006f*worn*hill((k-10)*.234f)+.01f*flake*hill((k-11)*.32f);
            q[k].z-=profile[k].z*.076f*chamfer;
        }
        for(int k=0;k<N;k++){
            int next=(k+1)%N;
            if(j>0)m.quad(previous[k],previous[next],q[next],q[k],MARBLE,
                         tone(0xe4d1ac,1.f-.1f*worn+.023f*sinf(k+phase)));
            V3 c{x+dx,.622f,-2.044f};
            if(j==0)m.tri(c,q[next],q[k],MARBLE,0xbfad8d);
            if(j==54)m.tri(c,q[k],q[next],MARBLE,0xbfad8d);
        }
        std::copy_n(q,N,previous);
    }
}

// Motion is sampled about each flying droplet's own centre. The long
// direction follows velocity, including descent. During the reset the
// droplet is submerged, not visible on the return leg.
void Square::splash(const Affine& f,V3 p,int count,float reach,float power,uint32_t salt){
    Rng spray(seed+salt);
    Mesh m;
    geo::lathe(m,{},{{-.006f,.0011f},{-.005f,.0024f},{-.003f,.0032f},
           {-.001f,.0037f},{.001f,.0036f},{.003f,.0031f},{.0047f,.0021f},
           {.0059f,.0007f}},WATER,11);
    MeshId bead=s.addMesh(stream,std::move(m));
    for(int i=0;i<count*2/3;i++){
        float angle=spray.range(0,TAU);
        V3 radial=rotY(angle).z;
        V3 along=rotY(angle).x;
        float height=power*spray.range(.014f,.105f);
        float run=reach*spray.range(.029f,.196f);
        float size=std::max(.446f,std::min(1.16f,power))*spray.range(.338f,1.17f);
        float time=sqrtf(8*height/9.81f);
        float critical=std::min(.011f,.52f*height);
        std::vector<Affine> frames;
        for(int k=0;k<32;k++){
            float t=std::min(1.f,k/24.f);
            float h=4*height*t*(1-t)-critical;
            V3 centre=p+radial*(reach*.013f+run*t)+Y*h;
            float scale=size;
            if(k>=24){
                centre=p+radial*(reach*.013f+run*(32-k)/8.f)-Y*critical;
                scale*=.08f;
            }
            V3 axis=normalize(radial*run+Y*(4*height*(1-2*t)));
            float stretch=.692f+.54f*sq(1-2*t)+.164f*sinf(3*angle+18*t);
            frames.push_back(Affine{along*scale,axis*(scale*stretch),cross(along,axis)*scale,centre});
        }
        auto id=s.place(bead,f,INHERIT,WHITE,{},stream);
        s.animate(id,frames,.75f/time,spray.range(0,TAU));
    }
    // A sheet of ejecta thins and draws into a tongue. At break-up
    // the head continues along the original ballistic arc, leaving
    // the base to contract below the surface. Stagger successive arcs
    // so that low and open sides of the crown exchange positions.
    int groups=count>=50?15:9;
    for(int i=0;i<groups;i++){
        float a=TAU*(i+spray.range(-.41f,.59f))/groups;
        float width=reach*spray.range(.0062f,.0141f);
        float base=reach*spray.range(.011f,.024f);
        float height=power*spray.range(.019f,.062f);
        float run=reach*spray.range(.034f,.136f);
        float curl=width*spray.range(-.66f,.85f);
        float size=spray.range(.52f,1.01f)*sqrtf(power);
        float flight=sqrtf(8*height/9.81f);
        float phase=spray.range(0,TAU);
        float radius=sqrtf(power)*.0014f;
        float split=spray.range(.16f,.289f);
        float stop=split+spray.range(.23f,.48f);
        Mesh tongue;
        std::vector<V3> skin;
        for(int j=0;j<=14;j++)for(int k=-7;k<=7;k++){
            float v=j/14.f,u=k/7.f;
            float span=mix(1.f,.094f,sqrtf(v));
            float x=u*width*span+curl*v*v;
            float y=v*(1-.28f*u*u+.031f*sinf(7*u+a)*u);
            float rim=width*(.32f*(1-v)*u*u-.26f*sinf(v*PI)+.09f*sinf(v*8+a)*u);
            skin.push_back({x,y,rim});
        }
        geo::sheet(tongue,15,15,skin,radius,WATER);
        std::vector<Affine> plumes,drops;
        auto frame=rotY(a);
        V3 dir=frame.z,along=frame.x;
        V3 source=p+dir*base-Y*(.008f*power);
        constexpr int keys=48;
        float hz=.75f/flight;
        for(int k=0;k<keys;k++){
            float u=k/36.f;
            float loss=sCurve((u-split)/(stop-split));
            float growth=sCurve(u*7);
            float widthFactor=.22f+.78f*growth-.12f*loss;
            float h=std::max(.00031f,4*height*u*(1-u)*(1-loss));
            float offset=run*std::min(u,.74f)*(1-loss);
            V3 root=source+dir*(.011f*reach*loss*(1-sCurve((u-.85f)*3)));
            plumes.push_back({along*widthFactor,Y*h+dir*offset,dir,root});
            float t=std::min(1.f,u);
            V3 pos=source+dir*(run*t)+Y*(4*height*t*(1-t))+along*curl;
            if(k>=36)pos=source+(dir*run+along*curl)*((48-k)/12.f);
            V3 axis=normalize(dir*run+Y*(4*height*(1-2*t)));
            float r=size*(.05f+.95f*sCurve((u-split+.065f)*17.f)*(1-sCurve((u-.97f)*13)));
            float stretch=.7f+.62f*sq(1-2*t)+.19f*sinf(15*u+a);
            drops.push_back({along*r,axis*(r*stretch),cross(along,axis)*r,pos});
        }
        auto id=s.place(s.addMesh(stream,std::move(tongue)),f,INHERIT,WHITE,{},stream);
        s.animate(id,plumes,hz,phase);
        id=s.place(bead,f,INHERIT,WHITE,{},stream);
        s.animate(id,drops,hz,phase);
    }
}

// Portions of the film leave the rolled lip with different speeds.
// Draw out each drop in the direction of motion, growing from the
// water at release and rejoining it under the receiving surface.
void Square::runoff(const Affine& f,V3 lip,V3 foot,int count,float spread,uint32_t salt){
    Rng rng(seed+42359+salt);
    Mesh drop;
    geo::lathe(drop,{},{{-.0045f,.0006f},{-.0038f,.0022f},{-.0028f,.0034f},
          {0,.0035f},{.002f,.0031f},{.004f,.0016f},{.006f,.0004f}},WATER,12);
    auto id=s.addMesh(stream,std::move(drop));
    V3 line=foot-lip;
    float high=-line.y;
    line.y=0;
    V3 across=normalize(cross(Y,line));
    float duration=sqrtf(2*high/9.81f);
    for(int i=0;i<count;i++){
        float strand=rng.range(-1.f,1.f);
        float r=rng.range(.48f,1.19f);
        V3 start=lip+across*(strand*spread);
        V3 run=line*rng.range(.887f,1.092f)+across*(spread*(rng.range(-.45f,.46f)-.24f*strand));
        std::vector<Affine> cycle;
        for(int k=0;k<48;k++){
            float u=k/36.f;
            V3 p=start+run*u-Y*(high*u*u);
            float size=r*(.034f+.966f*sCurve(u*7)*(1-sCurve((u-.952f)*19)));
            if(k>36)p=start+(run-Y*high)*(48-k)/12.f;
            V3 axis=normalize(run-Y*(2*high*u));
            V3 side=normalize(cross(across,axis));
            cycle.push_back({across*size,axis*(size*(.92f+2.7f*u)),side*size,p});
        }
        auto place=s.place(id,f,INHERIT,WHITE,{},stream);
        s.animate(place,cycle,.75f/duration,rng.range(0,TAU));
    }
}

// A full hydria rising just to the rolled lip. A little water clings
// to the near side of the rim then detaches in fine runs from the bead.
void Square::fill(const Affine& f,V3 jar){
    Mesh m;
    constexpr float y=1.068f;
    auto surface=[&](float x,float z){
        float r=hypotf(x,z),a=atan2f(x,z);
        float phase=231*r+1.12f*cosf(3*a)+.49f*cosf(7*a);
        float ripple=.0016f*sinf(phase)*sCurve(r/.024f);
        float dimple=-.004f*expf(-sq(r/.011f))+.002f*expf(-sq((r-.022f)/.012f));
        float curve=.0042f*expf(-sq((r-.088f)/.0047f));
        return jar+V3{x,y+dimple+curve+ripple,z};
    };
    auto normalAt=[&](V3 p){
        V3 v=p-jar;
        V3 x=surface(v.x+.0003f,v.z)-surface(v.x-.0003f,v.z);
        V3 z=surface(v.x,v.z+.0003f)-surface(v.x,v.z-.0003f);
        return normalize(cross(z,x));
    };
    V3 centre=surface(0,0);
    for(int k=0;k<88;k++){
        float a=TAU*k/88,b=TAU*((k+1)%88)/88;
        V3 u=rotY(a).z,v=rotY(b).z;
        V3 left=centre,right=centre;
        for(int j=1;j<=36;j++){
            float radius=.0025f*j;
            V3 p=surface(u.x*radius,u.z*radius),q=surface(v.x*radius,v.z*radius);
            m.smooth(left,p,q,normalAt(left),normalAt(p),normalAt(q),WATER);
            if(j>1)m.smooth(left,q,right,normalAt(left),normalAt(q),normalAt(right),WATER);
            left=p;right=q;
        }
    }
    for(int side:{-1,1}){
        float a=side<0?-.49f:1.691f;
        // Leave one side of the film attached to the wet pottery and
        // draw a thin tongue clear of the lip on the other side.
        std::vector<V3> run;
        for(int j=0;j<=45;j++){
            float u=std::min(1.f,j/8.f),v=std::max(0.f,(j-8)/37.f);
            float height=1.069f-u*.008f-.518f*v*v;
            float width=mix(.233f,.066f,std::sqrt(v));
            for(int k=-7;k<=7;k++){
                float w=k/7.f;
                float z=.083f+.027f*u+.136f*v+(.005f*cosf(k*.89f+3*v)+
                              .007f*w*v+.004f*sinf(9*v+k*.7f))*u;
                run.push_back(jar+rotY(a-width*w+.013f*sinf(14*v)).z*z+Y*height);
            }
        }
        geo::sheet(m,15,46,run,.0023f,WATER);
        runoff(f,jar+rotY(a).z*.107f+Y*1.062f,
               jar+rotY(a).z*.245f+Y*.543f,22,.017f,1722+side);
        splash(f,jar+rotY(a).z*.245f+Y*.56f,18,.34f,.32f,1072+side);
    }
    add(stream,m,f);
    splash(f,jar+Y*y,31,.277f,.39f,9626);
}

void Square::water(const Affine& f){
    Mesh drop;
    geo::ellipsoid(drop,{},{.007f,.009f,.007f},WATER,11,7);
    MeshId bead=s.addMesh(stream,std::move(drop));
    Mesh m;
    constexpr float surface=.56f;
    constexpr float lip=-2.94f;
    constexpr float speed=.744f;
    auto travel=[](float y){return (std::sqrt(.32f*.32f+19.62f*(1.32f-y))-.32f)/9.81f;};
    auto pointJet=[&](float x,float t){return V3{x,1.32f-t*(.32f+4.905f*t),lip+speed*t};};
    float jetX=1.42f;
    V3 centre=pointJet(jetX,travel(surface));
    Rng water(seed+662);
    for(float x:{-jetX,jetX}){
        float stop=travel(x<0?1.049f:surface-.026f);
        std::vector<geo::Knot> spurt;
        for(int j=0;j<=86;j++){
            float u=float(j)/86;
            float t=mix(-.013f,stop,u);
            float radius=.022f*std::sqrt(.802f/std::hypot(speed,.32f+9.81f*t));
            V3 centre=pointJet(x,t);
            centre.x+=.0018f*sinf(36*u+x)*u;
            centre.z+=.0012f*cosf(26*u-x)*u;
            spurt.push_back({centre,radius*(1+.096f*cosf(3*x+28*u)+water.range(-.04f,.04f))});
        }
        geo::tube(m,spurt,WATER,19);
        if(x<0){
            V3 jar=pointJet(x,travel(1.068f));
            jar.y=0;
            Mesh pillar;
            jarSeat(pillar,jar);
            add(basin,pillar,f);
            ware.place(props::Item::Hydria,f*translate(jar+Y*.59f)*rotY(-.62f),jars,seed);
            fill(f,jar);
        }
        // Lobes in the stream accelerate with the free jet and taper
        // at the edges. The end of the cycle returns inside the core.
        for(int j=0;j<18;j++){
            std::vector<Affine> cycle;
            float phase=water.range(0,TAU),spin=water.range(0,TAU);
            float size=water.range(.41f,1.17f);
            for(int k=0;k<32;k++){
                float u=k/31.f;
                float t=stop*u;
                float r=size*std::min(1.f,.04f+12*std::min(u,1-u));
                float swell=std::min(1.f,18*std::min(u,1-u));
                V3 d=rotY(spin+u).z;
                auto axis=rotX(PI-atan2f(speed,.32f+9.81f*t));
                V3 p=pointJet(x,t)+d*((.017f-.006f*u)*swell);
                cycle.push_back(translate(p)*axis*scale({r,r*(1.08f+1.61f*u),r}));
            }
            for(int k=1;k<21;k++)
                cycle.push_back(translate(pointJet(x,stop*(1-k/21.f)))*scale(.022f));
            auto id=s.place(bead,f,INHERIT,WHITE,{},stream);
            s.animate(id,cycle,31.f/(52*stop),phase);
        }
    }
    // Use sub-centimetre cells around the actual point of impact. A
    // lobed crown rims the central dimple. Rings refract off the wall.
    auto wave=[&](float x,float z){
        float u=x-centre.x,v=z-centre.z;
        float r=hypotf(u,v);
        float a=atan2f(u,v);
        float lobe=.0035f*cosf(a*7)+.0021f*sinf(13*a);
        float crater=-.013f*expf(-sq(r/.018f))+
            expf(-sq((r-.027f-lobe)/.014f))*(.006f+.92f*lobe);
        float phase=.51f*sinf(x*14+z*17)+.36f*cosf(z*23);
        float ripple=.0037f*sinf(r*67.f-1.4f+phase)*expf(-3.4f*r);
        float echo=.0016f*cosf(89.f*hypotf(u,v+.071f))*.49f;
        return V3{x,surface+crater+ripple+echo+.001f*cosf(9*x)*sinf(17*z),z};
    };
    auto ripple=[&](V3 p){
        return normalize(cross(wave(p.x,p.z+.001f)-wave(p.x,p.z-.001f),
                               wave(p.x+.001f,p.z)-wave(p.x-.001f,p.z)));
    };
    auto axis=[](float c,float left,float right){
        std::vector<float> s{left};
        for(auto [end,d]:{std::pair{c-.097f,.027f},std::pair{c+.097f,.00235f},std::pair{right,.027f}}){
            float start=s.back();int n=std::ceil((end-start)/d);
            for(int i=1;i<=n;i++)s.push_back(mix(start,end,i/float(n)));
        }
        return s;
    };
    auto xs=axis(centre.x,-2.563f,2.563f),zs=axis(centre.z,-3.34f,-2.124f);
    for(size_t k=1;k<zs.size();k++)for(size_t i=1;i<xs.size();i++){
        V3 a=wave(xs[i-1],zs[k-1]),b=wave(xs[i-1],zs[k]),c=wave(xs[i],zs[k]),d=wave(xs[i],zs[k-1]);
        m.smooth(a,b,c,ripple(a),ripple(b),ripple(c),WATER);
        m.smooth(a,c,d,ripple(a),ripple(c),ripple(d),WATER);
    }
    add(stream,m,f);
    splash(f,centre,106,1,1,2668);
}

// The right cheek of the basin stops short twice, at the sill of the
// overflow and at the head of the stone chute. Carry the fall out under
// a removable grid where it enters a soakaway at the foot of the wall.
void Square::conduit(const Affine& f){
    Mesh m;
    geo::block(m,{0,.072f,-2.655f},{5.464f,.144f,1.361f},WET_ROCK,.014f,0xbccba9);
    geo::block(m,{0,.386f,-2.118f},{5.388f,.495f,.073f},LIMESTONE,.006f,0xb8c3a6);
    // The seam between the blocks receives a continuous hydraulic render.
    // Round the arris at the junction of the lining and the bottom course.
    for(float side:{-1,1}){
        geo::block(m,{side*2.572f,.344f,-2.718f},{.072f,.411f,1.178f},LIMESTONE,.004f,0xbec4ae);
        geo::tube(m,{{{side*2.53f,.15f,-3.276f},.035f},{{side*2.53f,.15f,-2.127f},.035f}},
                   LIMESTONE,18,0xc6c6a8);
    }
    for(float z:{-3.275f,-2.157f})
        geo::tube(m,{{{-2.533f,.15f,z},.035f},{{2.533f,.15f,z},.035f}},LIMESTONE,18,0xc6c6a8);
    for(int i=0;i<6;i++){
        float x=(i-2.5f)*.91f;
        geo::ashlar(m,{x,.369f,-2.052f},{.909f,.471f,.196f},LIMESTONE,g.next(),.007f,
                    tone(0xe8dbbc,g.range(.72f,.94f)));
        wornCap(m,x,.453f,i);
        geo::ashlar(m,{x,.092f,-2.03f},{.91f,.184f,.263f},LIMESTONE,g.next(),.011f,0xbaa994);
    }
    geo::ashlar(m,{-2.64f,.37f,-2.735f},{.205f,.475f,1.18f},LIMESTONE,g.next(),.011f,0xd9c7a9);
    geo::ashlar(m,{-2.64f,.634f,-2.752f},{.266f,.086f,1.157f},MARBLE,g.next(),.015f,0xd9ccb7);
    geo::ashlar(m,{2.64f,.33f,-2.735f},{.205f,.402f,1.18f},LIMESTONE,g.next(),.009f,0xd9c7a9);
    // Half-lapped returns against the front coping, stone cheeks
    // flanking the outlet and two projecting keys beneath the chute.
    for(float side:{-1,1}){
        geo::ashlar(m,{2.64f,.596f,-2.735f+side*.346f},{.266f,.162f,.481f},
                    MARBLE,g.next(),.013f,0xd9ccb7);
        geo::ashlar(m,{2.88f,.54f,-2.735f+side*.124f},{.354f,.105f,.063f},
                    LIMESTONE,g.next(),.009f,0xcdbc9e);
        geo::ashlar(m,{2.871f,.582f,-2.735f+side*.124f},{.389f,.038f,.081f},
                    MARBLE,g.next(),.008f,0xd8c296);
        float z=-2.735f+side*.086f;
        geo::slab(m,{2.716f,.46f,z+.032f},{2.716f,.234f,z+.032f},
              {2.789f,.234f,z+.032f},{3.021f,.46f,z+.032f},.064f,LIMESTONE,.009f);
        geo::ashlar(m,{side*2.592f,.324f,-1.957f},{.238f,.563f,.389f},
                    LIMESTONE,g.next(),.016f,0xe4d6b2);
        geo::ashlar(m,{side*2.592f,.125f,-1.919f},{.274f,.25f,.446f},
                    LIMESTONE,g.next(),.019f,0xc4a98a);
    }
    for(float x:{-1.817f,0.f,1.817f}){
        geo::ashlar(m,{x,.091f,-1.908f},{.338f,.182f,.261f},
                   LIMESTONE,g.next(),.017f,0xd6c099);
        geo::slab(m,{x+.116f,.171f,-1.831f},{x+.116f,.171f,-1.992f},
                     {x+.116f,.505f,-1.992f},{x+.116f,.505f,-1.916f},
                     .232f,LIMESTONE,.012f,0xdfcaab);
    }
    geo::ashlar(m,{2.838f,.493f,-2.735f},{.412f,.084f,.241f},WET_ROCK,g.next(),.006f);
    geo::ashlar(m,{2.868f,.455f,-2.735f},{.413f,.058f,.349f},LIMESTONE,g.next(),.008f,0xdbbf97);
    // A dressed saddle makes a continuous bed beneath the water.
    std::vector<V3> throat;
    for(int i=0;i<=21;i++)for(int k=-9;k<=9;k++){
        float u=i/21.f,v=k/9.f;
        throat.push_back({2.492f+.551f*u,.549f-.025f*u+.023f*sq(sq(v))-.006f*hill(u*3),
                      -2.735f+v*(.129f-.036f*u)});
    }
    geo::sheet(m,19,22,throat,.017f,MARBLE,0xaf9c77);
    add(basin,m,f);
    auto t=f*at(0,0,-2.735f);
    auto waterline=[](float x){return .114f-.026f*(x-2.734f);};
    // Fall in a long U-cut through the wall. Bed the removable bronze
    // screen on two runners pinned through the inset edges of the stones.
    constexpr float joints[]={2.733f,3.271f,3.991f,4.451f,5.217f,5.799f,6.356f};
    for(int i=0;i<6;i++){
        float l=joints[i],r=joints[i+1];
        float x=(l+r)/2;
        geo::slab(m,{l,waterline(l)-.023f,.178f},{l,-.013f,.178f},
                     {r,-.013f,.178f},{r,waterline(r)-.023f,.178f},.356f,LIMESTONE,.004f,0x98aaa4);
        for(float sign:{-1,1}){
            float height=i<3?.181f:i==3?.156f:.141f;
            geo::ashlar(m,{x,height/2,sign*.214f},{r-l-.001f,height,.129f},LIMESTONE,g.next(),.009f,0xc7b798);
            geo::tube(m,{{{l,waterline(l)-.019f,sign*.147f},.022f},
                         {{r,waterline(r)-.019f,sign*.147f},.022f}},WET_ROCK,12);
            if(i==3)
                geo::beam(m,{l,.165f,sign*.19f},{r,.165f,sign*.19f},
                          .051f,.027f,BRONZE,.004f,0xa87d55);
        }
    }
    for(int k=0;k<6;k++){
        float x=4.523f+.121f*k;
        geo::beam(m,{x,.19f,-.253f},{x,.19f,.253f},.037f,.031f,BRONZE,.006f,0xccb689);
        for(float side:{-1,1}){
            geo::post(m,{x,.125f,side*.191f},{x,.214f,side*.191f},.006f,.012f,BRONZE,10,.002f);
            geo::post(m,{x,.204f,side*.191f},{x,.219f,side*.191f},.016f,.011f,BRONZE,9,.002f,0xb09264);
        }
    }
    // Two mortised cheeks support the last projecting block. Below the
    // end of the chute, worn fragments let the runoff percolate.
    for(float side:{-1,1}){
        geo::ashlar(m,{6.316f,-.09f,side*.187f},{.286f,.181f,.162f},LIMESTONE,g.next(),.011f);
        geo::ashlar(m,{6.781f,-.283f,side*.257f},{.408f,.131f,.102f},LIMESTONE,g.next(),.009f,0xcebc91);
    }
    geo::ashlar(m,{6.963f,-.273f,0},{.067f,.146f,.462f},LIMESTONE,g.next(),.01f,0xcbab7c);
    geo::ashlar(m,{6.794f,-.325f,0},{.389f,.067f,.473f},WET_ROCK,g.next(),.009f);
    Rng r(seed+588);
    for(int i=0;i<138;i++){
        float dx=r.range(6.642f,6.914f),dz=r.range(-.205f,.205f);
        float spill=sCurve((fabsf(dz)-.069f)*8);
        float size=r.range(.019f,.044f);
        float depth=r.range(-.298f,-.289f)+.006f*spill;
        float height=size*r.range(.37f,.68f);
        Mesh cobble;
        auto mat=spill>.76f&&r.chance(.4f)?LIMESTONE:WET_ROCK;
        Tint c=tone(0xc4a686,r.range(.32f,.72f));
        float rx=r.range(.43f,.88f),rz=r.range(.42f,.76f);
        float phase=r.range(0,TAU);
        auto pebble=[&](float a,float v){
            float u=cosf(v);
            float w=u*size*(1+.097f*cosf(4*a+phase)+.068f*sinf(7*a-v));
            float h=height*(sinf(v)+.128f*cosf(2*a+phase)*u);
            return V3{rx*w*sinf(a),h,rz*w*cosf(a)};
        };
        auto normalAt=[&](float a,float v){
            return normalize(V3{sinf(a)*cosf(v)/rx,sinf(v)*size/height,cosf(a)*cosf(v)/rz});
        };
        for(int j=0;j<14;j++)for(int k=0;k<7;k++){
            float a=j*TAU/14,b=(j+1)*TAU/14;
            float v=k*PI/7-quarterTurn,w=(k+1)*PI/7-quarterTurn;
            if(k!=0)cobble.smooth(pebble(a,v),pebble(b,v),pebble(b,w),
                                      normalAt(a,v),normalAt(b,v),normalAt(b,w),mat,c);
            if(k!=6)cobble.smooth(pebble(b,w),pebble(a,w),pebble(a,v),
                                      normalAt(b,w),normalAt(a,w),normalAt(a,v),mat,c);
        }
        geo::append(m,cobble,at(dx,depth,dz)*rotY(r.range(0,TAU))*rotZ(r.range(-.34f,.37f)));
    }
    add(outfall,m,t);
    // The upper part clings to the chute. At release the wide curtain
    // gathers into a central fold, ragged strings drawing off each edge.
    std::vector<V3> nappe;
    for(int j=0;j<=84;j++)for(int k=-15;k<=15;k++){
        float u=std::min(1.f,j/24.f),v=std::max(0.f,(j-24)/60.f);
        float w=k/15.f;
        float y=.561f-.024f*u-.434f*v*v;
        float x=2.521f+.523f*u+.165f*v;
        float edge=.0053f*v*sinf(32*v+k*.36f);
        float rib=(.0066f*sinf(.523f*k+8*v)+.0048f*cosf(1.661f*k-14*v))*v;
        float gather=.043f*v-.014f*cosf(9*v)*v;
        nappe.push_back({x+rib,y+edge-.002f*cosf(9*w+6*u),w*(.089f-gather)+edge});
    }
    geo::sheet(m,31,85,nappe,.0043f,WATER);
    runoff(t,{3.041f,.535f,0},{3.212f,.091f,0},53,.083f,621);
    for(float side:{-1,1})for(int i=0;i<2;i++){
        std::vector<geo::Knot> fall;
        for(int j=0;j<=32;j++){
            float v=j/32.f;
            fall.push_back({{3.042f+(.173f+.006f*i)*v,.536f-.439f*v*v,
                      side*(.082f-v*(.016f+i*.022f))+.007f*cosf(v*21+i)},.0047f-.0029f*v});
        }
        geo::tube(m,fall,WATER,8);
    }
    // Smooth the film across each cell. Concentrate the sampling near
    // the two falls so the reflected sky follows a continuous wave.
    auto skin=[&](auto surface,int nx,int nz,float x0,float x1,float w){
        auto norm=[&](V3 a){
            return normalize(cross(surface(a.x,a.z+.0006f)-surface(a.x,a.z-.0006f),
                                   surface(a.x+.0006f,a.z)-surface(a.x-.0006f,a.z)));
        };
        for(int j=0;j<nx;j++)for(int k=0;k<nz;k++){
            float u=mix(x0,x1,j/float(nx)),v=mix(x0,x1,(j+1.f)/nx);
            float l=mix(-w,w,k/float(nz)),r=mix(-w,w,(k+1.f)/nz);
            V3 a=surface(u,l),b=surface(u,r),c=surface(v,r),d=surface(v,l);
            V3 e=norm(a),f=norm(b),g=norm(c),h=norm(d);
            m.smooth(a,b,c,e,f,g,WATER);
            m.smooth(a,c,d,e,g,h,WATER);
        }
    };
    auto film=[&](float x,float z){
        float u=x-3.208f;
        float r=std::sqrt(.000064f+sq(u)+sq(z));
        float riffle=.0022f*sinf(38*x+17*z+sinf(31*z))+.0017f*cosf(59*x-22*z);
        float kick=-.0061f*expf(-9*r)*cosf(91*r)+.0048f*expf(-sq((u-.172f)*14.f))+
                   .0036f*expf(-sq((r-.061f)*36.f));
        float loss=.008f*expf(-sq((x-6.38f)*11.f));
        return V3{x,waterline(x)+kick+riffle*(.287f+expf(-2*r))-loss,z};
    };
    skin(film,231,52,2.734f,3.66f,.1545f);
    skin(film,217,52,3.66f,6.355f,.1545f);
    auto pit=[&](float x,float z){
        float h=0;
        for(int k=-1;k<=1;k++){
            float r=hypotf(x-6.77f-.018f*k,z-.063f*k);
            h+=.0029f*expf(-16*r)*cosf(106*r+1.4f*k);
        }
        float edge=sCurve((fabsf(z)-.153f)*17)+sCurve((fabsf(x-6.777f)-.104f)*19);
        float level=-.278f-.0127f*edge+.002f*cosf(108*x+63*z);
        return V3{x,level+h,z};
    };
    skin(pit,62,82,6.609f,6.933f,.211f);
    // Overhang the step below before landing among the small stones.
    for(int k=-1;k<=1;k++){
        std::vector<V3> fall;
        for(int j=0;j<=34;j++)for(int i=-9;i<=9;i++){
            float u=i/9.f,v=j/34.f;
            float rib=.008f*sinf(3*u+6*v+11*k)+.0045f*cosf(9*u+8*v);
            float spread=mix(.053f,.024f,v)+.0063f*v*cosf(18*v+3*k);
            float x=6.344f+(.426f+.018f*k+rib)*v;
            float y=.0179f-.003f*u*u-.309f*v*v+rib*v;
            float z=k*(.094f-.033f*v)+spread*u+.012f*cosf(9*v+1.53f*k)*v;
            x+=v*(.004f*sinf(19*v+6*u)+.0019f*cosf(31*v-11*u));
            fall.push_back({x,y,z});
        }
        geo::sheet(m,19,35,fall,.004f,WATER);
        runoff(t,{6.345f,.015f,k*.094f},{6.772f+.018f*k,-.293f,.063f*k},34,.051f,731+k);
    }
    add(stream,m,t);
    splash(t,{3.216f,waterline(3.216f),0},64,.761f,.712f,422);
    for(int k=-1;k<=1;k++)
        splash(t,{6.77f+.018f*k,-.276f,.063f*k},45,.57f,.87f,633+k);
}

// The risers use deliberately unequal lengths of fired ceramic. A
// turn of cord and clay packing seals each socket, with squeezes of
// mortar behind the old splice. Masonry cheeks support the line.
void Square::feed(const Affine& riser,int side){
    Rng fire(seed+15164+side);
    Mesh m;
    float lip=-.484f;
    int count=side<0?4:5;
    for(int i=0;i<count;i++){
        float end=i==count-1?1.086f:mix(-.484f,1.086f,(i+1.f)/count)+fire.range(-.056f,.038f);
        float l=end-lip,w=fire.range(.072f,.081f);
        geo::lathe(m,{0,lip,0},{{-.012f,w+.019f},{-.009f,w+.027f},{.001f,w+.029f},
              {.037f,w+.029f},{.046f,w+.022f},{.057f,w+.021f},{.069f,w+.014f},
              {.091f,w+.008f},{l*.67f,w},{l-.033f,.069f},{l,.068f},
              {l+.043f,.066f},{l+.043f,.048f},{.063f,.051f},{.05f,.072f},{-.012f,.075f}},
              TERRACOTTA,33,tone(0xf5cd92,fire.range(.69f,.98f)));
        if(i>0){
            std::vector<geo::Knot> seam;
            int turns=(i+side)%2==0?3:4;
            for(int k=0;k<turns*36;k++){
                float a=k*TAU/36;
                float h=lip-.004f+.009f*k/36;
                float radius=w+.03f+.0016f*sinf(a*3+.65f*i)+.0019f*cosf(a*7+1.1f);
                seam.push_back({{sinf(a)*radius,h+.004f*sinf(a-1.7f*i),cosf(a)*radius},
                                fire.range(.0048f,.0063f)});
            }
            geo::tube(m,seam,ROPE,7,0xd6b98d);
            // Mortar pressed out by two nested sockets.
            geo::lathe(m,{0,lip,0},{{-.023f,.067f},{-.019f,.078f},{-.011f,w+.021f},
                            {.003f,w+.023f},{.002f,.061f},{-.023f,.062f}},
                            LIMESTONE,19,0x988467);
        }
        lip=end;
    }
    // Hand formed hollow bend. Carry the line across a curved return
    // into the rear of the bronze lion sleeve, buried in a clay socket.
    // Draw the outer curve over the same former as the inner throat.
    // Include the rolled shoulders, the socket and the two return faces.
    constexpr int N=72;
    using Ring=std::array<V3,N>;
    auto close=[&](const std::vector<Ring>& rings,Mat mat,Tint tint){
        int n=int(rings.size());
        auto normalAt=[&](int i,int k){
            return normalize(cross(rings[i][(k+1)%N]-rings[i][(k+N-1)%N],
                                   rings[(i+1)%n][k]-rings[(i+n-1)%n][k]));
        };
        for(int i=0;i<n;i++)for(int k=0;k<N;k++){
            int j=(i+1)%n,l=(k+1)%N;
            V3 a=normalAt(i,k),b=normalAt(i,l),c=normalAt(j,l),d=normalAt(j,k);
            m.smooth(rings[i][k],rings[i][l],rings[j][l],a,b,c,mat,tint);
            m.smooth(rings[i][k],rings[j][l],rings[j][k],a,c,d,mat,tint);
        }
    };
    struct Course{float a,dy,dz,r;};
    std::vector<Course> bend={{0,-.067f,0,.085f},{0,-.066f,0,.093f},{0,-.062f,0,.100f},
               {0,-.054f,0,.103f},{0,-.028f,0,.104f},{0,-.018f,0,.102f},{0,-.012f,0,.097f},
               {0,-.008f,0,.09f},{0,-.004f,0,.087f}};
    for(int i=0;i<=56;i++){
        float a=quarterTurn*i/56;
        bend.push_back({a,0,0,.086f+.0015f*sinf(4*a+side)-.0031f*sinf(2*a)});
    }
    for(auto [z,w]:std::initializer_list<std::pair<float,float>>{
            {.023f,.086f},{.034f,.088f},{.041f,.094f},{.045f,.1f},{.05f,.102f},
            {.061f,.103f},{.099f,.102f},{.11f,.099f},{.116f,.094f},{.119f,.088f},
            {.12f,.072f},{.118f,.067f},{.11f,.066f},{.056f,.066f},{.029f,.048f}})
        bend.push_back({quarterTurn,0,z,w});
    for(int i=35;i>=0;i--)bend.push_back({quarterTurn*i/35,0,0,.048f});
    bend.push_back({0,-.064f,0,.069f});
    std::vector<Ring> turned;
    for(auto c:bend){
        V3 p{0,1.146f+.174f*sinf(c.a)+c.dy,.174f*(1-cosf(c.a))+c.dz};
        Ring& rib=turned.emplace_back();
        for(int j=0;j<N;j++){
            float a=TAU*j/N;
            float var=.0024f*sinf(3*a+c.a*2)+.0008f*cosf(7*a-1.07f*side);
            V3 radial=X*cosf(a)+V3{0,sinf(c.a),-cosf(c.a)}*sinf(a);
            rib[j]=p+radial*(c.r+var);
        }
    }
    close(turned,TERRACOTTA,side<0?0xe8b889:0xb69069);
    // Lime pushed under the sleeve, trowelled out onto the stone and
    // smeared downwards at the foot. Its inner edge seals the bronze.
    std::vector<Ring> pack;
    for(auto [z,r]:std::initializer_list<std::pair<float,float>>{
            {.528f,.052f},{.505f,.053f},{.486f,.059f},{.483f,.066f},{.49f,.072f},
            {.506f,.079f},{.513f,.092f},{.518f,.104f},{.521f,.114f},
            {.525f,.128f},{.533f,.137f},{.54f,.115f},{.541f,.057f}}){
        Ring& rib=pack.emplace_back();
        for(int j=0;j<N;j++){
            float a=TAU*j/N, smear=sCurve((r-.063f)*19.f);
            float dr=.006f*sinf(3*a+side)+.007f*cosf(8*a)+.002f*sinf(17*a);
            float dz=.0036f*sinf(3*a+side)+.0013f*cosf(11*a-r*22)+.0008f*cosf(17*a);
            float u=r+smear*(dr+.028f*hill((a-4.91f)*2.2f));
            rib[j]={u*cosf(a),1.32f+u*sinf(a),z+dz};
        }
    }
    close(pack,LIMESTONE,0xc8bba0);
    // Rub the upper bed flat. A narrow chisel margin survives around
    // the contact faces, with broken flakes on the exposed returns.
    Rng quarry(seed+5171+side);
    auto bracket=[&](V3 p,V3 dim,Tint c){
        auto stone=dressed(quarry);
        // Splayed returns under the pipe, with a level bearing
        // about the key and an eased arris below it.
        float slope=quarry.range(.04f,.078f),rough=quarry.range(0,TAU);
        auto rub=[&](V3 v){
            float lip=sCurve((-v.z-.4f)*12);
            float wear=.0034f*sinf(v.x*21+rough)*cosf(v.y*27-rough);
            v.x*=1-slope*lip*sq(v.y+.37f);
            v.z+=lip*(wear+.019f*hill((v.y+.24f)*6)*hill((v.x-.25f)*8));
            return p+v*dim;
        };
        for(auto& tri:stone.tris)
            m.tri(rub(tri.a),rub(tri.a+tri.e1),rub(tri.a+tri.e2),LIMESTONE,c);
    };
    // Interlocking blocks bed the pipes into the pier. Leave the
    // shoulders visible around a bent strap held by hammered wedges.
    for(int j=0;j<5;j++){
        float y=-.289f+j*.255f;
        float span=.548f-.048f*j;
        float depth=.381f+.016f*(j%2);
        float shift=fire.range(-.011f,.013f);
        bracket({shift,y+.128f,.534f-depth*.5f},{span,.256f,depth},
                tone(0xddc395,fire.range(.72f,.94f)));
        if(j==4)bracket({shift,y+.262f,.319f},{span+.038f,.028f,.421f},0xe0cd9f);
        if((j+side)%2!=0)continue;
        for(float sign:{-1,1}){
            bracket({sign*.133f,y+.115f,.097f},{.103f,.202f,.231f},0xbcaa87);
            bracket({sign*.134f,y+.008f,.12f},{.111f,.022f,.219f},0xc4af90);
            // A cast tongue driven into a stone cheek retains a folded
            // ear of the band. Its eye takes a tapered, hot-bent key.
            V3 stop{sign*.137f,y+.11f+.005f*sign,-.04f};
            geo::block(m,stop+Z*.020f,{.058f,.076f,.014f},BRONZE,.004f,0x81674d);
            std::vector<geo::Knot> eye;
            for(int k=0;k<=10;k++){
                float a=PI*k/10;
                eye.push_back({stop+X*(.015f*cosf(a))-Z*(.023f*sinf(a)),.0068f});
            }
            for(int s:{-1,1})geo::block(m,stop+X*(s*.015f)+Z*.061f,
                         {.014f,.014f,.124f},BRONZE,.002f,0xbe9e77);
            geo::tube(m,eye,BRONZE,8,0xb29671);
            // A flared head and turned end stop the key escaping.
            std::vector<V3> key;
            for(int k:{-1,1})for(auto p:std::initializer_list<V3>{
                        {-.064f,.009f,-.029f},{-.061f,.012f,-.027f},{-.051f,.014f,-.012f},
                        {-.036f,.015f,-.006f},{.029f,.02f,-.004f},{.036f,.024f,-.009f},
                        {.04f,.028f,-.012f},{.046f,.026f,-.013f},{.05f,.013f,-.012f}})
                key.push_back(stop+V3{k*p.y*.5f+sign*(.068f*p.x),p.x,p.z});
            geo::sheet(m,9,2,key,.017f,BRONZE,0xdeba84);
        }
        std::vector<V3> band;
        for(int k:{-1,1})for(int i=-24;i<=24;i++){
            float a=i*quarterTurn/24;
            float x=.084f*sinf(a)+sCurve((std::abs(a)-1.247f)*3.1f)*(i<0?-.077f:.077f);
            band.push_back({x,y+.11f+k*.024f+.006f*sinf(3*a+side),-.058f*cosf(a)-.019f});
        }
        geo::sheet(m,49,2,band,.013f,BRONZE,0xb59468);
    }
    bracket({0,-.293f,0},{.63f,.217f,.546f},0xd5c3a7);
    bracket({0,-.141f,0},{.48f,.128f,.387f},0xe4d2b1);
    geo::lathe(m,{},{{-.114f,.174f},{-.081f,.18f},{-.077f,.179f},{-.073f,.174f},
                 {-.068f,.164f},{-.059f,.156f},{-.052f,.15f},{-.047f,.14f},
                 {-.045f,.128f},{-.044f,.086f},{-.109f,.081f}},LIMESTONE,52,0xc1ab8a);
    add(feeder,m,riser);
}

void Square::fountain(){
    auto base=plan(-35,76,PI);
    plinth(spring,base,12.612f,-4.19f,4.72f,2,.171f);
    auto t=base*at(0,.342f,0);
    constexpr float d=.53f,h=.714f*5.27f;
    constexpr Tint wash=0xe6c494;
    auto rear=t*at(0,0,-3.33f);
    wall(spring,rear,-5.78f,-2.778f,h,d,wash);
    wall(spring,rear,2.778f,5.78f,h,d,wash);
    // A different bond around the mouths. Each horizontal course is
    // backed in stone. Accumulated mineral stain follows the waterline.
    Mesh m;
    for(float x:{-2.767f,-1.884f,-.966f,0.f,.966f,1.884f,2.767f})
        geo::block(m,{x,1.31f,-.455f},{.089f,2.629f,.112f},MUD_BRICK,.002f,0x97876f);
    for(float y:{.866f,1.774f,1.906f,2.622f})
        geo::block(m,{0,y,-.446f},{5.564f,.062f,.115f},MUD_BRICK,.003f,0x97876f);
    for(int j=0;j<4;j++){
        float y=j==0?.433f:j==1?1.32f:j==2?1.84f:2.264f;
        float dy=j==0?.866f:j==1?.908f:j==2?.132f:.716f;
        for(int side:{-1,1}){
            float x=side*1.42f;
            if(j==1){
                // One bored block per sleeve. Keep the back face continuous
                // and round the cut into the wall of the bore.
                for(int k=0;k<48;k++){
                    auto frame=[](int j){
                        float a=(j+6)*TAU/48;
                        return V3{cosf(a),sinf(a),0};
                    };
                    V3 p{x,y,0};
                    V3 u=frame(k),v=frame(k+1);
                    V3 a=p+u*.0595f,b=p+v*.0595f;
                    V3 c=p+v*(.454f/maxcomp(absv(v))),e=p+u*(.454f/maxcomp(absv(u)));
                    m.quad(a,e,c,b,LIMESTONE,0xdfc8a3);
                    m.quad(a-Z*d,b-Z*d,c-Z*d,e-Z*d,LIMESTONE,0xdfc8a3);
                    m.quad(a,b,b-Z*d,a-Z*d,LIMESTONE,0xb19d82);
                    m.quad(c,e,e-Z*d,c-Z*d,LIMESTONE,0xdfc8a3);
                }
                for(int sign:{-1,1}){
                    float a=sign<0?-1.39f-side*.03f:.454f;
                    float b=sign<0?-.454f:1.39f-side*.031f;
                    geo::ashlar(m,{x+.5f*(a+b),y,-.265f},{b-a,dy,d},LIMESTONE,g.next(),.009f,0xe4d3b5);
                }
                lion(rear*at(x,y,0));
                continue;
            }
            Tint c=j==0?0xada891:j==2?0xe9ceb4:0xf5e4bc;
            geo::ashlar(m,{side*1.389f,y,-.247f},{2.777f,dy,j==2?d+.11f:d+.037f},
                        j==2?MARBLE:LIMESTONE,g.next(),.012f,c);
        }
    }
    // Painted waterleaf border under the frieze of plain blocks.
    geo::block(m,{0,2.003f,.027f},{5.541f,.151f,.031f},BLUE_PAINT,.003f,0x947773);
    for(int i=0;i<37;i++){
        float x=(i-18)*.147f;
        geo::tube(m,{{{x-.071f,2.042f,.045f},.008f},{{x-.041f,2.021f,.045f},.011f},
                     {{x,1.949f,.045f},.014f},{{x+.041f,2.021f,.045f},.011f},
                     {{x+.071f,2.042f,.045f},.008f}},PLASTER,7,0xf3d6b4);
        geo::tube(m,{{{x,1.993f,.047f},.004f},{{x,2.031f,.047f},.017f},
                     {{x,2.064f,.047f},.004f}},OCHRE,9);
    }
    add(spring,m,rear);
    wall(spring,rear*at(0,2.622f,0),-2.778f,2.778f,h-2.622f,d,wash,false);
    for(float side:{-1,1}){
        auto end=t*at(side*5.78f,0,0)*rotY(side*quarterTurn);
        if(side<0)wall(spring,end,-3.33f,.627f,h,d,wash);
        else {
            // A low lintelled passage carries the whole channel through
            // the wall. Do not terminate the film against a solid face.
            wall(spring,end*at(0,.264f,0),-.627f,3.33f,h-.264f,d,wash);
            block(spring,end,{.896f,.132f,-d*.5f},{3.046f,.264f,d},0xdbc9ae);
            block(spring,end,{3.19f,.132f,-d*.5f},{.28f,.264f,d},0xdbc9ae);
            block(outfall,end,{2.735f,.241f,-d*.5f},{.917f,.08f,d+.119f},0xddc7a6);
        }
        block(spring,t,{side*5.53f,h-.298f,1.979f},{.498f,.596f,2.91f},0xe8d6b2);
        block(spring,t,{side*5.53f,h-.062f,2.00f},{.627f,.124f,2.92f},0xe3dbce);
        feed(t*at(side*1.42f,0,-4.387f),side);
    }
    colonnade(spring,t*at(0,0,3.55f),4,2.75f,.714f,.32f);
    roof.roof(t*at(0,h,-.09f),spring,{11.64f,7.54f,.308f,.531f,false,PLASTER,.465f,-1,
                                         g.next(),0xffdfb4,0xd9b395,wash});
    conduit(t);
    water(t);
    auto ledge=t*at(-4.92f,0,-1.39f)*rotY(quarterTurn);
    benches(shade,ledge,2.418f,false);
    ware.place(props::Item::Hydria,ledge*at(.627f,.482f,0)*rotY(.37f),jars,seed+3);
    ware.place(props::Item::Hydria,ledge*at(-.293f,.482f,0)*rotY(-2.94f),jars,seed+1);
    anchor("person",t,{1.01f,0,-1.413f},PI);
    anchor("person",t,{-3.97f,0,-1.156f},-quarterTurn);
    anchor("lamp",t,{4.673f,0,2.418f});
}

// The centre line is shared with packedEarth. Keep all parts of the
// walking surface at the square datum in a single coordinate system.
float trail(float z){return -10+.218f*sinf((z-72)*.41f)+.0047f*sq(78-z);}
float wear(float x,float z){
    float d=std::abs(x-trail(z));
    float a=std::abs(d-.707f);
    float t=sCurve((z-63.3f)*.3f)*sCurve((81.47f-z)*2)*sCurve((1.43f-d)*4);
    float debris=.664f+.19f*cosf(8.7f*z+2*x)+.19f*sinf(x*21-z*4.4f);
    return t*debris*(.007f*hill((a-.099f)/.079f)-.012f*hill(a/.067f));
}

// An impression is cut into the crust itself. u and v are the lateral
// and longitudinal coordinates, positive v toward the toe or load.
// Long skips throw the powder away from the direction of movement.
enum class Print { Hoof, Sole, Scuff, Pot, Rut };
struct Mark {
    V3 p,d;
    Print kind;
    float halfWidth,halfLength,depth;
    float relief(V3 q) const{
        V3 delta=q-p;
        float u=(delta.x*d.z-delta.z*d.x)/halfWidth;
        float v=dot(delta,d)/halfLength;
        if(std::abs(v)>1.59f||std::abs(u)>1.86f)return 0;
        float grain=.81f+.18f*sinf(q.z*116+56*q.x)+.19f*cosf(70*q.x-80*q.z);
        switch(kind){
        case Print::Sole:{
            // Broad, worn forefoot, pinched arch and rounded heel.
            float w=u+.089f*v;
            w*=1.16f+.46f*hill((v+.15f)*3)-.19f*hill((v-.49f)*3);
            float r=hypotf(w,v+.06f*grain);
            float arch=hill((v+.17f)*3.21f);
            return depth*(.39f*grain*hill((r-1.19f)*3.25f)
                            -(.98f-.56f*arch)*hill(sq(r)));
        }
        case Print::Hoof:{
            float r=hypotf(u*(1+.19f*v),v);
            return depth*(grain*.47f*hill((r-1.15f)*3.75f)-hill(sq(r))+
                         .74f*hill((v+.57f)*1.6f)*hill(u*2.18f));
        }
        case Print::Pot:{
            float r=hypotf(u,v);
            return depth*grain*(.37f*hill((r-1.21f)*4)-hill((r-.835f)*4))*(.8f+.2f*v);
        }
        case Print::Scuff:
            u+=.16f*v*v;
            return depth*(grain*(.48f*hill((std::abs(u)-1.15f)*3)*hill(v)+
                   .9f*hill((v-.86f)*6.1f)*hill(u*.72f))-hill(u)*hill(v));
        case Print::Rut:{
            float a=std::abs(u+.067f*(grain-.81f));
            return depth*(grain*.5f*hill((a-1.15f)*2.4f)-hill(a))*hill(v);
        }
        }
        return 0;
    }
};

std::vector<Mark> roadMarks(){
    Rng r(seed+598);
    std::vector<Mark> track;
    auto path=[&](V3 a,V3 b,float width,bool hoof,float depth){
        V3 line=normalize(b-a);
        V3 left=rotY(quarterTurn).z*line.z-Z*line.x;
        int sign=1;
        float phase=r.range(0,TAU);
        for(float s=.13f;s<length(b-a);s+=r.range(.391f,.645f)){
            sign=-sign;
            float offset=sign*r.range(.064f,.129f)+width*sinf(.86f*s+phase);
            V3 p=a+line*s+left*offset;
            V3 d=vector(rotY(r.range(-.22f,.19f)+.07f*sign),line);
            float w=r.range(.041f,.066f);
            if(r.chance(.9f))
                track.push_back({p,d,hoof?Print::Hoof:Print::Sole,w,
                                 w*r.range(hoof?1.1f:2.f,hoof?1.43f:2.48f),
                                 depth*r.range(.46f,1.f)});
            if(r.chance(.31f))
                track.push_back({p+line*.065f,d,Print::Scuff,w*.77f,r.range(.12f,.22f),depth*.49f});
        }
    };
    // Animals and porters enter along the lane and turn towards the
    // waiting company. The shorter paths cross both old wheel marks.
    path({-9.62f,0,81.36f},{-10.83f,0,63.7f},.25f,true,.012f);
    path({-10.91f,0,81.33f},{-8.4f,0,69.1f},.26f,false,.009f);
    path({-10.35f,0,81.14f},{-3.7f,0,57.82f},.22f,true,.01f);
    path({-3.7f,0,58.12f},{-14.6f,0,58.57f},.31f,true,.009f);
    path({-12.43f,0,77.f},{-8.2f,0,72.61f},.19f,false,.012f);
    path({-7.18f,0,76.4f},{-14.75f,0,73.3f},.11f,false,.009f);
    path({-10.9f,0,74.62f},{-7.6f,0,73.82f},.164f,true,.012f);
    path({-16.63f,0,72.6f},{-5.14f,0,68.51f},.22f,false,.009f);
    for(float z:{63.82f,65.52f,66.92f,68.3f})
        path({-19,0,z},{-3,0,z+.27f},.28f,false,.008f);
    for(float x:{-34,-26,-14,-5,5,14})
        path({x-.17f,0,37.1f},{x+1.4f,0,28.4f},.36f,false,.006f);
    path({-37.96f,0,64},{-38.14f,0,31},.61f,false,.006f);
    path({-33.7f,0,34.2f},{16,0,35.2f},.26f,true,.008f);
    path({24.7f,0,43},{31.5f,0,42},.34f,false,.006f);
    // A wheel cuts in, slews across the landing, and comes to rest
    // against the chocks. Sample both curves at the actual cart gauge.
    for(float side:{-1,1}){
        auto trackPoint=[&](float t){
            float a=-.271f+.36f*sq(t*.251f);
            return V3{-6.51f-t*.962f,0,74.094f-.2677f*t+.0188f*t*t*t}
                   +rotY(a).z*(.784f*side);
        };
        for(float s=.39f;s<4.92f;s+=.167f){
            V3 p=trackPoint(s);
            V3 d=normalize(trackPoint(s+.07f)-trackPoint(s-.07f));
            float depth=.0064f*sCurve((s-.39f)*2.8f)*sCurve((4.92f-s)*1.6f);
            track.push_back({p,d,Print::Rut,.069f,.203f,depth*r.range(.6f,1.14f)});
        }
    }
    for(V3 site:std::array<V3,9>{{{-11.43f,0,76.76f},{-8.21f,0,75.478f},
        {-10.12f,0,69.8f},{-9.28f,0,71.9f},{-13.15f,0,67.74f},
        {-6.62f,0,58.37f},{-14.42f,0,34.4f},{-26.67f,0,34.39f},{-33,0,34}}}){
        for(int k=0;k<19;k++){
            V3 d=rotY(r.range(0,TAU)).z;
            float l=r.range(.11f,.34f);
            track.push_back({site+d*r.range(.12f,1.58f),d,Print::Scuff,
                        r.range(.043f,.12f),l,r.range(.0031f,.007f)});
        }
        if(site.z>74)
            for(int j=0;j<3;j++)track.push_back({site+X*(.32f*j)+Z*r.range(-.16f,.17f),
                                     Z,Print::Pot,.123f,.123f,.009f});
    }
    return track;
}

// Chipped angular flakes derived from three offset fracture planes.
Mesh chips(Rng& g,bool cluster){
    Mesh m;
    for(int j=0;j<(cluster?14:1);j++){
        V3 c{g.range(-.16f,.16f),-.002f,g.range(-.109f,.109f)};
        float r=g.range(.005f,.021f);
        if(!cluster){c=V3{};r=.025f;}
        V3 peak=c+V3{r*g.range(-.25f,.25f),g.range(.29f,.55f)*r,g.range(-.24f,.19f)*r};
        V3 top[7],edge[7];
        for(int k=0;k<7;k++){
            float a=TAU*(k+g.range(-.26f,.26f))/7;
            float r0=r*g.range(.72f,1.34f);
            edge[k]=c+V3{cosf(a)*r0,-.167f*r,sinf(a)*r0*.73f};
            top[k]=mix(peak,edge[k],g.range(.51f,.86f));
            top[k].y+=g.range(-.021f,.194f)*r;
        }
        Tint t=tone(0xfff6ef,g.range(.73f,1));
        for(int k=0;k<7;k++){
            int e=(k+1)%7;
            auto rim=[&](V3 p,float lift){
                return normalize((p-c)*V3{.66f,0,1}+Y*(lift*r));
            };
            auto a=rim(top[k],.76f),b=rim(top[e],.76f);
            auto d=rim(edge[k],.06f),h=rim(edge[e],.06f);
            m.smooth(peak,top[e],top[k],Y,b,a,LIMESTONE,t);
            m.smooth(top[k],top[e],edge[e],a,b,h,LIMESTONE,t);
            m.smooth(top[k],edge[e],edge[k],a,h,d,LIMESTONE,t);
            m.tri(c-Y*r*.43f,edge[k],edge[e],LIMESTONE,t);
        }
    }
    return m;
}

void Square::earth(){
    auto f=at(0,level,0);
    Rng grit(seed+263),scatter(seed+791);
    auto marks=roadMarks();
    MeshId single[16],multiple[16];
    for(int i=0;i<16;i++){
        single[i]=s.addMesh(floorName,chips(scatter,false));
        multiple[i]=s.addMesh(floorName,chips(scatter,true));
    }
    // Scatter in barycentric coordinates so the underside is seated even
    // on a scuff, in a depression, or on a load of loose material.
    auto lightGrit=[&](V3 a,V3 b,V3 c){
        float p=scatter.unit(),q=scatter.unit();
        if(p+q>1){p=1-p;q=1-q;}
        V3 v=a+(b-a)*p+(c-a)*q;
        float x=v.x,z=v.z;
        if(x>33.68f||z>81.16f||(x>9&&z>56)||(x<-27&&z>69))return;
        float verge=std::min(x+45.61f,z-28.28f);
        if(verge<0)return;
        float dx=std::abs(x-trail(z));
        bool lane=z>62&&dx<2.26f;
        bool group=scatter.chance(lane?.22f:.313f)&&std::abs(v.y)<.0024f&&
                   std::max({a.y,b.y,c.y})-std::min({a.y,b.y,c.y})<.0024f;
        if(v.y<-.0048f)return;
        float s=scatter.range(.47f,1.54f);
        bool spill=lane&&v.y>.0029f;
        if(spill)s*=1.18f;
        if(lane && std::abs(dx-.707f)<.067f)s*=.62f;
        if((z>61&&z<68.7f)||(z<36.4f&&z>29)|| (x<-37&&x>-44))s*=.71f;
        float val=scatter.range(.38f,.87f);
        if(spill)val*=.81f;
        float y=v.y-(group?.0022f:spill?.0024f:.0031f)*s;
        float axis=spill?scatter.range(-.43f,.28f):scatter.range(0,TAU);
        auto t=f*at(x,y,z)*rotY(axis)*scale({s*scatter.range(.61f,1.2f),
                                             s*scatter.range(.662f,1.34f),s});
        put(floorName,(group?multiple:single)[scatter.index(16)],t,
            tint({val,val*.945f,val*.82f}),scatter.chance(.12f)?MARBLE:LIMESTONE);
    };
    Mesh surface;
    auto bed=[&](float x0,float x1,float z0,float z1,float dx,float dz){
        int nx=std::ceil((x1-x0)/dx),nz=std::ceil((z1-z0)/dz);
        int width=nx+1;
        dx=(x1-x0)/nx;dz=(z1-z0)/nz;
        std::vector<V3> crust(width*(nz+1));
        for(int j=0;j<=nz;j++)for(int i=0;i<=nx;i++){
            float x=mix(x0,x1,i/float(nx)),z=mix(z0,z1,j/float(nz));
            float h=0;
            if(i>0&&j>0&&j<nz&&i<nx){
                x+=grit.range(-.198f,.198f)*dx;
                z+=grit.range(-.198f,.198f)*dz;
                float verge=std::min(fabsf(x+45.62f),fabsf(z-28.28f));
                float ridge=hill((verge-.18f)*4.7f)*(.65f+.46f*cosf(5*x+7*z));
                float step=std::max(dx,dz);
                h=.0016f*sinf(6.6f*x+7*z)*sinf(8*x-18*z)+grit.range(-.0011f,.0011f);
                if(step<.069f)h+=wear(x,z);
                h+=.014f*ridge;
            }
            crust[j*width+i]={x,h,z};
        }
        for(auto& mark:marks){
            float size=2.f*(mark.halfWidth+mark.halfLength);
            if(mark.p.x+size<x0||mark.p.z+size<z0||mark.p.x-size>x1||mark.p.z-size>z1)
                continue;
            int xLow=std::max(1,int((mark.p.x-x0-size)/dx));
            int zLow=std::max(1,int((mark.p.z-z0-size)/dz));
            int xHigh=std::min(nx-1,int((mark.p.x-x0+size)/dx)+1);
            int zHigh=std::min(nz-1,int((mark.p.z-z0+size)/dz)+1);
            for(int j=zLow;j<=zHigh;j++)for(int i=xLow;i<=xHigh;i++){
                auto& p=crust[j*width+i];
                p.y+=mark.relief(p);
            }
        }
        // Feet, stalls, the loaded animal and the weight on the wheels
        // all sit at 15 m. Compress any deeper mark inside those sweeps.
        for(V3& p:crust){
            float x=p.x,z=p.z;
            bool handoff=(x>31.2f&&z>=39.7f&&z<=44.3f)||(z>81.21f);
            bool still=(x<-38&&x>-44&&z<62) || (z>29 && z<34) ||
                (z>76.23f && (x<=-11.48f||x>=-8.47f)) ||
                (z>56.4f&&z<59.6f&&x>-6.41f&&x<-1.55f);
            float u=x+6.51f,v=z-74.094f;
            bool chock=fabsf(.9635f*u+.2677f*v)<.463f&&fabsf(.9635f*v-.2677f*u)<1.016f;
            float pressure=sCurve((z-68.2f)*1.01f)+sCurve((61.4f-z)*1.07f);
            float seat=mix(.112f,1.f,pressure);
            if(x<-14.5f&&z>64)seat=.217f;
            p.y=(handoff||still||chock)?0:clamp(p.y,-.021f,.024f)*seat;
        }
        auto tangent=[&](int i,int j){
            int q=j*width+i;
            if(i==0||i==nx||j==0||j==nz)return Y;
            return normalize(cross(crust[q+width]-crust[q-width],crust[q+1]-crust[q-1]));
        };
        for(int j=0;j<nz;j++)for(int i=0;i<nx;i++){
            int k=j*width+i;
            V3 a=crust[k],b=crust[k+width],c=crust[k+width+1],d=crust[k+1];
            float x=a.x,z=a.z;
            float verge=std::min(fabsf(x+45.62f),fabsf(z-28.28f));
            float edge=hill(verge*.792f);
            float drift=.67f*sinf(x*1.64f+z*.82f)+.38f*sinf(z*2.53f+x*.69f);
            // Stalls shelter the dust. The path to the eastern steps and
            // the primary wheel tracks receive their colour in packedEarth.
            float under=std::max(hill((x+41)*.58f)*sCurve((62-z)*.7f),
                                 hill((z-31.8f)*.74f)*sCurve((18-x)*.64f));
            float shadePath=hill((z-34.38f+.23f*drift)*.68f)*sCurve((16-x)*.59f);
            float across=hill((z-66.21f+.31f*drift)*.427f)*hill((x+10)*.063f);
            float grain=.977f+grit.range(-.011f,.011f)+.009f*sinf(x*3+z);
            float bank=sCurve((std::max({a.y,b.y,c.y,d.y})-.002f)*246);
            grain*=1.f-.139f*bank;
            grain*=1-.183f*edge-.117f*under-.154f*shadePath-.128f*across;
            Tint t=tone(0xffe3b3,grain);
            V3 na=tangent(i,j),nb=tangent(i,j+1),nc=tangent(i+1,j+1),nd=tangent(i+1,j);
            bool diagonal=grit.chance(.5f);
            if(diagonal){
                surface.smooth(a,b,c,na,nb,nc,SAND,t);
                surface.smooth(a,c,d,na,nc,nd,SAND,t);
            }else{
                surface.smooth(b,c,d,nb,nc,nd,SAND,t);
                surface.smooth(b,d,a,nb,nd,na,SAND,t);
            }
            float lane=sCurve((z-55)*.3f)*hill((x+10)/6);
            float pressure=hill((fabsf(x-trail(z))-.707f)/.117f)*lane;
            float stop=(1+drift*.59f)*(2.7f+18*edge+49*lane+4*across+14*under+7*shadePath);
            float shoulder=hill((std::abs(fabsf(x-trail(z))-.707f)-.116f)/.049f);
            float chips=dx*dz*((1-.76f*pressure)*stop+279*lane*shoulder);
            for(;chips>0;chips-=1){
                if(chips<1&&!scatter.chance(chips))break;
                if(scatter.chance(.5f))lightGrit(a,b,diagonal?c:d);
                else lightGrit(diagonal?a:b,c,d);
            }
        }
    };
    bed(-12.28f,-7.36f,63,81.48f,.017f,.017f);
    bed(-16,-12.28f,63,81.48f,.036f,.034f);
    bed(-7.36f,-4,63,81.48f,.027f,.028f);
    bed(-60,-16,63,81.48f,.33f,.27f);
    bed(-4,34,63,81.48f,.34f,.28f);
    bed(-60,34,14,28,.45f,.47f);
    bed(-60,-46,28,63,.44f,.47f);
    bed(-46,-37,28,63,.085f,.084f);
    bed(-37,34,28,37,.083f,.083f);
    bed(-37,34,37,40,.234f,.224f);
    bed(-37,31.61f,40,44,.173f,.16f);
    bed(-37,34,44,55,.234f,.224f);
    bed(-37,-16,55,63,.263f,.228f);
    bed(-16,-2,55,63,.047f,.052f);
    bed(-2,34,55,63,.27f,.249f);
    // Block returns at the edge of the terrace. The ground beyond the
    // paving can be lower than its nominal cut at the foot of the cliffs.
    auto edge=[&](float x,float z,float u,float v){
        float bottom=14.68f;
        for(int i=0;i<=100;i++)
            bottom=std::min(bottom,ground(mix(x,u,i*.01f),mix(z,v,i*.01f))-.09f);
        surface.quad({x,0,z},{u,0,v},{u,bottom-level,v},{x,bottom-level,z},SOIL,0xd5bb98);
    };
    edge(-60,14,34,14);
    edge(34,14,34,81.48f);
    edge(34,81.48f,-60,81.48f);
    edge(-60,81.48f,-60,14);
    surface.quad({-60,-.198f,14},{34,-.198f,14},{34,-.198f,81.48f},{-60,-.198f,81.48f},SOIL);
    add(floorName,surface,f);
    flag(edging,f,31.61f,34,40,44,0,.213f,1.157f,.809f);
    flag(edging,f,-60,-14.5f,81.48f,82,0,.227f,1.126f,.51f);
    flag(edging,f,-14.5f,-5.5f,81.48f,82,0,.221f,1.04f,.51f);
    flag(edging,f,-5.5f,34,81.48f,82,0,.217f,1.029f,.51f);
    // A narrow broken feather of packed fines spills onto the cut
    // stones, following their corners. Stop it outside the stair joint.
    Mesh dust;
    auto feather=[&](float l,float r,float z,float yaw){
        auto t=at(l,0,z)*rotY(yaw);
        float u=0;
        while(u<r-.16f){
            float extent=std::min(r-u,grit.range(.32f,1.53f));
            std::vector<V3> roll;
            int n=std::max(11,int(extent/.021f));
            for(int k=0;k<=n;k++){
                float x=k/float(n),s=u+extent*x;
                float h=sinf(x*PI)*(.691f+.27f*sinf(17*s)+grit.range(-.08f,.17f));
                float w=(.22f+.27f*h)*(.51f+.43f*hill(x*2-1))+.042f*grit.unit();
                float scuff=.53f+.47f*sCurve(.64f+.93f*cosf(5.81f*s+z));
                h*=scuff;
                if(k%2==0){
                    float d=grit.range(-.28f,.28f)*w;
                    put(edging,single[grit.index(16)],f*t*at(s,h*.006f-.0017f,d)*
                        rotY(grit.range(0,TAU))*scale(grit.range(.19f,.57f)),0xb89670);
                }
                roll.push_back({s,-.009f,w*.79f});
                roll.push_back({s,h*.008f-.0011f,w*.46f});
                roll.push_back({s,h*.0134f,-.006f});
                roll.push_back({s,.0061f*h-.001f,-w*.63f});
                roll.push_back({s,-.008f,-w});
            }
            Mesh smear;
            std::vector<V3> transposed;
            for(int j=0;j<5;j++)for(int k=0;k<=n;k++)transposed.push_back(roll[k*5+j]);
            geo::sheet(smear,n+1,5,transposed,.006f,SAND,tone(0xfbe5b9,grit.range(.81f,.99f)));
            geo::append(dust,smear,t);
            u+=extent+grit.range(-.053f,.13f);
        }
    };
    feather(-16.2f,12.4f,81.48f,0);
    feather(31.61f,4,44,quarterTurn);
    feather(31.61f,2.38f,40,0);
    feather(34,2.38f,44,PI);
    add(edging,dust,f);
    // Break bond at each course. Irregular courses taper towards the
    // broken edges of the old repair. A broad smear of earth has swept
    // over and between the old flags leaving a cleaner path across them.
    for(V3 centre:std::array<V3,4>{{{-23,0,43},{8,0,41},{-28,0,63},{27,0,29}}}){
        auto patch=translate(centre)*rotY(grit.range(-.32f,.32f));
        Mesh bedded;
        std::vector<V3> gap;
        for(float z=-.743f;z<.69f;){
            float end=std::min(.765f,z+grit.range(.182f,.406f));
            if(end>.594f)end=.765f;
            float reach=1.23f-.81f*sq((z+end)*.5f);
            float right=reach+grit.range(-.17f,.17f);
            for(float x=-reach+grit.range(-.12f,.19f);x<right;){
                float b=x+grit.range(.19f,.652f);
                if(b>right-.175f)b=right;
                float t=(b+x)*.5f;
                float height=grit.range(.0061f,.0119f)-.0036f*(t*t+1.8f*z*z);
                sett(bedded,grit,x+grit.range(.001f,.011f),b-.002f,z+.003f,
                     end-grit.range(.001f,.012f),height,.137f,
                     tone(grit.chance(.17f)?0xa7947a:0xd5b890,grit.range(.69f,.99f)));
                for(int j=0;j<=6;j++){
                    gap.push_back({mix(x,b,j/6.f),0,z});
                    gap.push_back({b,0,mix(z,end,j/6.f)});
                }
                x=b;
            }
            z=end;
        }
        float phi=grit.range(0,TAU);
        auto earth=[&](float x,float z){
            float u=x-.48f*z,v=z+.48f*x;
            float toe=v+.11f*sinf(4*u+phi);
            float drag=.0042f*hill((toe-.135f)*9)+.0028f*hill((toe+.081f)*14);
            float edge=std::max(fabsf(x)*.73f,fabsf(z)*1.12f);
            float drift=.31f*sinf(11*u+8*v+phi)+.22f*sinf(7*v-17*u)+.27f*cosf(19*v+14*u+phi);
            float perimeter=std::sqrt(.47f*x*x+.832f*z*z)+.085f*drift;
            float h=.0039f+.004f*drift+.00091f*cosf(34*v+20*u+5*drift)
                    +.00074f*sinf(49*u-22*v+phi-9*drift);
            h+=.003f*hill((perimeter-.69f)*5.5f)-drag;
            return mix(h,-.006f,sCurve((perimeter-.775f)*6.1f)+
                        (1-sCurve((perimeter-.775f)*6.1f))*sCurve((edge-.86f)*7));
        };
        std::vector<V3> fines;
        for(int k=-43;k<=43;k++)for(int i=-65;i<=65;i++){
            float x=(i+grit.range(-.198f,.198f))*.024f,z=-(k+grit.range(-.198f,.198f))*.024f;
            fines.push_back({x,earth(x,z)+grit.range(-.00074f,.00074f),z});
        }
        geo::sheet(bedded,131,87,fines,.011f,SAND,0xf0d2a2);
        for(int k=0;k<350;k++){
            float x=grit.range(-1.58f,1.58f),z=grit.range(-.96f,.96f);
            if(.46f*x*x+.83f*z*z<.43f)continue;
            float y=std::max(0.f,earth(x,z))-.0021f;
            put(edging,single[grit.index(16)],f*patch*at(x,y,z)*rotY(grit.range(0,TAU))*
                     scale(grit.range(.29f,1.018f)),tone(0xcab08c,grit.range(.45f,1.08f)));
        }
        for(auto q:gap){
            if(grit.chance(.31f))continue;
            q.x+=grit.range(-.021f,.023f);
            q.z+=grit.range(-.026f,.019f);
            q.y=earth(q.x,q.z)-.0016f;
            put(edging,single[grit.index(16)],f*patch*translate(q)*rotY(grit.range(0,TAU))*
                     scale(grit.range(.212f,.619f)),tone(0xc9a97e,grit.range(.48f,.94f)));
        }
        Mesh combined;
        geo::append(combined,bedded,patch);
        add(edging,combined,f);
    }
}

void Square::handoff(){
    w.occupy(-60,14,34,82);
    auto t=at(0,level,0);
    anchor("stall",t,{-12.75f,0,78.5f},quarterTurn);
    anchor("stall",t,{-6.2f,0,78.5f},-quarterTurn);
    for(float z:{36,43,51,58})anchor("stall",t,{-41,0,z},quarterTurn);
    for(float x:{-34,-26,-14,-5,5,14})anchor("stall",t,{x,0,32});
    anchor("donkey",t,{-4,0,58},1.7f);
    for(V3 p:std::array<V3,6>{{{-51,0,73},{-23,0,74},{4,0,75},
                                {27,0,22},{30,0,51},{-34,0,63}}})
        anchor("tree",t,p);
    for(V3 pair:std::array<V3,6>{{{-15.07f,1.42f,56.62f},{-12.2f,1.92f,46.7f},
                                 {8.35f,.69f,52.46f},{-28,.56f,52},{19,2.19f,39},{-19,.9f,38.9f}}}){
        V3 c{pair.x,0,pair.z},u=rotY(pair.y).z;
        anchor("person",t,c-u*.72f,pair.y);
        anchor("person",t,c+u*.72f,pair.y+PI);
    }
    w.paths.push_back({"lane",{{-10,15,82},{-10,15,69},{30,15,42},{34,15,42}},3});
}

struct View { V3 eye,aim;float vfov; };
void views(World& w){
    auto show=[&](Name subject,const Affine& f,View a,View b,View c,View d){
        int k=0;
        const char* suffix[]={"face","oblique","join","detail"};
        for(View view:{a,b,c,d}){
            std::string id="agora-"+std::string(subject)+"-"+suffix[k++];
            w.view(id,point(f,view.eye),point(f,view.aim),view.vfov);
        }
    };
    show("square",{},{{-13,100,95},{-13,15,48},45},{{65,65,112},{-16,16,47},38},
         {{28,16.75f,43},{35,15,42},40},{{32.83f,15.82f,41.45f},{34,15,42},38});
    show("walk",{},{{-10,18.52f,81.8f},{-10,15,74},43},{{-7,16.31f,77},{-10,15,75},46},
         {{-8,16.66f,83.74f},{-10,15,81.54f},42},{{-9.73f,15.57f,74.56f},{-9.48f,15,73.97f},41});
    show("turn",{},{{-9.933f,17.949f,78.213f},{-9.83f,15,73.46f},53},
         {{-10.267f,15.615f,76.337f},{-8.08f,15,73.25f},42},
         {{-7.986f,15.369f,75.623f},{-6.692f,15.08f,74.89f},31},
         {{-9.679f,15.442f,75.754f},{-9.362f,15,75.104f},37});
    show("skid",{},{{-9.46f,16.721f,77.32f},{-9.92f,15,74.78f},44},
         {{-8.07f,15.432f,74.143f},{-9.831f,15,74.961f},41},
         {{-10.471f,15.46f,75.986f},{-10.64f,15,75.267f},37},
         {{-9.685f,15.231f,74.456f},{-9.312f,15,74.174f},32});
    show("cross",{},{{-11.01f,17.123f,75.71f},{-11.08f,15.477f,66.49f},33},
         {{-16.28f,15.67f,71.07f},{-8.63f,15.13f,65.75f},26},
         {{-12.21f,15.454f,69.27f},{-11.93f,15.113f,66.94f},22},
         {{-8.339f,15.274f,66.73f},{-7.726f,15.089f,63.452f},22});
    show("verge",{},{{-16.13f,17.36f,39.841f},{-14.97f,15.35f,32.778f},42},
         {{-43.413f,16.65f,44.3f},{-45.253f,15.12f,39.9f},42},
         {{-33.684f,15.353f,29.217f},{-33.322f,15,28.241f},44},
         {{-43.12f,15.312f,42.81f},{-42.26f,15,42.715f},38});
    show("repairs",{},{{-23,18.89f,45.24f},{-23,15,43},37},{{-25,15.92f,44.62f},{-23,15,43},33},
         {{-23.63f,15.38f,43.68f},{-23,15,43.26f},36},{{-23,15.33f,43.57f},{-23.05f,15,43.12f},43});
    for(int i:{0,1}){
        auto t=i==0?plan(-11.6f,26.9f,0):plan(-47,40,quarterTurn);
        float span=i==0?32.4f:23.8f;
        Name name=i==0?"north":"west";
        float side=i==0?1.f:-1.f;
        show(name,t,{{0,5.84f,span*1.46f},{0,3,0},49},{{side*(span+11),12.65f,21},{side*span*.33f,2,0},44},
             {{side*(span+.65f),1.04f,3},{side*span,.518f,.24f},40},
             {{side*(span-2),3.7f,1.754f},{side*span,i==0?4.967f:4.713f,0},39});
        float x=i==0?-18.f:-10.2f;
        show(i==0?"north-walk":"west-walk",t,
             {{span+1.51f,1.99f,-2.3f},{-4,2,-2.29f},53},
             {{x+6.87f,2.12f,-.67f},{x,2,-6.08f},44},
             {{x+1.36f,3.26f,-2.96f},{x,5.34f,-4.22f},48},
             {{x+.91f,1.041f,-2.91f},{x,.63f,-4.22f},35});
        float door=i==0?-21.6f:-13.6f;
        show(i==0?"north-room":"west-room",t,
             {{door,1.79f,-3.21f},{door,1.68f,-7.75f},44},
             {{door+2.65f,1.55f,-5.84f},{door,1.64f,-7.75f},53},
             {{door-.22f,.945f,-6.71f},{door-.56f,.57f,-7.76f},40},
             {{door+1.06f,2.41f,-6.86f},{door+.72f,2.781f,-7.73f},37});
        show(i==0?"north-roof":"west-roof",t,
             {{1,26,14},{1,6,-5},32},{{span+6,10,-11},{span-1,6.5f,-6},40},
             {{span-1,4.78f,1.82f},{span-1,5.79f,.516f},41},
             {{span-1.47f,6.21f,1.178f},{span-1.37f,5.95f,.509f},34});
    }
    auto n=plan(-11.6f,26.9f,0);
    show("business",n,{{3.38f,2.059f,12.34f},{1.591f,1.748f,1.241f},29},
         {{9.433f,2.038f,2.698f},{-8.551f,1.841f,-2.729f},31},
         {{3.043f,.705f,-5.786f},{2.787f,.426f,-7.686f},39},
         {{4.316f,1.174f,-6.547f},{4.085f,.76f,-7.237f},39});
    show("counter",n,{{-26.926f,2.116f,.685f},{-25.46f,1.211f,-2.29f},41},
         {{-23.19f,2.454f,-.607f},{-25.55f,1.161f,-2.27f},43},
         {{-25.07f,.614f,-1.243f},{-24.57f,.783f,-2.189f},33},
         {{-26.747f,1.628f,-1.631f},{-26.239f,1.26f,-2.33f},44});
    show("bundle",n,{{-12.682f,1.317f,.275f},{-10.764f,.831f,-2.29f},37},
         {{-12.559f,1.644f,-.82f},{-10.682f,.906f,-2.19f},39},
         {{-9.47f,.652f,-1.345f},{-9.818f,.553f,-2.243f},39},
         {{-10.99f,1.149f,-1.371f},{-10.662f,.867f,-2.246f},42});
    auto westRange=plan(-47,40,quarterTurn);
    show("pottery",westRange,{{1.555f,1.477f,.213f},{3.313f,1.184f,-1.822f},43},
         {{.552f,1.872f,-1.175f},{3.166f,1.261f,-1.823f},39},
         {{5.371f,.857f,-.845f},{4.558f,.687f,-1.773f},37},
         {{2.815f,1.613f,-1.117f},{2.881f,1.193f,-1.674f},37});
    show("chamber",n,{{-21.78f,1.95f,-8.861f},{-21.12f,1.236f,-11.198f},73},
         {{-24.03f,2.476f,-10.51f},{-21.8f,1.53f,-7.67f},56},
         {{-20.69f,1.504f,-9.429f},{-21.623f,1.357f,-8.158f},37},
         {{-21.481f,.703f,-8.843f},{-22.201f,.525f,-8.086f},39});
    show("order",n,{{16.07f,3.11f,3.82f},{16.2f,3,0},81},{{24.08f,1.89f,3.401f},{18.37f,2.59f,0},55},
         {{18.534f,2.399f,.97f},{18,2.302f,0},41},
         {{18.183f,4.23f,.866f},{18,4.306f,0},40});
    show("waiting",n,{{-25,1.62f,-4.63f},{-25,.951f,-7.34f},39},
        {{-27,.975f,-5.55f},{-25,.77f,-7.34f},35},
        {{-24,.822f,-6.64f},{-24,.612f,-7.31f},43},
        {{-23.43f,1.18f,-6.616f},{-24,.805f,-7.158f},40});
    auto c=plan(21,68,-quarterTurn)*at(0,.534f,0);
    show("council",c,{{0,3.8f,23.7f},{0,3.3f,7},46},{{-18,11,21},{0,3,1},41},
         {{5,1.3f,12.21f},{4.85f,.57f,8.31f},37},{{-.2f,1.79f,8.21f},{.56f,1.45f,4.39f},56});
    show("hall",c,{{0,1.743f,5.75f},{0,1.69f,-3.77f},68},{{6.75f,3.96f,-6.59f},{-.65f,1.67f,.12f},63},
         {{2.77f,3.17f,1.435f},{4.45f,4.85f,2.93f},48},{{6,3.8f,1.79f},{8.41f,3.916f,1.46f},44});
    show("shutters",c,{{-22.76f,5.373f,-.15f},{-8.42f,3.31f,-.78f},44},
         {{-13.992f,5.33f,8.83f},{-8.36f,2.7f,.26f},42},
         {{-10.793f,4.29f,-1.92f},{-8.415f,3.641f,-1.46f},41},
         {{-9.173f,3.679f,-1.592f},{-8.413f,3.228f,-2.107f},39});
    show("assembly",c,{{0,3.29f,4.49f},{0,0,-2},66},{{-5.43f,2.19f,1.76f},{2,1.15f,-3.77f},55},
         {{-4.73f,1.69f,-3.83f},{-5.54f,.55f,-5.88f},45},
        {{-3.234f,1.02f,-4.663f},{-3.046f,.531f,-5.828f},39});
    show("clerk",c,{{2.518f,1.54f,3.77f},{2.654f,.461f,1.51f},37},
        {{4.11f,1.27f,.46f},{2.67f,.64f,1.46f},41},{{3.67f,.63f,2.25f},{3.18f,.5f,1.78f},43},
        {{2.665f,1.46f,1.982f},{2.65f,.788f,1.506f},43});
    auto t=plan(-35,76,PI)*at(0,.342f,0);
    show("fountain",t,{{1.342f,2.61f,10.629f},{0,2,3},59},{{11.37f,6.89f,12.53f},{0,2,0},40},
         {{-3.89f,1.82f,7.12f},{-2.9f,.923f,3.34f},40},{{-1.74f,3.195f,4.52f},{-2.72f,3.64f,3.55f},37});
    show("basin",t,{{0,1.832f,2.868f},{0,1.325f,-2.658f},43},
         {{-3.817f,1.985f,.854f},{-.09f,1,-2.4f},42},{{-1.23f,1.886f,-1.578f},{-1.43f,.666f,-2.716f},44},
         {{.768f,1.091f,-1.446f},{1.4f,.567f,-2.644f},36});
    show("spout",t,{{1.42f,1.2f,-1.47f},{1.42f,1.224f,-3.14f},41},
         {{.68f,1.66f,-2.514f},{1.42f,1.343f,-3.1f},43},
         {{1.141f,1.267f,-2.701f},{1.42f,1.34f,-3.048f},45},
         {{1.432f,1.37f,-2.718f},{1.42f,1.369f,-3.07f},45});
    show("flow",t,{{1.42f,1.166f,-1.038f},{1.42f,1,-2.83f},36},{{.477f,1.116f,-2.175f},{1.42f,1,-2.81f},49},
         {{1.119f,.897f,-2.326f},{1.42f,.56f,-2.687f},34},{{1.56f,.74f,-2.492f},{1.42f,.56f,-2.672f},31});
    show("jars",t,{{-1.45f,1.263f,-1.185f},{-1.42f,1.072f,-2.899f},45},
         {{-3.681f,1.31f,-1.631f},{-4.92f,.752f,-1.517f},49},
         {{-2.09f,1.34f,-2.251f},{-1.42f,.86f,-2.801f},40},
         {{-1.631f,1.209f,-2.61f},{-1.46f,1.053f,-2.815f},46});
    show("drain",t,{{4,1.05f,-.21f},{4,.38f,-2.723f},38},{{5.07f,1.317f,-2.131f},{3.436f,.31f,-2.735f},49},
         {{3.48f,.81f,-2.383f},{2.793f,.539f,-2.714f},39},{{4.339f,.635f,-2.47f},{5.066f,.11f,-2.74f},36});
    show("sleeve",t,{{-1.84f,1.566f,-4.93f},{-1.424f,1.203f,-4.213f},44},
         {{1.88f,1.573f,-4.219f},{1.412f,1.302f,-4.04f},43},
         {{-1.69f,1.42f,-3.954f},{-1.461f,1.307f,-3.884f},43},
         {{1.653f,1.358f,-3.922f},{1.491f,1.26f,-3.864f},37});
    show("supply",t,{{0,1.35f,-5.963f},{0,.71f,-4.364f},76},{{-2.572f,.98f,-5.766f},{-1.42f,.58f,-4.326f},57},
         {{-2.047f,1.881f,-4.329f},{-1.42f,1.288f,-4.02f},39},
         {{-1.733f,.202f,-4.666f},{-1.531f,.092f,-4.414f},37});
    show("seat",t,{{-.837f,.344f,-2.262f},{-1.431f,.344f,-2.78f},47},
         {{-2.139f,.447f,-2.825f},{-1.416f,.347f,-2.79f},42},
         {{-.948f,.295f,-2.619f},{-1.279f,.208f,-2.727f},37},
         {{-1.126f,.749f,-2.58f},{-1.43f,.612f,-2.782f},32});
    show("curb",t,{{-1.73f,.743f,-.667f},{-.119f,.354f,-1.99f},44},
         {{-3.176f,.982f,-1.574f},{-.095f,.369f,-1.97f},39},
         {{.216f,.317f,-1.361f},{0,.231f,-1.867f},43},
         {{-1.103f,.79f,-1.657f},{-1.422f,.633f,-2.003f},33});
    show("fill",t,{{-2.041f,1.295f,-2.02f},{-1.428f,.85f,-2.821f},42},
         {{-1.74f,1.405f,-2.444f},{-1.42f,1.063f,-2.816f},39},
         {{-1.757f,.908f,-2.436f},{-1.471f,.707f,-2.656f},38},
         {{-1.58f,1.27f,-2.667f},{-1.42f,1.074f,-2.807f},37});
    show("outfall",t,{{7.061f,1.221f,-1.582f},{6.327f,-.097f,-2.707f},39},
         {{6.85f,.219f,-2.617f},{5.652f,.09f,-2.757f},34},
         {{4.072f,.176f,-2.733f},{5.487f,.098f,-2.729f},24},
         {{6.884f,-.047f,-2.431f},{6.773f,-.245f,-2.731f},35});
    show("spill",t,{{3.791f,.447f,-2.21f},{3.104f,.342f,-2.735f},43},
         {{3.781f,.201f,-2.696f},{3.188f,.173f,-2.739f},34},
         {{3.129f,.301f,-2.478f},{3.204f,.117f,-2.736f},33},
         {{2.921f,.892f,-2.449f},{2.67f,.524f,-2.737f},38});
    show("spray",t,{{6.972f,.157f,-2.596f},{6.616f,-.131f,-2.701f},55},
         {{7.014f,-.104f,-2.948f},{6.764f,-.232f,-2.736f},37},
         {{6.956f,-.134f,-2.65f},{6.775f,-.267f,-2.677f},32},
         {{6.869f,-.161f,-2.76f},{6.756f,-.261f,-2.77f},37});
    show("shoe",t,{{1.934f,.801f,-6.065f},{1.407f,.546f,-4.331f},61},
         {{1.978f,.278f,-4.736f},{1.418f,.511f,-4.387f},67},
         {{1.875f,-.021f,-4.717f},{1.433f,-.081f,-4.367f},43},
         {{1.701f,.782f,-4.868f},{1.441f,.593f,-4.435f},37});
    show("lining",t,{{2.259f,.325f,-2.646f},{.103f,.336f,-2.77f},42},
         {{-1.602f,.253f,-3.18f},{-1.429f,.251f,-2.82f},55},
         {{1.682f,.392f,-2.951f},{2.443f,.279f,-2.262f},32},
         {{-.962f,.387f,-2.485f},{-1.337f,.197f,-2.653f},39});
    for(int frame:{576,648,703,719,720})
        w.s.addCamera("agora-film-"+std::to_string(frame),sampleFilm(frame));
}

void buildAgora(World& w){
    Square square(w);
    square.earth();
    // The ranges keep the original substream offset so changes on
    // the ground never move a seat, shutter, conversation or lamp.
    square.g=Rng(seed+uint64_t(575)*0x9e3779b97f4a7c15ull);
    square.range(north,plan(-11.6f,26.9f,0),18,3.6f);
    square.range(west,plan(-47,40,quarterTurn),14,3.4f);
    square.council();
    square.fountain();
    square.handoff();
    views(w);
}
const WorldModule module{"agora",50,buildAgora};
} // namespace
} // namespace polis
