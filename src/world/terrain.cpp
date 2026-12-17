#include "terrain.hpp"
#include "cameras.hpp"
#include "houses.hpp"
#include "world.hpp"
#include "geom.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <unordered_map>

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
        // Earth washed out through open joints forms a low fan round
        // each course. Follow the nearest wall, including the next bench.
        float toe=a<0?-a:width-a;
        if(toe<2.06f && (a<0 || i+1<count)) {
            float v=step(.29f,.71f,toe)*step(2.03f,.77f,toe);
            float slough=fbm(1.21f*x,z*1.12f,4);
            r+=v*(.062f+.095f*slough+.037f*noise(5.6f*x,5.31f*z));
        }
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
    float low=step(-208,-220,x);
    float bedding=low*fbm(x*.102f,z*.158f,3);
    float toe=step(1.93f,4.24f,a)*step(17,7,a);
    float shoulder=step(2.25f+.29f*bedding,clamp(3.6f+1.72f*fabsf(h-y)+bedding,4.75f,24),a);
    y+=toe*(.369f*bedding-.24f*low*ravines(x*.49f,z*.27f));
    return mix(h,y,roadWeight(x)*(1-shoulder));
}

// A seasonal torrent widens towards the foot of a range. Incise its
// tributaries upstream from their confluence, with short forks next to
// the steeper banks and smooth, uncut saddles between neighbouring fans.
float incision(float x,float Z) {
    if(Z<505 || Z>6300) return 0;
    float loss=0;
    for(float order:{1.f,2.35f,5.31f}) {
        float v=Z/order;
        if(v<485 || v>1200) continue;
        constexpr float pitch=179;
        float dx=x/order+22*noise(.0041f*x,.0046f*Z);
        float index=roundf(dx/pitch),seed=field(int(index),int(order*31));
        float u=dx-pitch*index;
        float base=553+43*seed, crest=1001+121*noise(index*.72f,order);
        float a=step(base-45,base+130,v)*step(crest+67,crest-57,v);
        if(a<=0) continue;
        float w=1.29f-.59f*step(base,crest,v);
        float bend=11*noise(v*.011f,index+.38f)+14*sinf(v*.022f+seed*25.f);
        float edge=fbm(dx*.031f,v*.031f,3);
        float c=u-bend+3.41f*edge;
        auto scour=[](float d,float width) {
            float q=fabsf(d)/width;
            return .58f*expf(-q*q)+.42f*expf(-.21f*q*q);
        };
        float throat=scour(c,11.8f*w);
        for(int j=0;j<4;j++) {
            float sign=(j&1)?-1:1;
            float bias=field(int(index),31+j);
            float t=v-base-(46+75*j+34*bias);
            float fade=step(-16,27,t)*step(158,73,t);
            if(fade==0) continue;
            float branch=c*sign-(.60f+.21f*bias)*t-5.6f*noise(v*.042f,seed-j);
            float minor=branch+.51f*(t-52);
            float gorge=.77f*scour(branch,8.25f*w);
            gorge=std::max(gorge,.52f*scour(minor,6.2f)*step(52,84,t));
            throat=std::max(throat,gorge*fade);
        }
        float divide=step(.5f*pitch,.36f*pitch,fabsf(u));
        loss+=order*a*(1.17f-.28f*seed)*throat*divide*(11.7f+3.16f*edge);
    }
    return loss;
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
    // The high divide turns inland at the western saddle. Keep the
    // skyline clear above the valley, lifting the distant eastern rim.
    float turn=step(-355,-1786,x);
    float divide=c-596*turn;
    float massif=gauss(divide/1670,0)*(542+87*sinf(.00119f*x-2.91f)+59*u
                                      +51*gauss((x-370)/1264,0)-83*turn);
    float scale=clamp(Z*.092f,72,590);
    auto fold=[&](float r) {
        float v=x/r+.68f*u, w=Z/r+.25f*noise(x/r,Z/r);
        return .62f*fbm(v*.74f,w*.97f,6)+.85f*ravines(v*1.8f,w*.93f);
    };
    float relief=mix(mix(fold(83),fold(245),step(720,2340,Z)),fold(496),step(2680,4780,Z));
    // The three ridges differ in both dip and exposure. A low broken
    // limestone scar buckles at the front. Beyond it a broad uplift
    // drops along a scarp. The high watershed carries long spurs down
    // towards the left-hand valley.
    float axis=x+.36f*Z+102*noise(x*.002f,Z*.002f);
    float neck=step(-207,12,a)*step(174,54,a);
    float cleft=step(.28f,.016f,fabsf(noise(.008f*axis,.0016f*q)));
    float bluff=step(-273,-162,b+221*noise(.0028f*x,.0013f*q))*step(384,40,b);
    float finger=step(-.82f,.56f,fbm(.00092f*axis,.00033f*q,4));
    float spur=step(-2186,-230,c+1220*finger)*step(1260,-20,c);
    float foldFace=step(-1,.45f,noise(.003f*axis,.0019f*q));
    float inland=36+.83f*knoll+.81f*foothills+.97f*massif+
            scale*(.083f+.18f*relief)+9*fbm(x*.009f,Z*.008f);
    inland+=neck*(18*foldFace-29*cleft)-13*gauss((x+321)/372,(Z-959)/421);
    inland+=bluff*(42+57*foldFace-31*cleft)+74*gauss((x-456)/744,(Z-2316)/461);
    inland+=spur*(25+113*finger+44*noise(.0017f*x,.0013f*q)-23*cleft);
    // A second shoulder below the divide. Keep the lee face in mist
    // while breaking the sunward side into broad overlapping fans.
    // The intervening saddle lets the low front ridge stand clear.
    float divideRock=step(2625,4180,Z)*gauss((x+318)/1640,(c+61)/1693);
    float scarp=step(-.21f,.142f,noise(axis*.00227f,q*.00091f));
    inland+=divideRock*(158+61*scarp-26*cleft+48*noise(axis*.00131f,q*.00263f));
    inland-=28*gauss((x-218)/986,(q-2880)/382);
    float dip=(.29f*axis+.12f*q+inland+18*u)/81;
    float vein=dip-floorf(dip);
    float foldBreak=step(.14f,.416f,vein)-vein;
    inland+=step(682,839,Z)*(16*foldBreak+bluff*(32*foldBreak+11*scarp)-
                            17*neck*step(.39f,.08f,fabsf(noise(axis*.013f,q*.0053f))));
    float saddle=.103f+.123f*gauss((x+1264)/861,0)+.112f*gauss((x-511)/517,0);
    inland*=1-saddle*step(971,2138,Z);
    return std::max(6.f,inland-incision(x,Z)*(1.16f+.53f*foldFace));
}

// Two uplifted shelves. Their coastlines are the actual zero crossing of
// the submerged ridge, with the same cut gullies as the northern massif.
// A wide joint opens downslope and branches on the ridgeward side.
// Cut across the dip in two scales. Leave an asymmetric shoulder where
// the next resistant bed crosses the throat of the channel.
float flutes(float along,float fall,float y,float span) {
    float u=along/span,v=fall/span;
    float s=u+.173f*fbm(u*1.82f,v*1.97f,3);
    float warp=.147f*noise(s*1.57f,v*1.21f);
    float scar=s+.24f*v+warp;
    float trace=noise(scar,.41f*v);
    float side=noise(2.73f*(s-.19f*v),1.49f*v);
    float fork=step(.51f,.13f,fabsf(trace)+.17f*side);
    float ditch=step(.273f,.024f,fabsf(trace));
    float course=(y+.23f*along-.128f*fall)/(.356f*span)+warp;
    float crest=course-floorf(course);
    float slip=step(.225f,.53f,crest)-crest;
    float flute=step(.221f,.028f,fabsf(side-.231f*trace));
    return .13f*side+.214f*slip+.11f*fbm(3.67f*s,4.36f*v,3)-
           .48f*ditch-(.071f+.24f*fork)*flute+.11f*step(-.31f,.44f,trace);
}
float island(float x,float z,bool west) {
    if(fabsf(x)>(west?418:769) || fabsf(z)>(west?347:514)) return -84;
    float u=x+19*fbm(.007f*x,.008f*z,4);
    float v=z+13*fbm(.011f*x,.008f*z,4);
    float cut=fbm(.026f*x,.031f*z,4);
    float h=0;
    if(west) {
        // One limestone cuesta, its seaward scarp cut by two inlets.
        // The long low tail runs out eastwards under the sand.
        float axis=v+.29f*u+24*sinf(.019f*u)+7*cut;
        float back=step(-113,-72,axis),flank=step(173,-66,axis);
        float ramp=1.13f-.66f*step(-134,216,u);
        float nose=step(-267,-118,u)*step(336,106,u);
        float bluff=back*flank*nose*ramp;
        float inlets=gauss((u+73)/26,(axis+111)/65)+gauss((u-79)/41,(axis+74)/46);
        h=68*bluff+16*gauss((u-123)/132,(v-35)/95)-19*inlets;
        h-=10+.000047f*(u*u+v*v)+.035f*fabsf(axis);
        h+=4.2f*cut+2.8f*noise(u*.017f,axis*.065f);
    } else {
        // Two dipping folds of unequal length meet in a saddle. Break
        // the stoss edge into ribs and leave a bay on the long flank.
        float axis=v-.173f*u-47*sinf(.009f*u-.61f);
        float fold=step(-232,-65,axis)*step(207,-16,axis);
        float height=74*gauss((u-193)/292,0)+38*gauss((u+294)/135,0);
        float rib=step(-.4f,.72f,fbm(.012f*u,.0046f*v,3));
        float cutback=gauss((u+61)/92,(v+151)/111);
        h=(height+16*step(577,266,fabsf(u)))*fold;
        h+=23*gauss((u-364)/156,(axis+109)/103)+12*rib*fold-21*cutback;
        h-=10+.000043f*(u*u+v*v)+.035f*fabsf(axis);
        h+=4.4f*cut+2.9f*ravines(.023f*u,.014f*v);
    }
    float cliff=step(-4,25,h);
    float vein=step(.19f,.016f,fabsf(noise(.023f*u,.009f*v)));
    float land=h-(2.34f+7.1f*cliff)*vein+2.47f*noise(.095f*x,.082f*z);
    if(land>5.81f) {
        float reach=step(5.81f,24,land);
        if(west) {
            float front=v+.29f*u+24*sinf(.019f*u);
            float lip=step(-12,-61,front);
            float cleft=flutes(x-.38f*z,front,land,32);
            float fan=flutes(x+.39f*z,front,land,21);
            float zone=noise(.013f*x,.023f*front);
            float broad=flutes(x-.29f*z,front,land,71);
            land+=reach*(mix(9.86f*fan,13.16f*cleft,lip)+
                (7.3f+5.2f*zone)*broad+2.7f*zone);
        } else {
            float r=land-.168f*u+.23f*v+4*noise(u*.017f,v*.023f);
            float j=r/14.721f-floorf(r/14.721f);
            float wall=step(.181f,.42f,j)-j;
            float draw=flutes(x-.32f*z,v,land,52);
            land+=reach*(8.73f*flutes(x+.21f*z,v,land,24)+
                         9.1f*wall+8.54f*draw);
        }
    }
    return std::max(-84.f,land);
}
// Distance from a stone arm, including the return to the quay. The
// launch ramps, buried foundation and the last row of armour retain
// the original survey. Follow the actual splay of the two moles.
float armDistance(float x,float z) {
    float a=fabsf(x),knee=x<0?240:226,nose=x<0?38:43;
    float dx=145-nose,dz=x<0?27:24;
    float u=saturate(((145-a)*dx+(z-knee)*dz)/(dx*dx+dz*dz));
    return std::min(hypotf(a-145,std::max(0.f,z-knee)),
                    hypotf(a-145+dx*u,z-knee-dz*u));
}

// A strand of rough rock separates two sets of migrating sand lobes.
// The deep channel starts inside the breakwaters and runs past both
// noses. The western bank carries a longer offshore tongue. On the
// lee side a series of short transverse cuts carries the finer sand.
float mouthBed(float x,float z,float old,float trail,float surf) {
    float a=fabsf(x);
    if(z<157 || z>359 || a>221) return old;
    float border=step(157,170,z)*step(359,327,z)*step(221,171,a)*
                 step(14.25f,22,armDistance(x,z));
    if(x<0) border*=1-step(76,89,a)*step(196,183,z);
    if(border<=0) return old;
    float branch=fbm(.049f*x-.018f*z,.06f*z,3);
    float fan=fbm(.013f*x,.022f*z,4);
    float course=x-5.2f*sinf(.053f*z)-6.4f*fan-2.3f*branch;
    float across=fabsf(course);
    float scour=step(41,9,across)*step(173,238,z)*step(338,283,z);
    float sluice=gauss((across-14+6.4f*branch)/5.3f,0);
    float fall=z+.43f*x+7.4f*fan+2.1f*branch;
    float drag=.048f*fall;
    float run=7.1f*branch+14.3f*fan;
    float ridge=gauss((across-54-run+9*sinf(drag))/17,
                      (z-(x<0?285:257))/(x<0?44:36));
    float bank=gauss((across-109+16*fan-.55f*run)/26,(z-(x<0?273:231))/54);
    float outer=gauss((across-169+run*.81f)/21,(z-242)/47);
    float pinch=step(.42f,.08f,fabsf(noise(x*.068f-.019f*z,z*.039f)));
    float weight=step(178,232,z)*step(341,302,z);
    float gain=(1.93f*bank+ridge*(x<0?6.9f:5.2f)+2.56f*outer)*weight;
    float sand=old+gain*(1+.39f*branch-.38f*pinch)-scour*(4.52f+1.51f*sluice+.93f*fan);
    sand-=weight*(1.67f*pinch+.428f*trail+.38f*surf);
    // Shallow asymmetric troughs in the swept floor remain legible
    // through the water at the merchant berth. Serrated hardpan shows
    // through the sand in the outer part of the basin.
    float t=x*.13f+z*.27f+1.17f*fan+.32f*branch;
    float ridgelet=step(.17f,.412f,t-floorf(t))-(t-floorf(t));
    float gouge=step(.291f,.048f,fabsf(noise(x*.27f,z*.42f+fan)));
    float trough=step(.82f,.19f,fabsf(trail+.58f*branch));
    float energy=step(212,189,z)*(.92f+.51f*trough);
    sand+=energy*(-.31f+.318f*ridgelet-.321f*gouge+.097f*surf);
    float station=step(98,108,x)*step(141,136,x)*step(186,181,z);
    sand-=station*(.096f+.142f*pinch);
    float limit=-2.926f-.15f*trail*trail-.23f*station-.091f*pinch;
    return mix(old,.5f*(sand+limit-hypotf(sand-limit,.29f)),border);
}

float seaBed(float x,float z) {
    float a=fabsf(x);
    if(z>=950) {
        if(z<2100 && x<-375) return island(x+760,z-1700,true);
        if(z<3210 && x>-375) return island(x-470,z-2350,false);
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
    float trail=fbm(x*.067f+z*.041f,z*.153f,4);
    float drift=step(-.47f,.27f,trail+surf);
    float bar=gauss((z-178+2.7f*surf)*.19f,(x-122)*.061f);
    float wedge=step(-.19f,.59f,noise(x*.115f,q*.34f));
    float phase=3.79f*q+1.77f*noise(x*.31f,z*.28f);
    float crest=drift*(.078f*sinf(phase)+.031f*sinf(2*phase-.86f));
    crest+=(1-.66f*drift)*.043f*sinf(8.3f*q-.74f*x+noise(.68f*x,.91f*z));
    crest+=.23f*trail-.37f*wedge+.33f*bar*(.6f*surf-.81f);
    float scoured=step(0,.76f,gauss((z-151)*.088f,0)+gauss((a-141)*.16f,0));
    float sand=h+step(330,213,z)*((1-.74f*scoured)*crest-.39f*scoured+
              .065f*fbm(x*.78f,z*.72f,3));
    // Replace the level dredging cut by a soft limit. Sand waves dim
    // gradually as they approach the protected keel zone.
    float keel=-2.97f+.079f*trail+.049f*crest;
    return mouthBed(x,z,.5f*(sand+keel-hypotf(sand-keel,.26f)),trail,surf);
}

// Two spurs run out from the west shoulder towards the islands.
// Keep the passage south of the cape deep and the eastern half of
// the bay open. Each ridge falls past sea level before it fades out.
float westCape(float x,float z,float h) {
    if(x>-486 || x<-2840 || z<84 || z>1422) return h;
    float e=-x;
    float w=step(486,732,e)*step(2840,2490,e)*step(84,196,z)*step(1422,1358,z);
    float v=fbm(.0037f*x,.0045f*z,4);
    float reach=316+746*gauss((e-911)/291,0)+918*gauss((e-1578)/373,0)
                 +413*gauss((e-2147)/265,0);
    float cut=std::min(1310.f,reach+94*v+36*fbm(.014f*x,.021f*z,4));
    float q=cut-z;
    float spine=e+.238f*z+61*noise(.004f*x,.006f*z);
    float ridge=51*gauss((spine-1052)/187,(z-623)/551)+
                163*gauss((spine-1752)/373,(z-835)/693)+
                93*gauss((spine-2230)/372,(z-341)/461);
    float wash=step(.21f,.018f,fabsf(noise(.0086f*spine,.0028f*z)));
    float flank=step(0,176,q);
    float crag=step(-65,49,q);
    float land=.073f*std::min(164.f,q)+flank*(ridge+22*v-12*wash)+
               crag*(5.4f*fbm(x*.028f,z*.021f,4)+2.75f*noise(.065f*x,.056f*z));
    float shaped=mix(h,land,w*step(-89,-28,q));
    if(shaped>7 && z>178) {
        // The narrow west point shows its eastern return to the berth.
        // Draw the clefts back into its flank as well as up the nose.
        float gain=step(178,331,z)*step(7,41,shaped);
        float run=e+.39f*z;
        float trough=flutes(.89f*z-.31f*e,run,shaped,58);
        float toe=flutes(run,.89f*z-.31f*e,shaped,37);
        shaped+=gain*(20.5f*trough+9.3f*toe);
    }
    return shaped;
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
    if(z>beach+64 || z>890) return westCape(x,z,seaBed(x,z));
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
        float wear=.074f*fbm(x*1.72f,z*2.31f,3)+.119f*noise(x*.96f,z*1.31f);
        h+=wear*step(1.83f,3.61f,r)*step(29,18,r);
        float tread=step(7,1.6f,r);
        h=mix(h,123.3f,tread*step(3.2f,1.45f,along));
    }
    return westCape(x,z,road(x,z,h));
}

