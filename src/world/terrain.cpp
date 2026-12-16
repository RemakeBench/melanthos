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
    return farmRoadZ(x);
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
    float a=fabsf(d+.083f*noise(x*.56f,7)+.09f*noise(x*.18f,1));
    float wear=.84f+.24f*noise(x*.38f,z)+.24f*noise(.17f*x,z);
    float wheel=expf(-sq((a-.69f)/(.162f+.044f*noise(.9f*x,z))));
    float edge=step(1.34f,2.69f,a);
    float scuff=fbm(x*3.81f,z*2.76f,3);
    float y=roadY(x)+step(-204,-212,x)*(-.029f*sq(std::min(a,2.f))
            -(.092f+.024f*noise(.8f*x,z))*wear*wheel+.026f*noise(x*2,z*2)
            -(.22f+.091f*noise(.8f*x,z))*expf(-sq((a-1.96f)/.31f))
            +(.033f+.066f*edge)*scuff+.14f*edge*noise(x*1.62f,z*2.06f));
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
    // Sand builds shallow cross-bars on the lee side of the shoals.
    // The steep face is to shore. Leave water under the whole berth.
    float q=z+.18f*x+1.33f*fbm(x*.065f,z*.066f,3)+.23f*fbm(.66f*x,.42f*z,3);
    float crest=(.037f*sinf(7.41f*q)+.023f*sinf(14.82f*q-.96f))*
                (.75f+.26f*noise(x*.24f,z*.34f));
    float scoured=step(0,.76f,gauss((z-151)*.088f,0)+gauss((a-141)*.16f,0));
    return std::min(h,-2.91f+.066f*ripples)+step(330,213,z)*
           ((1-scoured)*crest-.39f*scoured+.038f*fbm(x*.78f,z*.72f,3));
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

float cragDistance(float x,float z);
// Ordinary grade between streets. Rain cuts shallow branching gullies
// in the packed fill. Preserve all levels on the surveyed contours and
// leave a wide, straight bearing beneath each public foundation.
float groundWear(float x,float z) {
    if(x<=-193 || x>=192 || z<=-152 || z>=135) return 0;
    float e=std::min({x+193,192-x,z+152,135-z,
        box(x,z,-61,13,35,83),box(x,z,-146,99,-82,152),
        box(x,z,37,-49,59,27),box(x,z,33,25,55,45),
        box(x,z,99,3,105,125),box(x,z,-15.5f,81,-4.5f,137),
        cragDistance(x,z)-20,box(x,z,-173,-91,-81,-18)});
    if(e<=0) return 0;
    float edge=step(0,3.4f,e);
    float dist=std::min({fabsf(z+90),fabsf(z+45),fabsf(z),fabsf(z-14),
                     fabsf(z-48),fabsf(z-82),fabsf(z-124)});
    float flank=step(121,179,fabsf(x));
    float wash=ravines(.13f*x,.046f*z);
    float gravel=fbm(.57f*x,.45f*z,3);
    float fold=fbm(.069f*x,.11f*z);
    return edge*step(0,2.6f,dist)*(.176f+.451f*flank)*
           (.55f*gravel+.63f*fold-.94f*step(.13f,.64f,wash));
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
    float h=slope(z)+groundWear(x,z);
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
    float fan=std::max(0.f,22.8f-d)*(.61f+.31f*warp)+.23f*noise(x*1.4f,z*1.6f)
            +.27f*fbm(x*2.62f,z*2.04f,3);
    y=std::max(y,h+fan*step(10,16,d)*step(23,22,d));
    return clamp(y,h,83.88f-.035f*step(0,2,d));
}

// Distance outside the day's work. Keep the bed inside each setting-out
// line exactly at grade. Break the backslope, scour fissures and allow the
// excavated soil to accumulate at its lower edge.
float apron(float x,float z,float d,float width,float h,float lip) {
    if(d<=0) return lip;
    if(d>=width) return h;
    float t=d/width;
    float fract=fbm(.28f*x,.33f*z,4);
    float cut=ravines(.49f*x,.53f*z);
    float pocket=fbm(1.14f*x,1.35f*z,3);
    float shoulder=4*t*(1-t);
    float s=t+shoulder*(.24f*fract-.095f*cut);
    float loss=clamp(fabsf(lip-h)*.16f,0,.59f);
    return mix(lip,h,step(0,1,s))+loss*shoulder*(.87f*pocket-.61f*cut-.13f);
}

