#include "terrain.hpp"
#include "world.hpp"
#include "geom.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <stdexcept>

namespace polis {
namespace {

using geo::Rng;
constexpr uint32_t rootSeed=0x48c2cb56;

float sq(float x) {return x*x;}
float step(float a,float b,float x) {x=saturate((x-a)/(b-a)); return x*x*(3-2*x);}
float box(float x,float z,float x0,float z0,float x1,float z1) {
    return std::max({x0-x,x-x1,z0-z,z-z1});
}
float gauss(float x,float z) {return expf(-sq(x)-sq(z));}

// Smooth correlated stone and soil, with no bitmap representation.
float field(int x,int z) {
    uint32_t u=uint32_t(x)*0xd6e8feb9u+uint32_t(z)*0xa52fb2c1u+rootSeed;
    u^=u>>16; u*=0x7feb352d; u^=u>>15; u*=0x846ca68b; u^=u>>16;
    return float(u>>8)*0x1p-23f-1;
}
float noise(float x,float z) {
    int i=int(floorf(x)),j=int(floorf(z));
    float u=step(0,1,x-i),v=step(0,1,z-j);
    return mix(mix(field(i,j),field(i+1,j),u),mix(field(i,j+1),field(i+1,j+1),u),v);
}
float fbm(float x,float z,int n=5) {
    float sum=0,a=.62f;
    while(n--) {
        sum+=a*noise(x,z);
        float u=1.87f*x-.94f*z+27.18f;
        z=.94f*x+1.87f*z-18.9f;
        x=u; a*=.515f;
    }
    return sum;
}

// Wet-season runnels meet in sharper valleys lower down the folds.
float ravines(float x,float z) {
    float d=0,a=.62f;
    for(int i=0;i<5;i++) {
        float r=fabsf(noise(x,z));
        d+=a*(r-.32f);
        a*=.538f;
        float u=2.05f*x+.68f*z;
        z=2.05f*z-.68f*x+6.2f;
        x=u;
    }
    return d;
}

struct Field {
    float west,east,foot,width,y,rise,bend;
    int count;
    float deflection(float x) const {
        float u=(x-west)/(east-west);
        return bend*(u-.4f)+1.6f*sinf(5*u+y)+.65f*sinf(.136f*x);
    }
    float contour(float x,int i) const {
        return foot-width*i+deflection(x);
    }
    float grade(float x) const {
        return .016f*(x-.5f*(east+west))+.24f*sinf(x*.081f+y)+.07f*sinf(x*.25f);
    }
    // Stagger access at the short end of each cropped strip.
    float end(int i) const {return east-(i%3)*2.1f;}
    float start(int i) const {return west+((i+1)%4)*1.45f;}
    float fit(float x,float z,float h) const {
        if(x<west-44 || x>east+44 || z<foot-count*width-57 || z>foot+57) return h;
        float v=contour(x,0)-z;
        int i=std::clamp(int(floorf(v/width)),0,count-1);
        float a=v-i*width;
        // The shoulder rolls over onto a battered, stone-faced scarp.
        float f=step(-.66f,.16f,a);
        float y0=y+grade(x)+rise*(i+f-1)+.022f*(a+width*(1-f));
        float u=std::max(std::max(west-x,x-east),std::max(-v,v-width*count));
        float apron=29+10*noise(x*.043f,z*.045f);
        float mask=step(apron,-1,u);
        if(u>0) {
            // First follow the natural grade out from the last cropped
            // contour. There is no vertical edge through the ends of rows.
            y0+=step(0,12,u)*(1.24f*fbm(x*.14f,z*.13f)+clamp(h-y0,-.19f*u,.19f*u));
        }
        float r=mask*.042f*noise(.71f*x,.76f*z);
        return mix(h,y0+r,mask);
    }
};
constexpr Field fields[]={
    {-365,-236,  22, 8.5f, 26.8f,1.56f, 6,7},
    {-563,-453, -65,11.0f, 49.4f,2.05f,-8,6},
    { 244, 368,  64,10.0f, 21.6f,1.85f, 9,6},
    { 264, 352, -17, 8.8f, 35.3f,1.78f,-6,5},
    {-123, -35,-193,10.5f, 64.7f,1.75f, 7,5},
    {  -5, 106,-205, 8.6f, 65.4f,1.64f,-9,6},
    {-362,-254,-237, 9.5f,100.8f,1.71f,-6,5}
};

float roadZ(float x) {
    float s=-201.134f-x;
    return 48+step(2,60,s)*(11*sinf(s*.038f)+.056f*s-2.5f*sinf(s*.074f))
             -step(227,570,s)*94;
}
float roadY(float x) {
    float s=-201.134f-x;
    return 17.5f+step(2,74,s)*(2.1f+.018f*s-1.25f*sinf(s*.049f))
                  +step(230,720,s)*17;
}
float roadWeight(float x) {return step(-193,-197,x)*step(-939,-868,x);}
float road(float x,float z,float h) {
    if(x<-939 || x>-193) return h;
    float d=z-roadZ(x);
    if(fabsf(d)>24) return h;
    float a=fabsf(d+.049f*noise(x*.56f,7));
    float wheel=expf(-sq((a-.69f)/.15f));
    float y=roadY(x)+step(-204,-212,x)*(-.029f*sq(std::min(a,2.f))
            -(.081f+.019f*noise(.8f*x,z))*wheel+.026f*noise(x*2,z*2)
            -.221f*expf(-sq((a-1.96f)/.27f)));
    float shoulder=step(2.25f,clamp(3.f+1.62f*fabsf(h-y),4,24),a);
    return mix(h,y,roadWeight(x)*(1-shoulder));
}

// Long-wavelength folds with independent drainage basins on three divides.
// Z is distance inland on this section.
float mountain(float x,float Z) {
    float p=x+.2f*Z;
    float u=fbm(x*.0013f,Z*.0014f,3);
    float q=Z+85*u;
    float a=q-925-137*sinf(p*.0042f), b=q-2350-362*sinf(x*.0025f-1.6f);
    float c=q-5170-544*sinf(x*.0011f);
    float knoll=gauss(a/350,0)*(65+25*sinf(p*.005f+1.4f)+26*u);
    float foothills=gauss(b/810,0)*(182+61*sinf(.0028f*x-.6f)+42*u);
    float massif=gauss(c/1670,0)*(492+65*sinf(.00119f*x-2.91f)+59*u);
    float scale=clamp(Z*.092f,72,590);
    auto fold=[&](float r) {
        float v=x/r+.68f*u, w=Z/r+.25f*noise(x/r,Z/r);
        return .62f*fbm(v*.74f,w*.97f,6)+.85f*ravines(v*1.8f,w*.93f);
    };
    float relief=mix(mix(fold(83),fold(245),step(720,2340,Z)),fold(496),step(2680,4780,Z));
    float inland=37+knoll+foothills+massif+scale*(.102f+.264f*relief)
              +12*fbm(x*.009f,Z*.008f);
    return std::max(6.f,inland);
}

// Two uplifted shelves. Their coastlines are the actual zero crossing of
// the submerged ridge, with the same cut gullies as the northern massif.
float island(float x,float z,float rx,float rz,float crest) {
    float v=x/rx,w=z/rz;
    if(fabsf(v)>1.8f || fabsf(w)>1.8f) return -84;
    w+=.19f*sinf(v*4.8f)+.13f*v;
    float warp=fbm(v*2,w*1.65f);
    float distance=sqrtf(sq(v)+sq(w))+.19f*warp+.07f*noise(6*v,8*w);
    float ridges=1-distance+.13f*noise(3*v,3*w);
    float detail=fbm(x*.023f,z*.022f,6)+ravines(x*.032f,z*.024f);
    return std::max(-84.f,crest*(.92f*ridges+.16f*detail+.13f*warp));
}
float seaBed(float x,float z) {
    float a=fabsf(x);
    if(z>=950) {
        if(z<2100 && x<-375) return island(x+760,z-1700,249,161,51);
        if(z<3210 && x>-375) return island(x-470,z-2350,467,217,82);
        return -84;
    }
    float bank=step(188,280,z);
    float surf=fbm(x*.046f,z*.052f,4);
    float ripples=.17f*noise(.48f*x,.39f*z)+.047f*noise(1.7f*x,1.3f*z);
    float depth=3.1f+.020f*std::max(0.f,z-155)+bank*2.9f+step(245,379,z)*17+step(339,810,z)*54;
    // Dredged run down the middle. Lighter, patchy shoals skirt the moles.
    float t=z-(100-a)*.243f;
    float shoal=step(23,58,a)*(2.62f*gauss((t-246)/24,0)+1.32f*gauss((a-145)/18,0));
    float h=-depth+(1.36f+1.49f*bank)*surf+ripples+shoal;
    return std::min(h,-2.83f-.08f*ripples);
}
float slope(float z) {
    if(z<-155) return 56+32*step(155,545,-z)+22*(1-expf((z+155)/128));
    if(z<-90) return mix(56,45,(z+155)/65);
    if(z<-45) return mix(45,34,(z+90)/45);
    if(z<0) return 24-z*(10.f/45.f);
    if(z<14) return 24-z*(4.f/14.f);
    if(z<82) return 20-(z-14)*(5.f/68.f);
    if(z<124) return 15-(z-82)*(11.f/42.f);
    if(z<136) return 4-(z-124)*(2.5f/12.f);
    return 1.5f;
}
float landscape(float x,float z) {
    float a=fabsf(x);
    if(z<-810) return mountain(x,-z);
    float coast=step(166,313,a);
    float beach=150;
    if(coast>0) {
        beach+=coast*(75+40*sinf(.015f*x)+27*sinf(.023f*x)+55*fbm(x*.008f,z*.008f)
              +27*fbm(x*.041f,z*.042f)+148*step(465,2350,a));
    }
    if(z>beach+64 || z>890) return seaBed(x,z);
    float h=slope(z);
    float rim=1-step(0,100,box(x,z,-204,-160,202,141));
    if(rim<1) {
        float outer=step(210,510,a);
        float foothill=fbm(x*.008f,z*.008f);
        float channels=ravines(x*.021f,z*.016f);
        float rise=13*foothill+8.4f*channels+2.5f*fbm(x*.081f,z*.078f);
        float west=55*gauss((x+304)/131,(z+179)/103);
        float gully=fbm(.056f*x,.071f*z);
        float edge=box(x,z,-204,-160,202,141);
        h+=west*step(0,53+22*gully,edge);
        h+=step(0,18,edge)*gauss((x+234)/45,(z+137)/73)*
           (5*ravines(x*.126f,z*.17f)+1.82f*fbm(x*.36f,z*.38f,4));
        h+=(1-rim)*(rise+7+outer*(13+24*foothill));
        h=mix(h,mountain(x,-z),step(252,722,-z));
    }
    if(z>=75) {
        float f=step(82,171,z);
        float point=5.3f+8.1f*fbm(.017f*x,z*.013f)+.112f*(beach-z)+2.5f*fbm(.081f*x,z*.064f);
        h=mix(h,std::max(4.f,point),coast*f);
        float mask=step(beach-14*coast,beach+5+42*coast,z);
        if(mask>0) {
            float bed=seaBed(x,z);
            h=mix(h,bed,mask);
        }
    }
    for(auto& farm:fields) h=farm.fit(x,z,h);
    if(x>-353 && x<-145 && z>-244 && z<-56) {
        float r=hypotf(x+264,z+170);
        float along=.70f*(x+264)+.71f*(z+170);
        float fall=step(0,.48f,along/std::max(.01f,r))*step(112,88,r);
        h=mix(h,std::max(h,123.5f-.81f*r+1.85f*fbm(x*.143f,z*.124f)),step(58,27,r));
        float bank=122.9f-.65f*r+std::min(1.7f,.112f*r)*fbm(x*.17f,z*.26f);
        h=mix(h,std::min(h,bank),fall);
        float tread=step(7,1.6f,r);
        h=mix(h,123.3f,tread*step(3.2f,1.45f,along));
    }
    return road(x,z,h);
}

// Cross-cut tilted beds. The spur narrows irregularly as it rises, with
// rougher, more deeply incised relief at its foot.
float cragDistance(float x,float z) {
    return std::min({box(x,z,22,-126,140,-63),box(x,z,22,-64,55,-48),box(x,z,104,-64,140,-48)});
}
float spur(float x,float z,float h) {
    float d=cragDistance(x,z);
    if(d>23) return h;
    if(d<=0) return 83.88f;
    float neck=step(.3f,4,d)*step(23,17,d);
    float warp=fbm(.114f*x,.097f*z);
    float q=d+neck*(3.5f*warp+1.32f*ravines(.17f*x,.19f*z));
    float face=step(-7.6f,28.4f,q)*1.285f-.147f;
    float y=mix(83.88f,h,saturate(face));
    float joint=y*.39f+x*.091f-z*.061f+warp*.65f;
    float split=step(.42f,.495f,fabsf(joint-floorf(joint)-.5f));
    y+=neck*(1.48f*fbm(x*.64f,z*.59f,4)-split*.74f);
    y=mix(h,y,step(23,19,d));
    float fan=std::max(0.f,22.8f-d)*(.61f+.16f*warp)+.13f*noise(x*1.4f,z*1.6f);
    y=std::max(y,h+fan*step(10,16,d)*step(23,22,d));
    return clamp(y,h,83.88f-.035f*step(0,2,d));
}

float site(float x,float z) {
    float h=landscape(x,z);
    if(fabsf(x)>194 || z>177 || z<-152) return h;
    h=spur(x,z,h);
    // The first landing below the gate is supported on backed courses.
    float d=box(x,z,38,-48,58,26);
    if(d<4) {
        float k=clamp(26-z,0,39);
        float axis=0;
        for(int i=0;i<4;i++) axis+=saturate((k-i*10.15f)/8.55f);
        float cut=20.27f+axis*5.25f;
        if(z<-19) {
            for(int i=2;i<=5;i++) cut+=7*step(-19-4*i,-19.5f-4*i,z);
            cut=mix(cut,83.88f,step(-43,-48,z));
        }
        // Contained stone fill shoulders both straight flanks of the stair.
        float bed=std::min(cut,h+step(5,-15,z)*(14+35*step(-23,-48,z)));
        h=mix(h,bed,step(3,0,d));
    }
    // The return at the east cheek can be built above this lower seat.
    // Keep the *rock* cut below the market ray through the wall inset.
    if(x>=55 && x<=104 && z>-63 && z<-22)
        h=std::min(h,83.88f-.515f*(z+63));
    d=box(x,z,34,26,54,44);
    if(d<3) {
        float cut=14.88f+3*saturate((42-z)/6)+3*saturate((34-z)/6);
        cut=mix(cut,14.88f,step(42,37,x));
        h=mix(h,std::min(h,cut),step(3,0,d));
    }
    h=mix(h,14.88f,step(6,0,box(x,z,-60,14,34,82)));
    h=mix(h,slope(z)-.12f,step(1.8f,0,box(x,z,100,4,104,124)));
    if(x<-72 && z<-10) {
        float r=hypotf(x+127,z+45);
        float y=33.88f+13.52f*saturate((r-14)/28)*step(-45,-58,z);
        float envelope=std::min(std::max(r-42,z+42),box(x,z,-150,-51,-104,-23));
        h=mix(h,y,step(6,0,envelope));
    }
    h=mix(h,14.88f-.25f*clamp(z-82,0,54),step(2,0,box(x,z,-14.5f,82,-5.5f,136)));
    h=mix(h,1.38f,step(1,0,box(x,z,-150,136,150,150)));
    if(z>150 && z<164 && fabsf(x)<154) {
        float water=std::min(h,seaBed(x,z));
        h=mix(h,water,step(150,150.29f,z)*step(164,159,z)*step(154,150,fabsf(x)));
    }
    if(x<-80 && z>89) {
        float u=(x+130)*.96592583f-(z-150)*.25881905f;
        float t=(x+130)*.25881905f+(z-150)*.96592583f;
        float slot=box(u,t,-.65f,-42.65f,37.85f,15.65f);
        h=mix(h,std::min(h,-.65f-.085f*t),step(1.66f,0,slot));
    }
    return h;
}

// Dyadic cells with finer runs along the physical breaks in grade. Adjacent
// leaves share every edge vertex, even across multiple resolutions. The
// height sampler below reconstructs just the cell hit by a query.
constexpr int n=16;
struct Tile {
    float x,z,w;
    bool near(float left,float top,float right,float bottom) const {
        return x+w>left && z+w>top && x<right && z<bottom;
    }
    bool divide() const {
        float s=w/n;
        if(s>128) return true;
        if(s>32 && near(-8700,-8000,8700,480)) return true;
        if(s>16 && near(-4830,-6320,4630,420)) return true;
        if(s>8 && near(-1150,-1350,1330,440)) return true;
        if(s>4 && (near(-1040,-464,971,330) || near(-1120,1450,-420,1950)
                   || near(-105,2010,1045,2640))) return true;
        if(s>2 && (near(-549,-336,472,294) || near(-1003,1525,-520,1889)
                   || near(-18,2160,963,2550))) return true;
        if(s>1 && near(-317,-224,329,201)) return true;
        if(s>.5f && (near(-168,98,-88,166) || near(-16,78,-4,137)
                  || near(-4,-146,161,-24))) return true;
        if(s>.25f && (near(36,-51,60,44) || near(-148,123,-88,161)
                   || near(-268,-175,-257,-164))) return true;
        if(s>.125f && near(-268,-174,-258,-165)) return true;
        if(s>.125f && near(-152,150,152,151)) return true;
        if(s>.125f && near(-144,96,-90,154)) {
            float X=x+.5f*w+130,Z=z+.5f*w-150;
            float u=X*.96592583f-Z*.25881905f,t=X*.25881905f+Z*.96592583f;
            if(fabsf(box(u,t,-.65f,-42.65f,37.85f,15.65f))<w*.71f+1.8f) return true;
        }
        if(s>.125f && near(-948,-66,-194,110) &&
                fabsf(roadZ(x+w*.5f)-(z+w*.5f))<w*.78f+2.38f) return true;
        if(s>1 && s<=4 && (near(-1070,1450,-447,1950) || near(-101,2000,1100,2720))
           && fabsf(seaBed(x+w*.5f,z+w*.5f))<w*.48f+2) return true;
        if(s>1 && s<=4 && (near(-692,128,-224,346) || near(218,119,743,320))
           && fabsf(landscape(x+w*.5f,z+w*.5f))<w*.51f+2) return true;
        if(s>.25f && near(18,-68,145,-26)) return true;
        if(s>.5f) for(auto& f:fields)
            if(near(f.west,f.foot-f.width*f.count-5,f.east,f.foot+9)) return true;
        return false;
    }
    Tile child(int i,int j) const {return {x+i*w*.5f,z+j*w*.5f,w*.5f};}
};
constexpr Tile whole{-16384,-16384,32768};
Tile leaf(float x,float z) {
    Tile t=whole;
    while(t.divide()) t=t.child(x>=t.x+t.w*.5f,z>=t.z+t.w*.5f);
    return t;
}
V3 at(float x,float z) {return {x,site(x,z),z};}
using Corners=std::array<V3,4>;
template<class Add>
void facet(Add& add,V3 centre,V3 a,V3 b,float span) {
    V3 c=(a+b)*.5f;
    // Sample in the neighbouring tile. Coordinates are exact dyadic
    // fractions, including along the crest and the terrace risers.
    V3 side=centre+(c-centre)*1.125f;
    if(leaf(side.x,side.z).w/n<span) {
        c.y=site(c.x,c.z);
        facet(add,centre,a,c,.5f*span);
        facet(add,centre,c,b,.5f*span);
    } else add(centre,a,b);
}
template<class Add>
void cell(Tile t,int i,int j,const Corners& p,Add add) {
    const bool boundary[]={i==0,j==n-1,i==n-1,j==0};
    float span=t.w/n;
    V3 c=(p[0]+p[2])*.5f;
    bool seam=false;
    for(int k=0;k<4;k++) if(boundary[k]) {
        V3 b=(p[k]+p[(k+1)%4])*.5f;
        V3 q=c+(b-c)*1.125f;
        seam|=leaf(q.x,q.z).w/n<span;
    }
    if(seam) {
        c.y=site(c.x,c.z);
        for(int k=0;k<4;k++) {
            V3 a=p[k],b=p[(k+1)%4];
            if(boundary[k]) facet(add,c,a,b,span);
            else add(c,a,b);
        }
    } else if(fabsf(p[0].y-p[2].y)<fabsf(p[1].y-p[3].y)) {
        add(p[0],p[1],p[2]); add(p[2],p[3],p[0]);
    } else {
        add(p[3],p[0],p[1]); add(p[1],p[2],p[3]);
    }
}

} // namespace

float ground(float x,float z) {
    Tile t=leaf(x,z);
    float s=t.w/n;
    int i=std::clamp(int((x-t.x)/s),0,n-1),j=std::clamp(int((z-t.z)/s),0,n-1);
    float u=t.x+i*s,v=t.z+j*s;
    float y=0,inside=-1e10f;
    cell(t,i,j,{at(u,v),at(u,v+s),at(u+s,v+s),at(u+s,v)},[&](V3 a,V3 b,V3 c) {
        V3 p=V3{x,0,z}-a;
        V3 q=b-a,r=c-a;
        float det=cross(q,r).y;
        float g=cross(p,r).y/det,h=cross(q,p).y/det;
        float k=std::min({g,h,1-g-h});
        if(k>inside) {inside=k; y=a.y+g*q.y+h*r.y;}
    });
    return y;
}

namespace {

// The mineral colour persists through the gullies. A thin, broken cover
// of maquis on flatter ledges gives way to bare, water-polished rock.
void earthTri(Mesh& m,V3 a,V3 b,V3 c,V3 na,V3 nb,V3 nc) {
    V3 p=(a+b+c)/3;
    float x=p.x,z=p.z;
    V3 normal=normalize(cross(b-a,c-a));
    float up=normal.y;
    Mat mat=SOIL;
    V3 tone(1);
    if(z>150 && z<150.4f && fabsf(x)<150 && up<.6f) {
        mat=WET_ROCK;
        tone=V3(.77f,.74f,.66f);
    } else if(x<-82 && x>-141 && z>96 && z<150) {
        float dry=step(-.7f,1.28f,p.y);
        mat=SOIL;
        tone=mix(V3(.44f,.46f,.48f),V3(.92f,.92f,.87f),dry);
    } else if(p.y<.29f) {
        float shell=fbm(x*.078f,z*.074f,4);
        float turf=step(-.52f,.19f,shell+.096f*noise(x*.51f,z*.56f));
        mat=(up<.56f || p.y>-.3f)?WET_ROCK:SAND;
        tone=mix({.24f,.325f,.25f},{.97f,.90f,.82f},turf);
    } else if(x<-193 && x>-939 && fabsf(z-roadZ(x))<2.46f) {
        float d=fabsf(z-roadZ(x)+.049f*noise(x*.56f,7));
        float wheel=expf(-sq((d-.69f)/.17f));
        mat=SAND;
        float verge=step(1.12f,2.34f,d+.16f*noise(1.5f*x,z*1.7f)+.17f*noise(.44f*x,z));
        tone=mix({.68f,.613f,.531f},{.25f,.245f,.175f},verge)*
             (.97f-.29f*wheel+.084f*noise(x*2,z*2));
    } else if(x<-199+8*noise(x*.039f,z*.046f) || x>199 || z<-157 || z>166) {
        bool farm=false;
        for(auto& f:fields) if(x>f.west && x<f.east && z<f.foot+9 && z>f.foot-f.width*f.count-9) {
            float v=f.contour(x,0)-z;
            farm=v>0 && v<f.count*f.width;
            if(farm) {
                float a=v-f.width*floorf(v/f.width);
                mat=SOIL;
                tone=mix(V3(1),V3(.72f,.68f,.59f),step(1.32f,2.23f,a));
                tone*=.95f+.093f*noise(x*.21f,z*.24f);
                break;
            }
        }
        if(!farm) {
            mat=SCRUB;
            tone=V3(.954f+.045f*noise(x*.0063f,z*.0056f));
        }
    } else if(cragDistance(x,z)<22 && p.y>33) {
        mat=up<.77f || fbm(x*.31f,z*.31f)>.15f?CRAG:SOIL;
        tone=V3(.89f,.815f,.725f)*(.9f+.15f*noise(.31f*x,.29f*z));
    } else {
        tone=V3(.92f,.92f,.87f);
    }
    auto shade=[&](V3 v) {
        return normalize(mix(normal,v,step(.25f,.89f,dot(normal,v))*.946f));
    };
    if(mat==SCRUB || mat==SAND || mat==WET_ROCK || (mat==SOIL && up>.82f))
        m.smooth(a,b,c,shade(na),shade(nb),shade(nc),mat,tint(tone));
    else m.tri(a,b,c,mat,tint(tone));
}
const char* zone(Tile t) {
    float x=t.x+t.w*.5f,z=t.z+t.w*.5f;
    if(z<-475) return "terrain.ridges";
    if(z>1030 && z<2950 && x<-376 && x>-1184) return "terrain.west-island";
    if(z>1770 && z<3160 && x>-152 && x<1152) return "terrain.east-island";
    if(z>440 || (z>151 && fabsf(x)<185)) return "terrain.seabed";
    if(z>95 && fabsf(x)>193) return "terrain.headlands";
    if(cragDistance(x,z)<22) return "terrain.spur";
    if(x<-196 || x>214 || z<-163) return "terrain.hills";
    return "terrain.polis";
}
void tessellate(Scene& scene,Tile t) {
    if(t.divide()) {
        for(int i=0;i<4;i++) tessellate(scene,t.child(i%2,i/2));
        return;
    }
    float s=t.w/n;
    Mesh m;
    m.tris.reserve(2*n*n);
    V3 p[n+1][n+1],norm[n+1][n+1];
    for(int i=0;i<=n;i++) for(int j=0;j<=n;j++) p[i][j]=at(t.x+i*s,t.z+j*s);
    auto h=[&](int i,int j) {
        return i<0 || j<0 || i>n || j>n ? site(t.x+i*s,t.z+j*s) : p[i][j].y;
    };
    for(int i=0;i<=n;i++) for(int j=0;j<=n;j++)
        norm[i][j]=normalize({h(i-1,j)-h(i+1,j),2*s,h(i,j-1)-h(i,j+1)});
    for(int i=0;i<n;i++) for(int j=0;j<n;j++) {
        Corners q={p[i][j],p[i][j+1],p[i+1][j+1],p[i+1][j]};
        auto normal=[&](V3 a) {
            float u=(a.x-q[0].x)/s,v=(a.z-q[0].z)/s;
            return mix(mix(norm[i][j],norm[i+1][j],u),mix(norm[i][j+1],norm[i+1][j+1],u),v);
        };
        cell(t,i,j,q,[&](V3 a,V3 b,V3 c){earthTri(m,a,b,c,normal(a),normal(b),normal(c));});
    }
    scene.place(scene.addMesh(zone(t),std::move(m)));
}
void sea(Scene& scene) {
    Mesh m;
    // A continuous closed water column. Shade only the upper interface,
    // with the floor and actual ramp cuts meeting it below the tideline.
    float r=19000;
    V3 a{-r,0,-r},b{-r,0,r},c{r,0,r},d{r,0,-r};
    V3 h{0,-112,0};
    m.quad(a,b,c,d,SEA);
    m.quad(a+h,d+h,c+h,b+h,SEA);
    m.quad(b,a,a+h,b+h,SEA);
    m.quad(c,b,b+h,c+h,SEA);
    m.quad(d,c,c+h,d+h,SEA);
    m.quad(a,d,d+h,a+h,SEA);
    scene.place(scene.addMesh("terrain.sea",std::move(m)));
}

// Construct a jointed fragment by intersecting planes normal to the three
// major joint sets and a fan of oblique shears. Every exposed plane is then
// subdivided and chipped. Matching points use the same wear displacement
// on both sides of an arris.
Mesh fracture(uint32_t seed,int divisions) {
    Rng rng(seed);
    std::vector<V3> joints={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    for(int k=0;k<18;k++) {
        float u=rng.range(-.85f,.85f),a=k*2.39996f+rng.range(-.46f,.46f);
        V3 axis{cosf(a)*sqrtf(1-u*u),u,sinf(a)*sqrtf(1-u*u)};
        joints.push_back(axis/rng.range(.79f,1.37f));
    }
    std::vector<V3> verts;
    for(size_t i=0;i<joints.size();++i) for(size_t j=0;j<i;++j) for(size_t k=0;k<j;++k) {
        V3 a=joints[i],b=joints[j],c=joints[k];
        float det=dot(a,cross(b,c));
        if(fabsf(det)<1.e-5f) continue;
        V3 p=(cross(b,c)+cross(c,a)+cross(a,b))/det;
        bool ok=true;
        for(auto v:joints) if(dot(v,p)>1.00002f) {ok=false;break;}
        if(ok) verts.push_back(p);
    }
    float drift=rng.range(3,70);
    auto wear=[&](V3 p) {
        float x=p.x+.37f*p.y+drift,z=p.z-.42f*p.y;
        float round=0;
        for(auto v:joints) round+=sq(step(.84f,1,dot(p,v)));
        float groove=fabsf(.24f*p.x+p.y-.18f*p.z+.054f*noise(4*x,4*z)-.41f*sinf(drift));
        float loss=std::max(0.f,round-1)*.045f+
                   .135f*step(.15f,.015f,groove)+.054f*fabsf(noise(x*5.4f,z*5.4f))+
                   .105f*fabsf(fbm(x*1.9f,z*2.2f,3));
        return p*(1-loss);
    };
    Mesh m;
    for(auto v:joints) {
        std::vector<V3> face;
        V3 centre;
        for(auto p:verts) if(fabsf(dot(v,p)-1)<.00005f) {face.push_back(p);centre+=p;}
        if(face.size()<3) continue;
        centre/=float(face.size());
        V3 u=normalize(face.front()-centre),w=normalize(cross(v,u));
        auto angle=[&](V3 p) {return atan2f(dot(p-centre,w),dot(p-centre,u));};
        std::sort(face.begin(),face.end(),[&](V3 a,V3 b){return angle(a)<angle(b);});
        Tint tone=tint(V3(rng.range(.905f,1)));
        for(size_t i=0;i<face.size();++i) {
            V3 a=face[i],b=face[(i+1)%face.size()];
            V3 grid[8][8];
            for(int j=0;j<=divisions;j++) for(int k=0;k<=divisions-j;k++)
                grid[j][k]=wear((centre*(divisions-j-k)+a*j+b*k)/float(divisions));
            for(int j=0;j<divisions;j++) for(int k=0;k<divisions-j;k++) {
                m.tri(grid[j][k],grid[j+1][k],grid[j][k+1],CRAG,tone);
                if(k+j+1<divisions) m.tri(grid[j+1][k],grid[j+1][k+1],grid[j][k+1],CRAG,tone);
            }
        }
    }
    return m;
}

struct Rocks {
    Scene& scene;
    std::array<MeshId,32> blocks{},chips{};

    explicit Rocks(Scene& s):scene(s) {
        for(size_t i=0;i<blocks.size();i++) {
            blocks[i]=s.addMesh("terrain.limestone",fracture(rootSeed+i,7));
            chips[i]=s.addMesh("terrain.scree",fracture(rootSeed+i+41,3));
        }
    }
    void lay(Rng& rng,const char* name,Affine pose,Mat mat=CRAG) const {
        bool small=length2(pose.x)+length2(pose.y)+length2(pose.z)<.15f;
        MeshId id=(small?chips:blocks)[rng.index(32)];
        float exposure=rng.range(.67f,1.f);
        V3 base=mix(V3(.81f,.88f,1.f),V3(1,.86f,.73f),rng.unit());
        scene.place(id,pose,mat,tint(base*exposure),{},name);
    }
    void loose(Rng& rng,const char* name,float x,float z,float radius,Mat mat=CRAG) const {
        float y=ground(x,z),t=radius*rng.range(.23f,.81f);
        Affine pose=translate({x,y+rng.range(-.19f,.41f)*t,z})*rotY(rng.unit()*TAU)
                   *rotX(rng.range(-.43f,.43f))*rotZ(rng.range(-.37f,.36f))
                   *scale({radius,t,radius*rng.range(.38f,.94f)});
        lay(rng,name,pose,mat);
    }
};

void cliffs(const Rocks& rocks) {
    Rng rng(rootSeed+1507);
    // The tectonic dip is common to the whole spur. Joint obliquity changes
    // by outcrop. Talus lies in gullies and on the low benches.
    for(int i=0;i<5400;i++) {
        float x=rng.range(2,161),z=rng.range(-146,-25);
        float d=cragDistance(x,z);
        if(d<1.2f || d>21) continue;
        float q=fbm(x*.095f,z*.106f);
        float v=.33f+step(-.42f,.53f,q);
        float a=rng.range(.52f,2.9f)*v;
        if(i<1200) a*=1.74f;
        float b=a*rng.range(.66f,2.68f),c=a*rng.range(.63f,1.47f);
        float shear=.24f+.76f*q+.24f*sinf(.16f*x+.097f*z);
        Affine dip{{1,-.21f,0},{shear,1,-.19f+.23f*q},{0,.166f,1},{}};
        Affine pose=dip*rotY(.18f+.58f*q+rng.range(-.22f,.22f))*scale({a,b,c});
        V3 bound=absv(pose.x)+absv(pose.y)+absv(pose.z);
        if(box(x,z,38-bound.x,-48-bound.z,58+bound.x,26+bound.z)<.16f) continue;
        float y=ground(x,z);
        float cap=83.31f;
        if(x+bound.x>55 && x-bound.x<104 && z+bound.z>-63)
            cap=std::min(cap,83.48f-.525f*(z+bound.z+63));
        if(y+bound.y*.44f>cap || d+std::max(bound.x,bound.z)>23) continue;
        pose.p={x,std::min(cap-bound.y,y-.03f*b),z};
        rocks.lay(rng,"terrain.spur.beds",pose,rng.chance(.063f)?LIMESTONE:CRAG);
        if(d<14 && !rng.chance(.21f)) continue;
        for(int j=0;j<9;j++) {
            float X=x+rng.range(-1.6f,1.6f),Z=z+rng.range(-1.6f,1.6f);
            float foot=ground(X,Z);
            if(cragDistance(X,Z)>22.3f || box(X,Z,38,-48,58,26)<1 || foot>cap-1) continue;
            float r=.041f+.41f*sq(rng.unit());
            float dx=ground(X+r,Z)-ground(X-r,Z),dz=ground(X,Z+r)-ground(X,Z-r);
            if(hypotf(dx,dz)>1.52f*r) continue; // scree slips off steep joints
            rocks.loose(rng,"terrain.spur.talus",X,Z,r);
        }
    }
    for(int i=0;i<4100;i++) {
        float x=rng.range(3,160),z=rng.range(-47,-24);
        float d=cragDistance(x,z);
        if(d<18.7f || d>22.5f || box(x,z,38,-48,58,26)<.85f) continue;
        float r=.033f+.31f*sq(rng.unit());
        if(ground(x,z-r)-ground(x,z+r)>r*1.95f) continue;
        rocks.loose(rng,"terrain.spur.talus",x,z,r);
    }
}

// Exposed capes carry beds right through the beach. The thin dark foot
// band and a fan of smaller submerged fragments trace the waterline.
void shoreline(const Rocks& rocks) {
    Rng rng(rootSeed+3561);
    struct Reach {float west,east,north,south; int count;};
    constexpr Reach reaches[]={{-782,-219,95,326,2200},{219,751,90,346,2200},
          {-1045,-466,1480,1920,2300},{-51,995,2030,2631,3800}};
    constexpr const char* shelf[]={"terrain.headlands.beds","terrain.headlands.beds",
        "terrain.west-island.beds","terrain.east-island.beds"};
    for(int k=0;k<4;k++) {
        auto r=reaches[k];
        for(int i=0;i<r.count;i++) {
            float x=rng.range(r.west,r.east),z=rng.range(r.north,r.south);
            float y=ground(x,z);
            if(y<-3 || (y>7 && rng.chance(.64f))) continue;
            float a=.31f+sq(rng.unit())*4.4f;
            float b=a*rng.range(.43f,1.37f);
            Affine pose=translate({x,y-b*.22f,z})*rotY(.5f+.69f*noise(x*.033f,z*.041f))*
                        rotZ(rng.range(-.42f,-.085f))*scale({a,b,a*rng.range(.41f,.95f)});
            rocks.lay(rng,shelf[k],pose,y+.6f*b<.33f?WET_ROCK:CRAG);
            if(y>1.5f) continue;
            for(int j=0;j<8;j++) {
                float X=x+rng.range(-4,4),Z=z+rng.range(-4,4);
                rocks.loose(rng,shelf[k],X,Z,.14f+sq(rng.unit())*1.3f,ground(X,Z)<.15f?WET_ROCK:CRAG);
            }
        }
        // Thin collapsed beds along each coast. Trace the actual
        // waterline, not a fixed radius or a segment of the plan.
        int steps=k<2?280:(k==2?870:1470);
        for(int i=0;i<steps;i++) {
            float u=(i+rng.unit())/steps;
            V3 o{mix(r.west,r.east,u),0,104},dir{0,0,1};
            if(k>=2) {
                o=(k==2)?V3{-760,0,1700}:V3{470,0,2350};
                dir={cosf(TAU*u),0,sinf(TAU*u)};
            }
            float lo=0,hi=k<2?300:661;
            for(int j=0;j<11;j++) {
                float d=(lo+hi)*.5f;
                V3 p=o+dir*d;
                if(site(p.x,p.z)>0) lo=d;
                else hi=d;
            }
            V3 p=o+dir*lo;
            float a=rng.range(.61f,2.38f);
            for(int j=0;j<7;j++) {
                float X=p.x+rng.range(-1.5f,1.5f),Z=p.z+rng.range(-2.1f,2.1f);
                float f=ground(X,Z);
                float radius=j==0?a:.095f+a*sq(rng.unit())*.71f;
                rocks.loose(rng,shelf[k],X,Z,radius,f+.56f*radius<.29f?WET_ROCK:CRAG);
            }
        }
    }
    for(int i=0;i<830;i++) {
        float x=rng.range(-156,159),z=rng.range(155,271);
        if(i<132) {x=rng.range(101,141);z=rng.range(162,184);}
        if(z<169 && x<-82) continue;
        if(fbm(x*.11f,z*.1f)<.034f) continue;
        for(int j=0;j<9;j++)
            rocks.loose(rng,"terrain.seabed.rubble",x+rng.range(-1,1),z+rng.range(-1,1),
                        .034f+.36f*sq(rng.unit()),rng.chance(.5f)?WET_ROCK:CRAG);
    }
    // Low apron of fallen quay spalls inside the dredged channel.
    for(int i=0;i<3100;i++) {
        float x=rng.range(-149,149);
        if(x<-82 && x>-139) continue;
        float z=150.46f+1.71f*sq(rng.unit());
        rocks.loose(rng,"terrain.seabed.rubble",x,z,.055f+.425f*sq(rng.unit()),WET_ROCK);
    }
}

void ridgeBeds(const Rocks& rocks) {
    Rng g(rootSeed+20149);
    // Outcrops follow inclined bands across the drainage valleys. A few
    // softer, deeply eroded sectors expose no high-standing stone.
    for(int i=0;i<8100;i++) {
        float band=i<4000?1:(i<6600?2:4);
        float x=g.range(-1120,1190)*band;
        float z=-g.range(690,1370)*band;
        float y=ground(x,z);
        float dip=y*.05f+.009f*x-.011f*z;
        if(sinf(dip)<-.21f || noise(x*.012f/band,z*.014f/band)<-.18f) continue;
        float a=g.range(1.78f,6.74f)*sqrtf(band);
        float yaw=-.49f+noise(x*.013f,z*.01f)*.45f;
        for(int j=0;j<7;j++) {
            float X=x+g.range(-3.3f,3.3f)*a,Z=z+g.range(-1.62f,1.62f)*a;
            float r=g.range(.26f,1.38f)*a;
            Affine pose=translate({X,ground(X,Z)-r*.091f,Z})*rotY(yaw)*rotZ(g.range(-.41f,-.08f))
                        *scale({r,r*g.range(.38f,.92f),r*.72f});
            rocks.lay(g,"terrain.ridges.beds",pose);
        }
    }
}

// Split fieldstone. The wide bed is at the bottom. The perimeter of the
// split face travels from -X to +Z around +Y and breaks at two shallow
// bevels, letting a long bond stone bear on its flat core.
Mesh wallstone(uint32_t seed) {
    Rng g(seed);
    float l=g.range(.064f,.205f),r=g.range(.071f,.22f);
    constexpr int count=12;
    V3 rim[count]={{-.5f,0,-.39f},{-.5f,0,.09f},{-.5f,0,.5f-l},
        {l-.5f,0,.5f},{-.12f,0,.5f},{.17f,0,.5f},
        {.5f-r,0,.5f},{.5f,0,.5f-r},{.5f,0,.0f},
        {.5f,0,-.36f},{.35f,0,-.5f},{-.39f,0,-.5f}};
    V3 ring[5][count];
    for(int i=0;i<count;i++) {
        V3 p=rim[i];
        p.z+=g.range(-.049f,.051f);
        p.x+=g.range(-.012f,.012f);
        float chip=g.range(.021f,.114f);
        ring[0][i]=p*.914f+V3{0,-.5f,0};
        ring[1][i]=p+V3{0,-.5f+chip,0};
        ring[2][i]=p+V3{g.range(-.019f,.021f),g.range(-.205f,.18f),g.range(-.032f,.032f)};
        ring[3][i]=p+V3{g.range(-.024f,.022f),.5f-g.range(.052f,.124f),g.range(-.031f,.026f)};
        ring[4][i]=p*(1-chip)+V3{0,.5f,0};
    }
    Mesh m;
    for(int i=0;i<count;i++) {
        int j=(i+1)%count;
        m.tri({0,-.5f,0},ring[0][j],ring[0][i],CRAG);
        m.tri({0,.5f,0},ring[4][i],ring[4][j],CRAG);
        for(int k=0;k<4;k++)
            m.quad(ring[k][i],ring[k][j],ring[k+1][j],ring[k+1][i],CRAG,
                   tint(V3(g.range(.92f,1))));
    }
    return m;
}

struct Revetment {
    Scene& scene;
    std::array<MeshId,57> blocks{};
    explicit Revetment(Scene& s):scene(s) {
        for(size_t i=0;i<blocks.size();i++)
            blocks[i]=s.addMesh("terrain.splitstone",wallstone(rootSeed+690+i));
    }
    // The lower courses key into the weathered bed. Longer stones return
    // into the retained soil. Step the joints and pin deeper gaps with
    // rubble. Face normal is generally south, with a 1 in 5 batter.
    void run(const Rocks& rocks,const Field& f,int row,Rng& g) const {
        int courses=5+g.index(3);
        float begin=f.start(row)+1.92f,end=f.end(row)-1.92f;
        auto surface=[&](float x){return f.y+row*f.rise+f.grade(x);};
        auto bed=[&](float x,int k) {
            float t=float(k)/courses;
            float heave=.045f*noise(x*.61f,k*3.1f)+.033f*sinf(.53f*x+row*1.93f);
            float bottom=surface(x)-f.rise-.23f;
            return mix(bottom,surface(x)-.075f,t)+heave;
        };
        for(int k=0;k<=courses;k++) {
            bool cap=k==courses;
            float x=begin+g.range(-.16f,.08f);
            while(x<end-.01f) {
                float next=x+(cap?g.range(.52f,.93f):g.range(.35f,.83f));
                if(end-next<.295f) next=end;
                float centre=(x+next)*.5f;
                float y0=bed(centre,k),y1=cap?y0+g.range(.143f,.208f):bed(centre,k+1);
                float pitch=(bed(next,k)-bed(x,k))/(next-x);
                float angle=(f.contour(next,row)-f.contour(x,row))/(next-x);
                float face=f.contour(centre,row)+.35f+.205f*(surface(centre)-y0)+g.range(-.047f,.048f);
                bool tie=!cap && g.chance(.16f);
                float depth=tie?g.range(.97f,1.34f):g.range(.616f,.865f);
                if(cap) {depth=g.range(.79f,.92f);face+=.058f;}
                int parts=!cap && y1-y0>.29f && g.chance(.21f)?2:1;
                float interval=(y1-y0)/parts;
                for(int part=0;part<parts;part++) {
                    V3 p{centre,y0+interval*(part+.5f),face-depth*.5f};
                    Affine pose{{1,pitch,angle},{0,1,-.19f},{0,0,1},p};
                    float width=next-x;
                    Tint col=tint(V3(1,g.range(.86f,1),g.range(.78f,1))*g.range(.62f,1.f));
                    scene.place(blocks[g.index(blocks.size())],
                                pose*scale({width,interval+.003f,depth}),g.chance(.098f)?LIMESTONE:CRAG,
                                col,{},cap?"terrain.terraces.coping":"terrain.terraces.wall");
                }
                if(!cap && g.chance(.31f))
                    rocks.lay(g,"terrain.terraces.pinning",translate({x,bed(x,k),face-.054f})*
                              scale({g.range(.079f,.132f),g.range(.046f,.094f),.158f}));
                x=next;
            }
        }
        for(int i=0;i<380;i++) {
            float x=g.range(begin,end);
            float a=g.chance(.88f)?g.range(.68f,1.18f):g.range(-1.2f,-.54f);
            rocks.loose(g,"terrain.terraces.talus",x,f.contour(x,row)+a,
                     .017f+sq(g.unit())*(a>0?.133f:.063f));
        }
    }
};

void terraces(World& w,const Rocks& rocks) {
    Revetment rev(w.s);
    int siteId=0;
    for(auto& f:fields) {
        ++siteId;
        for(int i=0;i<f.count;i++) {
            Rng rng(rootSeed+siteId*3201+i);
            rev.run(rocks,f,i,rng);
            // A dry outward path stays clear below the next wall. Vines
            // grow on two lines, with the wider olive blocks on one.
            bool oil=(siteId+i)%5<2;
            for(int p=0;p<(oil?1:2);p++) {
                float v=oil?.526f:(p?.704f:.334f);
                Path row{oil?"olive-row":"vine-row",{},oil?5.1f:1.32f};
                float lo=f.start(i)+3.35f,hi=f.end(i)-3.35f;
                int m=int(ceilf((hi-lo)/1.2f));
                for(int j=0;j<=m;j++) {
                    float x=mix(lo,hi,float(j)/m);
                    float z=f.contour(x,i)-v*f.width;
                    row.points.push_back({x,ground(x,z),z});
                }
                w.paths.push_back(std::move(row));
            }
        }
    }
}

void farmRoad(World& w,const Rocks& rocks) {
    Rng rng(rootSeed+29031);
    Path road{"farm-road",{},3.19f};
    for(int i=0;i<=932;i++) {
        float x=-201.134f-.707f*i,z=roadZ(x);
        road.points.push_back({x,ground(x,z),z});
        // A band of gravel collects on the lips of the two drainage
        // channels. Smaller chips migrate back into the wheel ruts.
        for(int k=0;k<19;k++) {
            float X=x-rng.range(0,.71f);
            float d=(rng.chance(.5f)?1:-1)*(1.53f+sq(rng.unit())*.925f);
            if(k%5==0) d=rng.range(-1.5f,1.5f);
            float r=.012f+sq(rng.unit())*(fabsf(d)>1.66f?.078f:.019f);
            rocks.loose(rng,"terrain.road.gravel",X,roadZ(X)+d,r,rng.chance(.16f)?LIMESTONE:CRAG);
        }
    }
    w.paths.push_back(std::move(road));
}

bool worked(float x,float z) {
    if(x<-191 && x>-953 && fabsf(z-roadZ(x))<5) return true;
    for(auto& f:fields)
        if(x>f.west-1 && x<f.east+1 && z<f.foot+9 && z>f.foot-f.width*f.count-8) return true;
    return false;
}
void outcrops(const Rocks& rocks) {
    Rng g(rootSeed+89071);
    for(int i=0;i<3700;i++) {
        float x=g.range(-705,702),z=g.range(-420,190);
        if(box(x,z,-220,-179,220,151)<0 || worked(x,z)) continue;
        if(hypotf(x+264,z+170)<19) continue;
        float y=ground(x,z);
        if(y<.61f || fbm(x*.021f,z*.017f)<-.15f) continue;
        float yaw=.34f+.81f*noise(x*.036f,z*.028f);
        float a=g.range(.58f,3.18f);
        for(int j=0;j<6;j++) {
            float X=x+g.range(-3.8f,3.8f),Z=z+g.range(-3.2f,3.2f);
            if(worked(X,Z)) continue;
            float r=a*(.13f+.89f*sq(g.unit()));
            Affine pose=translate({X,ground(X,Z),Z})*rotY(yaw+g.range(-.37f,.33f))*
                        rotZ(g.range(-.42f,.07f))*scale({r,r*g.range(.28f,.82f),r*.71f});
            rocks.lay(g,"terrain.hills.lenses",pose);
        }
    }
    // A broken seam daylights on the steep shoulder above the theatre.
    // Follow the fold into the next valley, dwindling toward the soil.
    for(int i=0;i<11400;i++) {
        float x=g.range(-358,-214),z=g.range(-248,-28);
        float r=hypotf(x+264,z+170);
        if(r<4 || worked(x,z)) continue;
        float u=(z+138)*.0125f,v=(x+263-21*u)*.0202f;
        float q=fbm(x*.14f,z*.106f);
        float taper=step(1.45f,.46f,hypotf(u,v)+.29f*noise(.066f*x,.058f*z));
        taper*=step(-214,-237,x)*step(4,17,r)*step(-.57f,.32f,noise(.045f*x,.059f*z)+.35f*q);
        if(!g.chance(taper)) continue;
        float a=g.range(.25f,1.84f)*(.66f+.55f*q)*(.38f+.86f*taper);
        float y=ground(x,z);
        if(y+1.54f*a>124-.57f*r && (x>-264 || z>-170)) continue;
        Affine pose=translate({x,y,z})*rotY(-.42f+q*.51f)*rotZ(-.43f+q*.25f)
                   *scale({a*1.3f,a*g.range(.49f,1.65f),a*.73f});
        rocks.lay(g,"terrain.hills.lenses",pose);
    }
    for(int i=0;i<3100;i++) {
        float x=-264+g.range(-8,11),z=-170+g.range(-3.8f,14.8f);
        float d=hypotf(x+264,z+170);
        if(d<1.38f || d>14) continue;
        float a=.024f+.34f*sq(sq(g.unit()));
        if(x>-263 && z< -168) a*=.41f;
        rocks.loose(g,"terrain.hills.shale",x,z,a);
    }
}

void inspect(World& w) {
    auto focus=[](float x,float z) {return V3{x,ground(x,z),z};};
    auto tide=[](float x,float z) {
        float dz=ground(x,z)<0?-1:1;
        for(int j=0;j<350;j++,z+=dz)
            if(ground(x,z)*dz<=0) break;
        return V3{x,0,z};
    };
    w.view("terrain-polis-face",{-15,305,348},{-12,19,9},43);
    w.view("terrain-polis-oblique",{-265,182,134},{-58,18,35},45);
    w.view("terrain-polis-join",{-62,76,192},{-111,0,137},39);
    w.view("terrain-polis-detail",{-91,76,-14},{-127,34,-48},49);
    w.view("terrain-polis-rise",{10,34,94},{-10,8,108},46);
    w.view("terrain-polis-lane",{105,26,5},{102,20,15},33);
    w.view("terrain-spur-face",{71,59,94},{81,57,-58},42);
    w.view("terrain-spur-oblique",{248,127,3},{82,60,-74},42);
    w.view("terrain-spur-join",{36,76,-3},{56,72,-48},47);
    w.view("terrain-spur-detail",{127,34,-20},{121,31,-29},32);
    w.view("terrain-spur-crown",{49,136,-7},{76,78,-67},44);
    w.view("terrain-hills-face",{-267,166,183},{-269,76,-124},42);
    w.view("terrain-hills-oblique",{-47,147,-184},{-254,92,-129},35,7);
    w.view("terrain-hills-join",{-241,126,-138},{-264,122,-170},32);
    w.view("terrain-hills-detail",{-264,125,-170},{-262,122,-166.1f},46,7);
    V3 cap=focus(-302,fields[0].contour(-302,1)-.21f);
    w.view("terrain-terraces-face",{-324,78,84},{-293,31,-5},39);
    w.view("terrain-terraces-oblique",{-220,41,20},{-282,31,9},34);
    w.view("terrain-terraces-join",cap+V3{6,2,6},cap,36);
    w.view("terrain-terraces-detail",cap+V3{.57f,-.15f,2.3f},cap-V3{0,.68f,0},55);
    V3 rut=focus(-261,roadZ(-261));
    w.view("terrain-road-face",{-350,101,142},{-392,24,37},32);
    w.view("terrain-road-oblique",{-218,28,46},{-258,22,roadZ(-258)},29);
    w.view("terrain-road-join",{-202,21.25f,48},{-214,17,48},40);
    w.view("terrain-road-detail",rut+V3{.85f,1.28f,-1.8f},rut,55);
    V3 cape=tide(-354,195);
    w.view("terrain-headlands-face",{-321,84,466},{-342,8,168},28);
    w.view("terrain-headlands-oblique",{-181,54,275},{-351,12,196},28);
    w.view("terrain-headlands-join",cape+V3{15,9,18},cape,42);
    w.view("terrain-headlands-detail",cape+V3{7,5,11},cape,39);
    w.view("terrain-ridges-face",{0,111,20},{-316,334,-3150},14);
    w.view("terrain-ridges-oblique",{-1597,433,-623},{167,264,-2038},22);
    w.view("terrain-ridges-join",{526,262,-463},{316,144,-1042},29);
    V3 spur=focus(441,-895);
    w.view("terrain-ridges-detail",spur+V3{175,88,127},spur,44);
    auto islandView=[&](std::string side,V3 centre,float span) {
        auto v="terrain-"+side+"-";
        V3 p=tide(centre.x+span*.23f,centre.z+160);
        w.view(v+"face",centre+V3{0,.19f,-1.94f}*span,centre,34);
        w.view(v+"oblique",centre+V3{1.33f,.65f,-.53f}*span,centre,32);
        w.view(v+"join",p+V3{33,39,71},p,43);
        w.view(v+"detail",p+V3{11,8,14},p,41);
    };
    islandView("west",{-760,26,1700},307);
    islandView("east",{470,33,2350},542);
    w.view("terrain-sea-face",{0,108,9},{75,12,382},34);
    w.view("terrain-sea-oblique",{-42,53,315},{-172,1,187},32);
    w.view("terrain-sea-join",{-124,18,180},{-115,0,145},42);
    w.view("terrain-sea-detail",cape+V3{-13,4,15},cape+V3{0,0,5},38);
    w.view("terrain-seabed-face",{62,83,171},{53,0,197},57);
    w.view("terrain-seabed-oblique",{-104,31,293},{-46,0,236},36);
    w.view("terrain-seabed-join",{34,4,165},{31,-2,152},30);
    w.view("terrain-seabed-detail",{119,2.15f,177},{121,-3.5f,176},45);
}

// Verify critical joints against the same reconstructed triangles other
// builders query. These checks intentionally use indexed dyadic breaklines.
void verify() {
    auto joint=[](float x,float z,float expected) {
        if(fabsf(ground(x,z)-expected)>.005f)
            throw std::logic_error("terrain: support elevation changed at "+std::to_string(x)+","+std::to_string(z));
    };
    joint(-264,-170,123.3f);
    joint(-201.134f,48,17.5f);
    joint(-10,81.5f,14.88f);
    joint(-10,136,1.38f);
    joint(101.2f,7,21.88f);
    joint(-127,-45,33.88f);
    joint(126,-54,83.88f);
    for(float x=55;x<=104;x+=.25f) {
        if(ground(x,-48)>=77 || ground(x,-61)>=83 || ground(x,-63)>=84)
            throw std::logic_error("terrain: south curtain at x="+std::to_string(x));
    }
    for(int i=0;i<6;i++)
        for(float z=-19-i*4;z>=-23-i*4;z-=.25f)
            for(float x=38;x<=58;x+=.5f)
                if(ground(x,z)>41.501f+7*std::max(0,i-1))
                    throw std::logic_error("terrain: sacred way clearance");
    for(float x=107;x<=134;x+=.5f) for(float z=171;z<=181;z+=.5f)
        if(ground(x,z)>-2.8f) throw std::logic_error("terrain: merchant berth too shallow");
    for(float t=-42;t<=15;t+=.5f) for(int i=0;i<=12;i++) {
        float u=i*3.1f;
        float x=-130+.96592583f*u+.25881905f*t,z=150-.25881905f*u+.96592583f*t;
        if(ground(x,z)>-.649f-.085f*t) throw std::logic_error("terrain: slip channel");
    }
}
void build(World& w) {
    verify();
    tessellate(w.s,whole);
    // Explicit sectional inspection only. The clay renderer otherwise
    // presents the top of the water column as an opaque grey surface.
    const char* dry=std::getenv("POLIS_DRY_BED");
    if(!dry || std::string_view(dry)!="1") sea(w.s);
    Rocks rocks(w.s);
    cliffs(rocks);
    shoreline(rocks);
    ridgeBeds(rocks);
    outcrops(rocks);
    terraces(w,rocks);
    farmRoad(w,rocks);
    inspect(w);
}
const WorldModule module{"terrain",10,build};
} // namespace

} // namespace polis
