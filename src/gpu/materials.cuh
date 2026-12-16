#pragma once

#include "trace.cuh"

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
        case TERRACOTTA: return {{.485f,.174f,.079f},.72f};
        case CERAMIC:    return {{.568f,.249f,.126f},.46f};
        case DRY_CLAY:   return {{.795f,.738f,.642f},.82f};
        case WOOD:       return {{.293f,.157f,.071f},.67f};
        case DARK_WOOD:  return {{.128f,.066f,.036f},.62f};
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

// Small stones pressed into the dusty top layer. Let their denser,
// dark collars and worn pale crowns vanish together at a distance.
DEV V3 gravel(Material& m,V3 p,float pixel,float density) {
    if(pixel>.16f) return {};
    Noise a=field(p,8.9f,pixel);
    Noise b=field(p+V3(.007f*a.value),54.f,pixel);
    Noise c=field(p,138.f,pixel);
    float hump=b.value+.23f*(a.value-.5f)+.42f*(c.value-.5f);
    float rim=smoothStep(.72f,.82f,hump)*density;
    float stone=smoothStep(.80f,.88f,hump)*density;
    float powder=(c.value-.5f)*.75f+(b.value-.5f)*.52f+(a.value-.5f)*.32f;
    m.color*=1+powder-.32f*rim;
    m.color=mix(m.color,V3(.264f,.194f,.123f)*(1+powder),stone*.58f);
    return a.grad*.21f+b.grad*(.31f+.83f*rim*(1-stone))+c.grad*.33f;
}