float verge(float x,float z,float d,float length) {
    if(d<.001f || d>length) return 0;
    float swale=d/length;
    float edge=fbm(x*.86f,z*.93f,3), chisel=fbm(x*3.27f,z*2.47f,3);
    float rake=.34f+.149f*edge;
    return 4*swale*(1-swale)*(.15f*edge+.071f*chisel-.132f*expf(-sq((swale-rake)/.17f)));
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
        h=apron(x,z,d,3.85f,h,bed);
    }
    // The return at the east cheek can be built above this lower seat.
    // Keep the *rock* cut below the market ray through the wall inset.
    if(x>=55 && x<=104 && z>-63 && z<-22) {
        float corner=step(99,103.61f,x)*step(-63,-59,z)*step(-37,-48,z);
        float fault=2.15f+1.15f*fbm(x*1.9f,z*.76f)+1.11f*ravines(x*.74f,z*.91f);
        h=std::min(h,83.88f-.515f*(z+63)-corner*fault);
    }
    d=box(x,z,34,26,54,44);
    if(d<3) {
        float cut=14.88f+3*saturate((42-z)/6)+3*saturate((34-z)/6);
        cut=mix(cut,14.88f,step(42,37,x));
        h=apron(x,z,d,3,h,std::min(h,cut));
    }
    d=box(x,z,-60,14,34,82);
    if(box(x,z,34,25,54,44)<=0 || box(x,z,38,-48,58,26)<=0)
        h=mix(h,14.88f,step(6,0,d));
    else h=apron(x,z,d,6,h,14.88f)+verge(x,z,d,4.9f)*1.35f;
    d=box(x,z,100,4,104,124);
    h=apron(x,z,d,1.8f,h,slope(z)-.12f)+verge(x,z,d,1.8f);
    if(x<-72 && z<-10) {
        float r=hypotf(x+127,z+45);
        float y=33.88f+13.52f*saturate((r-14)/28)*step(-45,-58,z);
        float envelope=std::min(std::max(r-42,z+42),box(x,z,-150,-51,-104,-23));
        h=apron(x,z,envelope,5.7f,h,y)+verge(x,z,envelope,5.7f)*2.22f;
    }
    d=box(x,z,-14.5f,82,-5.5f,136);
    h=apron(x,z,d,2,h,14.88f-.25f*clamp(z-82,0,54))+verge(x,z,d,2)*step(82,84,z);
    h=apron(x,z,box(x,z,-150,136,150,150),1,h,1.38f);
    if(z>150 && z<164 && fabsf(x)<154) {
        float water=std::min(h,seaBed(x,z));
        h=mix(h,water,step(150,150.29f,z)*step(164,159,z)*step(154,150,fabsf(x)));
    }
    if(x<-80 && z>89) {
        float u=(x+130)*.96592583f-(z-150)*.25881905f;
        float t=(x+130)*.25881905f+(z-150)*.96592583f;
        float slot=box(u,t,-.65f,-42.65f,37.85f,15.65f);
        h=apron(x,z,slot,1.66f,h,std::min(h,-.65f-.085f*t))+verge(x,z,slot,1.66f);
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
        if(s>.125f && near(99,-64,105,-42)) return true;
        if(s>.5f && near(-195,-152,192,135)) return true;
        if(s>.5f && near(-178,-96,-77,-13)) return true;
        if(s>.5f && near(-66,8,38,85)) return true;
        if(s>.25f && near(-20,79,-1,137)) return true;
        if(s>.125f && near(98,1,106,125)) return true;
        if(s>.5f && near(-157,149,158,249)) return true;
        if(s>.25f && near(104,160,145,193)) return true;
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

static float bearing(float x,float z,V3* support) {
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
        if(k>inside) {
            inside=k;
            y=a.y+g*q.y+h*r.y;
            if(support) *support=cross(q,r)/det;
        }
    });
    return y;
}
float ground(float x,float z) {return bearing(x,z,nullptr);}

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
    } else if(x<-82 && x>-141 && z>96 && z<150 && p.y<1.29f) {
        float dry=step(-.7f,1.28f,p.y);
        mat=SOIL;
        tone=mix(V3(.44f,.46f,.48f),V3(.92f,.92f,.87f),dry);
    } else if(p.y<.29f) {
        mat=p.y<-.29f?SAND:CRAG;
    } else if(x<-193 && x>-939 && fabsf(z-roadZ(x))<4.7f) {
        mat=SCRUB;
    } else if(x<-183+13*fbm(x*.037f,z*.031f) || x>184+10*fbm(x*.025f,z*.041f) ||
              z<-145+12*fbm(x*.031f,z*.045f) || z>166) {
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
    } else if(cragDistance(x,z)<0) {
        tone=V3(.92f,.885f,.83f);
    } else if(cragDistance(x,z)<24+3*fbm(x*.14f,z*.19f) && z<-21 && p.y>29) {
        mat=CRAG;
        tone=V3(.87f,.799f,.692f)*(.93f+.19f*noise(.31f*x,.29f*z));
    } else {
        float gully=fbm(x*.033f,z*.044f,4);
        float wash=ravines(x*.131f,z*.052f);
        float thin=step(.02f,.56f,wash+gully*.57f);
        float bench=step(.25f,.84f,up);
        // Pale calcareous fines collect below the cuts. Exposed red
        // earth and darker washes return toward the enclosing hills.
        float border=std::max(fabsf(x)-164,-138-z)+18*fbm(x*.031f,z*.028f);
        float country=step(-32,17,border);
        float bank=step(-.2f,.45f,gully+.43f*noise(x*.012f,z*.02f));
        V3 dust=mix(V3(.951f,.912f,.818f),V3(.72f,.638f,.544f),bank);
        tone=mix(V3(.49f,.447f,.428f),dust,bench);
        tone*=.964f+.172f*gully+.122f*noise(x*.14f,z*.14f)-.245f*thin;
        tone=mix(tone,V3(.389f,.397f,.318f)*(.915f+.41f*gully),country);
        float orchestra=hypotf(x+127,z+45);
        float pavement=std::min({box(x,z,-60,14,34,82),box(x,z,100,4,104,124),
                                box(x,z,-14.5f,82,-5.5f,136),box(x,z,-150,136,150,150),
                                orchestra-13.8f});
        if(pavement<=0) {
            mat=SAND;
            V3 floor=V3(.71f,.639f,.536f)*(.937f+.115f*gully);
            tone=mix(tone*V3(.523f,.458f,.42f),floor,step(.15f,-.83f,pavement));
        } else if(orchestra<42 && z<-42) {
            float belt=.5f+.5f*cosf((orchestra-13.8f)*1.91f+gully*.7f);
            tone=V3(.675f,.625f,.572f)*(.75f+.19f*belt+.18f*noise(x*.19f,z*.17f));
        } else if(up<.74f) mat=CRAG;
        else if(border>1+12*noise(.081f*x,.11f*z)) {
            mat=SCRUB;
            tone=V3(.93f);
        }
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

// A jointed shelf with a buried root, lower ledge, hollow and overhanging
// lip. Two narrower splitting planes cut through it from the top. The
// same construction in a thin section gives a splinter of shale.
Mesh ledge(uint32_t seed,bool chip) {
    Rng g(seed);
    constexpr int sides=48,layers=13;
    int n=chip?13:sides,m=chip?5:layers;
    constexpr float shelf[]={1.01f,1.10f,1.06f,.91f,.74f,.77f,.93f,.97f,.88f,.89f,.83f,.71f,.47f};
    constexpr float level[]={-1.61f,-.87f,-.55f,-.42f,-.274f,-.161f,-.05f,.108f,.252f,.41f,.55f,.67f,.74f};
    constexpr float rim[]={.79f,.984f,1,.904f,.65f};
    constexpr float height[]={-.81f,-.39f,.23f,.52f,.63f};
    float scar=g.range(.19f,2.9f),cut=g.range(3.4f,6.2f);
    float slant=g.range(-.21f,.15f),drift=g.range(.03f,1.f);
    auto crown=[&](V3 p) {
        float x=p.x,z=p.z;
        float q=fbm(x*4.23f+3*drift,z*4.12f-drift,3);
        float plane=slant*x-.193f*z;
        float cut=.58f*fabsf(z+drift*.71f-.38f+.23f*x+.061f*q);
        float joint=.14f*step(.049f,.003f,cut);
        float h=chip?.65f+.22f*x+.024f*q:.748f+.116f*q-joint;
        return V3{x,plane+h,z};
    };
    V3 ring[layers][sides];
    for(int i=0;i<n;i++) {
        float a=TAU*(i+g.range(-.21f,.19f))/n;
        float x=cosf(a),z=-sinf(a);
        // Subangular plan left by the intersection of joint planes.
        float r=1/sqrtf(sqrtf(sq(x*x)+sq(z*z)));
        float wave=noise(3*x+drift*4,3*z+drift);
        float recess=expf(-sq(8*sinf(.5f*(a-scar))))+.96f*expf(-sq(12*sinf(.5f*(a-cut))));
        r*=.912f+.092f*wave+g.range(-.065f,.062f);
        r*=1-recess*(chip?.164f:.373f);
        for(int j=0;j<m;j++) {
            float v=chip?height[j]:level[j];
            float radius=(chip?rim[j]:shelf[j])*r;
            float under=step(-.86f,-.28f,v)*step(.11f,-.18f,v);
            if(!chip) radius+=.14f*wave*under-.16f*under*recess;
            radius+=g.range(-.035f,.034f);
            float dx=x*radius,dz=z*radius;
            float dy=slant*dx-.193f*dz+wave*.058f;
            dy+=v*(chip?1+.39f*dx:.97f+.092f*wave)+g.range(-.033f,.034f);
            ring[j][i]={dx+.062f*v,dy,dz-.081f*v};
            if(j==m-1) ring[j][i]=crown(ring[j][i]);
            else if(!chip && j==m-2) {
                float y=crown(ring[j][i]).y;
                ring[j][i].y=mix(dy,y,.71f)-.027f;
            }
        }
    }
    Mesh mesh;
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        mesh.tri({0,chip?-.8f:-1.58f,0},ring[0][k],ring[0][i],CRAG);
        // Carry the top through the same transverse split. Short facets
        // cover it to the centre, with normals from the eroded bed.
        V3 centre{.047f,0,-.064f};
        auto normal=[&](V3 p) {
            V3 x{.024f,0,0},z{0,0,.024f};
            return normalize(cross(crown(p+z)-crown(p-z),crown(p+x)-crown(p-x)));
        };
        auto lid=[&](V3 a,V3 b,V3 c) {
            V3 f=normalize(cross(b-a,c-a));
            auto blend=[&](V3 p){return normalize(mix(f,normal(p),.81f));};
            mesh.smooth(a,b,c,blend(a),blend(b),blend(c),CRAG);
        };
        V3 a=ring[m-1][i],b=ring[m-1][k];
        for(int j=chip?2:8;j>=1;j--) {
            V3 c=crown(mix(centre,a,float(j-1)/j)),d=crown(mix(centre,b,float(j-1)/j));
            lid(a,b,c);
            if(j>1) lid(c,b,d);
            a=c; b=d;
        }
        for(int j=0;j<m-1;j++) {
            float exposure=g.range(.927f,1.f);
            if(!chip && j>=3 && j<=5) exposure*=.77f;
            mesh.quad(ring[j][i],ring[j][k],ring[j+1][k],ring[j+1][i],CRAG,tint(V3(exposure)));
        }
    }
    return mesh;
}

