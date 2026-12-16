#pragma once

#include "common.cuh"

namespace polis::gpu {

// Film response in linear space. Hold a long shoulder above sunlit stone.
// Bias colour separation towards low-chroma surfaces, with an explicit
// gamut limit along the neutral axis so strong paints keep their hue.
DEV V3 tonemap(V3 color,int preset,float ev,float x,float y,bool clay) {
    float vignette=sq(x*x+y*y)*.041f;
    float meters=preset==8?3.33f:(preset==7?1.78f:(preset==9?2.08f:(preset==10?.86f:.93f)));
    if(!clay) {
        // Meter each setup for the bright exterior. The reserve exposure
        // falls to half at the stated linear luminance and fades through
        // the midtones, preserving contrast in directly lit surfaces.
        float c=luma(color),bright=c*meters;
        if(preset<=6) ev+=.125f*(smoothStep(.058f,.35f,bright)-.47f);
        switch(preset) {
        case 2:
            color*=V3(1.042f,.991f,.879f);
            ev-=.342f;
            break;
        case 3:
            color*=V3(1.036f,1,.918f);
            ev+=.63f/(1+sq(bright/.35f))-.051f;
            break;
        case 4:
            color=mix(color,V3(c),.172f)*V3(.968f,1.008f,1.063f);
            ev+=1.83f/(1+sq(bright/.145f));
            break;
        case 5:
            ev+=1.48f/(1+sq(bright/.075f))-.378f;
            break;
        case 6:
            color=mix(color,V3(c),.093f);
            ev+=.245f/(1+sq(bright/.128f));
            break;
        case 7:
            color*=V3(1.025f,1,.954f);
            ev+=.60f/(1+sq(bright/.107f))-.209f;
            ev-=.50f*smoothStep(.5f,2.2f,bright);
            break;
        case 8:
            color=mix(color,V3(c),.091f);
            ev+=.34f*(smoothStep(.032f,.163f,bright)-.66f);
            break;
        }
    }
    color*=meters*exp2f(ev)*(1-vignette);
    if(clay) {
        float c=luma(color);
        return V3(saturate(c*(c*1.79f+.258f)/(c*(c*1.63f+.90f)+.20f)+.003f));
    }
    float foot=.41f+(preset==8?.066f:.55f)*__expf(-luma(color)*20.f);
    V3 response=color*(color*7.8f+V3(foot))/(color*(color*7.8f+V3(2.05f))+V3(1));
    // Keep shaded neutrals and the long paths through marine air from
    // picking up a magenta cast as they approach the toe.
    response.y+=.174f*fmaxf(0,response.z-response.y)*(1-smoothStep(.075f,.30f,luma(response)));
    float lum=luma(response);
    float high=maxcomp(response),low=mincomp(response);
    float chroma=(high-low)/fmaxf(.05f,high);
    float extra=.066f+.44f*smoothStep(.82f,.16f,chroma);
    float room=fminf((1-high)/fmaxf(.001f,high-lum),low/fmaxf(.001f,lum-low));
    float vivid=1+fminf(extra,.84f*room)*(1-smoothStep(.73f,.98f,lum));
    // Gently compress the most saturated dyes and sea colours towards
    // neutral at constant luminance, particularly near a channel floor.
    vivid-=.17f*smoothStep(.855f,.985f,chroma);
    V3 toe=V3(.00175f,.0026f,.0033f)*(1-smoothStep(.008f,.19f,lum));
    return clamp(mix(V3(lum),response,vivid)+toe,0,1);
}

DEV uint8_t encode(float x,float dither) {
    float c=x<=.0031308f?12.92f*x:1.055f*__powf(x,1/2.4f)-.055f;
    return uint8_t(clamp(c*255+dither+.5f,0,255));
}

} // namespace polis::gpu