// Bedrock, ochre scree and low evergreen cover, in world metres. Vary
// growing conditions across catchments and down to individual bushes.
DEV V3 hillside(Material& m,const Surface& h,float pixel,bool detail) {
    V3 p=h.p;
    float inland=smoothStep(360,850,-p.z);
    float high=smoothStep(208,474,p.y);
    float salt=1-smoothStep(.8f,5.7f,p.y);
    float south=h.normal.z+.33f*h.normal.x;
    float drainage=fractal(p*.0087f,3)-.5f;
    V3 q=p+V3(18,-7,24)*drainage;
    Noise ledge=field(q,.068f,pixel);
    float beds=ledge.value-.5f;
    Noise patch=field(p+V3(-2,1,3)*beds,.317f,pixel);
    Noise bush=detail?field(p+V3(patch.value*.43f),1.42f,pixel):Noise{.5f,{}};
    float broken=(patch.value-.5f)*.54f+(bush.value-.5f)*.3f;
    float exposure=1-h.normal.y+.12f*high+.36f*salt+.25f*drainage+.42f*beds;
    float bare=smoothStep(.27f,.47f,exposure+broken*.81f);
    float cover=smoothStep(-.126f,.144f,.127f-.116f*south-.26f*salt+
        .73f*drainage-.46f*beds+broken*1.41f-.07f*high);
    float dry=saturate(.25f+.37f*south-.67f*drainage+.92f*beds+.7f*broken);
    V3 shrub=mix(V3(.036f,.042f,.015f),V3(.131f,.116f,.039f),dry);
    V3 dirt=mix(V3(.171f,.105f,.046f),V3(.316f,.213f,.088f),dry);
    V3 stone=V3(.268f,.187f,.117f)*(.94f+.74f*beds+.99f*broken);
    V3 color=mix(mix(dirt,shrub,cover),stone,bare);
    float foliage=cover*(1-bare);
    // Deep, wooded ranges. Atmospheric extinction and in-scatter are
    // applied separately to all surfaces by the integrator.
    m.color=color*h.tint*(1-inland*.62f);
    if(!detail) return {};
    Noise grain=field(p,6.2f,pixel);
    float v=bush.value-.5f;
    m.color*=1+v*(.56f+1.02f*foliage)+(grain.value-.5f)*.61f;
    m.rough-=.09f*bare;
    V3 fine=gravel(m,p,pixel,.66f+.34f*bare);
    return ledge.grad*.28f+patch.grad*.39f+bush.grad*(.48f+.37f*foliage)+grain.grad*.32f+fine;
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

DEV V3 timber(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst) {
    float seed=stock(inst);
    V3 p=h.local;
    // Decking, rafters and shutters can contain several boards in the
    // same local frame. Limit the radius to that of a typical log. This
    // keeps lateral cuts curved even far from the assembly's origin.
    V3 center=p+V3(.036f*(seed-.5f),0,.038f*(seed+.37f));
    center.x-=.263f*floorf(center.x/.263f+.5f);
    center.z-=.263f*floorf(center.z/.263f+.5f);
    V3 origin=V3(seed*1.8f,seed-.73f,seed*2.4f);
    Noise curl=field(p*V3(1,.52f,1)+origin,9.7f,pixel);
    float knot=smoothStep(.68f,.91f,curl.value);
    float bend=.008f*(curl.value-.5f)+.012f*knot;
    V3 warped=p+origin+V3(bend,0,-.82f*bend);
    Noise cut=field(warped*V3(1,.097f,1),29.f,pixel);
    float grain=cut.value-.5f;
    float tone=.816f+.483f*grain-.203f*knot;
    if(!detail) { m.color*=tone; return {}; }

    V3 axis=modelGradient(inst,{0,1,0});
    float end=smoothStep(.56f,.97f,fabsf(dot(axis,h.ng)));
    float figure=grain*.0038f;
    V3 q=warped+V3(figure,0,figure*.79f);
    Noise fibre=field(q*V3(1,.038f,1),137.f,pixel);
    Noise splinter=field(q*V3(1,.081f,1),354.f,pixel);
    Noise gouge=field(warped*V3(1,.48f,1),57.f,pixel);
    Noise pore=field(p+origin,292.f,pixel);
    float wear=gouge.value-.5f, f=fibre.value-.5f, s=splinter.value-.5f;
    float split=smoothStep(-.242f,-.369f,f+.23f*grain+.39f*s+.11f*wear);
    float checks=smoothStep(-.19f,-.286f,s+.22f*f+.15f*wear);
    float side=1-end;
    float wash=smoothStep(.016f,.26f,.41f*wear+.4f*grain+.55f*f+.79f*s+.103f*h.ng.y);
    m.color*=mix(V3(.93f,.93f,.94f),V3(1.055f,1.21f,1.48f),wash);
    tone+=side*(.58f*f+.69f*s)+.194f*wear+.42f*(pore.value-.5f);
    tone*=1-side*(.48f*split+.33f*checks);
    V3 g=(cut.grad*.166f+fibre.grad*(.25f+.28f*split)+splinter.grad*.195f)
          *V3(side,.068f*side,side)+gouge.grad*.071f+pore.grad*.12f;

    // Irregular annual increments continue from the end into the side
    // grain. Radial splits narrow toward the heart of the tree.
    float pass=smoothStep(.0036f,.00054f,pixel);
    if(pass>0) {
        V3 r=V3(center.x+bend,0,center.z-.61f*bend)*V3(1,1,.925f);
        float rad=length(r);
        float angle=TAU*(rad*(181.f+44.f*rad)+grain*.76f+wear*.26f+.51f*knot);
        float sap,delta;
        __sincosf(angle,&delta,&sap);
        float ring=sq(.5f+.5f*sap);
        float weight=pass*(.31f+.69f*end);
        tone*=1+(.071f-.303f*ring)*weight;
        g+=normalize(r)*(.192f*weight*delta);
        if(end>0) {
            float a=r.x+.316f*r.z+wear*.003f;
            float b=r.z-.773f*r.x+(f+wear)*.0022f;
            float taper=smoothStep(.002f,.048f,rad);
            float seam=smoothStep(.0019f,.00016f,fminf(fabsf(a),fabsf(b)));
            tone*=1-end*pass*(.102f+.82f*seam*taper);
        }
    }
    m.color*=fmaxf(tone,.065f);
    m.rough=clamp(m.rough+.11f*wash+.08f*split-.11f*grain,.39f,.91f);
    return modelGradient(inst,g);
}

// World projection for building materials, model projection for moving
// objects. Roll off fine noise as one pixel approaches the feature size.
__device__ __noinline__ Material evaluate(Surface& h,float footprint,bool detail,bool clay,
                                          const Instance* inst=nullptr) {
    if(clay) return {V3(.48f),.84f};
    Material m=palette(h.mat);
    m.color*=h.tint;
    V3 p=h.p;
    V3 g;
    float tone=1;
    if(h.mat==SCRUB) {
        g=hillside(m,h,footprint,detail);
    } else if(h.mat>=SOIL && h.mat<=CERAMIC) {
        bool rock=h.mat==CRAG || h.mat==WET_ROCK;
        bool loose=h.mat<=SCRUB;
        bool polished=h.mat==MARBLE||h.mat==CERAMIC;
        bool lime=h.mat==PLASTER||h.mat==OCHRE;
        float scale=rock?.37f:(loose?.78f:2.54f);
        float relief=rock?.39f:(polished?.035f:(loose?.26f:.165f));
        Noise large=noiseGrad(p*scale);
        tone+=(large.value-.5f)*(rock?.82f:(loose?.64f:.235f));
        if(detail) {
            float f=smoothStep(1.4f,.1f,footprint*scale*8);
            Noise mid=noiseGrad((p+V3(large.value*.034f))*(scale*8));
            float mat=mid.value-.5f;
            tone+=f*mat*relief*1.58f;
            g=(mid.grad*f+large.grad*.44f)*relief*.59f;
            if(rock) {
                float beds=p.y*.81f+p.x*.19f-p.z*.145f+large.value+.17f*mat;
                float line=fabsf(phase(beds)-.5f);
                tone*=.92f+.13f*large.value-.22f*smoothStep(.063f,.005f,line)*f;
            }
            if(h.mat==MARBLE) {
                float vein=p.y*2.1f+p.x*.6f+large.value*.41f+.132f*mat;
                tone-=.094f*f*__expf(-sq((phase(vein)-.5f)*12));
            }
            float micro=rock?27.f:(loose?76.f:182.f);
            float strength=smoothStep(1.55f,.14f,footprint*micro);
            if(strength>0) {
                Noise grain=noiseGrad(p*micro);
                tone*=1+(grain.value-.5f)*relief*2.24f*strength;
                g+=grain.grad*(relief*strength*.94f);
                float pit=smoothStep(.224f,.074f,grain.value+mat*.24f)*strength;
                tone*=1-.52f*pit;
                if(lime) {
                    float chip=mat+.3f*large.value-.27f*grain.value;
                    float exposed=smoothStep(-.34f,-.44f,chip)*strength;
                    m.color=mix(m.color,V3(.27f,.166f,.085f)*h.tint,exposed*.84f);
                }
            }
            m.rough=clamp(m.rough+.107f*mat,.15f,1);
        }
    } else if(h.mat==WOOD || h.mat==DARK_WOOD) {
        g=timber(m,h,footprint,detail,inst);
    } else if(h.mat==BARK || h.mat==ROPE) {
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
    } else if(h.mat==BRONZE) {
        float patina=smoothStep(.577f,.723f,fractal(h.local*8,3));
        m.color=mix(m.color,V3(.079f,.138f,.103f)*h.tint,patina);
        m.rough+=.39f*patina;
        m.metal*=1-.91f*patina;
    } else if(detail && (h.mat==SAIL||h.mat==FABRIC)) {
        float t=smoothStep(.0031f,.0005f,footprint);
        V3 q=h.local*1940;
        tone+=.18f*(noise(h.local*3.2f)-.5f)+t*.066f*sinf(q.x+q.z)*sinf(q.y);
    } else if(h.mat==LEAF || h.mat==GRASS) {
        float growth=noise(h.local*V3(4.3f,.78f,4.8f));
        m.color*=mix(V3(.61f,.741f,.539f),V3(1.28f,1.13f,1.51f),growth);
    }
    if(detail) h.normal=perturb(h.normal,g,h.ng);
    m.color=clamp(m.color*tone,.003f,.954f);
    return m;
}

} // namespace polis::gpu
