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
constexpr float halfTurn=PI/2;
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

struct Square {
    World& w;
    Scene& s;
    arch::Kit roof;
    props::Kit ware;
    Rng g{seed};
    MeshId stone[16],timber[8],column[3],postHead[3];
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
    void range(Name,const Affine&,int n,float spacing);
    void council();
    void fountain();
    void conduit(const Affine&);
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
Mesh shaft(int variant){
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
                    m.smooth(a.p,b.p,c.p,a.n,b.n,c.n,LIMESTONE,face);
                    m.smooth(a.p,c.p,d.p,a.n,c.n,d.n,LIMESTONE,face);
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
        float k=std::min(1.f,e/3.f),bend=1-sinf(halfTurn*k);
        float sign=j<6?-1.f:1.f;
        for(int i=0;i<count;i++){
            int side=i/(run+corner),n=i%(run+corner);
            V3 u=basis[side],v=basis[(side+3)%4];
            float a=std::max(n-run,0)*halfTurn/corner;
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
            float h=(.037f+loss*.71f)*(1-cosf(k*halfTurn));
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
    for(int i=0;i<3;i++){
        column[i]=s.addMesh("agora.shaft",shaft(i));
        postHead[i]=s.addMesh("agora.capital",capital(i));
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
                Affine edge=f*at(side*x,0,z-.395f)*rotY(halfTurn);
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
                float d=std::min(w*.46f,g.range(.36f,1.15f));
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
        put(name,column[j],t,tone(WHITE,g.range(.84f,1)));
        put(name,postHead[j],t,tone(WHITE,g.range(.84f,1)));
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
        float a=clamp((j-.01f)/8.f,0,1)*halfTurn;
        float h=std::min(1.f,j/8.f);
        float y=.482f-.056f*(1-cosf(a));
        float z=.218f+.055f*sinf(a);
        if(j>=9){
            float b=halfTurn*(j-8)/8;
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
    Tint wash=isNorth?0xe3c7ae:0xffecbe;
    wall(name,t*at(0,0,rear)*rotY(PI),-outer,outer,h,depth,wash);
    // At either open end a tie over one extra shaft carries the gable.
    for(float sign:{-1,1}){
        auto back=t*at(sign*outer,0,rear+depth)*rotY(sign*halfTurn);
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
        portal(name,face*at(x,0,0),width,h,depth,wash,open?1.49f:0,open?g.range(.4f,1.46f):0);
        if(j>0){
            float d=x-step;
            auto partition=t*at(d+.15f,0,rear+depth)*rotY(halfTurn);
            wall(name,partition,-(zWall-rear-2*depth),0,h,.30f,0xe3d7bc);
            float side=g.chance(.5f)?1:-1;
            benches(shade,t*at(d+side*.22f,0,zWall+.411f),2.75f,j%2==1);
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
    for(int i:{2,n-2})anchor("lamp",t,{step*(i-.5f*n),0, .68f});
    for(int i:{1,3,4,n-3,n-1})anchor("person",t,{step*(i-.5f*n)-.63f,0,-1.31f},.26f*i);
}

// Council portico facing the crossing. Three banks, separated by corner
// aisles, look towards a single speaker's step just inside the doorway.
void Square::council(){
    auto base=plan(21,68,-halfTurn);
    plinth(hall,base,17.92f,-8.88f,9.42f,3,.178f);
    auto t=base*at(0,.534f,0);
    constexpr float d=.516f,b=-8.571f,p=8.42f,front=5.34f,h=5.27f;
    constexpr Tint colour=0xffe9c7;
    wall(hall,t*at(0,0,b)*rotY(PI),-p,p,h,d,colour);
    for(float side:{-1,1}){
        auto end=t*at(side*p,0,0)*rotY(side*halfTurn);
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
                                            *rotY((bank==1?1:-1)*halfTurn);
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
        geo::append(bronze,m,rotX(halfTurn));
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

// Both feeds are continuous. For the jets, t is travel time from the lip.
// Advect narrow beads down the same parabola, then throw droplets back
// off the free surface, returning them through the pool between cycles.
void Square::water(const Affine& f){
    Mesh drop;
    geo::ellipsoid(drop,{},{.007f,.011f,.007f},WATER,11,7);
    MeshId bead=s.addMesh(stream,std::move(drop));
    Mesh m;
    constexpr float surface=.56f;
    constexpr float lip=-2.94f;
    constexpr float speed=.744f;
    auto travel=[](float y){return (std::sqrt(.32f*.32f+19.62f*(1.32f-y))-.32f)/9.81f;};
    auto pointJet=[&](float x,float t){return V3{x,1.32f-t*(.32f+4.905f*t),lip+speed*t};};
    float jetX=1.42f;
    V3 centre=pointJet(jetX,travel(surface));
    for(float x:{-jetX,jetX}){
        float stop=travel(x<0?.935f:surface-.041f);
        std::vector<geo::Knot> spurt;
        for(int j=0;j<=42;j++){
            float t=mix(-.013f,stop,float(j)/42);
            float diameter=.022f*std::sqrt(.802f/std::hypot(speed,.32f+9.81f*t));
            spurt.push_back({pointJet(x,t),diameter*g.range(.92f,1.09f)});
        }
        geo::tube(m,spurt,WATER,19);
        if(x<0){
            auto jar=pointJet(x,travel(1.068f));
            auto seat=at(jar.x,.59f,jar.z);
            block(basin,f,{jar.x,.35f,jar.z},{.335f,.45f,.391f},0xabc1c5);
            block(basin,f,{jar.x,.5575f,jar.z},{.38f,.065f,.434f},0xc7d5cd);
            ware.place(props::Item::Hydria,f*seat*rotY(-.62f),jars,seed);
        }
        // A pulse follows the jet centre. Retract it inside the continuous
        // strand and follow the same arc to the mouth on the return.
        for(int j=0;j<11;j++){
            std::vector<Affine> cycle;
            float offset=g.range(0,TAU);
            V3 d{cosf(offset),0,sinf(offset)};
            for(int k=0;k<32;k++){
                float u=k/31.f;
                float t=stop*u;
                float s=g.range(.86f,1.19f)*std::min(1.f,.07f+9*std::min(u,1-u));
                float swell=std::min(1.f,18*std::min(u,1-u));
                cycle.push_back(translate(pointJet(x,t)+d*((.017f-.009f*u)*swell))*scale({s,s*2.1f,s}));
            }
            for(int k=1;k<21;k++)
                cycle.push_back(translate(pointJet(x,stop*(1-k/21.f)))*scale(.027f));
            auto id=s.place(bead,f,INHERIT,WHITE,{},stream);
            s.animate(id,cycle,31.f/(52*stop),offset);
        }
    }
    // Single interface over the stone well, with a dimple and a broken
    // train of rings below the free jet. The floor closes the water volume.
    auto wave=[&](float x,float z){
        float r=std::hypot(x-centre.x,z-centre.z);
        float ripple=.012f*sinf(r*67.f-1.55f+.27f*sinf(31*x+44*z))*expf(-4.f*r);
        return V3{x,surface+ripple+.001f*cosf(9*x)*sinf(17*z),z};
    };
    auto ripple=[&](V3 p){
        return normalize(cross(wave(p.x,p.z+.002f)-wave(p.x,p.z-.002f),
                               wave(p.x+.002f,p.z)-wave(p.x-.002f,p.z)));
    };
    constexpr int cols=249,rows=64;
    for(int k=0;k<rows;k++)for(int i=0;i<cols;i++){
        float x=mix(-2.563f,2.563f,float(i)/cols),z=mix(-3.34f,-2.124f,float(k)/rows);
        float u=x+5.126f/cols,v=z+1.216f/rows;
        V3 a=wave(x,z),b=wave(x,v),c=wave(u,v),d=wave(u,z);
        m.smooth(a,b,c,ripple(a),ripple(b),ripple(c),WATER);
        m.smooth(a,c,d,ripple(a),ripple(c),ripple(d),WATER);
    }
    for(int i=0;i<54;i++){
        float a=TAU*(i+g.unit())/54;
        float distance=g.range(.032f,.186f),peak=g.range(.013f,.069f);
        float r=g.range(.24f,.75f);
        V3 d{cosf(a),0,sinf(a)};
        std::vector<Affine> keys;
        for(int k=0;k<16;k++){
            float x=std::min(k/12.f,1.f);
            float height=4*peak*x*(1-x)-.018f;
            keys.push_back(translate(centre+d*(.008f+distance*x)+Y*height)*scale(r));
        }
        auto id=s.place(bead,f,INHERIT,WHITE,{},stream);
        s.animate(id,keys,.75f*sqrtf(9.81f/(8*peak)),g.range(0,TAU));
    }
    add(stream,m,f);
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
        geo::ashlar(m,{x,.631f,-2.044f},{.91f,.092f,.264f},MARBLE,g.next(),.014f,0xd9ccb7);
        geo::ashlar(m,{x,.118f,-2.03f},{.91f,.133f,.263f},LIMESTONE,g.next(),.011f,0xbaa994);
    }
    geo::ashlar(m,{-2.64f,.37f,-2.735f},{.205f,.475f,1.18f},LIMESTONE,g.next(),.011f,0xd9c7a9);
    geo::ashlar(m,{-2.64f,.634f,-2.752f},{.266f,.086f,1.157f},MARBLE,g.next(),.015f,0xd9ccb7);
    geo::ashlar(m,{2.64f,.33f,-2.735f},{.205f,.402f,1.18f},LIMESTONE,g.next(),.009f,0xd9c7a9);
    for(float side:{-1,1}){
        geo::ashlar(m,{2.64f,.596f,-2.735f+side*.346f},{.266f,.162f,.481f},
                    MARBLE,g.next(),.013f,0xd9ccb7);
        geo::ashlar(m,{2.861f,.492f,-2.735f+side*.127f},{.364f,.109f,.067f},
                    LIMESTONE,g.next(),.009f,0xcdc2a6);
    }
    geo::ashlar(m,{2.841f,.49f,-2.735f},{.402f,.081f,.266f},WET_ROCK,g.next(),.004f);
    geo::slab(m,{2.73f,.451f,-2.628f},{2.972f,.451f,-2.628f},
              {2.757f,.276f,-2.628f},{2.73f,.266f,-2.628f},.211f,LIMESTONE,.009f);
    add(basin,m,f);
    auto t=f*at(0,0,-2.735f);
    // The paving stops below the channel floor. A continuous dark channel
    // bed bridges the individual stone joints and holds the last thin film.
    for(int i=0;i<5;i++){
        float x=2.741f+(i+.5f)*.531f;
        float h=.146f-i*.014f;
        geo::ashlar(m,{x,h*.25f,0},{.53f,h*.5f,.41f},WET_ROCK,g.next(),.004f);
        for(float sign:{-1,1})
            geo::ashlar(m,{x,h*.5f,sign*.216f},{.53f,h,.121f},LIMESTONE,g.next(),.008f,0xb3a899);
    }
    for(int k=0;k<6;k++){
        float x=4.784f+.104f*k;
        geo::block(m,{x,.108f,0},{.044f,.031f,.532f},BRONZE,.006f,0xbc9f82);
        for(float side:{-1,1})
            geo::post(m,{x,.066f,side*.214f},{x,.131f,side*.214f},.008f,.012f,BRONZE,10,.002f);
    }
    add(outfall,m,t);
    // The narrow nappe stays attached to the sill, then falls cleanly
    // away from the end of the chute, breaking up at the channel bed.
    std::vector<V3> nappe;
    for(int j=0;j<=64;j++)for(int k=0;k<19;k++){
        float u=std::min(1.f,j/24.f),v=std::max(0.f,(j-24)/40.f);
        float y=.559f-.025f*u-.463f*v*v+g.range(-.0015f,.0015f);
        float x=2.518f+.526f*u+.169f*v;
        float edge=.0047f*v*sinf(34*v+k*.32f);
        float rib=.0054f*sinf(1.41f*k+3*v)*v;
        nappe.push_back({x+rib,y+edge,(k-9)*(.0103f-.0053f*v)+edge});
    }
    geo::sheet(m,19,65,nappe,.008f,WATER);
    auto film=[](int i,int k){
        float x=2.734f+i*.0133f,z=k*.0163f;
        float r=hypotf(x-3.209f,z);
        float ripple=.0074f*cosf(77*r)*expf(-4.f*r)+.0018f*sinf(44*x+17*z);
        return V3{x,.094f-i*.00021f+ripple,z};
    };
    for(int i=0;i<200;i++)for(int k=-10;k<10;k++){
        m.quad(film(i,k),film(i,k+1),film(i+1,k+1),film(i+1,k),WATER);
    }
    add(stream,m,t);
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
                // Four mitred voussoirs with an actual annular cut in
                // the block for the fired sleeve behind the nozzle.
                for(int k=0;k<48;k++){
                    auto frame=[](int j){
                        float a=(j+6)*TAU/48;
                        return V3{cosf(a),sinf(a),0};
                    };
                    V3 p{x,y,0};
                    V3 u=frame(k),v=frame(k+1);
                    V3 a=p+u*.0595f,b=p+v*.0595f;
                    V3 c=p+v*(.454f/maxcomp(absv(v))),e=p+u*(.454f/maxcomp(absv(u)));
                    geo::slab(m,a,e,c,b,d,LIMESTONE,.00063f,0xdfc8a3);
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
        auto end=t*at(side*5.78f,0,0)*rotY(side*halfTurn);
        wall(spring,end,side>0?-.627f:-3.33f,side>0?3.33f:.627f,h,d,wash);
        block(spring,t,{side*5.53f,h-.298f,1.979f},{.498f,.596f,2.91f},0xe8d6b2);
        block(spring,t,{side*5.53f,h-.062f,2.00f},{.627f,.124f,2.92f},0xe3dbce);
        // The covered supply rises from below the pavement. Socketed
        // clay sections are clamped to the rear wall by seated collars.
        auto riser=t*at(side*1.42f,0,-4.387f);
        Mesh line;
        for(int j=0;j<4;j++){
            float y=-.472f+j*.394f;
            geo::lathe(line,{0,y,0},{{0,.091f},{.005f,.094f},{.065f,.096f},{.073f,.088f},
                      {.091f,.077f},{.342f,.074f},{.379f,.073f},{.391f,.069f},
                      {.449f,.069f},{.449f,.051f},{0,.053f}},TERRACOTTA,38,
                       tone(0xe8b789,g.range(.76f,1.f)));
        }
        // A cast elbow with tapered bedding collars at both ends.
        geo::tube(line,{{{0,1.093f,0},.086f},{{0,1.141f,0},.088f},
                        {{0,1.221f,.018f},.071f},{{0,1.291f,.089f},.073f},
                        {{0,1.32f,.161f},.072f},{{0,1.32f,.226f},.069f},
                        {{0,1.32f,.232f},.082f},{{0,1.32f,.283f},.082f}},BRONZE,28);
        for(float y:{.393f,.945f}){
            geo::ashlar(line,{0,y,.292f},{.343f,.197f,.487f},LIMESTONE,g.next(),.012f);
            geo::slab(line,{.128f,y-.085f,.117f},{.128f,y-.085f,.538f},
                           {.128f,y-.423f,.538f},{.128f,y-.106f,.117f},.256f,
                       LIMESTONE,.008f,0xdac9b8);
            std::vector<V3> band;
            for(int j=0;j<2;j++)for(int k=0;k<=23;k++){
                float a=mix(-1.83f,1.83f,k/23.f);
                band.push_back({.088f*sinf(a),y+.029f-j*.058f,-.088f*cosf(a)});
            }
            geo::sheet(line,24,2,band,.012f,BRONZE);
            for(float s:{-1,1}){
                geo::block(line,{s*.105f,y,.046f},{.073f,.057f,.021f},BRONZE,.003f);
                geo::post(line,{s*.126f,y,.101f},{s*.126f,y,.026f},.008f,.012f,BRONZE,10,.001f);
            }
        }
        geo::ashlar(line,{0,-.293f,0},{.47f,.218f,.457f},LIMESTONE,g.next(),.014f);
        geo::ashlar(line,{0,-.141f,0},{.319f,.129f,.338f},LIMESTONE,g.next(),.012f);
        add(feeder,line,riser);
    }
    colonnade(spring,t*at(0,0,3.55f),4,2.75f,.714f,.32f);
    roof.roof(t*at(0,h,-.09f),spring,{11.64f,7.54f,.308f,.531f,false,PLASTER,.465f,-1,
                                         g.next(),0xffdfb4,0xd9b395,wash});
    conduit(t);
    water(t);
    auto ledge=t*at(-4.92f,0,-1.39f)*rotY(halfTurn);
    benches(shade,ledge,2.418f,false);
    ware.place(props::Item::Hydria,ledge*at(.627f,.482f,0)*rotY(.37f),jars,seed+3);
    ware.place(props::Item::Hydria,ledge*at(-.293f,.482f,0)*rotY(-2.94f),jars,seed+1);
    anchor("person",t,{1.01f,0,-1.413f},PI);
    anchor("person",t,{-3.97f,0,-1.156f},-halfTurn);
    anchor("lamp",t,{4.673f,0,2.418f});
}

// The approach has twin wheel cuts in the compacted crust. At this
// scale a hoof print needs a depression, a toe and a crumbly rear lip.
// Flatten the immediate seating and exchange sites for stable contacts.
struct Mark { V3 p;float a,b,yaw; };
float trail(float z){return -10+.218f*sinf((z-72)*.41f)+.0047f*sq(78-z);}
float wear(float x,float z){
    float d=std::abs(x-trail(z));
    float a=std::abs(d-.707f);
    float t=saturate((z-63.3f)*.3f)*saturate((81.47f-z)*2)*saturate((1.43f-d)*4);
    float debris=.664f+.19f*cosf(8.7f*z+2*x)+.19f*sinf(x*21-z*4.4f);
    return t*(debris*(.006f*hill((a-.093f)/.083f)-.013f*hill(a/.071f))
              -.002f*hill((d-.63f)/.61f)+.002f*sinf(x*16+3*z)*sinf(19*z+2*x));
}

// Chipped angular flakes derived from three offset fracture planes.
Mesh chips(Rng& g,bool cluster){
    Mesh m;
    for(int j=0;j<(cluster?14:1);j++){
        V3 c{g.range(-.16f,.16f),-.002f,g.range(-.109f,.109f)};
        float r=g.range(.005f,.021f);
        if(!cluster){c=V3{};r=.024f;}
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
    Rng grit(seed+263);
    std::vector<Mark> track;
    for(int k=0;k<3;k++)for(int i=0;i<38;i++){
        float z=81.17f-.483f*i+grit.range(-.14f,.14f);
        float x=k==0?-9.71f-.069f*(80-z):k==1?-9.58f+.281f*sinf(.64f*z):-10.79f+.52f*cosf(z*.4f);
        x+=(i%2?-1:1)*grit.range(.081f,.165f);
        track.push_back({{x,0,z},grit.range(.042f,.068f),grit.range(.062f,.118f),grit.range(-.48f,.48f)});
    }
    // A dense patch between the stalls. Farther out the earth shader
    // supplies loose grains. Do not leave a second surface beneath it.
    Mesh surface;
    auto bed=[&](float x0,float x1,float z0,float z1,float dx,float dz,bool close){
        int nx=std::ceil((x1-x0)/dx),nz=std::ceil((z1-z0)/dz);
        int width=nx+1;
        std::vector<V3> crust(width*(nz+1));
        for(int j=0;j<=nz;j++){
            for(int i=0;i<=nx;i++){
                float x=mix(x0,x1,i/float(nx)),z=mix(z0,z1,j/float(nz));
                float h=0;
                if(i>0 && j>0 && j<nz && i<nx){
                    x+=grit.range(-.22f,.22f)*dx;
                    z+=grit.range(-.22f,.22f)*dz;
                    if(close){
                        h=wear(x,z)+grit.range(-.00131f,.00131f)+.0017f*sinf(6.6f*x+7*z)*sinf(8*x-18*z);
                        for(const auto& print:track){
                            float d=z-print.p.z;
                            if(std::abs(d)>.167f)continue;
                            float u=(x-print.p.x+d*print.yaw)/print.a,v=d/print.b;
                            float r=std::sqrt(u*u+v*v);
                            h+=hill((r-1.14f)*4)*.0048f-hill(r)*.012f+
                               .007f*hill((v-.69f)*1.6f)*hill(u*2);
                        }
                    }else{
                        h=.0041f*cosf(2*x+.9f*z)*sinf(1.7f*z+.38f*x)+grit.range(-.0029f,.0029f);
                        if(z>74 || (z>29 && z<36) || x<-38 || (x>30&&z>38&&z<46))h=0;
                    }
                }
                crust[j*width+i]={x,h,z};
            }
        }
        auto tangent=[&](int i,int j){
            int q=j*width+i;
            if(i==0||i==nx||j==0||j==nz)return Y;
            return normalize(cross(crust[q+width]-crust[q-width],crust[q+1]-crust[q-1]));
        };
        for(int j=0;j<nz;j++)for(int i=0;i<nx;i++){
            int k=j*width+i;
            V3 a=crust[k],b=crust[k+width],c=crust[k+width+1],d=crust[k+1];
            float low=std::min({a.y,b.y,c.y,d.y});
            float grain=.977f+grit.range(-.026f,.026f)+.017f*sinf(a.x*3+a.z);
            Tint t=tone(0xffe3b3,grain*clamp(1+low*6,.78f,1));
            V3 na=tangent(i,j),nb=tangent(i,j+1),nc=tangent(i+1,j+1),nd=tangent(i+1,j);
            if(grit.chance(.5f)){
                surface.smooth(a,b,c,na,nb,nc,SAND,t);
                surface.smooth(a,c,d,na,nc,nd,SAND,t);
            }else{
                surface.smooth(b,c,d,nb,nc,nd,SAND,t);
                surface.smooth(b,d,a,nb,nd,na,SAND,t);
            }
        }
    };
    bed(-12.28f,-7.36f,63,81.48f,.016f,.017f,true);
    bed(-60,-12.28f,63,81.48f,.488f,.495f,false);
    bed(-7.36f,34,63,81.48f,.484f,.48f,false);
    bed(-60,34,14,40,.418f,.418f,false);
    bed(-60,31.61f,40,44,.44f,.448f,false);
    bed(-60,34,44,63,.434f,.443f,false);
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
    // Pairs of old stone patches where a section of packed walk broke
    // down in the rain. Raised off the crust by at most a finger.
    for(V3 centre:std::array<V3,4>{{{-23,0,43},{8,0,41},{-28,0,63},{27,0,29}}}){
        auto patch=f*translate(centre)*rotY(grit.range(-.4f,.4f));
        for(int j=-2;j<=2;j++)
            for(int k=-3;k<=3;k++){
                if(j*j*.14f+k*k*.107f+grit.range(-.2f,.19f)>1) continue;
                auto loc=patch*at(k*.381f+j*.093f,-.069f,j*.301f);
                block(edging,loc,{}, {.373f,grit.range(.137f,.177f),.29f},
                      tone(0xdfc09f,grit.range(.65f,.91f)));
            }
    }
    MeshId single[16],multiple[16];
    for(int i=0;i<16;i++){
        single[i]=s.addMesh(floorName,chips(grit,false));
        multiple[i]=s.addMesh(floorName,chips(grit,true));
    }
    for(int i=0;i<54100;i++){
        bool narrow=i<16700;
        float x=grit.range(narrow?-16:-45,narrow?-4:32);
        float z=grit.range(narrow?58:28,narrow?81.33f:81.31f);
        if((x>31.35f&&z>=39.78f&&z<=44.22f) || (x>9&&z>56) || (x<-27&&z>69))continue;
        bool group=grit.chance(.36f);
        float size=grit.range(.47f,1.71f);
        float h=wear(x,z);
        if(std::abs(h)>.0015f && group)continue;
        if(z<63 || x<-12.28f || x>-7.36f)h=0;
        float base=std::min(h,0.f)-.0021f;
        float v=grit.range(.53f,1.07f);
        auto a=f*at(x,base,z)*rotY(grit.range(0,TAU))*scale(size);
        put(floorName,(group?multiple:single)[grit.index(16)],a,tint({v,v*.97f,v*.89f}),
            grit.chance(.581f)?MARBLE:LIMESTONE);
    }
}

void Square::handoff(){
    w.occupy(-60,14,34,82);
    auto t=at(0,level,0);
    anchor("stall",t,{-12.75f,0,78.5f},halfTurn);
    anchor("stall",t,{-6.2f,0,78.5f},-halfTurn);
    for(float z:{36,43,51,58})anchor("stall",t,{-41,0,z},halfTurn);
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
    show("repairs",{},{{-23,18.89f,45.24f},{-23,15,43},37},{{-25,15.92f,44.62f},{-23,15,43},33},
         {{-23.63f,15.38f,43.68f},{-23,15,43.26f},36},{{-23,15.33f,43.57f},{-23.05f,15,43.12f},43});
    for(int i:{0,1}){
        auto t=i==0?plan(-11.6f,26.9f,0):plan(-47,40,halfTurn);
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
    show("chamber",n,{{-21.78f,1.95f,-8.861f},{-21.12f,1.236f,-11.198f},73},
         {{-24.03f,2.476f,-10.51f},{-21.8f,1.53f,-7.67f},56},
         {{-20.69f,1.504f,-9.429f},{-21.623f,1.357f,-8.158f},37},
         {{-21.481f,.703f,-8.843f},{-22.201f,.525f,-8.086f},39});
    show("order",n,{{16.07f,3.11f,8.057f},{16.2f,3,0},49},{{26.08f,2.44f,6.191f},{18.37f,2.59f,0},45},
         {{18.534f,2.399f,.97f},{18,2.302f,0},41},
         {{18.183f,4.23f,.866f},{18,4.306f,0},40});
    show("waiting",n,{{-25,1.62f,-4.63f},{-25,.951f,-7.34f},39},
        {{-27,.975f,-5.55f},{-25,.77f,-7.34f},35},
        {{-24,.822f,-6.64f},{-24,.612f,-7.31f},43},
        {{-23.43f,1.18f,-6.616f},{-24,.805f,-7.158f},40});
    auto c=plan(21,68,-halfTurn)*at(0,.534f,0);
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
    show("fountain",t,{{0,2.55f,15.72f},{0,2,3},44},{{11.37f,6.89f,12.53f},{0,2,0},40},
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
    show("supply",t,{{0,1.22f,-8.04f},{0,.64f,-4.364f},42},{{-2.572f,.98f,-5.766f},{-1.42f,.58f,-4.326f},57},
         {{-1.834f,1.576f,-4.797f},{-1.42f,1.288f,-4.16f},36},
         {{-1.791f,.653f,-4.773f},{-1.42f,.384f,-4.354f},38});
    show("lining",t,{{2.29f,.37f,-2.727f},{-.946f,.351f,-2.74f},36},
         {{-.77f,.43f,-2.369f},{-1.63f,.315f,-2.857f},36},
         {{1.356f,.442f,-2.893f},{2.524f,.282f,-2.172f},35},
         {{-.962f,.387f,-2.485f},{-1.337f,.197f,-2.653f},39});
    for(int frame:{576,648,719})
        w.s.addCamera("agora-film-"+std::to_string(frame),sampleFilm(frame));
}

void buildAgora(World& w){
    Square square(w);
    square.earth();
    square.range(north,plan(-11.6f,26.9f,0),18,3.6f);
    square.range(west,plan(-47,40,halfTurn),14,3.4f);
    square.council();
    square.fountain();
    square.handoff();
    views(w);
}
const WorldModule module{"agora",50,buildAgora};
} // namespace
} // namespace polis