struct Rocks {
    Scene& scene;
    std::array<MeshId,32> blocks{},chips{},ledges{},plates{};

    explicit Rocks(Scene& s):scene(s) {
        for(size_t i=0;i<blocks.size();i++) {
            blocks[i]=s.addMesh("terrain.limestone",fracture(rootSeed+i,7));
            chips[i]=s.addMesh("terrain.scree",fracture(rootSeed+i+41,3));
            ledges[i]=s.addMesh("terrain.shelf",ledge(rootSeed+i+2908,false));
            plates[i]=s.addMesh("terrain.plate",ledge(rootSeed+i+3001,true));
        }
    }
    // Follow the supporting plane. Bound the dip on jagged slopes so
    // that the stone cuts into the uphill side instead of standing up.
    void bed(Rng& g,const char* name,float x,float z,V3 radii,float yaw,
             bool flake=false,Mat mat=CRAG,float sink=.16f) const {
        V3 n;
        float y=bearing(x,z,&n)-sink*radii.y;
        float track=flake?.94f:.54f;
        float dx=clamp(-track*n.x,-.77f,.77f),dz=clamp(-track*n.z,-.77f,.77f);
        Affine base{{1,dx,0},{0,1,0},{0,dz,1},{x,y,z}};
        Affine pose=base*rotY(yaw)*rotZ(g.range(-.119f,.047f))*scale(radii);
        place(g,name,pose,flake,mat);
    }
    void place(Rng& g,const char* name,Affine pose,bool flake,Mat mat=CRAG) const {
        MeshId id=(flake?plates:ledges)[g.index(32)];
        V3 colour=mix(V3(.83f,.88f,.93f),V3(1,.89f,.731f),g.unit());
        scene.place(id,pose,mat,tint(colour*g.range(.685f,1)),{},name);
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

// Broken rock exposed by excavation. Put the buried ends against the
// back of the cutting and the fine waste down in the drainage hollow.
void cutMargins(const Rocks& rocks) {
    Rng g(rootSeed+199);
    auto scatter=[&](float x,float z,float yaw,float size,float grade) {
        float v=noise(x*.69f,z*.68f);
        if(g.chance(.22f-v*.21f)) return;
        float a=size*(1+.31f*v);
        float thick=a*g.range(.27f,.68f)*grade;
        rocks.bed(g,"terrain.polis",x,z,{a,thick,a*g.range(.39f,.71f)},
                  yaw+g.range(-.32f,.34f),false,CRAG,.21f);
        for(int i=0;i<3;i++) {
            float r=a*g.range(.081f,.44f);
            float u=g.range(-1.35f,1.35f)*size,v=g.range(-.53f,.48f)*size;
            rocks.bed(g,"terrain.polis",x+u*cosf(yaw)+v*sinf(yaw),z+v*cosf(yaw)-u*sinf(yaw),
                      {r,r*g.range(.27f,.75f),r*.64f},yaw+g.range(-.77f,.78f),true);
        }
    };
    // Packed shoulders kept below the tread, just outside the four-metre
    // residential stair and the broad approach up from the harbour.
    for(int side:{-1,1}) for(int i=0;i<875;i++) {
        bool market=i>=590;
        float z=market?g.range(84,135):g.range(4,124);
        float d=.22f+1.12f*sq(g.unit());
        float x=market?-10+side*(4.5f+d):102+side*(2+d);
        scatter(x,z,1.57f,std::min(.68f*d,g.range(.049f,.294f)),.69f);
    }
    // Cut and fill on the outside of the orchestra and under the stage.
    for(int i=0;i<715;i++) {
        float angle=g.range(.026f,3.12f);
        float d=g.range(.52f,5.44f);
        float x=-127+(42+d)*cosf(angle),z=-45-(42+d)*sinf(angle);
        scatter(x,z,angle+1.57f,std::min(.49f*d,g.range(.16f,1.63f)),1.55f);
    }
    for(int i=0;i<830;i++) {
        float d=.56f+sq(g.unit())*3.81f;
        float x,z,yaw=0;
        switch(i%5) {
            case 0: x=g.range(-150,-104);z=-23+d;break;
            case 1: x=g.range(-60,33);z=14-d;break;
            case 2: x=-60-d;z=g.range(14,82);yaw=1.57f;break;
            default: x=i%5==3?-150-d:-104+d;z=g.range(-41,-23);yaw=1.57f;break;
        }
        scatter(x,z,yaw,std::min(.52f*d,g.range(.13f,.83f)),1.12f);
    }
    // Banks of the ship cut stop at the dressed edge of the quay.
    for(int i=0;i<420;i++) {
        float d=g.range(.53f,1.63f);
        float u=i%3==0?g.range(-.65f,37.85f):(i%3==1?-.65f-d:37.85f+d);
        float t=i%3==0?-42.65f-d:g.range(-42.65f,4.1f);
        float x=-130+.96592583f*u+.25881905f*t,z=150-.25881905f*u+.96592583f*t;
        float r=std::min(d*.52f,g.range(.097f,.55f));
        if(z+2*r>=136) continue;
        scatter(x,z,.262f+(i%3==0?0:1.57f),r,1.52f);
    }
}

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
    // The same bedrock survives down both cheeks of the stepped core.
    // Cap the buried buttress against the market ray and keep every
    // shelf outside the entire twenty-metre width of the stair.
    for(int sign:{-1,1}) for(int i=0;i<755;i++) {
        float z=rng.range(-47.6f,10.f);
        float flank=(sign<0?38.f:58.f),d=.41f+3.52f*sq(rng.unit());
        float x=flank+d*sign;
        float a=rng.range(.27f,.64f)*d,b=(.35f+d)*rng.range(.47f,1.76f);
        float c=rng.range(.39f,1.81f)*a;
        float cap=sign<0?83.37f:83.39f-.528f*(63+z+1.64f*c);
        float y=std::min(ground(x,z)-.09f*b,cap-1.38f*b);
        Affine pose{{a,-.14f*a,0},{0,b,0},{0,.18f*c,c},{x,y,z}};
        rocks.place(rng,"terrain.spur.beds",pose,false);
    }
    // Scars and surviving ribs beneath the return. One end of each
    // short bed is caught in the remaining rock beyond X 104. Keep the
    // crest below the same sightline as the long southerly cut.
    for(int i=0;i<271;i++) {
        float z=rng.range(-61.9f,-46.f),d=rng.range(.21f,1.98f),x=104-d;
        float a=(d+.44f)*rng.range(.73f,1.11f);
        float b=rng.range(.41f,1.84f),c=rng.range(.21f,1.43f);
        float cap=83.59f-.518f*(63+z+1.42f*c);
        float y=std::min(ground(x,z)+.22f*b,cap-1.22f*b-.36f*a);
        Affine pose{{a,.16f*a,0},{0,b,0},{0,-.112f*c,c},{x,y,z}};
        rocks.place(rng,"terrain.spur.beds",pose,false);
    }
    // Short ribs beneath the east return die away entirely before the
    // three protected sections at Z -48, -61 and -63. The western edge
    // of even the longest stone remains east of X 102, beyond the ray.
    for(int i=0;i<178;i++) {
        float z=rng.range(-60.78f,-48.18f);
        float c=std::min({rng.range(.24f,1.35f),z+60.97f,-48.03f-z});
        float y=rng.range(ground(104,z),83.32f);
        float b=std::min(rng.range(.41f,1.81f),83.69f-y-.15f*c);
        if(b<.18f || c<.18f) continue;
        float a=rng.range(.31f,1.44f)*(.54f+.46f*step(83.61f,78,y));
        Affine cut{{a,0,0},{.17f*a,b,0},{.09f*a,-.15f*c,c},{104.05f,y,z}};
        rocks.lay(rng,"terrain.spur.beds",cut);
    }
    // Fallen beds break first on the steep toe, then sort into aligned
    // plate fragments farther down the fans. Hang no scree on the face.
    for(int i=0;i<3900;i++) {
        float x=rng.range(10,153),z=rng.range(-46,-25);
        float d=cragDistance(x,z);
        if(d<14 || d>22.54f || box(x,z,38,-48,58,26)<2.6f) continue;
        float r=.24f+.92f*sq(rng.unit());
        float yaw=.16f+.53f*noise(.18f*x,.21f*z);
        float spread=.45f+.39f*fbm(.31f*x,.32f*z);
        if(!rng.chance(spread)) continue;
        for(int j=0;j<10;j++) {
            float X=x+rng.range(-1.36f,1.36f)*r,Z=z+rng.range(-.51f,1.63f)*r;
            if(cragDistance(X,Z)>22.88f) continue;
            V3 normal;
            bearing(X,Z,&normal);
            if(length2(normal)>(j?3.4f:6.4f)) continue;
            float a=j?.051f+.51f*r*sq(rng.unit()):r;
            rocks.bed(rng,"terrain.spur.talus",X,Z,{a,a*rng.range(.42f,.91f),.73f*a},
                      yaw+rng.range(-.55f,.49f),j>1,CRAG,.12f);
        }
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
            float a=1.17f+sq(rng.unit())*6.6f;
            float yaw=.51f+.74f*noise(x*.033f,z*.041f);
            // Partly buried ledges follow a shared strike. The highest
            // one retains the overhang. Thinner slivers emerge alongside.
            for(int j=-1;j<=1;j++) {
                float u=a*.97f*j,v=a*rng.range(-.21f,.24f);
                float X=x+cosf(yaw)*u+sinf(yaw)*v,Z=z-sinf(yaw)*u+cosf(yaw)*v;
                float r=j?a*rng.range(.47f,.89f):a;
                float t=r*rng.range(.27f,.64f);
                rocks.bed(rng,shelf[k],X,Z,{r,t,r*rng.range(.42f,.74f)},yaw+rng.range(-.18f,.17f),
                          false,y+.76f*t<.15f?WET_ROCK:CRAG,j?.39f:.16f);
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
            float a=rng.range(.77f,2.94f)*(.95f+.51f*noise(.076f*p.x,.061f*p.z));
            float yaw=atan2f(dir.x,dir.z)+rng.range(-.44f,.36f);
            for(int j=0;j<7;j++) {
                float u=j?rng.range(-1.25f,1.23f)*a:0;
                float v=j==0?-.18f*a:(j==1?.51f*a:rng.range(.27f,1.5f)*a);
                float X=p.x+dir.z*u+dir.x*v,Z=p.z-dir.x*u+dir.z*v;
                float b=j==0?a:(j==1?.76f*a:.078f+a*sq(rng.unit())*.41f);
                float thickness=b*(j<2?rng.range(.64f,1.12f):rng.range(.31f,.71f));
                rocks.bed(rng,shelf[k],X,Z,{b,thickness,b*rng.range(.42f,.91f)},
                          yaw+rng.range(-.4f,.4f),j>2,ground(X,Z)+.68f*thickness<.16f?WET_ROCK:CRAG);
            }
        }
    }
    // The current strips pale sand from the stone toe and lays narrow
    // trains of finer chips across the basin and through the shoals.
    for(int i=0;i<1040;i++) {
        float x=rng.range(-156,159),z=rng.range(155,271);
        if(i<202) {x=rng.range(101,141);z=rng.range(162,184);}
        if(z<169 && x<-82) continue;
        float bar=fbm(x*.076f,z*.17f,4);
        if(bar<.018f) continue;
        float a=.093f+.41f*step(-.1f,.67f,bar);
        if(x>107 && x<134 && z>170 && z<182) a*=.56f;
        for(int j=0;j<14;j++) {
            float v=float(j)/14,u=4*v-1;
            float X=x+u+rng.range(-.24f,.24f),Z=z-u*.16f+.58f*noise(X*.71f,z)+rng.range(-.25f,.25f);
            float r=.026f+a*sq(1-v)*rng.range(.53f,1.08f);
            rocks.bed(rng,"terrain.seabed.rubble",X,Z,{r,r*rng.range(.34f,.71f),r*.81f},
                      rng.range(-.34f,.83f),j>1,WET_ROCK,.19f);
        }
    }
    // Ripples migrate through the well-swept sand of the eastern berth.
    // The coarse tail of the deposit thins away on their down-current side.
    for(int i=0;i<57;i++) {
        float x=rng.range(108,136),z=rng.range(169,181);
        float grain=rng.range(.037f,.094f);
        for(int j=0;j<12;j++) {
            float u=j*.123f;
            float X=x+u+rng.range(-.11f,.12f);
            float Z=z-.18f*u+.165f*noise(.93f*X,z)+rng.range(-.14f,.135f);
            float r=.009f+grain*sq(1-j/13.f);
            rocks.bed(rng,"terrain.seabed.rubble",X,Z,{r,r*.54f,r*.81f},
                      rng.range(-.73f,.77f),true,WET_ROCK,.13f);
        }
    }
    // Low apron of fallen quay spalls inside the dredged channel.
    for(int i=0;i<3100;i++) {
        float x=rng.range(-149,149);
        if(x<-82 && x>-139) continue;
        float d=sq(rng.unit()),z=150.44f+2.61f*d;
        float r=.05f+.51f*sq(rng.unit())*(1-.86f*d);
        rocks.bed(rng,"terrain.seabed.rubble",x,z,{r,r*.84f,r*.75f},rng.range(-.54f,.54f),r<.22f,WET_ROCK);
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
        float a=g.range(3.1f,10.8f)*sqrtf(band);
        float yaw=-.49f+noise(x*.013f,z*.01f)*.45f;
        for(int j=-2;j<=2;j++) {
            float u=j*.91f*a,v=a*(g.range(-.25f,.25f)+.146f*j);
            float X=x+u*cosf(yaw)+v*sinf(yaw),Z=z-u*sinf(yaw)+v*cosf(yaw);
            float r=g.range(.89f,1.43f)*a*(1-.16f*abs(j));
            rocks.bed(g,"terrain.ridges.beds",X,Z,{r,r*g.range(.36f,.68f),r*.57f},
                      yaw+g.range(-.13f,.14f),false,CRAG,.13f+abs(j)*.084f);
            if(j==-1 || j==1) {
                X+=.54f*r*sinf(yaw);
                Z+=.54f*r*cosf(yaw);
                rocks.bed(g,"terrain.ridges.beds",X,Z,{r*.83f,r*.29f,r*.48f},yaw-.18f);
            }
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
    auto flank=[&](int i,int j,int k) {
        V3 a=ring[k][i],b=ring[k][j],c=ring[k+1][j],d=ring[k+1][i];
        auto normalAt=[&](int l,int r) {
            int prev=(l+count-1)%count,next=(l+1)%count;
            V3 along=ring[r][next]-ring[r][prev];
            V3 vertical=ring[std::min(4,r+1)][l]-ring[std::max(0,r-1)][l];
            V3 average=normalize(cross(along,vertical));
            V3 f=normalize(cross(b-a,c-a)+cross(c-a,d-a));
            return normalize(mix(f,average,.53f*step(.25f,.93f,dot(f,average))));
        };
        V3 na=normalAt(i,k),nb=normalAt(j,k),nc=normalAt(j,k+1),nd=normalAt(i,k+1);
        auto tone=tint(V3(g.range(.93f,1)));
        m.smooth(a,b,c,na,nb,nc,CRAG,tone);
        m.smooth(a,c,d,na,nc,nd,CRAG,tone);
    };
    for(int i=0;i<count;i++) {
        int j=(i+1)%count;
        m.tri({0,-.5f,0},ring[0][j],ring[0][i],CRAG);
        m.tri({0,.5f,0},ring[4][i],ring[4][j],CRAG);
        for(int k=0;k<4;k++) flank(i,j,k);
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
                if(!cap && k>0 && x>begin+.24f && g.chance(.33f)) {
                    // Key the long end of a wedge into the joint over
                    // the lower course. The top of the lower bond is
                    // the bearing. Recompute the face here, not at midspan.
                    float height=bed(x,k);
                    float front=f.contour(x,row)+.35f+.205f*(surface(x)-height);
                    float reach=g.range(.189f,.263f);
                    V3 p{x,height+.018f,front-reach+.025f};
                    Affine key{{1,pitch,angle},{0,1,-.19f},{0,.045f,1},p};
                    rocks.place(g,"terrain.terraces.pinning",key*rotY(1.57f)*
                        scale({reach,g.range(.041f,.078f),g.range(.082f,.149f)}),true);
                }
                x=next;
            }
        }
        for(int i=0;i<113;i++) {
            float x=g.range(begin,end);
            float a=g.range(.713f,.954f);
            float r=g.range(.073f,.218f);
            for(int j=0;j<5;j++) {
                float X=x+g.range(-.34f,.39f);
                float Z=f.contour(X,row)+a+g.range(-.116f,.328f)*(j*.25f);
                float b=j?.022f+r*.51f*sq(g.unit()):r;
                rocks.bed(g,"terrain.terraces.talus",X,Z,{b,.61f*b,.81f*b},
                          g.range(-1.25f,1.4f),j>0,CRAG,j?.036f:.16f);
            }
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
        // Scour on the banks sorts the coarser spalls. Finer clumps
        // settle along the lips of the two ruts and on the crown.
        for(int j=0;j<4;j++) {
            int s=j%2?-1:1;
            float q=noise(.33f*x,s*7+j*.41f);
            bool bank=j<2;
            if(!rng.chance(.66f+.38f*q)) continue;
            float u=x-rng.unit()*.71f;
            float d=s*(bank?rng.range(1.54f,2.87f):rng.range(.38f,1.2f));
            float a=bank?rng.range(.051f,.212f):rng.range(.012f,.063f);
            for(int k=0;k<8;k++) {
                float X=u+rng.range(-.53f,.58f);
                float v=d+rng.range(-.26f,.35f);
                float r=.009f+a*(k?.78f*sq(rng.unit()):1);
                if(fabsf(v)<1.6f) r=std::min(r,.042f);
                rocks.bed(rng,"terrain.road.gravel",X,roadZ(X)+v,{r,r*rng.range(.25f,.84f),.72f*r},
                          rng.range(-1.47f,1.36f),r<.119f,rng.chance(.14f)?LIMESTONE:CRAG,.14f);
            }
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
        float a=.024f+.46f*sq(sq(g.unit()));
        if(x>-263 && z< -168) a*=.41f;
        float axis=.78f*noise(.29f*x,.39f*z);
        rocks.bed(g,"terrain.hills.shale",x,z,{a,a*g.range(.14f,.35f),a*g.range(.34f,.81f)},
                  axis+g.range(-.68f,.65f),true,CRAG,.065f);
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
    V3 rut{-261,20.1082802f,62.1373672f};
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
    cutMargins(rocks);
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