// Cross-cut tilted beds. The spur narrows irregularly as it rises, with
// rougher, more deeply incised relief at its foot.
float cragDistance(float x,float z) {
    return std::min({box(x,z,22,-126,140,summitRecess),
                     box(x,z,22,summitRecess-1,55,-48),
                     box(x,z,104,summitRecess-1,140,-48)});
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
    // Old landings follow a dipping seam which breaks repeatedly around
    // the shoulders. Below the coping a narrow rock bench survives. The
    // central stair, court and their surveyed bearing beds remain intact.
    float open=step(.01f,2.4f,box(x,z,38,-48,58,26))*step(.02f,.83f,d)*step(22,15,d);
    if(open>0) {
        float axis=.85f*x+.51f*z;
        float shape=fbm(axis*.061f,d*.121f,4);
        float ledge=1.17f+.91f*shape+.44f*noise(.31f*x,.28f*z);
        float spindle=step(.21f,2.61f,d-ledge);
        float bench=83.88f-.334f*d-.44f+.47f*shape-.13f*split;
        float shelf=mix(bench,y,spindle);
        float line=.296f*(shelf+.18f*x-.116f*z)+.28f*shape;
        float delta=line-roundf(line);
        float mouth=step(.102f,.012f,fabsf(noise(.124f*axis,.067f*d)+.111f*warp));
        float cut=(.68f+.44f*warp)*step(.17f,.05f,fabsf(delta))-.49f*delta;
        float scarp=3.27f*shape+2.32f*noise(.091f*axis,.063f*d)-1.72f*mouth;
        y=mix(y,shelf+spindle*(scarp-cut),open);
    }
    y=mix(h,y,step(23,19,d));
    float fan=std::max(0.f,22.8f-d)*(.61f+.31f*warp)+.23f*noise(x*1.4f,z*1.6f)
            +.27f*fbm(x*2.62f,z*2.04f,3);
    y=std::max(y,h+fan*step(10,16,d)*step(23,22,d));
    return clamp(y,h,83.88f-(.035f+.234f*open)*step(0,2,d));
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

// Open working tracks between the roof posts and the house plots.
// The eastern track follows the oblique shed bank on its high side.
struct Margin {
    float path=0,bank=0,score=0;
    Margin(float x,float z) {
        if(z<=96 || z>=136) return;
        float X=0,width=0;
        if(x> -148 && x< -82) {
            bool east=x>-108;
            float side=-130+((east?39.f:-1.62f)+.25881905f*(z-150))/.96592583f;
            float house=east?-82.f:-148.f;
            float space=(east?1:-1)*(house-side);
            if(space<.89f || (east?x<side:x>side)) return;
            X=.5f*(house+side);
            width=std::min(1.63f,.34f*space);
            bank=step(96,101,z)*step(136,134,z)*step(0,.97f,std::min(fabsf(x-house),fabsf(x-side)));
        } else if(z>124 && x>85 && x<119 && fabsf(x-102)>2) {
            float d=fabsf(x-102);
            width=1.18f;
            X=x<102?95.31f:108.95f;
            bank=step(124,125.65f,z)*step(136,134,z)*step(2,2.73f,d)*step(17,15,d);
        } else return;
        float offset=x-X+.41f*noise(z*.187f,X*.31f)+.19f*noise(x*.77f,z*.56f);
        path=step(width+.73f,width-.53f,fabsf(offset));
        float rut=expf(-sq((fabsf(offset)-width*.46f)/.211f));
        float aggregate=fbm(.69f*x,.47f*z,4);
        score=bank*((.089f-.064f*path)*aggregate-.039f*rut-.035f*path
                       -.083f*step(.33f,.73f,aggregate)*(1-path));
    }
};

// The end walls return eight metres past the head of each crossing.
// A mason's seat is left below each corner. Step the seat into the
// hillside as the stair climbs. Keep an open rebate along the coping.
float outsideSeat(float x,float z) {
    bool east=x>48;
    float foot=east?49:56;
    float depth=east?7.33f:14.47f;
    float end=east?-19:-23;
    float h=foot-depth;
    for(int i=1;i<3;i++) {
        float corner=end-8*i;
        h=mix(h,foot+14*i-14.47f,step(corner-.16f,corner-.81f,z));
    }
    return h;
}
float site(float x,float z) {
    float h=landscape(x,z);
    if(fabsf(x)>194 || z>187 || z<-152) return h;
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
        if(d>0 && z<-18 && z>-45) {
            float grade=step(0,.26f,d)*step(2.82f+.63f*noise(z*.51f,x*.36f),.94f,d);
            float relief=.14f*fbm(x*2.24f,z*1.657f);
            float toe=outsideSeat(x,z)-.31f-.067f*d+relief;
            float t=z+(x>48?19:23);
            h=mix(h,std::min(h,toe),grade*step(.8f,0,t)*step(-45,-43,z));
            // Beyond the dressed 78 cm heel, a failed face takes
            // irregular bites out of the riser beneath each landing.
            float free=step(.81f,1.39f,d)*step(3.74f,2.53f,d)*step(-45,-42,z)*step(-18,-21,z);
            float scar=noise(.58f*z+.731f*x,.21f*h);
            float fault=fabsf(noise(.34f*h+.73f*x,z*.823f)-.116f);
            float rake=step(.34f,.04f,fault)*step(-.27f,.27f,scar);
            h-=free*(.127f+.4f*scar+.708f*rake+.078f*noise(4*x,3*z));
        }
    }
    // The return at the east cheek can be built above this lower seat.
    // Keep the *rock* cut below the market ray through the wall inset.
    if(x>=55 && (x<=104 || (x<114 && z>-48)) && z>summitRecess && z<-22) {
        float f=z-summitRecess;
        float corner=step(99,103.61f,x)*step(0,4,f)*step(-37,-48,z);
        float fault=2.15f+1.15f*fbm(x*1.9f,z*.76f)+1.11f*ravines(x*.74f,z*.91f);
        // The sightline is a ceiling. Carve well below it before setting
        // the inclined beds. Preserve the full foundation of the stair.
        float bank=step(0,1.33f,f)*step(-40,-48,z);
        bank*=std::max(step(58,59.7f,x),step(-48,-49.76f,z));
        // A few resistant spines carry the rock bench further out.
        // Flutes between them widen to the south and split the lip.
        float strike=x+.498f*f+.54f*noise(.29f*x,.19f*f);
        float ledge=step(-.61f,.46f,fbm(.094f*strike,.118f*f));
        float flute=step(.203f,.012f,fabsf(noise(.213f*strike,.114f*f)-.121f));
        float rake=.39f+1.35f*ledge+.847f*step(.9f,5.4f,f)+1.04f*flute;
        float scar=1.08f*fbm(x*.52f,z*.39f)+.91f*ravines(x*.89f,z*.42f);
        float cut=std::min(h,83.88f-.515f*f-corner*fault-bank*(rake+scar));
        // Intersect the eastern return with the natural fall of the
        // shoulder beyond the paved corner. The apron remains level.
        float fan=.21f+step(-48,-43,z)*(6.39f+2.71f*noise(x*.29f,z*.204f));
        h=mix(cut,h,step(104,104+fan,x));
    }
    d=box(x,z,34,26,54,44);
    if(d<5.4f) {
        float cut=14.88f+3*saturate((42-z)/6)+3*saturate((34-z)/6);
        cut=mix(cut,14.88f,step(42,37,x));
        // Paving rounds the first cheek two metres further north to
        // allow the footpath round the pier. The bank south of the
        // paving drains back to its edge on a gentler slope.
        float elbow=step(42.91f,42.08f,x)*step(38.39f,39.87f,z);
        cut=mix(cut,14.88f,elbow);
        float shoulder=step(43.96f,45,z)*step(31,39,x)*step(56,54,x);
        h=apron(x,z,d,3+2.4f*shoulder,h,std::min(h,cut));
        if(z>44 && x>37 && x<54) h=std::min(h,14.88f+.693f*(z-44));
    }
    d=box(x,z,-60,14,34,82);
    if(box(x,z,34,25,54,44)<=0 || box(x,z,38,-48,58,26)<=0)
        h=mix(h,14.88f,step(6,0,d));
    else h=apron(x,z,d,6,h,14.88f)+verge(x,z,d,4.9f)*1.35f;
    // A dressed footing continues down both sides of the lower flights.
    // Ease into the horizontal landing before reaching the swept elbow.
    if(z>26 && z<40) {
        float delta=fabsf(fabsf(x-48)-5.614f);
        float seat=14.10f+.5f*(clamp(42-z,0,6)+clamp(34-z,0,6));
        // Opposite the second flight the coarser cells would bridge
        // the shoulder and the nominal rebate. Carry the flat across
        // the first vertex past the edge here, below the cheek stones.
        float edge=.55f+.09f*step(30.25f,30.75f,z)*step(32.18f,31.75f,z);
        float width=step(.90f,edge,delta);
        if(fabsf(x-48)>5.614f)
            width=mix(width,step(2.40f,1.63f,delta),step(30,32,z));
        h=mix(h,std::min(seat,h),width*step(26,26.55f,z)*step(40,39.6f,z));
    }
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
        float cut=step(150,150.29f,z)*step(164,159,z)*step(154,150,fabsf(x));
        // The steep back of the stone quay is armoured with rubble.
        // Its submerged footing flares out and tapers into the basin.
        float d=z-150;
        float toe=1.63f+.69f*noise(.57f*x,.41f*z);
        float foot=step(4.12f+toe,.18f,d);
        float bank=water+foot*foot*(1.67f+.32f*fbm(.91f*x,.56f*z,3));
        h=mix(h,bank,cut);
    }
    if(x<-80 && z>89) {
        float u=(x+130)*.96592583f-(z-150)*.25881905f;
        float t=(x+130)*.25881905f+(z-150)*.96592583f;
        // Continue the individual launch channels past the coping, so
        // the dredged slope never inherits the vertical face of the quay.
        // Tongues of displaced sand feather into the deeper water.
        float slot=box(u,t,-.65f,-42.65f,37.85f,35.65f);
        float swash=step(-2,16,t);
        float ramp=-.65f-.085f*t;
        float side=1.66f+swash*(3.69f+1.33f*noise(t*.21f,u*.12f));
        if(slot<side && t<35.65f) {
            float bank=.5f+.5f*cosf(u*(TAU/6.2f)+.51f*noise(t*.45f,u*.28f));
            float taper=step(4+6*noise(.24f*u,17),27+6*noise(.22f*u,9),t);
            float floor=std::min(seaBed(x,z),ramp);
            float cut=mix(ramp,floor,taper);
            cut-=step(-5,4,t)*(1-taper)*(.031f+.131f*bank+.036f*fbm(u*1.6f,t*1.28f,3));
            float scoop=step(-18,-10,t)*step(14,2,t);
            cut-=scoop*(.192f*bank+.198f*step(-.39f,.29f,fbm(u*.18f,t*.11f,3)));
            float lip=mix(std::min(h,ramp),cut,step(-19,-14,t));
            float bed=apron(x,z,slot,side,h,lip);
            h=bed+verge(x,z,slot,side)*step(30,16,t)*step(137,134,z);
        }
    }
    h+=Margin(x,z).score;
    // Apply the residential survey to both the mesh and ground() queries.
    return housingCut(x,z,h);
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
        if(s>8 && near(-1780,-1780,1800,-645)) return true;
        if(s>8 && near(-2800,96,-485,1432)) return true;
        if(s>4 && near(-1760,96,-525,1140)) return true;
        if(s>4 && near(-848,-1240,858,-663)) return true;
        if(s>2 && near(-533,-1010,515,-669)) return true;
        if(s>1 && near(-165,-948,185,-688)) return true;
        if(s>4 && (near(-1040,-464,971,330) || near(-1120,1450,-420,1950)
                   || near(-105,2010,1045,2640))) return true;
        if(s>2 && (near(-549,-336,472,294) || near(-1003,1525,-520,1889)
                   || near(-18,2160,963,2550))) return true;
        if(s>1 && near(-317,-224,329,201)) return true;
        if(s>.5f && (near(-168,98,-88,166) || near(-16,78,-4,137)
                  || near(-4,-146,161,-24))) return true;
        if(s>.25f && (near(36,-51,60,44) || near(-148,123,-88,161)
                   || near(-268,-175,-257,-164))) return true;
        if(s>.125f && near(-275,-175,-252,-154)) return true;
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
        if(s>.25f && near(18,summitRecess-5,145,-26)) return true;
        if(s>.125f && (near(10,-33,153,-21) || near(28,35,58,51))) return true;
        if(s>.25f && (near(-69,5,37,17) || near(-69,15,-58,85)
                     || near(-156,-43,-99,-18))) return true;
        if(s>.125f && near(99,summitRecess-1,105,-42)) return true;
        if(s>.125f && near(85,123,119,136)) return true;
        if(s>.125f && near(-147,96,-82,136)) return true;
        if(s>.5f && near(-195,-152,192,135)) return true;
        if(s>.5f && near(-178,-96,-77,-13)) return true;
        if(s>.5f && near(-66,8,38,85)) return true;
        if(s>.25f && near(-20,79,-1,137)) return true;
        if(s>.125f && near(98,1,106,125)) return true;
        if(s>.5f && near(-157,149,158,249)) return true;
        if(s>.25f && near(-156,149,155,157)) return true;
        if(s>.25f && near(104,160,145,193)) return true;
        if(s>.125f && near(105,162,140,187)) return true;
        if(s>.5f && near(-103,249,102,301)) return true;
        if(s>.25f && near(-48,211,55,257)) return true;
        if(s>.0625f && near(119,169,135,177)) return true;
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
void earthTri(Mesh& m,V3 a,V3 b,V3 c,V3 na,V3 nb,V3 nc,int depth=0) {
    V3 p=(a+b+c)/3;
    float x=p.x,z=p.z;
    V3 normal=normalize(cross(b-a,c-a));
    float up=normal.y;
    Mat mat=SOIL;
    V3 tone(1);
    if(z>150 && z<150.4f && fabsf(x)<150 && up<.6f) {
        mat=WET_ROCK;
        tone=V3(.77f,.74f,.66f);
    } else if(p.y<.29f) {
        mat=SAND;
    } else if(x<-82 && x>-141 && z>96 && z<150 && p.y<1.29f) {
        float dry=step(.28f,1.28f,p.y);
        mat=SOIL;
        tone=mix(V3(.94f,.95f,.91f),V3(.86f,.86f,.82f),dry);
    } else if((fabsf(x+192.6f)<6.32f || fabsf(x-189.37f)<5.13f) &&
              fabsf(z-48)<4.616f+.618f*noise(x*.7f,z*.6f)) {
        float d=fabsf(z-48);
        float rough=fbm(1.19f*x,.987f*z);
        float wash=step(3.94f,1.83f,d+.77f*rough);
        tone=mix(V3(.351f,.405f,.236f),V3(.947f,.79f,.611f),wash)*(.947f+.112f*rough);
    } else if(x<-193 && x>-939 && fabsf(z-roadZ(x))<4.7f) {
        mat=SCRUB;
    } else if(x<-183+13*fbm(x*.037f,z*.031f) || x>184+10*fbm(x*.025f,z*.041f) ||
              z<-145+12*fbm(x*.031f,z*.045f) || z>166) {
        mat=SCRUB;
        tone=V3(.954f+.045f*noise(x*.0063f,z*.0056f));
        // Keep the survey line out of the soil colour. Each course
        // finishes at a different headland. Green cover takes over
        // first in the channels and last where feet turn at the ends.
        for(auto& f:fields) if(x>f.west-9 && x<f.east+9 && z<f.foot+16 && z>f.foot-f.width*f.count-16) {
            float v=f.contour(x,0)-z;
            int i=std::clamp(int(floorf(v/f.width)),0,f.count-1);
            float inset=v-f.width*i;
            float blend=step(-1.74f,1.74f,inset);
            int j=std::max(0,i-1);
            float d=std::min(x-mix(f.start(j),f.start(i),blend),mix(f.end(j),f.end(i),blend)-x);
            float patch=fbm(.31f*x,.29f*z,4)+.27f*noise(.968f*x,1.28f*z);
            float track=step(.72f,1.88f,inset)*step(3.94f,2.38f,inset);
            float boundary=std::min(d+.99f*track,1.53f*std::min(v,f.count*f.width-v));
            float edge=boundary+2.9f*patch;
            // Break up the ground-cover transition on this very same
            // plane. All midpoints stay on the supporting triangle.
            float span=std::max({length2(a-b),length2(b-c),length2(c-a)});
            if(depth<2 && span>.179f && fabsf(edge+1.46f)<.23f+1.33f*sqrtf(span)) {
                V3 ab=(a+b)*.5f,bc=(b+c)*.5f,ca=(c+a)*.5f;
                V3 u=normalize(na+nb),v=normalize(nb+nc),w=normalize(nc+na);
                earthTri(m,a,ab,ca,na,u,w,depth+1);
                earthTri(m,b,bc,ab,nb,v,u,depth+1);
                earthTri(m,c,ca,bc,nc,w,v,depth+1);
                earthTri(m,ab,bc,ca,u,v,w,depth+1);
                return;
            }
            float tilled=step(-2.27f,4.65f,edge);
            if(edge+1.47f+.51f*noise(x*3.4f,z*3.7f)<0) continue;
            mat=SOIL;
            V3 top=mix(V3(1),V3(.72f,.68f,.59f),step(1.32f,2.23f,inset));
            V3 weed=V3(.233f,.317f,.17f)*(.97f+.31f*noise(x*.33f,z*.46f));
            tone=mix(weed,top*(.95f+.093f*noise(x*.21f,z*.24f)),tilled);
            break;
        }
    } else if(cragDistance(x,z)<0) {
        tone=V3(.92f,.885f,.83f);
    } else if(cragDistance(x,z)<29 && z<-18 && p.y>23) {
        // Rock meal washes down into the ochre soil. Damp silts linger
        // in thin ribbons well below the limit of the exposed limestone.
        float d=cragDistance(x,z)-3*fbm(x*.14f,z*.19f);
        float fines=step(28,18,d)*step(-18,-24,z)*step(23,29,p.y);
        float band=noise(.31f*x,.29f*z);
        float grit=fbm(x*.49f,z*.618f,3);
        V3 soil=V3(.695f,.623f,.561f)*(.94f+.19f*band+.18f*grit);
        if(fines>.924f || (fines>.66f && up<.41f)) {
            mat=CRAG;
            float bedding=p.y+.242f*x-.187f*z+1.42f*noise(x*.13f,z*.146f);
            float open=step(.27f,.034f,fabsf(noise(.68f*bedding,x*.19f-z*.113f)));
            float wet=step(.54f,.07f,fabsf(noise(x*.48f+z*.317f,.19f*p.y)));
            V3 rock=mix(V3(.952f,.902f,.851f),V3(.623f,.541f,.461f),
                        .37f*open+.28f*wet+.19f*step(.49f,.91f,up));
            rock*=.966f+.13f*band+.086f*grit;
            tone=mix(soil*V3(.927f,.851f,.773f),rock,step(.77f,1,fines));
        } else tone=soil*(1+.19f*fines);
    } else {
        float gully=fbm(x*.033f,z*.044f,4);
        float wash=ravines(x*.131f,z*.052f);
        float thin=step(.02f,.56f,wash+gully*.57f);
        float face=normalize(na+nb+nc).y;
        float bench=step(.25f,.84f,face);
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
        } else if(auto lane=Margin(x,z);lane.bank>.001f && up>.56f) {
            V3 work=mix(V3(.57f,.482f,.343f),V3(.983f,.941f,.813f),lane.path);
            tone=mix(tone,work*(.957f+.113f*noise(x*.61f,z*.34f)),lane.bank);
        } else if(orchestra<42 && z<-42) {
            tone=V3(.745f,.681f,.589f)*(.829f+.22f*noise(x*.19f,z*.17f)+.074f*gully);
        } else if(face<.811f) {
            // Keep a continuous soil skin over weathered beds. The
            // projecting stone has its own faces. Avoid hard changes of
            // material where a single small triangle crosses the slope.
            float seam=step(.37f,.047f,fabsf(noise(.54f*x+.216f*p.y,z*.513f)));
            float clay=step(.811f,.256f,face);
            tone*=1+clay*(.176f*seam-.064f+.108f*noise(x*.71f,z*.86f));
        } else if(border>1+12*noise(.081f*x,.11f*z)) {
            mat=SCRUB;
            tone=V3(.93f);
        }
    }
    auto shade=[&](V3 v) {
        float continuity=step(.059f,mat==CRAG?.622f:.755f,dot(normal,v));
        return normalize(mix(normal,v,continuity*(mat==CRAG?.873f:.956f)));
    };
    m.smooth(a,b,c,shade(na),shade(nb),shade(nc),mat,tint(tone));
}
const char* zone(Tile t) {
    float x=t.x+t.w*.5f,z=t.z+t.w*.5f;
    if(z<-475) return "terrain.ridges";
    if(z>1430 && z<2150 && x<-376 && x>-1184) return "terrain.west-island";
    if(z>1770 && z<3160 && x>-152 && x<1152) return "terrain.east-island";
    if(z>93 && z<=1423 && x<-482 && x>-2840) return "terrain.headlands";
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

// Share the surface normal through convex bevels, including the joins
// between patch faces. A still-open crack keeps its re-entrant edge.
Mesh worn(Mesh m,float polish,bool hillside=false) {
    std::unordered_map<uint64_t,V3> sum;
    auto key=[hillside](V3 p) {
        auto n=[hillside](float x){
            return uint64_t(lroundf(hillside?1024*(x+256):32768*(x+4)));
        };
        return (n(p.x)<<40)|(n(p.y)<<20)|n(p.z);
    };
    for(auto& t:m.tris) {
        V3 normal=cross(t.e1,t.e2);
        normal=normalize(normal)*sqrtf(length(normal));
        for(auto p:{t.a,t.a+t.e1,t.a+t.e2}) sum[key(p)]+=normal;
    }
    m.normals.reserve(m.tris.size());
    for(auto& t:m.tris) {
        V3 f=normalize(cross(t.e1,t.e2));
        auto normal=[&](V3 p) {
            V3 avg=normalize(sum[key(p)]);
            return packNormal(normalize(mix(f,avg,polish*step(.28f,.83f,dot(avg,f)))));
        };
        t.smooth=static_cast<uint32_t>(m.normals.size());
        m.normals.push_back({normal(t.a),normal(t.a+t.e1),normal(t.a+t.e2)});
    }
    return m;
}

enum class Bed { chip, shale, ledge };

// A truncated block with intact upper and lower beds. In each horizontal
// slice, two upright sets of joints and four crossing faults clip the
// corners. Thin seams fail under wave attack, exposing a stronger lip.
// Constrain the slice before lifting the upper bed. This keeps a folded
// edge or a point from forming where faults intersect the lip.
Mesh weathered(uint32_t seed,Bed kind) {
    Rng g(seed);
    const bool thin=kind==Bed::shale || kind==Bed::chip;
    const int steps=kind==Bed::chip?5:(thin?13:21);
    int style=g.index(4);
    float cut[4];
    for(float& t:cut) t=g.range(.103f,.715f);
    float rake=g.range(-.13f,.14f),dip=g.range(-.16f,.16f);
    float lean=g.range(-.09f,.14f),fold=g.range(.026f,.117f);
    float drift=g.range(2,62),strike=g.range(-.58f,.72f);
    float split=g.range(-.72f,.57f),slope=g.range(-.42f,.48f);
    float ledge=g.range(-.48f,-.17f),seam=g.range(.17f,.48f);
    float bite=g.range(.076f,.184f);
    float batter=thin?g.range(.071f,.18f):g.range(.04f,.17f);
    float abrasion=g.range(.36f,.78f);
    auto vertex=[&](V3 d) {
        float x=d.x,y=d.y,z=d.z;
        // Carry the outline into the centre of the bed along radial
        // lines. A cut never turns a corner of the upper bed back on
        // itself, even over a very deep hollow on the vertical face.
        float u=std::max(.00001f,std::max(fabsf(x),fabsf(z)));
        x/=u; z/=u;
        float a=fabsf(x),b=fabsf(z);
        float trim=cut[(x<0)+2*(z<0)];
        // Soften the two edges of the diagonal cut over a short arris.
        float q=a+b-2+trim;
        float radius=1/(1+.271f*(q+hypotf(q,.037f)));
        float top=step(.74f,1,y),heel=step(-.63f,-1,y);
        float flank=step(.69f,.997f,u);
        float rib=.073f*noise(1.19f*x+drift,z*1.7f)+.062f*x-.052f*z;
        float channel=y+rib;
        float loss=.02f;
        if(!thin) {
            float nick=gauss((channel-ledge)/.164f,0);
            float second=gauss((channel-seam)/.112f,0);
            float side=step(-.91f,.41f,z+.64f*x);
            if(style==1) side=1-side;
            float lift=.59f+.23f*noise(drift+1.747f*x,2.04f*z)+.47f*side;
            loss+=lift*bite*nick;
            loss+=second*fold*(style==2?1.26f:.75f);
            if(style==3) loss+=.062f*gauss((channel+.716f)/.093f,0);
            float fault=x+strike*z-split+slope*y+.046f*noise(x*7+drift,z*4+y*5);
            float vertical=gauss(fault/.155f,0);
            loss+=vertical*(.066f+.058f*side);
            loss+=.042f*noise(1.42f*x+drift+z,1.48f*y-.55f*z);
            loss+=.047f*noise(4.63f*x+drift+4.26f*z,3.86f*y);
            float broken=step(-.46f,.35f,z-x)*(.54f+.32f*noise(drift+y*3,x-z));
            float groove=x-.832f*z+drift-2.8f+.31f*y;
            float notch=fabsf(groove*2.22f-roundf(groove*2.22f));
            loss+=broken*(.071f*step(.263f,.017f,notch)+.043f*noise(x*8.8f,y*6.5f-z*9));
            loss*=1-.53f*top-.22f*heel;
        } else {
            loss+=.065f*noise(x*1.62f+drift,z*1.27f);
            loss+=.048f*step(.33f,.79f,x+.39f*z);
        }
        float skew=style==2?-.16f:.073f;
        radius*=1-batter*.41f*y-.044f*top-.074f*heel-.43f*std::min(.36f,loss);
        float X=x*radius*(1-skew*z*.46f)+.081f*z;
        float Z=z*radius*(1+.085f*x);
        if(!thin) {
            // The seaward face recedes more than the sheltered one.
            float edge=std::min(.34f,.62f*loss);
            X-=edge*x;
            Z-=edge*z;
        }
        X=X*u+lean*y;
        Z=Z*u-.31f*lean*y;
        // Top and bottom are independent functions of the already cut
        // plan, allowing joint planes to run through the entire stone.
        float grain=noise(1.68f*X+drift,1.89f*Z);
        float joint=X+strike*Z-split+.041f*grain;
        float cross=Z-.44f*X-.12f*grain+split;
        float shelf=step(-.123f,.071f,joint);
        float crack=gauss(joint/.121f,0);
        float abrasionLine=gauss(cross/.139f,0)*step(-.83f,.17f,joint);
        float brow=.137f*grain+.102f*noise(3*X-drift,3.82f*Z);
        brow+=.051f*noise(9.4f*X,7.6f*Z+drift)+.023f*noise(14*X+drift,13*Z);
        float bevel=step(.893f,1,u);
        float skin=thin?.52f:.78f;
        float H=skin*y+X*rake+Z*dip;
        if(thin) {
            H+=.168f*grain+.126f*shelf-.102f*bevel*y+.121f*brow-.101f*crack;
            H*=.81f-.22f*X;
        } else {
            float rift=(style==1?.251f:.136f)*(shelf-.45f);
            float chip=step(.48f,1,y)*(.095f*bevel+.053f*flank);
            float score=style==0?.235f*crack:.167f*crack+.137f*abrasionLine;
            H+=step(-.5f,.81f,y)*(rift+abrasion*brow-score)-chip;
            H-=.24f*heel*(1-.63f*bevel);
        }
        return V3{X,H,Z};
    };
    Mesh mesh;
    constexpr V3 dirs[]={{1,0,0},{0,1,0},{0,0,1}};
    for(int side=0;side<6;side++) {
        int axis=side%3;
        V3 origin=dirs[axis]*(side<3?1.f:-1.f);
        V3 ux=dirs[(axis+(side<3?1:2))%3],uv=dirs[(axis+(side<3?2:1))%3];
        V3 previous[22],row[22];
        for(int i=0;i<=steps;i++) {
            for(int j=0;j<=steps;j++) {
                V3 p=origin+ux*((2.f*j-steps)/steps)+uv*((2.f*i-steps)/steps);
                row[j]=vertex(p);
                if(i && j) {
                    V3 a=previous[j-1],b=previous[j],c=row[j],d=row[j-1];
                    float hollow=step(.27f,.073f,fabsf(.25f*(a.y+b.y+c.y+d.y)));
                    Tint tone=tint(V3(1-(thin?.01f:.085f)*hollow));
                    if(length2(c-a)<length2(d-b)) mesh.quad(a,b,c,d,CRAG,tone);
                    else mesh.quad(b,c,d,a,CRAG,tone);
                }
            }
            std::copy(row,row+steps+1,previous);
        }
    }
    return worn(std::move(mesh),.918f);
}

// A remnant of iron-stained clay washed out between the stones. Keep
// the small splinters in the clod, with their bottoms below its sole.
Mesh lag(uint32_t seed) {
    Rng g(seed);
    Mesh m;
    int n=11+g.index(9);
    for(int i=0;i<n;i++) {
        float r=i==0?g.range(.21f,.34f):g.range(.041f,.186f);
        float u=g.unit(),a=g.unit()*TAU;
        float x=u*cosf(a),z=.852f*u*sinf(a);
        float h=r*g.range(.71f,1.39f);
        V3 p{x,.016f*(1-u)-.09f*h,z};
        auto pose=translate(p)*rotY(TAU*g.unit())*scale({r,h,r*g.range(.49f,.86f)});
        auto c=V3(.955f,.899f,.794f)*g.range(.521f,.924f);
        Mat material=i%4==0?SOIL:(g.chance(.17f)?LIMESTONE:CRAG);
        geo::append(m,weathered(seed+i*31,Bed::chip),pose,material,tint(c));
    }
    return m;
}

// Fines carried into a shallow hollow. The mound and chips are one
// mesh so even the smallest slivers have something to sit in. Heavy
// gravel collects near the head, grading into dust along a split tail.
Mesh wash(uint32_t seed,bool road) {
    Mesh m;
    Rng g(seed);
    float phase=g.range(-19,19),drift=g.range(-.29f,.31f);
    auto surface=[&](float x,float z) {
        float r=hypotf(x,z);
        float vein=noise(2.3f*x+phase,1.87f*z);
        float trough=sq((z-drift*x-.25f*vein)*2.17f);
        return (.086f+.037f*vein-.014f*x-.037f*step(.7f,.016f,trough))*
               step(1.05f,.136f,r+.137f*vein)-.051f*step(.771f,.94f,r);
    };
    constexpr int rows=7,n=27;
    V3 ring[rows][n];
    for(int j=0;j<n;j++) {
        float a=-TAU*(j+g.range(-.23f,.23f))/n;
        float limit=g.range(.92f,1.13f);
        for(int i=0;i<rows;i++) {
            float r=i==0?.74f:i==1?limit:1.f-(i-1)*.164f;
            float x=r*cosf(a),z=r*sinf(a);
            float y=i==0?-.331f:surface(x,z);
            ring[i][j]={x,y,z};
        }
    }
    Mat soil=road?SCRUB:SOIL;
    Tint base=tint(road?V3(1):V3(.794f,.774f,.73f)*g.range(.81f,1));
    for(int j=0;j<n;j++) {
        int k=(j+1)%n;
        m.tri({0,-.334f,0},ring[0][k],ring[0][j],soil,base);
        m.tri({0,surface(0,0),0},ring[rows-1][j],ring[rows-1][k],soil,base);
        for(int i=0;i<rows-1;i++)
            m.quad(ring[i][j],ring[i][k],ring[i+1][k],ring[i+1][j],soil,base);
    }
    int count=78+g.index(77);
    for(int i=0;i<count;i++) {
        float a=g.unit()*TAU,b=sqrtf(g.unit())*.784f;
        float x=cosf(a)*b,z=sinf(a)*b;
        float w=.014f+.129f*sq(sq(g.unit()))*(.91f-.71f*x);
        float d=g.range(.43f,.99f)*w,h=w*g.range(.35f,1.09f);
        float y=surface(x,z)-.011f;
        float angle=g.unit()*TAU;
        Affine pose=translate({x,y,z})*rotY(angle);
        V3 chip[4][8];
        int nodes=5+g.index(4);
        float split=g.range(-.46f,.46f),skew=g.range(-.26f,.19f);
        float crown=g.range(.57f,.933f);
        auto color=mix(V3(.394f,.344f,.313f),V3(.921f,.896f,.809f),g.unit());
        Mat clast=g.chance(.12f)?LIMESTONE:(g.chance(.24f)?SOIL:CRAG);
        for(int j=0;j<nodes;j++) {
            float t=-TAU*(j+g.range(-.27f,.28f))/nodes;
            float r=g.range(.786f,1.19f);
            float X=cosf(t)*r,Z=sinf(t)*r;
            float Y=1+X*split+Z*skew+g.range(-.17f,.18f);
            chip[0][j]=point(pose,{.69f*X*w,-h-.03f,.71f*Z*d});
            chip[1][j]=point(pose,{X*w,h*.134f,Z*d});
            chip[2][j]=point(pose,{.946f*X*w,h*.714f*Y,.946f*Z*d});
            chip[3][j]=point(pose,{crown*X*w,h*Y,crown*Z*d});
        }
        for(int j=0;j<nodes;j++) {
            int k=(j+1)%nodes;
            m.tri({x,y-h-.03f,z},chip[0][k],chip[0][j],clast,tint(color));
            m.tri({x,y+h,z},chip[3][j],chip[3][k],clast,tint(color));
            for(int u=0;u<3;u++)
                m.quad(chip[u][j],chip[u][k],chip[u+1][k],chip[u+1][j],clast,tint(color));
        }
    }
    return worn(std::move(m),.863f);
}

// Splits parallel to the original bedding. A butt at the back holds
// the laminae together. They lose different pieces of their front
// edge, with exposed cleavage planes and a thin, shadowed slot between.
Mesh foliated(uint32_t seed) {
    Mesh m;
    Rng g(seed);
    float drift=g.range(-23,27),cut=g.range(-.53f,.54f);
    float cant=g.range(-.22f,.19f),bias=g.range(-.29f,.41f);
    int layers=2+g.index(3);
    float shoulder=g.range(.44f,.83f);
    for(int layer=0;layer<layers;layer++) {
        constexpr int nodes=55,rows=13;
        V3 edge[rows][nodes];
        float tangent=g.range(-.44f,.41f);
        float bite=g.range(.113f,.29f);
        float span=g.range(.71f,1.11f);
        float reach=g.range(.68f,1.14f);
        float offset=g.range(-.22f,.18f);
        float skew=g.range(-.073f,.109f);
        float h=layer?1.37f/layers:1.37f/layers+.619f;
        float floor=(layer-.46f)*1.37f/layers-(layer?0:.619f);
        float inclination=g.range(-.135f,.084f);
        auto map=[&](float x,float z,float u) {
            float fold=x+z*bias-cut+.072f*noise(x*3.68f,z*3.91f+drift);
            float split=step(-.09f,.049f,fold);
            float fault=step(.15f,.013f,fabsf(fold));
            float rough=noise(x*1.57f+drift,z*1.83f)+.386f*noise(4.6f*x,4.13f*z-drift);
            float scuff=noise(12.67f*x,11.49f*z+drift);
            float fracture=step(.13f,.041f,fabsf(z-.31f*x+bias+.056f*scuff));
            float dish=.174f*rough-.231f*fault+.216f*(split-.5f)+.057f*scuff;
            dish-=.132f*fracture*step(.71f,.23f,fold);
            float y=floor+u*h+dish+cant*x+z*(inclination+.116f);
            return V3{x+skew*z,y,z};
        };
        for(int i=0;i<nodes;i++) {
            float a=-TAU*(i+g.range(-.23f,.21f))/nodes;
            float x=cosf(a),z=sinf(a);
            float shape=std::max({fabsf(x-.089f*z),fabsf(z+tangent*x),
                                  .72f*fabsf(x+z),shoulder*fabsf(x-z)});
            float seam=step(.21f,.017f,fabsf((x+z*bias)/shape-cut));
            float trim=.091f*noise(x*2.79f+drift,z*2.68f)-bite*seam;
            trim+=.037f*noise(x*14.81f,z*13.19f+drift);
            float w=(1+trim)/shape;
            float X=span*x*w,Z=reach*z*w;
            float nick=g.range(.013f,.125f);
            float q=g.range(-.096f,.118f);
            float r[]={.89f,.969f,1,.996f,.971f-nick,.782f,.694f,.597f,.48f,.391f,.292f,.188f,.091f};
            float y[]={.027f,.133f,.46f+q,.827f+q,.946f+q*.37f,1,1,1,1,1,1,1,1};
            for(int j=0;j<rows;j++) edge[j][i]=map(r[j]*X+offset,r[j]*Z,y[j]);
        }
        auto c=tint(V3(g.range(.753f,1)));
        for(int i=0;i<nodes;i++) {
            int j=(i+1)%nodes;
            m.tri(map(offset,0,.019f),edge[0][j],edge[0][i],CRAG,c);
            m.tri(map(offset,0,1),edge[rows-1][i],edge[rows-1][j],CRAG,c);
            for(int k=0;k<rows-1;k++)
                m.quad(edge[k][i],edge[k][j],edge[k+1][j],edge[k+1][i],CRAG,c);
        }
    }
    return worn(std::move(m),.733f);
}

// Long fractures cut a shared, tilted bed in two directions. Work in
// rays from inside the limestone so even a deep notch retains a heel.
// Unlike the isolated boulders, the faces follow actual tilted joint
// planes almost to their arrises. Salt enlarges the weak seam on the
// exposed side only. Other faces carry the same fine, shallow partings.
Mesh jointBlock(uint32_t seed,bool salt,int family) {
    Rng g(seed);
    float k=g.range(-.27f,.33f),lean=g.range(-.28f,.22f);
    float zTop=g.range(-.17f,.28f),xTop=g.range(-.19f,.19f);
    float pitch=g.range(-.41f,.51f);
    float origin=g.range(13,120),line=g.range(-.47f,.58f);
    float plane=g.range(-.638f,.06f);
    float loss=salt?g.range(.129f,.337f):g.range(.022f,.071f);
    // Inclined through joints, then later shear at oblique angles. A
    // cross fault truncates a whole corner of each outcrop.
    std::array<V3,17> clip{{
        {1,.12f+k*.47f,lean},{-1,k*.79f,-lean},{k,.095f+lean,1},{-k,-.67f*lean,-1},
        {xTop,1,zTop},{-xTop,-1,-zTop},
        {g.range(.46f,.93f),k,g.range(.53f,.97f)},
        {g.range(-1,-.53f),-k,g.range(.48f,.86f)},
        {g.range(.55f,.96f),-.16f,g.range(-.75f,-.49f)},
        {g.range(-.72f,-.46f),.18f,g.range(-.96f,-.59f)},
        {-.27f,.84f,g.range(.42f,.89f)},
        {.16f,.76f,-.58f},{-.28f,-.77f,.54f},{-.17f,-.85f,-.57f},
        {g.range(.68f,.95f),.47f,.09f},{-.75f,.47f,-.22f},
        {family&1?.68f:-.81f,.76f,g.range(-.38f,.74f)}
    }};
    if(family>=0) {
        // Intersect the bedding and cleavage planes exactly before
        // working their faces. A radial grid loses the edge altogether
        // on the thinner buttresses, leaving parallel inflated ridges.
        Mesh m;
        float vcut=g.range(-.4f,.46f),slope=g.range(-1.11f,-.43f);
        if(family&1) slope=-slope;
        float shear=g.range(.14f,.38f);
        auto pointOn=[&](V3 v) {
            float h=dot(v,clip[4]);
            float u=v.x+pitch*v.z;
            float t=v.z-.48f*k*v.x;
            float wear=noise(u*2.31f+origin,2.44f*t+2.42f*h);
            float grain=noise(6.8f*u+origin,5.49f*t+4.71f*h);
            float a=u+slope*h-line+.036f*wear;
            float b=.723f*t-.519f*u-.411f*h+vcut+.029f*grain;
            float c=h+.147f*t-.083f*u-plane+.041f*wear;
            float notch=.111f*step(.133f,.023f,fabsf(a));
            notch+=.061f*step(.117f,.018f,fabsf(b))*step(-.71f,.09f,a);
            notch+=.036f*step(.092f,.021f,fabsf(c))*step(-.49f,.48f,u);
            // Cross fault carries a displaced heel and splintered tip.
            float change=.054f*step(-.041f,.046f,a);
            float flake=step(.21f,.31f,.71f*wear-.4f*grain)*.016f;
            float wet=salt?loss*.576f*step(.294f,.089f,fabsf(c))*step(-.41f,.86f,t):0;
            float rough=.023f*wear+.012f*grain+.0081f*noise(u*14.94f,t*13.31f+h*11.6f);
            float back=step(.126f,.881f,-v.y)*shear*.23f;
            return v*(.961f-notch+rough+change-wet+flake-back);
        };
        for(int f=0;f<int(clip.size());f++) {
            V3 p=clip[f]/length2(clip[f]);
            V3 normal=normalize(clip[f]);
            V3 dx=normalize(cross(normal,fabsf(normal.x)<.9f?V3{1,0,0}:V3{0,0,1}))*4;
            V3 dy=cross(normal,dx);
            std::vector<V3> poly{p-dx-dy,p+dx-dy,p+dx+dy,p-dx+dy};
            for(int g=0;g<int(clip.size()) && poly.size()>=3;g++) {
                if(g==f) continue;
                std::vector<V3> next;
                V3 v=poly.back();
                for(V3 q:poly) {
                    float a=dot(v,clip[g])-1,b=dot(q,clip[g])-1;
                    if((a<=0)!=(b<=0)) next.push_back(mix(v,q,a/(a-b)));
                    if(b<=0) next.push_back(q);
                    v=q;
                }
                poly=std::move(next);
            }
            if(poly.size()<3) continue;
            // Snap common polygon vertices before subdivision. All
            // adjoining faces therefore share the same broken seam.
            V3 centre{};
            for(V3& v:poly) {
                for(int j=0;j<3;j++) v[j]=roundf(v[j]*16384)/16384;
                centre+=v;
            }
            centre*=1.f/poly.size();
            int n=salt?12:10;
            V3 c=poly.back();
            for(V3 b:poly) {
                V3 last[13]{},line[13]{};
                for(int j=0;j<=n;j++) {
                    for(int i=0;i<=n-j;i++)
                        line[i]=pointOn((centre*float(n-i-j)+b*float(i)+c*float(j))/n);
                    if(j) for(int i=0;i<=n-j;i++) {
                        float tone=.92f+.048f*noise(c.x+origin,b.y*2+f);
                        Tint col=tint(V3(1,.989f,.972f)*tone);
                        m.tri(last[i],line[i],last[i+1],CRAG,col);
                        if(i<n-j) m.tri(line[i],line[i+1],last[i+1],CRAG,col);
                    }
                    std::copy(line,line+n+1-j,last);
                }
                c=b;
            }
        }
        return worn(std::move(m),.654f);
    }
    auto vertex=[&](V3 dir) {
        float edge=0;
        for(auto n:clip) {
            float f=dot(dir,n);
            float d=std::max(0.f,.061f-fabsf(f-edge));
            edge=std::max(f,edge)+d*d*4.09836f;
        }
        V3 v=dir/edge;
        float h=v.y+xTop*v.x+zTop*v.z;
        float u=v.x+v.z*pitch+.178f*h;
        float t=v.z-v.x*k+.26f*h;
        float grain=fbm(3.74f*u+origin,2.93f*t+3.76f*h,4);
        grain+=.31f*noise(3.86f*h+1.64f*origin,3*t-1.26f*u);
        float thick=step(.57f,-.31f,v.z*lean+v.x*.73f);
        float fracture=u-line+.054f*grain+.038f*noise(5.13f*t,h*6);
        float cross=t-.47f*u+line+.07f*grain;
        float part=h-plane+.061f*grain+.063f*noise(5*u+origin,t*2);
        float face=step(-.63f,.73f,v.z)*(.59f+.47f*thick);
        float slip=step(-.09f,.01f,fracture)*.081f;
        float cut=.093f*gauss(fracture/.092f,0);
        cut+=.071f*gauss(cross/.071f,0)*step(-.76f,.18f,u);
        cut+=loss*gauss(part/(salt?.294f:.106f),0)*(.17f+.83f*face);
        cut+=.054f*gauss((part-.441f)/.074f,0)*step(.7f,.16f,fabsf(h));
        // Mechanical flaking picks away at the outer surface of the
        // harder lens. The boundary of a flake has a short steep riser.
        float skin=step(.17f,.26f,grain+.171f*noise(u*8,h*7+t*6));
        float texture=.064f*grain+.031f*skin+.013f*noise(17*u,17*(t+h));
        if(salt) texture=.73f*texture+.027f*noise(5.31f*t+origin,5.44f*h+u);
        return v*(.94f-cut+texture+slip);
    };
    Mesh m;
    const int n=salt?38:27;
    constexpr V3 basis[]={{1,0,0},{0,1,0},{0,0,1}};
    for(int f=0;f<6;f++) {
        V3 center=basis[f%3]*(f<3?1.f:-1.f);
        V3 dx=basis[(f+(f<3?1:2))%3],dy=cross(center,dx);
        V3 row[39],last[39];
        for(int j=0;j<=n;j++) {
            for(int i=0;i<=n;i++) {
                row[i]=vertex(center+dx*((2.f*i-n)/n)+dy*((2.f*j-n)/n));
                if(!i || !j) continue;
                V3 a=last[i-1],b=last[i],c=row[i],d=row[i-1];
                float y=(a.y+b.y+c.y+d.y)*.25f;
                Tint stain=tint(V3(1-.073f*gauss((y-plane)/.32f,0)));
                if(length2(c-a)<length2(d-b)) m.quad(a,b,c,d,CRAG,stain);
                else m.quad(b,c,d,a,CRAG,stain);
            }
            std::copy(row,row+n+1,last);
        }
    }
    return worn(std::move(m),salt?.917f:.841f);
}

// Split from one of the inclined beds. The bedding and two shear
// directions bound every flake. One or two corners are cut back
// sharply. The irregular nib at the exposed lip does not continue
// around the stone. A newly split flank retains its flat plane.
Mesh spall(uint32_t seed,bool cleft,bool plated=false) {
    Rng g(seed);
    float cant=g.range(-.215f,.223f),slope=g.range(-.211f,.123f);
    float k=g.range(-.493f,.184f),crosscut=g.range(-.27f,.44f);
    float phase=g.range(4,61);
    float notch=g.range(-.71f,.67f),cut=g.range(.058f,.219f);
    int layers=cleft?2+g.index(2):1;
    constexpr int n=38;
    Mesh m;
    for(int r=0;r<layers;r++) {
        float y0=r?(-.036f+(r-1)*.946f/(layers-1)):-1.f;
        float y1=layers==1?1.f:(r?(.946f*r/(layers-1)):.003f);
        float cx=g.range(-.071f,.097f),cz=g.range(-.08f,.12f);
        float side=g.range(.662f,.991f),back=g.range(.72f,.96f);
        float head=g.range(.778f,1.08f);
        float face=g.range(.48f,.83f),shear=g.range(.49f,.89f);
        auto rock=[&](float x,float z,float y) {
            float scar=step(.19f,.041f,fabsf(x-.17f*z-notch));
            float grain=noise(x*3.84f+phase,z*4.34f);
            float dip=.083f*grain+.023f*noise(x*11.69f,z*9.3f+phase);
            float damage=step(.16f,.86f,z)*scar*cut;
            if(plated) {
                // The face is an intact cleavage plane. A damaged
                // corner and a lower step remain at the distant lip.
                float plane=step(.224f,.706f,z-.24f*x);
                dip=.017f*grain+.14f*plane*step(notch-.131f,notch+.095f,x);
                damage*=.739f;
            }
            return V3{x+.087f*y,z*slope+cant*x+y+dip-damage,z+crosscut*.15f*y};
        };
        V3 edge[9][n];
        for(int j=0;j<n;j++) {
            float t=-TAU*(j+g.range(-.21f,.26f))/n;
            float x=cosf(t),z=sinf(t);
            float d=std::max({x,-x/side,(z+.31f*k*x)/head,(-z+crosscut*x)/back,
                              x*face+.762f*z,-x*shear+.648f*z,.507f*x-.734f*z,
                              -.689f*x-.75f*z});
            float notchLoss=cut*step(.217f,.039f,fabsf(x/d-notch))*step(.45f,1,z/d);
            float extent=(1-notchLoss+g.range(-.018f,.016f))/d;
            float nick=.025f+sq(g.unit())*(z>0?.148f:.033f);
            float bevel=g.range(.036f,.091f);
            float size[]={.87f,1,1,1-.13f*nick,1-nick,.691f,.49f,.299f,.171f};
            float rise[]={.0f,.13f,.578f,1-bevel-nick,1,1,1,1,1};
            if(plated) {
                size[2]=.989f;
                size[3]=.991f-.18f*nick;
                size[4]=.968f-.398f*nick;
                size[5]=.846f-.18f*nick;
                size[6]=.669f; size[7]=.433f;
                rise[3]=.947f-.249f*nick;
            }
            for(int i=0;i<9;i++)
                edge[i][j]=rock(x*extent*size[i]+cx,z*extent*size[i]+cz,mix(y0,y1,rise[i]));
        }
        auto tone=tint(V3(g.range(.777f,1)));
        for(int j=0;j<n;j++) {
            int i=(j+1)%n;
            m.tri(rock(cx,cz,y0),edge[0][i],edge[0][j],CRAG,tone);
            for(int v=0;v<8;v++)
                m.quad(edge[v][j],edge[v][i],edge[v+1][i],edge[v+1][j],CRAG,tone);
            m.tri(rock(cx,cz,y1),edge[8][j],edge[8][i],CRAG,tone);
        }
    }
    return worn(std::move(m),plated?.982f:.726f);
}

// Scatter from a tapering rill. Each flake has a small head with a
// flatter heel, its own angle of fracture, and a broad buried base.
Mesh fines(uint32_t seed) {
    Mesh m;
    Rng g(seed);
    float slope=g.range(-.36f,.476f);
    float q=g.range(-.42f,.38f);
    for(int i=0,n=52+g.index(63);i<n;i++) {
        float x=g.range(-1,1);
        float width=.41f+.29f*cosf(4*x+q);
        float z=slope*x+q*x*x+g.range(-width,width);
        float basalt=g.unit();
        float a=.024f+.108f*sq(g.unit())*step(1,.24f,fabsf(x));
        float h=a*g.range(.38f,.927f),b=a*g.range(.43f,.815f);
        float yaw=g.range(-1.4f,1.29f);
        float dip=g.range(-.42f,.41f);
        Affine pose=translate({x,-h*.33f,z})*rotY(yaw);
        V3 rim[3][8];
        int count=5+g.index(4);
        for(int j=0;j<count;j++) {
            float t=-TAU*(j+g.range(-.26f,.192f))/count;
            float X=cosf(t)*g.range(.71f,1.12f),Z=sinf(t)*g.range(.76f,1.13f);
            float y=(.89f+dip*X+.16f*Z)*h;
            rim[0][j]=point(pose,{a*X,-h-.041f,b*Z});
            rim[1][j]=point(pose,{a*X,.26f*y,b*Z});
            rim[2][j]=point(pose,{a*X*.798f,y,b*Z*.77f});
        }
        Tint colour=tint(mix(V3(.412f,.329f,.244f),V3(.953f,.843f,.666f),basalt));
        Mat mineral=g.chance(.33f)?SOIL:CRAG;
        for(int j=0;j<count;j++) {
            int k=(j+1)%count;
            m.tri(point(pose,{0,-h-.048f,0}),rim[0][k],rim[0][j],mineral,colour);
            m.tri(point(pose,{0,h,0}),rim[2][j],rim[2][k],mineral,colour);
            for(int t=0;t<2;t++)
                m.quad(rim[t][j],rim[t][k],rim[t+1][k],rim[t+1][j],mineral,colour);
        }
    }
    return worn(std::move(m),.317f);
}

// Socket centres for the two flanks and rear slope. Keep even the
// unoccupied stations clear for the survey used by the tree builders.
float sockets(float x,float z) {
    constexpr float trees[][2]={{-147,-92.5f},{-151,-92.5f},{-156,-92.5f},
        {-128,-92.5f},{-119,-92.5f},{-88,-92.5f},{-105,-92.5f},{-111,-92.5f},
        {-143,-92.32f},{-139.52f,-92.5f},{-124.2f,-92.5f},{-116.34f,-92.47f},
        {-107.9f,-92.42f},{-96.66f,-92.6f},{-93.32f,-92.5f},{-84.43f,-92.6f},
        {-165.4f,-83.4f},{-159.4f,-84.3f},{-168.7f,-78.2f},{-169.2f,-72},
        {-168,-68.9f},{-89,-83},{-97.4f,-86.5f},{-88,-75},
        {-93.6f,-82.61f},{-102.9f,-87.3f},{-87.45f,-70.08f},{-84.88f,-63.75f}};
    float d=1e6f;
    for(auto& p:trees) d=std::min(d,sq(x-p[0])+sq(z-p[1]));
    return sqrtf(d);
}
// Theatre exit between the two unaltered tree pockets. Distance is
// perpendicular to the stair, including the end clearances.
float theatreExit(float x,float z) {
    constexpr float dx=-4.30f,dz=-7.715f;
    float u=x+131.5f,v=z+86.32f;
    float s=saturate((u*dx+v*dz)/(dx*dx+dz*dz));
    return hypotf(u-s*dx,v-s*dz);
}

// Ballast shed from the outer walls. Clip the long sides of each
// parent fragment with an inclined parting and a younger oblique
// split. Preserve the fresh edge below the softer worn arris.
Mesh ballast(uint32_t seed) {
    Rng r(seed);
    Mesh m;
    constexpr int n=23;
    V3 ring[7][n];
    float tip=r.range(-.43f,.29f),tilt=r.range(-.29f,.38f);
    float a=r.range(.51f,.98f),b=r.range(.49f,1.f),c=r.range(.41f,1.f);
    float flank=r.range(-.51f,.18f),slip=r.range(-.34f,.41f);
    float joint=r.range(-.45f,.69f),depth=r.range(.072f,.41f);
    float phase=r.range(-13,13),trunc=r.range(.57f,1.22f);
    float bevel=r.range(.021f,.139f);
    for(int i=0;i<n;i++) {
        float t=-TAU*(i+r.range(-.27f,.28f))/n;
        float x=cosf(t),z=sinf(t);
        float d=std::max({x,-x/a,z,-z/b,(x*.71f+z*.68f)/c,
                          .62f*x-.86f*z,-.74f*x+.82f*z,
                          -.67f*x-.71f*z});
        float f=(1+r.range(-.014f,.021f))/d;
        float chip=step(.47f,.13f,fabsf(z*f-joint))*step(.38f,.91f,x*f);
        float loss=bevel+r.range(.017f,.088f)+depth*chip;
        const float rad[]={.62f,.972f,1,1-.41f*loss,1-loss,.562f,.192f};
        const float rise[]={-.89f,-.52f,.23f,.874f-.71f*loss,.957f,.97f,.995f};
        for(int k=0;k<7;k++) {
            float u=x*f*rad[k],v=z*f*rad[k];
            float h=rise[k]+.047f*noise(phase+u*3.3f,v*4.19f);
            float scar=step(.31f,.61f,u-.49f*v)*step(.24f,.44f,h);
            h=std::min(h,trunc-flank*u+.18f*v)-scar*depth;
            ring[k][i]={u+slip*h,h+tilt*u+tip*v,v+flank*.38f*h};
        }
    }
    for(int i=0;i<n;i++) {
        int j=(i+1)%n;
        m.tri({-.91f*slip,-.91f,-.35f*flank},ring[0][j],ring[0][i],LIMESTONE);
        for(int k=1;k<7;k++)m.quad(ring[k-1][i],ring[k-1][j],ring[k][j],ring[k][i],LIMESTONE);
        float h=std::min(.99f,trunc);
        m.tri({slip*h,h,.38f*flank*h},ring[6][i],ring[6][j],LIMESTONE);
    }
    return worn(std::move(m),.62f,true);
}
// The limestone exposed by the summit cut has a hard, sloping cap,
// friable marl partings and vertical joints extended by runoff. Use a
// watertight cube atlas. Every point, including a shared arris, sees
// the same bedding and erosion. The full profile survives on the
// sawn heel, the exposed head is more deeply fluted.
Mesh summitStone(uint32_t seed) {
    Rng g(seed);
    float fault=g.range(-.31f,.48f);
    float dip=g.range(-.162f,.19f),pitch=g.range(-.149f,.11f);
    float swing=g.range(-.62f,.39f),phase=g.range(-6.74f,8.66f);
    float joint=g.range(.18f,.35f);
    float tilt=g.range(-.384f,.38f);
    float a=g.range(.74f,1.14f),b=g.range(.719f,1.133f);
    float div=g.range(.38f,.66f);
    V3 washLime=mix(V3(.86f,.851f,.779f),V3(.987f,.957f,.936f),g.unit());
    auto course=[&](V3 p){return p.y+dip*p.x+pitch*p.z+.067f*noise(2*p.x+phase,p.z*2.1f);};
    auto layer=[&](float h) {
        return std::min({fabsf(h+div),fabsf(h-.082f+fault*.28f),
                         fabsf(h-.639f+tilt*.27f)});
    };
    auto pointOn=[&](V3 v) {
        V3 u=normalize(v);
        float x=u.x,y=u.y,z=u.z;
        // The two joint families cut at different angles. Limit their
        // runs with the neighbouring face rather than an axial end cut.
        float cut=std::max({x*1.09f+tilt*z,-x*a+.19f*y,y+dip*x+pitch*z,
                            -y-.178f*z,z*b+.136f*x,-z-.26f*y,
                            .69f*x+.79f*z,-.7f*x+.62f*z-.217f*y,
                            -.53f*x-.67f*z,.66f*x-.58f*z+.37f*y,
                            .61f*x+.78f*y-.22f*z,-.534f*x+.816f*y+.22f*z});
        u=u/(.61f*cut+.39f);
        float h=course(u),m=u.x+swing*u.z+fault*h;
        float marble=noise(2.66f*m+phase,h*2.14f+.493f*u.z);
        float silt=noise(5.93f*m+phase,u.z*4.918f+4.76f*h);
        float grain=noise(13.6f*u.x+phase-7*u.z,12.86f*h+7.53f*u.z);
        float line=m+.086f*marble+.024f*silt;
        float q=u.z-.6f*u.x+.223f*h+.07f*silt;
        float cleft=std::min(fabsf(line-.44f+.24f*tilt),fabsf(line+.39f-.26f*tilt));
        float open=step(.22f,.036f,cleft)*(.65f+.39f*marble);
        float split=step(.139f,.012f,fabsf(q-.138f))*
                     step(.27f,-.46f,line+.73f*h);
        float flute=step(.39f,.034f,fabsf(noise(4.97f*line+phase,.73f*h+u.z)));
        float depth=step(.154f,.014f,layer(h+.043f*silt))*
                    step(-.63f,.71f,marble+h-.32f*m);
        float crust=step(-.56f,.41f,h+.39f*u.z);
        float fall=.148f*depth+joint*open+.111f*split+flute*(.022f+.096f*crust);
        float chip=step(.32f,.61f,silt-.37f*marble)*.067f;
        float scale=.897f+.067f*marble+.056f*silt+.025f*grain-chip;
        V3 p=u*std::max(.413f,scale-fall);
        p.x+=.157f*p.y*tilt;
        p.z+=p.y*.129f*swing;
        return p;
    };
    Mesh m;
    constexpr int n=29;
    for(int axis=0;axis<3;axis++)for(float sign:{-1.f,1.f}) {
        V3 grid[n+1][n+1];
        for(int i=0;i<=n;i++)for(int j=0;j<=n;j++) {
            V3 v{};
            v[axis]=sign;
            v[(axis+1)%3]=float(2*i-n)/n;
            v[(axis+2)%3]=sign*float(2*j-n)/n;
            grid[i][j]=pointOn(v);
        }
        for(int i=0;i<n;i++)for(int j=0;j<n;j++) {
            V3 a=grid[i][j],b=grid[i+1][j],c=grid[i+1][j+1],d=grid[i][j+1];
            V3 p=(a+b+c+d)*.25f;
            float h=course(p);
            float streak=noise(7.4f*(p.x+.82f*p.z)+phase,.91f*p.y+2*p.z);
            float wet=step(.193f,.029f,layer(h))*(.72f+.48f*streak);
            float load=step(.86f,.54f,length(p));
            V3 grime=mix(washLime,V3(.586f,.521f,.459f),.46f*wet+.32f*load);
            auto tone=tint(grime*(.927f+.096f*streak+.052f*noise(4.7f*p.y,3*p.z+phase)));
            if(length2(b-d)<length2(a-c)) m.quad(b,c,d,a,CRAG,tone);
            else m.quad(a,b,c,d,CRAG,tone);
        }
    }
    return worn(std::move(m),.91f);
}

struct Rocks {
    Scene& scene;
    std::array<MeshId,32> blocks{},chips{},ledges{},plates{},shale{},shore{},joints{};
    std::array<MeshId,18> grains{};
    std::array<MeshId,25> washes{};
    std::array<MeshId,27> leaves{};
    std::array<MeshId,32> spalls{},splits{},flints{},clefts{};
    std::array<MeshId,32> theatreStone{},capeStone{};
    std::array<MeshId,32> chipsFine{};
    std::array<MeshId,137> ballastStones{};
    std::array<float,32> peak{},radiusXZ{};

    // Preserve the whole residential strip, including the uphill rooms,
    // washing lines, gates and the full width of every lane. Test a bound
    // of the actual transformed stone. The spur has sheared beds whose
    // tops can reach several metres beyond their buried footing.
    struct Bounds {V3 centre,half;};
    std::vector<Bounds> shapes;
    MeshId first;
    MeshId add(const char* name,Mesh mesh) {
        V3 lo(1e20f),hi(-1e20f);
        for(const auto& t:mesh.tris) for(V3 v:{t.a,t.a+t.e1,t.a+t.e2}) {
            lo=minv(lo,v);
            hi=maxv(hi,v);
        }
        shapes.push_back({(hi+lo)*.5f,(hi-lo)*.5f});
        return scene.addMesh(name,std::move(mesh));
    }
    void set(MeshId id,const Affine& pose,Mat mat,Tint col,const char* label) const {
        auto [centre,half]=shapes.at(id-first);
        V3 p=point(pose,centre);
        V3 r=absv(pose.x)*half.x+absv(pose.y)*half.y+absv(pose.z)*half.z;
        auto meets=[&](float l,float n,float e,float s,float gap=.48f) {
            return p.x+r.x>=l-gap && p.x-r.x<=e+gap &&
                   p.z+r.z>=n-gap && p.z-r.z<=s+gap;
        };
        if(meets(107,171,134,181,.02f) && p.y+r.y>-2.805f) return;
        if(std::string_view(label)=="terrain.seabed.rubble" &&
           meets(-140,157,140,337,.02f) && p.y+r.y>-2.805f) return;
        if(meets(-237.55f,-98.05f,-237.55f,-98.05f,.61f) ||
           meets(-236,-104,-236,-104,.54f)) return;
        if(std::string_view(label)=="terrain.terraces.talus") {
            if(meets(-225,17,-225,17,1.07f)) return;
            // Two trees just below the upper and lower olive benches.
            if(meets(-228.73f,-22.37f,-228.73f,-22.37f) ||
               meets(-228.32f,28.86f,-228.32f,28.86f)) return;
            if(meets(-939,-81,-193,117))
                for(float x=p.x-r.x;x<=p.x+r.x+.17f;x+=.17f)
                    if(fabsf(roadZ(x)-p.z)<2.35f+r.z) return;
        }
        if(std::string_view(label)=="terrain.hills.lenses") {
            if(meets(-264,-170,-264,-170,1.62f)) return;
            if(meets(-939,-81,-193,117)) {
                // Sample an envelope wider than the wagon reservation
                // to include the two ditches and the entire overhang.
                for(float x=p.x-r.x;x<=p.x+r.x+.24f;x+=.24f)
                    if(fabsf(roadZ(x)-p.z)<2.42f+r.z) return;
            }
        }
        if(meets(-198,-150,195,137)) {
            if(std::string_view(label)=="terrain.spur.beds") {
                float a=length2(pose.x),b=length2(pose.y),c=length2(pose.z);
                if(std::min({a,b,c})<sq(.168f)*std::max({a,b,c})) return;
            }
            if(std::string_view(label)=="terrain.polis") {
                if(meets(-139,-97,-128,-83) && theatreExit(p.x,p.z)<1.46f+hypotf(r.x,r.z))
                    return;
                if(meets(-60,14,34,82,.018f)) return;
                // Give the cypress row, the two theatre wing trees
                // and the olives beside the west stoa a real pocket
                // in the exposed rock down to the surveyed earth.
                if(meets(-173,-94,-81,-63,1) && sockets(p.x,p.z)<.58f+hypotf(r.x,r.z)) return;
                if(meets(-157,-92.5f,-87,-92.5f,.49f) ||
                   meets(-87.45f,-70.08f,-87.45f,-70.08f,.39f) ||
                   meets(-84.88f,-63.75f,-84.88f,-63.75f,.39f) ||
                   meets(-79.5f,-88,-79.5f,-43,.31f)) return;
                if(meets(-65,35,-65,35,.39f) || meets(-64,38.1f,-64,38.1f,.39f)) return;
                for(auto& q:std::array<std::array<float,2>,4>{{
                    {-63.43f,18},{-64.19f,22},{-63.71f,27.16f},{-64.41f,42.8f}}})
                    if(meets(q[0],q[1],q[0],q[1],.54f)) return;
                for(float z:{17.f,22.f,25.85f,34.f,39.8f,55.f,61.4f,65.9f,74.3f,78.f})
                    if(meets(-63.4f,z,-63.4f,z,.39f)) return;
            }
            for(auto& strip:housing::plan)
                if(meets(strip.left,strip.north,strip.right,strip.south)) return;
            if(meets(86,4,118,124) || meets(100,0,104,136,.085f)) return;
            if(meets(-195.134f,46.4f,-60,49.6f) || meets(34,46.4f,191.536f,49.6f)) return;
            if(meets(-68,79.75f,-60,82) || meets(34,79.75f,41,82)) return;
            if(meets(-14.5f,82,-5.5f,136,.067f)) return;
            for(float z:{95.5f,109.f,122.5f}) if(meets(-16,z-2,-4,z)) return;
            if(meets(38,-48,58,26,.021f)) return;
            if(meets(62.6177f,-42.6618f,62.6177f,-42.6618f,.69f)
                && p.y+r.y>69.34f && p.y-r.y<72.6f) return;
            if(meets(38,-43,58,-19,.78f)) return;
            if(meets(41.7f,26,42.6f,42,.34f) || meets(53.4f,26,54.25f,42,.34f)) return;
            if(meets(34,40,42,44,.031f)||meets(42,42,54,44,.031f)) return;
        }
        // Fresh chalky splits on an outside face are still weathered.
        // Retain the pale seam without the reflectance of worked stone.
        if(mat==LIMESTONE && (std::string_view(label)=="terrain.spur.beds" ||
                          std::string_view(label)=="terrain.east-island.beds"))
            col=tint(untint(col)*V3(.453f,.385f,.317f));
        scene.place(id,pose,mat,col,{},label);
    }

    explicit Rocks(Scene& s):scene(s),first(s.meshCount()) {
        for(size_t i=0;i<blocks.size();i++) {
            blocks[i]=add("terrain.limestone",worn(fracture(rootSeed+i,7),.936f));
            chips[i]=add("terrain.scree",worn(fracture(rootSeed+i+41,3),.968f));
            capeStone[i]=add("terrain.headlandStone",jointBlock(rootSeed+i+2908,false,i/8));
            Mesh shelf=summitStone(rootSeed+i+2908);
            for(auto& f:shelf.tris) for(V3 p:{f.a,f.a+f.e1,f.a+f.e2}) {
                peak[i]=std::max(peak[i],p.y);
                radiusXZ[i]=std::max(radiusXZ[i],hypotf(p.x,p.z));
            }
            joints[i]=add("terrain.joint",std::move(shelf));
            theatreStone[i]=add("terrain.theatreStone",jointBlock(rootSeed+i+2908,false,-2+int(i/8)%2));
            ledges[i]=add("terrain.shelf",weathered(rootSeed+i+2908,Bed::ledge));
            plates[i]=add("terrain.plate",weathered(rootSeed+i+3001,Bed::chip));
            shale[i]=add("terrain.shale",weathered(rootSeed+i+3201,Bed::shale));
            shore[i]=add("terrain.splash",jointBlock(rootSeed+i+3401,true,i/8));
            spalls[i]=add("terrain.spall",spall(rootSeed+i+3991,false));
            splits[i]=add("terrain.split",spall(rootSeed+i+4154,true));
            flints[i]=add("terrain.flint",spall(rootSeed+i+3991,false,true));
            clefts[i]=add("terrain.cleft",spall(rootSeed+i+4154,true,true));
            chipsFine[i]=add("terrain.fines",fines(rootSeed+i+5112));
        }
        for(size_t i=0;i<grains.size();i++)
            grains[i]=add("terrain.clod",lag(rootSeed+3711+i));
        for(size_t i=0;i<washes.size();i++)
            washes[i]=add("terrain.gravel",wash(rootSeed+22100+i,i>=15));
        for(size_t i=0;i<leaves.size();i++)
            leaves[i]=add("terrain.strata",foliated(rootSeed+22300+i));
        for(size_t i=0;i<ballastStones.size();i++)
            ballastStones[i]=add("terrain.ballast",ballast(rootSeed+71050+i));
    }
    void dribble(Rng& rng,const char* name,float x,float z,float r,float breadth,float yaw) const {
        V3 n;
        float y=bearing(x,z,&n);
        if(length2(n)>3.17f) return;
        float h=rng.range(.53f,.88f)*r;
        Affine base{{1,-n.x,0},{0,1,0},{0,-n.z,1},{x,y,z}};
        for(int attempt=0;attempt<3;attempt++) {
            auto pose=base*rotY(yaw)*scale({r,h,breadth});
            float air=0;
            for(float s:{-.869f,.869f}) for(float t:{-.55f,.55f}) {
                V3 p=point(pose,{s,0,t});
                air=std::max(air,p.y-ground(p.x,p.z));
            }
            if(air<=h*.028f) {
                pose.p.y-=air*.83f;
                set(chipsFine[rng.index(32)],pose,INHERIT,tint(V3(rng.range(.753f,1))),name);
                return;
            }
            r*=.633f; h*=.769f; breadth*=.591f;
        }
    }
    void deposit(Rng& rng,const char* name,float x,float z,float r,float depth,float thick,float yaw) const {
        V3 n;
        float y=bearing(x,z,&n);
        if(length2(n)>5.71f) return;
        // Plane follows the actual receiving triangle. Reject unsupported
        // deposits on convex breaks rather than leaving a projecting lip.
        Affine base{{1,-n.x,0},{0,1,0},{0,-n.z,1},{x,y,z}};
        auto patch=base*rotY(yaw)*scale({r,thick,depth});
        float air=0;
        for(float sign:{-1.f,1.f}) for(V3 axis:{patch.x,patch.z}) {
            V3 p=patch.p+axis*(.87f*sign);
            air=std::max(air,p.y-ground(p.x,p.z));
        }
        if(air>.206f*thick) return;
        bool road=std::string_view(name)=="terrain.road.gravel";
        patch.p.y-=(road?.023f:.017f)*thick+.349f*air;
        int i=road?15+rng.index(10):rng.index(15);
        set(washes[i],patch,INHERIT,tint(V3(rng.range(road?.947f:.856f,1))),name);
    }
    void grit(Rng& g,const char* name,float x,float z,float r,float yaw) const {
        V3 n;
        float y=bearing(x,z,&n);
        if(length2(n)>3.081f) return;
        float a=g.range(.508f,.957f);
        float sag=0;
        // At a break in slope sink the whole group to the lower bed.
        // Reject an overhang if the ground falls away under the nose.
        float dx=r*.74f*cosf(yaw),dz=-r*.74f*sinf(yaw);
        for(int sign:{-1,1}) {
            float t=ground(x+sign*dx,z+sign*dz);
            sag=std::max(sag,y-(n.x*dx+n.z*dz)*sign-t);
        }
        if(sag>.34f*r) return;
        Affine base{{1,-n.x,0},{0,1,0},{0,-n.z,1},{x,y-.019f*r-.73f*sag,z}};
        Affine patch=base*rotY(yaw)*scale({r,r*g.range(.631f,1.14f),r*a});
        set(grains[g.index(grains.size())],patch,INHERIT,tint(V3(g.range(.761f,1))),name);
    }
    // Follow the supporting plane. Bound the dip on jagged slopes so
    // that the stone cuts into the uphill side instead of standing up.
    void bed(Rng& g,const char* name,float x,float z,V3 radii,float yaw,
             bool flake=false,Mat mat=CRAG,float sink=.16f,bool coast=false) const {
        V3 n;
        float y=bearing(x,z,&n)-radii.y*(flake?std::max(.129f,sink):sink);
        float track=flake?.98f:(coast?.31f:.63f);
        float dx=clamp(-track*n.x,-1.14f,1.14f),dz=clamp(-track*n.z,-1.14f,1.14f);
        Affine base{{1,dx,0},{0,1,0},{0,dz,1},{x,y,z}};
        float tip=g.range(-.129f,.076f)*std::min(1.f,1.13f*radii.y/radii.x);
        Affine pose=base*rotY(yaw)*rotZ(tip)*scale(radii);
        place(g,name,pose,flake,mat,coast);
    }
    void place(Rng& g,const char* name,Affine pose,bool flake,Mat mat=CRAG,bool coast=false) const {
        int shape=g.index(32);
        if(coast && !flake) {
            // Lead with the local joint set. A cross fault changes the
            // width and spacing of the joints along the same shoreline.
            int family=pose.p.z>2010?2:(pose.p.z>1420?1:(pose.p.x>0?3:0));
            if(noise(.049f*pose.p.x,.063f*pose.p.z)>.29f) family^=1;
            shape=8*family+(shape%8);
        }
        MeshId id=(flake?(length2(pose.x)<.017f?plates:shale):(coast?shore:ledges))[shape];
        if(std::string_view(name)=="terrain.spur.beds") id=joints[shape];
        if(std::string_view(name)=="terrain.seabed.rubble" && pose.p.z>155) {
            float streak=noise(11.9f*pose.p.x,12.17f*pose.p.z);
            id=ballastStones[(shape*19+int(200*(1+streak)))%ballastStones.size()];
            pose.y*=.91f+.44f*streak;
            pose.x.y+=length(pose.x)*.28f*streak;
        }
        if(coast && flake) {
            id=spalls[shape];
            pose.y*=.774f;
        }
        if(std::string_view(name)=="terrain.hills.shale") {
            id=length2(pose.x)>.014f && shape<21?clefts[shape]:flints[shape];
            pose.y*=.428f;
            pose.z.y+=length(pose.z)*.118f;
        }
        if(std::string_view(name)=="terrain.road.gravel" ||
           std::string_view(name)=="terrain.terraces.talus") {
            id=flake?flints[shape]:clefts[shape];
            if(flake) pose.y*=.531f;
        }
        V3 colour=mix(V3(.83f,.88f,.93f),V3(1,.89f,.731f),g.unit());
        if(coast) {
            colour*=.764f+.206f*noise(.035f*pose.p.x,.042f*pose.p.z);
            if(pose.p.z>2010) colour*=V3(1,.897f,.744f);
            else if(pose.p.z>1420) colour*=V3(.76f,.839f,.94f);
        }
        else if(std::string_view(name)=="terrain.ridges.beds")
            colour*=.468f+.176f*noise(.019f*pose.p.x,.022f*pose.p.z);
        else if(std::string_view(name)=="terrain.hills.lenses")
            colour*=.639f+.239f*noise(.056f*pose.p.x,.048f*pose.p.z);
        float stain=g.range(.685f,1);
        if(std::string_view(name)=="terrain.spur.beds") {
            float lode=noise(.218f*pose.p.x-.143f*pose.p.z,.57f*pose.p.y);
            colour=mix(V3(.91f,.824f,.728f),V3(.84f,.864f,.853f),.58f+.37f*lode);
            stain=.84f+.12f*lode+.12f*noise(.15f*pose.p.x,.31f*pose.p.z);
        }
        if(std::string_view(name)=="terrain.seabed.rubble")
            colour=mix(V3(1,.979f,.912f),colour*stain,.24f);
        else colour*=stain;
        if(std::string_view(name)=="terrain.terraces.talus" && mat==LIMESTONE)
            colour*=V3(.588f,.514f,.471f);
        // The headland slopes away beneath the downhill end of the
        // long beds. Trim overlong projections against the grade,
        // then key the exposed shoulder to the cross-strike below.
        if(std::string_view(name)=="terrain.headlands.beds" && !flake &&
           pose.p.x<-586 && pose.p.z>351 && pose.p.y>12 && length2(pose.x)>4) {
            float reach=0;
            V3 lip=pose.p;
            for(float u:{-.74f,-.39f,0.f,.39f,.74f})for(float w:{-.51f,.51f}) {
                auto q=point(pose,{u,-.37f,w});
                float height=q.y-ground(q.x,q.z);
                if(height>reach) {reach=height;lip=q;}
            }
            if(reach>1.14f) {
                float cut=.74f*std::max(0.f,reach-1.19f);
                pose.p.y-=cut;
                lip.y-=cut;
                float a=length(pose.x),b=length(pose.y);
                float yaw=atan2f(pose.z.x,pose.z.z);
                for(int j=0;j<3;j++) {
                    V3 p=mix(lip,pose.p,.314f*j);
                    float g=ground(p.x,p.z);
                    if(g+.39f>p.y || g<4) continue;
                    float shear=noise(.39f*p.x,.46f*p.z);
                    float size=std::min(a*.77f,.34f*a+.79f*b);
                    float height=std::min(1.55f*size,1.24f*(p.y-g)+.29f*b);
                    auto root=translate({p.x,g-.16f*height,p.z})*
                        rotY(yaw-.43f+.39f*shear)*rotZ(-.21f+.31f*shear);
                    float radius=std::min(size,2.71f*height);
                    set(capeStone[(shape+3*j)%32],root*scale({radius,height,.791f*radius}),
                        CRAG,tint(colour*(1+.173f*shear)),name);
                    for(float sign:{-1.f,1.f}) {
                        V3 q=point(root,{radius*.628f*sign,0,radius*.383f});
                        float r=radius*(.37f+sign*.149f);
                        q.y=ground(q.x,q.z)-r*.32f;
                        set(spalls[(shape+7*j+int(sign)+8)%32],
                            translate(q)*rotY(yaw+.41f*sign)*rotX(.43f*shear)*
                            scale({r,.91f*r,r*.62f}),CRAG,tint(colour*.875f),name);
                    }
                }
            }
        }
        set(id,pose,mat,tint(colour),name);
    }
    void lay(Rng& rng,const char* name,Affine pose,Mat mat=CRAG) const {
        bool small=length2(pose.x)+length2(pose.y)+length2(pose.z)<.15f;
        MeshId id=(small?chips:(std::string_view(name)=="terrain.spur.beds"?joints:blocks))[rng.index(32)];
        float exposure=rng.range(.67f,1.f);
        V3 base=mix(V3(.81f,.88f,1.f),V3(1,.86f,.73f),rng.unit());
        set(id,pose,mat,tint(base*exposure),name);
    }
    void loose(Rng& rng,const char* name,float x,float z,float radius,Mat mat=CRAG) const {
        float t=radius*rng.range(.29f,.85f);
        bed(rng,name,x,z,{radius,t,radius*rng.range(.46f,.94f)},rng.unit()*TAU,true,mat,.162f);
    }
    // A subvertical fracture can span several of the resistant beds.
    // Split at the SAME inclined horizons on each side of that fracture.
    // Recess the thin marl seam, project the heavier beds on either
    // side, then fracture the nose of a bed across the main strike.
    void scarp(Rng& g,V3 foot,float a,float b,float c,float strike,Mat material) const {
        float fold=noise(.058f*foot.x,.037f*foot.z);
        float side=noise(.031f*foot.x,.118f*foot.z);
        float datum=.342f*foot.x-.233f*foot.z+3.51f*fold;
        constexpr float cycle=14.63f;
        constexpr float height[]={0,3.61f,4.27f,10.35f,cycle};
        float lo=foot.y+datum-b*.85f,hi=foot.y+datum+b*.951f;
        float dip=.342f+.266f*side,tilt=.233f+.25f*fold;
        float slip=.22f+.27f*fold;
        float heading=strike+.67f*side;
        float hinge=g.range(-.167f,.261f);
        for(float start=cycle*floorf(lo/cycle); start<hi;start+=cycle) {
            for(int j=0;j<4;j++) {
                float y0=std::max(start+height[j],lo);
                float y1=std::min(start+height[j+1],hi);
                if(y1-y0<.43f) continue;
                float half=(y1-y0)*.732f,y=.5f*(y0+y1)-datum;
                float band=j==1?.691f:(j==3?.891f:1.f);
                // Near a split, this fragment can be a few decimetres
                // deep even on a ten-metre parent bed. Taper the outer
                // projection away and let only the rooted heel survive.
                float radius=std::min(1.57f*half,a*g.range(.87f,1.19f)*band);
                float depth=std::min(1.26f*half,c*g.range(.82f,1.11f)*band);
                if(j==1) { radius*=.731f; depth*=.68f; }
                Affine level{{1,-dip,0},{slip,1,hinge},{0,tilt,1},foot};
                level=level*translate({0,y-foot.y,0})*rotY(heading+g.range(-.23f,.241f));
                auto insert=[&](const Affine& pose) {
                    int i=g.index(32);
                    auto [centre,extent]=shapes[joints[i]-first];
                    V3 p=point(pose,centre);
                    V3 r=absv(pose.x)*extent.x+absv(pose.y)*extent.y+absv(pose.z)*extent.z;
                    float limit=83.64f;
                    if(p.x+r.x>55 && p.x-r.x<104)
                        limit-=.522f*std::max(0.f,p.z+r.z-summitRecess);
                    if(p.y+r.y>limit) return;
                    // The sloping cut may recede far enough that the
                    // fragment would no longer be keyed into the face.
                    bool sunk=false;
                    for(V3 sample:{pose.p,pose.p-.48f*pose.y,pose.p-.42f*pose.z,
                                   pose.p+.42f*pose.z,pose.p-.42f*pose.x,pose.p+.42f*pose.x}) {
                        if(ground(sample.x,sample.z)>=sample.y) { sunk=true;break; }
                    }
                    if(!sunk) return;
                    float haze=noise(.31f*p.x-.13f*p.z,.22f*p.y);
                    V3 hue=mix(V3(.834f,.748f,.667f),V3(.989f,.969f,.942f),.54f+.39f*haze);
                    set(joints[i],pose,material,tint(hue*((.44f+.56f*band)*g.range(.85f,1))),"terrain.spur.beds");
                };
                insert(level*scale({radius,half,depth}));
                if(j!=1 && a>1.46f) {
                    float side=g.chance(.5f)?1:-1;
                    // Detached face along a joint, thicker at the buried
                    // end. A second cross fracture exposes the lifted lip.
                    insert(level*translate({side*.64f*radius,-.15f*half,.62f*depth})*
                           rotY(side*g.range(.29f,.93f))*scale({radius*.51f,half*.936f,depth*.557f}));
                    if(j==2 && half>1)
                        insert(level*translate({-.29f*radius*side,-.61f*half,.68f*depth})*
                           rotY(-side*g.range(.16f,.47f))*scale({radius*.734f,half*.446f,depth*.508f}));
                }
            }
        }
    }
    void exposed(Rng& g,float x,float z,float width,float depth,float rise,float yaw) const {
        // In these local coordinates the market clearance depends only
        // on Y. Use the measured highest point of this particular piece
        // to guarantee the clearance for the entire inclined surface.
        int i=g.index(32);
        float h=ground(x,z);
        float plane=83.812f-.515f*(z-summitRecess);
        float top=plane-peak[i]*rise;
        float y=std::min(top,h+rise*g.range(-.31f,.42f));
        if(y+rise*peak[i]<h-.29f) return;
        Affine coor{{1,0,0},{0,1,0},{0,-.515f,1},{x,y,z}};
        Affine pose=coor*rotY(yaw)*scale({width,rise,depth});
        float span=radiusXZ[i]*hypotf(pose.x.z,pose.z.z);
        float end=radiusXZ[i]*hypotf(pose.x.x,pose.z.x);
        if(z+span>-48 && x-end<58) return;
        pose.p.y-=.515f*std::max(0.f,summitRecess-z+span);
        set(joints[i],pose,CRAG,tint(V3(.95f,.895f,.813f)*g.range(.69f,.987f)),
            "terrain.spur.beds");
    }
    // Fractured margins immediately beneath the wall walk. Use the
    // actual top of each stone and clip its reach at the market ray.
    void crest(Rng& g,float x,float z,float w,float h,float d,float strike) const {
        int i=g.index(32);
        auto id=joints[i];
        Affine pose=translate({x,0,z})*rotY(strike)*scale({w,h,d});
        float cap=83.829f-peak[i]*h;
        float reachZ=radiusXZ[i]*hypotf(pose.x.z,pose.z.z);
        float reachX=radiusXZ[i]*hypotf(pose.x.x,pose.z.x);
        if(x+reachX>55 && x-reachX<104)
            cap-=.515f*std::max(0.f,z-summitRecess+reachZ);
        float bottom=ground(x,z);
        pose.p.y=std::min(cap,bottom+h*g.range(-.31f,.19f));
        if(pose.p.y+peak[i]*h<bottom-.21f) return;
        float colour=.814f+.14f*fbm(x*.21f,z*.23f,3);
        set(id,pose,CRAG,tint(V3(.96f,.918f,.856f)*colour),"terrain.spur.beds");
    }
    void fragment(Rng& g,const char* name,float x,float z,float a,float scaleY,float direction,
                  V3 stone,float burial=.096f,float rake=0,Mat material=CRAG) const {
        V3 n;
        float y=bearing(x,z,&n);
        if(length2(n)>7.29f) return;
        float b=a*scaleY,c=a*g.range(.38f,.79f);
        Affine support{{1,-n.x,0},{0,1,0},{0,-n.z,1},{x,y-burial*b,z}};
        auto pose=support*rotY(direction);
        int index=g.index(32);
        if(std::string_view(name)=="terrain.hills.shale" && a>.049f) {
            // Tips work up from below and part along the top of a
            // buried heel. Disrupt the local dip on the exposed side.
            float angle=-.124f-rake-.194f*noise(.638f*x,.54f*z);
            pose=pose*rotX(angle)*rotZ(.137f*noise(5.4f*x,6.2f*z))*
                 scale({a,b*.378f,c});
            set(clefts[index],pose,material,tint(stone),name);
        } else if(std::string_view(name)=="terrain.seabed.rubble") {
            float pitch=noise(9.73f*x,4.93f*z);
            float tip=noise(3.27f*x,8.11f*z);
            pose=pose*rotX(rake+.47f*pitch)*rotZ(.22f*tip)*
                 scale({a,b*(1.34f+.76f*tip),c});
            auto id=ballastStones[(23*index+int(408*(1+pitch)))%ballastStones.size()];
            set(id,pose,material,tint(stone*(.82f+.137f*tip)),name);
        } else {
            pose=pose*rotX(rake)*scale({a,b,c});
            set((a>.075f?shale:plates)[index],pose,material,tint(stone),name);
        }
    }
};

// Broken rock exposed by excavation. Put the buried ends against the
// back of the cutting and the fine waste down in the drainage hollow.
// A saddle of packed earth between the upper wall and the street.
// Bury the edge under the theatre's own tailings, then branch into
// buttresses between cypresses where the last bench narrows. The
// bottom remains the surveyed grade, also used by the tree sockets.
void theatreShoulder(const Rocks& rocks) {
    Rng g(rootSeed+12739);
    Mesh m;
    constexpr int nx=500,nz=167;
    std::array<V3,nz+1> prev{},line{};
    std::array<float,nz+1> lift{},last{};
    for(int i=0;i<=nx;i++) {
        for(int j=0;j<=nz;j++) {
            float x=-173+i*.184f+g.range(-.028f,.028f);
            float z=-93.91f+j*.192f+g.range(-.029f,.029f);
            float y=ground(x,z);
            float r=hypotf(x+127,z+45);
            float border=std::min({z+93.66f,-81.4f-x,x+172.6f,-62.4f-z});
            float crimp=noise(.771f*x,.48f*z);
            float a=x+.53f*z+.31f*crimp;
            float rib=fbm(.243f*a,.153f*z)+.36f*noise(.816f*a,.411f*z);
            float notch=fabsf(noise(.382f*a,.131f*z)-.096f);
            float fault=step(.11f,.039f,notch);
            float cleave=.561f*step(-.137f,.122f,rib)-.327f*fault;
            float reach=3.98f+2.32f*noise(.151f*x,.146f*z)+1.57f*rib;
            float toe=step(.13f,clamp(reach*.51f,.83f,3.6f),border);
            float pocket=step(.78f,4.76f+.92f*rib,sockets(x,z));
            float turn=step(-63,-74,z)*step(65+reach,48+reach,r);
            float spread=step(42.18f,44.43f,r)*toe*turn*pocket;
            // Feather the fill down under the steps. Keep scatter
            // draws at all stations so remote sockets are unchanged.
            float keep=step(1.68f,2.375f,theatreExit(x,z));
            float crest=47.83f-.146f*(r-44)+.64f*rib+cleave+.231f*crimp;
            float layer=std::min(48.84f,crest)-y;
            float rise=spread*(layer+.157f*fbm(2.17f*x,2.217f*z)+g.range(-.035f,.043f));
            float h=y+rise-.22f*(1-spread);
            float top=mix(y-.31f,h,keep);
            line[j]={x,top,z}; lift[j]=top-y;
            if(i && j && std::max({lift[j],lift[j-1],last[j],last[j-1]})>-.16f) {
                float peat=.919f+.124f*rib+.051f*crimp;
                bool outcrop=rib>.281f && layer>1.88f;
                V3 a=prev[j-1],b=prev[j],c=line[j],d=line[j-1];
                auto col=tint(V3(.886f,.791f,.671f)*peat);
                m.quad(a,b,c,d,outcrop?CRAG:SOIL,col);
            }
            if(h-y<.053f || r<43.03f) continue;
            bool buttress=layer>1.12f && rib>.097f && g.chance(.062f);
            if(!buttress && !g.chance(.163f+.055f*crimp)) continue;
            float size=buttress?g.range(.31f,1.15f):.037f+.219f*sq(g.unit());
            size=std::min({size,.47f*border,.46f*(r-42),.83f*(49.142f-h)});
            if(size<.029f) continue;
            float breadth=size*g.range(.56f,.94f);
            float thickness=size*(buttress?g.range(.391f,.851f):g.range(.28f,.534f));
            auto pose=translate({x,top-.39f*thickness,z})*rotY(buttress?.448f+.264f*rib:g.range(-1.8f,1.62f))*
                      rotZ(-.139f-.063f*crimp)*rotX(-.184f)*scale({size,thickness,breadth});
            MeshId id=buttress?rocks.theatreStone[g.index(32)]:rocks.chips[g.index(32)];
            rocks.set(id,pose,CRAG,tint(V3(1,.897f,.739f)*g.range(.56f,.97f)),"terrain.polis");
        }
        prev=line; last=lift;
    }
    rocks.scene.place(rocks.scene.addMesh("terrain.polis",worn(std::move(m),.93f,true)));
}

void cutMargins(const Rocks& rocks) {
    theatreShoulder(rocks);
    Rng g(rootSeed+199);
    Rng gravel(rootSeed+421);
    auto scatter=[&](float x,float z,float yaw,float size,float grade) {
        float v=noise(x*.69f,z*.68f);
        if(g.chance(.22f-v*.21f)) return;
        float a=size*(1+.31f*v);
        float thick=a*g.range(.27f,.68f)*grade;
        rocks.bed(g,"terrain.polis",x,z,{a,thick,a*g.range(.39f,.71f)},
                  yaw+g.range(-.32f,.34f),false,CRAG,.21f);
        rocks.grit(gravel,"terrain.polis",x,z,std::min(size*1.546f,.36f),yaw);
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
        scatter(x,z,1.57f,std::min(.462f*d,g.range(.063f,.318f)),.69f);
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
    // Retain the packed path where it turns across the cut. The bottom
    // lift dies into carbonate scree beyond each dressed approach slab.
    for(int i=0;i<408;i++) {
        float x=g.range(34.68f,53.8f),d=g.range(.32f,2.59f);
        float z=44+d;
        float r=std::min({.41f*d,.48f*(x-34),g.range(.061f,.48f)});
        scatter(x,z,.028f,r,1.18f);
    }
    for(int i=0;i<241;i++) {
        float z=g.range(27.26f,43.95f),d=g.range(.26f,1.86f);
        scatter(54+d,z,1.57f,std::min(.431f*d,g.range(.067f,.56f)),1.46f);
    }
    // Banks of the ship cut stop at the dressed edge of the quay.
    for(int i=0;i<915;i++) {
        float d=g.range(.38f,1.63f);
        float u=i%3==0?g.range(-.65f,37.85f):(i%3==1?-.65f-d:37.85f+d);
        float t=i%3==0?-42.65f-d:g.range(-42.65f,4.1f);
        float x=-130+.96592583f*u+.25881905f*t,z=150-.25881905f*u+.96592583f*t;
        float r=std::min(d*.51f,g.range(.097f,.65f));
        if(z+2*r>=136) continue;
        scatter(x,z,.262f+(i%3==0?0:1.57f),r,2.14f);
        if(i%2==0) {
            V3 n;
            float y=bearing(x,z,&n);
            if(length2(n)<2.6f) continue;
            float a=std::min(g.range(.42f,.94f),.63f*(136-z));
            Affine pose=translate({x,y-.19f*a,z})*rotY(.262f+(i%3==0?0:1.57f))*
                        scale({a,g.range(.41f,.98f),r*.72f});
            rocks.lay(g,"terrain.polis",pose);
        }
    }
    for(int i=0;i<4750;i++) {
        float x=i<3380?g.range(-148,-82):g.range(85,119);
        float z=i<3380?g.range(96,136):g.range(124,136);
        auto lane=Margin(x,z);
        if(lane.bank<.3f || !g.chance((1-.94f*lane.path)*lane.bank)) continue;
        float a=g.range(.041f,.275f)*(1-.73f*lane.path);
        rocks.grit(gravel,"terrain.polis",x,z,a*1.36f,.99f);
        if(g.chance(.44f)) rocks.loose(g,"terrain.polis",x,z,a*.68f);
    }

    // Where a bank is left open below the plots, the face peels at
    // joints in the rock. Scars share a dip, but break part-way across
    // the cut. Below them fragments gather on the flatter shoulders.
    Rng scars(rootSeed+33181);
    constexpr auto site="terrain.polis";
    auto cut=[&](float x,float z,float a,float grain) {
        V3 bed;
        float y=bearing(x,z,&bed);
        float slope=hypotf(bed.x,bed.z);
        float angle=atan2f(bed.x,bed.z);
        float vein=fbm(x*.54f,z*.37f);
        float yaw=angle+grain*.24f+.63f*vein;
        if(slope>.58f && grain+.73f*vein>-.211f) {
            float dip=scars.range(.17f,.56f);
            float rise=a*scars.range(.37f,.819f);
            float foot=a*scars.range(.361f,.673f);
            Affine face=translate({x,y-rise*.22f,z})*rotY(yaw)*rotX(dip);
            rocks.place(scars,site,face*scale({a,rise,foot}),false,
                        scars.chance(.19f)?SOIL:CRAG);
            // A crossing joint runs back into the bank under an
            // exposed crown. Its front edge dies below the next bed.
            if(slope>.89f && a>.27f) {
                Affine root=face*translate({a*.19f*vein,-rise*.54f,-.17f*foot})*
                            rotY(vein*.216f)*rotZ(grain*.43f);
                rocks.place(scars,site,root*scale({1.47f*a,1.4f*rise,1.21f*foot}),false);
            }
            for(int k=0;k<4;k++) {
                float span=a*scars.range(.237f,.65f);
                float u=a*scars.range(-.81f,.78f);
                float v=foot*scars.range(.21f,.94f);
                auto lean=face*translate({u,-rise*scars.range(.32f,.84f),v})*
                          rotY(scars.range(-.26f,.29f))*rotZ(.29f*grain);
                rocks.place(scars,site,lean*scale({span,span*.59f,foot*.566f}),true);
            }
        }
        if(slope>2.65f) return;
        float width=std::min(a,.521f);
        for(int i=0,count=4+scars.index(6);i<count;i++) {
            float t=scars.unit();
            float d=width*t*(.94f+.69f*slope);
            float s=width*scars.range(-1,1);
            float X=x+d*sinf(angle)+s*cosf(angle),Z=z+d*cosf(angle)-s*sinf(angle);
            if((X>-60 && X<34 && Z>14 && Z<82)||Z>135.73f) continue;
            float radius=width*scars.range(.31f,.98f)*(1-.63f*t);
            rocks.deposit(scars,site,X,Z,radius,.77f*radius,radius,yaw+scars.range(-.78f,.41f));
            if(i<3) rocks.loose(scars,site,X,Z,radius*scars.range(.136f,.56f));
        }
    };
    Rng reserve=scars;
    scars=Rng(rootSeed+40871);
    // The fill on the outside of each gateway feathers through dry
    // sediment into the ditch. Keep the full road width untouched.
    for(int s:{-1,1}) for(int t:{-1,1}) for(int i=0;i<339;i++) {
        float x=s<0?scars.range(-195.32f,-190.78f):scars.range(186.81f,191.59f);
        float d=.48f+scars.range(.03f,1.69f);
        float z=48+t*(1.6f+d);
        float r=scars.range(.068f,.281f);
        rocks.deposit(scars,site,x,z,r,.671f*r,r,.19f);
        rocks.dribble(scars,site,x,z,r,r*.716f,scars.range(-.39f,.47f));
        if(d<1.36f) rocks.fragment(scars,site,x,z,r*.38f,.417f,scars.range(-.8f,.68f),
                                V3(.785f,.655f,.481f),.31f);
    }
    // Lower shelf along the stoa and along the open slips. Grade
    // the debris to powder at the actual edge of the working track.
    for(int i=0;i<2176;i++) {
        float x,z;
        if(i<730) {
            x=scars.range(-65.67f,-60.381f); z=scars.range(14,41.6f);
        } else if(i<1647) {
            x=(i%2?-148.f:-82.f)+(i%2?1:-1)*scars.range(.56f,1.77f);
            z=scars.range(96.11f,135.91f);
        } else {
            x=scars.range(-147.42f,-89.5f); z=scars.range(96.15f,98.57f);
        }
        float r=scars.range(.096f,.437f);
        if(i>=730 && Margin(x,z).path>.67f) r*=.31f;
        rocks.dribble(scars,site,x,z,r,r*.648f,scars.range(.36f,1.82f));
        if(noise(x*.61f,z*1.22f)<-.042f) continue;
        cut(x,z,r,scars.range(.17f,.784f));
    }
    scars=reserve;
    // Retain the two stage doors and the cypress terrace beyond the
    // theatre. Fracture the bank at either side of the storehouse.
    for(int i=0;i<714;i++) {
        float x=scars.range(-153,-101),z=scars.range(-22.48f,-15);
        float radius=scars.range(.218f,.99f);
        cut(x,z,std::min(radius,.52f*(z+23)),noise(.167f*x,z*.081f));
    }
    for(int i=0;i<735;i++) {
        float u=scars.range(.026f,3.121f),r=scars.range(42.92f,47.21f);
        float x=-127+cosf(u)*r,z=-45-sinf(u)*r;
        if(z< -90.68f) continue;
        cut(x,z,std::min(.497f*(r-42),scars.range(.274f,1.23f)),noise(x*.187f,z*.116f));
    }
    // A partly excavated shelf under the west stoa, separated from
    // the actual sand pad. The cut stops at the transverse street.
    for(int i=0;i<634;i++) {
        float gap=scars.range(.46f,6.76f),z=scars.range(14.23f,81);
        if(z>45.5f && z<50.4f) continue;
        cut(-60-gap,z,std::min(gap*.31f,scars.range(.18f,.763f)),noise(z*.184f,gap*.061f));
    }
    // Banks beside the two shed tracks, the market approach and the
    // lower potter's stair catch material from the same uphill grades.
    for(int i=0;i<3438;i++) {
        float x=i<1870?scars.range(-148,-82):scars.range(85,119);
        float z=i<1870?scars.range(96.21f,135.62f):scars.range(124.21f,135.62f);
        auto track=Margin(x,z);
        if(track.bank<.4f) continue;
        float size=scars.range(.067f,.48f)*(1-.847f*track.path);
        cut(x,z,size,noise(x*.314f,z*.199f));
    }
    for(int s:{-1,1}) for(int i=0;i<184;i++) {
        float x=-10+s*scars.range(4.674f,5.63f),z=scars.range(82.31f,135.35f);
        cut(x,z,scars.range(.06f,.237f),noise(x*.137f,z*.116f));
    }
}

// Coarse sediment in a low collar, annual wash escaping round the
// exposed side. Seat the inner edge under the trunk flare. The centre
// stays on the survey. The outer edge dies below the undressed bed.
// Survey of the visible top of the inclined lens below the western
// lookout. Same 300 mm pitches as the arborist's seat. Continue each
// slope into the joint rather than extending the sheet in mid-air.
float ledgeTop(float x,float z) {
    constexpr float level[][7]={
        {68.40f,68.58f,68.79f,68.93f,69.13f,69.05f,68.75f},
        {68.19f,68.39f,68.55f,68.71f,68.89f,69.02f,69.09f},
        {68.05f,68.26f,68.46f,68.60f,68.79f,68.92f,69.01f},
        {67.92f,68.12f,68.32f,68.48f,68.62f,68.78f,68.90f},
        {67.70f,67.98f,68.18f,68.27f,68.48f,68.63f,68.83f},
        {67.53f,67.75f,68.04f,68.17f,68.29f,68.45f,68.68f},
        {67.39f,67.60f,67.86f,68.10f,68.14f,68.25f,68.45f},
        {67.39f,67.51f,67.70f,67.94f,68.09f,68.14f,68.30f},
        {67.26f,67.47f,67.61f,67.77f,67.98f,68.14f,68.25f},
        {67.14f,67.32f,67.50f,67.65f,67.83f,68.02f,68.17f},
        {66.95f,67.15f,67.34f,67.46f,67.61f,67.80f,68.01f}};
    float v=clamp(5+z/.3f,0,10),u=clamp(1+x/.3f,0,6);
    int i=std::min(int(u),5),j=std::min(int(v),9);
    auto f=[&](int k){return mix(level[k][i],level[k][i+1],u-i);};
    return mix(f(j),f(j+1),v-j);
}
void rootSoil(const Rocks& rocks,float x,float z,float span,const char* tag) {
    Rng g(rootSeed+int(x*131.f+z*401.f));
    constexpr int n=131,rows=23;
    Mesh soil;
    V3 ring[rows][n];
    bool stoa=x>-70 && x<-60;
    bool lens=x>-225 && x<-224;
    V3 centre{x,(lens?ledgeTop(0,0):ground(x,z))+.005f,z};
    for(int j=0;j<n;j++) {
        float a=-TAU*(j+g.range(-.18f,.196f))/n;
        float len=span*(.939f+.11f*sinf(a*5.41f)+g.range(-.081f,.085f));
        if(lens) len=std::min(len,.295f/std::max(.1f,-cosf(a)));
        // A fault cuts the south-east side of the olive seat. Stop
        // spreading soil at the lip, before the grade goes vertical.
        if(x>0) for(float d=.019f;d<len;d+=.019f) {
            V3 n;
            float y=bearing(x+d*cosf(a),z+d*sinf(a),&n);
            if(length2(n)>5.72f || fabsf(y-centre.y)>.84f) {
                len=std::max(.056f,d-.032f);
                break;
            }
        }
        for(int i=0;i<rows;i++) {
            float u=(i+1)/float(rows);
            float X=x+len*u*cosf(a),Z=z+len*u*sinf(a);
            float y=lens?ledgeTop(X-x,Z-z):ground(X,Z);
            float grain=noise(13.67f*X,14.483f*Z);
            float rise=.008f+(.055f+.042f*fbm(3.14f*X,5.302f*Z)+.027f*grain+
                              .026f*step(.357f,.69f,grain))*step(.089f,.412f,u);
            rise*=step(.95f,.487f,u);
            rise-=step(.79f,1,u)*.099f;
            if(lens || x>0) {
                float finger=.5f+.5f*cosf(8*a+1.3f*noise(X*5,Z*3)+2.4f*u);
                float pulse=step(.14f,.41f,u)*step(.918f,.56f,u);
                rise+=pulse*(.038f+.094f*sq(finger)+.037f*grain);
                rise-=.176f*step(.89f,1,u);
                if(lens) rise*=step(.21f,.35f,u*len);
            }
            if(stoa) {
                // Moist soil wells up between the toes of the mature
                // olive. Low ridges lead out of the fork into the yard.
                float fold=.5f+.5f*cosf(7*a+.624f*noise(4*X,6*Z)-1.07f*u);
                float pulse=step(.12f,.32f,u)*step(.92f,.44f,u);
                rise+=pulse*(.043f+.093f*fold+.023f*grain);
            }
            ring[i][j]={X,y+rise,Z};
            float stem=stoa?.335f:lens?.348f:((x<-230 && z<-149)?.37f:.77f);
            if(i>2 && i<rows-2 && std::max(fabsf(X-x),fabsf(Z-z))>stem && g.chance(stoa?.312f:.157f)) {
                float r=stoa?.005f+.036f*sq(g.unit()):.009f+.055f*sq(g.unit());
                auto pose=translate({X,y+rise-(stoa?.353f:.19f)*r,Z})*rotY(g.range(-2.6f,2.8f))*
                          scale({r,r*g.range(.476f,.822f),r*.73f});
                rocks.scene.place(rocks.spalls[g.index(32)],pose,CRAG,
                                  tint(V3(1,.847f,.586f)*g.range(.467f,.86f)),{},tag);
            }
        }
    }
    for(int j=0;j<n;j++) {
        int k=(j+1)%n;
        V3 base=stoa?V3(.761f,.677f,.526f):(x>0?V3(1,.963f,.934f):V3(.697f,.74f,.653f));
        soil.tri(centre,ring[0][j],ring[0][k],SOIL,tint(base*.71f));
        for(int i=1;i<rows;i++) {
            V3 p=ring[i][j];
            float u=i/float(rows)+.167f*noise(p.x*7.9f,p.z*8.53f);
            float light=.737f+.226f*step(.29f,.71f,u);
            soil.quad(ring[i-1][j],ring[i][j],ring[i][k],ring[i-1][k],SOIL,
                      tint(base*(light+.065f*noise(p.x*16.6f,p.z*18.71f))));
        }
        // Continue the moist soil over the lip and into the fracture.
        // A long radial sample can cross the root of a vertical joint
        // where its neighbour turns back against exposed rock.
        if(x>0 || lens) {
            V3 a=ring[rows-1][j],b=ring[rows-1][k];
            for(int t=1;t<=6;t++) {
                auto into=[&](int l) {
                    V3 p=ring[rows-1][l];
                    float u=t/6.f;
                    float run=u*(.026f+.041f*noise(p.x*17,p.z*13));
                    p.x=mix(p.x,x,run); p.z=mix(p.z,z,run);
                    p.y-=u*(lens?.34f:1.18f);
                    return p;
                };
                V3 c=into(k),d=into(j);
                soil.quad(a,d,c,b,SOIL,tint(base*(.72f-.049f*t)));
                a=d;b=c;
            }
        }
    }
    rocks.scene.place(rocks.scene.addMesh(tag,worn(std::move(soil),.918f,true)));
}

// Raked spoil between the gate kerbs and the plot returns. Run under
// the bank laid by the road builder, then bury the outer edge. Follow
// undressed soil along the two shed tracks and outside the lower steps.
void workingEdges(const Rocks& rocks) {
    Rng grit(rootSeed+94491);
    auto strip=[&](V3 edge,V3 along,V3 outward,float width,int steps,bool ramp) {
        Mesh fill;
        V3 row[19],last[19];
        for(int i=0;i<=steps;i++) {
            float t=float(i)/steps;
            V3 p=edge+along*t;
            float length=width*(1+.172f*noise(p.x*2.13f,p.z*1.42f));
            for(int j=0;j<=18;j++) {
                float u=j/18.f;
                V3 q=p+outward*(length*u);
                float y=ground(q.x,q.z);
                float scar=noise(q.x*5.1f,q.z*4.6f);
                float spread=step(1,.48f,u)*step(0,.09f,t)*step(1,.931f,t);
                float h=ramp?clamp(17.457f+.335f*t-y,.051f,.378f):.091f;
                float lift=h*(.91f+.173f*scar)+.022f*noise(q.x*21,q.z*19);
                float ridge=.023f*step(.81f,.31f,u)*step(0,.2f,u);
                q.y=y+mix(-.034f,lift+ridge,spread)-.077f*step(.21f,0,u);
                row[j]=q;
                if(i&&j) {
                    if(cross(along,outward).y>0)
                        fill.quad(last[j-1],row[j-1],q,last[j],SOIL,0xc9a688);
                    else fill.quad(last[j-1],last[j],q,row[j-1],SOIL,0xc9a688);
                }
                if(j>2 && q.y>y+.014f && grit.chance(ramp?.31f:.113f)) {
                    float r=.011f+.054f*sq(grit.unit());
                    auto pose=translate(q-V3{0,.31f*r,0})*rotY(grit.range(-2.8f,2.91f))*
                        scale({r,r*grit.range(.458f,.76f),.71f*r});
                    rocks.set(rocks.spalls[grit.index(32)],pose,CRAG,0xc4ab8e,"terrain.polis");
                }
            }
            std::copy(row,row+19,last);
        }
        rocks.scene.place(rocks.scene.addMesh("terrain.polis",worn(std::move(fill),.937f,true)));
    };
    for(float sign:{-1.f,1.f}) {
        float start=sign<0?-195.134f:191.536f,stop=sign<0?-190.87f:186.87f;
        for(float side:{-1.f,1.f})
            strip({start,0,48+side*1.59f},{stop-start,0,0},{0,0,side},1.327f,103,true);
        strip({sign<0?-147.97f:-82.03f,0,97.7f},{0,0,37.1f},{-sign,0,0},.768f,439,false);
        strip({102+2.01f*sign,0,124.08f},{0,0,11.58f},{sign,0,0},.594f,189,false);
    }
    rootSoil(rocks,-64.41f,42.8f,1.173f,"terrain.polis");
}

// The route is cut into six broken ledges. Beyond the hand-cut
// foundation, the two banks run down transversely through the heel
// stone. A long flat on each block gives way to two scarps. The
// ends die back at faults, overlapping beneath the next bench.
void stairLedges(const Rocks& rocks) {
    Rng g(rootSeed+33149);
    for(int k=0;k<6;k++) {
        float side=k%2?-1:1,wall=48+side*10,high=49+7*k,z0=-19-4*k;
        float span=k==5?4:8;
        for(float t=.08f;t<span-.06f;) {
            float len=std::min(span-t,g.range(1.31f,3.39f));
            if(span-t-len<.8f) len=span-t;
            float drop=g.range(3.92f,5.681f)+.49f*cosf(1.373f*t+k);
            float width=g.range(2.91f,4.31f),tilt=g.range(-.43f,.42f);
            if(k==5) width*=.73f;
            float phase=g.range(-3,3);
            constexpr int n=46,h=63;
            V3 p[n+1][h+1];
            for(int i=0;i<=n;i++)for(int j=0;j<=h;j++) {
                float u=float(i)/n,v=float(j)/h;
                float a=t+len*u;
                float strike=a+v*.87f+.14f*sinf(5*a+v*3+phase);
                float split=step(.23f,.015f,fabsf(sinf(strike*1.83f+phase)));
                float end=step(.37f,0,std::min(u,1-u));
                float cut=step(1.27f,.22f,a);
                float d=.797f+v*(width-.81f-.63f*end+.53f*noise(strike,phase));
                float z=z0-a-.47f*v*tilt+.059f*sinf(2*strike+2*v+phase);
                float run=v+.132f*noise(strike*.968f,phase)+.046f*split;
                float chip=.09f*noise(8.9f*strike,14.3f*v+phase);
                float y=high-drop+tilt*(a-t)+chip-.36f*split-.74f*end-.45f*v-
                    1.39f*step(.272f,.406f,run)-2.19f*step(.624f,.794f,run);
                if(k==4) {
                    y=std::min(y,83.41f-.525f*(z-summitRecess));
                    d=std::min(d,.797f+v*(1.98f+.34f*noise(strike*.68f,phase)));
                }
                float X=wall+side*d;
                float fall=std::max(.91f*end,step(.724f,1,v));
                y-=cut*(k==3?.64f:2.11f);
                if(k==5) y-=step(.22f,.83f,v)*(.83f+1.41f*split);
                y=mix(y,std::min(y,ground(X,z)-.19f),
                      std::max(sq(fall),step(.81f,.02f,a)));
                // Cross faults continue into the deep outer lip of
                // each seat. Where the fall steepens, split the heel
                // into inclined knuckles and open a secondary crack.
                float rake=y-.36f*z+.22f*X;
                float rift=z+.44f*y-.28f*X;
                float wear=fbm(2.9f*rift,2.3f*rake,3);
                float joint=fabsf(sinf(2.89f*rift+.29f*wear+phase));
                float bed=fabsf(sinf(4.21f*rake+.48f*noise(rift,rake)));
                float lip=.143f*noise(rift*1.43f,rake*1.809f)+.081f*wear-
                          .183f*step(.41f,.024f,joint)-.102f*step(.319f,.071f,bed);
                X+=side*step(.18f,.71f,v)*lip;
                z+=step(.06f,.44f,v)*(.134f*wear+.48f*lip);
                y+=.085f*wear-.119f*step(.285f,.014f,joint);
                p[i][j]={X,y,z};
            }
            Mesh m;
            auto face=[&](V3 a,V3 b,V3 c,V3 d){
                auto col=tint(V3(.916f,.889f,.816f)*(.951f+.131f*noise(a.z*3,a.x-a.y)));
                if(side>0) m.quad(a,b,c,d,CRAG,col);
                else m.quad(d,c,b,a,CRAG,col);
            };
            auto toe=[&](V3 a) {
                a.y=std::min(a.y-1,ground(a.x,a.z)-.872f);
                return a;
            };
            // Work each broken end in inclined bands down to the
            // receiving bank. Both sides use the same corner samples.
            auto endgrain=[&](V3 a,V3 b) {
                auto edge=[&](V3 top,V3 bottom,float t) {
                    V3 q=mix(top,bottom,t);
                    float r=q.y+.413f*q.z+.193f*q.x;
                    float split=step(.32f,.013f,fabsf(noise(.84f*r,.76f*q.z)));
                    float face=noise(.37f*q.z+.23f*r,.43f*r);
                    float shed=.153f*face+.147f*noise(1.47f*r,2.83f*q.z)-
                               .294f*split+.035f*noise(6.1f*r,4.57f*q.z);
                    float run=sinf(t*PI)*step(.811f,1.63f,fabsf(top.x-wall));
                    q.x+=side*shed*run;
                    q.z+=run*(.133f*face+.29f*shed);
                    return q;
                };
                V3 v=a,w=b,low=toe(a),high=toe(b);
                for(int t=1;t<=28;t++) {
                    V3 d=edge(a,low,t/28.f),c=edge(b,high,t/28.f);
                    face(v,w,c,d);
                    v=d;w=c;
                }
            };
            for(int i=0;i<n;i++)for(int j=0;j<h;j++){
                auto a=p[i][j],b=p[i][j+1],c=p[i+1][j+1],d=p[i+1][j];
                face(a,b,c,d);
                face(toe(d),toe(c),toe(b),toe(a));
                if(!i) endgrain(b,a);
                if(!j) face(a,d,toe(d),toe(a));
                if(i==n-1) endgrain(d,c);
                if(j==h-1) endgrain(c,b);
            }
            rocks.scene.place(rocks.scene.addMesh("terrain.spur",worn(std::move(m),.87f,true)));
            t+=len;
        }
    }
}

// Trace the exposed edges of faulted beds around the two promontories
// below the court. Follow a bed from west to south across the turn.
// A heightfield leaves the front lip missing on a steep bank. Seat it
// at the first crossing with the actual triangle, one core per station.
void collar(const Rocks& rocks) {
    Rng g(rootSeed+9866);
    for(int wall=0;wall<3;wall++) {
        bool west=wall==0;
        float low=west?-100:wall==1?11:63,high=west?-36:wall==1?39:151;
        auto sample=[&](float u,float v) {
            float x=west?1+v:u,z=west?u:-24-v;
            return V3{x,ground(x,z),z};
        };
        for(float u=low;u<high;u+=g.range(.61f,1.42f)) {
            float run=west?u+71:u-66;
            float dip=.117f*run+1.67f*noise(.094f*u,.31f*wall);
            float bend=fbm(.171f*u,wall+.331f,3);
            float shadow=step(.15f,.013f,fabsf(noise(.096f*run,.15f*wall)));
            V3 a=sample(u,0);
            for(float v=1;v<=32;v+=1) {
                V3 b=sample(u,v);
                float dist=b.y-a.y;
                if(dist>.56f) for(float bed=floorf((a.y+dip)/2.86f)+1;bed*2.86f-dip<=b.y;bed++) {
                    float y=bed*2.86f-dip;
                    if(y<27 || y>81.9f) continue;
                    float vein=noise(.19f*run+.084f*bed,.16f*bed+.49f*wall);
                    float tongue=step(-.55f,.38f,vein-.41f*shadow+.26f*bend);
                    if(g.chance(.54f-.49f*tongue)) continue;
                    float q=v-1+(y-a.y)/dist;
                    V3 p=sample(u,q);
                    float width=g.range(.584f,1.38f)*(.61f+1.19f*tongue);
                    float rise=width*g.range(.56f,1.33f);
                    float reach=width*g.range(.55f,1.27f);
                    float pitch=.21f+.59f*vein+.16f*bend;
                    float yaw=(west?-PI*.5f:0)+.31f*noise(.29f*u,.11f*bed);
                    Affine base=translate(p)*rotY(yaw)*rotZ(-pitch)*rotX(.23f*vein);
                    base.p.y-=.28f*rise;
                    float cap=83.53f;
                    if(p.x>51 && p.x<108) cap-=.53f*std::max(0.f,p.z-summitRecess+3*width);
                    if(base.p.y+2.61f*width>cap) continue;
                    auto stone=[&](V3 c,V3 sizes,float tilt){
                        auto frame=base*translate(c)*rotY(tilt)*scale(sizes);
                        float floor=ground(frame.p.x,frame.p.z);
                        if(floor+sizes.y*.81f<frame.p.y) return;
                        frame.p.y=std::min(frame.p.y,floor-.131f*sizes.y);
                        V3 color=mix(V3(.798f,.731f,.656f),V3(.978f,.949f,.916f),tongue);
                        rocks.set(rocks.joints[g.index(32)],frame,CRAG,tint(color*g.range(.86f,.99f)),
                                  "terrain.spur.beds");
                    };
                    stone({}, {width,rise,reach},0);
                    stone({.379f*width,-.681f*rise,.51f*reach},
                          {.713f*width,.68f*rise,.773f*reach},.36f*vein);
                    if(vein>0) stone({-.64f*width,.29f*rise,.31f*reach},
                                    {.561f*width,.79f*rise,.821f*reach},-.63f*pitch);
                }
                a=b;
            }
        }
    }
}

void cliffs(const Rocks& rocks) {
    collar(rocks);
    stairLedges(rocks);
    rootSoil(rocks,62.6177f,-42.6618f,1.648f,"terrain.spur");
    rootSoil(rocks,-224.29f,-116.88f,1.331f,"terrain.hills");
    rootSoil(rocks,-237.55f,-98.05f,.961f,"terrain.hills");
    Rng rng(rootSeed+1507);
    Rng joint(rootSeed+5903);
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
        if(x+bound.x>55 && x-bound.x<104 && z+bound.z>summitRecess)
            cap=std::min(cap,83.48f-.525f*(z+bound.z-summitRecess));
        if(y+bound.y*.44f>cap || d+std::max(bound.x,bound.z)>23) continue;
        pose.p={x,std::min(cap-bound.y,y-.03f*b),z};
        Mat material=rng.chance(.063f)?LIMESTONE:CRAG;
        if(a>.91f && b>1.15f) {
            rocks.scarp(joint,pose.p,a,b,c,.18f+.51f*q,material);
            // Keep the sample sequence on adjoining contacts unchanged.
            rng.index(32); rng.unit(); rng.unit();
        } else rocks.lay(rng,"terrain.spur.beds",pose,material);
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
    // Strata along the outer curtain survive in long ledges, with a
    // short fractured lip and loose splinters eroded out below each.
    Rng edge(rootSeed+37865);
    auto arris=[&](V3 origin,float angle,float length) {
        V3 u{cosf(angle),0,-sinf(angle)},v{sinf(angle),0,cosf(angle)};
        for(int j=0;j<5;j++) {
            for(float s=.16f;s<length;) {
                float a=edge.range(.28f,1.25f)*(.78f+.48f*j);
                float depth=a*edge.range(.36f,.82f);
                float offset=.39f+.39f*j+.227f*j*j+.5f*noise(s*.29f,j*.28f);
                V3 p=origin+u*s+v*std::max(.19f,offset);
                float strike=angle+.57f*noise(.27f*s,.156f*j)+edge.range(-.23f,.22f);
                float rise=a*edge.range(.31f,1.12f);
                rocks.crest(edge,p.x,p.z,a,rise,depth,strike);
                if(edge.chance(.77f)) {
                    V3 q=p+v*(.58f*depth)+u*edge.range(-a,a);
                    rocks.crest(edge,q.x,q.z,.51f*a,.57f*rise,.65f*depth,strike+.27f);
                }
                s+=a*edge.range(.64f,1.54f);
            }
        }
    };
    arris({104,0,-48},0,36);
    arris({22,0,-48},0,16);
    arris({140,0,-48},PI*.5f,78);
    arris({140,0,-126},PI,118);
    arris({22,0,-126},-PI*.5f,78);
    // Displaced strata run along the southerly fault at the foot of
    // the inset wall. Smaller beds carry the chips into the deep cut.
    Rng bank(rootSeed+2293);
    for(int k=0;summitRecess+k*.627f<-49.5f;k++) for(float x=55.81f;x<104;) {
        float f=.51f+k*.627f+.59f*noise(x*.46f,k)+.23f*bank.range(-1,1);
        float z=summitRecess+f;
        float u=x+.498f*f+.54f*noise(.29f*x,.19f*f);
        float cut=step(.277f,.06f,fabsf(noise(.213f*u,.114f*f)-.121f));
        float strike=noise(.124f*u,.154f*z);
        float yaw=.092f+1.19f*strike+bank.range(-.37f,.39f);
        float mass=step(-.64f,.41f,fbm(.133f*u,.125f*f));
        float r=(k==0?bank.range(.21f,.93f):bank.range(.68f,2.54f))*(.56f+.93f*mass);
        if(x<59 && z>-51) {x+=.43f;continue;}
        if(bank.chance(.83f*cut)) {x+=.65f*r;continue;}
        float rise=r*bank.range(.27f,1.08f);
        float depth=r*bank.range(.21f,.86f);
        rocks.exposed(bank,x,z,r,depth,rise,yaw);
        if(bank.chance(.58f+.25f*strike)) {
            float s=bank.range(.15f,.691f)*r;
            float dx=bank.range(-.68f,.71f)*r;
            rocks.exposed(bank,x+dx,z+.61f*depth,s,.61f*s,.76f*s,yaw-.39f);
        }
        x+=bank.range(.62f,1.44f)*r;
    }
    // The same bedrock survives down both cheeks of the stepped core.
    // Cap the buried buttress against the market ray and keep every
    // shelf outside the entire twenty-metre width of the stair.
    for(int sign:{-1,1}) for(int i=0;i<755;i++) {
        float z=rng.range(-47.6f,10.f);
        float flank=(sign<0?38.f:58.f),d=.41f+3.52f*sq(rng.unit());
        float x=flank+d*sign;
        float a=rng.range(.32f,.64f)*d,b=(.35f+d)*rng.range(.47f,1.42f);
        float c=rng.range(.61f,1.81f)*a;
        b=std::min(b,2.71f*std::min(a,c));
        float cap=sign<0?83.37f:83.39f-.528f*(z-summitRecess+1.64f*c);
        float y=std::min(ground(x,z)-.09f*b,cap-1.38f*b);
        Affine pose{{a,-.14f*a,0},{0,b,0},{0,.18f*c,c},{x,y,z}};
        rocks.place(rng,"terrain.spur.beds",pose,false);
    }
    // Scars and surviving ribs beneath the return. One end of each
    // short bed is caught in the remaining rock beyond X 104. Keep the
    // crest below the same sightline as the long southerly cut.
    for(int i=0;i<271;i++) {
        float z=rng.range(summitRecess+1.1f,-46.f),d=rng.range(.21f,1.98f),x=104-d;
        float a=(d+.44f)*rng.range(.73f,1.11f);
        float b=rng.range(.41f,1.84f),c=rng.range(.21f,1.43f);
        float cap=83.59f-.518f*(z-summitRecess+1.42f*c);
        float y=std::min(ground(x,z)+.22f*b,cap-1.22f*b-.36f*a);
        Affine pose{{a,.16f*a,0},{0,b,0},{0,-.112f*c,c},{x,y,z}};
        rocks.place(rng,"terrain.spur.beds",pose,false);
    }
    // A section through the stair cut can be taller than its width.
    // Root smaller beds directly in the exposed face at each change
    // of level, including the narrow shelf above the eastern shade.
    Rng flank(rootSeed+39036);
    constexpr auto bedName="terrain.spur.beds";
    for(float side:{1.f,-1.f}) {
        for(float z=-44;z<-21;z+=flank.range(.213f,.476f)) {
            float d=.78f;
            float y=ground(48+side*(10+d),z);
            for(;d<3.72f;d+=.223f) {
                float x=48+side*(10+d+.223f);
                float end=ground(x,z);
                if(end>y+.26f) for(float h=y;h<end;h+=flank.range(.46f,1.52f)) {
                    float t=(h-y)/(end-y);
                    float root=x-side*.223f*(1-t);
                    float axis=z+.39f*h;
                    float grain=noise(.53f*axis,.61f*h);
                    float depth=std::min(.58f*(d-.623f),flank.range(.246f,.73f)+.19f*grain);
                    if(depth<.082f) continue;
                    float width=flank.range(.244f,1.037f);
                    float rise=flank.range(.47f,1.154f);
                    float cap=side<0?83.67f:83.39f-.528f*(z-summitRecess+1.92f*width);
                    if(h+1.53f*rise+.48f*width>cap) continue;
                    float yaw=flank.range(-.13f,.11f)+.17f*grain;
                    Affine where=translate({root,h,z})*rotY(yaw)*rotX(.28f+.311f*grain);
                    rocks.place(flank,bedName,where*scale({depth,rise,width}),false);
                    auto endgrain=where*translate({-side*.51f*depth,-.44f*rise,.51f*width});
                    rocks.place(flank,bedName,endgrain*rotX(.31f)*scale({.643f*depth,.497f*rise,.66f*width}),false);
                }
                y=end;
            }
        }
    }
    // Short oblique ribs exposed by dressing back the upper shoulder.
    // Give the projected ashlar a full step clear above the cut. The
    // last half metre of each angled rib dies into the bank.
    for(float side:{-1.f,1.f}) {
        Rng ribs(rootSeed+(side<0?31014:31016));
        for(int i=0;i<1163;i++) {
            float d=ribs.range(1.02f,3.84f);
            float z=ribs.range(-44.7f,-29.36f);
            float x=48+side*(10+d);
            float grain=noise(d*.816f-.427f*z,.418f*z);
            float v=.65f+.39f*grain;
            float radius=v*ribs.range(.39f,1.21f);
            float rise=radius*ribs.range(.46f,1.53f);
            float depth=radius*ribs.range(.53f,.91f);
            V3 bed;
            float y=bearing(x,z,&bed);
            if(y<44 || y>81 || length2(bed)<1.36f) continue;
            float yaw=atan2f(bed.x,bed.z)+.57f*grain;
            float c=summitRecess;
            float cap=side<0?83.41f:83.66f-.516f*(z-c+1.7f*radius);
            float bottom=std::min(y-.27f*rise,cap-1.47f*rise-.51f*radius);
            if(y-bottom>1.81f*rise) continue;
            auto pose=translate({x,bottom,z})*rotY(yaw)*rotX(.39f+grain*.281f)*
                      rotZ(.28f+.31f*grain)*scale({radius,rise,depth});
            rocks.place(ribs,bedName,pose,false);
        }
    }
    // Short ribs beneath the east return die away entirely before the
    // three protected sections beside the stair and inset. The western edge
    // of even the longest stone remains east of X 102, beyond the ray.
    for(int i=0;i<178;i++) {
        float z=rng.range(summitRecess+2.22f,-48.18f);
        float c=std::min({rng.range(.24f,1.35f),z-summitRecess-2.03f,-48.03f-z});
        float y=rng.range(ground(104,z),83.32f);
        float b=std::min(rng.range(.41f,1.81f),83.69f-y-.15f*c);
        if(b<.18f || c<.18f) continue;
        float a=rng.range(.31f,1.44f)*(.54f+.46f*step(83.61f,78,y));
        Affine cut{{a,0,0},{.17f*a,b,0},{.09f*a,-.15f*c,c},{104.05f,y,z}};
        rocks.lay(rng,"terrain.spur.beds",cut);
    }
    // The outside corner fans out into broken, tilted beds. The first
    // stones have their tails in the cut. Small, lower stones taper off
    // on the newly exposed grade below the east curtain.
    Rng buttress(rootSeed+6724);
    for(int i=0;i<92;i++) {
        float y=buttress.range(73,83.32f),u=step(83,75,y);
        float a=buttress.range(.25f,.91f)*(.63f+.68f*u);
        float b=std::min(buttress.range(.38f,1.42f),(83.64f-y)*.7f);
        float c=a*buttress.range(.81f,1.41f);
        float x=104+buttress.range(.18f,.87f)*a;
        float z=-48+buttress.range(-1.43f,.31f)*c;
        Affine cut{{a,0,0},{-.21f*b,b,.12f*b},{-.14f*c,0,c},{x,y,z}};
        rocks.lay(buttress,"terrain.spur.beds",cut);
    }
    for(int j=0;j<17;j++) for(int i=0;i<33;i++) {
        float z=edge.range(-49.6f,-39.4f);
        float x=104+step(-48,-40,z)*(j*.427f)+edge.range(-.57f,.73f);
        float a=edge.range(.33f,1.23f),b=edge.range(.61f,1.66f);
        float c=a*edge.range(.53f,1.31f);
        float h=ground(x,z);
        float y=std::min(h+edge.range(-.37f,.17f)*b,83.47f-b*1.42f);
        if(y+b<h-.29f) continue;
        Affine cut{{a,.27f*a,0},{.22f*b,b,-.12f*b},{-.14f*c,-.33f*c,c},{x,y,z}};
        rocks.lay(edge,"terrain.spur.beds",cut);
    }
    // Follow the vertical flanks down from the southeast corner. In
    // the lee of the cut the bank turns from west to south in 4 m.
    // Alternate thin capstones with the ends of wider, inclined beds.
    for(int i=0;i<229;i++) {
        float z=buttress.range(-48,-43);
        float spread=.21f+step(-48,-43,z)*(6.39f+2.71f*noise(104.8f*.29f,z*.204f));
        float x=104+spread*buttress.range(.11f,.93f);
        float h=ground(x,z);
        float a=buttress.range(.26f,.94f),b=buttress.range(.19f,.89f);
        float c=a*buttress.range(.87f,1.61f);
        float slope=buttress.range(-.24f,.12f);
        float y=std::min(h-.13f*b,83.54f-1.5f*b-.47f*a);
        if(y+b<h-.61f) continue;
        Affine cut{{a,slope*a,.29f*a},{-.21f*b,b,.14f*b},{.32f*c,0,c},{x,y,z}};
        rocks.place(buttress,"terrain.spur.beds",cut,false);
    }
    // Fallen beds break first on the steep toe, then sort into aligned
    // plate fragments farther down the fans. Hang no scree on the face.
    Rng grit(rootSeed+8334);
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
            if(j%3==0) rocks.grit(grit,"terrain.spur.talus",X,Z+.31f*r,
                                 grit.range(.181f,.553f),yaw);
        }
    }
    // Dense debris is retained where a channel crosses a bench. Fan
    // lengths decrease as the talus reaches the inhabited grade.
    for(int i=0;i<6400;i++) {
        float x=grit.range(2,162),z=grit.range(-56,-25);
        float d=cragDistance(x,z);
        if(d<14.45f || d>22.99f || box(x,z,38,-48,58,26)<1.39f) continue;
        float toe=step(14,22,d);
        float r=grit.range(.23f,.79f)*(1.136f-.317f*toe);
        rocks.grit(grit,"terrain.spur.talus",x,z,r,grit.range(-.54f,.66f));
        if(grit.chance(.49f)) rocks.loose(grit,"terrain.spur.talus",x,z,r*(1.03f-.76f*toe));
    }
    // The foot of each chute gathers a keel of coarse blocks. Smaller
    // particles sort into two lateral bars and a low apron of fines.
    // Allow the tongues to run past the steep weathering zone.
    Rng slide(rootSeed+8071);
    for(float centre:{12.8f,20.4f,25.7f,32.3f,114.3f,124.5f,130.9f,142.6f,148.6f}) {
        float nose=-29.4f-.032f*sq(std::max(0.f,fabsf(centre-81)-59));
        float run=slide.range(5.36f,7.13f);
        float turn=slide.range(-1.35f,1.76f);
        float width=slide.range(1.33f,2.73f);
        constexpr const char* talus="terrain.spur.talus";
        for(int j=0;j<396;j++) {
            float t=slide.unit();
            float s=slide.range(-1,1);
            float w=width*(.27f+.83f*t);
            float x=centre+t*turn+w*s+.21f*sinf(9*t);
            float z=nose+t*run-.54f*s*s;
            V3 bed;
            bearing(x,z,&bed);
            if(length2(bed)>3.04f) continue;
            float axis=.26f*turn+slide.range(-.37f,.38f);
            float coarse=step(.93f,.028f,t)*step(1,.16f,fabsf(s));
            float r=.037f+(.177f+.863f*coarse)*sq(slide.unit());
            if(j<45 && coarse>.26f) {
                r=slide.range(.37f,.81f)*(.61f+.68f*coarse);
                rocks.bed(slide,talus,x,z,{r,r*slide.range(.63f,1.06f),r*.88f},
                          axis,false,CRAG,.19f);
            } else if(j%3==0 || t>.85f) {
                rocks.grit(slide,talus,x,z,.11f+.73f*r,axis);
            } else {
                V3 hue=mix(V3(.823f,.769f,.631f),V3(.96f,.913f,.832f),slide.unit());
                rocks.fragment(slide,talus,x,z,r,slide.range(.43f,.91f),axis,hue,.124f,.09f);
            }
        }
    }
}

