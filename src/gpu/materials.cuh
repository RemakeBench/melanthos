#pragma once

#include "trace.cuh"
#include "../terrain.hpp"
#include "../timber.hpp"

namespace polis::gpu {

// Linear albedo, perceptual roughness, metallic fraction, and fraction of
// diffuse energy transmitted through a thin surface. All lengths in metres.
struct Material {
    V3 color;
    float rough=.8f, metal=0, transmit=0;
};
DEV Material palette(Mat m) {
    switch(m) {
        case SOIL:       return {{.34f,.246f,.151f},.91f};
        case SAND:       return {{.65f,.537f,.359f},.90f};
        case SCRUB:      return {{.188f,.162f,.074f},.94f};
        case LIMESTONE:  return {{.59f,.493f,.376f},.76f};
        case CRAG:       return {{.338f,.291f,.226f},.89f};
        case WET_ROCK:   return {{.124f,.115f,.093f},.27f};
        case MARBLE:     return {{.823f,.769f,.677f},.42f};
        case PLASTER:    return {{.795f,.738f,.642f},.82f};
        case OCHRE:      return {{.635f,.354f,.122f},.79f};
        case MUD_BRICK:  return {{.411f,.241f,.132f},.89f};
        case TERRACOTTA: return {{.554f,.257f,.131f},.75f};
        case CERAMIC:    return {{.563f,.275f,.167f},.49f};
        case DRY_CLAY:   return {{.88f,.838f,.756f},.84f};
        case WOOD:       return {{.286f,.173f,.092f},.69f};
        case DARK_WOOD:  return {{.152f,.092f,.054f},.65f};
        case BARK:       return {{.157f,.105f,.065f},.91f};
        case BRONZE:     return {{.538f,.315f,.138f},.32f,.91f};
        case IRON:       return {{.179f,.154f,.127f},.47f,.87f};
        case GOLD:       return {{.941f,.649f,.242f},.24f,.99f};
        case RED_PAINT:  return {{.491f,.067f,.036f},.59f};
        case BLUE_PAINT: return {{.031f,.092f,.215f},.57f};
        case PIGMENT:    return {V3(.91f),.62f};
        case SKIN:       return {{.477f,.241f,.135f},.55f,.0f,.035f};
        case HAIR:       return {{.057f,.031f,.018f},.6f};
        case FUR:        return {{.53f,.458f,.353f},.86f,.0f,.071f};
        case LEATHER:    return {{.259f,.118f,.059f},.57f};
        case FABRIC:     return {{.839f,.794f,.701f},.9f,.0f,.095f};
        case ROPE:       return {{.438f,.283f,.151f},.93f};
        case SAIL:       return {{.834f,.71f,.514f},.91f,.0f,.26f};
        case LEAF:       return {{.165f,.208f,.074f},.63f,.0f,.27f};
        case GRASS:      return {{.341f,.293f,.099f},.76f,.0f,.3f};
        case RIND:       return {{.53f,.264f,.128f},.54f};
        case BULB:       return {{.63f,.32f,.16f},.41f};
        case PEEL:       return {{.892f,.627f,.369f},.57f,.0f,.58f};
        case FLAT:       return {V3(1),.89f};
        default:         return {V3(.53f),.77f};
    }
}

DEV V3 perturb(V3 n,V3 g,V3 ng) {
    V3 perturbed=normalize(n-(g-n*dot(g,n)));
    return dot(ng,perturbed)>.11f?perturbed:n;
}

// Oblique solid-noise lattices avoid axis-aligned squares on flat ground
// and walls. The reflection is its own transpose for transforming slopes.
DEV V3 skew(V3 p) { return p-V3((p.x+p.y+p.z)*(2.f/3.f)); }
DEV Noise field(V3 p,float frequency,float pixel) {
    float pass=smoothStep(1.05f,.16f,pixel*frequency);
    if(pass<=0) return {.5f,{}};
    Noise a=noiseGrad(skew(p)*frequency+V3(2.84f,7.15f,-.59f));
    return {.5f+(a.value-.5f)*pass,skew(a.grad)*pass};
}

// Angular inclusions pressed into the upper few millimetres of dust.
// Centres wander within a rotated lattice. Leave room for the lip of
// disturbed fines so each inclusion can be evaluated in a single cell.
DEV V3 chips(Material& m,V3 p,float pixel,float coverage,float frequency) {
    float pass=smoothStep(.29f,.054f,pixel*frequency);
    if(pass<=0 || coverage<=0) return {};
    float u=(.8f*p.x+.6f*p.z)*frequency;
    float v=(.8f*p.z-.6f*p.x)*frequency;
    uint32_t seed=hash32(__float2int_rd(u)*0x238afe11u+__float2int_rd(v)*0x5d842f1bu);
    float threshold=.84f*unit(seed);
    float exposed=pass*smoothStep(threshold,threshold+.16f,coverage);
    if(exposed<=0) return {};
    uint32_t bits=hash32(seed+1);
    float r=.078f+.202f*sq(unit(bits));
    float span=.485f-1.29f*r;
    float x=(phase(u)-.5f+span*((bits&255)*(2.f/255)-1))/r;
    float z=(phase(v)-.5f+span*(((bits>>8)&255)*(2.f/255)-1))/r;
    float skewed=unit(hash32(bits))-.5f;
    float a=x+skewed*z, b=1.32f*z-skewed*x;
    float d=fmaxf(fmaxf(fabsf(a),fabsf(b)),.76f*(fabsf(a)+fabsf(b)));
    float edge=smoothStep(1.28f,.48f,d)*exposed;
    float face=smoothStep(1.02f,.51f,d)*exposed;
    float chalk=unit(hash32(bits+17));
    m.color*=1-.21f*(edge-face);
    m.color=mix(m.color,mix(V3(.061f,.044f,.028f),V3(.648f,.567f,.464f),chalk),
                face*.78f);
    m.rough-=.13f*face;
    return V3(.8f*x-.6f*z,0,.6f*x+.8f*z)*(-.81f*face-.48f*(edge-face));
}

DEV V3 gravel(Material& m,V3 p,float pixel,float up,float density) {
    if(pixel>.073f) return {};
    Noise grit=field(p,14.6f,pixel);
    Noise grit2=field(p+V3(.012f*grit.value),47.f,pixel);
    Noise fines=field(p,174.f,pixel);
    float a=grit.value-.5f, b=grit2.value-.5f, c=fines.value-.5f;
    float coarse=smoothStep(.163f,.37f,b+.44f*a+.38f*c);
    m.color*=1+.25f*a+.42f*b+.59f*c+coarse*.143f;
    V3 g=grit.grad*.18f+grit2.grad*(.191f+.24f*coarse)+fines.grad*.283f;
    float scatter=saturate(density+1.19f*a)*smoothStep(.47f,.95f,up);
    V3 q=p+V3(.019f*a,0,.011f*b);
    g+=chips(m,q,pixel,scatter*.46f,9.12f);
    V3 sand=chips(m,V3(q.z,q.y,-q.x),pixel,scatter,27.7f);
    return g+V3(-sand.z,0,sand.x);
}

// Track the tide at the actual hit point. The three ground materials
// share this wash even where the centre of a triangle is above water.
DEV V3 sediment(Material& m,const Surface& h,float pixel,bool detail) {
    V3 p=h.p;
    float inlet=fractal(p*.072f,2)-.5f;
    V3 q=p+V3(3.4f,-.33f,-1.53f)*inlet;
    Noise shoal=field(q*V3(.58f,.97f,1),.48f,pixel);
    float bar=shoal.value-.5f;
    Noise eddy=field(p+V3(.163f*bar),1.68f,pixel);
    float drift=eddy.value-.5f;
    float flood=smoothStep(.45f,-.23f,p.y-.38f*inlet-.21f*drift);
    float depth=smoothStep(.06f,-.94f,p.y);
    float wash=smoothStep(.031f,.284f,p.y+.16f*drift+.23f*bar);
    float coarse=smoothStep(-.28f,.43f,1.17f*inlet+.66f*bar+.19f*drift+.55f*(1-h.normal.y));
    V3 wet=mix(V3(.213f,.176f,.132f),V3(.574f,.54f,.375f),depth);
    V3 dry=mix(V3(.298f,.215f,.138f),V3(.381f,.281f,.171f),wash);
    float silt=coarse*(.31f+.37f*depth+.32f*smoothStep(-2.1f,-5.14f,p.y));
    m.color=mix(dry,wet,flood)*mix(V3(1),V3(.383f,.491f,.478f),silt);
    m.rough=mix(.92f,.49f,flood)+.049f*coarse;
    // Fine sediment gathers on the lee side of the larger bars. Keep
    // the albedo modulation when looking through the sea interface.
    float pass=smoothStep(.145f,.023f,pixel)*depth;
    float rib=3.82f*(p.z+.18f*p.x)+1.44f*inlet+.84f*bar+.4f*drift;
    float s,c;
    __sincosf(TAU*rib,&s,&c);
    m.color*=1+.102f*bar+.244f*drift+.072f*pass*(s-.4f*s*c);
    if(!detail) return {};
    Noise crust=field(p,5.97f,pixel);
    m.color*=1+.386f*(crust.value-.5f);
    V3 g=shoal.grad*.067f+eddy.grad*.084f+crust.grad*.19f+V3(.18f,0,1)*(.124f*pass*c);
    return g+gravel(m,p,pixel,h.normal.y,.28f+.64f*coarse)*.79f;
}

// The prepared beds are separate meshes. The two sand floors are laid
// relative to their terrace datums. The potters' irregular walking
// surfaces carry the two exclusive soil mixes from potters.cpp.
enum class Bed { Natural, Square, Orchestra, Lane };

DEV Bed preparedBed(const Surface& h) {
    if(h.mat==SAND) {
        float datum=h.p.y-h.local.y;
        if(fabsf(datum-15)<.001f && fabsf(h.local.y)<.08f) return Bed::Square;
        if(fabsf(datum-34)<.001f && fabsf(h.local.y)<.32f) return Bed::Orchestra;
    } else if(h.mat==SOIL && h.p.x>=86 && h.p.x<=118 && h.p.z>=4 && h.p.z<=124 &&
              h.ng.y>.54f) {
        Tint t=tint(h.tint);
        if(t==0x9f999d || t==0xcbb294) return Bed::Lane;
    }
    return Bed::Natural;
}

// Short oblique slides across a path. A little powder rolls to either
// side and gathers in front of the hard skid. Keep the ridge inside the
// 625 mm cell even for the longest slide at a diagonal.
DEV V3 skid(Material& m,V3 p,V3 across,float pixel,float pressure,float grit) {
    if(pixel>=.068f) return {};
    float u=1.6f*p.x, v=1.6f*p.z;
    uint32_t h=hash32(__float2int_rd(u)*0x9b449f13u+__float2int_rd(v)*0x7d29a77bu);
    float amount=smoothStep(.068f,.012f,pixel)*smoothStep(-.11f,.11f,.064f+.54f*pressure-unit(h));
    if(amount<=0) return {};
    uint32_t s=hash32(h+1);
    V3 delta{phase(u)-.64f+.28f*(s&255)/255,0,phase(v)-.64f+.28f*((s>>8)&255)/255};
    float yaw=2.14f*(unit(s)-.5f);
    V3 crosswise=normalize(across+V3{-across.z,0,across.x}*yaw);
    V3 along{-crosswise.z,0,crosswise.x};
    float span=.054f+.071f*unit(hash32(s));
    float width=.014f+.021f*unit(hash32(s+1));
    float a=dot(delta,along)*.625f/span;
    float b=dot(delta,crosswise)*.625f/(width+.33f*pixel)+.53f*grit+.21f*sq(a);
    float d=sq(a)+sq(b);
    float scrape=smoothStep(1.17f,.26f,d)*amount;
    float lip=smoothStep(1.08f,.09f,fabsf(d-1.46f))*amount;
    m.color*=1+(.211f+.069f*a)*lip-.19f*scrape;
    m.rough+=.037f*lip-.084f*scrape;
    return (crosswise*b+along*(a*width/span))*(.361f*scrape-.196f*lip);
}

// The pressure of feet or a wheel sweeps out coarse material and polishes
// the harder earth below. Use the actual depressions in the packed surface.
__device__ __noinline__ V3 packedEarth(Material& m,const Surface& h,Bed bed,float pixel,bool detail) {
    V3 p=h.p;
    float drift=field(p,.234f,pixel).value-.5f;
    V3 q=p+V3(.31f,-.09f,.45f)*drift;
    Noise pool=field(q*V3(.69f,1.5f,1),1.42f,pixel);
    float patch=pool.value-.5f;
    float wear;
    float across=p.x;
    V3 slope{1,0,0};
    if(bed==Bed::Orchestra) {
        // The orchestra mesh already carries the sweeping arc, paths,
        // heel pressure and ridges of loose powder in its triangle tint.
        // Retain a little of the chalk accumulated in the low spots.
        float chalk=saturate(.49f-1.38f*patch-.84f*drift)-.5f;
        float packed=h.tint.x*(1+.116f*drift+.131f*patch-.156f*chalk);
        wear=smoothStep(.56f,.36f,packed);
        m.color*=V3(1.082f,1.018f,1.177f)*(1+.093f*drift+.204f*patch-.083f*chalk);
        m.color*=1-.126f*smoothStep(.412f,.254f,packed);
        V3 f=h.local;
        across=sqrtf(sq(f.x)+1.99f*sq(f.z)+.06f);
        slope=V3{f.x,0,1.99f*f.z}/across;
    } else if(bed==Bed::Square) {
        // Match the gauge and centre line in Square::earth. Let the pair
        // of ruts die away into the path to the eastern terrace.
        float z=p.z;
        float axle=-10+.218f*__sinf((z-72)*.41f)+.0047f*sq(78-z);
        float d=fabsf(p.x-axle);
        float rut=fabsf(d-.707f);
        float wheels=smoothStep(62,69,z)*smoothStep(.17f,.032f,rut);
        float crossing=fabsf(.56f*(p.x+10)+.829f*(z-69)+.96f*drift+.38f*patch);
        float walk=smoothStep(2.26f,.28f,crossing)*smoothStep(-12,-9,p.x);
        float lane=smoothStep(1.83f,.31f,d+.41f*drift+.3f*patch)*smoothStep(58,70,z);
        float print=smoothStep(-.002f,-.012f,h.local.y);
        wear=saturate(.49f*fmaxf(lane,walk)+.31f*wheels+.68f*print);
        float ridge=smoothStep(.002f,.007f,h.local.y)*smoothStep(.2f,.08f,rut)*lane;
        m.color*=V3(.81f,.721f,.981f)*(1+.179f*drift+.119f*patch+.101f*ridge);
        m.color*=mix(V3(1),V3(.723f,.646f,.604f),wear);
        across=p.x-axle;
        slope.z=-.089f*__cosf((z-72)*.41f)-.0094f*(z-78);
    } else {
        // Thresholds and the uphill walk shed clay dust into the joints.
        float edge=fabsf(p.x-102+.47f*drift+.121f*patch);
        float walk=fminf(edge,fabsf(p.z-48+.56f*drift));
        wear=smoothStep(1.97f,.11f,walk);
        m.color*=V3(.769f,.849f,1.267f)*(1+.202f*drift+.128f*patch);
        m.color*=mix(V3(1),V3(.826f,.811f,.792f),wear);
    }
    m.rough=.889f+.09f*patch-.15f*wear;
    if(!detail) return {};

    // Broken smears run with the traffic. Apply the same compression to
    // the slope as to the coordinates. Keep fines under the loose chips.
    Noise crumbs=field(p+V3(.029f*patch),12.35f,pixel);
    float grit=crumbs.value-.5f;
    float flakes=smoothStep(-.156f,.315f,.48f*patch+.39f*drift+grit);
    q=V3{across,.206f*p.x,.206f*p.z}+V3(.014f*grit+.03f*patch);
    Noise drag=field(q,29.8f,pixel);
    float slip=drag.value-.5f;
    float loam=smoothStep(-.298f,-.453f,grit+.64f*slip+.112f*patch);
    loam*=smoothStep(-.17f,.13f,patch+.68f*drift+.09f-.13f*wear);
    m.color*=mix(V3(1),V3(.703f,.688f,.706f),loam);
    m.color*=1+.124f*grit+(.097f+.452f*wear)*slip+.04f*(flakes-.5f);
    m.rough+=.042f*(flakes-.5f)-.069f*loam+.033f*slip;
    V3 g=crumbs.grad*(.217f+.51f*loam)+pool.grad*.036f;
    g+=(slope*drag.grad.x+V3{drag.grad.y,0,drag.grad.z}*.206f)*(.107f+.186f*wear);
    g+=skid(m,p,slope,pixel,wear,grit);
    float scatter=saturate(.415f+.42f*flakes+.56f*patch-.55f*wear);
    g+=gravel(m,p,pixel,h.normal.y,scatter)*(1.16f-.223f*wear);
    // Scattered fragments of the coarse fill show through the fines.
    V3 fill=chips(m,V3{-p.z,p.y,p.x}+V3(.024f*grit),pixel,scatter*.69f,6.05f);
    m.rough=clamp(m.rough,.48f,.98f);
    return g+V3{fill.z,0,-fill.x};
}

DEV V3 earth(Material& m,const Surface& h,float pixel,bool detail) {
    Bed site=preparedBed(h);
    if(site!=Bed::Natural) return packedEarth(m,h,site,pixel,detail);
    V3 p=h.p;
    float slope=smoothStep(.96f,.46f,h.normal.y);
    Noise sweep=field(p,.234f,pixel);
    float drift=sweep.value-.5f;
    if(h.mat==SAND) m.color*=V3(1.13f,1.034f,1.168f);
    m.color*=1+drift*.131f;
    m.color*=mix(V3(1),V3(.84f,.853f,.91f),slope);
    if(!detail) return {};
    V3 q=p+V3(.31f,-.09f,.45f)*drift;
    Noise patch=field(q*V3(.69f,1.5f,1),1.42f,pixel);
    float bed=patch.value-.5f;
    Noise crust=field(p+V3(.034f*bed),5.04f,pixel);
    float fines=crust.value-.5f;
    float dry=smoothStep(-.32f,.23f,.59f*drift+.77f*bed+.63f*fines);
    float loss=smoothStep(.11f,.43f,bed+.48f*fines+.12f*drift);
    m.color*=mix(V3(.86f,.801f,.749f),V3(1.015f,1.039f,1.062f),dry);
    float pit=smoothStep(-.21f,-.41f,fines+.38f*bed+.18f*drift);
    m.color*=1+.238f*fines+.112f*loss-.196f*pit;
    m.rough+=.067f*(dry-1)-.044f*loss;
    V3 grit=gravel(m,p,pixel,h.normal.y*smoothStep(.15f,.6f,h.tint.x),
                   .43f+.36f*(1-dry)+.19f*loss);
    V3 g=patch.grad*.083f+crust.grad*(.184f+.14f*loss+.19f*pit);
    return g*(1+.81f*slope)+grit*(.77f+.25f*loss+.41f*slope);
}

// The sea wears down the same rock that forms the spur and the broken
// fieldstones. Wetness follows the face through the splash zone. It
// cannot depend on whether the whole stone was placed below the tide.
DEV V3 bedrock(Material& m,const Surface& h,float pixel,bool detail) {
    V3 p=h.p;
    float up=saturate(h.normal.y);
    V3 dip(.194f,1,-.158f);
    float y=dot(p,dip);
    Noise bed=field({p.x*.59f,y,p.z*.61f},.69f,pixel);
    float band=bed.value-.5f;
    V3 q=p+V3(-.27f,.20f,.14f)*band;
    Noise fracture=field({q.x+.163f*q.y,.49f*q.y,q.z-.17f*q.y},2.36f,pixel);
    float split=fracture.value-.5f;
    float oxidised=smoothStep(-.31f,.32f,band+.48f*split+.086f*(1-up));
    // Mineral stains follow the dip. Let material exposed to the sun
    // bleach towards a cooler white on the upper arrises.
    m.color=palette(CRAG).color*h.tint;
    m.color*=mix(V3(.91f,.98f,1.113f),V3(1.042f,.932f,.783f),oxidised);
    m.color*=.981f+.094f*up+.209f*band+.13f*split;
    m.rough=.85f+.037f*oxidised;
    float wet=0;
    if(p.y<1.03f) {
        float salt=field(p,8.63f,pixel).value-.5f;
        float water=.214f+.246f*band-.22f*split+.18f*salt;
        wet=smoothStep(water+.202f,water-.09f,p.y);
        float bloom=smoothStep(.29f,.04f,fabsf(p.y-water-.19f));
        float algae=wet*smoothStep(.49f,-.32f,split+.38f*salt-.27f*up);
        m.color*=mix(V3(1),V3(.38f,.39f,.441f),wet)*(1+.133f*bloom);
        m.color*=mix(V3(1),V3(.56f,.652f,.482f),algae);
        m.rough=mix(m.rough,.297f+.092f*salt,wet);
    }
    if(!detail) return {};
    // Tilted bedding planes intersect narrow, near-vertical joints.
    // Open only parts of a joint, widening it through softer lenses.
    Noise lamina=field({p.x*.44f,y+.093f*split,p.z*.52f},6.43f,pixel);
    float layer=lamina.value-.5f;
    Noise flake=field(p+V3(.022f,-.031f,.016f)*layer,22.8f,pixel);
    float chip=flake.value-.5f;
    Noise sand=field(p+V3(.0042f*chip),79.2f,pixel);
    Noise pore=field(p,321.f,pixel);
    float grain=sand.value-.5f, pit=pore.value-.5f;
    V3 joint(.728f,.29f,-.662f);
    float fault=phase(dot(p,joint)+.437f*band+.085f*split+.035f*layer+.016f*chip+.006f*grain)-.5f;
    float open=smoothStep(-.028f,.214f,split-.57f*layer+.42f*chip+.19f*grain);
    float seam=open*smoothStep(.016f,.001f,fabsf(fault))*smoothStep(.039f,.006f,pixel);
    float lip=open*smoothStep(.05f,.013f,fabsf(fault))*(1-seam)*smoothStep(.087f,.013f,pixel);
    float soft=layer+.32f*chip+.21f*band+.19f*grain;
    float groove=smoothStep(-.129f,-.358f,soft);
    float lime=smoothStep(.147f,.356f,.64f*soft+.64f*chip+.46f*grain+.29f*pit);
    float holes=smoothStep(-.245f,-.411f,pit+.6f*grain+.48f*chip+.29f*layer);
    float erosion=groove*.61f+.39f*holes;
    m.color*=1+.183f*chip+.21f*grain+.184f*pit+.106f*lip-.49f*seam-.21f*groove;
    m.color*=mix(V3(1),V3(1.154f,1.19f,1.239f),lime)*(1-.344f*holes);
    m.rough=clamp(m.rough+.072f*erosion-.08f*lime+.054f*grain,.19f,.97f);
    V3 crack=fracture.grad;
    crack.y=.49f*crack.y+.163f*crack.x-.17f*crack.z;
    V3 strata=dip*lamina.grad.y+lamina.grad*V3(.44f,0,.52f);
    V3 g=crack*.116f+joint*(.56f*signNZ(fault)*seam)+strata*(.176f+.41f*groove);
    g+=flake.grad*(.252f+.224f*erosion)+sand.grad*.248f+pore.grad*(.169f+.25f*holes);
    return g*(1-.34f*wet);
}

// Dressed blocks follow the same dip. Finer translucent veins and
// less micro-relief for marble.
// Draw the iron-bearing seams of a marble block as fractured boundaries
// between crystal beds. They should stop, branch or disappear beneath
// the surface. A periodic layer would wrap around every drum in a row.
DEV V3 marbleFace(Material& m,V3 p,float pixel,float warm) {
    Noise bed=field(p*V3(.79f,1.26f,1)+V3(.093f,-.055f,.04f)*warm,3.31f,pixel);
    float a=bed.value-.5f;
    Noise curd=field(p+V3(.102f,.057f,-.037f)*a,9.22f,pixel);
    float b=curd.value-.5f;
    Noise fracture=field(p+V3(.022f*b),27.3f,pixel);
    Noise dust=field(p,128.f,pixel);
    Noise crystal=field(p,397.f,pixel);
    float c=fracture.value-.5f,d=dust.value-.5f,e=crystal.value-.5f;
    float line=a+.37f*b+.129f*c+.032f*d;
    float pass=smoothStep(.047f,.005f,pixel);
    float seam=smoothStep(.035f,.003f,fabsf(line))*pass;
    float branch=smoothStep(.024f,.002f,fabsf(line+.66f*b-.19f*c))*pass;
    float stain=smoothStep(-.12f,.245f,.81f*warm-.59f*b+.38f*c+.17f*d);
    float iron=stain*(.203f+.639f*seam+.351f*branch);
    float calcite=smoothStep(.149f,.022f,fabsf(line+.047f))*(1-seam)*(.41f+.59f*stain);
    m.color*=mix(V3(1),V3(.756f,.53f,.356f),iron);
    m.color*=1+.118f*b+.102f*c+.113f*d+.125f*e+.104f*calcite;
    m.rough=clamp(.416f+.107f*stain+.061f*c-.064f*calcite,.31f,.68f);
    return curd.grad*.019f+fracture.grad*.025f+dust.grad*.034f+
           crystal.grad*.04f+bed.grad*(.067f*signNZ(line)*seam*stain);
}

// Round and pit the dressed surface without darkening the whole block.
// Individual chips have a pale broken lip and a steeper wall in the pit.
DEV V3 limestonePits(Material& m,V3 p,float pixel,float wear,float bed) {
    if(pixel>.046f) return {};
    Noise flaw=field(p+V3(.017f*bed),36.2f,pixel);
    Noise fines=field(p,127.f,pixel);
    Noise pore=field(p,378.f,pixel);
    float a=flaw.value-.5f,b=fines.value-.5f,c=pore.value-.5f;
    float large=a+.45f*b+.22f*c+.149f*bed-.078f*wear;
    float pin=b+.33f*c+.28f*a-.057f*wear;
    float chip=smoothStep(-.329f,-.436f,large);
    float edge=smoothStep(-.244f,-.365f,large)*(1-chip);
    float pit=smoothStep(-.283f,-.386f,pin);
    float open=smoothStep(-.229f,-.377f,c+.27f*b);
    float erosion=.418f+.493f*wear;
    m.color*=fmaxf(.238f,1+.139f*a+.193f*b+.173f*c+
                  erosion*(.184f*edge-.413f*chip-.294f*pit-.221f*open));
    m.rough+=.105f*chip+.069f*pit;
    return flaw.grad*(.101f+erosion*(edge*.34f+chip*.229f))
          +fines.grad*(.116f+erosion*(.31f*pit+.192f*edge)) +pore.grad*(.123f+.216f*open);
}

DEV V3 masonry(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst,
                const Node* bounds) {
    bool marble=h.mat==MARBLE;
    V3 p=h.p;
    float base=1.47f;
    Noise mass=field(p,base,pixel);
    float warm=mass.value-.5f;
    if(marble) {
        m.color*=V3(1.02f,.963f,.891f)*(1+.189f*warm);
        return detail?marbleFace(m,p,pixel,warm):V3();
    }
    float salt=smoothStep(3.9f,1.34f,p.y-.48f*warm)*smoothStep(.18f,.85f,p.y);
    float value=luma(h.tint);
    V3 baseTint=mix(h.tint,V3(value),.61f);
    m.color=mix(V3(.582f,.457f,.339f),V3(.528f,.524f,.497f),salt*(.746f+.28f*warm));
    m.color*=baseTint*(.984f+.085f*warm);
    if(!detail) return {};
    V3 q=p+V3(.078f,-.163f,-.146f)*warm;
    Noise bed=field(q*V3(.71f,1.52f,.91f),4.8f,pixel);
    float a=bed.value-.5f;
    Noise flake=field(p+V3(.013f*a),15.1f,pixel);
    float b=flake.value-.5f;
    float up=saturate(h.ng.y);
    float rounded=smoothStep(.066f,.343f,up)*smoothStep(.999f,.844f,up);
    float arris=0;
    // For individual ashlar and paving meshes, the second nearest face
    // measures proximity to the edge. Batched steps supply real sloping
    // lips and darker recessed bed tints even within a single mesh.
    if(bounds && inst && maxcomp(bounds->hi-bounds->lo)<3.1f) {
        V3 d=minv(h.local-bounds->lo,bounds->hi-h.local);
        const Affine& inv=inst->inv;
        V3 scale2=inv.x*inv.x+inv.y*inv.y+inv.z*inv.z;
        d*=V3(rsqrtf(scale2.x),rsqrtf(scale2.y),rsqrtf(scale2.z));
        float edge=fmaxf(fminf(d.x,d.y),fminf(d.z,fmaxf(d.x,d.y)));
        arris=smoothStep(.081f+.026f*a,.011f,edge+.022f*b);
    }
    float recess=smoothStep(.719f,.494f,value+.097f*b);
    float crown=saturate(rounded+.71f*arris)*(1-.72f*recess);
    float contact=saturate(.29f*arris+.68f*recess+.23f*(1-up));
    float old=.66f*warm-.56f*a+.57f*b;
    float dust=smoothStep(.033f,.284f,old+.22f*contact);
    float pale=smoothStep(-.18f,-.362f,old-.116f*rounded);
    float rub=crown*smoothStep(-.166f,.17f,b+.33f*a+.262f);
    // The sheltered hollow of a worn flag holds beds of ochre and
    // grey grit. Broken shelves of pale stone survive between them.
    float hollow=up*smoothStep(1.008f,.541f,value)*(1-.84f*crown);
    float trapped=smoothStep(-.027f,.203f,.83f*warm+.91f*a+.513f*b+.094f*recess);
    float skin=smoothStep(-.112f,-.259f,.73f*a+.33f*warm-.687f*b);
    m.color*=mix(V3(1),V3(.749f,.771f,.822f),dust*(.72f+.46f*contact));
    m.color*=1-.187f*contact+.132f*pale+.173f*b;
    m.color*=mix(V3(1),V3(.396f,.427f,.537f),hollow*trapped);
    m.color=mix(m.color,V3(.634f,.506f,.345f)*baseTint,skin*hollow*.64f);
    m.color=mix(m.color,V3(.781f,.712f,.636f)*(.79f+.21f*value),.738f*rub);
    m.rough-=.23f*rub+.084f*smoothStep(.86f,1,up)*(1-dust);
    V3 g=limestonePits(m,p,pixel,saturate(rounded+arris+.254f*dust+.711f*hollow*trapped),b);
    m.rough=clamp(m.rough,.36f,.976f);
    return bed.grad*.046f+flake.grad*(.071f+.068f*dust)+g*(1-.224f*rub);
}

// On exposed slopes only the fissures retain fine soil. Contrast the
// bleached rocky crests with ochre dust and deeper, darker hollows.
DEV V3 hillside(Material& m,const Surface& h,float pixel,bool detail) {
    V3 p=h.p;
    float inland=smoothStep(360,850,-p.z);
    float high=smoothStep(208,474,p.y);
    float salt=1-smoothStep(.7f,6.f,p.y);
    float south=h.normal.z+.33f*h.normal.x;
    float drainage=fractal(p*.0087f,2)-.5f;
    V3 q=p+V3(18,-7,24)*drainage;
    Noise ledge=field(q*V3(.86f,1.38f,.61f),.073f,pixel);
    float beds=ledge.value-.5f;
    Noise patch=field(p+V3(-2,1,3)*beds,.357f,pixel);
    Noise bush=detail?field(p+V3(patch.value*.43f),1.53f,pixel):Noise{.5f,{}};
    Noise grain=detail?field(p+V3(.071f*bush.value),5.77f,pixel):Noise{.5f,{}};
    float v=bush.value-.5f, dust=grain.value-.5f;
    float broken=(patch.value-.5f)*.37f+v*.32f+dust*.22f;
    float exposure=1-h.normal.y+.143f*high+.33f*salt+.31f*drainage+.44f*beds;
    float bare=smoothStep(.19f,.67f,exposure+broken);
    float cover=smoothStep(-.24f,.31f,.129f-.133f*south-.29f*salt+
        1.04f*drainage-.68f*beds+broken*1.46f-.054f*high);
    float dry=saturate(.39f+.34f*south-1.08f*drainage+.82f*beds+.59f*broken);
    V3 shrub=mix(V3(.032f,.044f,.019f),V3(.102f,.11f,.043f),dry);
    V3 dirt=mix(V3(.124f,.084f,.035f),V3(.259f,.182f,.092f),dry);
    V3 stone=V3(.217f,.163f,.112f)*(.94f+.54f*beds+.72f*broken);
    V3 color=mix(mix(dirt,shrub,cover),stone,bare);
    float foliage=cover*(1-bare);
    // Deep, wooded ranges. Atmospheric extinction and in-scatter are
    // applied separately to all surfaces by the integrator.
    m.color=color*h.tint*(1-inland*.49f);
    float path=0,rut=0,verge=0;
    if(p.x<-194 && p.x>-932 && p.z>-37 && p.z<103) {
        float offset=p.z-farmRoadZ(p.x);
        if(fabsf(offset)<3.6f) {
            // Follow the actual wheel grooves in the cut, fading through
            // the stony drainage ditch into the same scrub as the banks.
            float d=fabsf(offset+.085f*(patch.value-.5f)+.04f*v);
            float breakUp=v*.48f+broken*.38f+dust*.31f;
            verge=smoothStep(1.29f,2.11f,d+breakUp);
            path=smoothStep(2.86f,1.76f,d+breakUp)*smoothStep(-194,-197,p.x)*smoothStep(-932,-927,p.x);
            float wheel=(d-.69f+.021f*dust)/(.19f+.084f*broken);
            rut=__expf(-sq(wheel))*(.87f+.34f*v);
            float lip=__expf(-sq((fabsf(wheel)-1.24f)/.58f));
            V3 track=mix(V3(.431f,.281f,.17f),V3(.149f,.097f,.05f),verge);
            track*=1-.255f*rut+.107f*lip+.31f*broken+.21f*v+.169f*dust;
            m.color=mix(m.color,track*h.tint,path);
            m.rough-=path*(.052f+.104f*rut);
        }
    }
    if(!detail) return {};
    float cleft=smoothStep(-.17f,-.39f,v+.55f*dust+.21f*beds);
    m.color*=1+(v*(.29f+.53f*foliage)+dust*.53f-.26f*cleft)*(1-path);
    m.rough-=.086f*bare;
    float density=mix(.29f+.37f*bare-.28f*foliage,.39f+.45f*verge-.16f*rut,path)+.71f*broken;
    V3 fine=gravel(m,p,pixel,h.normal.y,density);
    V3 relief=ledge.grad*.141f+patch.grad*.17f+bush.grad*(.26f+.23f*cleft)+grain.grad*.37f;
    return relief*(1-.79f*path)+fine*(1-.26f*path-.14f*rut);
}

DEV V3 groundSurface(Material& m,const Surface& h,float pixel,bool detail) {
    if(h.p.y<=.61f) return sediment(m,h,pixel,detail);
    V3 g=h.mat==SCRUB?hillside(m,h,pixel,detail):earth(m,h,pixel,detail);
    if(h.p.y<1.33f) {
        Material wet=m;
        V3 s=sediment(wet,h,pixel,detail);
        float f=smoothStep(.61f,1.33f,h.p.y);
        m.color=mix(wet.color,m.color,f);
        m.rough=mix(wet.rough,m.rough,f);
        g=mix(s,g,f);
    }
    return g;
}

// A cut follows the tree even when a mast rocks or a door turns.
// Use the placement tint for variation across repeated timbers. Triangle
// tints can change from face to face, even within a single drying check.
DEV float stock(const Instance* inst) {
    return inst?unit(hash32(inst->tint)):0;
}
DEV V3 modelGradient(const Instance* inst,V3 slope) {
    return inst?normal(inst->inv,slope)*length(slope):slope;
}

// Thin lime paint wears through at the friable edges of older coats.
// The fissure field is independent of the staining, so only parts of
// each hairline are open and the sloping returns share the same cracks.
DEV V3 limewash(Material& m,const Surface& h,float pixel,bool detail) {
    V3 p=h.p;
    bool brick=h.mat==MUD_BRICK;
    bool ochre=h.mat==OCHRE;
    Noise damp=field(p*V3(1,.68f,1),1.43f,pixel);
    float wash=damp.value-.5f;
    m.color*=ochre?V3(.93f,.801f,.668f):V3(.97f,.949f,.918f);
    m.color*=1+.207f*wash;
    if(!detail) return {};
    Noise patch=field(p+V3(-.21f,.07f,.131f)*wash,6.4f,pixel);
    float lime=patch.value-.5f;
    Noise edge=field(p+V3(.018f*lime),31.3f,pixel);
    Noise drag=field(p*V3(1,.31f,1)+V3(.017f*wash),18.2f,pixel);
    Noise sand=field(p,113.f,pixel);
    Noise pore=field(p,347.f,pixel);
    float chip=edge.value-.5f, streak=drag.value-.5f;
    float grain=sand.value-.5f, grit=pore.value-.5f;
    float old=.72f*wash+.60f*lime+.31f*streak+.39f*chip+.21f*grain+.139f*grit;
    float stain=smoothStep(-.02f,-.28f,old);
    float loss=smoothStep(-.28f,-.38f,old);
    float crown=smoothStep(-.18f,-.29f,old)*(1-loss);
    Noise fault=field(p*V3(1,.68f,1)+V3(.137f*lime+.028f*chip),3.32f,pixel);
    float line=fault.value-.5f+.058f*chip+.027f*grain+.012f*grit;
    float crack=smoothStep(.0097f,.0005f,fabsf(line))*smoothStep(.009f,.0011f,pixel);
    crack*=smoothStep(-.037f,-.246f,old);
    float flake=smoothStep(.218f,.358f,grain+.48f*grit+.49f*chip)*stain;
    if(!brick) {
        V3 under=ochre?V3(.336f,.186f,.091f):V3(.391f,.281f,.169f);
        m.color=mix(m.color,under*h.tint,loss*.91f);
        m.color=mix(m.color,V3(.724f,.607f,.442f)*h.tint,flake*.68f);
    }
    m.color*=mix(V3(1),V3(.91f,.832f,.758f),stain);
    m.color*=1+.122f*lime+.192f*chip+.134f*grain+.19f*grit-.623f*crack+.079f*crown;
    m.rough=clamp(m.rough+.092f*loss+.044f*grain,.59f,.99f);
    V3 g=patch.grad*.084f+edge.grad*.118f+drag.grad*V3(.061f,.019f,.061f)+
         sand.grad*.139f+pore.grad*.133f;
    g+=fault.grad*(signNZ(line)*crack*.37f);
    return g*(1+.81f*crown+.72f*loss);
}

// The impervious slip on finished ware takes a polish. Unfired pots
// keep the throwing lines and a powdery bloom. Fired tiles and freight
// jars carry patchy mineral salts on a rougher, iron-rich body.
DEV V3 pottery(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst,
              const Node* bounds) {
    bool dry=h.mat==DRY_CLAY, fired=h.mat==TERRACOTTA;
    V3 span=bounds?bounds->hi-bounds->lo:V3{};
    bool jar=fired && span.y>.24f && span.y>.87f*fmaxf(span.x,span.z);
    // The transport amphora is .710 m high and .386 m across, before
    // the placement scale. Other tall fired ware has its own treatment.
    bool cargo=jar && fabsf(span.y-.710f)<.014f &&
               fabsf(span.x-.386f)<.019f && fabsf(span.z-.386f)<.019f;
    float saltAir=jar?smoothStep(5.6f,2.75f,h.p.y):0;
    float batchKey=stock(inst);
    // Kiln colour and accumulated wear vary independently. Retain both
    // on a jar carried through a handoff or travelling on a rolling deck.
    float firing=cargo && inst ? unit(hash32(inst->tint^0x4b1e85d3u)):.5f;
    float trips=cargo && inst ? unit(hash32(inst->tint^0xdac98251u)):.5f;
    V3 p=h.local+V3(.714f,1.29f,-1.57f)*batchKey;
    Noise batch=field(p,5.71f,pixel);
    float kiln=batch.value-.5f;
    if(fired) {
        // A pale fired core and iron-rich slip. Low, open tile courses
        // dry in the sun; tall thrown jars retain more mineral deposits.
        V3 tint=mix(h.tint,V3(luma(h.tint)),jar?.47f:.29f);
        if(cargo) {
            V3 body=mix(V3(.502f,.207f,.127f),V3(.778f,.504f,.358f),firing);
            V3 slip=mix(V3(.55f,.259f,.163f),V3(.701f,.407f,.272f),batchKey);
            m.color=mix(body,slip,.279f)*tint*(1+.144f*kiln);
            m.color*=mix(V3(1),V3(1.02f,1.067f,1.116f),saltAir);
        } else if(jar) {
            m.color=mix(V3(.646f,.317f,.197f),V3(.641f,.361f,.244f),saltAir)*tint;
            m.color*=mix(V3(.989f,.928f,.894f),V3(1,1.04f,1.075f),batchKey)*(1+kiln*.147f);
        } else {
            // Retain the firing batch of each moulded tile. Pale streaks
            // from mineral runoff collect in patches across the courses.
            float weather=smoothStep(.13f,.405f,kiln+.52f*(tint.y-.73f));
            m.color=palette(TERRACOTTA).color*tint*(1+kiln*.316f);
            m.color=mix(m.color,V3(.698f,.524f,.33f)*tint,weather*.43f);
        }
    } else if(dry) {
        m.color=mix(m.color,V3(luma(m.color)),.32f);
        m.color*=1+.051f*kiln;
    } else m.color*=1+.21f*kiln;
    if(!detail) return {};
    Noise iron=field(p+V3(kiln*.027f),23.6f,pixel);
    Noise bloom=field(p,91.3f,pixel);
    Noise temper=field(p,384.f,pixel);
    float red=iron.value-.5f, slip=bloom.value-.5f, pit=temper.value-.5f;
    float salt=.59f*kiln+.69f*red+.58f*slip+.46f*pit;
    V3 g=iron.grad*.41f+bloom.grad*.66f+temper.grad*.79f;
    float up=saturate(h.normal.y);
    if(jar) {
        // Burnishing at the lip and a dusty belt where the cord rubs.
        // Mineral runoff follows gravity over the horizontal throwing
        // ridges. Specks of exposed temper collect in the deeper scores.
        float y=(h.local.y-bounds->lo.y)/span.y;
        float level=y+.019f*(kiln+red)+.004f*slip;
        float base=smoothStep(.26f,.054f,level);
        float lip=smoothStep(.904f,.977f,level)*(.39f+.61f*up);
        float rub=smoothStep(.081f,.01f,fabsf(level-.518f));
        // The two pulled straps rise clear of the .059 m neck. Respect
        // their attachment to the thrown wall, with a burnished patch
        // at thumb height. Little efflorescence survives frequent use.
        V3 local=h.local;
        float radius=sqrtf(sq(local.x)+sq(local.z));
        float rim=.077f+.076f*smoothStep(.807f,.724f,y);
        float strap=cargo?smoothStep(.728f,.777f,y)*smoothStep(rim-.009f,rim+.006f,radius):0;
        float pinch=strap*smoothStep(.769f,.833f,level)*smoothStep(.962f,.887f,level);
        float lash=(1-strap)*smoothStep(.046f,.009f,fabsf(level-.933f));
        Noise ridge=field(p*V3(.036f,1,.036f)+V3(.002f*red),79.f+batchKey*25,pixel);
        Noise score=field(p*V3(.029f,1,.029f)+V3(.0012f*(red+slip)),244.f,pixel);
        Noise drip=field(p*V3(1,.19f,1)+V3(.0028f*red),53.f,pixel);
        float thread=ridge.value-.5f, fine=score.value-.5f, wash=drip.value-.5f;
        float line=(thread+.37f*fine)*(1-strap);
        float run=smoothStep(.012f,.313f,wash-.31f*red+.36f*slip);
        float redSlip=smoothStep(-.016f,-.283f,.51f*kiln+.67f*red-.26f*wash+.311f*line);
        m.color*=mix(V3(1),V3(.869f,.743f,.714f),redSlip*.742f);
        m.color*=1+.133f*red+.103f*slip+.156f*pit+.153f*line-.105f*base+.14f*lip;
        g+=(ridge.grad*V3(.034f,.916f,.034f)+score.grad*V3(.021f,.831f,.021f))*(1-strap);
        g+=drip.grad*V3(.42f,.08f,.42f);
        if(!cargo) {
            float abrasion=saturate(.59f*base+.68f*rub+.57f*lip+.198f*run);
            float scatter=.64f*pit+.38f*slip+.32f*wash+.46f*fine+.138f*abrasion;
            float loss=smoothStep(.189f,.301f,scatter+.064f*saltAir-.094f*batchKey);
            float trace=smoothStep(.023f,.31f,salt*.53f+.41f*wash+.183f*abrasion);
            float layer=.086f*trace+.062f*run+.096f*abrasion+loss*(.361f+.281f*abrasion);
            m.color=mix(m.color,V3(.746f,.606f,.489f),layer);
            m.rough=clamp(.687f+.172f*trace-.17f*lip-.096f*rub-.07f*thread,.38f,.91f);
            return modelGradient(inst,g*(.072f+.041f*loss));
        }
        rub=smoothStep(.064f,.007f,fabsf(level-.531f))+
            .64f*smoothStep(.041f,.007f,fabsf(level-.351f));
        float abrasion=saturate(.49f*base+.76f*rub+.36f*lip+.42f*lash+.118f*run);
        // Packing abrades the two ridges on the belly. Stacked cargo
        // rubs along one shoulder and sea spray dries in isolated fans.
        float a,b;
        __sincosf(TAU*phase(7.61f*batchKey+firing),&a,&b);
        float side=(a*local.x+b*local.z)/fmaxf(radius,.018f);
        float mark=.601f+.174f*phase(4.85f*firing);
        float drift=.083f*kiln+.042f*red+.013f*wash;
        float shoulder=smoothStep(.184f,.018f,fabsf(level-mark+drift));
        float fieldWear=saturate(.47f+.41f*side+.81f*kiln+.361f*red);
        // Contact at the cane bands leaves a dull rubbed patch.
        // Restrict the pale bloom to one damp cheek. Crystals cling
        // in the deeper scores but wear away on a frequently held ear.
        float use=.26f+.69f*trips;
        float deposit=saturate(use*(.86f*abrasion+1.16f*shoulder*fieldWear)+.22f*saltAir*run);
        float grit=.718f*pit+.467f*slip+.196f*wash+.382f*fine+.164f*red;
        // Crystals in the spent slip break up its edge at close focus.
        Noise fleck=field(p+V3(.0003f*pit),1151.f,pixel);
        float crystal=fleck.value-.5f;
        grit+=.522f*crystal;
        float loss=smoothStep(.319f,.486f,grit+.191f*deposit+.067f*trips-.067f);
        float trace=smoothStep(.036f,.37f,.51f*salt+.332f*wash+.24f*deposit);
        float wheel=smoothStep(.177f,.351f,line+.096f*slip);
        float contact=pinch*(.91f+.47f*wash+.34f*pit);
        m.color*=mix(V3(1),V3(.744f,.675f,.623f),contact+.435f*lash);
        m.color*=1+.126f*line+strap*(.09f*red+.155f*pit+.161f*wash);
        float layer=.063f*trace+.029f*run+.059f*abrasion+.079f*wheel
                   +loss*(.147f+.283f*deposit)*(.43f+.57f*fieldWear);
        m.color=mix(m.color,V3(.718f,.566f,.427f),layer*(1-.863f*strap));
        m.color*=1+crystal*(.119f+.181f*loss);
        g+=fleck.grad*(.214f+.35f*loss);
        m.rough=clamp(.646f+.161f*trace-.137f*lip-.118f*rub-.063f*line-.239f*pinch-.081f*lash,.338f,.91f);
        return modelGradient(inst,g*(.072f+.041f*loss)*(1-.46f*pinch));
    }
    if(fired) {
        float deposit=salt-.058f*up;
        float trace=smoothStep(.115f,.319f,deposit);
        float salts=smoothStep(.296f,.393f,deposit);
        float scorch=smoothStep(-.064f,-.304f,salt);
        m.color*=mix(V3(1),V3(.84f,.867f,.914f),scorch);
        V3 chalk(.738f,.583f,.396f);
        m.color=mix(m.color,chalk,(.061f*trace+.484f*salts)*(1-.42f*up));
        m.color*=1+.127f*red+.119f*slip+.163f*pit;
        m.rough+=.11f*salts-.086f*red;
        return modelGradient(inst,g*(.102f+.028f*trace));
    }
    Noise turn=field(p*V3(.014f,1,.014f)+V3(red*.001f),81.f,pixel);
    float ridge=turn.value-.5f;
    Noise score=field(p*V3(.006f,1,.006f)+V3((slip+red)*.0007f),271.f,pixel);
    float thrown=(ridge+.6f*(score.value-.5f))*(1-up);
    float lip=smoothStep(.59f,.96f,up+.12f*red);
    m.color*=1+red*.072f+slip*.079f+pit*.13f+thrown*(dry?.299f:.135f)+lip*(dry?.165f:.066f);
    g+=turn.grad*V3(.014f,1.037f,.014f)+score.grad*V3(.006f,.74f,.006f);
    m.rough-=.061f*lip;
    if(dry) {
        m.color*=mix(V3(.956f,.891f,.837f),V3(1.013f,.959f,.913f),smoothStep(-.32f,.34f,salt));
        m.rough+=.084f*slip;
    } else {
        float rub=smoothStep(.204f,.339f,salt+.24f*ridge);
        float glaze=1-smoothStep(.07f,.55f,maxcomp(h.tint));
        m.color*=mix(V3(1),V3(1.142f,1.187f,1.231f),rub);
        m.rough+=.113f*red+.093f*rub-.106f*glaze;
    }
    return modelGradient(inst,g*(dry?.066f:.032f));
}

DEV V3 metalwork(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst,
                 const Node* bounds) {
    V3 p=h.local+V3(.54f,.97f,.43f)*stock(inst);
    bool bronze=h.mat==BRONZE, gold=h.mat==GOLD;
    Noise age=field(p,9.7f,pixel);
    float a=age.value-.5f;
    Noise hammer=field(p,71.5f,pixel);
    Noise spot=detail?field(p,341.f,pixel):Noise{.5f,{}};
    float b=hammer.value-.5f, c=spot.value-.5f;
    float stain=.43f*a+.46f*b+.48f*c-.046f*h.normal.y;
    float dark=smoothStep(-.19f,.24f,stain);
    float oxide=smoothStep(.236f,.352f,stain)*(gold?0.f:.68f);
    float polish=0;
    if(bounds && !gold && wood::pullSize(bounds->hi-bounds->lo)) {
        // The fingers lift the lower arc. Knocks thin the patina on
        // the proud lip of the plate behind the iron ring.
        float grip=smoothStep(-.008f,-.071f,h.local.y+.016f*b);
        float lip=smoothStep(.037f,.049f,length(h.local+V3(0,.012f,0))+.004f*c);
        polish=saturate(.24f+grip*.86f+lip*.36f);
        oxide*=1-.93f*polish;
        dark*=1-.87f*polish;
        m.color=mix(m.color,bronze?V3(.78f,.48f,.197f):V3(.311f,.264f,.228f),.82f*polish);
        m.metal-=.179f*polish;
        m.rough-=.093f*polish;
    }
    // Oiled iron, brown bronze with islands of deeper green oxidation,
    // burnished high points and a rougher response across the patina.
    V3 rust=bronze?V3(.071f,.089f,.062f):V3(.128f,.063f,.029f);
    m.color*=1-dark*(gold?.09f:.32f);
    m.color=mix(m.color,rust*h.tint,oxide);
    m.metal*=1-.96f*oxide;
    m.rough=clamp(m.rough+.121f*dark+.32f*oxide-.032f*(1-dark)+.087f*c,.19f,.89f);
    if(!detail) return {};
    return modelGradient(inst,(hammer.grad*.063f+spot.grad*(.075f+.19f*oxide))*(1-.49f*polish));
}

// Weight the projections by their alignment to the cloth, including
// folded hems and curved sacks. Avoid coarse bands where a projection
// would run nearly normal to the surface instead of along it.
DEV V3 fabricWeights(const Surface& h,const Instance* inst) {
    V3 w=inst?vector(inst->inv,h.normal):h.normal;
    w=w*w;
    return w*w/fmaxf(dot(w,w),1.e-8f);
}
// Alternate the raised thread at crossings.
DEV void weave(Material& m,V3& g,V3 w,V3 p,float pixel,bool sail) {
    float pitch=sail?.0036f:.00245f;
    float pass=smoothStep(.96f,.174f,pixel/pitch);
    if(pass<=0) return;
    V3 a=p*(PI/pitch),s,c;
    __sincosf(a.x,&s.x,&c.x);
    __sincosf(a.y,&s.y,&c.y);
    __sincosf(a.z,&s.z,&c.z);
    V3 rise=c*V3(c.z*w.y-c.y*w.z,c.x*w.z-c.z*w.x,c.y*w.x-c.x*w.y);
    V3 amount=(V3(1)-w+rise)*.5f;
    float yarn=dot(amount,V3(1)-2*s*s);
    m.color*=1+(.264f*yarn-.032f)*pass;
    m.transmit*=1-.64f*yarn*pass;
    g+=s*c*amount*(-.83f*pass);
}

DEV V3 textile(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst) {
    bool rope=h.mat==ROPE, sail=h.mat==SAIL;
    V3 p=h.local+V3(.69f,.741f,.36f)*stock(inst);
    Noise age=field(p,rope?19.f:4.43f,pixel);
    float fold=age.value-.5f;
    if(rope) m.color*=V3(.968f,1.071f,1.238f)*(.967f+.164f*fold);
    else {
        // Leave the folds and stitched edges to carry the larger value
        // changes. Lighter linen passes more light than dark wool.
        float linen=smoothStep(.21f,.846f,luma(h.tint));
        float thin=sail?.295f:.147f+.074f*linen;
        m.transmit=thin*(1+.093f*fold);
        m.color*=mix(V3(1),V3(1.014f,1.046f,1.111f),linen)*(1+.064f*fold);
    }
    if(!detail) return {};
    Noise stain=field(p+V3(.017f*fold),rope?56.f:17.7f,pixel);
    Noise slub=field(p,rope?233.f:153.f,pixel);
    Noise fibre=field(p,776.f,pixel);
    float dust=stain.value-.5f, tuft=slub.value-.5f, hair=fibre.value-.5f;
    float dirty=smoothStep(-.282f,-.484f,.36f*fold+.49f*dust+.54f*tuft+.31f*hair+.037f*h.normal.y);
    m.color*=mix(V3(1),V3(.881f,.826f,.745f),dirty);
    m.color*=1+(rope?.144f:.029f)*dust+(rope?.196f:.093f)*tuft+.317f*hair;
    m.rough=clamp(m.rough-.124f+.076f*dirty+.078f*tuft,.58f,.94f);
    V3 g=stain.grad*(rope?.065f:.01f)+slub.grad*(rope?.087f:.029f)+fibre.grad*.19f;
    if(pixel<.00065f) {
        Noise nap=field(p+V3(.00036f*hair),1860.f,pixel);
        m.color*=1+(nap.value-.5f)*(rope?.49f:.31f);
        g+=nap.grad*.176f;
    }
    if(rope) {
        // Geometry supplies the laid strands. A fine oblique binder
        // and shorter pale fibres run over each in an unbroken pattern.
        float pass=smoothStep(.0041f,.00073f,pixel);
        float a=TAU*(dot(p,V3(128.f,103.f,-87.f))+.336f*dust+.153f*tuft);
        float s,c;
        __sincosf(a,&s,&c);
        float braid=.52f-sq(.5f+.5f*s);
        m.color*=1+pass*(.56f*braid+.25f*tuft+.41f*hair);
        m.rough=clamp(m.rough-pass*.22f*braid,.48f,.97f);
        g+=V3(.714f,.564f,-.481f)*(-.58f*pass*c*(1+s));
    } else {
        V3 w=fabricWeights(h,inst);
        V3 crossed=p+V3(.0009f*dust+.00031f*hair);
        Noise a=field(crossed*V3(1,.072f,.072f),229.f,pixel);
        Noise b=field(crossed*V3(.072f,1,.072f),244.f,pixel);
        Noise c=field(crossed*V3(.072f,.072f,1),197.f,pixel);
        V3 u=V3(1)-w;
        float pick=dot(u,V3(a.value,b.value,c.value)-V3(.5f));
        float snag=smoothStep(.171f,.393f,pick+tuft*.46f+.14f*hair);
        m.color*=1+.134f*pick+.089f*snag;
        g+=V3(a.grad.x,b.grad.y,c.grad.z)*u*(.098f+.083f*snag);
        V3 warp=p+V3(.0057f*fold,-.0021f*dust,.0037f*fold)+V3(.0004f*tuft);
        weave(m,g,w,warp,pixel,sail);
        m.transmit=clamp(m.transmit*(1-.138f*snag-.199f*dirty),.029f,.454f);
    }
    return modelGradient(inst,g);
}

// Small-scale sheen variation breaks the broad specular lobes on
// exposed skin. Follow the lay of a coat down and back along the animal.
DEV V3 hide(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst) {
    bool fur=h.mat==FUR;
    V3 p=h.local+V3(.307f,.728f,-1.051f)*stock(inst);
    Noise tone=field(p,fur?11.3f:16.7f,pixel);
    float a=tone.value-.5f;
    if(fur) {
        m.color*=V3(1.018f,1.045f,1.087f)*(1+.232f*a);
        if(!detail) return {};
        V3 width(.91f,.197f,1);
        V3 q(p.x,p.y*.856f+p.z*.517f,p.z*.856f-p.y*.517f);
        Noise tuft=field(q*width+V3(.016f*a),72.f,pixel);
        float arc=.0018f*(tuft.value-.5f)+.0021f*a;
        Noise patch=field(q*V3(.91f,.128f,1)+V3(arc),297.f,pixel);
        Noise hair=field(q*V3(.91f,.093f,1)+V3(arc),819.f,pixel);
        float b=tuft.value-.5f,c=patch.value-.5f,d=hair.value-.5f;
        float tip=smoothStep(.182f,.392f,c+.71f*d+.24f*b);
        m.color*=1+.317f*b+.418f*c+.457f*d+.232f*tip;
        m.rough=clamp(.782f+.159f*b-.18f*tip,.491f,.911f);
        V3 g=tuft.grad*width*.143f+patch.grad*V3(.176f,.025f,.193f)
             +hair.grad*V3(.192f,.018f,.211f);
        return modelGradient(inst,{g.x,.856f*g.y-.517f*g.z,.517f*g.y+.856f*g.z});
    }
    m.color*=mix(V3(.863f,.858f,.923f),V3(1.124f,1.069f,1.032f),.5f+a);
    m.rough=clamp(.626f+.144f*a,.471f,.741f);
    if(!detail) return {};
    Noise pore=field(p,612.f,pixel);
    Noise line=field(p*V3(.481f,1,.791f),141.f,pixel);
    Noise cell=field(p,1457.f,pixel);
    float b=line.value-.5f,c=pore.value-.5f,d=cell.value-.5f;
    float mark=smoothStep(-.19f,-.386f,c+.44f*d+.29f*b);
    m.color*=1+.092f*b+.106f*c+.079f*d-.067f*mark;
    m.rough+=.096f*b+.059f*mark;
    return modelGradient(inst,line.grad*V3(.016f,.032f,.025f)+
                         pore.grad*(.062f+.097f*mark)+cell.grad*.053f);
}

// Work in metres along a single member, including when a stock mesh has
// been stretched for a particular joint. The transformed basis doubles
// as the inverse for taking slopes back to the lighting frame.
DEV V3 timber(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst,
              uint32_t tri,wood::Lookup map) {
    V3 X(1,0,0),Y(0,1,0),Z(0,0,1);
    V3 p=h.local;
    float seed=stock(inst);
    float bearing=0,edge=0,grip=0,board=0;
    if(inst && map.fittings && tri!=NONE) {
        wood::Fitting fitting=map.fittings[h.id];
        auto piece=map.pieces[map.slots[tri+fitting.offset]];
        Affine pose=inverse(inst->inv);
        V3 scale(length(pose.x),length(pose.y),length(pose.z));
        V3 size=piece.halfSize*scale;
        V3 a=piece.axis;
        float reach=piece.halfLength*length(vector(pose,a));
        // An almost cubic source block can be instanced as a long rail.
        if(maxcomp(absv(a))>.9999f && maxcomp(size)>reach*1.18f) {
            reach=maxcomp(size);
            a=size.y==reach ? V3(0,1,0) : size.x==reach ? V3(1,0,0) : V3(0,0,1);
        }
        Y=normalize(vector(pose,a));
        V3 localX=cross(a,fabsf(a.z)>.9f?V3(0,1,0):V3(0,0,1));
        Z=normalize(cross(vector(pose,localX),Y));
        X=cross(Y,Z);
        V3 d=p-piece.centre;
        V3 q=vector(pose,d);
        p={dot(q,X),dot(q,Y),dot(q,Z)};
        V3 key=piece.centre+piece.halfSize*V3(1.3f,3.7f,4.6f);
        seed=phase(seed+dot(key,V3(8.396f,4.337f,7.836f)));
        if(detail) {
            float end=fmaxf(0,reach-fabsf(p.y));
            float seat=fminf(reach*.43f,.126f);
            bearing=smoothStep(seat+.001f,0,end);
            // The second closest plane measures distance to an arris.
            V3 plane=(piece.halfSize-absv(d))*scale;
            float rim=fmaxf(fminf(plane.x,plane.y),fminf(plane.z,fmaxf(plane.x,plane.y)));
            edge=smoothStep(fminf(mincomp(size)*.63f,.018f),.0003f,rim);
            // Projected upper face of a plank. Reserve the longer drag
            // marks for broad, flat boards rather than upright joinery.
            board=smoothStep(.68f,.987f,h.ng.y)*smoothStep(.57f,.17f,fabsf(Y.y))*
                  smoothStep(.087f,.321f,reach);
            if(fitting.grip.z!=0) {
                V3 thumb=(h.local-fitting.grip)*scale;
                thumb.y+=.063f;
                grip=length(thumb*V3(9.5f,8.1f,33.f));
                grip=smoothStep(1.16f,.42f,grip);
            }
        }
    }
    V3 origin(seed*3.19f,.73f-seed,seed*5.33f);
    Noise curl=field(p*V3(1,.66f,1)+origin,8.3f,pixel);
    float knot=smoothStep(.678f,.948f,curl.value);
    float bend=.009f*(curl.value-.5f)+.018f*knot;
    V3 warped=p+origin+V3(bend,0,-.72f*bend);
    Noise cut=field(warped*V3(1,.058f,1),37.f,pixel);
    float grain=cut.value-.5f;
    float tone=.934f+.34f*grain-.21f*knot;
    if(!detail) { m.color*=tone; return {}; }

    float end=smoothStep(.59f,.94f,fabsf(dot(Y,h.ng)));
    float side=1-end;
    V3 q=warped+V3(.0035f,0,.0028f)*grain;
    Noise fibre=field(q*V3(1,.035f,1),168.f,pixel);
    Noise splinter=field(q*V3(1,.054f,1),476.f,pixel);
    Noise gouge=field(warped*V3(1,.63f,1),61.f,pixel);
    Noise pore=field(p+origin,307.f,pixel);
    float wear=gouge.value-.5f,f=fibre.value-.5f,s=splinter.value-.5f,burr=pore.value-.5f;
    float split=smoothStep(-.272f,-.391f,f+.17f*grain+.37f*s+.14f*wear-.063f*bearing);
    float checks=smoothStep(-.219f,-.341f,s+.22f*f+.11f*burr);
    float old=.58f*wear+.28f*grain+.37f*f+.5f*s+.29f*burr;
    float bleach=smoothStep(.018f,.332f,old+.105f*h.ng.y+.067f*bearing);
    float rub=saturate(grip*(.964f+.72f*old)+.46f*edge+.14f*bearing);
    float scuff=smoothStep(.015f,.283f,old+.33f*edge+.166f*grip)*rub;
    m.color*=mix(V3(.948f),V3(1.093f,1.186f,1.421f),bleach);
    if(h.mat==DARK_WOOD) {
        float rubbed=smoothStep(.068f,.303f,old+.09f*h.ng.y+.132f*edge);
        m.color=mix(m.color,V3(.323f,.236f,.147f)*h.tint,.235f*rubbed);
    }
    m.color=mix(m.color,V3(.375f,.243f,.136f)*h.tint,scuff*.52f);
    tone+=side*(.42f*f+.51f*s)+.165f*wear+.276f*burr;
    tone*=1-side*(.37f*split+.35f*checks)-.14f*bearing*(1-edge);
    tone*=1+.42f*scuff+.17f*grip-.109f*grip*(1-scuff);
    V3 g=(cut.grad*.092f+fibre.grad*(.164f+.23f*split)+splinter.grad*.153f)
          *V3(side,.054f*side,side)+gouge.grad*.064f+pore.grad*.096f;
    if(board>0) {
        // Worn paths are waxier, with warm grime at the shoulders.
        // New scrapes reveal straw-coloured fibres around a dark cut.
        Noise brush=field((p+origin)*V3(1,.52f,1),6.33f,pixel);
        Noise drag=field((p+origin+V3(.15f*bend))*V3(1,.051f,1),47.f,pixel);
        float track=brush.value-.5f;
        float traffic=board*smoothStep(-.194f,.248f,track+.25f*wear+.162f*edge-.23f*bearing);
        float nick=drag.value-.5f+.082f*wear+.08f*f+.051f*s;
        float broken=smoothStep(.062f,.231f,.52f*track+.39f*grain+.34f*f+.39f*wear+.23f*edge);
        float pass=board*broken*smoothStep(.011f,.0012f,pixel);
        float dent=pass*smoothStep(.074f,.016f,fabsf(nick));
        float lift=pass*smoothStep(.108f,.058f,fabsf(nick-.062f))*(1-dent);
        float stain=board*smoothStep(-.143f,-.321f,track+.51f*wear+.2f*f-.066f*bearing);
        m.color*=mix(V3(1),V3(.691f,.636f,.599f),stain);
        m.color=mix(m.color,V3(.43f,.313f,.204f)*h.tint,.18f*traffic+.263f*lift);
        tone*=1+.069f*traffic+.294f*lift-.441f*dent;
        g+=drag.grad*V3(1,.051f,1)*(signNZ(nick)*(.34f*dent+.157f*lift));
        rub=saturate(rub+.413f*traffic);
    }
    if(pixel<.00115f) {
        Noise husk=field((q+V3(.00056f*(s+wear)))*V3(1,.092f,1),961.f,pixel);
        Noise grit=field(p,2236.f,pixel);
        float pore=smoothStep(-.18f,-.374f,husk.value-.5f+.23f*s+.35f*burr);
        tone+=.55f*(husk.value-.5f)+.32f*(grit.value-.5f)-.34f*pore*side;
        g+=husk.grad*V3(.146f,.013f,.146f)+grit.grad*.089f;
    }

    // Rings continue around corners without resetting at the boundaries
    // of a repeated texture. Stagger the heart and drying checks per cut.
    float pass=smoothStep(.0038f,.00063f,pixel);
    if(pass>0) {
        V3 r(p.x+bend+.069f*(seed-.5f),0,.939f*p.z-.61f*bend+.048f*(phase(7*seed)-.5f));
        float rad=length(r);
        float angle=TAU*(rad*(147.f+38.f*seed)+grain*.61f+wear*.27f+.26f*knot);
        float sap,delta;
        __sincosf(angle,&delta,&sap);
        float ring=sq(.5f+.5f*sap);
        float weight=pass*(.31f+.69f*end);
        tone*=1+(.064f-.25f*ring)*weight;
        g+=normalize(r)*(.152f*weight*delta);
        if(end>0) {
            float a=r.x+(1.7f*seed-.85f)*r.z+wear*.003f;
            float b=r.z-(.773f-seed)*r.x+(f+wear)*.0022f;
            float taper=smoothStep(.002f,.048f,rad);
            float seam=smoothStep(.0019f,.00016f,fminf(fabsf(a),fabsf(b)));
            tone*=1-end*pass*(.102f+.74f*seam*taper);
        }
    }
    m.color*=fmaxf(tone,.085f);
    m.rough=clamp(m.rough+.11f*bleach+.08f*split-.11f*grain-.33f*rub,.32f,.91f);
    return (X*g.x+Y*g.y+Z*g.z)*(1-.44f*rub);
}

// The loom meshes start at the fulcrum and carry a .775 m paddle at
// the positive end of Y. The last .75 m enters the water on each drive.
// A thin specular film persists on the blade through the return while
// broken rivulets end on the shaft. Use the current height of the toe
// to drain the shoulder as it lifts, without restarting at a cycle seam.
DEV V3 bladeFilm(Material& m,const Surface& h,const Instance* inst,float pixel,
                 bool detail,float dip,float retained,float margin) {
    float active=smoothStep(.27f,.109f,dip);
    if(active<=0) return {};
    V3 p=h.local+V3(.688f,.34f,-1.007f)*stock(inst);
    Noise runoff=field(p*V3(1,.126f,1),41.f,pixel);
    Noise amber=field(p+V3(.008f*(runoff.value-.5f)),12.f,pixel);
    float a=runoff.value-.5f,b=amber.value-.5f;
    float shoulder=dip+.14f*a+.053f*b;
    float out=smoothStep(.088f,-.053f,shoulder);
    float wet=saturate(out*retained+.262f*smoothStep(.16f,.31f,a-.7f*b));
    wet*=smoothStep(.198f,.094f,shoulder);
    wet=fmaxf(wet,smoothStep(.178f,.02f,h.p.y+.116f*a+.098f*b));
    wet*=active;
    float rubbed=smoothStep(.046f,.009f,margin+.039f*a)*active;
    float film=smoothStep(.008f,.82f,wet);
    m.color=mix(m.color,V3(.453f,.306f,.169f)*h.tint,.613f*rubbed);
    m.color*=mix(V3(1),V3(.46f,.411f,.4f),wet)*(1+active*(.307f*a+.22f*b)+.131f*rubbed);
    m.rough=clamp(mix(m.rough,.213f+.16f*a+.117f*b,film),.142f,.894f);
    if(!detail) return {};
    Noise runs=field(p*V3(1,.089f,1),187.f,pixel);
    Noise drops=field(p+V3(.003f*a),156.f,pixel);
    float bead=smoothStep(.231f,.364f,drops.value-.5f+.183f*a);
    float streak=smoothStep(.043f,.281f,runs.value-.5f+.29f*a-.187f*b);
    m.color*=1+wet*(.166f*streak+.131f*(runs.value-.5f)+.106f*bead);
    m.rough+=wet*(.165f*streak-.046f*bead);
    return modelGradient(inst,(runoff.grad*V3(.061f,.009f,.061f)+
           runs.grad*V3(.083f,.008f,.083f)+drops.grad*(.41f*bead))*(active*(1-.49f*wet)));
}

// Both shell and paint mesh follow one of the two moulds in Lines.
// The floor does not reach the water, nor the frame assembly the two
// stem heads in this basis. Also excludes long unrelated roof timbers.
DEV bool merchantPlate(V3 up,V3 span,const Node* bounds) {
    bool large=fabsf(span.y-19.f)<.32f && fabsf(span.z-5.76f)<.42f;
    bool small=fabsf(span.y-9.36f)<.21f && fabsf(span.z-2.72f)<.24f;
    return up.x>.96f && (large || small) && bounds->lo.x<.11f &&
           bounds->hi.x>.69f && bounds->lo.y<-.44f*span.y && bounds->hi.y>.44f*span.y;
}

// Shells and painted bands have Y along the keel. The merchant's local
// X points up and the galley's points down, including her port reflection.
// Detect their different sections and separate upper works before using
// height. Only fresh wetting responds to the world water level.
DEV V3 marineWear(Material& m,const Surface& h,float pixel,bool detail,
                  const Instance* inst,const Node* bounds) {
    if(!bounds || !inst || h.p.y>7.f) return {};
    V3 span=bounds->hi-bounds->lo;
    if(span.y<1.f) return {};
    V3 up=normalize(inst->inv.y);
    if(span.y<8.4f) {
        if((h.mat!=WOOD && h.mat!=DARK_WOOD) || h.p.y>1.16f) return {};
        float reach=bounds->hi.y;
        if(span.x<.137f && span.z>.174f && span.z<.203f &&
           reach>3.f && reach<3.41f && bounds->lo.y<-1.18f) {
            float d=reach-h.local.y;
            if(d>1.08f) return {};
            float toe=h.p.y+up.y*d-up.x*h.local.x-up.z*h.local.z;
            float drain=smoothStep(.028f,.248f,toe);
            float hold=1-.218f*drain*smoothStep(.109f,.814f,d);
            return bladeFilm(m,h,inst,pixel,detail,d-.794f,hold,
                             fminf(d,.094f-fabsf(h.local.z)));
        }
        // Two individually fitted quarter rudders on the galley, and
        // the merchant pair batched in one slanted local stock frame.
        bool steer=span.x<.32f && span.z>.46f && span.z<.524f && reach>4.3f &&
                   reach<4.8f && up.y<-.82f && bounds->lo.y>0;
        bool pair=span.x>3.1f && span.z>3.6f && bounds->hi.z<-1.27f &&
                  bounds->lo.y>2.f && up.y>.68f && up.z>.482f;
        if(!steer && !pair) return {};
        float y=steer ? 3.211f-.881f*h.local.y :
                        dot(h.local,V3(0,.803842f,.594843f));
        return bladeFilm(m,h,inst,pixel,detail,y-.349f,.82f,
                         steer?.245f-fabsf(h.local.z):.21f);
    }
    if(fabsf(up.x)<.96f || span.z<1.71f) return {};
    // Each galley side spans the stem and the central run of strakes.
    // Its separate deck and oar rails do not extend down to the keel.
    bool galley=up.x<0 && span.y>33 && span.y<36 && span.z<2.25f &&
                bounds->lo.y<-16.8f && bounds->hi.y>16.8f && bounds->hi.x>.82f;
    bool trader=merchantPlate(up,span,bounds);
    if(!galley && !trader) return {};
    float orientation=signNZ(up.x);
    float y=h.local.x*orientation;
    float bank=signNZ(h.local.z);
    float outward=dot(h.ng,normal(inst->inv,V3(0,0,bank)));
    float hull=smoothStep(.078f,.43f,outward)*smoothStep(.938f,.45f,fabsf(h.ng.y));
    if(hull<=0) return {};
    bool small=span.y<13;
    float H=small?.51f:1.f;
    float length=galley?17.24f:small?4.68f:9.5f;
    float t=clamp(h.local.y/length,-1.f,1.f),k=t*t;
    bool livery=trader && bounds->lo.x>-.9f*H;
    float rise,slope;
    if(galley) {
        float run=saturate((fabsf(h.local.y)-12.f)/5.24f);
        float kick=run*run*(t<0?1.67f:1.082f);
        rise=kick*run;
        slope=3*kick*signNZ(t)/5.24f;
    } else {
        rise=H*(.31f*k+(.82f-.12f*t)*sq(k*k));
        slope=H*t*(.62f+(6.56f-1.08f*t)*k*k*k)/length;
    }
    // Unbend plate scratches and salt along seams. The tide is measured
    // before unbending so it cannot curve up onto a high stem.
    V3 q={y-rise,h.local.y,h.local.z};
    float v=q.x/H;
    // The inset eye and its bedding share the livery mesh. Neither is
    // an open plank seam. Keep deposits off its raised rim and pupil.
    if(livery) {
        float eye=smoothStep(.112f,.078f,fabsf(t-.778f))*smoothStep(.295f,.203f,fabsf(v-1.24f));
        hull*=1-eye;
        if(hull<=0) return {};
    }
    V3 p=q+V3(1.138f,-.33f,2.37f)*stock(inst);
    float broad=field(p*V3(1,.54f,.68f),2.37f,pixel).value-.5f;
    float drag=field(p*V3(1,.148f,.29f),11.1f,pixel).value-.5f;
    float line=y+.154f*broad+.082f*drag;
    float tide=smoothStep(.427f,.029f,h.p.y+.209f*broad+.247f*drag)*hull;
    bool paint=h.mat==RED_PAINT || h.mat==BLUE_PAINT || h.mat==PIGMENT;
    float wood=paint?0:smoothStep(.157f,.52f,luma(h.tint));
    float age=.7f*broad+.57f*drag;
    float salt=smoothStep(.643f,.038f,line/H)*hull;
    V3 g;
    if(detail) {
        Noise sand=field(p*V3(1,.174f,.43f)+V3(.004f*drag),68.f,pixel);
        Noise flake=field(p,202.f,pixel);
        Noise run=field(p*V3(.136f,1,.49f)+V3(.0021f*broad),36.5f,pixel);
        float cut=sand.value-.5f,burr=flake.value-.5f,streak=run.value-.5f;
        // Capillary streaks down from fastenings at the frame stations.
        float pitch=galley?.858f:length/16;
        float z=h.local.y+(galley?.012f:0);
        float station=fabsf(z-pitch*roundf(z/pitch));
        float nail=smoothStep(.064f,.007f,station+.037f*streak)*smoothStep(.05f,.006f,pixel);
        float seam=galley?fminf(fabsf(v-.034f),fabsf(v-.254f)):
                          fminf(fabsf(v),fminf(fabsf(v-.255f),fabsf(v-.48f)));
        // Pitch and abraded arrises follow the upper merchant strakes
        // above the two wales. Their spacing tightens near the rail.
        if(trader && v>.51f) {
            float u=clamp(roundf((v-.682f)*5.13f),0.f,6.f);
            float top=u<2.5f?.682f+.199f*u:1.27f+.195f*(u-3);
            seam=fminf(seam,fabsf(v-top));
        }
        float joint=smoothStep(.058f,.009f,seam+.024f*cut)*smoothStep(.053f,.007f,pixel);
        float stain=smoothStep(.025f,.243f,streak+.22f*broad+.34f*cut+.24f*nail);
        float scrape=age+.72f*cut+.43f*burr+.166f*nail+.09f*joint;
        // Scratches cross the short painted sections. A thin residual
        // coat at their overlaps wears through in feathered patches.
        float band=livery?smoothStep(.324f,.141f,fabsf(v-.866f)):0;
        float saltFlake=0;
        if(band>0) {
            float lap=fabsf(phase((t+.994f)*(13.f/1.988f)+.5f)-.5f);
            float weak=smoothStep(.066f,.006f,lap+.022f*streak+.029f*cut+.03f*burr);
            Noise chalk=field(p*V3(1,.642f,.632f),413.f,pixel);
            float chip=chalk.value-.5f;
            float relief=.62f*burr+.324f*chip+.332f*cut+.42f*streak+.3f*age;
            saltFlake=smoothStep(.269f,.429f,relief+.17f*weak);
            scrape+=band*(.234f*weak+.409f*chip+.09f*streak);
        }
        float worn=smoothStep(.004f,.323f,scrape);
        float loss=smoothStep(.246f,.409f,scrape+.147f*cut+.052f*stain);
        float lip=smoothStep(.193f,.309f,scrape+.117f*cut)*(1-loss);
        if(h.mat==WET_ROCK) {
            // Inlaid strips represent weed and encrustations on the
            // livery mesh. Keep their pattern moving with the timber.
            m.color*=V3(1.65f,1.39f,1.08f)*(1+.59f*streak+.28f*cut+.23f*burr);
            m.rough=.651f+.162f*streak;
        } else if(paint) {
            V3 under=mix(V3(.08f,.045f,.024f),V3(.262f,.176f,.083f),.5f+cut);
            V3 coat=galley?V3(1.071f,1.06f,1.037f):V3(1.59f,1.484f,1.344f);
            V3 faded=coat*(1+.35f*age+.27f*cut+.219f*burr);
            if(livery) {
                V3 base=h.mat==PIGMENT?V3(.407f,.353f,.253f):V3(.243f,.035f,.017f);
                if(h.mat==BLUE_PAINT) base=V3(.016f,.044f,.093f);
                m.color=mix(m.color,base*untint(inst->tint),hull*band*.61f);
            }
            m.color*=mix(V3(1),faded,hull);
            m.color=mix(m.color,V3(.687f,.549f,.36f),.337f*lip*hull);
            m.color=mix(m.color,under,loss*hull);
            m.rough=clamp(m.rough+hull*(-.137f+.136f*stain+.225f*loss),.31f,.82f);
        } else {
            float level=galley?.402f:1;
            float scored=level*wood*hull*(.119f+.234f*worn+.437f*loss+.284f*lip);
            V3 bare=galley?V3(.391f,.287f,.175f)*h.tint:
                             V3(.508f,.331f,.181f)*mix(h.tint,V3(1),.319f);
            m.color=mix(m.color,bare,scored);
            m.color*=1+hull*wood*level*(.534f+.715f*age+.269f*cut+.154f*lip);
            if(trader) m.color*=mix(V3(1),V3(1.297f,1.141f,.984f),hull*wood);
            m.rough-=.226f*wood*worn*hull;
        }
        float rust=stain*(.419f+.57f*nail);
        m.color*=mix(V3(1),V3(.52f,.397f,.31f),rust*hull);
        // Water drains through the seams. Pick out the scattered dry
        // deposits along their lips and the splash at the lower wales.
        float spray=saturate(salt+.31f*joint*trader*hull*wood);
        float crust=spray*smoothStep(.135f,.347f,scrape+.39f*burr+.46f*streak+.118f*joint);
        m.color=mix(m.color,V3(.51f,.424f,.289f),crust*(.458f+.269f*joint));
        m.color=mix(m.color,V3(.542f,.462f,.321f),band*saltFlake*hull*.638f);
        g=sand.grad*V3(1,.174f,.43f)*(.099f+.37f*lip+.118f*loss)+
          flake.grad*(.11f+.168f*crust)+run.grad*V3(.012f,.055f,.032f);
    } else if(!paint) m.color*=1+wood*(galley?.231f:.824f)*(1+.819f*age)*hull;
    float film=saturate(tide+salt*.573f*smoothStep(.027f,.296f,age)*
                              smoothStep(.91f,.14f,h.p.y));
    float weed=salt*smoothStep(.221f,-.021f,line/H)*smoothStep(-.116f,.232f,age);
    m.color*=mix(V3(1),V3(.615f,.704f,.448f),weed);
    m.color*=mix(V3(1),V3(.689f,.707f,.714f),film);
    m.rough=clamp(mix(m.rough,.19f+.152f*age,film),.132f,.935f);
    g.y-=slope*g.x;
    g.x*=orientation;
    return modelGradient(inst,g*(hull*(1-.476f*film)));
}

// Keep mottling and pore relief attached to each fruit. The fruit's
// local Y axis runs from the blossom scar to the neck. Broad fields
// survive downsampling. Finer ones vanish below the pixel footprint.
__device__ __noinline__ V3 produce(Material& m,const Surface& h,float pixel,
                                   bool detail,const Instance* inst) {
    float seed=stock(inst);
    V3 p=h.local;
    V3 at=p+V3(.672f,-.357f,.248f)*seed;
    Noise patch=field(at,43.f,pixel);
    float a=patch.value-.5f;
    if(h.mat==RIND) {
        // Uneven sun exposure reddens one cheek. Cool wax and dry
        // russetting collect in the hollows of the leathery surface.
        Noise blush=field(at+V3(.0074f*a),17.2f,pixel);
        float b=blush.value-.5f;
        float light=smoothStep(-.235f,.33f,b+.29f*a+.25f*(seed-.5f));
        m.color*=mix(V3(.73f,.53f,.68f),V3(1.24f,1.46f,1.24f),light)*(1+.156f*a);
        m.rough+=.085f*a-.095f*b;
        if(!detail) return {};
        Noise dapple=field(at+V3(.003f*a),171.f,pixel);
        Noise fleck=field(at,468.f,pixel);
        Noise pore=field(at,1360.f,pixel);
        float d=dapple.value-.5f,f=fleck.value-.5f,t=pore.value-.5f;
        float dry=smoothStep(.27f,.52f,.39f*d+.48f*a+.71f*f+.14f*b+.37f*t);
        float scar=smoothStep(.295f,.43f,-.44f*d-.57f*f+.56f*t-.18f*a);
        float pit=smoothStep(.217f,.344f,t+.31f*f+.21f*d);
        float bloom=smoothStep(.079f,.43f,d+.25f*a-.43f*b+.31f*f);
        m.color*=1+.148f*d+.203f*f+.23f*t;
        m.color=mix(m.color,V3(.417f,.186f,.061f),dry*.49f);
        m.color=mix(m.color,V3(.354f,.273f,.231f),bloom*.15f);
        m.color=mix(m.color,V3(.069f,.020f,.005f),.75f*scar);
        m.color*=1-pit*.42f;
        m.rough=clamp(m.rough+.168f*dry+.142f*bloom+.096f*scar+.08f*f,.37f,.81f);
        V3 relief=dapple.grad*.029f+fleck.grad*(.047f+.073f*dry)
                  +pore.grad*(.076f-.18f*pit);
        return modelGradient(inst,relief);
    }

    // Trace the fine veins up an onion, allowing them to come together
    // near the tip. Project on the circular cross section, without a
    // longitude seam. The lifted skins pass warm light between fibres.
    bool peel=h.mat==PEEL;
    float r=sqrtf(p.x*p.x+p.z*p.z+.000038f);
    float rate=.032f/r;
    V3 q=V3(p.x*rate,p.y*.236f,p.z*rate)+V3(.16f*seed,.37f*seed,.065f*seed);
    q+=V3(p.y*.021f,.00092f*a,.00075f*a);
    float footprint=pixel*fmaxf(.8f,rate);
    Noise fibre=field(q,205.f,footprint);
    float u=fibre.value-.5f;
    float vein=smoothStep(.174f,.369f,u+.172f*a);
    m.color*=1+.224f*a+.156f*u;
    m.color=mix(m.color,peel?V3(.942f,.66f,.324f):V3(.711f,.462f,.25f),.10f*vein);
    if(peel) m.transmit=clamp(.61f+.16f*a-.25f*vein,.33f,.72f);
    if(!detail) return {};
    Noise rib=field(q+V3(.0003f*u),574.f,footprint);
    Noise cell=field(q*V3(1,.673f,1),1540.f,footprint);
    float v=rib.value-.5f,w=cell.value-.5f;
    float thread=smoothStep(.25f,.375f,v+.23f*w+.121f*u);
    float dry=smoothStep(.17f,.41f,-u-.24f*a+.41f*v);
    m.color*=1+.167f*v+.152f*w-.113f*dry+.17f*thread;
    m.rough=clamp(m.rough+.107f*dry+.116f*a+.151f*v,.27f,.73f);
    V3 relief=fibre.grad*.033f+rib.grad*(.052f+.093f*thread)+cell.grad*.047f;
    relief.y*=.236f;
    return modelGradient(inst,relief);
}

// World projection for building materials, model projection for moving
// objects. Roll off fine noise as one pixel approaches the feature size.
__device__ __noinline__ Material evaluate(Surface& h,float footprint,bool detail,bool clay,
                                          const Instance* inst=nullptr,uint32_t tri=NONE,
                                          wood::Lookup grain={},const Node* bounds=nullptr) {
    if(clay) return {V3(.48f),.84f};
    Material m=palette(h.mat);
    m.color*=h.tint;
    V3 g;
    float tone=1;
    bool inlay=h.mat==WET_ROCK && inst && bounds &&
               merchantPlate(normalize(inst->inv.y),bounds->hi-bounds->lo,bounds);
    if(h.mat==SCRUB || h.mat==SOIL || h.mat==SAND) {
        g=groundSurface(m,h,footprint,detail);
    } else if(h.mat==CRAG || (h.mat==WET_ROCK && !inlay)) {
        g=bedrock(m,h,footprint,detail);
    } else if(h.mat==LIMESTONE || h.mat==MARBLE) {
        g=masonry(m,h,footprint,detail,inst,bounds);
    } else if(h.mat>=PLASTER && h.mat<=MUD_BRICK) {
        g=limewash(m,h,footprint,detail);
    } else if(h.mat==TERRACOTTA || h.mat==CERAMIC || h.mat==DRY_CLAY) {
        g=pottery(m,h,footprint,detail,inst,bounds);
    } else if(h.mat==WOOD || h.mat==DARK_WOOD) {
        g=timber(m,h,footprint,detail,inst,tri,grain);
    } else if(h.mat==BARK && h.tint.x==h.tint.z && h.tint.y>1.60f*h.tint.x && h.tint.y<1.68f*h.tint.x) {
        // The greenish rind of the plane sheds in shallow, interlocking
        // plates. Older islands of grey-green sit over warm fresh wood.
        // Broad patches turn around forks without a vertical grain.
        V3 q=h.local*V3(4.37f,3.21f,4.47f);
        q.z+=stock(inst)*17.f;
        float warp=noise(q*2.69f)-.5f;
        float coarse=noise(q+V3(warp*.31f));
        float patch=.69f*coarse+.31f*noise(q*3.82f+V3(warp*.49f));
        float edge=.009f+fminf(.14f,footprint*2.1f);
        float old=smoothStep(.524f-edge,.525f+edge,patch);
        float newWood=smoothStep(.41f+edge,.409f-edge,patch);
        V3 shell=mix(V3(.286f,.227f,.149f),V3(.157f,.133f,.085f),old);
        m.color=mix(shell,V3(.424f,.363f,.267f),newWood)*(.719f+.303f*h.tint.y);
        if(detail) {
            float fine=smoothStep(.046f,.002f,footprint);
            Noise fineScale=field(q,9.4f,footprint);
            Noise pores=field(q,34.7f,footprint);
            float lip=1-smoothStep(0,.027f+edge,fabsf(patch-.525f));
            tone=1+fine*(.354f*(fineScale.value-.5f)+.247f*(pores.value-.5f)-.22f*lip);
            g=modelGradient(inst,(fineScale.grad*(.094f+.173f*lip)+pores.grad*.087f)*fine);
        }
    } else if(h.mat==BARK) {
        V3 q=h.local*V3(9.4f,1.23f,8.7f);
        q.z+=stock(inst)*17.f;
        float figure=noise(q);
        tone=.71f+.54f*figure;
        if(detail) {
            float fine=smoothStep(.082f,.002f,footprint);
            Noise streak=noiseGrad(q*V3(6.f,2.f,6.f)+V3(figure));
            tone*=1+(streak.value-.5f)*fine*.82f;
            float split=smoothStep(.17f,.053f,streak.value);
            tone*=1-.41f*split*fine;
            g=modelGradient(inst,streak.grad*(fine*.111f));
            // Pale broken plates of plane, fig and oil-tree bark.
            // The shallow cracks follow the larger flutes in the wood.
            // A second, short grain picks out the curled flakes.
            float bark=smoothStep(.50f,.771f,h.tint.z)*smoothStep(.45f,.718f,h.tint.y);
            if(bark>0) {
                Noise flake=field(h.local*V3(1,.347f,.961f)+V3(figure*.018f),37.f,footprint);
                Noise pore=field(h.local*V3(1,.638f,1.22f),174.f,footprint);
                float crust=smoothStep(.423f,.618f,flake.value-.11f*(streak.value-.5f));
                float cleft=smoothStep(.395f,.22f,flake.value+(.12f*pore.value-.06f));
                float lichen=smoothStep(.59f,.793f,figure*.64f+.36f*flake.value);
                m.color+=V3(.115f,.122f,.113f)*(bark*(.27f+.51f*crust+.84f*lichen));
                tone*=1+bark*fine*(.49f*(pore.value-.5f)+.191f*crust-.393f*cleft);
                g+=modelGradient(inst,(flake.grad*(.107f+.196f*cleft)*V3(1,.37f,1)+
                                        pore.grad*.147f)*(bark*fine));
            }
        }
    } else if(h.mat==BRONZE || h.mat==IRON || h.mat==GOLD) {
        g=metalwork(m,h,footprint,detail,inst,bounds);
    } else if(h.mat==SAIL || h.mat==FABRIC || h.mat==ROPE) {
        g=textile(m,h,footprint,detail,inst);
    } else if(h.mat==SKIN || h.mat==FUR) {
        g=hide(m,h,footprint,detail,inst);
    } else if(h.mat==RIND || h.mat==BULB || h.mat==PEEL) {
        g=produce(m,h,footprint,detail,inst);
    } else if(h.mat==LEAF || h.mat==GRASS) {
        float growth=noise(h.local*V3(4.3f,.78f,4.8f));
        // Silvery felt on the underside of a turned olive blade. Spread
        // incident light through the wax on green and grey olive leaves.
        if(h.mat==LEAF && h.tint.z>.8f) {
            float felt=smoothStep(.8f,.975f,h.tint.z)*smoothStep(.003f,.091f,h.tint.z-h.tint.y);
            m.color+=V3(.118f,.103f,.159f)*felt;
            float wax=smoothStep(.665f,.83f,h.tint.x)*smoothStep(.8f,.925f,h.tint.z);
            m.color+=mix(V3(.093f,.129f,.022f),V3(.122f,.158f,.085f),felt)*wax;
            m.rough+=wax*(felt*.149f-.072f);
            m.transmit+=wax*.058f;
        }
        m.color*=mix(V3(.61f,.741f,.539f),V3(1.28f,1.13f,1.51f),growth);
    }
    if(h.mat==WOOD || h.mat==DARK_WOOD || h.mat==PIGMENT || h.mat==RED_PAINT ||
       h.mat==BLUE_PAINT || inlay)
        g+=marineWear(m,h,footprint,detail,inst,bounds);
    if(detail) h.normal=perturb(h.normal,g,h.ng);
    m.color=clamp(m.color*tone,.003f,.954f);
    return m;
}

} // namespace polis::gpu
