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

DEV V3 earth(Material& m,const Surface& h,float pixel,bool detail) {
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
DEV V3 masonry(Material& m,const Surface& h,float pixel,bool detail) {
    bool marble=h.mat==MARBLE;
    V3 p=h.p;
    float base=1.47f;
    Noise mass=field(p,base,pixel);
    float warm=mass.value-.5f;
    if(marble) m.color*=V3(1.02f,.963f,.891f)*(1+.213f*warm);
    else {
        // Keep the value of each block while limiting pink and yellow
        // casts. Salt bleaches exposed courses nearest the water.
        float salt=smoothStep(3.9f,1.34f,p.y-.48f*warm)*smoothStep(.18f,.85f,p.y);
        V3 baseTint=mix(h.tint,V3(luma(h.tint)),.61f);
        m.color=V3(.584f,.461f,.328f)*baseTint*(1+.137f*warm);
        m.color=mix(m.color,V3(.519f,.519f,.504f)*baseTint,salt*(.749f+.384f*warm));
    }
    if(!detail) return {};
    V3 q=p+V3(.41f,.259f,-.36f)*(warm/base);
    Noise face=field(q,base*4.13f,pixel);
    float chalk=face.value-.5f;
    Noise flaw=field(p+V3(.023f*chalk),base*20.9f,pixel);
    Noise grit=field(p,base*85.f,pixel);
    Noise pore=field(p,base*316.f,pixel);
    float dust=grit.value-.5f, chip=flaw.value-.5f, pit=pore.value-.5f;
    float resistance=.66f*warm+.61f*chalk+.5f*chip+.29f*dust;
    float stain=smoothStep(-.113f,-.359f,resistance+.12f*pit);
    float bleed=smoothStep(.09f,.24f,chip+.56f*dust+.25f*pit+.41f*chalk+.4f*warm);
    // Offset the sediment layers at inclusions. Their dark part is
    // a narrow cleft flanked by a broader, paler vein of calcite.
    float freq=1.7f;
    float dip=dot(p,V3(.194f,1,-.158f))*freq;
    float bed=dip+.65f*warm+.28f*chalk+.11f*chip+.039f*dust+.012f*pit;
    float d=phase(bed)-.5f;
    float line=smoothStep(.039f,.004f,fabsf(d))*smoothStep(.11f,.019f,pixel*freq);
    float white=smoothStep(.104f,.012f,fabsf(d+.03f))*(1-line)*smoothStep(.20f,.04f,pixel*freq);
    float flawMask=smoothStep(.10f,.34f,fabsf(chalk+.64f*chip)+stain*.16f);
    float seam=flawMask*line;
    float cavity=smoothStep(-.227f,-.397f,pit+.36f*dust+.23f*chip)*(.29f+.7f*stain);
    float strength=marble?.27f:.48f;
    m.color*=1+strength*(.34f*chalk+.29f*chip+.232f*dust+.15f*pit+.077f*white
                   -.56f*seam-.395f*cavity);
    m.color*=mix(V3(1),V3(.798f,.693f,.604f),stain*(marble?.59f:.55f));
    m.color*=mix(V3(1),V3(1.14f,1.177f,1.24f),bleed*strength);
    if(marble) m.color*=mix(V3(1),V3(.81f,.73f,.57f),line);
    else {
        // Sloped lips and broken arrises expose lighter calcite under
        // the weathering on the flats. Vary the width at inclusions.
        float lip=smoothStep(.09f,.36f,h.ng.y)*smoothStep(.995f,.73f,h.ng.y);
        float polish=lip*smoothStep(-.37f,.21f,chip+.53f*dust+.46f*pit);
        m.color=mix(m.color,V3(.724f,.657f,.551f)*(.72f+.28f*luma(h.tint)),.68f*polish);
        m.color*=1+.162f*dust+.197f*pit-.22f*cavity;
        m.rough-=.115f*polish;
    }
    m.rough=clamp(m.rough+.1f*stain+.075f*cavity-.074f*bleed,.19f,.99f);
    float relief=marble?.032f:.089f;
    V3 g=mass.grad*.18f+face.grad*.54f+flaw.grad*.81f+grit.grad*(.64f+.41f*stain)+
           pore.grad*(.71f+.82f*cavity);
    return g*relief;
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
    float saltAir=jar?smoothStep(5.6f,2.75f,h.p.y):0;
    V3 p=h.local+V3(.714f,1.29f,-1.57f)*stock(inst);
    Noise batch=field(p,5.71f,pixel);
    float kiln=batch.value-.5f;
    if(fired) {
        // A pale fired core and iron-rich slip. Low, open tile courses
        // dry in the sun; tall thrown jars retain more mineral deposits.
        V3 tint=mix(h.tint,V3(luma(h.tint)),jar?.47f:.29f);
        if(jar) {
            m.color=mix(V3(.628f,.292f,.178f),V3(.606f,.323f,.222f),saltAir)*tint;
            m.color*=1+kiln*.169f;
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
    if(fired) {
        float scuff=0;
        if(jar) {
            float y=(h.local.y-bounds->lo.y)/span.y;
            float level=y+.021f*(kiln+red)+.018f*slip;
            scuff=smoothStep(.095f,.015f,fabsf(level-.518f))+.52f*smoothStep(.22f,.03f,y);
            Noise ridge=field(p*V3(.016f,1,.016f)+V3(.0016f*red),84.f,pixel);
            g.y+=.43f*ridge.grad.y;
            m.color*=1+.145f*(ridge.value-.5f);
        }
        float deposit=salt+.137f*scuff-.058f*up+.043f*saltAir;
        float trace=smoothStep(.115f,.319f,deposit);
        float salts=smoothStep(.296f,.393f,deposit);
        float scorch=smoothStep(-.064f,-.304f,salt);
        m.color*=mix(V3(1),V3(.84f,.867f,.914f),scorch);
        V3 chalk=jar?V3(.792f,.717f,.608f):V3(.738f,.583f,.396f);
        float coat=jar?.415f+.14f*saltAir:.484f;
        m.color=mix(m.color,chalk,(.061f*trace+coat*salts)*(1-.42f*up));
        m.color*=1+.127f*red+.119f*slip+.163f*pit;
        m.rough+=.11f*salts-.086f*red;
        return modelGradient(inst,g*((jar?.07f:.102f)+.028f*trace));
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

// Alternate the raised thread at crossings. Weight the three projections
// by their alignment to the cloth, including folded hems and curved sacks.
DEV void weave(Material& m,V3& g,const Surface& h,V3 p,float pixel,const Instance* inst) {
    float pitch=h.mat==SAIL?.0036f:.00245f;
    float pass=smoothStep(.96f,.174f,pixel/pitch);
    if(pass<=0) return;
    V3 w=inst?vector(inst->inv,h.normal):h.normal;
    w=w*w;
    w=w*w/fmaxf(dot(w,w),1.e-8f);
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
    m.color*=.957f+.26f*fold;
    if(!detail) return {};
    Noise stain=field(p+V3(.017f*fold),rope?56.f:17.7f,pixel);
    Noise slub=field(p,rope?233.f:103.f,pixel);
    Noise fibre=field(p,776.f,pixel);
    float dust=stain.value-.5f, tuft=slub.value-.5f, hair=fibre.value-.5f;
    float dirty=smoothStep(-.104f,-.315f,.7f*fold+.59f*dust+.41f*tuft+.22f*hair+.037f*h.normal.y);
    m.color*=mix(V3(1),V3(.845f,.798f,.715f),dirty);
    m.color*=1+.14f*dust+.231f*tuft+.32f*hair;
    m.rough=clamp(m.rough-.124f+.076f*dirty+.078f*tuft,.58f,.94f);
    V3 g=stain.grad*.065f+slub.grad*.099f+fibre.grad*.19f;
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
        V3 warp=p+V3(.0057f*fold,-.0021f*dust,.0037f*fold)+V3(.0004f*tuft);
        weave(m,g,h,warp,pixel,inst);
        m.transmit*=1+(sail?.37f:.27f)*fold-.28f*dirty;
    }
    return modelGradient(inst,g);
}

// Work in metres along a single member, including when a stock mesh has
// been stretched for a particular joint. The transformed basis doubles
// as the inverse for taking slopes back to the lighting frame.
DEV V3 timber(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst,
              uint32_t tri,wood::Lookup map) {
    V3 X(1,0,0),Y(0,1,0),Z(0,0,1);
    V3 p=h.local;
    float seed=stock(inst);
    float bearing=0,edge=0,grip=0;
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
    if(h.mat==SCRUB || h.mat==SOIL || h.mat==SAND) {
        g=groundSurface(m,h,footprint,detail);
    } else if(h.mat==CRAG || h.mat==WET_ROCK) {
        g=bedrock(m,h,footprint,detail);
    } else if(h.mat==LIMESTONE || h.mat==MARBLE) {
        g=masonry(m,h,footprint,detail);
    } else if(h.mat>=PLASTER && h.mat<=MUD_BRICK) {
        g=limewash(m,h,footprint,detail);
    } else if(h.mat==TERRACOTTA || h.mat==CERAMIC || h.mat==DRY_CLAY) {
        g=pottery(m,h,footprint,detail,inst,bounds);
    } else if(h.mat==WOOD || h.mat==DARK_WOOD) {
        g=timber(m,h,footprint,detail,inst,tri,grain);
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
        }
    } else if(h.mat==BRONZE || h.mat==IRON || h.mat==GOLD) {
        g=metalwork(m,h,footprint,detail,inst,bounds);
    } else if(h.mat==SAIL || h.mat==FABRIC || h.mat==ROPE) {
        g=textile(m,h,footprint,detail,inst);
    } else if(h.mat==LEAF || h.mat==GRASS) {
        float growth=noise(h.local*V3(4.3f,.78f,4.8f));
        // Silvery felt on the underside of a turned olive blade. Reserve
        // the high-blue tint range, keeping neutral and green leaves intact.
        if(h.mat==LEAF && h.tint.z>.8f) {
            float felt=smoothStep(.8f,.975f,h.tint.z)*smoothStep(.003f,.091f,h.tint.z-h.tint.y);
            m.color+=V3(.118f,.103f,.159f)*felt;
        }
        m.color*=mix(V3(.61f,.741f,.539f),V3(1.28f,1.13f,1.51f),growth);
    }
    if(detail) h.normal=perturb(h.normal,g,h.ng);
    m.color=clamp(m.color*tone,.003f,.954f);
    return m;
}

} // namespace polis::gpu
