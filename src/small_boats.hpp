#pragma once

#include "core.hpp"

namespace polis::boats {

// The first two boats are at the east mole. The rest are in order
// along the fish quay. Keep the pivot on the side with the moorings.
struct Berth {
    float x,z,yaw,scale;
    HD float hz() const { return .144f+.003f*fabsf(sinf(x))*15; }
    HD float phase() const { return x*.6642f; }
    HD V3 pivot() const { return {(yaw>0)==(z<200)?.926f:-.926f,1.088f,0}; }
};
constexpr float roll=.015f;
constexpr float length=4.68f,beam=1.36f,height=.51f,gauge=.043f;
HD constexpr Berth berth(int i) {
    constexpr float E=PI*.5f,W=-E;
    switch(i) {
        case 0: return {41.16f,233.19f,E-.34f,1.25f};
        case 1: return {58.29f,229.7f,W-.149f,1.17f};
        case 2: return {-70,155.47f,W+.13f,.98f};
        case 3: return {-11.24f,157.21f,E+.046f,.91f};
        case 4: return {19.61f,155.86f,E-.12f,1.06f};
        case 5: return {46.38f,153.86f,W+.052f,.83f};
        case 6: return {100.77f,153.49f,E+.124f,.933f};
        default:return {127.92f,155.81f,W-.082f,1.15f};
    }
}

// The offsets used by the mould loft. Vertical and transverse fractions
// at each plank edge, starting at the keel.
struct Offset { float y,x; };
HD constexpr Offset edge(int i) {
    switch(i) {
        case 0:  return {-1.32f,0};
        case 1:  return {-1.245f,.16f};
        case 2:  return {-1.08f,.343f};
        case 3:  return {-.86f,.53f};
        case 4:  return {-.58f,.678f};
        case 5:  return {-.27f,.801f};
        case 6:  return {.001f,.889f};
        case 7:  return {.255f,.945f};
        case 8:  return {.48f,.976f};
        case 9:  return {.682f,.993f};
        case 10: return {.88f,1};
        case 11: return {1.08f,1};
        case 12: return {1.27f,.996f};
        case 13: return {1.465f,.99f};
        case 14: return {1.66f,.981f};
        default: return {1.845f,.968f};
    }
}
HD float rise(float t) {
    float k=t*t,a=k*k;
    return .31f*k+(.82f-.12f*t)*(a*a);
}
HD float breadth(float k) { return 1-.69f*k-.31f*(k*k); }

// The horizontal cut through the section lies in the 43 mm side,
// halfway through the wood in the direction normal to the plank.
HD float cutWidth(float t,float y) {
    float k=t*t,a=k*k,base=1.70f*a*a,upper=rise(t);
    float step=(upper-base)/11.f;
    float h=y/height;
    if(h<base-1.32f) return 0;
    int lo=0,hi=15;
    for(int j=0;j<4;++j) {
        int m=(lo+hi)/2;
        if(h<edge(m).y+base+step*fminf(11,m)) hi=m;
        else lo=m;
    }
    Offset u=edge(lo),v=edge(hi);
    float dy=v.y-u.y+(lo<11?step:0);
    float f=saturate((h-u.y-base-step*fminf(11,lo))/dy);
    float span=(beam-gauge*.86f)*breadth(k);
    float slope=(v.x-u.x)*span/(dy*height);
    return gauge*.86f+span*mix(u.x,v.x,f)-.5f*gauge*sqrtf(1+slope*slope);
}

HD bool nearBerth(V3 p) {
    return (fabsf(p.z-156)<6 && p.x>-76 && p.x<134) ||
           (fabsf(p.z-231)<7 && fabsf(p.x-50)<17);
}
HD bool dry(V3 p,float centreTime) {
    int i=p.z>200?(p.x<50?0:1):
          p.x<0?(p.x<-40?2:3):p.x<72?(p.x<33?4:5):(p.x<114?6:7);
    Berth b=berth(i);
    V3 d=p-V3(b.x,0,b.z);
    if(fabsf(d.x)>4.9f*b.scale || fabsf(d.z)>3.f*b.scale) return false;
    // Rotations in Scene::evaluate are held at the shutter centre.
    // Only the linear velocity varies over a shutter, zero at the berth.
    V3 local=vector(rotY(-b.yaw),d)/b.scale;
    if(fabsf(local.z)>=length || fabsf(local.x)>beam+.04f) return false;
    float angle=roll*sinf(TAU*b.hz()*centreTime+b.phase());
    V3 q=b.pivot()+vector(rotZ(-angle),local-b.pivot());
    return fabsf(q.x)<cutWidth(q.z/length,q.y);
}
} // namespace polis::boats