// Exposed capes carry beds right through the beach. The thin dark foot
// band and a fan of smaller submerged fragments trace the waterline.
void shoreline(const Rocks& rocks) {
    Rng rng(rootSeed+3561);
    Rng split(rootSeed+53991);
    Rng rise(rootSeed+237517);
    Rng talus(rootSeed+81134);
    Rng tie(rootSeed+100453);
    struct Reach {float west,east,north,south; int count;};
    constexpr Reach reaches[]={{-782,-219,95,326,2200},{219,751,90,346,2200},
          {-1045,-466,1480,1920,2300},{-51,995,2030,2631,3800},
          {-2101,-782,168,1356,1800}};
    constexpr const char* shelf[]={"terrain.headlands.beds","terrain.headlands.beds",
        "terrain.west-island.beds","terrain.east-island.beds","terrain.headlands.beds"};
    for(int k=0;k<5;k++) {
        auto r=reaches[k];
        // Tilted strata reveal their thickness on the windward cliff.
        // Follow each bed across intact ground between the gullies.
        // Exposed pieces are keyed into the sampled face at their heel,
        // including the close foreground headland west of the berth.
        for(int i=0,attempts=k==4?8300:(k==3?6400:3500);i<attempts;i++) {
            float x=rise.range(r.west,r.east),z=rise.range(r.north,r.south);
            V3 up;
            float h=bearing(x,z,&up);
            if(h<1.46f || (k<2 && z<135)) continue;
            float dip=hypotf(up.x,up.z);
            float lift=noise(.021f*x,.027f*z);
            float u=(k==2?x-.32f*z:(k==4?.79f*z+.32f*x:x+.31f*z));
            float band=(h+.211f*u+.081f*z)/(k==4?24.7f:11.76f)+.34f*lift;
            float split=fabsf(band-roundf(band));
            float stripe=step(.41f,.09f,split);
            float broken=step(-.54f,.27f,fbm(.064f*x,.049f*z,3));
            float mass=.11f+.78f*stripe+.33f*lift+.14f*broken;
            // A buried tie bed bridges the soft slopes where isolated
            // harder blocks would otherwise be left standing alone.
            // Two unequal tongues run into the slope on either side of
            // the joint. Keep the low tide table and the road clear.
            if(h>4.8f && h<119 && stripe>.57f && dip>.129f && dip<1.51f &&
               (k>=2 || z>163) && tie.chance(.42f+.46f*broken)) {
                float size=tie.range(2.7f,6.4f)*(k==4?1.84f:(k==2?.96f:1.32f));
                float axis=atan2f(up.x,up.z)+lift*.28f;
                float rake=.52f+tie.range(-.226f,.17f);
                for(int m=-1;m<=1;m++) {
                    float a=size*(m?tie.range(.41f,.87f):1.37f);
                    float b=a*tie.range(.243f,.378f);
                    float X=x+size*m*(1.04f*cosf(axis)+rake*sinf(axis));
                    float Z=z+size*m*(rake*cosf(axis)-1.04f*sinf(axis));
                    if(ground(X,Z)<std::max(3.f,.87f*a)) continue;
                    rocks.bed(tie,shelf[k],X,Z,{a,b,.677f*a},axis+.192f*m,
                              false,CRAG,m?.17f:.39f,true);
                }
            }
            if(dip<.181f || mass<.31f || !rise.chance(mass*step(.13f,.63f,dip))) continue;
            float radius=rise.range(2.11f,5.21f)*(.77f+.56f*stripe);
            if(k==4) radius*=1.87f;
            if(k<2) radius*=.739f;
            radius=std::min(radius,h*.974f);
            float yaw=atan2f(up.x,up.z)+.43f*lift;
            float fall=rise.range(-.13f,.38f)+.15f*lift;
            float tilt=(k==2?.32f:(k==3?-.18f:.27f))+.26f*lift;
            float thick=radius*(k==2?.72f:(k==3?.51f:.58f));
            Affine base=translate({x,h-.29f*thick,z})*rotY(yaw)*rotX(fall)*rotZ(tilt);
            for(int j=-2;j<=2;j++) {
                float a=radius*(j?rise.range(.38f,.74f):1);
                float depth=rise.range(.49f,.89f)*a;
                float b=thick*rise.range(.67f,1.27f)*(a/radius);
                float along=j*radius*.91f;
                V3 centre=point(base,{along,0,0});
                float y=ground(centre.x,centre.z);
                if(y<.55f*a || fabsf(y-centre.y)>b*1.36f) continue;
                Affine ledge=base*translate({along,0,0})*rotY(rise.range(-.34f,.23f));
                ledge.p.y=y-(k==4?.723f:.38f)*b;
                rocks.place(rise,shelf[k],ledge*scale({a,b,depth}),false,CRAG,true);
                if(k==4 && a>2.31f) {
                    // Below the outer cape the projection of a single
                    // bed can exceed the run of the slope. Carry a
                    // thicker fractured butt to its lower lip.
                    V3 q=point(ledge,{a*.27f*lift,0,depth*.58f});
                    float bed=ground(q.x,q.z);
                    float h=std::max(b*.98f,(ledge.p.y-bed)*1.44f);
                    h=std::min(h,2.25f*a);
                    auto support=translate({q.x,bed-.11f*h,q.z})*
                        rotY(yaw-.247f)*rotZ(tilt*.61f);
                    rocks.place(tie,shelf[k],support*scale({.71f*a,h,.91f*depth}),false,CRAG,true);
                }
                if(!j || rise.chance(.51f)) {
                    float side=rise.chance(.52f)?1:-1;
                    auto leaf=ledge*translate({side*.38f*a,-.51f*b,.559f*depth})*
                        rotY(.312f*side)*rotZ(.171f*side);
                    if(k==4) leaf.p.y=std::min(leaf.p.y,ground(leaf.p.x,leaf.p.z)-.19f*b);
                    rocks.place(rise,shelf[k],leaf*scale({a*.61f,b*.84f,depth*.649f}),false,CRAG,true);
                }
            }
        }
        for(int i=0;i<r.count;i++) {
            float x=rng.range(r.west,r.east),z=rng.range(r.north,r.south);
            float y=ground(x,z);
            if(y<-3 || (y>7 && rng.chance(.64f))) continue;
            float a=.97f+sq(rng.unit())*6.52f;
            float yaw=(k==2?.21f:(k==3?-.37f:.51f))+.44f*noise(x*.033f,z*.041f);
            // Partly buried ledges follow a shared strike. The highest
            // one retains the overhang. Thinner slivers emerge alongside.
            for(int j=-1;j<=1;j++) {
                float u=a*.97f*j,v=a*rng.range(-.21f,.24f);
                float X=x+cosf(yaw)*u+sinf(yaw)*v,Z=z-sinf(yaw)*u+cosf(yaw)*v;
                float r=j?a*rng.range(.47f,.89f):a;
                float t=r*rng.range(.374f,.647f)*(k==2?1.39f:(k==3?.924f:1.f));
                rocks.bed(rng,shelf[k],X,Z,{r,t,r*rng.range(.37f,.72f)},yaw+rng.range(-.18f,.17f),
                          false,y+.76f*t<.15f?WET_ROCK:CRAG,j?.397f:.22f,true);
                // Fracture fines progressively bury the edges of the
                // exposed shelf where it rises out of the hillside.
                if(j==0 && rng.chance(.74f)) for(int m=0;m<7;m++) {
                    float side=m<4?1.f:-1.f;
                    float u=rng.range(-1.03f,1.18f)*r,v=rng.range(.38f,.91f)*r*side;
                    float b=.074f+sq(rng.unit())*.273f*r;
                    rocks.bed(rng,shelf[k],X+u*cosf(yaw)+v*sinf(yaw),Z-u*sinf(yaw)+v*cosf(yaw),
                              {b,b*.57f,b*.73f},yaw+rng.range(-.24f,.32f),true,CRAG,.179f,true);
                }
            }
        }
        // Thin collapsed beds along each coast. Trace the actual
        // waterline, not a fixed radius or a segment of the plan.
        int steps=k<2?220:(k==2?720:(k==4?413:1210));
        for(int i=0;i<steps;i++) {
            float u=(i+rng.unit())/steps;
            V3 o{mix(r.west,r.east,u),0,104},dir{0,0,1};
            if(k==2 || k==3) {
                o=(k==2)?V3{-760,0,1700}:V3{470,0,2350};
                dir={cosf(TAU*u),0,sinf(TAU*u)};
            }
            float lo=0,hi=(k==2 || k==3)?661:(o.x<-495?1275:300);
            for(int j=0;j<11;j++) {
                float d=(lo+hi)*.5f;
                V3 p=o+dir*d;
                if(site(p.x,p.z)>0) lo=d;
                else hi=d;
            }
            V3 p=o+dir*lo;
            float a=rng.range(.82f,3.6f)*(.89f+.623f*noise(.076f*p.x,.061f*p.z));
            V3 n;
            bearing(p.x,p.z,&n);
            if(n.x*n.x+n.z*n.z>.071f) dir=normalize(V3{n.x,0,n.z});
            float yaw=atan2f(dir.x,dir.z)+rng.range(-.256f,.27f);
            float swell=.53f+.47f*noise(p.x*.062f,p.z*.098f);
            // Small upper ribs grow in from above the wash. Sloughed
            // fines collect along the contact and spill around the toe.
            V3 across{dir.z,0,-dir.x};
            // A long bed with a submerged nose. Vary strike, exposure
            // and drop coherently along the same stretch of shore.
            float run=noise(.048f*p.x+.016f*p.z,.029f*p.z);
            float fold=noise(.019f*p.x-.031f*p.z,.009f*p.z);
            float pocket=noise(.077f*p.x+.047f*p.z,.073f*p.z);
            if((k==2 && p.z>1700) || k==3) {
                // Erosion strips soft rock away in long unbroken
                // coves. The next tongue splits along a transverse
                // fault and projects far below the ebb line.
                a*=.31f+1.14f*step(-.41f,.47f,pocket+.39f*fold);
                if(pocket<-.46f) continue;
            }
            float bearing=yaw+(k==2?.372f:(k==3?-.416f:.186f))+.36f*fold;
            if(run>-.19f && a>.761f) {
                for(int j=-1;j<=1;j++) {
                    float scale=a*(1.66f+run)*(j?talus.range(.344f,.768f):1.f);
                    V3 q=p+across*(a*j*1.49f)+dir*(a*(.549f+.371f*fold));
                    float y=ground(q.x,q.z);
                    if(y< -3.91f || y>7.6f) continue;
                    float b=scale*(.238f+.159f*fold+.128f*swell);
                    float w=scale*(.546f+.117f*run);
                    float dip=k==2?.42f:(k==3?-.18f:.019f);
                    Affine frame=translate({q.x,y-.186f*b,q.z})*rotY(bearing)*rotZ(dip+.18f*run)*
                                 rotX(.091f+.203f*fold);
                    rocks.place(talus,shelf[k],frame*polis::scale({scale,b,w}),false,
                                y<-.12f?WET_ROCK:CRAG,true);
                }
            }
            // Individual slabs break into chips offshore. A finer,
            // denser bar lies across the joint at the foot of the bed.
            for(int i=0,count=5+talus.index(9);i<count;i++) {
                float u=talus.unit(),v=talus.range(-1,1);
                V3 q=p+dir*(a*(.861f+u*1.684f))+across*(v*a*(.382f+.73f*u));
                float y=ground(q.x,q.z);
                if(y< -4.29f || y>1.14f) continue;
                float r=a*(.052f+.298f*sq(talus.unit()))*(1-.671f*u);
                float depth=r*talus.range(.442f,.837f),h=r*talus.range(.293f,.741f);
                rocks.bed(talus,shelf[k],q.x,q.z,{r,h,depth},bearing+talus.range(-.57f,.49f),
                          true,i%3?WET_ROCK:CRAG,.281f,true);
            }
            for(int j=0;j<3;j++) {
                float radius=a*rise.range(.29f,.84f);
                V3 q=p-dir*(a*rise.range(.19f,1.77f))+across*(a*rise.range(-1,1));
                float h=ground(q.x,q.z);
                if(h<-.6f || h>8) continue;
                float w=rise.range(.67f,1.03f);
                rocks.bed(rise,shelf[k],q.x,q.z,{radius,radius*w,.74f*radius},
                          yaw+.29f*noise(q.x*.18f,q.z*.26f),false,CRAG,.291f,true);
                for(int l=0;l<4;l++) {
                    V3 t=q+dir*rise.range(.51f,1.53f)*radius+across*rise.range(-radius,radius);
                    float b=radius*rise.range(.074f,.414f);
                    rocks.bed(rise,shelf[k],t.x,t.z,{b,b*rise.range(.46f,.74f),.78f*b},
                              yaw+rise.range(-.71f,.62f),true,CRAG,.188f,true);
                }
            }
            if(swell>.371f || (k==3 && swell>.21f)) {
                // The soft band washes out beneath a cap. An inclined
                // lower bed remains embedded through the wet zone. Keep
                // the same bearing on either side of the split above it.
                float r=a*(.69f+.41f*swell);
                float height=r*(k==2?1.26f:(k==3?.867f:.983f));
                float taper=.97f+.21f*noise(.47f*p.z,.36f*p.x);
                float rake=.177f+.316f*noise(p.x*.17f,p.z*.14f);
                Affine ledge=translate({p.x,ground(p.x,p.z)-.09f*height,p.z})*
                             rotY(yaw)*rotZ(rake)*rotX(k==2?-.18f:.119f);
                rocks.place(split,shelf[k],ledge*scale({r*1.23f,.83f*height,.62f*r}),false,CRAG,true);
                if(k==3) {
                    // Long dipping benches of shell limestone persist on
                    // the low coast beneath the harder red-weathered cap.
                    rocks.place(split,shelf[k],ledge*translate({0,.073f*height,.56f*r})*
                           scale({1.26f*r,.57f*height,.719f*r}),false,LIMESTONE,true);
                }
                for(float side:{-1.f,1.f}) {
                    float mass=step(-.48f,.42f,side*pocket+.28f*fold);
                    float h=height*split.range(.334f,.676f)*(.63f+.54f*mass);
                    Affine cap=ledge*translate({r*side*(.34f+.18f*mass),.31f*height+h*.28f,.033f*r})*
                               rotY(split.range(-.29f,.326f))*rotX(.37f*run)*
                               scale({r*(.436f+.319f*mass),h,.74f*r*taper});
                    rocks.place(split,shelf[k],cap,false,CRAG,true);
                    // Detached nose of the same limestone wedge. The
                    // loose pieces follow the toe down into the inlet.
                    for(int small=0;small<2;small++) {
                        float b=r*(small?.139f:.323f);
                        V3 q=point(ledge,{side*.54f*r,0,(.76f+.36f*small)*r});
                        rocks.bed(split,shelf[k],q.x,q.z,{b,b*.816f,b*.79f},
                              yaw+split.range(-.43f,.37f),false,ground(q.x,q.z)<0?WET_ROCK:CRAG,.156f,true);
                    }
                }
            }
            int chips=5+rng.index(9);
            for(int j=0;j<chips;j++) {
                float u=j?rng.range(-1.28f,1.29f)*a:0;
                float v=j==0?-.04f*a:(j==1?.49f*a:rng.range(-.91f,1.41f)*a);
                float X=p.x+dir.z*u+dir.x*v,Z=p.z-dir.x*u+dir.z*v;
                float b=j==0?a:(j==1?.84f*a:.044f+a*sq(rng.unit())*.416f);
                float thickness=b*(j<2?rng.range(.39f,.93f):rng.range(.27f,.68f));
                rocks.bed(rng,shelf[k],X,Z,{b,thickness,b*rng.range(.33f,.814f)},
                          yaw+rng.range(-.32f,.32f),j>2,ground(X,Z)+.68f*thickness<.16f?WET_ROCK:CRAG,
                          j<2?.075f:.188f,true);
            }
            // Each prominent wave-cut ledge sheds smaller flakes on
            // the seaward side. Follow the bed through the wash with a
            // short detached ridge of angular, diminishing fragments.
            if(!split.chance(.64f+.21f*noise(p.x*.14f,p.z*.23f))) continue;
            float v=split.range(.44f,.95f)*a;
            float side=split.chance(.5f)?-1:1;
            float heading=split.range(-.56f,.74f);
            for(int j=0,n=split.index(5)+3;j<n;j++) {
                float f=float(j)/n;
                float b=a*split.range(.213f,.66f)*(1-.69f*f);
                float delta=v+.39f*f*a;
                float along=a*side*(.1f+1.36f*f)+.36f*b*split.range(-1,1);
                V3 q=p+dir*delta+V3{dir.z,0,-dir.x}*along;
                float h=ground(q.x,q.z);
                if(h< -1.37f || h>1.9f) continue;
                float bearing=yaw+heading+split.range(-.32f,.23f);
                rocks.bed(split,shelf[k],q.x,q.z,{b,b*split.range(.41f,.95f),b*.52f},
                          bearing,j>1,h<.2f?WET_ROCK:CRAG,.126f);
            }
        }
    }
    // On the steep, sheltered side of the west island the great joint
    // has only a few metres of run for a twenty metre rise. Trace the
    // cross sections inland from deep water. This catches the exposed
    // beds on that face even when they have little horizontal area.
    Rng cliff(rootSeed+51195);
    constexpr auto shelfWest="terrain.west-island.beds";
    for(float x=-951;x<-602;x+=cliff.range(1.37f,3.76f)) {
        float z=1523;
        float y=ground(x,z);
        float axis=.42f+.47f*noise(.033f*x,4.35f);
        for(;z<1710 && y<61;z+=1.63f) {
            float end=ground(x,z+1.63f);
            if(end>y+1.09f) for(float h=std::max(-1.f,y);h<end;h+=cliff.range(.67f,2.98f)) {
                float t=z+1.63f*(h-y)/(end-y);
                float v=noise(.111f*x-.043f*h,.164f*t);
                float dip=axis+.44f*v;
                float j=(h-.28f*x+.174f*t)/8.13f;
                float seam=step(.1f,.34f,fabsf(j-roundf(j)));
                // The same fault pinches through the lobe. Exposed
                // steps alternate between one butt and a crowd of small
                // joints where the weaker vein has been quarried out.
                float neck=noise(x*.044f,h*.05f);
                float mass=step(-.47f,.36f,neck);
                float a=cliff.range(1.73f,5.38f)*(.59f+.87f*seam)*(.611f+.81f*mass);
                float b=a*cliff.range(.389f,.941f),c=a*cliff.range(.411f,.692f);
                a*=1.13f+.29f*v+.49f*mass;
                float yaw=3.21f+.48f*v;
                Affine base=translate({x,h-.29f*b,t+.153f*c})*rotY(yaw)*rotZ(dip);
                rocks.place(cliff,shelfWest,base*scale({a,b,c}),false,CRAG,true);
                if(seam<.29f) continue;
                auto toe=base*translate({v*a,-.57f*b,.44f*c})*rotY(.23f+v*.21f);
                rocks.place(cliff,shelfWest,toe*scale({a*.78f,b*.62f,c*.81f}),false,CRAG,true);
            }
            y=end;
        }
    }
    // At the lower lip short broken beds grade down into rubble.
    // Cross-shore transects also catch re-entrant sheltered coves
    // missed by the open-water radial sections.
    Rng foreshore(rootSeed+22571);
    for(int k:{0,2,3}) {
        auto patch=reaches[k];
        for(float x=patch.west;x<patch.east;x+=foreshore.range(1.97f,4.12f)) {
            float z=patch.south,nearest=ground(x,z);
            while(nearest<0 && z>patch.north) {
                z-=1.7f;
                nearest=ground(x,z);
            }
            if(nearest<0) continue;
            float t=z;
            for(float d:{.85f,.425f,.2125f,.10625f}) if(ground(x,t+d)>0) t+=d;
            V3 normal;
            bearing(x,t,&normal);
            float yaw=atan2f(normal.x,normal.z);
            float r=foreshore.range(.83f,1.91f);
            float draw=fbm(x*.043f,t*.073f,3);
            if(draw<-.31f) continue;
            r*=.61f+step(-.17f,.53f,draw);
            float tilt=foreshore.range(-.15f,.26f)+(k==2?.19f:-.12f);
            float wave=noise(.131f*x,.091f*t);
            float rake=.18f+.42f*wave;
            for(int i=0;i<12;i++) {
                float offshore=i<5?foreshore.range(-.44f,1.08f):foreshore.range(-2.53f,1.86f);
                float across=foreshore.range(-1.47f,1.27f);
                float X=x+r*(across*cosf(yaw)+offshore*sinf(yaw));
                float Z=t+r*(offshore*cosf(yaw)-across*sinf(yaw));
                float h=ground(X,Z);
                if(h< -1.69f || h>3.21f) continue;
                float a=r*(i<3?foreshore.range(.42f,.92f):foreshore.range(.13f,.53f));
                float b=a*foreshore.range(.38f,.86f);
                auto p=translate({X,h-.21f*b,Z})*rotY(yaw+.34f*wave)*rotX(rake)*rotZ(tilt);
                rocks.place(foreshore,shelf[k],p*scale({a,b,.79f*a}),i>6,
                            h+.86f*b<.22f?WET_ROCK:CRAG,true);
            }
        }
    }
    // Below the east island the weak bed crops out almost horizontally.
    // Follow its own eroded edge instead of the radial sections across
    // the folds above. Windward slabs break off and rest in deep water.
    Rng apron(rootSeed+11492);
    constexpr const char* shelfEast="terrain.east-island.beds";
    for(float x=116;x<904;x+=apron.range(1.93f,4.71f)) {
        float z=2660;
        while(z>2240 && ground(x,z)<0) z-=4;
        if(z<=2240) continue;
        for(float w:{2.f,1.f,.5f,.25f,.125f})
            if(ground(x,z+w)>0) z+=w;
        float exposure=step(-.39f,.44f,noise(x*.046f,z*.059f));
        if(exposure<.13f) continue;
        float radius=apron.range(1.43f,3.94f)*(.57f+.89f*exposure);
        float yaw=.35f*noise(x*.023f,z*.042f)+apron.range(-.18f,.22f);
        float rise=std::max(.416f*radius,.52f+exposure*.781f);
        float cross=noise(x*.223f,z*.16f);
        Affine base=translate({x,-.17f*rise,z+.151f*radius})*rotY(yaw)*rotZ(-.087f+.39f*cross)*
            rotX(.104f+.286f*noise(x*.136f,z*.268f));
        rocks.place(apron,shelfEast,base*scale({radius*1.18f,rise,.973f*radius}),false,CRAG,true);
        for(int j=-1;j<=1;j++) {
            float u=j*radius*.66f,v=radius*apron.range(.03f,.77f);
            float r=radius*apron.range(.31f,.86f);
            Affine joint=base*translate({u,.393f*rise,v})*rotY(apron.range(-.53f,.48f))*
                rotZ(.42f*cross)*rotX(apron.range(-.43f,.35f));
            float elevation=ground(joint.p.x,joint.p.z);
            float tie=std::max(.79f*rise,.29f*r);
            if(elevation<joint.p.y-tie*.76f) {
                float lift=std::min(3.f,(joint.p.y-elevation)*.61f);
                if(lift<3) {
                    auto lower=joint*translate({0,-lift,-.145f*r});
                    rocks.place(apron,shelfEast,lower*scale({r*.94f,lift*1.33f,r}),false,CRAG,true);
                } else continue;
            }
            rocks.place(apron,shelfEast,joint*scale({r,tie,1.12f*r}),false,CRAG,true);
            for(int f=0;f<3;f++) {
                V3 p=point(joint,{r*apron.range(-.81f,.88f),0,r*apron.range(.86f,1.648f)});
                float a=r*apron.range(.207f,.64f);
                rocks.bed(apron,shelfEast,p.x,p.z,{a,.63f*a,.71f*a},
                          yaw+apron.range(-.46f,.33f),f==2,CRAG,.21f,true);
            }
        }
    }
    // Stone steps crop out in the deeper troughs at the mouth.
    // Sand covers the foot and continues between the ribs. The
    // shorter and thinner spalls make a tail in the flow direction.
    Rng scour(rootSeed+87011);
    constexpr auto rockbed="terrain.seabed.rubble";
    for(int i=0;i<1287;i++) {
        float x=scour.range(-127,127),z=scour.range(179,304);
        if(armDistance(x,z)<16 || (x<-78 && z<195)) continue;
        float lobe=fbm(.069f*x-.037f*z,.09f*z,3);
        float y=ground(x,z);
        if(lobe<.12f || y<-13.7f || (fabsf(x)<17 && z>249)) continue;
        float strike=.57f+.453f*noise(.062f*x,.041f*z);
        float radius=(.46f+sq(scour.unit())*2.461f)*(.73f+.54f*lobe);
        for(int j=0;j<9;j++) {
            float r=radius*(j?scour.range(.13f,.76f):1);
            float u=radius*scour.range(-1,1),v=radius*scour.range(-.73f,.55f);
            float X=x+u*cosf(strike)+v*sinf(strike);
            float Z=z-u*sinf(strike)+v*cosf(strike);
            float thick=r*scour.range(.27f,.76f);
            rocks.bed(scour,rockbed,X,Z,{r,thick,r*scour.range(.46f,.92f)},
                      strike+scour.range(-.34f,.5f),false,j>2?LIMESTONE:CRAG,.36f);
            if(j>4) continue;
            for(int k=1;k<=6;k++) {
                float s=r*scour.range(.057f,.31f)*(1-k*.13f);
                float p=X+r*scour.range(-.47f,.57f);
                float q=Z+r*(k*.27f+scour.range(-.41f,.33f));
                rocks.fragment(scour,rockbed,p,q,s,scour.range(.17f,.57f),strike+.42f*k,
                    V3(.81f,.741f,.587f)*scour.range(.75f,1.04f),.34f,.083f,LIMESTONE);
            }
        }
    }
    // Loose grit and fractured ballast in the high-water scar under
    // the mooring. Long axes turn along the groove, then tumble over
    // the sharper end. Keep the coarse material low enough for cargo.
    for(int i=0;i<1420;i++) {
        float x=scour.range(113,140),z=scour.range(165,183);
        float stripe=noise(x*.88f,z*.46f);
        if(stripe<-.11f) continue;
        float a=.023f+.188f*sq(scour.unit());
        if(i%13==7) a*=2.31f;
        float turn=.7f*noise(.41f*x,.61f*z);
        V3 ink=mix(V3(.56f,.519f,.478f),V3(.934f,.88f,.736f),scour.unit());
        for(int m=0;m<9;m++) {
            float u=scour.range(-1,1)*a*1.11f;
            float v=scour.range(-.51f,.76f)*a;
            float r=a*(m?scour.range(.047f,.514f):1);
            float X=x+u*cosf(turn)+v*sinf(turn);
            float Z=z+v*cosf(turn)-u*sinf(turn);
            rocks.fragment(scour,rockbed,X,Z,r,scour.range(.164f,.739f),
                           turn+scour.range(-.46f,.74f),ink*scour.range(.79f,1.1f),
                           .261f,scour.range(-.32f,.19f),m<3?LIMESTONE:MARBLE);
        }
    }
    // The current strips pale sand from the stone toe and lays narrow
    // trains of finer chips across the basin and through the shoals.
    // Keep the surveyed bed under the ships independent of any change
    // of erosion on the islands. This was the first draw of this reach
    // in the joint survey of berth and slip.
    rng=Rng(0x508aa520f47c9304ULL);
    split=Rng(0x1996716e9b46cf09ULL);
    for(int i=0;i<1040;i++) {
        float x=rng.range(-156,159),z=rng.range(155,271);
        if(i<202) {x=rng.range(101,141);z=rng.range(162,184);}
        if(z<169 && x<-82) continue;
        float bar=fbm(x*.076f,z*.17f,4);
        if(bar<.018f) continue;
        float a=.093f+.41f*step(-.1f,.67f,bar);
        if(x>107 && x<134 && z>170 && z<182) a*=.56f;
        for(int j=0;j<14;j++) {
            float v=rng.unit(),u=rng.range(-1,1)*(.31f+v*1.48f);
            float X=x+u+.56f*v,Z=z-u*.16f+.43f*noise(x*.71f,z)+rng.range(-.61f,.61f)*(.29f+v);
            float r=.017f+a*sq(1-.81f*v)*rng.range(.41f,1.08f);
            rocks.bed(rng,"terrain.seabed.rubble",X,Z,{r,r*rng.range(.34f,.71f),r*.81f},
                      rng.range(-.34f,.83f),j>1,rng.chance(.56f)?LIMESTONE:MARBLE,.168f);
        }
    }
    // Ripples migrate through the well-swept sand of the eastern berth.
    // The coarse tail of the deposit thins away on their down-current side.
    for(int i=0;i<121;i++) {
        float x=rng.range(108,136),z=rng.range(169,181);
        float grain=rng.range(.037f,.094f);
        for(int j=0;j<16;j++) {
            float v=rng.unit(),a=TAU*rng.unit();
            float X=x+v*cosf(a)*.874f+.19f*v;
            float Z=z+v*sinf(a)*.546f+v*.241f*noise(.93f*X,z);
            float r=.009f+grain*sq(1-.79f*v);
            rocks.bed(rng,"terrain.seabed.rubble",X,Z,{r,r*.54f,r*.81f},
                      rng.range(-.73f,.77f),true,rng.chance(.32f)?MARBLE:LIMESTONE,.114f);
        }
    }
    // Narrow scours through the eastern shoal expose dark ferruginous
    // hardpan. Flatter shell flakes and fine, rounded ballast are left
    // along the upstream edge of each exposure. Keep the draught clear.
    for(int i=0;i<1165;i++) {
        float x=split.range(99,144),z=split.range(152,191);
        float flow=.41f*noise(.11f*x,.19f*z)-.28f;
        float bar=fbm(.21f*x+.12f*z,.37f*z,3);
        float salt=step(.06f,.45f,bar+.19f*noise(.66f*x,.91f*z));
        if(!split.chance(salt)) continue;
        float r=split.range(.102f,.441f);
        float hue=split.unit();
        V3 mineral=mix(V3(.759f,.861f,.737f),V3(.965f,.841f,.682f),hue);
        for(int j=0;j<9;j++) {
            float a=r*(j==0?.93f:split.range(.17f,.65f));
            float along=split.range(-1.36f,1.81f)*r;
            float X=x+along,Z=z+along*flow+split.range(-.43f,.69f)*r;
            rocks.fragment(split,"terrain.seabed.rubble",X,Z,a,.223f,flow+split.range(-.43f,.21f),
                           mineral*split.range(.886f,1.14f),.16f,.061f,j%3==1?MARBLE:LIMESTONE);
            float p=split.range(.023f,.099f);
            rocks.fragment(split,"terrain.seabed.rubble",X+.071f,Z-.31f*r,p,.33f,flow,
                           V3(.99f,.92f,.824f)*split.range(.76f,1),.126f,0,MARBLE);
        }
        rocks.grit(split,"terrain.seabed.rubble",x,z+.42f*r,r*.73f,flow);
    }
    // Low apron of fallen quay spalls inside the dredged channel.
    for(int i=0;i<3100;i++) {
        float x=rng.range(-149,149);
        if(x<-82 && x>-139) continue;
        float d=sq(rng.unit()),z=150.44f+2.61f*d;
        float r=.05f+.51f*sq(rng.unit())*(1-.86f*d);
        rocks.bed(rng,"terrain.seabed.rubble",x,z,{r,r*.84f,r*.75f},rng.range(-.54f,.54f),r<.22f,LIMESTONE);
    }
}

