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

// World projection for building materials, model projection for moving
// objects. Roll off fine noise as one pixel approaches the feature size.
__device__ __noinline__ Material evaluate(Surface& h,float footprint,bool detail,bool clay) {
    if(clay) return {V3(.48f),.84f};
    Material m=palette(h.mat);
    m.color*=h.tint;
    V3 p=h.p;
    V3 g;
    float tone=1;
    if(h.mat>=SOIL && h.mat<=CERAMIC) {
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
    } else if(h.mat==WOOD || h.mat==DARK_WOOD || h.mat==BARK || h.mat==ROPE) {
        // Builders align the grain to local +Y for timber.
        V3 q=h.local*V3(9.4f,1.23f,8.7f);
        q.z+=unit(hash32(h.id))*17.f;
        float figure=noise(q);
        tone=.71f+.54f*figure;
        if(detail) {
            float fine=smoothStep(.082f,.002f,footprint);
            Noise streak=noiseGrad(q*V3(6.f,2.f,6.f)+V3(figure));
            tone*=1+(streak.value-.5f)*fine*.82f;
            float split=smoothStep(.17f,.053f,streak.value);
            tone*=1-.41f*split*fine;
            g=streak.grad*(fine*.111f);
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