void ridgeBeds(const Rocks& rocks) {
    Rng g(rootSeed+20149);
    Rng joint(rootSeed+20507);
    // Intersect inclined geological layers with the local drainage.
    // Follow the exposed contour around a fold. Wide gaps in alluvium,
    // narrower splits on steep slopes and smaller chips at the toe.
    for(float r:{1.f,2.f,4.f}) {
        float s=10.7f*sqrtf(r);
        auto fault=[&](float x,float z) {
            return .149f*x+.091f*z+45*noise(x*.003f,z*.003f)+14*noise(.013f*x,.009f*z);
        };
        for(float u=-1130*r;u<1190*r;u+=s) for(float v=-1370*r;v<-674*r;v+=s) {
            float x=u+g.range(-.47f,.47f)*s,z=v+g.range(-.47f,.47f)*s;
            V3 n;
            float y=bearing(x,z,&n);
            float band=88.5f*sqrtf(r);
            float phase=(y-fault(x,z)-18.f)/band,delta=(phase-roundf(phase))*band;
            if(y<38 || fabsf(delta)>s*1.74f) continue;
            float dx=-n.x-(fault(x+4,z)-fault(x-4,z))*.125f;
            float dz=-n.z-(fault(x,z+4)-fault(x,z-4))*.125f;
            float gradient=std::max(.11f,hypotf(dx,dz));
            float massif=noise(.0034f*x+.00082f*z,.0052f*z);
            float cover=.76f*fbm(.0121f*x,.0146f*z,3)-.068f*incision(x,-z)/r+.56f*massif;
            float offset=delta/gradient;
            if(fabsf(offset)>s*(.85f+.44f*cover) || cover<-.397f) continue;
            float angle=atan2f(dx,dz)+g.range(-.166f,.193f);
            float a=s*g.range(.68f,2.08f)*(.98f+.51f*massif);
            float width=a*g.range(.239f,.67f);
            float sink=.246f+.253f*fabsf(offset)/s-.173f*cover;
            x-=dx*offset*.47f/gradient;
            z-=dz*offset*.47f/gradient;
            // The strike follows a bed, not the land surface. Erode the
            // top until only remnant ribs and a continuous foot emerge
            // from the mantle. The cross faults truncate exposed ends.
            float tx=(fault(x+11,z)-fault(x-11,z))/22;
            float tz=(fault(x,z+11)-fault(x,z-11))/22;
            // Thick slabs continue across saddles, then flatten towards
            // the ridge crest. Their long edge casts on the cut below.
            float cap=step(.72f,.15f,gradient);
            float distant=step(1290,2950,-z);
            float hg=width*g.range(.47f,1.14f)*(1-.52f*cap)*(1-.39f*distant);
            a*=1.26f+.207f*massif;
            tx=clamp(tx,-.19f,.25f);
            tz=clamp(tz,-.19f,.21f);
            sink+=.147f+.183f*distant;
            float base=ground(x,z)-hg*sink;
            if(cover>.046f && gradient>.17f) {
                Affine plate{{1,tx,0},{0,1,0},{0,tz,1},{x,base,z}};
                plate=plate*rotY(angle);
                float skew=joint.range(-.31f,.44f);
                rocks.place(joint,"terrain.ridges.beds",plate*scale({1.371f*a,hg,1.121f*width}),false);
                for(int k=-2;k<=2;k++) {
                    float u=a*k*.491f,v=width*(skew+.29f*joint.range(-1,1));
                    float b=hg*(.48f+.33f*massif+.21f*noise(.089f*x+k,.067f*z));
                    if(b<.26f*hg || (k!=0 && joint.chance(.28f))) continue;
                    auto shelf=plate*translate({u,.43f*hg,v})*rotY(skew*.59f)*
                               scale({a*joint.range(.34f,.61f),b,width*.796f});
                    rocks.place(joint,"terrain.ridges.beds",shelf,false);
                }
            } else {
                rocks.bed(g,"terrain.ridges.beds",x,z,{a,hg*.73f,width},
                          angle,false,CRAG,sink+.14f);
            }
            int shards=g.index(3)+(cover>.21f?4:0);
            for(int j=0;j<shards;j++) {
                float p=g.range(-1.06f,1.13f)*a;
                float q=g.range(.65f,1.45f)*width*(g.chance(.69f)?1:-1);
                float X=x+sinf(angle)*q+cosf(angle)*p,Z=z+cosf(angle)*q-sinf(angle)*p;
                float R=a*g.range(.19f,.83f);
                rocks.bed(g,"terrain.ridges.beds",X,Z,{R,R*g.range(.15f,.39f),R*.43f},
                          angle+.32f*noise(.063f*X,.053f*Z),j>2,CRAG,sink+.065f);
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

// Dressed beds with missing lower corners. Read the same two arrises
// twice, once for the through-stones and again for their packing.
// Widths measured out from the joint at successive quarters of its
// height. Some break almost square, others shear and leave long lips.
// The last column locates a second bed in the two largest openings.
struct Seat {
    float west,east,height;
    float l[3],r[3],ledge;
};
constexpr Seat seat[]={
    {0,0,0,{.92f,.67f,.41f},{.95f,.71f,.48f},0},
    {.095f,.224f,.37f,{.898f,.62f,.612f},{.99f,.925f,.853f},0},
    {.274f,.096f,.25f,{.978f,.784f,.731f},{.94f,.887f,.843f},0},
    {.218f,.238f,.64f,{.99f,.981f,.697f},{.83f,.674f,.593f},.443f},
    {.191f,.157f,.469f,{.811f,.817f,.589f},{.964f,.938f,.922f},0},
    {.286f,.181f,.527f,{.943f,.82f,.824f},{.892f,.755f,.584f},.568f}
};
constexpr int seats=std::size(seat),ratios=9;
float arris(const float (&edge)[3],float t) {
    // Stop the horizontal split before the seam, leaving two teeth
    // for the top stone to bear on. The same cut shapes its packing.
    const float w[]={1,edge[0],edge[1],edge[2],edge[2]*.744f};
    int i=std::clamp(int(t*4),0,3);
    return mix(w[i],w[i+1],4*t-i);
}
Mesh bondStone(uint32_t seed,int profile,int bin=-1,bool upper=false) {
    Rng g(seed);
    bool key=bin>=0;
    constexpr int n=20;
    V3 plate[n],centre{0,.5f,0};
    if(!key) {
        int left=profile%seats,right=profile/seats;
        float rx=right?seat[right].west:g.range(.022f,.083f);
        float lx=left?seat[left].east:g.range(.019f,.071f);
        float ry=right?seat[right].height:g.range(.079f,.18f);
        float ly=left?seat[left].height:g.range(.068f,.201f);
        float a=.009f+.16f*sq(sq(g.unit())),b=.011f+.138f*sq(sq(g.unit()));
        plate[1]={.5f*(lx-rx),0,0};
        for(int k=0;k<5;k++) {
            float t=.25f*k;
            plate[2+k]={.5f-rx*arris(seat[right].l,t),ry*t,0};
            plate[(n-k)%n]={-.5f+lx*arris(seat[left].r,t),ly*t,0};
        }
        plate[7]={.5f,right?ry+.002f:.5f*(ry+1-1.75f*a),0};
        plate[8]={.5f,1-1.75f*a,0};
        plate[9]={.5f-a,1,0};
        plate[10]={.224f,1,0};
        plate[11]={.026f,1,0};
        plate[12]={-.157f,1,0};
        plate[13]={b-.5f,1,0};
        plate[14]={-.5f,1-1.58f*b,0};
        plate[15]={-.5f,left?ly+.002f:.5f*(ly+1-1.58f*b),0};
    } else {
        const Seat& opening=seat[profile];
        float ratio=.18f+.08f*bin;
        float from=upper?opening.ledge-.039f:-.046f;
        float to=upper?1.093f:(opening.ledge==0?1.064f:opening.ledge+.055f);
        auto edge=[&](int sign,float y) {
            float wide=sign<0?ratio:1-ratio;
            float half=wide*arris(sign<0?opening.l:opening.r,saturate(y));
            return V3{sign*(half+.059f),y,0};
        };
        for(int j=0;j<8;j++) {
            float t=mix(from,to,j/7.f);
            plate[(n-j)%n]=edge(-1,t);
            plate[3+j]=edge(1,t);
        }
        plate[1]=mix(plate[0],plate[3],.28f);
        plate[2]=mix(plate[0],plate[3],.65f);
        plate[11]=mix(plate[10],plate[13],.26f);
        plate[12]=mix(plate[10],plate[13],.57f);
        // A thin upper leaf beds into the same fracture on the lower
        // leaf. At the exposed end the two lips break independently.
        auto tilt=[&](V3 p){
            float slope=profile==3?-.125f:.148f;
            if(opening.ledge>0) p.y+=slope*p.x*step(.46f,.07f,fabsf(p.y-opening.ledge));
            return p;
        };
        for(auto& p:plate) p=tilt(p);
        float t=mix(from,to,.39f);
        centre=tilt(mix(edge(-1,t),edge(1,t),.5f));
    }
    // Neither stone is a thin facing. A narrow tail bears against the
    // packing. The nose catches two small, worn bevels and a split lip.
    constexpr float span[]={.812f,.957f,.995f,1,1,.999f,.995f,.961f,.765f,.566f,.397f,.207f};
    constexpr float depth[]={-1,-.938f,-.68f,-.449f,-.115f,-.036f,-.012f,-.003f,0,0,0,0};
    constexpr int count=12;
    V3 ring[count][n];
    float axis=g.range(.29f,1.81f),drift=g.range(1,18);
    float cut=g.range(-.38f,.39f);
    float bevel=g.range(.012f,.123f);
    float strike=g.range(-.78f,.26f);
    float hit=g.range(-.48f,.47f);
    float upperLip=g.chance(.47f)?1.f:0.f;
    auto relief=[&](float x,float y) {
        float rise=noise(2.3f*x+drift,1.9f*y)+.26f*noise(y*5.7f,5.1f*x-drift);
        float vein=fabsf(x+strike*(y-.5f)-cut+.094f*rise);
        float split=step(.095f,.012f,vein)*step(.64f,.14f,fabsf(y-upperLip));
        float steppe=step(-.16f,.19f,x+strike*y-cut);
        float flake=step(.33f,.03f,fabsf(x-cut))*step(.17f,.035f,fabsf(y-upperLip));
        return .022f*rise-.025f*split+.021f*(y-.5f)*cosf(axis)+.029f*x*sinf(axis)
               +.034f*steppe-.027f*flake;
    };
    for(int i=0;i<n;i++) {
        V3 outline=plate[i];
        float dc=key?.006f:.005f;
        float skew=g.range(-dc,dc);
        float rough=g.range(.83f,1.17f);
        float breakage=step(.171f,.014f,fabsf(outline.x-hit))*step(.43f,.11f,fabsf(outline.y-upperLip));
        float lip=breakage*bevel*(key?.46f:1);
        for(int j=0;j<count;j++) {
            V3 p=mix(centre,outline,1-(1-span[j])*(j>7?1:rough));
            p=mix(p,centre,lip*step(4,7,j)*step(9,7,j));
            p.x+=(skew+g.range(-dc,dc)*.38f)*span[j];
            if(!key) {
                float free=step(.54f,.72f,p.y)*step(1,.913f,p.y);
                float scuff=.021f*noise(6.71f*p.y,drift+3.84f*p.x);
                p.x+=free*(scuff+.061f*p.x*cosf(axis*4));
            }
            p.y+=g.range(-.01f,.011f)*span[j];
            if(outline.y==0 && j>=1 && j<=5) p.y=0;
            if(outline.y==1 && j>=1 && j<=5) p.y=1;
            p.z=depth[j]+relief(p.x,p.y);
            p.z-=.409f*lip*step(3,5,j)*step(9,5,j);
            // A paired upper leaf runs proud at the front of the key.
            // Dress to one inclined plane, with the heel still buried.
            if(key && upper) p.z+=(.013f+.062f*(p.y-.48f))*step(-.76f,-.09f,depth[j]);
            if(j<7) p.z+=g.range(-.004f,.0035f);
            ring[j][i]=p;
        }
    }
    Mesh stone;
    auto face=[&](V3 a,V3 b,V3 c,V3 na,V3 nb,V3 nc) {
        auto f=normalize(cross(b-a,c-a));
        auto round=[&](V3 v) {
            float q=dot(v,f);
            return normalize(mix(f,v,.793f*step(.58f,.941f,q)));
        };
        stone.smooth(a,b,c,round(na),round(nb),round(nc),CRAG);
    };
    V3 normals[count][n];
    auto faceNormal=[&](V3 p) {
        constexpr float d=.047f;
        return normalize(V3{relief(p.x-d,p.y)-relief(p.x+d,p.y),
                            relief(p.x,p.y-d)-relief(p.x,p.y+d),2*d});
    };
    for(int j=0;j<count;j++) for(int i=0;i<n;i++) {
        V3 along=ring[j][(i+1)%n]-ring[j][(i+n-1)%n];
        V3 arc=ring[std::min(count-1,j+1)][i]-ring[std::max(0,j-1)][i];
        normals[j][i]=j>6?faceNormal(ring[j][i]):normalize(cross(along,arc));
    }
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        stone.tri(centre+V3{0,0,-1},ring[0][k],ring[0][i],CRAG);
        for(int j=0;j<count-1;j++) {
            auto *p=ring[j],*q=ring[j+1],*u=normals[j],*v=normals[j+1];
            face(p[i],p[k],q[k],u[i],u[k],v[k]);
            face(p[i],q[k],q[i],u[i],v[k],v[i]);
        }
        face(centre+V3{0,0,relief(centre.x,centre.y)},ring[count-1][i],ring[count-1][k],
             faceNormal(centre),normals[count-1][i],normals[count-1][k]);
    }
    return stone;
}

// Irregular, broad tails on the retained side. The front is knapped
// flush at its bearing, left rough on the crown and split on a slant
// where a second worker has trimmed an overhanging corner.
Mesh coping(uint32_t seed) {
    Rng g(seed);
    constexpr int n=64,rows=14;
    V3 rim[rows][n];
    float west=g.range(.007f,.173f),east=g.range(.009f,.195f);
    float pitch=g.range(-.122f,.167f),tilt=g.range(-.206f,.124f);
    float strike=g.range(-.73f,.76f),cut=g.range(-.49f,.47f);
    float phase=g.range(0,50),loss=g.range(.01f,.126f);
    float cant=g.range(-.068f,.067f);
    auto crown=[&](float x,float z) {
        float fracture=step(.074f,.011f,fabsf(x+z*strike-cut));
        return 1+x*pitch+z*tilt+.078f*fbm(x*4.2f+phase,z*5.3f,3)
               -.073f*fracture*step(-.49f,-.07f,z);
    };
    for(int j=0;j<n;j++) {
        float a=-TAU*(j+g.range(-.14f,.15f))/n;
        float x=cosf(a),z=sinf(a);
        float w=std::max({fabsf(x),fabsf(z),(-x+z)/(2-2*west),
                          (x+z)/(2-2*east),(.72f*x-z)*.78f,(-.86f*x-z)*.76f});
        x*=.5f/w; z=.5f*z/w-.5f;
        float exposure=step(-.223f,-.013f,z);
        float hit=fabsf(x+z*strike-cut);
        float strikeLoss=exposure*step(.152f,.034f,hit)*loss;
        z+=.029f*noise(phase+5.13f*x,6.11f*z)+cant*x-.45f*strikeLoss;
        x+=.008f*noise(4.49f*x-phase,z*6.97f);
        float notch=g.range(.009f,.034f)+1.39f*strikeLoss;
        float span[]={.923f,.994f,1,1,1-notch*.19f,1-notch,.752f,.658f,.561f,.46f,.37f,.286f,.178f,.097f};
        float h[]={0,.083f,.39f,.686f,1-1.39f*notch,1,1,1,1,1,1,1,1,1};
        for(int i=0;i<rows;i++) {
            float X=x*span[i],Z=(z+.5f)*span[i]-.5f;
            float chip=step(1,4,i)*step(7,4,i);
            Z-=chip*strikeLoss+.044f*step(1,4,i)*step(9,4,i)*exposure*
                   step(.043f,.37f,noise(11*x+phase,3*z));
            Z+=.011f*chip*noise(X*14.83f,phase+2.16f*i);
            float H=h[i]*crown(X,Z);
            rim[i][j]={X,H,Z};
        }
    }
    Mesh m;
    for(int j=0;j<n;j++) {
        int k=(j+1)%n;
        m.tri({0,0,-.5f},rim[0][k],rim[0][j],CRAG);
        for(int i=1;i<rows;i++)
            m.quad(rim[i-1][j],rim[i-1][k],rim[i][k],rim[i][j],CRAG);
        m.tri({0,crown(0,-.5f),-.5f},rim[rows-1][j],rim[rows-1][k],CRAG);
    }
    return worn(std::move(m),.501f);
}

struct BondStudy {V3 key,heel,toe; std::array<V3,seats> detail{};};
struct Revetment {
    Scene& scene;
    BondStudy study{};
    std::array<MeshId,57> blocks{};
    std::array<MeshId,81> caps{};
    MeshId split[seats*seats][9]{};
    MeshId key[seats][ratios][2][3]{};
    explicit Revetment(Scene& s):scene(s) {
        for(size_t i=0;i<blocks.size();i++)
            blocks[i]=s.addMesh("terrain.splitstone",wallstone(rootSeed+690+i));
        for(size_t i=0;i<caps.size();i++)
            caps[i]=s.addMesh("terrain.capstone",coping(rootSeed+760+i));
        for(int j=0;j<seats*seats;j++) for(int i=0;i<9;i++)
            split[j][i]=s.addMesh("terrain.throughstone",bondStone(rootSeed+6700+j*179+i,j));
        for(int j=1;j<seats;j++) for(int b=0;b<ratios;b++)
            for(int h=0;h<=(seat[j].ledge>0);h++) for(int i=0;i<3;i++)
                key[j][b][h][i]=s.addMesh("terrain.packing",
                    bondStone(rootSeed+14700+j*151+b*9+h*3+i,j,b,h));
    }
    // The lower courses key into the weathered bed. Longer stones return
    // into the retained soil. Step the joints and pin deeper gaps with
    // rubble. Face normal is generally south, with a 1 in 5 batter.
    void run(const Rocks& rocks,const Field& f,int row,Rng& g) {
        int courses=5+g.index(3);
        Rng tail(rootSeed+int(f.east*13)+row*143);
        float begin=f.start(row)+1.92f,end=f.end(row)-1.92f;
        auto surface=[&](float x){return f.y+row*f.rise+f.grade(x);};
        auto bed=[&](float x,int k) {
            float t=float(k)/courses;
            float heave=.042f*noise(x*.56f,k*3.1f)+.032f*sinf(.53f*x+row*1.93f);
            // Raise a whole lift over a bearing stone. Ease it out
            // several joints along so the upper course stays seated.
            if(k && k<courses)
                heave+=.061f*noise(x*.24f+row,k*2.3f)+.038f*sinf(1.91f*k+.31f*row);
            float bottom=surface(x)-f.rise-.23f;
            return mix(bottom,surface(x)-.075f,t)+heave;
        };
        auto face=[&](float x,int k) {
            return f.contour(x,row)+.405f+.205f*(surface(x)-bed(x,k))+.023f*noise(.41f*x,row);
        };
        bool studyRow=f.west==-365 && row==1;
        float avg=g.range(.532f,.727f);
        float interval=(end-begin)/roundf((end-begin)/avg);
        int spans=lroundf((end-begin)/interval);
        for(int k=0;k<=courses;k++) {
            bool cap=k==courses;
            // Stagger alternate courses by half a bond. Step the short
            // return back at each lift to reveal the packing of the toe.
            auto seam=[&](int i) {
                float u=i+.5f*k;
                float drift=.26f*noise(u*.36f,row*3.f)+.199f*noise(1.39f*u,k);
                drift+=.083f*sinf(2.11f*u+.613f*k)+.074f*noise(k,row+.15f*u);
                if(cap) drift=.091f*noise(.197f*u,row)+.315f*noise(1.038f*u,row+7.f)
                              +.051f*sinf(1.64f*u);
                if(!i && k) drift*=.311f;
                if(i==spans-k) drift*=.311f;
                return begin+(u+drift)*interval;
            };
            int left=0;
            int n=spans-k;
            for(int i=0;i<n;i++) {
                float x=seam(i),next=seam(i+1),width=next-x,c=(x+next)*.5f;
                float splitRate=.273f+.237f*noise(x*.174f,k*1.71f+row);
                int right=!cap && k>0 && i+1<n && g.chance(splitRate)?1+g.index(seats-1):0;
                float y0=bed(x,k),y1=bed(next,k),h=cap?g.range(.097f,.226f):
                    .5f*(bed(x,k+1)-y0+bed(next,k+1)-y1);
                float z0=face(x,k),z1=face(next,k);
                Affine block{{1,(y1-y0)/width,(z1-z0)/width},{0,1,-.205f},{0,0,1},
                             {c,(y0+y1)*.5f-.009f,(z0+z1)*.5f+g.range(-.008f,.013f)}};
                Tint col=tint(V3(1,g.range(.897f,1),g.range(.81f,.98f))*g.range(.67f,1.f));
                if(cap) {
                    float depth=g.range(.653f,1.071f);
                    float ledge=.124f+.077f*noise(x*1.427f,row+.53f)+g.range(-.051f,.046f);
                    scene.place(caps[g.index(caps.size())],block*translate({0,-.01f,ledge})*
                          scale({width+.006f,h,depth}),CRAG,col,{},"terrain.terraces.coping");
                    continue;
                }
                float depth=g.chance(.19f)?g.range(.94f,1.29f):g.range(.544f,.816f);
                scene.place(split[left+seats*right][g.index(9)],block*scale({width+.008f,h+.021f,depth}),
                            g.chance(.092f)?LIMESTONE:CRAG,col,{},"terrain.terraces.wall");
                // Hearting caught between the tails of the headers.
                // At the ends, short rubble returns lock the two leaves.
                if(i==0 || i==n-1) {
                    // Turn into the hillside in shorter, stepped lifts.
                    // The inner end bears against a header. The outer
                    // quoin crosses the joint into the uncut fill.
                    float sign=i==0?-1.f:1.f;
                    float lead=i==0?x:next;
                    float stop=i==0?begin:end;
                    float run=.56f+sign*(stop-lead)-.132f*k+tail.range(-.062f,.043f);
                    int units=std::max(1,int(roundf(run/tail.range(.38f,.528f))));
                    for(int b=0;b<units;b++) {
                        float len=run/units,offset=(b+.5f)*len;
                        float cx=lead+sign*offset;
                        float y=bed(cx,k),rise=bed(cx,k+1)-y;
                        float inward=.042f+.137f*offset+.043f*noise(cx*3,k);
                        float z=face(cx,k)-inward;
                        float rake=sign*-.16f+(face(cx+.11f,k)-face(cx-.11f,k))/.22f;
                        float dip=(bed(cx+.11f,k)-bed(cx-.11f,k))/.22f;
                        bool quoin=b==units-1;
                        float mass=quoin?tail.range(.791f,1.004f):tail.range(.62f,.87f);
                        int leaves=(rise>.193f && ((k+b)%2 || tail.chance(.41f)))?2:1;
                        float low=0,part=tail.range(.36f,.653f);
                        for(int course=0;course<leaves;course++) {
                            float top=course+1==leaves?rise:rise*part;
                            float nib=course?tail.range(.027f,.063f):0;
                            float extra=quoin?tail.range(.032f,.092f):0;
                            Affine a{{1,dip,rake},{0,1,-.18f},{0,0,1},
                                     {cx+sign*extra*.48f,y+low-.022f,z-nib-.18f*low}};
                            Tint colour=tint(V3(1,.883f,.723f)*tail.range(.598f,.979f));
                            scene.place(split[0][tail.index(9)],a*scale({len+.047f+extra,top-low+.048f,mass}),
                                        CRAG,colour,{},"terrain.terraces.pinning");
                            if(studyRow && i==0 && k==courses-2 && !b && !course)
                                study.heel=point(a,{.04f,.43f*(top-low),0});
                            low=top;
                        }
                        if(!quoin) continue;
                        // Cross-bonded heel behind the canted quoin.
                        // Short split plates take up its last dry joint.
                        float reach=tail.range(.37f,.49f);
                        Affine heel=translate({cx+sign*(len*.5f+.057f),y-.016f,z-.412f})*
                                    rotY(sign*PI*.5f);
                        float seat=tail.range(.39f,.63f)*rise;
                        for(int q=0;q<2;q++) {
                            float start=q?seat:0;
                            auto tr=heel*translate({.043f*q,start,.026f-.049f*q});
                            scene.place(split[0][tail.index(9)],tr*scale({.63f,(q?rise-seat:seat)+.024f,reach}),
                                        CRAG,0xc9b9a5,{},"terrain.terraces.pinning");
                        }
                        for(int s=0;s<13;s++) {
                            float r=tail.range(.008f,.061f);
                            float u=tail.range(-.284f,.26f);
                            auto plate=heel*translate({u,seat+.009f*noise(u*21,s),.003f})*
                                      rotZ(tail.range(-.15f,.166f))*scale({r,r*.398f,r*.879f});
                            scene.place(rocks.spalls[tail.index(32)],plate,CRAG,0xc3a988,{},"terrain.terraces.pinning");
                        }
                    }
                }
                if(right) {
                    Affine pack=block*translate({width*.5f,h*.483f,-.326f});
                    scene.place(blocks[g.index(blocks.size())],pack*scale({.462f,h*1.071f,.451f}),
                                CRAG,tint(V3(.73f,.643f,.471f)),{},"terrain.terraces.pinning");
                    float lh=seat[right].west*width;
                    float rh=seat[right].east*(seam(i+2)-next);
                    float rise=(seat[right].height+.019f)*(bed(next,k+1)-y1+.023f);
                    float nose=g.range(.009f,.043f);
                    int b=std::clamp(int(roundf((lh/(lh+rh)-.18f)/.08f)),0,ratios-1);
                    float correction=(.18f+.08f*b)*(lh+rh)-lh;
                    Affine frame=block;
                    frame.p={next,y1-.012f,z1+nose};
                    V3 centre=point(frame,{.34f*(rh-lh),.42f*rise,0});
                    for(int upper=0;upper<=(seat[right].ledge>0);upper++) {
                        float run=g.range(.273f,.468f);
                        float lap=upper?g.range(.002f,.014f):0;
                        Affine pack{{lh+rh,0,0},{-.47f*correction,rise,0},{0,0,run},{correction,0,lap}};
                        V3 colour=mix(V3(.639f,.58f,.447f),V3(.948f,.929f,.889f),g.unit());
                        scene.place(key[right][b][upper][g.index(3)],frame*pack,CRAG,
                                    tint(colour*g.range(.64f,1)),{},"terrain.terraces.pinning");
                    }
                    // Concentrate the broken waste where the chock
                    // bears on the lower stone, down in the reveal.
                    Rng quoin(rootSeed+197*uint32_t(k*600+int(c+600))+i+row*769);
                    int n=quoin.index(5);
                    for(int q=0;q<n;q++) {
                        float dx=quoin.range(-lh,rh),a=quoin.range(.011f,.032f);
                        float dz=quoin.range(-.044f,-.019f);
                        auto chip=frame*translate({dx,.012f,dz})*rotZ(quoin.range(-.31f,.38f))*
                                  scale({a,.416f*a,1.07f*a});
                        scene.place(rocks.spalls[quoin.index(32)],chip,CRAG,0xbda693,{},"terrain.terraces.pinning");
                    }
                    if(studyRow && k==courses-2 && fabsf(next+302)<fabsf(study.detail[right].x+302))
                        study.detail[right]=centre;
                }
                left=right;
            }
        }
        Rng soil(rootSeed+317*row+int(f.y*100));
        Rng spill(rootSeed+557*row+int(f.y*199));
        constexpr auto name="terrain.terraces.talus";
        for(float x=begin-1.41f;x<end+1.39f;x+=tail.range(.19f,.54f)) {
            float yaw=atan2f(f.contour(x-1,row)-f.contour(x+1,row),2);
            float wash=.571f+.367f*noise(x*.73f,row);
            for(int j=0,n=2+tail.index(4);j<n;j++) {
                float u=tail.unit();
                float X=x+tail.range(-.33f,.417f);
                float Z=f.contour(X,row)+.782f+u*wash*1.37f;
                float a=tail.range(.123f,.426f)*(1-.42f*u);
                rocks.dribble(tail,name,X,Z,a,a*tail.range(.45f,.947f),yaw+tail.range(-.76f,.76f));
                if(j==0 && wash>.42f) {
                    float r=a*tail.range(.17f,.49f);
                    rocks.bed(tail,name,X,Z,{r,r*.72f,r*.625f},yaw+tail.range(-.84f,.71f),true,CRAG,.235f);
                }
            }
        }
        // Slumps at the unfinished ends of a retaining wall. Read the
        // actual two grades on either side of the break. Split the face
        // into irregular lenses, allowing the rougher lower course to
        // disappear into a fan of weathered chips and clay.
        for(int side:{-1,1}) {
            float stop=side<0?begin:end;
            for(float d=.48f;d<23;d+=spill.range(.42f,.96f)) {
                float x=stop+d*side,z=f.contour(x,row);
                float high=ground(x,z-.37f),low=ground(x,z+1.01f);
                float width=step(23,8,d)*step(.21f,.84f,high-low);
                if(width<.041f) continue;
                float yaw=atan2f(f.contour(x-1,row)-f.contour(x+1,row),2);
                float tilt=spill.range(-.24f,.27f);
                float height=high-low;
                float bedding=height*spill.range(.27f,.67f);
                float length=spill.range(.51f,1.34f)*(.56f+.441f*width);
                for(int k=0;k<2;k++) {
                    float rise=k?height-bedding:bedding;
                    float depth=width*spill.range(.57f,.86f)*(k?.82f:1);
                    float reach=k?spill.range(.167f,.441f):spill.range(.394f,.87f);
                    float y=low+(k?bedding:0)+rise*.36f;
                    Affine pose=translate({x,y,z+reach*width})*rotY(yaw+tilt)*
                                rotZ(.41f*tilt)*rotX(spill.range(.029f,.263f))*
                                scale({length*spill.range(.72f,1.23f),rise*.889f,depth});
                    rocks.place(spill,name,pose,false,spill.chance(.29f)?SOIL:CRAG);
                }
                for(int j=0;j<7;j++) {
                    float u=x+spill.range(-.65f,.69f),v=f.contour(u,row)+spill.range(.68f,1.947f);
                    float a=width*spill.range(.078f,.39f);
                    if(a<.028f) continue;
                    rocks.deposit(spill,name,u,v,a*1.461f,a,a,yaw+tilt);
                    rocks.loose(spill,name,u,v,a);
                }
            }
        }
        // Fines drain through the open beds in concentrations several
        // stones wide. A taper of smaller deposits follows the local fall
        // until it reaches the footpath below the wall.
        for(float origin=begin;origin<end;origin+=spill.range(.53f,2.68f)) {
            float w=spill.range(.34f,1.32f);
            float depth=spill.range(.167f,.421f);
            float skew=spill.range(-.58f,.54f);
            for(int j=0,count=4+spill.index(10);j<count;j++) {
                float trail=spill.unit();
                float x=origin+spill.range(-w,w)+trail*skew;
                float z=f.contour(x,row)+.786f+trail*depth*2.23f;
                float a=spill.range(.158f,.444f)*(1-.47f*trail);
                float yaw=atan2f(f.contour(x-1,row)-f.contour(x+1,row),2);
                rocks.deposit(spill,name,x,z,a,a*spill.range(.49f,.98f),a*spill.range(.72f,1.49f),
                              yaw+spill.range(-.46f,.4f));
            }
        }
        for(int i=0;i<133;i++) {
            float x=g.range(begin,end);
            float a=g.range(.849f,1.063f);
            float r=g.range(.073f,.218f);
            if(noise(.578f*x,row*2.72f)<-.374f) r*=.374f;
            rocks.grit(soil,"terrain.terraces.talus",x,f.contour(x,row)+a,r*1.93f,.22f);
            if(soil.chance(.57f)) rocks.grit(soil,"terrain.terraces.talus",x-.231f,
                                    f.contour(x,row)+a+.175f,r*1.42f,-.23f);
            for(int j=0;j<8;j++) {
                float X=x+g.range(-.32f,.46f);
                float Z=f.contour(X,row)+a+g.range(-.133f,.61f)*(j*.16f);
                float b=j?.017f+r*.72f*sq(g.unit())*(1-.084f*j):r;
                if(j<3) rocks.deposit(spill,name,X,Z,.141f+.91f*r,.143f+.3f*r,.136f+.92f*r,
                                      spill.range(-1.24f,1.22f));
                if(studyRow && !j && r>.19f && fabsf(302+X)<fabsf(302+study.toe.x))
                    study.toe={X,ground(X,Z),Z};
                rocks.bed(g,"terrain.terraces.talus",X,Z,{b,.74f*b,.74f*b},
                           g.range(-1.25f,1.4f),true,j%5?CRAG:LIMESTONE,j?.145f:.236f);
            }
        }
    }
};

BondStudy terraces(World& w,const Rocks& rocks) {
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
    rev.study.key=rev.study.detail[3];
    return rev.study;
}

void farmRoad(World& w,const Rocks& rocks) {
    Rng rng(rootSeed+29031);
    Rng grit(rootSeed+4609);
    Rng drift(rootSeed+19489);
    constexpr auto name="terrain.road.gravel";
    Path road{"farm-road",{},3.19f};
    Rng chips(rootSeed+90713);
    // Wheel wear crushes soft chips flat and draws the fines into
    // the hollows. Alternate long skips and short, densely packed runs.
    Rng tyre(rootSeed+3377);
    for(float side:{-1.f,1.f}) for(float x=-203;x>-858;x-=tyre.range(.39f,1.42f)) {
        float yaw=atan2f(roadZ(x-1)-roadZ(x+1),2);
        float offset=.668f+.118f*noise(x*.726f,7);
        float bend=.368f*noise(x*.084f,side);
        for(int i=0;i<7;i++) {
            float X=x-.158f*i;
            float spread=tyre.range(.092f,.324f);
            float d=offset+tyre.range(-.215f,.216f)+bend;
            if(i==0) d=tyre.range(.17f,1.88f);
            float z=roadZ(X)+d*side;
            rocks.dribble(tyre,name,X,z,spread,.481f*spread,yaw+tyre.range(-.358f,.463f));
            if(i%2) {
                float a=tyre.range(.146f,.313f);
                rocks.deposit(tyre,name,X,z,a,.749f*a,.43f*a,yaw+.33f*bend);
            }
        }
    }
    // A flat spray of worn grit along both ruts. Lengthwise streaks
    // break across the crown below a side drain. Coarse fragments
    // project at the verge but sit well down along the wheel line.
    for(float side:{-1.f,1.f}) for(float x=-202;x>-860;x-=chips.range(.113f,.384f)) {
        float yaw=atan2f(roadZ(x-1)-roadZ(x+1),2);
        float meander=.083f*noise(x*.56f,7)+.09f*noise(x*.18f,1);
        float bend=noise(.18f*x,side);
        for(int i=0;i<4;i++) {
            float drift=i==0?chips.range(.132f,1.68f):i==1?chips.range(1.53f,2.37f):
                        .687f+chips.range(-.292f,.284f);
            float z=roadZ(x)-meander+side*drift;
            float scale=chips.range(.173f,.391f)*(1+.26f*bend);
            float turn=yaw+chips.range(-.51f,.42f)*(i<2?1.47f:.44f);
            rocks.dribble(chips,name,x,z,scale,scale*chips.range(.427f,.964f),turn);
            if(i==1 || chips.chance(.243f)) {
                float r=chips.range(.012f,.044f)*(i==1?1.97f:1.f);
                rocks.bed(chips,name,x,z,{r,r*chips.range(.51f,.791f),r*.686f},
                          turn+chips.range(-.78f,1.49f),true,CRAG,.213f);
            }
        }
    }
    // Runoff cuts across each shoulder at different intervals. Give the
    // heavy material a short, steep spread at the verge. Two thinner
    // strips catch crushed chips at the lips of each wheel depression.
    for(float s:{-1.f,1.f}) {
        for(float start=-202;start>-860;start-=drift.range(.72f,4.16f)) {
            float length=drift.range(.58f,2.71f);
            float a=drift.range(.126f,.437f);
            float bend=drift.range(-.81f,.69f);
            float source=drift.range(1.84f,2.49f);
            for(int j=0,count=13+drift.index(19);j<count;j++) {
                float u=drift.unit();
                float x=start-u*length;
                float d=source+drift.range(-.31f,.32f)+u*bend;
                float z=roadZ(x)+s*d;
                float yaw=atan2f(roadZ(x-1)-roadZ(x+1),2);
                float w=a*drift.range(.49f,1.217f)*(1-.62f*u);
                float rise=std::min(w, .096f+.33f*step(1.46f,1.924f,d));
                rocks.deposit(drift,name,x,z,w,.78f*w,rise,yaw+drift.range(-.38f,.49f));
                if(d>1.877f && j<11) {
                    float b=w*drift.range(.23f,.88f);
                    rocks.bed(drift,name,x,z,{b,.78f*b,.71f*b},yaw+bend,b<.118f,CRAG,.157f);
                }
            }
        }
        for(float start=-202;start>-860;start-=drift.range(.49f,2.84f)) {
            float length=drift.range(.41f,1.97f);
            float outside=drift.chance(.62f)?1:-1;
            float lip=.691f+outside*drift.range(.093f,.226f);
            for(int j=0,count=6+drift.index(17);j<count;j++) {
                float x=start-length*drift.unit();
                float wander=.083f*noise(x*.56f,7)+.09f*noise(x*.18f,1);
                float z=roadZ(x)-wander+s*lip+drift.range(-.098f,.103f);
                float yaw=atan2f(roadZ(x-1)-roadZ(x+1),2);
                float w=drift.range(.072f,.218f);
                rocks.deposit(drift,name,x,z,w,w*drift.range(.33f,.561f),drift.range(.042f,.113f),
                              yaw+drift.range(-.16f,.19f));
            }
        }
    }
    for(int i=0;i<=932;i++) {
        float x=-201.134f-.707f*i,z=roadZ(x);
        road.points.push_back({x,ground(x,z),z});
        // Scour on the banks sorts the coarser spalls. Finer clumps
        // settle along the lips of the two ruts and on the crown.
        for(int j=0;j<4;j++) {
            int s=j%2?-1:1;
            float q=noise(.33f*x,s*7+j*.41f);
            bool bank=j<2;
            if(!rng.chance(.44f+.57f*q)) continue;
            float u=x-rng.unit()*.71f;
            float d=s*(bank?rng.range(1.54f,2.87f):rng.range(.26f,1.2f));
            float a=bank?rng.range(.051f,.212f):rng.range(.012f,.063f);
            float yaw=atan2f(roadZ(u-1)-roadZ(u+1),2);
            for(int i=0;i<(bank?3:2);i++) {
                float X=u+grit.range(-.45f,.57f);
                float Z=roadZ(X)+d+grit.range(-.28f,.28f);
                float wear=step(.91f,1.73f,fabsf(d));
                float size=grit.range(.049f,.157f)+wear*grit.range(.067f,.143f);
                rocks.grit(grit,"terrain.road.gravel",X,Z,size,yaw+grit.range(-.26f,.31f));
            }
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
V3 outcrops(const Rocks& rocks) {
    Rng g(rootSeed+89071);
    Rng mantle(rootSeed+25122);
    constexpr const char* lens="terrain.hills.lenses";
    // Open a tilted ledge across the contours, not a mound at a
    // sample point. A massive foot and an up-slope return disappear
    // into the ground. Split the exposed rim into thinner shelves.
    auto ledge=[&](float x,float z,float a,float rise,float depth,float strike,float sink) {
        V3 bed;
        float y=bearing(x,z,&bed);
        float dx=clamp(-bed.x*.64f,-.79f,.79f);
        float dz=clamp(-bed.z*.64f,-.79f,.79f);
        Affine base{{1,dx,0},{0,1,0},{0,dz,1},{x,y-rise*sink,z}};
        base=base*rotY(strike);
        rocks.place(g,lens,base*scale({a,rise,depth}),false);
        if(a<1.04f) return;
        float length=a*mantle.range(1.24f,1.56f);
        if(worked(x-length*cosf(strike),z+length*sinf(strike)) ||
           worked(x+length*cosf(strike),z-length*sinf(strike))) return;
        auto root=base*translate({0,-.62f*rise,-.09f*depth});
        rocks.place(mantle,lens,root*scale({length,.981f*rise,1.197f*depth}),false);
        for(int i=-1;i<=1;i++) {
            if(mantle.chance(.29f)) continue;
            float u=a*(.621f*i+mantle.range(-.14f,.19f));
            float v=depth*mantle.range(.6f,1.04f);
            Affine tongue=base*translate({u,-.217f*rise,v})*rotY(mantle.range(-.28f,.19f));
            rocks.place(mantle,lens,tongue*scale({a*mantle.range(.33f,.62f),
                        rise*mantle.range(.29f,.54f),.636f*depth}),false);
        }
        if(x>-431 && x<-205 && z>-221 && z<126) {
            for(int i=0;i<7;i++) {
                V3 p=point(base,{a*mantle.range(-1.43f,1.56f),0,depth*mantle.range(1.19f,2.48f)});
                if(worked(p.x,p.z)) continue;
                float radius=a*mantle.range(.086f,.41f);
                rocks.bed(mantle,lens,p.x,p.z,{radius,radius*.56f,radius*.74f},
                         strike+mantle.range(-.36f,.37f),i>2,CRAG,.214f);
            }
        }
    };
    for(int i=0;i<2840;i++) {
        float x=g.range(-705,702),z=g.range(-420,190);
        if(box(x,z,-220,-179,220,151)<0 || worked(x,z)) continue;
        if(hypotf(x+264,z+170)<19) continue;
        V3 n;
        float y=bearing(x,z,&n);
        float expose=fbm(x*.021f,z*.017f)+.241f*(length(n)-1);
        if(y<.61f || expose<-.153f) continue;
        float yaw=atan2f(n.x,n.z)+.47f*noise(x*.036f,z*.028f);
        float a=g.range(1.31f,5.27f);
        int count=1+g.index(9);
        for(int j=0;j<count;j++) {
            float u=(j-.5f*count)*a*.87f;
            float v=a*(g.range(-.36f,.46f)+.11f*j);
            float X=x+u*cosf(yaw)+v*sinf(yaw),Z=z-u*sinf(yaw)+v*cosf(yaw);
            if(worked(X,Z) || box(X,Z,-212,-181,210,156)<0 || hypotf(X+264,Z+170)<22) continue;
            float r=a*g.range(.49f,1.46f);
            ledge(X,Z,r*1.16f,r*g.range(.28f,.71f),r*.54f,
                  yaw+g.range(-.21f,.21f),clamp(.438f-.193f*expose,.246f,.51f));
            if(g.chance(.56f)) {
                auto R=r*g.range(.17f,.58f);
                rocks.bed(g,"terrain.hills.lenses",X+.48f*r*sinf(yaw),Z+.48f*r*cosf(yaw),
                          {R,R*.37f,R*.64f},yaw+.16f,true,CRAG,.166f);
            }
        }
    }
    // A broken seam daylights on the steep shoulder above the theatre.
    // Follow the fold into the next valley, dwindling toward the soil.
    for(int i=0;i<6700;i++) {
        float x=g.range(-358,-214),z=g.range(-248,-28);
        float r=hypotf(x+264,z+170);
        if(r<4 || worked(x,z)) continue;
        float u=(z+138)*.0125f,v=(x+263-21*u)*.0202f;
        float q=fbm(x*.14f,z*.106f);
        float taper=step(1.45f,.46f,hypotf(u,v)+.29f*noise(.066f*x,.058f*z));
        taper*=step(-214,-237,x)*step(4,17,r)*step(-.57f,.32f,noise(.045f*x,.059f*z)+.35f*q);
        if(!g.chance(taper)) continue;
        float a=g.range(.66f,2.37f)*(.78f+.44f*q)*(.52f+.814f*taper);
        float y=ground(x,z);
        if(y+1.54f*a>124-.57f*r && (x>-264 || z>-170)) continue;
        float yaw=atan2f(x+264,z+170)+q*.68f;
        float n=step(.04f,.81f,noise(.071f*x,.046f*z)+.44f);
        ledge(x,z,a*1.37f,a*g.range(.412f,.765f),a*.719f,yaw,.48f-.19f*n);
        for(int j=0,count=g.index(4);j<count;j++) {
            float u=a*g.range(-1.18f,1.22f),v=a*g.range(.41f,1.1f);
            float X=x+u*cosf(yaw)+v*sinf(yaw),Z=z-u*sinf(yaw)+v*cosf(yaw);
            float b=g.range(.116f,.593f)*a;
            if(hypotf(X+264,Z+170)<4 || worked(X,Z)) continue;
            rocks.bed(g,"terrain.hills.lenses",X,Z,{b,b*.57f,b*.64f},yaw+g.range(-.22f,.21f),true);
        }
    }
    // The larger lenses throw broken flakes to both sides of their
    // exposed ends. Bleached tops contrast with darker, embedded seams.
    Rng splinters(rootSeed+17346);
    for(int i=0;i<2390;i++) {
        float x=splinters.range(-362,-211),z=splinters.range(-246,-41);
        if(worked(x,z) || hypotf(x+264,z+170)<7) continue;
        V3 n;
        bearing(x,z,&n);
        float grade=length2(n);
        if(grade<1.193f || grade>5.59f) continue;
        float heading=atan2f(n.x,n.z);
        float a=splinters.range(.184f,.92f);
        float hue=splinters.range(.57f,.916f);
        for(int j=0;j<9;j++) {
            float u=splinters.range(-.84f,.86f)*a;
            float v=a*(j*.21f+splinters.range(-.33f,.38f));
            float X=x+u*cosf(heading)+v*sinf(heading),Z=z-u*sinf(heading)+v*cosf(heading);
            float b=a*splinters.range(.23f,.88f)*(1-.084f*j);
            rocks.fragment(splinters,"terrain.hills.lenses",X,Z,b,splinters.range(.39f,.59f),
                     heading+splinters.range(-.36f,.58f),V3(1,.938f,.81f)*hue,.11f,.19f);
            if(j==0 || j==4) rocks.grit(splinters,"terrain.hills.lenses",X,Z,b*.948f,heading);
        }
    }
    for(int i=0;i<3100;i++) {
        float x=-264+g.range(-8,11),z=-170+g.range(-3.8f,14.8f);
        float d=hypotf(x+264,z+170);
        if(d<1.38f || d>14) continue;
        float a=.019f+.31f*sq(sq(g.unit()));
        if(x>-263 && z< -168) a*=.41f;
        float axis=.78f*noise(.29f*x,.39f*z);
        rocks.bed(g,"terrain.hills.shale",x,z,{a,a*g.range(.31f,.52f),a*g.range(.34f,.81f)},
                  axis+g.range(-.44f,.58f),true,CRAG,.11f);
        if(a>.079f) rocks.grit(g,"terrain.hills.shale",x,z,1.358f*a,axis);
        if(a>.105f) for(int j=0;j<5;j++) {
            float X=x+g.range(-1.29f,1.24f)*a,Z=z+g.range(-1.13f,1.27f)*a;
            float r=g.range(.072f,.411f)*a;
            rocks.bed(g,"terrain.hills.shale",X,Z,{r,r*.34f,r*.73f},axis+g.range(-.45f,.62f),true,CRAG,.151f);
        }
    }
    // Eroding seams break into fans of partially overlapping, tilted
    // tablets. Their leading edges project from the soil. Follow the
    // actual downhill tangent, thinning the deposit below each pocket.
    V3 drift{};
    Rng cleavage(rootSeed+731);
    float closest=1e8f;
    for(int i=0;i<183;i++) {
        float x=-264+g.range(-6.5f,7.9f),z=-170+g.range(-2.6f,12.71f);
        if(hypotf(x+264,z+170)<1.86f || hypotf(x+264.84f,z+165.21f)<1.8f) continue;
        float cleft=noise(x*.315f,z*.265f)+.48f*noise(x*1.41f,.728f*z);
        if(cleft<-.14f) continue;
        float a=g.range(.124f,.451f);
        float sway=g.range(-.62f,.57f);
        V3 vein=mix(V3(.443f,.416f,.37f),V3(.887f,.82f,.74f),g.unit());
        for(int j=0;j<16;j++) {
            V3 n;
            float y=bearing(x,z,&n);
            float heading=atan2f(n.x,n.z);
            float f=j/16.f;
            float width=a*g.range(.69f,1.18f)*(1-.81f*f);
            float rake=g.range(.027f,.179f);
            if(hypotf(x+264,z+170)<1.34f || hypotf(x+264.84f,z+165.21f)<1.07f) break;
            float distance=hypotf(x+261.6f,z+166.8f);
            if(j==0 && width>.32f && distance<closest && length2(n)>1.11f && length2(n)<2.36f) {
                closest=distance;
                drift={x,y+.061f,z};
            }
            float axis=heading+sway+g.range(-.24f,.21f);
            rocks.fragment(g,"terrain.hills.shale",x,z,width,g.range(.313f,.537f),
                    axis,vein*g.range(.69f,1.14f),.105f,rake);
            if(j<5 && width>.107f && length2(n)<2.67f) {
                for(int a=0;a<3;a++) {
                    float u=width*cleavage.range(-1.32f,1.36f),v=width*cleavage.range(.573f,1.26f);
                    float X=x+u*cosf(axis)+v*sinf(axis),Z=z-u*sinf(axis)+v*cosf(axis);
                    float b=width*cleavage.range(.47f,1.11f);
                    rocks.deposit(cleavage,"terrain.hills.shale",X,Z,b,.77f*b,.93f*b,
                                  axis+cleavage.range(-.66f,.38f));
                }
                // Detached edge of a tilted leaf. Fracture scraps retain
                // its bearing and sink into the same soil plane.
                float span=width*.43f;
                for(float side:{-1.f,1.f}) {
                    float u=span*side,v=span*mantle.range(.84f,1.56f);
                    float X=x+u*cosf(axis)+v*sinf(axis),Z=z-u*sinf(axis)+v*cosf(axis);
                    rocks.fragment(mantle,"terrain.hills.shale",X,Z,span*mantle.range(.79f,1.53f),
                                   .51f,axis+.142f*side,vein*.939f,.132f,.141f);
                }
            }
            float s=width*g.range(-.66f,.72f);
            float d=width*g.range(.34f,.78f);
            x+=d*sinf(heading)+s*cosf(heading);
            z+=d*cosf(heading)-s*sinf(heading);
            if(g.chance(.54f)) rocks.grit(g,"terrain.hills.shale",x,z,width,heading+.21f);
        }
    }
    // Fine fragments fill the gaps between larger pockets.
    for(int i=0;i<3970;i++) {
        float x=-264+g.range(-5,11),z=-170+g.range(-3.8f,13.8f);
        if(hypotf(x+264,z+170)<1.37f || hypotf(x+264.84f,z+165.21f)<.94f) continue;
        float a=.03f+.16f*sq(g.unit());
        rocks.grit(g,"terrain.hills.shale",x,z,a,g.range(-.87f,.81f));
    }
    if(closest>20) throw std::logic_error("terrain: missing shale seam");
    return drift;
}

void inspect(World& w,BondStudy joints,V3 drift) {
    for(int frame:{108,648,1008,1038,1068,1296,1512,1583,1764})
        w.s.addCamera("terrain-film-"+std::to_string(frame),sampleFilm(frame));
    w.view("terrain-climb-face",{1,32,226},{77,59,-58},17);
    w.view("terrain-climb-oblique",{-10,16.65f,81.5f},{29,61,-39},28,3);
    w.view("terrain-climb-join",{-15,52,-9},{28,57,-53},36,3);
    w.view("terrain-climb-detail",{99,68,-18},{121,58,-39},27);
    w.view("terrain-bench-face",{27,72,-17},{39,60,-33},39);
    w.view("terrain-bench-oblique",{61.81f,74,-21},{59,65,-38},41);
    w.view("terrain-bench-join",{34,72,-27},{37,66,-32},39);
    w.view("terrain-bench-detail",{67,74,-31},{59.7f,68,-38},32);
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
    w.view("terrain-bank-face",{-127,68,-132},{-127,45,-77},38);
    w.view("terrain-bank-oblique",{-178,64,-101},{-142,46,-83},32);
    w.view("terrain-bank-join",{-92,55,-97},{-101,44,-85},42);
    w.view("terrain-bank-detail",{-164.42f,54.71f,-88.73f},{-155.67f,45.625f,-81.61f},43);
    w.view("terrain-stoa-face",{-65,24,48},{-64.41f,17.49f,42.8f},46);
    w.view("terrain-stoa-oblique",{-61.86f,18.65f,44.46f},{-64.41f,17.49f,42.8f},47);
    w.view("terrain-stoa-join",{-66.51f,18.94f,41.83f},{-64.41f,17.49f,42.8f},48);
    w.view("terrain-stoa-detail",{-63.52f,17.82f,43.45f},{-64.41f,17.49f,42.8f},45);
    w.view("terrain-step-face",{102.19f,4.23f,131.47f},{102.78f,3.26f,124.38f},45);
    w.view("terrain-step-oblique",{103.81f,4.12f,128.44f},{104.11f,2.54f,126.51f},46);
    w.view("terrain-step-join",{-87.51f,6.76f,121.67f},{-82,5.13f,115.14f},42);
    w.view("terrain-step-detail",{-145.11f,6.137f,118.91f},{-147.99f,4.61f,115.6f},40);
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
    V3 bond{-302,fields[0].y+fields[0].rise+fields[0].grade(-302),fields[0].contour(-302,1)+.43f};
    w.view("terrain-caps-face",bond+V3{.13f,.37f,3.43f},bond,32);
    w.view("terrain-caps-oblique",bond+V3{2.46f,.32f,.74f},bond,34);
    w.view("terrain-caps-join",bond+V3{-.69f,-.48f,1.38f},bond,36);
    w.view("terrain-caps-detail",bond+V3{-.419f,.861f,.46f},bond,48);
    V3 rut{-261,20.1082802f,62.1373672f};
    w.view("terrain-road-face",{-350,101,142},{-392,24,37},32);
    w.view("terrain-road-oblique",{-218,28,46},{-258,22,roadZ(-258)},29);
    w.view("terrain-road-join",{-202,21.25f,48},{-214,17,48},40);
    w.view("terrain-road-detail",rut+V3{.85f,1.28f,-1.8f},rut,55);
    V3 cape=tide(-354,195);
    w.view("terrain-cape-face",{595,1162,989},{-1268,81,762},46);
    w.view("terrain-cape-oblique",{-237,327,1735},{-788,45,713},33);
    w.view("terrain-cape-join",{138,3.17f,168.9f},{-986,42,677},14,6);
    w.view("terrain-cape-detail",{-557,58,977},{-956,49,861},21);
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
    w.view("terrain-throat-face",{18,138,336},{-2,-4,253},46);
    w.view("terrain-throat-oblique",{3,18,333},{-8,-6,257},26);
    w.view("terrain-throat-join",{7,14,240},{-29,-6.3f,249},27);
    w.view("terrain-throat-detail",{44,5.3f,202},{37,-4,209},31);
    w.view("terrain-buttress-face",{-709,62,899},{-780,34,852},33);
    w.view("terrain-buttress-oblique",{-734,53,824},{-777,36,849},32);
    V3 k=joints.key,h=joints.heel,t=joints.toe;
    w.view("terrain-key-face",k+V3{.025f,.13f,1.54f},k,42);
    w.view("terrain-key-oblique",k+V3{.68f,.18f,.57f},k,33);
    w.view("terrain-key-heel",h+V3{-1.06f,.53f,.72f},h,43);
    w.view("terrain-return-face",h+V3{-.61f,.91f,1.73f},h,49);
    w.view("terrain-return-oblique",h+V3{-.48f,.33f,.862f},h,43);
    w.view("terrain-return-join",h+V3{-.546f,.162f,.676f},h,51);
    w.view("terrain-return-detail",h+V3{-.68f,1.37f,.43f},h,52);
    w.view("terrain-key-toe",t+V3{.76f,.75f,1.43f},t,42);
    for(int i:{1,2,4,5}) {
        const char* tag=i==1?"face":i==2?"oblique":i==4?"join":"detail";
        V3 v=joints.detail[i];
        if(v.x==0) throw std::logic_error("terrain: missing fitted stone");
        V3 eye=i==1?V3{-.09f,.036f,.56f}:i==2?V3{.54f,.147f,.469f}:
               i==4?V3{-.36f,.15f,.511f}:V3{.184f,.149f,.437f};
        w.view(std::string("terrain-shims-")+tag,v+eye,v,43);
    }
    w.view("terrain-margin-face",{-236.57f,33.435f,30.42f},{-225,32.6f,17},51);
    w.view("terrain-margin-oblique",{-231.77f,44.1549835f,29.92f},{-225,32.5997849f,17},58);
    w.view("terrain-margin-join",{-227,42,37},{-237,27,20},44);
    w.view("terrain-margin-detail",{-231,32,25},{-236,28,18},49);
    w.view("terrain-toe-face",t+V3{-.23f,1.91f,2.86f},t,47);
    w.view("terrain-toe-oblique",t+V3{1.29f,.412f,.31f},t,36);
    w.view("terrain-toe-join",t+V3{-.66f,.274f,.56f},t,42);
    w.view("terrain-toe-detail",t+V3{.29f,.47f,.32f},t,43,7);
    // Oblique inspections across the same unscreened contact surfaces.
    V3 r=focus(-261.24f,roadZ(-261.24f)+.768f);
    w.view("terrain-shards-face",r+V3{1.191f,.28f,-.36f},r,32);
    V3 v=focus(-278.9f,roadZ(-278.9f)-1.72f);
    w.view("terrain-shards-oblique",v+V3{1.4f,.61f,1.27f},v,43);
    w.view("terrain-rut-face",r+V3{-.14f,1.83f,-.31f},r,47);
    w.view("terrain-rut-oblique",r+V3{1.7f,.56f,-.28f},r,35);
    w.view("terrain-rut-join",v+V3{-.47f,.812f,.87f},v,43);
    w.view("terrain-rut-detail",v+V3{.57f,.37f,.173f},v,46);
    V3 fan=focus(124.5f,-26.81f);
    w.view("terrain-shards-join",fan+V3{2.94f,1.138f,2.783f},fan+V3{0,.33f,0},39);
    w.view("terrain-fan-face",fan+V3{4,14,12},fan,42);
    w.view("terrain-fan-oblique",fan+V3{7,3.7f,4},fan,36);
    V3 lip=focus(124.1f,-24.36f);
    w.view("terrain-fan-join",lip+V3{-.2f,3.4f,2.8f},lip+V3{.28f,.2f,-.69f},41);
    w.view("terrain-fan-detail",lip+V3{1.28f,.88f,1.81f},lip,48);
    V3 shale=focus(-261.71f,-167.58f);
    w.view("terrain-shards-detail",shale+V3{.921f,.86f,1.582f},shale+V3{.407f,0,-.294f},48);
    w.view("terrain-cuts-face",{-155.3f,37.6f,-14},{-142,33.31f,-23.5f},38);
    w.view("terrain-cuts-oblique",{-51.37f,17.61f,22},{-59,16.53f,16},37);
    w.view("terrain-cuts-join",{-124,6.27f,121},{-132,3.18f,111},42);
    V3 lane=focus(99.49f,21.67f);
    w.view("terrain-cuts-detail",lane+V3{2.63f,3.6f,-6.77f},lane,41);
    V3 shelf=focus(-63.39f,24.1f);
    V3 foot=focus(-136.64f,-19.316f);
    V3 wing=focus(-161.32f,-72.2f);
    V3 track=focus(109.7f,129.7f);
    w.view("terrain-banks-face",shelf+V3{5.1f,1.79f,2.93f},shelf,42);
    w.view("terrain-banks-oblique",foot+V3{4.16f,2.3f,4.54f},foot,44);
    w.view("terrain-banks-join",wing+V3{-7,3.41f,-3.6f},wing,42);
    w.view("terrain-banks-detail",track+V3{1.661f,.739f,1.195f},track,46);
    w.view("terrain-shelf-face",cape+V3{-2,1.47f,7.9f},cape+V3{-.88f,.32f,.19f},32);
    V3 ws=tide(-690,1814),es=tide(595,2531);
    w.view("terrain-shelf-oblique",ws+V3{3,2.23f,10},ws+V3{0,.38f,0},28);
    w.view("terrain-shelf-join",es+V3{6,3.17f,10},es+V3{0,.61f,0},36);
    w.view("terrain-shelf-detail",{-117,2.63f,154},{-112,.05f,137.2f},31);
    // Look into the exposed edge from the open water as well as
    // across the top of the bench towards the fallen cap.
    w.view("terrain-lip-face",es+V3{-3,3.64f,21.1f},es+V3{.4f,.36f,2.41f},27);
    w.view("terrain-lip-oblique",es+V3{-11,1.72f,12.6f},es+V3{1,.49f,2.64f},23);
    w.view("terrain-lip-join",ws+V3{-8,1.79f,12.5f},ws+V3{.61f,.32f,1.19f},26);
    w.view("terrain-lip-detail",cape+V3{-.9f,1.06f,9.8f},cape+V3{1,.37f,2.71f},25);
    w.view("terrain-lee-face",{-752,38,1406},{-801,23,1617},33);
    w.view("terrain-lee-oblique",{-661,75,1502},{-799,31,1611},28);
    w.view("terrain-lee-join",ws+V3{-6.6f,3.7f,19},ws+V3{-1.2f,.46f,1.4f},32);
    w.view("terrain-lee-detail",es+V3{7.3f,7.69f,26.6f},es+V3{2,.21f,1.4f},28);
    w.view("terrain-rebate-face",{82,69,-7},{57.75f,60,-31},32);
    w.view("terrain-rebate-oblique",{12,66,-14},{37.8f,59,-31},38);
    w.view("terrain-rebate-join",{64,74,-31},{59.6f,65.8f,-40},35);
    w.view("terrain-rebate-detail",{35.47f,65,-24.64f},{38.01f,61.7f,-30.21f},42);
    V3 saddle=focus(62.6177f,-42.6618f),ledge{-224.29f,67.75f,-116.88f};
    w.view("terrain-socket-face",saddle+V3{1.98f,1.98f,3.34f},saddle,39);
    w.view("terrain-socket-oblique",saddle+V3{1.04f,.97f,1.19f},saddle,46);
    w.view("terrain-socket-join",ledge+V3{2.681f,2.91f,-.773f},ledge,36);
    w.view("terrain-socket-detail",ledge+V3{.87f,.853f,1.04f},ledge,49);
    w.view("terrain-base-face",{52.66f,26.86f,45.62f},{49.61f,18.82f,32.6f},39);
    w.view("terrain-base-oblique",{39.21f,22.31f,41.65f},{42.99f,16.91f,35.38f},42);
    w.view("terrain-base-join",{58.21f,21.71f,38.67f},{53.6f,17.62f,34.27f},38);
    w.view("terrain-base-detail",{40.79f,19.16f,36.4f},{42.18f,17.32f,35.2f},43);
    w.view("terrain-homes-face",{61,58,26},{65,25,-4},42);
    w.view("terrain-homes-oblique",{60.72f,34,-2.69f},{61.42f,26,-7.81f},41);
    w.view("terrain-homes-join",{68.5f,42,-7},{66,25,-7},45);
    w.view("terrain-homes-detail",{67.36808f,27.737406f,-5.704867f},{63.84808f,26.657406f,-5.704867f},41.3347f);
    w.view("terrain-shoulder-face",{136,89,12},{101,70,-54},30);
    w.view("terrain-shoulder-oblique",{70,93,-36},{119,78,-49},27);
    w.view("terrain-shoulder-join",{131,83,-38},{123,82,-48},31);
    w.view("terrain-shoulder-detail",{-10,16.65f,81.5f},{85,90,-80},9.1f);
    w.view("terrain-ascent-face",{48,28,23},{48,60,-41},45);
    w.view("terrain-ascent-oblique",{61,34,12},{64,76,-53},39);
    w.view("terrain-ascent-join",{80,44,-16},{104,78,-48},29);
    w.view("terrain-ascent-detail",{74,102,-39},{80,82,-67},28);
    w.view("terrain-works-face",{-87,10.82f,140},{-90,6,108},37);
    w.view("terrain-works-oblique",{-144,11.58f,141},{-143,6.6f,113},33);
    w.view("terrain-works-join",{102,6.5f,141},{102,2.81f,127},45);
    w.view("terrain-works-detail",{109.17f,4.44f,134.15f},{106.41f,3.38f,128.71f},47);
    w.view("terrain-gulch-face",{4,276,-401},{63,106,-906},28);
    w.view("terrain-gulch-oblique",{774,436,-594},{-313,164,-950},27);
    w.view("terrain-gulch-join",{-227,183,-641},{0,105,-827},23);
    w.view("terrain-gulch-detail",{117,208,-663},{0,92,-824},37);
    V3 bed;
    bearing(drift.x,drift.z,&bed);
    V3 normal=normalize(bed),across=normalize(V3{bed.z,0,-bed.x}),fall=cross(across,normal);
    w.view("terrain-drift-face",{-262,126.5f,-166},{-139,25,68},52,7);
    w.view("terrain-drift-oblique",drift+fall*2.16f+normal*2.92f+across*.84f,drift,42);
    w.view("terrain-drift-join",drift+fall*1.56f+normal*.89f+across*1.08f,drift,41);
    w.view("terrain-drift-detail",drift+fall*1.97f+normal*.87f-across*.94f,
           drift+fall*.38f,37);
    w.view("terrain-flake-face",drift+normal*1.29f+fall*.97f,drift,43);
    w.view("terrain-flake-oblique",drift+normal*.62f+across*.872f+fall*.38f,drift,43);
    w.view("terrain-flake-join",drift+normal*.66f+fall*.91f-across*.391f,drift+fall*.106f,48);
    w.view("terrain-flake-detail",drift+normal*.47f+fall*.59f+across*.167f,drift,47);
    w.view("terrain-shoal-face",{137.6f,3.15f,169.5f},{132,0,173},38,6);
    w.view("terrain-shoal-oblique",{129.1f,3.19f,166},{118,-2.1f,174},39,6);
    w.view("terrain-shoal-join",{133.7f,1.8f,170.7f},{129,-3,173},34);
    w.view("terrain-shoal-detail",{126.9f,2.5f,170},{126,-3.5f,171},30);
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
    for(float x=34;x<=54;x+=.25f)
        for(float z=x<=42?40:42;z<=44;z+=.25f) joint(x,z,14.88f);
    for(float x=55;x<=104;x+=.25f) {
        if(ground(x,-48)>=77 || ground(x,summitRecess+2)>=83 || ground(x,summitRecess)>=84)
            throw std::logic_error("terrain: south curtain at x="+std::to_string(x));
    }
    for(float x=64;x<=87;x+=.25f) {
        joint(x,-71,83.88f);
        joint(x,summitRecess,83.88f);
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
    workingEdges(rocks);
    cliffs(rocks);
    shoreline(rocks);
    ridgeBeds(rocks);
    V3 drift=outcrops(rocks);
    BondStudy joints=terraces(w,rocks);
    farmRoad(w,rocks);
    inspect(w,joints,drift);
}
const WorldModule module{"terrain",10,build};
} // namespace

} // namespace polis
