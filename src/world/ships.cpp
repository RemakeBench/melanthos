// Round ships, the coastwise fleet and the fish quay of Melanthos.
// Hull axes in the mould loft: +Z forward, +X to port, Y=0 at the waterline.
// Dimensions here are metres. Torques on all attached parts are resolved
// into their own rest frames before the scene compiles its instance lists.
#include "world.hpp"
#include "geom.hpp"
#include "terrain.hpp"
#include "props.hpp"
#include "cameras.hpp"
#include "small_boats.hpp"

#include <array>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>

namespace polis {
namespace {
using geo::Rng;
using geo::Knot;
using geo::beam;
using geo::post;
using geo::block;
using geo::tube;
using geo::rope;
using geo::ellipsoid;
using props::Item;
constexpr V3 X(1,0,0),Y(0,1,0),Z(0,0,1);
constexpr Tint tar=0x242c35, hemp=0x706765, flax=0xfcecd4;
constexpr float deck=1.38f; // finished cargo floor
constexpr V3 helmFeet{.069f,deck,-6.991f};
V3 steerPoint(float size,int side=1) {return {.281f*side,deck+1.29f/size,-7.451f};}
constexpr uint32_t seed=0x596f8cb3;

Tint tone(Tint c,float f) { return tint(untint(c)*f); }
float sq(float v) { return v*v; }
Affine along(V3 p,V3 axis,V3 guide=Z) {
    V3 y=normalize(axis),x=normalize(cross(y,guide));
    if(length2(x)<.9f) x=normalize(cross(y,X));
    return {x,y,cross(x,y),p};
}
Motion toChild(Motion m,const Affine& child) {
    Affine inv=inverse(child);
    m.pivot=point(inv,m.pivot);
    m.axis=normalize(vector(inv,m.axis));
    return m;
}

// Rectangular stock cut to varying dimensions on a run of moulds. Keep the
// corners distinct, fair the length of the plank between stations. The same
// loft handles bent frames, the rabbet, the scarfed keel and the blade edges.
using Ring=std::array<V3,8>;
Ring cut(V3 p,V3 u,V3 v,float b) {
    V3 a=normalize(u)*b,d=normalize(v)*b;
    return {p-u-v+a,p+u-v-a,p+u-v+d,p+u+v-d,p+u+v-a,p-u+v+a,p-u+v-d,p-u-v+d};
}
void loft(Mesh& m,std::vector<Ring> rings,Mat mat,Tint c,int skip=-1) {
    auto& r=rings.front();
    if(dot(cross(r[1]-r[0],r[3]-r[1]),rings[1][0]-r[0])<0)
        for(auto& ring:rings) std::reverse(ring.begin(),ring.end());
    int end=int(rings.size())-1;
    for(int j=0;j<8;++j) {
        if(j==skip) continue;
        int k=(j+1)%8;
        auto n=[&](int i,int a) {
            V3 t=rings[std::min(end,i+1)][a]-rings[std::max(i-1,0)][a];
            return normalize(cross(rings[i][k]-rings[i][j],t));
        };
        for(int i=0;i<end;i++) {
            auto& s=rings[i]; auto& p=rings[i+1];
            m.smooth(s[j],s[k],p[k],n(i,j),n(i,k),n(i+1,k),mat,c);
            m.smooth(s[j],p[k],p[j],n(i,j),n(i+1,k),n(i+1,j),mat,c);
        }
    }
    for(int i=1;i<7;++i) {
        m.tri(r[0],r[i+1],r[i],mat,c);
        auto& a=rings.back(); m.tri(a[0],a[i],a[i+1],mat,c);
    }
}
template<class F>
void sweep(Mesh& m,F f,int count,Mat mat,Tint c) {
    std::vector<Ring> r;
    for(int i=0;i<=count;i++) r.push_back(f(float(i)/count));
    loft(m,std::move(r),mat,c);
}
template<class F>
void cord(Mesh& m,F p,int n,float r,Mat mat=ROPE,Tint c=hemp,int sides=6) {
    std::vector<Knot> k;
    for(int i=0;i<=n;i++) k.push_back({p(float(i)/n),r});
    tube(m,k,mat,sides,c);
}
// Three laid strands. The pitch is taken in metres, so short bights do not
// grow a higher turn count when they move closer to the eye.
void hawser(Mesh& m,V3 a,V3 b,float r,float sag,Tint c) {
    Affine f=along(a,b-a,Y);
    float turns=length(b-a)/(r*9.7f);
    for(int i=0;i<3;i++) cord(m,[&](float t) {
        float s=TAU*(turns*t+i/3.f);
        return mix(a,b,t)-Y*(sag*4*t*(1-t))+(cosf(s)*f.x+sinf(s)*f.z)*(.483f*r);
    },int(turns*9)+2,r*.539f,ROPE,tone(c,1-.068f*i));
}
void seize(Mesh& m,V3 p,V3 axis,float R,float r,int turns,Tint c=hemp,int samples=13) {
    Affine f=along(p,axis);
    cord(m,[&](float t){
        float a=TAU*t*turns;
        return point(f,{R*cosf(a),2.01f*r*turns*(t-.5f),R*sinf(a)});
    },turns*samples,r,ROPE,c,samples>16?10:6);
}
// Small stuff tightly follows a doubled line. The return is visible
// through the end of the seizing, with no empty cylinder round it.
void bindPair(Mesh& m,V3 a,V3 b,V3 axis,float R,float r,int n,Tint tint) {
    V3 h=normalize(axis),transverse=normalize(cross(h,b-a)),v=cross(transverse,h);
    cord(m,[&](float t){
        float angle=t*n*TAU;
        float k=cosf(angle);
        V3 side=mix(a,b,saturate(.5f+4*k));
        return side+(R+.69f*r)*(transverse*sinf(angle)+v*k)+h*(2.02f*r*n*(t-.5f));
    },n*28,r,ROPE,tint,7);
}
// Lead a laid line around the actual bearing surface. Transport a
// section along its centre without spinning it when the curve flattens.
// Lay and strand colour continue around the turn and all the way out
// to the whipped end. Shorten the radii slightly at tight reversals.
struct Line {
    std::vector<V3> path;
    void to(V3 p) {
        if(path.empty()||length2(p-path.back())>1e-10f) path.push_back(p);
    }
    template<class F>
    void bend(F f,int n) {for(int i=0;i<=n;++i) to(f(i/float(n)));}
    void bow(V3 a,V3 b,V3 p,int n=9) {
        V3 q=path.back();
        bend([&](float t){
            V3 r=mix(a,b,t);
            return mix(mix(mix(q,a,t),r,t),mix(r,mix(b,p,t),t),t);
        },n);
    }
    void fair(float radius) {
        std::vector<V3> p;
        p.swap(path);
        to(p.front());
        for(int i=1;i+1<int(p.size());i++) {
            V3 a=p[i-1]-p[i],b=p[i+1]-p[i];
            V3 start=p[i]+normalize(a)*fminf(radius,.418f*length(a));
            V3 end=p[i]+normalize(b)*fminf(radius,.418f*length(b));
            bend([&](float t){return mix(mix(start,p[i],t),mix(p[i],end,t),t);},4);
        }
        to(p.back());
    }
    void lay(Mesh& m,float radius,Tint c,int sides=6) const {
        std::vector<Knot> yarn[3];
        V3 t=normalize(path[1]-path[0]);
        V3 x=along({},t).x;
        float arc=0;
        for(unsigned i=1;i<path.size();i++) {
            V3 d=path[i]-path[i-1],v=normalize(d);
            V3 a=i>1?normalize(v+normalize(path[i-1]-path[i-2])):v;
            V3 b=i+1<path.size()?normalize(v+normalize(path[i+1]-path[i])):v;
            float l=length(d);
            int n=std::max(1,int(ceilf(l/(1.23f*radius))));
            float force=clamp(1.45f*(1-dot(a,b))*radius/l,0.f,.13f);
            for(int j=i==1?0:1;j<=n;j++) {
                float u=j/float(n);
                V3 e=normalize(mix(a,b,u)),k=cross(t,e);
                x=normalize(x+cross(k,x)+cross(k,cross(k,x))/(1+dot(t,e)));
                t=e;
                V3 y=cross(t,x);
                for(int f=0;f<3;f++) {
                    float angle=TAU*((arc+u*l)/(11.4f*radius)+f/3.f);
                    V3 offset=(x*cosf(angle)+y*sinf(angle))*(radius*(.453f-force));
                    yarn[f].push_back({path[i-1]+d*u+offset,radius*(.569f-.17f*force)});
                }
            }
            arc+=l;
        }
        for(int f=0;f<3;f++)
            tube(m,yarn[f],ROPE,sides,tone(c,1.01f-.092f*f));
    }
};
void whip(Mesh& m,V3 tip,V3 inward,float r) {
    V3 d=normalize(inward);
    seize(m,tip+d*(r*1.42f),d,r*.99f,r*.182f,5,0x725238);
    for(int j:{-1,0,1}) {
        V3 t=(along(tip,d).x*float(j)+along(tip,d).z*(j?-.42f:.54f))*r;
        post(m,tip+t*.42f+d*r*.22f,tip+t*.77f-d*r*(.95f+.38f*j),
             .394f*r,.114f*r,ROPE,6,0,0xc7aa7d);
    }
}
void pin(Mesh& m,V3 p,V3 dir,float r,Tint c=0x504840,Mat mat=WOOD) {
    post(m,p-normalize(dir)*r*1.4f,p+normalize(dir)*r*.42f,r*1.08f,r,mat,7,.0027f,c);
}
void peg(Mesh& m,V3 p,V3 dir,float r,Tint c) {
    post(m,p-normalize(dir)*r*1.75f,p+normalize(dir)*r*.55f,r,r*.93f,DARK_WOOD,6,0,c);
}

// The sections are interpolated at the seams. The fuller garboards of
// the merchant protect the breadth of the hold. Curvature at the ends
// leaves continuous wood behind the narrowing plank hood ends.
struct Lines {
    bool small=false;
    float L() const { return small?boats::length:9.50f; }
    float B() const { return small?boats::beam:2.88f; }
    float H() const { return small?boats::height:1.f; }
    float gauge() const { return small?boats::gauge:.087f; }
    V3 at(float t,float q,int side=1) const {
        int i=std::min(14,int(q));
        auto u=boats::edge(i),e=boats::edge(i+1);
        float y=mix(u.y,e.y,q-i),v=mix(u.x,e.x,q-i);
        float k=t*t,a=k*k;
        float hull=small?boats::breadth(k):1-.44f*k-.56f*a;
        float x=(gauge()*.86f+(B()-gauge()*.86f)*hull*v);
        y+=mix(1.70f*a*a,boats::rise(t),saturate(q/11.f));
        return {x*side,H()*y,L()*t};
    }
    V3 outside(float t,float q,int side=1) const {
        V3 u=at(t+.0004f,q)-at(t-.0004f,q);
        V3 v=at(t,std::min(15.f,q+.25f))-at(t,std::max(0.f,q-.25f));
        V3 n=normalize(cross(v,u)); n.x*=side;
        return n;
    }
    // At the sharp ends sink the hood into the post instead of extruding
    // around the corner. The keel runs on the same lowest seam.
    V3 out(float t,float q,int side=1) const {
        V3 s=outside(t,q,side); s.z=0;
        return normalize(s);
    }
    V3 rim(float t,int s) const {return at(t,15,s)+Y*(.113f*H());}
    void sides(Mesh& shell,bool portage,Rng& rng) const {
        float g=gauge();
        for(int s:{-1,1}) {
            // Stop two upper planks and the cap at the cargo landing.
            auto gate=[&](int i){return s==-1 && portage && i>=12;};
            const float aft=-4.82f/L(),fore=-3.18f/L();
            for(int i=0;i<15;i++) {
                float seam=rng.range(-.22f,.22f);
                std::vector<float> ends={-1,-.61f+.44f*seam,seam,.64f+.4f*seam,1};
                if(gate(i)) ends={-1,-.73f,aft,fore,.2f+.35f*seam,.66f,1};
                else if(i==12 && !small) ends={-1,-.75f,-.42f,.14f,.78f,1};
                for(size_t j=1;j<ends.size();++j) {
                    if(gate(i)&&j==3) continue;
                    float a=ends[j-1],b=ends[j];
                    Tint c=tone(i<6?0x6a8187:(i<8?0x98a8b1:0xc2cddb),rng.range(.68f,1.04f));
                    int n=std::max(4,int(37*(b-a)));
                    sweep(shell,[&](float u){
                        float t=mix(a+.00011f,b-.00011f,u);
                        V3 low=at(t,i,s),top=at(t,i+1,s),d=out(t,i+.5f,s);
                        auto r=cut((low+top)*.5f-d*g*.47f,d*(g*.53f),(top-low)*.499f,g*.142f);
                        if(i>=11) {
                            float f=std::min(u,1-u);
                            float crush=(.13f+.111f*sinf(288*t+i))*expf(-f*62);
                            float hit=expf(-sq((t+.811f)/.026f))+
                                    expf(-sq((t-(portage?-.49f:.793f))/.034f));
                            float chip=crush+.071f*sq(sinf(143*t+i))*(.46f+hit);
                            r[3]-=(d+Y)*g*chip;
                            r[4]-=Y*g*chip;
                            r[2]-=d*g*(chip*.5f);
                        }
                        return r;
                    },n,i<6?DARK_WOOD:WOOD,c);
                    // Pack the cross-grain joint as well as the seam.
                    // The caulk bridges the narrow space between planks,
                    // including where a sightline refracts under a crest.
                    if(small && j>1) {
                        sweep(shell,[&](float u){
                            float t=a+.0019f*(u-.5f);
                            V3 low=at(t,i,s),top=at(t,i+1,s),d=out(t,i+.5f,s);
                            return cut((low+top)*.5f-d*g*.45f,d*(g*.32f),
                                       (top-low)*.504f,.001f);
                        },2,DARK_WOOD,tar);
                    }
                    if(i==0) continue;
                    // Dark recessed seam caulking.
                    sweep(shell,[&](float u){
                        float t=mix(a,b,u); V3 d=out(t,i,s),v=at(t,i+.4f,s)-at(t,i-.4f,s);
                        return cut(at(t,i,s)-d*.307f*g,d*(.345f*g),normalize(v)*(.21f*g),.0013f);
                    },n,DARK_WOOD,tar);
                }
            }
            for(int i:{0,1,2}) {
                if(small&&i==1) continue;
                bool split=gate(15)&&i>0;
                float q=i==0?8.55f:(i==1?13.f:15.f);
                float d=i==2?.23f:(i==1?.118f:.142f),h=i==2?.155f:(i==1?.094f:.117f);
                for(int j=0;j<=(split?1:0);j++) {
                    float a=j?fore:-1,b=(split&&!j)?aft:1;
                    sweep(shell,[&](float u){
                        float t=mix(a,b,u); V3 p=at(t,q,s);
                        auto r=cut(p+V3{s*(i==2?-.049f:.039f),i==2?.039f:0.f,0}*H(),
                                   X*(d*.5f*H()),Y*(h*.5f*H()),.021f*H());
                        if(i==2) {
                            float hit=expf(-sq((t+.305f)/.028f))+.82f*expf(-sq((t-.737f)/.045f))
                                      +expf(-sq((t+.81f)/.026f))+.76f*expf(-sq((t-.775f)/.022f));
                            if(split) hit+=expf(-sq((t-(j?a:b))/.032f));
                            float dent=H()*(.006f+.022f*hit)*(.68f+.48f*sinf(199*t+7*s));
                            r[s>0?3:6]-=V3{.46f*s,1,0}*dent;
                            r[s>0?4:5]-=V3{1.f*s,.735f,0}*dent;
                        }
                        return r;
                    },std::max(12,int((i==2?197:41)*(b-a))),i==2?WOOD:DARK_WOOD,i==2?0xabbcca:0x738790);
                }
            }
            for(int j=-15;j<=15;++j) {
                float t=j/16.f;
                int n=gate(15)&&t>aft&&t<fore ? 12:15;
                for(int i=4;i<=n;i++) {
                    if(i==13&&!small) continue;
                    float q=i-.5f+rng.range(-.143f,.143f);
                    V3 p=at(t,q,s),v=outside(t,q,s);
                    peg(shell,p,v,.024f*H(),rng.chance(.31f)?0xefecda:0x485566);
                }
                if(n==15) pin(shell,rim(t,s)-X*(s*.026f*H()),Y,.021f*H());
            }
            // Rail laps strapped down over the seams. Keep a walkable
            // opening at the landing and leave the steering thwarts bare.
            for(int k:{-13,-11,-8,-5,-2,1,4,7,10,13}) {
                float t=k/16.f;
                if(gate(15)&&t>aft-.028f&&t<fore+.028f) continue;
                V3 p=at(t,15,s);
                float h=H();
                V3 d=normalize(at(t+.01f,15,s)-at(t-.01f,15,s));
                V3 o=normalize(cross(Y,d))*s;
                V3 a=p+X*(s*.033f*h);
                beam(shell,a+Y*(.114f*h),a-Y*(.292f*h),.095f*h,.089f*h,DARK_WOOD,
                     .012f*h,0x786f63,o);
                V3 base=a+o*(.045f*h);
                pin(shell,base-Y*.214f*h,o,.023f*h,0x82898c,BRONZE);
                beam(shell,base+Y*.124f*h,base-X*(s*.226f*h)+Y*.124f*h,
                     .104f*h,.03f*h,BRONZE,.008f*h,0xad9d8d);
                pin(shell,base+Y*.141f*h-X*(s*.142f*h),Y,.021f*h);
            }
        }
        sweep(shell,[&](float u){
            float t=2*u-1;
            return cut(at(t,0)*V3{0,1,1}-Y*(.023f*H()),X*(.134f*H()),Y*(.14f*H()),.026f*H());
        },84,DARK_WOOD,0x3e4f5a);
    }
    void returns(Mesh& stem,int style) const {
        for(int s:{-1,1}) {
            float h=H();
            V3 foot=at(s,0)*V3{0,1,1},head=at(s,15)*V3{0,1,1};
            std::vector<Ring> r;
            for(int i=0;i<=9;i++){
                float f=float(i)/9;
                V3 p=mix(foot-Y*(.17f*h),head,f);
                p.z+=s*h*(.015f+.022f*f);
                r.push_back(cut(p,X*((.18f-.026f*f)*h),Z*(.19f*h),.026f*h));
            }
            // The high afterpost and a lower eye-bearing bow each turn
            // back on themselves. Tangent and taper vary round the scroll.
            float rise=s<0?1.23f:1.f,turn=1.956f,reach=.508f;
            if(style==2||style==8) {
                turn=s<0?1.246f:1.74f;
                rise*=s<0?.865f:1.12f;
                reach=.672f;
            }
            if(style==3||style==7) {
                turn=s<0?2.12f:1.02f;
                rise*=s<0?1.134f:.85f;
                reach=.408f;
            }
            if(style==6||style==10) {
                turn=s<0?1.068f:1.51f;
                reach=.388f;
                rise*=.82f;
            }
            auto hook=[&](float a){
                return head+V3{0,rise*sinf(a),s*(.037f-reach*(1-cosf(a)))}*h;
            };
            for(int i=1;i<=21;i++) {
                float f=i/21.f,a=f*turn;
                V3 d=normalize(hook(a+.001f)-hook(a-.001f));
                r.push_back(cut(hook(a),X*((.154f-.055f*f)*h),
                              cross(X,d)*((.19f-.092f*f)*h),.022f*h));
            }
            loft(stem,r,DARK_WOOD,0x897270);
            V3 cap=hook(turn);
            ellipsoid(stem,cap,{.106f*h,.112f*h,.114f*h},style==6?BRONZE:DARK_WOOD,14,9,0x876b55);
            if(turn!=1.956f) {
                int n=style==2||style==7?3:1;
                for(int j=0;j<n;++j) {
                    float a=turn*(.914f-.069f*j);
                    V3 e=normalize(hook(a+.001f)-hook(a-.001f));
                    sweep(stem,[&](float u){
                        return cut(hook(a)+e*(h*.029f*(2*u-1)),X*((.117f+.005f*j)*h),
                            cross(X,e)*((.119f+.006f*j)*h),.023f*h);
                    },2,BRONZE,0xbeac89);
                }
            }
            for(int side:{-1,1}) {
                sweep(stem,[&](float u){
                    float a=.07f+u*(turn-.149f),f=a/turn;
                    V3 d=normalize(hook(a+.001f)-hook(a-.001f));
                    return cut(hook(a)+X*(side*(.154f-.055f*f)*h),X*(.007f*h),
                               cross(X,d)*((.138f-.07f*f)*h),.002f*h);
                },21,(style==2||style==8)?BLUE_PAINT:RED_PAINT,0xbccdff);
                for(int i=0;i<6;i++) {
                    float f=.095f+i*.16f;
                    pin(stem,mix(foot,head,f)+X*(side*(.18f-.026f*f)*h),X*side,.027f*h);
                }
            }
            seize(stem,head+Y*(.086f*h),Y,.215f*h,.018f*h,3);
            V3 knee=foot+Z*(s*.174f*h);
            sweep(stem,[&](float u){
                V3 p=mix(knee,head+Z*(s*.221f*h),u);
                return cut(p,X*((.124f+.027f*u)*h),Z*(.042f*h),.014f*h);
            },10,DARK_WOOD,0x72513f);
            for(float f:{.13f,.35f,.56f,.75f,.925f}) {
                V3 p=mix(knee,head+Z*(s*.221f*h),f)+Z*(s*.043f*h);
                pin(stem,p,Z*s,.025f*h,0x838787,BRONZE);
            }
            // A tapered shoe returns onto the foremost keel timbers.
            sweep(stem,[&](float u){
                float t=s*(.867f+.133f*u);
                V3 p=at(t,0)*V3{0,1,1};
                return cut(p-Y*.054f*h,X*((.141f+.036f*u)*h),Y*(.117f*h),.018f*h);
            },11,DARK_WOOD,0x54625c);
            // A grown knee carries each rail into the hooked post.
            for(int side:{-1,1}) sweep(stem,[&](float u){
                float t=s*(.785f+.215f*u);
                V3 p=at(t,15,side)+Y*(.48f*h*u*u);
                return cut(p,X*(.076f*h),Y*((.07f+.225f*u*u)*h),.014f*h);
            },14,DARK_WOOD,0x92a0b8);
        }
    }
    void frames(Mesh& ribs,bool portage) const {
        float g=gauge(),h=H();
        for(int i=-15;i<=15;i++) {
            float t=i/16.f,z=t*L();
            for(int s:{-1,1}) {
                int n=portage&&s==-1&&z<-3.18f&&z>-4.82f ? 12:15;
                sweep(ribs,[&](float u){
                    float q=n*u;
                    V3 d=out(t,q,s),p=at(t,q,s);
                    return cut(p-d*(1.67f*g),Z*(.07f*h),d*(.86f*g),.013f*h);
                },n,DARK_WOOD,i%3?0x93a8bd:0xd2c8b9);
            }
            if(abs(i)<15 && (!small || i%5==0)) {
                float y=small?.319f:deck-.089f;
                float a=at(t,small?8.f:12.f).x-g;
                beam(ribs,{-a,y-.08f*h,z},{a,y-.08f*h,z},.135f*h,.166f*h,WOOD,.015f*h,0x6f695d);
            }
            if(abs(i)<13) {
                float y=at(t,0).y;
                block(ribs,{0,y+.171f*h,z},{.62f*h,.16f*h,.144f*h},DARK_WOOD,.02f*h);
            }
        }
        float z=small?3.5f:7.22f;
        beam(ribs,{0,-1.05f*h,-z},{0,-1.05f*h,z},.235f*h,.25f*h,DARK_WOOD,.024f*h,0x69605e);
        if(small) {
            for(int i=-3;i<=3;i++) {
                float x=i*.208f;
                float end=std::abs(i)==3?2.62f:3.14f;
                block(ribs,{x,-.251f,0},{.205f,.052f,2*end},WOOD,.009f,0x8a8077);
            }
            for(int i:{-10,-5,0,5,10}) {
                float t=i/16.f,a=at(t,9).x-.053f,z=t*L();
                for(int s:{-1,1}) {
                    beam(ribs,{s*a*.66f,-.32f,z},{s*a*.85f,.32f,z},.062f,.091f,DARK_WOOD);
                }
            }
            for(int i=-8;i<=8;i+=2) {
                float t=i/16.f,y=at(t,2).y+.07f;
                block(ribs,{0,y*.5f-.138f,L()*t},{1.184f,-.272f-y,.082f},DARK_WOOD,.009f);
            }
            for(int s:{-1,1}) {
                float t=s*.625f;
                block(ribs,{0,-.349f,t*L()},{.856f,.149f,.107f},DARK_WOOD,.011f);
            }
            // Raise the working sole above the bilge and the fixed sea
            // level, leaving the earlier limber boards on the floors.
            // Edge width follows the inside of the hull at this height.
            auto beamAt=[&](float t) {
                float low=0,high=8;
                for(int j=0;j<14;++j) {
                    float q=(low+high)*.5f;
                    if(at(t,q).y<.073f) low=q; else high=q;
                }
                return at(t,high).x-.023f;
            };
            for(int s:{-1,1}) {
                for(int i=-5;i<=5;++i) {
                    float z=i*L()/8;
                    block(ribs,{s*.35f,-.11f,z},{.094f,.24f,.094f},DARK_WOOD,.006f);
                }
                block(ribs,{s*.35f,.021f,0},{.124f,.046f,7.39f},DARK_WOOD,.006f);
            }
            for(int i=-32;i<32;++i) {
                float t=(i+.5f)*.0305f;
                Tint c=i%3?0x918278:0xab9684;
                sweep(ribs,[&](float u){
                    float p=t+(u-.5f)*.0305f;
                    return cut({0,.068f,p*L()},X*beamAt(p),Y*.025f,.005f);
                },3,WOOD,c);
                for(int s:{-1,1}) pin(ribs,{s*std::min(.35f,beamAt(t)*.67f),.093f,t*L()},Y,.009f);
                block(ribs,{0,.093f,(t+.01525f)*L()},{1.94f*beamAt(t+.01525f),.002f,.004f},DARK_WOOD,0,tar);
            }
        }
    }
    void thwarts(Mesh& m,Rng& rng) const {
        for(int i:{-10,-5,0,5,10}) {
            float t=i/16.f,a=at(t,9).x-.053f,z=t*L();
            float scrape=rng.range(-.835f,.835f);
            // Keep the flat top under the jar. The ends and the bearing
            // under the sweeps are compressed, the exposed arris broken.
            auto station=[&](float f){
                float x=a*(2*f-1);
                float dent=.012f*expf(-sq((x-scrape)/.066f))+.004f*sq(sinf(5*x));
                float nick=.013f*expf(-sq((x+scrape)/.048f));
                float bow=.0025f*sinf(21*x);
                auto r=cut({x,.361f,z+bow},Y*.045f,Z*(.24f-dent),.011f+nick);
                r[2].y-=.46f*dent;
                r[3].y-=nick;
                float dented=expf(-sq((fabsf(x)-.69f)/.068f));
                float loss=dented*(.013f+.011f*sinf(98*x+z))+.015f*sq(f*f*f*f);
                r[1].z+=loss;
                r[2]+=V3{0,-loss,loss*.52f};
                r[3]-=V3{0,.53f*loss,1.17f*loss};
                return r;
            };
            // Cut the crushed patches into the bench itself. Sample more
            // densely on either side of the lashings, where the unshipped
            // looms drag a trough across the grain as they are lifted out.
            std::vector<Ring> sections;
            for(int j=0;j<=107;j++) sections.push_back(station(j/107.f));
            auto c=tone(0xb8b9b1,rng.range(.7f,1));
            loft(m,sections,WOOD,c,2);
            constexpr int nr=19;
            std::vector<V3> top;
            for(int k=0;k<=nr;++k) for(auto& r:sections) {
                float u=k/float(nr);
                V3 p=mix(r[3],r[2],u);
                float x=p.x,b=p.z-z;
                float shift=.018f*sinf(21*b+i)+.007f*cosf(41*b+x);
                float d=expf(-sq((fabsf(x)-.689f+shift)/.071f));
                float dent=d*(.013f+.004f*sinf(95*x-27*b)+.003f*sinf(57*b));
                float nick=expf(-sq((x-scrape+.134f*b)/.029f));
                if(k!=0&&k!=nr && fabsf(x)<a-.024f)
                    p.y=.406f-sinf(PI*u)*(dent+nick*.0024f);
                top.push_back(p);
            }
            auto normalAt=[&](int i){
                int l=i%108,r=i/108;
                return normalize(cross(top[i+(l<107)]-top[i-(l>0)],
                                       top[i+108*(r<nr)]-top[i-108*(r>0)]));
            };
            for(int k=0;k<nr;k++) for(int j=0;j<107;j++) {
                int n=k*108+j;
                auto patch=[&](int a,int b,int d){
                    V3 q=(top[a]+top[b]+top[d])/3.f;
                    float r=fabsf(q.x)-.689f;
                    float rubbed=expf(-sq((r+.023f*sinf(q.z*21))/.108f));
                    float oil=expf(-sq((fabsf(r)-.068f)/.03f)-sq((q.z-z)/.056f));
                    float shade=1+rubbed*(.25f+.17f*sinf(118*q.x+49*q.z))-.65f*oil;
                    m.smooth(top[a],top[b],top[d],normalAt(a),normalAt(b),normalAt(d),WOOD,tone(c,shade));
                };
                patch(n,n+1,n+109);
                patch(n,n+109,n+108);
            }
            for(int s:{-1,1}) {
                float x=s*(a-.123f);
                peg(m,{x,.405f,z},Y,.017f,0x605448);
                // The bearing pins are sunk at each side of the hollow.
                // Retain both oars on two seats below the grips.
                if(abs(i)!=5) continue;
                V3 p={s*.687f,.462f,z};
                // The paired crutches are mortised through the seats.
                // Cut a circular bed against the actual taper of this
                // loom and turn the leather liner over both cheeks.
                float rad=.034f+.012f*(z+2.3f)/3.932f;
                auto height=[&](float x) {
                    float r=rad+.0038f;
                    float w=fabsf(x);
                    if(w<.9f*r) return -sqrtf(r*r-w*w);
                    float shoulder=saturate((w-.9f*r)/(.114f-.9f*r));
                    return mix(-r*.436f,-.054f,shoulder*shoulder)
                         +.008f*sinf(PI*shoulder);
                };
                sweep(m,[&](float u){
                    float x=.114f*(2*u-1);
                    float thickness=.079f+height(x);
                    float length=.066f+.011f*expf(-sq(x/.06f))-.029f*sq(sq(x/.114f));
                    return cut(p+V3{x,-.079f+thickness*.5f,0},Y*(thickness*.5f),
                               Z*length,.006f);
                },50,WOOD,0xb39878);
                std::vector<V3> saddle;
                for(int j=0;j<=8;j++) for(int i=0;i<=36;i++) {
                    float x=(i-18)*.0032f;
                    float t=j/4.f-1;
                    float r=rad-.0006f+.00021f*t;
                    float y=std::fabs(x)<.9f*r?-sqrtf(r*r-x*x):height(x)+.0045f;
                    saddle.push_back(p+V3{x,y,-t*(.074f-.013f*sq(x/.058f))});
                }
                geo::sheet(m,37,9,saddle,.0054f,LEATHER,0xaa7955);
                for(int j:{-1,1}) {
                    V3 ctr=p+X*(j*.084f);
                    post(m,ctr-Y*.093f,ctr+Y*.003f,.014f,.014f,DARK_WOOD,14,.002f,0xa58167);
                    post(m,ctr+Y*.002f,ctr+Y*.017f,.022f,.019f,WOOD,15,.004f,0xcfa674);
                    pin(m,ctr+Y*.015f,Y,.0062f,0x957047,BRONZE);
                    pin(m,p+V3{.061f*j,-.043f,.061f},Z,.0084f,0x7b604e);
                }
                Line band;
                float radius=rad+.0076f;
                float stop=asinf(radius/.08485f)+.142f;
                for(int k:{-1,1}) {
                    band.to(p+V3{-.084f*k,-.012f,k*.022f});
                    band.bend([&](float t){
                        float a=stop*(2*t-1);
                        return p+V3{k*radius*sinf(a),radius*cosf(a),k*.022f};
                    },17);
                    band.bend([&](float t){
                        return p+V3{k*(.084f+.022f*sinf(PI*t)),-.012f,k*.022f*cosf(PI*t)};
                    },14);
                }
                band.lay(m,.0082f,0xd4ad71);
                // Frapping turns pull the two legs tight against the pin.
                for(int k:{-1,1}){
                    V3 peg=p+V3{.084f*k,-.012f,0};
                    V3 crown=p+V3{k*radius*sinf(stop),radius*cosf(stop),0};
                    V3 join=mix(peg,crown,.456f);
                    bindPair(m,join-Z*.022f,join+Z*.022f,crown-peg,.0082f,.0035f,3,0x805634);
                }
            }
        }
    }
    void livery(Mesh& m,Rng& rng,bool indigo,int style) const {
        float h=H();
        float width=style%3==1?.87f:style%3==2?1.17f:1;
        float centre=9.91f+.14f*sinf(1.66f*style);
        for(int side:{-1,1}) {
            auto surface=[&](float t,float q,float d) {
                return at(t,q,side)+out(t,q,side)*(d*h);
            };
            float age=rng.range(.61f,1.5f);
            for(int b=0;b<3;++b) {
                const float limits[]={-.901f,-.483f,.475f,.854f};
                float low=centre+width*limits[b],high=centre+width*limits[b+1];
                // Draw the wash as a single run. Use the same edges for
                // every pair of colours and never restart on a butt joint.
                std::vector<V3> grid;
                for(int j=0;j<=4;j++) for(int i=0;i<=206;i++) {
                    float t=side*(.994f-1.988f*i/206),k=b+j*.25f;
                    float q=mix(low,high,j*.25f)+.043f*sinf(t*42+style)
                        +.035f*sinf(115*t+k)+.019f*sinf(276*t+style+2*k)
                        +age*.031f*sinf(341*t+9*k)*sinf(217*t+k);
                    grid.push_back(surface(t,q,.0084f));
                }
                geo::sheet(m,207,5,grid,.0047f*h,b==1?(indigo?BLUE_PAINT:RED_PAINT):PIGMENT,
                           tone(b==1?(indigo?0xb0ae91:0xa09877):0xbeae87,rng.range(.56f,.72f)));
            }
            // Water stain, exposed wood and old lime. Loss follows the
            // direction of the board, often opening out from a fastening.
            auto scour=[&](float t,float q,float a,float b,float depth,Mat mat,Tint c){
                float incline=rng.range(-.53f,.53f);
                float phase=rng.range(0,TAU);
                int steps=a<.005f?6:a<.017f?9:16;
                c=tone(c,rng.range(.82f,1.03f));
                V3 lo,hi;
                for(int j=0;j<=steps;j++) {
                    float u=-cosf(PI*j/steps);
                    float z=t+a*u;
                    float w=b*(.028f+sqrtf(fmaxf(0,1-u*u)))*(.652f+.212f*sinf(9*u+phase));
                    float y=q+u*incline*b+.024f*sinf(67*z+style);
                    V3 p=surface(z,y-w*(.84f+.29f*sinf(6*u+phase)),depth);
                    V3 r=surface(z,y+w*(.83f+.32f*sinf(17*u+phase)),depth);
                    if(side<0) std::swap(p,r);
                    if(j>0) m.quad(lo,hi,r,p,mat,c);
                    lo=p;hi=r;
                }
            };
            for(int k=0;k<(style==4?168:110);++k) {
                bool fastened=k<37;
                float t=fastened?(int(rng.index(31))-15)/16.f:rng.range(-.947f,.947f);
                float q=fastened?(rng.chance(.67f)?9.5f:10.5f):centre+width*rng.range(-.885f,.885f);
                float a=age*rng.range(.0027f,.014f),b=rng.range(.045f,.16f)*age;
                scour(t,q,a,b,.012f,WOOD,0x93948f);
                scour(t,q,a*.75f,b*.72f,.014f,DARK_WOOD,0xb2b591);
                if(fastened) {
                    auto n=outside(t,q,side);
                    pin(m,surface(t,q,.013f),n,.022f*h,0x73573b,BRONZE);
                    scour(t+.002f,q-.18f,a*.215f,b*1.18f,.013f,DARK_WOOD,0x7e603b);
                }
            }
            for(int k=0;k<173;++k) {
                float t=rng.range(-.943f,.943f),q=5.94f-5.38f*sq(sq(t*t))+.174f*sinf(t*14+style);
                float a=rng.range(.007f,.043f),b=rng.range(.052f,.246f);
                if(k<76) {
                    q+=rng.range(-.345f,.351f);
                    scour(t,q,a,b,.008f,WET_ROCK,0x7acc94);
                    for(int j=0;j<3;j++)
                        scour(t+rng.range(-a,a),q+rng.range(-b,b),a*.33f,b*.38f,.011f,WET_ROCK,
                              j?0x436a51:0xb4ab66);
                } else {
                    q+=rng.range(.35f,2.23f);
                    scour(t,q,a*.72f,b,.0083f,WET_ROCK,k%3?0x888786:0xaec2b4);
                    scour(t,q+.033f,a*.74f,.047f,.0101f,WOOD,0x978669);
                }
            }
            if(style==4||style==0) {
                // The landing and the travelling ship have been scraped
                // clean at the seams. Leave broken shell deposits in
                // clusters under the rubbing piece and on the quarters.
                for(int i=0;i<135;i++) {
                    float t=rng.range(-.92f,.92f),q=rng.range(6.13f,12.62f)-4.46f*sq(sq(t*t));
                    if(style==4&&side<0&&t>-.54f&&t<-.30f&&q>11.8f) continue;
                    bool drab=q<8.95f||q>10.95f;
                    for(int j=0;j<6;j++) {
                        Tint salt=drab?(j%2?0xd4cab0:0x777f57):0xb59073;
                        scour(t+rng.range(-.018f,.018f),q+rng.range(-.15f,.19f),
                            rng.range(.0007f,.0056f),rng.range(.017f,.072f),.0143f+j*.0006f,
                            drab?WOOD:DARK_WOOD,salt);
                    }
                }
            }
            for(int k=0;k<67;k++) {
                float t=(int(rng.index(29))-14)/16.f;
                float q=11.5f+rng.index(4);
                if(style==4&&side<0&&t>-.54f&&t<-.30f) continue;
                scour(t,q,rng.range(.007f,.031f),.053f,.0094f,WOOD,k%2?0xd6dbd6:0x858373);
                scour(t+.002f,q-.144f,.0029f,.243f,.009f,DARK_WOOD,0x8f807b);
            }
            for(float t:{-.812f,-.47f,-.353f,.42f}) {
                if(t<-.3f&&t>-.5f&&(side>0||style!=4)) continue;
                for(int k=0;k<46;k++) {
                    float q=rng.range(8.8f,11.68f);
                    scour(t+rng.range(-.024f,.025f),q,rng.range(.0013f,.019f),
                        rng.range(.029f,.112f),.0145f+k*.00005f,k%3?WOOD:DARK_WOOD,0xb6a583);
                }
            }
            // Tektaş Burnu inspired stone eye in a bedding of pitch.
            float location=.778f+.035f*sinf(style*2.36f);
            V3 o=surface(location,11.82f,.008f),n=outside(location,11.82f,side);
            Mesh eye;
            float eyeW=style%3==0?.281f:(style%3==1?.237f:.328f);
            float eyeH=style%4==1?.209f:.157f;
            ellipsoid(eye,{},V3(eyeW+.047f,eyeH+.029f,.055f)*h,DARK_WOOD,44,14,tar);
            ellipsoid(eye,Z*(.025f*h),V3(eyeW,eyeH,.052f)*h,MARBLE,56,18,style%3?0xbcbda4:0xd6cab9);
            post(eye,Z*(.069f*h),Z*(.082f*h),.118f*h,.11f*h,indigo?BLUE_PAINT:RED_PAINT,52,.003f*h);
            float iris=style%2?.068f:.094f;
            post(eye,Z*(.08f*h),Z*(.087f*h),iris*h,(iris-.005f)*h,DARK_WOOD,52,.003f*h,tar);
            if(style%3==1) {
                for(int k:{-1,1}) {
                    cord(eye,[&](float u) {
                        return h*V3{eyeW*(2*u-1),k*(eyeH+.021f)*sinf(PI*u),.031f};
                    },18,.021f*h,WOOD,0x846345,8);
                }
            }
            pin(eye,Z*(.086f*h),Z,.026f*h,0xafa482,BRONZE);
            for(int i=0;i<11;i++) {
                float a=rng.range(.17f,TAU);
                float b=rng.range(.013f,.11f);
                cord(eye,[&](float t) {
                    return h*V3{.107f*sinf(a+t*b),.107f*cosf(a+t*b),.0815f};
                },7,.0039f*h,DARK_WOOD,i%3?0x938377:0xc0b7a5,6);
            }
            for(int j=0;j<22;j++) {
                float a=rng.range(.002f,TAU),k=rng.range(.72f,.985f);
                V3 c=V3{eyeW*k*cosf(a),eyeH*k*sinf(a),.025f+.052f*sqrtf(1-k*k)};
                pin(eye,c*h,Z,.009f*h,0x887b61,MARBLE);
            }
            V3 x=normalize(cross(Y,n));
            geo::append(m,eye,{x,cross(n,x),n,o});
        }
    }
    void flooring(Mesh& m,bool portage,Rng& rng) const {
        // Butt joints stand on deck beams at z = 9.5 * n/16.
        float dz=L()/16;
        auto end=[&](float x,int s) {
            float a=0,b=1;
            for(int i=0;i<14;i++) {
                float t=(a+b)*.5f;
                if(at(s*t,12).x>x+.135f) a=t; else b=t;
            }
            return s*std::min(8.98f,L()*a);
        };
        for(int i=-10;i<=10;i++) {
            float x=i*.25f;
            float a=end(fabsf(x),-1),b=end(fabsf(x),1);
            int cuts=int(ceilf((b-a)/6));
            for(int j=1;j<=cuts;j++) {
                float z=j==cuts?b:roundf((mix(a,b,1.f/(cuts-j+1))+.49f*(i%2))/dz)*dz;
                if(z<=a+.07f) continue;
                Tint c=tone(0xdce4e7,rng.range(.56f,.97f));
                block(m,{x,deck-.043f,(z+a)*.5f},{.247f,.086f,z-a-.004f},WOOD,.009f,c);
                for(int k=-14;k<=14;k+=2) if(dz*k>a+.05f&&dz*k<z-.05f)
                    peg(m,{x,deck,dz*k},Y,.014f,0x616a72);
                for(float q:{a+.054f,z-.054f}) for(float f:{-.064f,.064f})
                    peg(m,{x+f,deck,q},Y,.015f,0x525565);
                a=z;
            }
        }
        for(int s:{-1,1}) {
            // Shelf clamps follow the bilge under the outside deck edges.
            sweep(m,[&](float u) {
                float z=mix(-8.95f,8.95f,u);
                return cut({at(z/L(),11,s).x-s*.19f,deck-.145f,z},X*.103f,Y*.078f,.011f);
            },50,DARK_WOOD,0x81889a);
            for(float t:{-.825f,.834f}) {
                float a=fabsf(at(t,14).x);
                block(m,{s*a*.47f,deck+.16f,t*L()},{a*.91f,.088f,.368f},WOOD,.012f,0xbab5a5);
                for(float f:{.22f,.76f}){
                    float x=s*a*f;
                    block(m,{x,deck+.059f,t*L()},{.125f,.118f,.306f},DARK_WOOD,.011f);
                    pin(m,{x,deck+.202f,t*L()},Y,.018f);
                }
            }
        }
        if(portage) for(float z:{-4.81f,-3.19f}) {
            float x=at(z/L(),12,-1).x;
            block(m,{x+.073f,1.72f,z},{.22f,.911f,.157f},DARK_WOOD,.028f,0xb4b1bd);
            pin(m,{x-.037f,1.71f,z},-X,.028f);
            seize(m,{x+.073f,2.053f,z},Y,.142f,.014f,3);
        }
        // Framed hold cover. The raised battens take a cargo rack, the
        // lifting eyes on the end boards remain accessible.
        for(int s:{-1,1}) {
            block(m,{1.05f*s,deck+.102f,2.75f},{.126f,.21f,2.63f},DARK_WOOD,.012f);
            block(m,{0,deck+.102f,2.75f+1.25f*s},{2.f,.21f,.127f},DARK_WOOD,.012f);
            for(float x:{-.87f,.87f}) {
                float z=2.75f+1.25f*s;
                cord(m,[&](float u){return V3{x+.102f*cosf(PI*u),deck+.21f+.094f*sinf(PI*u),z};},
                     9,.017f,ROPE,hemp);
                for(int f:{-1,1}) pin(m,{x+f*.10f,deck+.211f,z},Y,.027f,WHITE,BRONZE);
            }
        }
        for(int i=-4;i<=4;i++) {
            block(m,{i*.218f,deck+.181f,2.75f},{.216f,.09f,2.46f},WOOD,.01f,tone(0xdfdbc9,rng.range(.6f,.9f)));
            for(int s:{-1,1}) pin(m,{i*.218f,deck+.225f,2.75f+s*1.176f},Y,.011f);
        }
        for(float z:{1.623f,3.877f}) block(m,{0,deck+.285f,z},{1.97f,.12f,.084f},WOOD);
        for(float x:{-.952f,.952f}) block(m,{x,deck+.285f,2.75f},{.084f,.12f,2.21f},WOOD);
        // Belay the bales separately from the amphora rack. The short
        // boards against the feet take the first sideways thrust.
        for(int s:{-1,1}) {
            block(m,{1.486f+s*.681f,deck+.045f,-1.81f},{.063f,.09f,1.48f},DARK_WOOD,.009f);
            for(float z:{-2.04f,-1.56f}) {
                V3 eye={1.486f+s*.676f,deck+.118f,z};
                cord(m,[&](float u){
                    return eye+Y*(.076f*sinf(PI*u)-.034f)+Z*(.054f*cosf(PI*u));
                },10,.014f,BRONZE,0xb39770);
                for(int k:{-1,1}) pin(m,eye+V3{0,-.029f,.059f*k},Y,.017f);
                seize(m,eye+Y*.027f,Z,.026f,.011f,3);
            }
        }
        for(float z:{-2.04f,-1.56f}) {
            Line bridle;
            float skew=z<-2?.032f:-.019f;
            bridle.to({.81f,deck+.155f,z});
            bridle.bow({.84f,deck+.231f,z},{.824f,deck+.308f,z},{.968f,deck+.433f,z+skew});
            bridle.bow({1.149f,deck+.59f,z+skew},{1.166f,deck+.65f,z+skew},{1.299f,deck+.661f,z+skew});
            bridle.bow({1.36f,deck+.666f,z},{1.649f,deck+.661f,z},{1.702f,deck+.644f,z});
            bridle.bow({1.778f,deck+.624f,z},{2.054f,deck+.374f,z},{2.094f,deck+.306f,z});
            bridle.to({2.162f,deck+.155f,z});
            bridle.lay(m,.0145f,0xbba891);
        }
    }
    V3 bitt(float t,int s) const {
        V3 p=rim(t,s);
        return p+V3{-s*.103f,.13f,0}*H();
    }
    void fittings(Mesh& m) const {
        float h=H();
        for(int s:{-1,1}) for(float t:{-.855f,-.582f,-.277f,.157f,.42f,.74f,.886f}) {
            V3 p=bitt(t,s);
            sweep(m,[&](float f){
                float y=.194f-f*1.051f;
                float nip=.017f*expf(-sq((y+.015f)/.051f));
                auto r=cut(p+Y*(h*y),X*((.085f-nip)*h),Z*(.086f*h),h*(.016f+nip));
                for(unsigned i=0;i<r.size();i++)
                    r[i].y-=h*expf(-f*57)*(.014f+.012f*sinf(t*19+i*1.29f));
                return r;
            },28,DARK_WOOD,0xaba698);
            post(m,p+V3{0,.096f,-.246f}*h,p+V3{0,.096f,.246f}*h,.046f*h,.046f*h,WOOD,10,.009f*h,0xbdb6ae);
            pin(m,p-Y*(.223f*h)+X*(s*.155f*h),X*s,.024f*h);
            seize(m,p,Y,.115f*h,.022f*h,3,0xb29e80);
        }
    }
    void rudders(Mesh& m,bool alongside,float activeScale) const {
        // An aftermost thwart carries a pair of projecting bearings. Each
        // broad leaf is built up on a long stock, with an inboard tiller.
        float h=H(),z=-.812f*L(),w=at(-.812f,15).x;
        float top=rim(-.812f,1).y+.126f*h;
        beam(m,{-w-.486f*h,top,z},{w+.486f*h,top,z},.174f*h,.207f*h,DARK_WOOD,.018f*h);
        for(int s:{-1,1}) {
            V3 p={s*(w+.32f*h),top,z-.19f*h};
            for(int k:{-1,1}) {
                sweep(m,[&](float u){
                    float z=.282f-.342f*u;
                    float gap=.129f+.031f*sq(u);
                    float y=.091f+.042f*sinf(PI*u)-.056f*sq(u);
                    float bite=.011f*expf(-sq((u-.21f-.11f*k)/.104f))
                              +.009f*expf(-sq((u-.712f)/.084f));
                    auto r=cut(p+V3{k*(gap+.035f),.039f-.082f*u,z}*h,
                        X*((.038f-bite*.25f)*h),Y*((y-bite*.45f)*h),(.014f+bite)*h);
                    r[k>0?3:6]-=Y*(bite*h);
                    return r;
                },29,DARK_WOOD,0xd1af93);
                for(float f:{-.019f,.118f,.238f}) {
                    V3 head=p+h*V3{k*(f>0?.206f:.218f),.237f*f-.035f,f};
                    pin(m,head,X*k,.022f*h,0xa49374,BRONZE);
                }
                V3 stop=p+h*V3{k*.168f,.082f,.206f};
                post(m,stop-Y*(.11f*h),stop+Y*(.111f*h),.023f*h,.022f*h,WOOD,16,.004f*h,0xbfa986);
                post(m,stop+Y*(.085f*h),stop+Y*(.122f*h),.032f*h,.033f*h,BRONZE,14,.005f*h);
            }
            // Ship just the quay-side steering oar while unloading.
            if(alongside && s==1) continue;
            V3 v=normalize(V3{-s*.153f,1,.74f}),u=normalize(cross(v,Z));
            V3 a=p+v*(.97f*h),b=p-v*((top+.934f*h)/v.y);
            V3 g=normalize(cross(u,v));
            // Long feathered scarf. The stock comes down over the broad
            // leaf and is drawn into a shallow saddle under the turns.
            constexpr float start=1.566f,stop=1.687f;
            auto width=[](float d) {
                float t=saturate((d-.44f)/1.29f);
                return .245f+.046f*sinf(PI*(d+.17f)/1.86f)-.195f*t*t*(3-2*t);
            };
            auto thick=[](float d){
                return .028f+.026f*saturate((d+.17f)/1.68f)-.007f*saturate((d-1.66f)*7);
            };
            sweep(m,[&](float t) {
                float d=mix(-.17f,1.807f,t);
                float feather=saturate((d-1.68f)*7.8f);
                float w=width(d)-.037f*sq(feather)-.04f*expf(-sq(t/.043f));
                return cut(b+v*(d*h),g*(w*h),u*(thick(d)*h),h*(.017f-.005f*feather));
            },57,WOOD,0xb3aa9b);
            // Shape the fairing on both faces, above and below the whipping.
            auto stock=[](float d) {
                float seat=saturate((d-1.525f)*27)*saturate((1.73f-d)*31);
                return .062f+.005f*d-.0036f*seat;
            };
            std::vector<Knot> shaft;
            for(float f:{0.f,1.501f,1.531f,1.568f,1.702f,1.741f,2.1f})
                shaft.push_back({b+v*(f*h),stock(f)*h});
            shaft.push_back({a,.088f*h});
            tube(m,shaft,WOOD,24,0xc1b19e);
            for(int face:{-1,1}) {
                sweep(m,[&](float t){
                    float d=.164f+t*1.413f;
                    float w=width(d)*(.381f+.214f*t)*(.36f+.64f*saturate(t*4));
                    float y=thick(d)+(.007f+.012f*t)*(.116f+.88f*sinf(t*PI));
                    return cut(b+h*(v*d+u*((y-.013f)*face)),g*(w*h),u*(.013f*h),.009f*h);
                },35,WOOD,0xdfd0b4);
                for(float d:{.72f,1.006f}) for(int j:{-1,1})
                    pin(m,b+h*(v*d+u*(.054f*face)+g*(.083f*j)),u*face,.01f*h,0x765640);
            }
            // Four full turns in a single unbroken line. The short end
            // rides under the hauling part. Carry the latter back round
            // the throat and bind the two tapered ends abreast.
            auto coil=[&](float d,float phi,float offset=0.f) {
                float x=cosf(phi),y=sinf(phi);
                float w=width(d)+.011f,r=stock(d)+.012f;
                float oblong=1.f/powf(powf(fabsf(x)/r,3.f)+powf(fabsf(y)/w,3.f),1.f/3);
                return b+h*(v*d+(u*(s*x)+g*y)*(oblong+offset));
            };
            Line turn;
            V3 first=coil(start,0);
            V3 last=coil(stop,0);
            V3 neck=coil(1.618f,-.48f,.023f),other=coil(1.618f,-.718f,.021f);
            V3 tip=neck+v*(.164f*h);
            turn.to(tip);
            turn.to(neck);
            turn.bow(neck-v*(.05f*h),first-g*(.048f*h),first);
            turn.bend([&](float t){return coil(mix(start,stop,t),t*4*TAU);},169);
            turn.bow(last+g*(.063f*h),other+v*(.104f*h)+u*(s*.062f*h),other);
            V3 tail=other-v*(.143f*h)-g*(.011f*h);
            turn.bow(other-v*(.052f*h),tail+v*(.05f*h),tail);
            turn.lay(m,.014f*h,0xad8454);
            bindPair(m,neck,other,v,.014f*h,.0041f*h,5,0x866241);
            whip(m,tip,-v,.014f*h);
            whip(m,tail,v,.014f*h);
            // Oil-darkened axle under the compressed bearing wrap.
            post(m,p-v*(.204f*h),p+v*(.176f*h),.084f*h,.086f*h,DARK_WOOD,24,.005f*h,0x876954);
            for(int k:{-1,1}) {
                V3 q=p+v*(.155f*h*k);
                post(m,q-v*(.018f*h),q+v*(.018f*h),.093f*h,.093f*h,LEATHER,24,.004f*h,0xcfa779);
                // The stock is polished in a band where the line rubs.
                cord(m,[&](float t){
                    float f=TAU*t;
                    return q+h*(v*(k*(.028f+.005f*sinf(3*f+s)))+
                                       (u*cosf(f)+g*sinf(f))*.085f);
                },32,.004f*h,DARK_WOOD,0xa38564);
            }
            for(float f:{.056f,.21f,.6f,1.122f}) {
                pin(m,b+v*(f*h)+u*(s*.059f*h),u*s,.022f*h,0x958678,BRONZE);
            }
            seize(m,p,v,.099f*h,.019f*h,8,0x8f6840,31);
            // A reeving at each side of the bearing. The upper part of
            // the stock is held by two complete turns taken over the
            // wear pad, led through the cheeks and belayed on the pins.
            for(int k:{-1,1}) {
                Line stay;
                V3 start=p+h*V3{k*.168f,.135f,.206f};
                V3 finish=p+h*V3{-k*.168f,.17f,.206f};
                auto jaw=[&](float t){
                    float a=.619f+t*(PI-1.238f);
                    return p+h*(v*(k*.034f)+u*(k*.138f*cosf(a))-g*(.137f*sinf(a)));
                };
                stay.to(start+X*(k*.168f*h)+Z*(.044f*h));
                stay.to(start+Z*(.044f*h));
                stay.bend([&](float t){
                    return start+h*(Z*(.044f*cosf(PI*t))+X*(k*.044f*sinf(PI*t)));
                },16);
                stay.bow(p+h*V3{k*.152f,.149f,.082f},
                         jaw(0)+h*(u*(.027f*k)+g*.038f),jaw(0),15);
                stay.bend(jaw,32);
                stay.bow(jaw(1)+h*(g*.038f-u*(.027f*k)),
                         p+h*V3{-k*.151f,.168f,.084f},finish-Z*(.044f*h),15);
                stay.bend([&](float t){
                    return finish-h*(Z*(.044f*cosf(PI*t))+X*(k*.044f*sinf(PI*t)));
                },16);
                stay.to(finish+h*V3{-.14f*k,0,.044f});
                V3 end=finish+h*V3{-.242f*k,-.057f,.072f};
                stay.bow(finish+h*V3{-.169f*k,.004f,.044f},end+Y*(.044f*h),end);
                stay.lay(m,.019f*h,0xcea678);
                whip(m,end,stay.path[stay.path.size()-2]-end,.019f*h);
                whip(m,stay.path.front(),stay.path[1]-stay.path.front(),.019f*h);
                V3 centre=start+V3{k*.078f,0,.044f}*h;
                bindPair(m,centre,centre+Y*(.035f*h),X,.019f*h,.0078f*h,6,0x885d37);
            }
            V3 grip=a-v*(.211f*h);
            if(activeScale>0) {
                // A naturally crooked tiller drops to the hand, retaining
                // the full stock length and the same blade immersion.
                V3 hand=steerPoint(activeScale,s),root=grip+X*(s*.224f);
                V3 shoulder=hand+X*(s*.216f);
                post(m,root,grip-X*(s*.106f),.055f,.059f,WOOD,16,.006f);
                sweep(m,[&](float t){
                    float k=t*t*(3-2*t);
                    V3 p=mix(grip-X*(s*.066f),shoulder,t);
                    p.y=mix(grip.y,shoulder.y,k);
                    return cut(p,Y*mix(.062f,.038f,t),Z*mix(.05f,.035f,t),.018f);
                },18,WOOD,0xd3c2a8);
                V3 collar=hand+X*(s*.229f);
                post(m,collar,hand-X*(s*.146f),.032f/activeScale,.018f/activeScale,WOOD,18,.005f);
                seize(m,hand,X,.023f/activeScale,.004f/activeScale,20,0xa38a6b);
                for(int end:{-1,1})
                    seize(m,hand+X*(end*.092f/activeScale),X,.026f/activeScale,.005f/activeScale,2);
                pin(m,shoulder+Y*.035f,Y,.012f);
            } else {
                post(m,grip+X*(s*.232f*h),grip-X*(s*1.41f*h),.057f*h,.04f*h,WOOD,12,.009f*h);
                seize(m,grip-X*(s*1.29f*h),X,.05f*h,.012f*h,5);
            }
            seize(m,grip-v*(.106f*h),v,.097f*h,.019f*h,4);
            seize(m,grip+v*(.073f*h),v,.094f*h,.015f*h,2);
            pin(m,grip+Z*(.085f*h),Z,.027f*h);
        }
    }
};

// Lift and shroud tackle. The sheave is captive between the cheeks. A
// continuous grommet passes over the crown and back round the lower hook.
struct Purchase {
    Affine mount;
    float span,radius;
};
void tackle(Mesh& m,float span,float radius) {
    V3 x=X,y=Y,z=Z,b={},a=Y*span;
    float h=1;
    for(int s:{-1,1}) {
        V3 p=s==1?a:b;
        for(int j:{-1,1}) {
            V3 c=p+z*(j*.056f*h);
            sweep(m,[&](float t){
                float w=.091f*sqrtf(1-sq(1.89f*(t-.5f)));
                return cut(c+y*((t-.5f)*.294f*h),x*(w*h),z*(.022f*h),.007f*h);
            },9,WOOD,0xcbad85);
        }
        post(m,p-z*(.029f*h),p+z*(.029f*h),.063f*h,.063f*h,DARK_WOOD,13,.008f*h,0x665241);
        post(m,p-z*(.091f*h),p+z*(.091f*h),.016f*h,.016f*h,BRONZE,9,.002f*h);
        for(int j:{-1,1}) {
            V3 q=p+y*(j*.098f*h);
            block(m,q,V3{.045f,.041f,.042f}*h,WOOD,.008f,0xb5bbbf);
        }
        // Grommet rounds the block outside the cheeks. The middle
        // channel remains free for the two running parts.
        for(int j:{-1,1}) {
            post(m,p+z*(j*.077f*h),p+z*(j*.086f*h),.028f*h,.025f*h,BRONZE,14,.003f*h,0x9c8465);
        }
        Line grommet;
        grommet.bend([&](float t) {
            float f=t*TAU;
            return p+h*(x*((.086f+.022f*sq(sinf(f)))*sinf(f))
                +y*(s*(.032f+.195f*cosf(f)))+z*(.056f*sinf(f)));
        },42);
        grommet.lay(m,radius*.8f,0xc7a27a,5);
        seize(m,p+y*(s*.196f*h),y,.065f*h,.011f*h,3);
    }
    for(int j:{-1,1}) rope(m,a+x*(j*.069f*h),b+x*(j*.069f*h),radius*.68f,.004f*h,ROPE,4,7,hemp);
    for(int j:{-1,1}) {
        V3 p=j==1?a:b;
        cord(m,[&](float u){return p+h*.069f*(x*cosf(PI*u)+y*(j*sinf(PI*u)));},9,radius*.68f);
    }
}

struct Rig {
    Lines hull;
    bool set;
    float half,top,yardH,swing;
    std::vector<Purchase>* fittings=nullptr;
    void purchase(V3 a,V3 b,float gauge,float radius) const {
        V3 y=normalize(a-b);
        V3 z=normalize(cross(y,X));
        if(length2(z)<.91f) z=normalize(cross(y,Z));
        V3 x=cross(y,z);
        fittings->push_back({{x*gauge,y*gauge,z*gauge,b},length(a-b)/gauge,radius});
    }
    float h() const {return hull.H();}
    V3 spar(float u) const {
        float lift=hull.small&&yardH>6?.433f:set&&half<9.f?-.31f:
                   set&&half<9.2f?.417f:.084f*h();
        return V3{0,yardH,.385f*h()}+vector(rotY(swing),{u*half,lift*u,0});
    }
    V3 axis() const { return normalize(spar(1)-spar(-1)); }
    V3 normal() const {return normalize(cross(axis(),Y));}
    void mast(Mesh& m) const {
        float g=h(),floor=hull.small?.406f:deck;
        V3 heel=Y*floor;
        post(m,Y*(-.95f*g),Y*top,.218f*g,.107f*g,WOOD,23,.018f*g,0x827263);
        // Heel mortise in the keelson. Opposed cheeks take the thrust,
        // transverse shoulders and trenails restrain the step fore and aft.
        block(m,Y*(-.915f*g),V3{.744f,.103f,1.42f}*g,DARK_WOOD,.013f*g,0xb69d88);
        for(int k:{-1,1}) {
            block(m,V3{k*.282f,-.77f,0}*g,V3{.153f,.214f,1.11f}*g,WOOD,.018f*g,0xaf9487);
            block(m,V3{0,-.762f,k*.274f}*g,V3{.428f,.219f,.141f}*g,WOOD,.013f*g,0x978f7b);
            for(int j:{-1,1})
                pin(m,V3{k*.283f,-.663f,j*.421f}*g,Y,.038f*g,0x766151);
        }
        for(int s:{-1,1}) {
            // Partners and ledges locked across the deck, with fitted wedges.
            block(m,heel+X*(s*.294f*g)+Y*(.123f*g),V3{.182f,.246f,.912f}*g,WOOD,.017f*g,0x9f9287);
            block(m,heel+Z*(s*.31f*g)+Y*(.108f*g),V3{.448f,.216f,.189f}*g,DARK_WOOD,.015f*g);
            for(int k:{-1,1}) {
                pin(m,heel+V3{.29f*s,.246f,.36f*k}*g,Y,.03f*g,0xa9b29a,BRONZE);
            }
            beam(m,heel+V3{.84f*s,0,0}*g,heel+V3{.18f*s,.62f,0}*g,.162f*g,.14f*g,
                 DARK_WOOD,.017f*g,0xb6b1a6);
            pin(m,heel+V3{.36f*s,.43f,-.08f}*g,-Z,.022f*g);
        }
        for(float f:{.35f,.689f,1.242f}) seize(m,heel+Y*(f*g),Y,.211f*g,.022f*g,f<1?4:2);
        for(float f:{.192f,.357f,.581f,.832f,1.124f}) seize(m,Y*(top-f*g),Y,.128f*g,.021f*g,3);
        post(m,Y*(top-.11f*g),Y*(top+.108f*g),.144f*g,.134f*g,WOOD,16,.024f*g,0xb69c7a);
        // The lower ends of the shrouds terminate in pairs of stropped
        // blocks. The tails are turned back down and close seized.
        for(int s:{-1,1}) for(int i=0;i<(hull.small?2:3);i++) {
            float t=i==0?-.582f:(i==1?-.277f:.157f);
            // On the downwind quarter a forward shroud would chafe the
            // bellying canvas. Bring the leg to the aftermost bitt.
            if(set&&i==2) t=-.855f;
            V3 p=hull.bitt(t,s),q=Y*(top-(.37f+.226f*i)*g)+X*(s*.123f*g);
            V3 d=normalize(q-p);
            float v=1.12f+.345f*i;
            if(i==1) v+=.22f*s;
            V3 a=p+d*((v+1.01f)*g),b=p+d*(v*g);
            rope(m,q,a+d*(.21f*g),.027f*g,.066f*g,ROPE,15,8,0x51443a);
            rope(m,b-d*(.212f*g),p,.029f*g,.022f*g,ROPE,8,7,0x635247);
            purchase(a,b,g,.023f);
            V3 tail=p+d*(v*.83f*g)+Z*(.086f*g);
            rope(m,a-X*(.049f*g),tail,.012f*g,.024f*g,ROPE,8,5,hemp);
            rope(m,tail,p+Z*(.076f*g),.012f*g,.03f*g);
            seize(m,p+d*(.31f*g),d,.037f*g,.011f*g,4);
        }
        for(int s:{-1,1}) {
            V3 p=hull.at(s,15)*V3{0,1,1}+Y*(.114f*g);
            V3 q=Y*(top-.205f*g)+Z*(s*.114f*g);
            rope(m,p,q,.024f*g,.076f*g,ROPE,17,7,0x594533);
            seize(m,p+normalize(q-p)*(.57f*g),q-p,.034f*g,.014f*g,5);
        }
    }
    void yard(Mesh& m) const {
        float g=h();
        for(int s:{-1,1}) {
            // Pair of crossed, scarfed fir poles.
            post(m,spar(-s*.122f)+Y*(s*.072f*g),spar(s),.12f*g,.061f*g,WOOD,16,.011f*g,0x9a806e);
            for(float f:{.043f,.092f,.135f,.274f,.55f,.818f,.923f,.96f}){
                float r=f<.12f?.173f:mix(.122f,.068f,f);
                seize(m,spar(s*f)+Y*(s*.072f*g*(1-f)),axis(),r*g,.016f*g,f<.12f?4:3);
            }
            V3 p=spar(s*.923f),q=Y*(top-.314f*g);
            rope(m,p,q,.02f*g,.126f*g,ROPE,18,7,hemp);
            V3 b=hull.bitt(-.855f,s),v=normalize(p-b);
            float slack=.144f*g;
            V3 a=p-.41f*g*v,d=a-.564f*g*v;
            rope(m,p,a+.214f*g*v,.019f*g,.017f*g);
            purchase(a,d,g,.021f);
            rope(m,d-v*.21f*g,b,.017f*g,slack,ROPE,19,7,0x866950);
            rope(m,spar(s*.148f),q-Y*.346f*g,.034f*g,.038f*g,ROPE,12,8,0x6a5143);
            rope(m,q-Y*.346f*g,hull.bitt(.157f,s),.019f*g,.061f*g,ROPE,16,7,0x926341);
        }
        float radius=.218f-.111f*(yardH+.95f*g)/(top+.95f*g);
        seize(m,Y*yardH,Y,(radius+.02f)*g,.026f*g,5);
        // Parrel circles both the mast and the doubled centre of the yard.
        for(float d:{-.081f,0.f,.081f})
            cord(m,[&](float f){
                float a=TAU*f;
                return V3{0,yardH+d*g,0}+g*(axis()*(.24f*cosf(a))+Z*(.162f+.378f*sinf(a)));
            },27,.032f*g,ROPE,0x977054,8);
    }
    V3 canvas(float u,float v) const {
        // u runs across the yard, v from head to foot. The cloth is cut
        // narrower at the foot. Each long cloth balloons between seams,
        // with smaller bias creases growing from the two lower cringles.
        float f=1-u*u,w=sinf(PI*v),k=sinf(PI*(u+1)*9);
        float draught=1.38f*w*(1-.65f*u*u)+v*(.94f*f-.138f*u);
        float valley=.059f*k*k*(.43f+w);
        float pull=.075f*sinf(46*u-14*v+3*w)*sq(v)*(.23f+u*u);
        float ripple=.049f*sinf(41*v-6*u)*powf(fabsf(u),5.f)*w;
        float warp=.026f*w*sinf(34*v+13*u-4*k)+.049f*w*sinf(15*v+6*u*u);
        float crease=.064f*sinf(26*u-4*w-7*v+half)*sq(k)
                    +.046f*sinf(33*v+11*u+2*k)*(.71f+.29f*sinf(12*u+4*v));
        float bias=.051f*sq(v)*sinf(73*u+16*v+3*w)*(.43f+.57f*u*u);
        return spar(.927f*u*(1-.182f*v)) - Y*(.113f+v*(10.3f-.88f*f+.17f*u)+.064f*k*k*v
                    +.03f*sinf(21*u+v*5)*w)
            +normal()*(draught+valley+pull+ripple+.047f*sinf(17*u+2*v)*w+w*crease+bias)
            +axis()*(.32f*w*(1-.67f*u*u)+warp);
    }
    void linen(Mesh& cloth) const {
        Rng rng(seed+uint32_t(half*641));
        auto piece=[&](float u0,float u1,float v0,float v1,int cols,int rows,Tint c,float offset) {
            std::vector<V3> grid;
            for(int j=0;j<=rows;j++) for(int i=0;i<=cols;i++) {
                float u=mix(u0,u1,float(i)/cols),v=mix(v0,v1,float(j)/rows);
                grid.push_back(canvas(u,v)+normal()*offset);
            }
            auto first=cloth.tris.size();
            geo::sheet(cloth,cols+1,rows+1,grid,.0042f,SAIL,c);
            V3 e=axis(),head=spar(0);
            // Warm ochre on the old bolt ropes. Broad damp patches
            // survive at a distance where individual yarns disappear.
            for(auto i=first;i<cloth.tris.size();++i) {
                auto& tri=cloth.tris[i];
                V3 q=tri.a+(tri.e1+tri.e2)/3.f-head;
                float x=dot(q,e),y=-q.y;
                float mottled=.036f*sinf(2*y+.61f*x)*sinf(5*x+2*y+half);
                float foot=saturate((y+.242f*sinf(2.4f*x)-8.4f-.014f*x*x)*.95f);
                float oil=0;
                for(int k=0;k<12;++k) {
                    float a=half*6.87f+k*13.13f;
                    float dx=(x-7.22f*cosf(a)+mottled*1.84f)/(.237f+.64f*sq(cosf(a*6)));
                    float dy=(y-5.01f-4.52f*sinf(a*2.51f)-.39f*sinf(.67f*x+1.42f*y))/
                             (.29f+.72f*sq(sinf(a*3)));
                    oil+=expf(-sq(dx)-sq(dy));
                }
                float age=.047f+.176f*foot+.293f*oil+.024f*sinf(x+.41f*y)+mottled;
                tri.tint=tint(untint(c)*(V3(1)-V3(.71f,.911f,1.268f)*age));
            }
        };
        for(int i=0;i<18;i++) {
            float u=i/9.f-1,b=(i+1)/9.f-1;
            piece(u,b,0,1,10,48,tone(i%4?flax:0xf2e7d9,rng.range(.761f,1.029f)),0);
            cord(cloth,[&](float t){return canvas(u,t);},48,.019f,SAIL,0x9e856c);
            if(i%2==0) piece(u,u+.0051f,0,1,1,48,0xb69670,-.007f);
            // Short reefing tails on doubled fabric near the central seam.
            if(i>0&&i%2==1) {
                piece(u-.009f,u+.009f,.487f,.516f,2,3,0xddc299,-.008f);
                V3 p=canvas(u,.501f)-normal()*.031f;
                cord(cloth,[&](float f){return p+.043f*(axis()*cosf(TAU*f)+Y*sinf(TAU*f));},
                     17,.013f,ROPE,0x8e6e4c);
                for(int s:{-1,1}) {
                    float len=rng.range(.182f,.49f);
                    cord(cloth,[&](float t){
                        return canvas(u,.501f+t*len*.1f)-normal()*(.034f+.04f*sinf(t*PI))
                          +axis()*(s*(.019f+.061f*t)+.048f*sinf(t*5)*t);
                    },13,.013f,ROPE,0xb0865e);
                }
            }
        }
        for(int j=0;j<5;j++) {
            float v=j/4.f;
            cord(cloth,[&](float u){return canvas(2*u-1,v);},180,j==4?.031f:.022f,SAIL,0x9c7c54);
        }
        for(int s:{-1,1}) {
            piece(s*.980f,s*.996f,0,1,2,48,0xb1642f,.007f*s);
            cord(cloth,[&](float t){return canvas(s,t);},48,.032f,ROPE,0xb49261,8);
            V3 clew=canvas(s,1);
            seize(cloth,clew+Y*.081f,Y,.073f,.018f,5);
            ellipsoid(cloth,clew,{.102f,.122f,.098f},ROPE,11,6,0xa58870);
        }
        piece(-1,1,.979f,.992f,180,1,0xda955a,-.007f);
        for(int i=0;i<=18;i++) {
            float u=i/9.f-1;
            V3 p=spar(u*.927f);
            float r=fabsf(u)<.14f?.201f:mix(.167f,.144f,fabsf(u));
            cord(cloth,[&](float f){
                float a=f*2*TAU;
                return p+axis()*(.075f*(f-.5f))+Y*(r*sinf(a)-.056f)+normal()*(.126f*cosf(a));
            },28,.017f,ROPE,hemp);
        }
    }
    void sheets(Mesh& clews) const {
        for(int s:{-1,1}) {
            V3 p=canvas(s,1),b=hull.bitt(-.582f,s),d=normalize(b-p);
            V3 a=p+d*.362f,t=p+d*1.314f;
            rope(clews,p,a-d*.19f,.027f,.021f);
            purchase(t,a,1,.025f);
            rope(clews,t+d*.212f,b,.022f,.118f,ROPE,19,7,0x876c53);
        }
    }
    void brails(Mesh& m) const {
        for(int s:{-1,1}) {
            // Brails rise on the windward face. Small eyes on the seams
            // hold them to the changing camber of the sail.
            for(int i:{2,5,8}) {
                float u=s*i/9.f;
                cord(m,[&](float v){return canvas(u,v)-normal()*(.038f+.038f*sq(sinf(PI*4*v)));},
                     48,.021f,ROPE,0x785436);
                for(float v:{.25f,.5f,.75f,1.f}) {
                    V3 c=canvas(u,v)-normal()*.02f;
                    cord(m,[&](float t){
                        float a=t*TAU;
                        return c+axis()*(.051f*sinf(a))+normal()*(.042f*cosf(a));
                    },10,.009f,ROPE,hemp,5);
                }
            }
        }
    }
    // Lowered yard in port. Between consecutive gaskets the bundled sail
    // hangs in deep scallops. A series of alternate bias folds turns over
    // the lower edge. Keep the bundle closed through both tucked ends.
    void furl(Mesh& m,int style,std::vector<Mesh>& lips) const {
        float g=h();
        Rng rng(seed+523+style*833);
        bool close=style==1||style==7||style==8;
        int rows=close?44:30;
        // The clews are raised before gathering the weight of the centre.
        // A slack gasket lies low against one taut neighbour. The bundle
        // bends through the whole reef instead of starting at the same
        // height between successive rope pairs.
        std::vector<float> stations;
        if(style==1) stations={-.91f,-.703f,-.411f,-.247f,.104f,.319f,.526f,.839f,.92f};
        else if(style==7) stations={-.923f,-.672f,-.299f,-.125f,.184f,.56f,.898f};
        else if(style==8) stations={-.921f,-.605f,-.352f,.087f,.297f,.739f,.921f};
        else {
            int n=hull.small?6+style%2:8+style%3;
            for(int i=0;i<=n;i++)
                stations.push_back(mix(-.909f,.909f,float(i)/n)+(i&&i<n?rng.range(-.051f,.051f):0));
        }
        int n=int(stations.size())-1;
        lips.resize(n);
        auto drop=[style](float x){
            return .152f+.215f*(1-x*x)*(.58f+.36f*cosf(14*x+style)+.27f*cosf(9*x-.4f));
        };
        auto throat=[style](float x){return .097f+.017f*sinf(23*x+style);};
        for(int i=1;i<=n;i++) {
            float a=stations[i-1],b=stations[i];
            float span=(b-a)*half;
            int folds=close?std::clamp(int(31*span/g),28,76):24;
            float sag=rng.range(.56f,1.06f)*sqrtf((b-a)*n*.55f);
            float phase=rng.range(-PI,PI);
            float pull=rng.range(-.89f,.883f);
            float spread=rng.range(.369f,.812f);
            float twist=rng.range(-.737f,.689f);
            if(style==1) {
                constexpr float hangs[]{.625f,.919f,.516f,1.13f,.691f,.473f,.752f,.345f};
                constexpr float bias[]{-.44f,-.65f,.35f,.474f,.87f,-.669f,-.578f,-.528f};
                sag=hangs[i-1]; pull=bias[i-1];
            }
            float c=fminf(.19f,.069f*g/span);
            // The first 6 cm of a flake disappear under each turn.
            // Draw the cloth sharply into the throat, then ease out
            // a biased stack of narrow valleys and broad ridges.
            auto open=[&](float u) {
                float s=saturate((u-c)/(1-2*c));
                float mouth=saturate(std::min(u,1-u)*span/(.256f*g));
                float pullUp=sinf(PI*s)*(1+.116f*cosf(3.6f*PI*u+phase));
                return powf(fmaxf(0,pullUp),spread)*(1+pull*(s-.5f))*(.64f+.36f*mouth);
            };
            auto at=[&](float u,float v) {
                float x=mix(a,b,u),p=open(u);
                float k=TAU*v+(.12f*sinf(5*u+phase)+twist*(u-.5f))*p;
                float lean=k-.49f*u+.15f*phase;
                float creases=(.028f*sinf(6*lean)+.014f*cosf(9*k+4*u+phase)
                            -.038f*sq(sq(cosf(4*lean-.51f*sinf(11*u+phase)))));
                float t=(1-.23f*x*x)*p*sag*(1+.052f*sinf(8*u+phase));
                float base=mix(drop(a),drop(b),u);
                float r=mix(throat(a),throat(b),u);
                float y=-(base+.219f*t)+(r+.21f*t+.68f*creases*p)*cosf(k);
                float d=(r+.014f*t+.45f*creases*p)*sinf(k)+.079f*p*sinf(u*4+phase);
                return spar(x)+(Y*y+normal()*d)*g;
            };
            std::vector<V3> grid;
            // Sample uniformly in the body with extra rings at the pinch.
            auto pos=[](float u){return .64f*u+.18f*(1-cosf(PI*u));};
            for(int j=0;j<=rows;j++) for(int k=0;k<=folds;k++)
                grid.push_back(at(pos(k/float(folds)),j/float(rows)));
            geo::sheet(m,folds+1,rows+1,grid,.004f*g,SAIL,tone(flax,rng.range(.665f,.896f)));
            // Each wide lap has a returning lip around a folded selvedge.
            // The loose lower lap inclines about the line of its gaskets.
            // Its root remains buried inside the fixed cloth on either side.
            for(int side:{-1,1}) {
                bool front=side==(style==7||style==8?1:-1);
                bool wide=(b-a)>.258f && front && close;
                int laps=front&&close?(wide?3:2):1;
                for(int j=0;j<laps;j++) {
                    bool top=j>0;
                    int layers=front&&close?18:8;
                    Mesh& out=top?m:lips[i-1];
                    float amplitude=rng.range(.84f,1.122f);
                    float tuck=phase+.927f*j+side;
                    auto flap=[&](float u,float f) {
                        float e=open(u),x=mix(a,b,u);
                        float fall=e*sag*(1-.21f*x*x);
                        float pinch=sq(1-sinf(PI*u));
                        float r=mix(throat(a),throat(b),u);
                        float biased=.041f*cosf(5.91f*u+tuck)+.018f*sinf(16*u+phase)
                                    +.011f*sinf(29*u-tuck)+.091f*twist*(u-.5f);
                        float height=!top?.584f:(wide?(j==2?.181f:.363f):.302f);
                        // The raised toe of each fold is flatter than
                        // its slack neighbour. Two curving valleys fan
                        // out from the tie and turn back to the surface.
                        float draw=4.9f*f+4.67f*twist*u+2.37f*sinf(PI*u+tuck);
                        float q=11.f*f+6.77f*pull*u+1.69f*cosf(9*u+tuck);
                        float crease=.026f*sinf(draw)+.014f*sinf(q)-.021f*sq(sq(cosf(draw)))
                                   +.011f*cosf(28*u+7*f+tuck)+.012f*cosf(47*u-3*f+phase);
                        float gathers=.036f*sq(sinf(22*u-2.9f*f+phase))-.052f*sq(sq(sinf(q)));
                        float y=mix(top?.81f:.55f,top?(j==1?-.205f:.18f):-.814f,f)*r;
                        float radius=sqrtf(fmaxf(0,sq(r)-sq(y)));
                        float lift=top?(j==2?.02f:-.014f):-.083f;
                        float slope=fall*height*amplitude+e*(biased+.034f*sq(sinf(q*.198f)));
                        float level=y-mix(drop(a),drop(b),u)+mix(lift*e,-slope,f)
                                 +e*(.017f*sinf(10*u-tuck+f*4)+.007f*cosf(38*u-2*f))*f;
                        float reach=.123f+.115f*j;
                        float wrinkles=crease*.886f+pinch*gathers+.019f*sinf(PI*1.29f*f);
                        float depth=radius+.003f*j+e*(-.05f+(reach+.05f+wrinkles)*tanhf(5.81f*f));
                        depth-=.018f*e*sq(sq(sq(f)));
                        depth=side*depth+.079f*e*sinf(u*4+phase);
                        return spar(x)+g*(Y*level+normal()*depth);
                    };
                    grid.clear();
                    for(int y=0;y<=layers;y++) for(int k=0;k<=folds;k++)
                        grid.push_back(flap(pos(k/float(folds)),y/float(layers)));
                    auto color=tone(top?0xfdebd0:0xf4dfc3,rng.range(.773f,1.001f));
                    auto before=out.tris.size();
                    geo::sheet(out,folds+1,layers+1,grid,.006f*g,SAIL,color);
                    // Damp bands wick away from the heavy edge. Patches
                    // under the turns pick up pitch from the rope.
                    V3 origin=spar(a);
                    for(size_t k=before;k<out.tris.size();k++){
                        auto& tri=out.tris[k];
                        V3 point=tri.a+(tri.e1+tri.e2)/3.f;
                        float u=saturate(dot(point-origin,axis())/span);
                        float depth=dot(spar(mix(a,b,u))-point,Y)/g;
                        float edge=saturate((depth-.19f)/(.13f+sag*.54f));
                        float mottling=.5f+.23f*sinf(24*u+depth*21)+.15f*cosf(49*u-17*depth+tuck)
                                      +.127f*sinf(77*u+29*depth);
                        float damp=.191f*edge+.249f*sq(mottling)*edge;
                        float soot=.38f*expf(-sq(std::min(u,1-u)*span/(.231f*g)));
                        tri.tint=tone(color,(1-damp)*(1-soot)*(.952f+.083f*mottling));
                    }
                    float gauge=g*(top?.011f:.017f);
                    cord(out,[&](float u){return flap(pos(u),1);},folds,gauge,SAIL,
                        tone(color,top?.732f:.552f),8);
                    if(front) {
                        cord(out,[&](float u){return flap(pos(u),.951f);},folds,.005f*g,SAIL,color);
                        if(close&&!top) {
                            // Passing stitches hold the heavier boltrope
                            // in its turned seam. Several turns sit over
                            // the end splices instead of a uniform selvedge.
                            auto knot=[&](float u) {
                                V3 p=flap(u,1);
                                V3 v=normalize(flap(u+.001f,1)-flap(u-.001f,1));
                                seize(out,p,v,gauge,.003f*g,3,0xb99368,8);
                            };
                            for(float k:{.128f,.486f,.858f}) knot(k+.032f*cosf(phase+7*k));
                        }
                        if(close && i%3==2 && j==laps-1) {
                            // A stitched replacement laid on this exact
                            // surface. Reuse host vertices and both edge
                            // stations to keep the mend in contact.
                            int x0=folds/2-4,y0=6;
                            std::vector<V3> mend;
                            V3 off=normal()*(g*.008f*side);
                            for(int y=0;y<=7;y++) for(int x=0;x<=8;x++) {
                                V3 p=grid[(y+y0)*(folds+1)+x0+x];
                                float roll=.005f*sinf(6.21f*x+2.79f*y);
                                if(x==0||x==8) p+=axis()*(g*(roll+.001f*y));
                                if(y==0||y==7) p+=Y*(g*(.0019f*sinf(2*x+tuck)+.00042f*x));
                                mend.push_back(p+off);
                            }
                            geo::sheet(out,9,8,mend,.009f*g,SAIL,0xc8ad91);
                            for(int s:{0,8}) for(int y=0;y<7;y++) {
                                auto p=mend[s+9*y],q=mend[s+9*y+9];
                                rope(out,p,mix(p,q,.73f),.004f*g,.001f*g,ROPE,2,5,0x745f49);
                            }
                            for(int s:{0,7}) for(int x=0;x<8;x++) {
                                auto p=mend[9*s+x],q=mend[9*s+x+1];
                                rope(out,p,mix(p,q,.66f),.003f*g,.001f*g,ROPE,2,5,0x866b4c);
                            }
                        }
                    }
                }
            }
        }
        for(float x:stations) {
            V3 p=spar(x);
            float low=-drop(x);
            if(x==stations.front()||x==stations.back())
                ellipsoid(m,p+Y*(low*g),V3{.075f,throat(x),throat(x)}*g,SAIL,17,11,0xb69876);
            int wraps=rng.chance(.38f)?3:2;
            float bias=rng.range(-.069f,.082f);
            float seat=throat(x)+.019f;
            float high=fabsf(x)<.118f?.072f:signNZ(x)*.064f*(1-fabsf(x));
            float rad=fabsf(x)<.118f?.132f:.126f-.059f*fabsf(x);
            Line binding;
            auto point=[&](float lap,float y,float d){
                return p+g*(Y*y+normal()*d+axis()*(.046f*(lap-wraps*.5f)-bias*y));
            };
            for(int i=0;i<wraps;i++) {
                for(int s:{-1,1}) {
                    float level=s<0?low:high;
                    float r=s<0?seat:rad+.013f;
                    binding.bend([&](float u) {
                        return point(i+(s<0?.38f*u:.5f+.38f*u),
                            level+s*r*sinf(PI*u),s*r*cosf(PI*u));
                    },19);
                }
            }
            auto end=point(wraps,low,-seat);
            binding.to(end);
            if(style==1) binding.lay(m,g*.0198f,0xcaa880,5);
            else {
                std::vector<Knot> turns;
                for(auto q:binding.path) turns.push_back({q,.021f*g});
                tube(m,turns,ROPE,9,rng.chance(.3f)?0x927350:0xcaa880);
            }
            V3 knot=point(.5f*wraps,low,-seat-.016f);
            seize(m,knot,axis(),.038f*g,.013f*g,wraps+2,0x9f7149);
            float bend=rng.range(-.108f,.085f);
            for(int s:{-1,1}) {
                float len=rng.range(.105f,.371f)*(x<-.77f?1.72f:1.f);
                Line tail;
                tail.to(s<0?binding.path.front():end);
                V3 over=knot+axis()*(s*.031f*g)-normal()*(.04f*g);
                tail.bow(tail.path.front()-Y*(.063f*g),over+axis()*(s*.04f*g),over);
                V3 below=over-g*(normal()*.043f+Y*len-axis()*(bend+.04f*s));
                tail.bow(over-Y*(.062f*g),below+Y*(.086f*g)-axis()*(.048f*g*s),below);
                std::vector<Knot> strand;
                for(auto q:tail.path) strand.push_back({q,.016f*g});
                tube(m,strand,ROPE,7,0xb78a55);
                whip(m,below,tail.path[tail.path.size()-2]-below,.016f*g);
            }
        }
    }
};

Mesh gangway() {
    // Hinge end bears on the 1.38 m deck. A shoe under the other end
    // sits on the 1.50 m quay. Guard cleats limit sideways travel.
    Mesh m; Rng rng(seed+140);
    float x0=-2.05f,x1=-7.24f;
    auto p=[&](float u){return V3{mix(x0,x1,u),mix(1.38f,1.535f,u),-4};};
    for(float z:{-.468f,-.12f,.12f,.468f}) {
        beam(m,p(0)+Z*z+Y*.069f,p(1)+Z*z+Y*.069f,.123f,.142f,DARK_WOOD,.015f,0xb9aaa2);
    }
    // A single transverse spindle passes through all four stringers.
    // Fixed to the plank, free to turn in the outboard bearing blocks.
    V3 pivot={-2.16f,1.456f,-4};
    post(m,pivot-Z*.736f,pivot+Z*.736f,.029f,.029f,BRONZE,24,.004f,0x958660);
    for(int s:{-1,1}) {
        V3 p=pivot+Z*(s*.713f);
        post(m,p-Z*.009f,p+Z*.009f,.044f,.044f,BRONZE,22,.004f,0x8a805f);
        post(m,p+Z*(s*.013f)-Y*.034f,p+Z*(s*.013f)+Y*.041f,.006f,.008f,
             BRONZE,10,.0015f,0x66533b);
    }
    // Tapered bedding fills the slope from the quay arris.
    sweep(m,[&](float u){
        float x=-6.481f-.756f*u,y=1.513f+.023f*u;
        return cut({x,(y+1.499f)*.5f,-4},Y*((y-1.499f)*.5f),Z*.547f,.001f);
    },4,WOOD,0x83715b);
    // The shore shoe carries a narrow, wet strip where it stands
    // on the coping. Two oak pegs wedge its outer sides to the runners.
    for(int s:{-1,1}){
        V3 q={-7.016f,1.522f,-4+s*.471f};
        post(m,q-Y*.019f,q+Y*.061f,.016f,.012f,DARK_WOOD,14,.002f);
        V3 side=q+Z*(.076f*s);
        post(m,side-Z*(.071f*s),side+Z*(s*.009f),.012f,.011f,WOOD,12,.002f,0x9c7d5e);
        sweep(m,[&](float t){
            float h=.0035f+.0014f*sinf(t*31+s);
            return cut({-6.51f-.71f*t,1.503f,-4+s*.546f},Y*h,Z*.003f,.001f);
        },19,DARK_WOOD,0x423933);
    }
    for(int i=0;i<25;i++) {
        float t=(i+.5f)/25.f;
        V3 q=p(t)+Y*.173f;
        float w=rng.range(.563f,.596f);
        beam(m,q-Z*w,q+Z*w,.202f,.071f,WOOD,.008f,tone(0xf6ede2,rng.range(.62f,.91f)));
        for(int j:{-1,1}) pin(m,q+Z*(j*.47f)+Y*.036f,Y,.015f);
        if(i%4==2) {
            sweep(m,[&](float u){
                float wear=.008f*sq(sinf(PI*u))+.004f*sq(sinf(17*u));
                return cut(q+V3{0,.051f-wear*.5f,(u-.5f)*1.117f},
                           X*(.032f-.5f*wear),Y*(.016f-.5f*wear),.007f);
            },23,DARK_WOOD,0xcab69d);
            for(float z:{-.41f,.41f}) pin(m,q+Z*z+Y*.066f,Y,.009f);
        }
    }
    for(float t:{.06f,.94f}) {
        for(int s:{-1,1}) {
            V3 q=p(t);
            Line strap;
            for(int i:{-1,0,1}) {
                auto at=[&](float y,float z) {return q+V3{i*.033f,y,s*z};};
                strap.to(at(.176f,.378f));
                strap.to(at(.222f,.378f));
                strap.to(at(.222f,.602f));
                strap.to(at(.13f,.602f));
                strap.to(at(.118f,.546f));
                strap.to(at(-.013f,.546f));
                strap.to(at(-.013f,.39f));
                post(m,at(.2f,.378f),at(.211f,.378f),.026f,.022f,BRONZE,10,.003f);
            }
            strap.to(q+V3{.035f,.166f,s*.378f});
            strap.fair(.027f);
            strap.lay(m,.014f,0xbda27c);
        }
    }
    return m;
}

void bearings(Mesh& m) {
    for(int s:{-1,1}) {
        V3 q={-2.16f,deck,-4+s*.655f};
        block(m,q+Y*.027f,{.418f,.056f,.096f},DARK_WOOD,.009f,0xafa08b);
        sweep(m,[&](float u){
            float x=.148f*(2*u-1);
            float h=.024f+.048f*expf(-sq(x/.106f));
            return cut(q+X*x+Y*h,Y*h,Z*.042f,.01f);
        },27,WOOD,0xddccb2);
        for(int side:{-1,1}) {
            V3 p=q+X*(side*.151f);
            post(m,p-Y*.035f,p+Y*.059f,.012f,.015f,BRONZE,14,.0025f);
            pin(m,p+Y*.057f,Y,.016f,0x8b714a,BRONZE);
        }
        for(int k:{-1,1}) {
            V3 b=q+Y*.076f+Z*(k*.042f);
            post(m,b-Z*.006f,b+Z*.006f,.059f,.059f,BRONZE,22,.006f,0x8d7d62);
        }
    }
}

Mesh net(const Lines& l,int handed) {
    // Gathered trammel net with folded selvedges and a line of corks.
    Mesh m;
    auto at=[&](float u,float v) {
        float t=mix(.219f,.587f,u);
        V3 p=l.rim(t,handed);
        float pleat=.036f*sinf(32*u+8*v)+.038f*sinf(9*u-4*v);
        float b=saturate(v*3.4f);
        p.x+=handed*(mix(-.185f,.145f,b)+pleat);
        p.y+=.005f+.034f*sinf(PI*b)-saturate((v-.29f)*1.408f)*(.503f+.192f*sinf(PI*u)+.124f*sinf(16*u));
        p.z+=.071f*sinf(v*5+3*u)+.081f*v*sinf(17*u);
        return p;
    };
    for(int j=0;j<=22;j++) {
        cord(m,[&](float t){return at(t,j/22.f);},40,j&&j!=22?.0037f:.012f,ROPE,0xbfa97c,5);
    }
    for(int j=0;j<=34;j++) {
        cord(m,[&](float t){return at(j/34.f,t);},22,.0048f,ROPE,0xac8f65,5);
        for(float v:{.263f,.994f}) if(!(j%4))
            ellipsoid(m,at(j/34.f,v),{.024f,.024f,.052f},v<.5f?WOOD:WET_ROCK,9,5,0xd9c594);
    }
    for(int end:{-1,1}) {
        float u=end<0?0:1;
        V3 peg=l.bitt(end<0?.157f:.74f,handed);
        rope(m,at(u,.274f),peg,.011f,.021f);
        seize(m,peg,Y,.07f,.011f,3,0xa79477);
        cord(m,[&](float v){
            return mix(peg,at(u,.01f),v)-Y*(.116f*v*(1-v));
        },10,.009f);
    }
    return m;
}

// The pin projects past the rail. Each turn has its own seat on the
// pin. Keep the aftermost leg long and fan out below the gathering turns.
Mesh coils(const Lines& l,int pattern,int s) {
    Mesh m;
    float h=l.H();
    int n=pattern==2?4:pattern==1?6:5;
    auto at=[&](float x,float y,float z) {return V3{s*x,y,z}*h;};
    float span=.047f*(n-1),mid=.081f+span*.5f;
    beam(m,at(0,.105f,0),at(.233f,.105f,0),.104f*h,.109f*h,WOOD,.018f*h,0xc0a077);
    post(m,at(.218f,.096f,-.081f),at(.218f,.096f,.158f+span),.051f*h,.046f*h,
         DARK_WOOD,16,.008f*h,0xb4a289);
    post(m,at(.218f,.096f,.112f+span),at(.218f,.096f,.144f+span),.057f*h,.061f*h,
         WOOD,17,.006f*h,0xb6bdaf);
    pin(m,at(.218f,.096f,.155f+span),Z,.017f*h);
    pin(m,at(.226f,.16f,0),Y,.015f*h);
    Line line;
    line.to(at(.249f,-.423f,mid));
    line.bow(at(.225f,-.363f,mid),at(.242f,-.195f,.08f),at(.199f,-.117f,.08f));
    for(int i=0;i<n;i++) {
        float z=.081f+i*.047f;
        float end=pattern==2?.511f+i*.031f:.64f+.163f*pattern+.091f*cosf(4*i+1)+.031f*i;
        float shift=.112f*sinf(4*i/float(n)-2)+.064f;
        V3 neck=at(.152f,.096f,z);
        line.bow(line.path.back()+Y*(.116f*h),neck-Y*(.061f*h),neck);
        line.bend([&](float u){
            return at(.218f-.066f*cosf(PI*u),.096f+.067f*sinf(PI*u),z);
        },17);
        line.bow(at(.288f,.028f,z),at(.349f,-.092f,z),at(.349f,-.216f,z));
        line.bow(at(.349f,-.381f,z),at(.372f,-end+.131f,z+shift),at(.382f,-end,z+shift));
        line.bend([&](float u){
            return at(.312f+.070f*cosf(PI*u),-end-.098f*sinf(PI*u),z+shift+.021f*u);
        },18);
        line.bow(at(.242f,-end+.172f,z+shift+.021f),at(.2f,-.341f,z+.046f),at(.2f,-.201f,z+.046f));
    }
    float r=span*.5f+.035f;
    V3 first=at(.275f,-.35f,mid+r);
    line.bow(at(.2f,-.158f,mid+r+.065f),at(.173f,-.361f,mid+r),first);
    line.bend([&](float t){
        // Flattened sides bear against both legs of the bundle.
        float a=t*2.25f*TAU;
        auto square=[](float u) {return signNZ(u)*powf(fabsf(u),.49f);};
        return at(.275f+.116f*square(sinf(a)),-.35f+.111f*t,mid+r*square(cosf(a)));
    },141);
    V3 fall=at(.404f,-.401f,mid-.06f);
    line.bow(at(.391f,-.238f,mid-.109f),at(.405f,-.334f,mid-.077f),fall);
    line.bow(at(.401f,-.465f,mid-.041f),at(.375f,-.446f,mid),at(.378f,-.482f,mid+.081f));
    line.lay(m,h*.0208f,0xcfb38e,6);
    for(int end:{-1,1}) {
        auto& p=line.path;
        if(end<0) std::reverse(p.begin(),p.end());
        whip(m,p.front(),p[3]-p.front(),h*.0208f);
        if(end<0) std::reverse(p.begin(),p.end());
    }
    seize(m,at(.389f,-.293f,mid-.074f),Y,.033f*h,.009f*h,5,0x8d6e4c);
    return m;
}

// A spare warp flaked over the port cap. Each bight goes down on
// the outside, comes back over the same seat and runs down inside.
void bowWarp(Mesh& m,const Lines& l) {
    constexpr float radius=.029f;
    V3 bitt=l.bitt(.74f,-1);
    auto at=[&](float x,float y,float z) {
        return l.rim(z/l.L(),-1)+V3{-x,y,0};
    };
    Line line;
    V3 start=bitt+V3{.095f,-.047f,-.241f};
    line.to(start);
    line.bow(start+Z*.116f,bitt+V3{.095f,-.047f,-.068f},bitt+V3{.095f,-.047f,0});
    line.bend([&](float t){
        float a=t*1.53f*PI;
        return bitt+V3{.095f*cosf(a),-.047f+.061f*t,.095f*sinf(a)};
    },31);
    // Return alongside the standing part, above the first turn.
    V3 neck=bitt+V3{.095f,.015f,-.151f};
    line.bow(bitt+V3{.063f,.016f,-.094f},neck+Z*.034f,neck);
    bindPair(m,neck,neck-Y*.062f,Z,radius,.006f,6,0x936e45);
    whip(m,start,Z,radius);
    line.bow(neck-Z*.166f,at(-.242f,-.303f,3.047f),at(-.196f,-.168f,2.955f));
    for(int k=0;k<5;k++) {
        float z=2.947f-.066f*k;
        float loose=.638f+.064f*sinf(k*4.6f)+.011f*k;
        float luff=.139f+.033f*sinf(k*2.81f);
        line.bow(at(-.159f,.013f,z),at(-.132f,.031f,z),at(-.039f,.031f,z));
        line.bow(at(.078f,.031f,z),at(.093f,-.026f,z),at(.095f,-.129f,z));
        line.bow(at(.097f,-.27f,z),at(luff,-loose+.131f,z+.019f),at(luff,-loose,z+.026f));
        line.bend([&](float u) {
            return at(luff+.049f*(1-cosf(PI*u)),-loose-.068f*sinf(PI*u),z+.026f);
        },16);
        line.bow(at(luff+.098f,-loose+.18f,z+.026f),at(.16f,-.307f,z),at(.157f,-.118f,z));
        line.bow(at(.154f,.057f,z),at(.092f,.089f,z),at(-.041f,.089f,z));
        line.bow(at(-.198f,.089f,z),at(-.225f,.019f,z),at(-.232f,-.157f,z));
        if(k<4) {
            line.bow(at(-.238f,-.296f,z),at(-.154f,-.326f,z-.043f),at(-.161f,-.159f,z-.066f));
        }
    }
    line.bow(at(-.241f,-.349f,2.661f),at(-.19f,-.353f,2.573f),at(-.15f,-.114f,2.551f));
    line.bow(at(-.107f,.051f,2.539f),at(-.093f,.028f,2.542f),at(-.046f,.026f,2.549f));
    line.bow(at(.077f,.028f,2.552f),at(.121f,.011f,2.56f),at(.168f,-.132f,2.572f));
    line.bow(at(.203f,-.304f,2.59f),at(.258f,-.338f,2.611f),at(.252f,-.372f,2.7f));
    line.bow(at(.252f,-.434f,2.86f),at(.268f,-.433f,2.968f),at(.206f,-.486f,3.057f));
    line.bow(at(.152f,-.576f,3.073f),at(.10f,-.755f,3.083f),at(.145f,-.821f,3.098f));
    line.lay(m,radius,0xdbc196,7);
    whip(m,line.path.back(),line.path[line.path.size()-3]-line.path.back(),radius);
}

// A sculling pair stowed against the thwarts in the open boats.
Mesh sweeps() {
    Mesh m;
    for(int s:{-1,1}) {
        V3 p{s*.687f,.462f,-.73f};
        // A long, tapered shaft continues round the rounded neck of
        // the grip. Each leather collar has both ends tucked beneath
        // the last turn. The collar at midships bears on the centre seat.
        std::vector<Knot> stock;
        for(auto [z,r] : std::array<std::pair<float,float>,13>{{
            {-2.012f,.014f},{-1.843f,.019f},{-1.57f,.034f},
            {2.35f,.046f},{2.365f,.044f},{2.381f,.034f},{2.411f,.032f},
            {2.476f,.030f},{2.621f,.027f},{2.648f,.031f},{2.665f,.031f},
            {2.674f,.024f},{2.679f,.014f}}})
            stock.push_back({p+Z*z,r});
        tube(m,stock,WOOD,21,0xc1aa88);
        sweep(m,[&](float u){
            float w=.029f+.096f*powf(sinf(PI*u)*.984f+.016f,.803f);
            float thick=.006f+.017f*(1-u*u);
            return cut(p-Z*(1.288f+.892f*u),X*w,Y*thick,thick*.53f);
        },25,WOOD,0xbda486);
        auto sleeve=[&](float z,float r,float width,int turns){
            float pitch=width/turns;
            float wire=pitch*.516f;
            post(m,p+Z*(z-width*.57f),p+Z*(z+width*.57f),r,r,LEATHER,37,.0025f,0xa27754);
            // The last turn passes back under the penultimate one, then
            // comes out on top. Leave the whipped end lying on the lay.
            float way=s<0?-1.f:1.f;
            float clock=.41f*s+.26f*sinf(27*z);
            auto run=[&](float angle,float offset,float lift){
                float a=clock+angle*way;
                return p+Z*(z+offset)+(X*sinf(a)+Y*cosf(a))*(r+lift*wire);
            };
            auto at=[&](float u){
                float a=TAU*u;
                float drift=.128f*sinf(4.47f*u+.4f*s)+.134f*sinf(a+z*7);
                float cross=expf(-sq((u-(turns-1+.116f))/.097f));
                float bed=.742f-.23f*sq(cosf(1.7f*a+z));
                float sink=1.61f*expf(-sq(u/.119f));
                return run(a,(u-turns*.5f+drift)*pitch,bed+1.76f*cross-sink);
            };
            Line winding;
            winding.bend([&](float u){return at(u*turns);},turns*56);
            float edge=width*.5f;
            auto tail=[&](float angle,float back,float height){
                return run(angle,edge-pitch*back,height);
            };
            winding.bow(tail(.4f,-.02f,.71f),tail(.76f,.08f,.89f),tail(.76f,.54f,.86f),9);
            winding.bow(tail(.76f,.92f,.83f),tail(.75f,1.33f,.89f),tail(.68f,1.58f,1.68f),9);
            winding.bow(tail(.6f,1.87f,2.67f),tail(.486f,2.23f,2.67f),tail(.37f,3.39f,2.42f),9);
            // A compact central yarn keeps the shadows shallow between
            // the laid strands where the line flattens under tension.
            std::vector<Knot> core;
            for(V3 q:winding.path) core.push_back({q,wire*.831f});
            tube(m,core,ROPE,12,0x866444);
            winding.lay(m,wire,z>0?0xc7935d:0xa97e4c,10);
            whip(m,winding.path.back(),winding.path[winding.path.size()-3]-winding.path.back(),wire);
        };
        sleeve(2.423f,.033f,.069f,5);
        sleeve(.735f,.045f,.105f,6);
        sleeve(-1.381f,.037f,.061f,4);
        V3 q=Lines{true}.rim(-.31f,s);
        post(m,q-Y*.08f,q+Y*.136f,.029f,.025f,DARK_WOOD,10,.006f);
        seize(m,q+Y*.056f,Y,.035f,.009f,4);
    }
    return m;
}

// Two crossbars on the deck take the thrust of each case. The rope
// running between their bronze eyes lands on battens or a closed lid.
void lashEye(Mesh& m,V3 at,V3 along) {
    for(int s:{-1,1}) pin(m,at+along*(s*.027f),Y,.012f,0xb19d6e,BRONZE);
    cord(m,[&](float u){return at+along*(.027f*cosf(PI*u))+Y*(.031f*sinf(PI*u));},
         12,.009f,BRONZE,0xba8c66,8);
}
// A round turn through the bronze arch returns below the standing part.
// Both half hitches bear on the line. Leave a short whipped tail.
void hitch(Mesh& m,V3 eye,int s,V3 approach) {
    V3 top=eye+Y*.031f;
    V3 d=normalize(approach-top-X*(s*.017f));
    V3 normal=normalize(cross(d,Z))*-s;
    std::vector<Knot> line={{top+X*(s*.017f)+d*.009f,.0079f}};
    for(int j=0;j<=20;j++) {
        float a=j*PI/20;
        line.push_back({top+.017f*(X*(s*cosf(a))-Y*sinf(a)),.0078f});
    }
    V3 base=top+X*(s*.017f)+d*.036f;
    for(int j=0;j<=42;j++) {
        float u=j/42.f,a=TAU*2*u;
        line.push_back({base+d*(.036f*u)+.0155f*(normal*cosf(a)+Z*sinf(a)),.0076f});
    }
    V3 tail=line.back().p;
    V3 tip=tail+normal*.029f+Z*.033f-Y*.018f;
    line.push_back({tail+Z*.022f+normal*.01f,.0075f});
    line.push_back({tip,.0074f});
    tube(m,line,ROPE,9,0xb9956e);
    seize(m,tip+normalize(tail-tip)*.007f,tip-tail,.0078f,.002f,3,0x705846);
}
void packedCase(Mesh& m,V3 p,bool closed,int variant) {
    Rng fabric(seed+variant+228);
    for(int s:{-1,1}) {
        V3 rail=p+Z*(s*.308f)+Y*.037f;
        block(m,rail,{.743f,.075f,.103f},DARK_WOOD,.008f,0xd2af9b);
        for(float x:{-.285f,.285f}) {
            peg(m,rail+X*x+Y*.037f,Y,.014f,0x736b54);
            block(m,rail+X*x-Z*(s*.053f),{.064f,.093f,.027f},WOOD,.008f);
        }
    }
    // Folded ends of rolled wool around slim wooden cores, packed
    // below the cover in the second case.
    for(int i=-1;i<=1;i++) for(int j:{-1,1}) {
        V3 c=p+V3{.142f*i,.051f,.079f*j};
        float height=fabric.range(.364f,.387f);
        geo::post(m,c,c+Y*(height+.013f),.015f,.013f,WOOD,10,.002f,0xc1a077);
        Tint dye=i?((i+j+variant)%3?0xe9ca91:0x923e2d):0x7890ae;
        geo::lathe(m,c,{{0,.062f},{.01f,.068f},{height*.24f,.064f},{height*.50f,.068f},
            {height-.067f,.064f},{height-.023f,.07f},{height,.061f},{height,.014f},
            {height*.57f,.014f}},FABRIC,20,dye);
        seize(m,c+Y*(height-.07f),Y,.066f,.0045f,3,0xd3b987);
        cord(m,[&](float u){
            float a=TAU*5.5f*u,r=.014f+.049f*u;
            return c+Y*height+(X*cosf(a)+Z*sinf(a))*r;
        },124,.0047f,FABRIC,dye,6);
    }
    if(closed) {
        for(int i=-2;i<=2;i++)
            block(m,p+V3{0,.471f,.092f*i},{.638f,.026f,.091f},WOOD,.003f,i%2?0xafaa9b:0xb5bdb3);
    }
    for(int s:{-1,1}) {
        float x=s*.153f,h=closed?.484f:.459f;
        // Saddle the cover and roll ends with a crowned batten. Relieve
        // its top where the wet line has compressed the fibres.
        sweep(m,[&](float u) {
            float v=2*u-1,k=powf(fabsf(v),16.f);
            return cut(p+V3{x,h+.016f-.008f*k,.258f*v},X*.036f,Y*(.016f-.005f*k),.007f);
        },24,WOOD,0xc1a782);
        Line lash;
        for(int e:{-1,1}) {
            V3 eye=p+V3{x,.074f,e*.308f};
            lashEye(m,eye,X);
            V3 z=Z*e,top=eye+.031f*Y;
            Line arm;
            arm.to(p+V3{x-.003f*s,h+.043f,0});
            arm.to(p+V3{x,h+.043f,e*.215f});
            V3 rim=p+V3{x,h+.001f,e*.268f};
            arm.bow(arm.path.back()+z*.033f,rim+.036f*Y,rim,14);
            V3 base=top-z*.020f;
            V3 d=normalize(rim-base);
            arm.to(base);
            arm.bend([&](float t){
                return top-(z*cosf(t*PI)+Y*sinf(t*PI))*.020f;
            },15);
            V3 normal=normalize(cross(X,d))*e;
            V3 first=base+d*.071f+normal*.021f;
            arm.bow(arm.path.back()+Y*.036f,first-X*(s*.028f)-Y*.011f,first);
            float rise=closed?.052f:.060f;
            arm.bend([&](float t) {
                float a=TAU*2*t;
                return base+d*(.071f+rise*t)+.021f*(normal*cosf(a)+X*(s*sinf(a)));
            },44);
            V3 last=arm.path.back();
            float reach=.09f+.02f*e*s;
            arm.bow(last+X*(s*.031f),last+X*(s*reach)+normal*.029f,last+X*(s*reach)+normal*.035f-Y*.042f);
            whip(m,arm.path.back(),arm.path[arm.path.size()-3]-arm.path.back(),.0106f);
            if(e<0) std::reverse(arm.path.begin(),arm.path.end());
            for(V3 q:arm.path) lash.to(q);
            pin(m,p+V3{x+.022f*s,h+.031f,e*.205f},Y,.006f,0x7e6d51);
        }
        lash.lay(m,.0106f,closed?0xa69884:0xd1bd93,8);
    }
}

// Removable wooden rack holds the loose jars against the side of
// the hold. Lines through the outer stanchions restrain the group.
void sideRack(Mesh& m) {
    V3 c{-1.379f,deck,-1.75f};
    for(int s:{-1,1}) {
        block(m,c+V3{0,.055f,s*.704f},{.552f,.11f,.047f},WOOD,.007f,0xbcab9d);
        block(m,c+V3{s*.236f,.052f,0},{.036f,.105f,1.38f},DARK_WOOD,.006f,0xb0a494);
        V3 start=c+V3{.236f*s,.439f,0};
        block(m,start-Y*.06f,{.036f,.076f,1.476f},WOOD,.008f,0xacc0ad);
        for(int j:{-1,1}) {
            V3 leg=c+V3{.25f*s,0,.704f*j};
            block(m,leg+Y*.243f,{.053f,.486f,.054f},DARK_WOOD,.007f);
            pin(m,leg+Y*.38f+X*(s*.026f),X*s,.013f);
            seize(m,leg+Y*.442f,Y,.034f,.009f,3);
            // At 570 mm over the rack floor the shoulder radius is
            // 98 mm. Seat the cord there, inside the ear of each jar.
            tube(m,{{leg+Y*.442f,.011f},{c+V3{.173f*s,.531f,.598f*j},.011f},
                {c+V3{.146f*s,.552f,.565f*j},.011f},
                {c+V3{.124f*s,.566f,.531f*j},.011f},
                {c+V3{.113f*s,.570f,.502f*j},.011f},
                {c+V3{.110f*s,.570f,.48f*j},.011f}},ROPE,10,0xbfa988);
            rope(m,c+V3{.110f*s,.570f,.48f*j},c+V3{.110f*s,.57f,0},.011f,.004f,ROPE,14,10,0xbfa988);
        }
        block(m,c+V3{0,.381f,s*.704f},{.471f,.071f,.037f},WOOD,.008f,0xc2bfa1);
    }
}

// Pegged compartments on the hatch, fitted to columns of one to four
// transport jars. The cross battens clear the widest part of the cane.
// A hemp line through both ears of every jar holds each run down.
struct Bay {
    float x,first;
    int count;
    float end() const { return first+(count-1)*.492f; }
    Mesh cradle() const {
        Mesh m;
        float y=deck+.226f,last=end(),span=last-first+.493f;
        for(int s:{-1,1}) {
            float xx=x+s*.203f;
            for(float z:{first-.238f,last+.238f}) {
                V3 foot{xx,y,z};
                block(m,foot+Y*.266f,{.040f,.532f,.048f},DARK_WOOD,.007f,0xb2a387);
                pin(m,foot+X*(s*.021f)+Y*.336f,X*s,.010f);
                pin(m,foot+X*(s*.021f)+Y*.061f,X*s,.0125f);
                seize(m,foot+Y*.482f,Y,.033f,.008f,3,0xaf9164);
            }
            V3 mid{xx,y+.329f,(first+last)*.5f};
            block(m,mid,{.035f,.065f,span},WOOD,.006f,0xc7b89b);
            block(m,mid-Y*.267f,{.037f,.091f,span},DARK_WOOD,.007f,0xb2a085);
            // Stand diagonals on the corners beneath the upper rail.
            if(count>1) for(int j:{-1,1}) {
                V3 bottom{xx,y+.094f,mid.z+j*(span*.5f-.054f)};
                beam(m,bottom,bottom+V3{0,.213f,-j*.345f},.021f,.035f,WOOD,.005f,0xc69773);
            }
            Line line;
            for(int j=0;j<count;j++) {
                float z=first+j*.492f;
                auto arm=[&](float u){
                    return V3{x+s*(.105f+.01f*u),y+.581f-.016f*u,z};
                };
                if(j==0) {
                    line.to({xx,y+.487f,z-.238f});
                    line.bow({x+s*.148f,y+.56f,z-.175f},arm(0)-Z*.092f,arm(0));
                }
                if(j+1<count)
                    line.bow(arm(.3f)+Z*.14f,arm(.55f)+Z*.351f,arm(0)+Z*.492f);
                else
                    line.bow(arm(.1f)+Z*.102f,{x+s*.15f,y+.561f,z+.184f},{xx,y+.485f,z+.238f});
            }
            line.lay(m,.0106f,s<0?0xc4b07f:0xbf986b);
        }
        for(int j=0;j<=count;j++) {
            float z=first-.246f+j*.492f;
            for(float h:{.073f,.338f}) block(m,{x,y+h,z},{.427f,.048f,.037f},WOOD,.006f,0xcab59d);
            for(int s:{-1,1}) peg(m,{x+s*.195f,y+.363f,z},Y,.008f,0x8f633d);
        }
        return m;
    }
};

// Keep the slip and wear on each jar in the local frame of its wheel.
void waterJar(Mesh& pot,int s) {
        Tint slip=s<0?0xa46550:0xecbd91;
        Mesh thrown;
        geo::lathe(thrown,{},{{0,.117f},{.007f,.125f},{.026f,.125f},{.034f,.115f},
                     {.056f,.121f},{.105f,.137f},{.174f,.158f},{.242f,.178f},
                     {.305f,.194f},{.345f,.201f},{.369f,.204f},{.388f,.206f},
                     {.403f,.207f},{.412f,.207f},{.432f,.206f},{.446f,.205f},
                     {.457f,.203f},{.472f,.201f},{.487f,.197f},{.502f,.193f},
                     {.536f,.182f},{.553f,.174f},{.581f,.158f},{.602f,.138f},
                     {.621f,.111f},{.629f,.098f},{.651f,.083f},{.669f,.078f},
                     {.721f,.072f},{.794f,.069f},{.819f,.073f},{.825f,.076f},
                     {.839f,.091f},{.844f,.095f},{.851f,.097f},{.857f,.0968f},
                     {.862f,.095f},{.865f,.092f},{.867f,.087f},{.868f,.081f},
                     {.867f,.075f},{.865f,.071f},{.859f,.068f},{.841f,.063f},
                     {.805f,.052f},{.746f,.051f},{.691f,.061f},{.636f,.083f},
                     {.606f,.116f},{.572f,.149f},{.523f,.172f},{.414f,.182f},
                     {.291f,.166f},{.128f,.121f},{.035f,.092f}},CERAMIC,152,slip);
        auto chip=[&](float a){
            float n=0;
            for(float t:{.26f,1.37f,2.29f,3.66f,5.11f}){
                float d=sinf((a-t*s-.39f)*.5f);
                n+=expf(-sq(d/(.058f+.031f*cosf(5*t))))*(.64f+.19f*sinf(a*33+t));
            }
            return n;
        };
        auto shape=[&](V3 p) {
            float a=atan2f(p.z,p.x),r=hypotf(p.x,p.z);
            float edge=saturate((p.y-.831f)*28);
            float bite=edge*chip(a);
            float height=p.y+.0017f*sinf(a*7+s)*edge-.009f*bite;
            float width=r+.0012f*sinf(3*a+12*p.y+s)*saturate(r*18)
                        -.004f*bite*saturate((r-.074f)*44);
            float scale=r>.001f?width/r:1;
            return V3{p.x*scale,height,p.z*scale};
        };
        for(auto& tri:thrown.tris) {
            V3 a=tri.a,b=a+tri.e1,c=a+tri.e2;
            V3 q=(a+b+c)/3.f;
            float angle=atan2f(q.z,q.x);
            float dark=expf(-sq((q.y-.423f)/.017f));
            float contact=expf(-sq((fabsf(q.y-.422f)-.03f)/.017f));
            float damp=.5f+.23f*sinf(angle*3+14*q.y)+.22f*cosf(angle*7-26*q.y+s);
            float smoke=.21f*damp+.15f*sq(cosf(angle*1.5f+s))*saturate(.73f-q.y);
            V3 raw=cross(tri.e1,tri.e2);
            bool inner=dot(raw,V3(q.x,0,q.z))<0;
            float shade=.995f-smoke+.031f*cosf(angle*11+19*q.y);
            shade*=inner?.874f:1-.181f*dark+.246f*contact;
            float rawLip=saturate((q.y-.853f)/.011f)*chip(angle);
            auto color=tint(mix(untint(slip)*shade,V3(.919f,.756f,.609f),
                                inner?0.f:rawLip*.56f));
            auto material=CERAMIC;
            a=shape(a);b=shape(b);c=shape(c);
            if(tri.smooth==NONE) pot.tri(a,b,c,material,color);
            else {
                auto n=thrown.normals[tri.smooth];
                V3 facet=normalize(cross(b-a,c-a));
                auto bend=[&](uint32_t u){
                    V3 normal=unpackNormal(u);
                    V3 face=normalize(raw);
                    return normalize(normal+(facet-face)*.78f);
                };
                pot.smooth(a,b,c,bend(n.a),bend(n.b),bend(n.c),material,color);
            }
        }
        // Interrupted pale mineral deposits and the two rubbed zones on
        // either side of the taut breast rope. Carry the discolouration
        // around the belly and along the outside of the scalloped lip.
        Rng salt(seed+3807+s*987);
        for(int j=0;j<234;j++){
            float a=salt.range(-PI,PI);
            bool lip=j<58,neck=j>=58&&j<87;
            float width=salt.range(.014f,.092f);
            float rise=salt.range(.001f,.006f);
            float base=lip?.851f:neck?.809f:(j%2?.461f:.381f);
            float drift=salt.range(-.013f,.013f)*(lip?.426f:1);
            float lean=salt.range(-.005f,.005f);
            if(lip) rise*=.64f;
            auto spot=[&](float x,float v){
                float angle=a+x*width;
                float height=base+drift+lean*x+rise*sqrtf(fmaxf(.003f,1-x*x))*v
                             *(.81f+.25f*cosf(9*x+a)+.21f*sinf(17*x));
                float r=lip?.096f+.12f*(height-.851f):
                        neck?.069f+.229f*(height-.794f):
                        height<.412f?.206f+.127f*(height-.388f):
                        height<.457f?.205f-.154f*(height-.446f):.203f-.17f*(height-.457f);
                return shape(V3{cosf(angle)*(r+.0009f),height,sinf(angle)*(r+.0009f)});
            };
            auto shade=tone(s>0?0xf7ead1:0xd7b188,salt.range(.57f,.962f));
            for(int l=0;l<10;l++) {
                float lo=-1+.2f*l,hi=lo+.2f;
                pot.quad(spot(lo,-1),spot(lo,1),spot(hi,1),spot(hi,-1),DRY_CLAY,shade);
            }
        }
        for(int j:{-1,1}) {
            if(s>0&&j<0) continue;
            // Pull the strap out of a flared oval at the shoulder and
            // stroke the other foot around the neck. The flattened root
            // follows the curvature of the thrown wall under its edges.
            Line handle;
            handle.to({.161f,.576f,0});
            handle.bow({.203f,.602f,0},{.221f,.736f,0},{.189f,.782f,0},36);
            handle.bow({.169f,.814f,0},{.115f,.798f,0},{.069f,.789f,0},25);
            constexpr int n=37;
            auto& path=handle.path;
            int last=int(path.size())-1;
            auto vertex=[&](int u,float a){
                V3 v=path[u];
                float radius=.0189f+.0014f*sinf(16*v.y+s+j);
                V3 d=normalize(path[std::min(u+1,last)]-path[std::max(u-1,0)]);
                V3 round=v+V3{d.y*cosf(a),-d.x*cosf(a),1.11f*sinf(a)}*radius;
                round.x*=j;
                bool top=u>last/2;
                int k=top?last-u:u;
                if(k>6) return round;
                // Each fillet starts just inside the skin of the jar.
                // The pulled clay initially lies along the wall. It then
                // curves out and merges into the straight part of the loop.
                float f=k/6.f;
                float side=1-f;
                float h=(top?.789f:.576f)+(top?.026f:-.029f)*cosf(a);
                float z=(top?.032f:.037f)*sinf(a);
                float r=top?(h<.794f?.069f-(h-.794f)*.0411f:.069f+(h-.794f)*.16f):
                        (h<.553f?.174f-(h-.553f)*.4706f:
                         h<.581f?.158f-(h-.581f)*.5714f:
                         h<.602f?.158f-(h-.581f)*.9524f:.138f-(h-.602f)*1.421f);
                V3 foot=shape({j*sqrtf(r*r-z*z),h,z});
                foot.x-=j*.0019f;
                V3 ring=round;
                ring.x+=j*.0007f;
                return mix(ring,foot,side*side*side);
            };
            std::vector<V3> points,normals;
            for(int u=0;u<=last;u++) for(int l=0;l<n;l++) {
                float a=TAU*l/n;
                V3 spine=vertex(std::min(u+1,last),a)-vertex(std::max(0,u-1),a);
                V3 arc=vertex(u,a+.012f)-vertex(u,a-.012f);
                points.push_back(vertex(u,a));
                normals.push_back(normalize(cross(spine,arc)*j));
            }
            auto clay=tone(slip,.929f);
            for(int u=0;u<last;++u) for(int l=0;l<n;l++) {
                int a=u*n+l,b=u*n+(l+1)%n;
                auto tri=[&](int x,int y,int z){
                    if(j<0) std::swap(y,z);
                    pot.smooth(points[x],points[y],points[z],normals[x],normals[y],
                               normals[z],CERAMIC,clay);
                };
                tri(a,a+n,b);tri(b,a+n,b+n);
            }
        }
}
void waterTies(Mesh& m) {
    for(int s:{-1,1}) {
        V3 q={s*.248f,.406f,2.925f};
        float k=s<0?1.f:.846f;
        seize(m,q+Y*.04f,Y,k*.141f,.014f,3,0xcb9868,34);
        for(int j:{-1,1}) {
            V3 p=q+Z*(j*(.141f*k+.038f));
            post(m,p-Y*.022f,p+Y*.102f,.027f,.023f,DARK_WOOD,12,.005f);
            pin(m,p+Y*.102f,Y,.011f,0xa28e64,BRONZE);
        }
        // Breast rope over the centre of gravity. Tie it to both
        // forward and after chocks, clear of the neighbour's handles.
        seize(m,q+Y*(.422f*k),Y,.207f*k+.009f,.01f,2,0xa3794e,37);
        for(int j:{-1,1}) {
            Line part;
            V3 p=q+Z*(j*(.141f*k+.038f));
            part.bend([&](float f) {
                return p+V3{.03f*cosf(f*TAU),.039f+.02f*f,.03f*j*sinf(f*TAU)};
            },20);
            part.bow(p+V3{.029f,.163f,j*.039f},q+V3{.025f,.31f,j*.227f}*k,
                      q+V3{.019f,.421f,j*.219f}*k);
            part.lay(m,.009f,0xb89161);
            seize(m,part.path.back(),X,.019f,.005f,3,0x936d41);
        }
    }
}
struct Launch {
    std::string name;
    int type; // setting sail, landing, moored, fishing, low yard, unrigged
    V3 harbour;
    float yaw,scale;
    V3 velocity;
    V3 leadA{},leadB{};
    Tint tint=WHITE;
    bool small() const {return type>=3;}
    bool underWay() const {return length2(velocity)>0;}
    Affine parent() const {return translate(harbour)*rotY(yaw)*polis::scale(scale);}
    Lines form() const {return {small()};}
    Rig sailplan() const {
        if(name=="left") return {{true},false,3.72f,7.73f,6.40f,-.16f};
        if(name=="right") return {{true},false,3.93f,6.84f,3.87f,.978f};
        if(name=="east") return {{false},false,7.33f,13.28f,6.59f,-.55f};
        if(name=="roads") return {{false},true,9.13f,16.14f,14.39f,.59f};
        if(name=="offing") return {{false},true,8.92f,16.11f,14.22f,.384f};
        if(type==0) return {{false},true,9.53f,16.63f,14.78f,.747f};
        if(type==1) return {{false},false,7.66f,14.6f,7.92f,.158f};
        if(type==2) return {{false},false,7.68f,13.48f,7.78f,-.38f};
        if(type==3) return {{true},false,3.82f,7.73f,5.84f,-.18f};
        return {{true},false,3.77f,6.84f,3.76f,.26f};
    }
    Motion roll() const {
        Motion m;
        m.velocity=velocity;
        m.axis=Z;
        if(underWay()) {
            m.amplitude=Y*(.046f*scale);
            m.hz=.157f+.003f*type;
            m.angle=.021f;
            m.pivot=Y*1.19f;
        } else if(small()) {
            boats::Berth b{harbour.x,harbour.z,yaw,scale};
            m.pivot=b.pivot();
            m.hz=b.hz();
            m.angle=boats::roll;
            m.phase=b.phase();
        } else {
            // Rock about the working side. This keeps the landing and
            // belaying points on the engaged side of the hull.
            float sign=point(inverse(parent()),leadA).x>0 ? 1.f:-1.f;
            m.pivot={sign*2.05f,1.72f,0};
            m.hz=.144f+.003f*fabsf(sinf(harbour.x))*15;
            m.angle=type==1?.0057f:.008f;
            m.phase=type==1?0:harbour.x*.6642f;
        }
        return m;
    }
};
// Optional dry-dock survey. Enclose every vertex at both extremes of
// rocking and include the sagitta between them. The interval length is
// 2*angle, so R*angle^2/2 bounds departure from the chord.
struct Extent {
    V3 lo{1e5f},hi{-1e5f};
    void add(V3 p) {lo=minv(lo,p);hi=maxv(hi,p);}
    float distance(const Extent& b) const {
        return length(maxv(V3{},maxv(lo-b.hi,b.lo-hi)));
    }
    Extent offset(V3 p) const {return {lo+p,hi+p};}
};
struct Survey {
    Extent full,low;
    float mole=1e5f;
    void record(const std::vector<V3>& samples,Affine pose,Motion m,float extra=0) {
        for(float k:{-1.f,1.f}) {
            Affine transform=translate(m.amplitude*k)*pose*translate(m.pivot)
                             *rotate(m.axis,m.angle*k)*translate(-m.pivot);
            for(auto p:samples) {
                V3 q=point(transform,p);
                float pad=.008f+extra; // R < 20 m, angle < .025
                full.add(q-V3(pad)); full.add(q+V3(pad));
                if(q.y<5.23f) {
                    low.add(q-V3(pad)); low.add(q+V3(pad));
                }
                // Measured normal to the inside face of the east arm.
                mole=std::min(mole,dot(V3{145,0,226}-q,normalize(V3{24,0,102}))-4.5f-pad);
            }
        }
    }
};
struct Part { MeshId id; Affine basis; std::vector<V3> vertices; };
struct Fleet {
    World& w;
    props::Kit kit;
    std::map<std::string,Part> stocks;
    std::map<std::string,std::vector<Purchase>> purchases;
    std::vector<Launch> list;
    bool audit=std::getenv("POLIS_SHIPS_AUDIT")!=nullptr;
    std::vector<Survey> survey;
    explicit Fleet(World& world):w(world),kit(w.s){}
    void plans() {
        constexpr float E=PI*.5f,W=-E;
        auto quay=[](float x){return V3{x,1.91f,149.785f};};
        auto dusk=[](float x){return V3{x,1.91f,226.f+(145-x)*24/102-4.29f};};
        auto runner=[&](std::string name,V3 p,V3 v,float size,Tint tone) {
            list.push_back({name,0,p,atan2f(v.x,v.z),size,v,{},{},tone});
        };
        runner("inbound",{-32,0,350},{.45f,0,-1.43f},1,WHITE);
        runner("stair",{102,0,218.2f},{-.036f,0,-.204f},.88f,0xffdfc6);
        runner("roads",{-82,0,614},{.18f,0,-1.05f},.89f,0xe7f4ff);
        runner("offing",{120,0,576},{-.42f,0,-1.23f},1.04f,0xffdecb);
        list.push_back({"berth",1,{120,0,176},W-.092f,1,{},{133,1.91f,169.785f},{112.65f,1.91f,169.785f}});
        list.push_back({"west",2,{-40.5f,0,156.56f},E-.065f,.845f,{},quay(-46),quay(-35),0xd2dbdf});
        list.push_back({"east",2,{77.5f,0,156.89f},W+.051f,.77f,{},quay(72),quay(83),0xdcd0bb});
        auto open=[&](int i,const char* name,int type,V3 a,V3 b,Tint tint=WHITE) {
            auto q=boats::berth(i);
            list.push_back({name,type,{q.x,0,q.z},q.yaw,q.scale,{},a,b,tint});
        };
        open(0,"left",3,dusk(45),dusk(50),0xf3ebd9);
        open(1,"right",4,dusk(59),dusk(67),0xedc797);
        open(2,"fishing",3,quay(-76),quay(-64),0xe9ede3);
        open(3,"work",5,quay(-18),quay(-5));
        open(4,"fishing",4,quay(14),quay(26),0xe3bfb6);
        open(5,"work",5,quay(41),quay(52),0xc5c2ba);
        open(6,"work",5,quay(95),quay(106),0xe0e7de);
        open(7,"fishing",3,quay(121),quay(134));
    }
    template<class F>
    void make(const Launch& b,std::string key,std::string label,V3 grain,F create,Tint c=WHITE,bool loose=false,
              V3 offset={},Affine mount={},int lip=-1) {
        auto found=stocks.find(key);
        if(found==stocks.end()) {
            Affine basis=along({},grain);
            Mesh m,t;
            create(m);
            geo::append(t,m,inverse(basis));
            auto id=w.s.addMesh("ships."+key,std::move(t));
            found=stocks.try_emplace(key,Part{id,basis,{}}).first;
            if(audit) for(auto& t:m.tris) {
                auto& v=found->second.vertices;
                v.push_back(t.a); v.push_back(t.a+t.e1); v.push_back(t.a+t.e2);
            }
        }
        auto& part=found->second;
        mount=translate(offset)*mount;
        Motion m=b.roll();
        if(loose) {
            // Add pitch around the actual yard to the same wave phase.
            // First-order screw sum. At full deflection the head moves
            // under 1 mm against its lashings. The 35 mm foot excursion
            // is taken up in the two deep cringles.
            Rig r=b.sailplan();
            V3 a=r.axis()*.0034f;
            V3 total=m.axis*m.angle+a;
            m.amplitude+=vector(b.parent(),cross(a,m.pivot-r.spar(0)));
            m.angle=length(total);
            m.axis=normalize(total);
        }
        if(audit) {
            Motion local=toChild(m,mount);
            survey.back().record(part.vertices,b.parent()*mount,local,loose?.024f:lip>=0?.078f:0.f);
            if(label=="net") {
                Survey gear;
                gear.record(part.vertices,b.parent(),m);
                std::cerr<<"Net "<<b.harbour.x<<" lowest "<<gear.full.lo.y<<" m\n";
            }
        }
        Affine place=mount*part.basis;
        auto index=w.s.place(part.id,b.parent()*place,INHERIT,c,toChild(m,place),"ships."+label);
        if(loose) {
            // A lighter, quicker pulse at the foot. The sail and every
            // attached seam pivot on the yard and remain inside the
            // working reach of the clew cringles under the slower pitch.
            auto rig=b.sailplan();
            V3 pivot=point(inverse(place),rig.spar(0));
            V3 axis=normalize(vector(inverse(place),rig.axis()));
            std::array<Affine,18> keys;
            for(unsigned k=0;k<keys.size();++k) {
                float a=k*TAU/keys.size();
                float wave=.00127f*sinf(a)+.00046f*sinf(2*a+1.202f);
                keys[k]=translate(pivot)*rotate(axis,wave)*translate(-pivot);
            }
            w.s.animate(index,keys,.391f,b.harbour.x*.681f);
        } else if(lip>=0) {
            auto rig=b.sailplan();
            V3 pivot=point(inverse(place),rig.spar(0)-Y*(.21f*rig.h()));
            V3 axis=normalize(vector(inverse(place),rig.axis()));
            std::array<Affine,24> keys;
            for(unsigned k=0;k<keys.size();++k) {
                float a=k*TAU/keys.size();
                float wave=.037f*sinf(a)+.012f*sinf(2*a+1.337f*lip);
                keys[k]=translate(pivot)*rotate(axis,wave)*translate(-pivot);
            }
            w.s.animate(index,keys,.42f+.062f*cosf(lip*4.03f),b.harbour.x*.575f+2.187f*lip);
        }
    }
    void launch(const Launch& b) {
        if(audit) survey.emplace_back();
        Lines l=b.form();
        Rig rig=b.sailplan();
        bool small=l.small,port=b.type==1;
        std::string size=small?"boat":"ship",shell=port?"landing":size,id=std::to_string(b.type);
        if(b.name=="roads"||b.name=="offing"||b.name=="left"||b.name=="right"||b.name=="east") id=b.name;
        Rng rng(seed+102*b.type);
        make(b,shell+"shell",b.name,Z,[&](Mesh& m){l.sides(m,port,rng);},b.tint);
        make(b,shell+"frames",b.name,Y,[&](Mesh& m){l.frames(m,port);l.fittings(m);},b.tint);
        bool indigo=b.type==4||b.name=="west"||b.name=="roads";
        int style=int(&b-list.data());
        int carved=style==2||style==3||style==6||style==7||style==8||style==10?style:0;
        make(b,size+"stem"+std::to_string(carved),b.name,Y,[&](Mesh& m){l.returns(m,carved);},b.tint);
        Rng wear(seed+style*139+83);
        // Share a painted run on the outlying tenders with the same hull
        // and pigment. The return, seats, deck load and tint vary by boat.
        int wash=style==11?8:style==12?7:style==13?10:style==14?9:style;
        make(b,"paint"+std::to_string(wash),b.name,Z,[&](Mesh& m){l.livery(m,wear,indigo,wash);},b.tint);
        if(small) {
            make(b,"seats"+std::to_string(style%3),b.name,X,[&](Mesh& m){l.thwarts(m,wear);},b.tint);
            make(b,"sweeps",b.name,Z,[&](Mesh& m){m=sweeps();});
            if(b.type!=5 || b.harbour.x>35) {
                int toward=(style==9||style==12||style==14)?-1:1;
                make(b,"net"+std::to_string(toward),"net",Z,[&](Mesh& m){m=net(l,toward);});
            }
        } else {
            make(b,shell+"floor",b.name,Z,[&](Mesh& m){l.flooring(m,port,rng);},b.tint);
            make(b,(b.underWay()?b.name:shell)+"rudders","rudders",Y-Z*.74f,[&](Mesh& m){
                l.rudders(m,port,b.underWay()?b.scale:0);
            },b.tint);
        }
        auto coil=[&](int s,float t,int wind) {
            make(b,size+"coils"+std::to_string(s)+"-"+std::to_string(wind),"coils",Y,
                [&](Mesh& m){m=coils(l,wind,s);},b.tint,false,l.bitt(t,s));
        };
        coil(-1,.42f,small?2:style%2);
        coil(1,-.277f,small?2:(style+1)%2);
        if(b.name=="left") make(b,"bow-warp","coils",Y,[&](Mesh& m){bowWarp(m,l);});
        if(b.name=="right") coil(1,.74f,0);
        if(b.type!=5) {
            rig.fittings=&purchases[id];
            make(b,"mast"+id,b.name,Y,[&](Mesh& m){rig.mast(m);},b.tint);
            make(b,"spar"+id,b.name,rig.axis(),[&](Mesh& m){rig.yard(m);},b.tint);
            if(rig.set) {
                make(b,"cloth"+id,"canvas",Y,[&](Mesh& m){rig.linen(m);rig.brails(m);},b.tint,true);
                make(b,"clews"+id,"canvas",Y,[&](Mesh& m){rig.sheets(m);},b.tint);
            } else {
                std::vector<Mesh> laps;
                Mesh bound;
                rig.furl(bound,style>=6&&style<=8?style:b.type,laps);
                make(b,"brails"+id,"furl",rig.axis(),[&](Mesh& m){m=std::move(bound);},b.tint);
                for(int k=0;k<int(laps.size());k++) {
                    make(b,"lap"+id+"-"+std::to_string(k),"furl",rig.axis(),
                         [&](Mesh& m){m=std::move(laps[k]);},b.tint,false,{},{},k);
                }
            }
            for(auto& pair:purchases[id]) {
                bool clew=pair.radius==.025f;
                std::string key=clew?"clew-pair":pair.radius==.023f?"shroud-pair":"yard-pair";
                make(b,key,clew?"canvas":b.name,Y,[&](Mesh& m){tackle(m,pair.span,pair.radius);},
                     b.tint,false,{},pair.mount);
            }
        }
        if(port) {
            make(b,"heel-pins","plank",X,[&](Mesh& m){bearings(m);});
            Mesh m=gangway(),t;
            Affine f=along({},Z);
            geo::append(t,m,inverse(f));
            w.s.place(w.s.addMesh("ships.plank",std::move(t)),b.parent()*f);
        }
        if(!b.underWay()) tie(b);
        else {
            // Aftermost crossing of the keel stock and still water.
            float stern=-l.L()*powf((1.32f+.163f)/1.70f,.125f);
            w.s.wakes.push_back({point(b.parent(),Z*stern),2*l.B()*b.scale,b.velocity,
                                 b.name=="stair"?2.54f:std::min(49.f,34.f*length(b.velocity))});
        }
        loads(b);
    }
    // Check the analytic cut against the OUTSIDE of the actual mesh.
    // Rasterize each half of the loft in the plane of its centreline.
    // The same half-breadths serve all eight hulls after inverse roll.
    void dryCheck() {
        constexpr int nz=2080,ny=245;
        constexpr float base=-.68f;
        constexpr float dz=2*boats::length/nz,dy=.0058f;
        auto& part=stocks.at("boatshell");
        for(int s:{-1,1}) {
            std::vector<float> outer(nz*ny,0);
            auto grid=[&](V3 q){
                return V3{q.x*s,(q.y-base)/dy-.5f,(q.z+boats::length)/dz-.5f};
            };
            auto& v=part.vertices;
            for(size_t i=0;i<v.size();i+=3) {
                V3 a=grid(v[i]),b=grid(v[i+1]),c=grid(v[i+2]);
                V3 l=minv(a,minv(b,c)),h=maxv(a,maxv(b,c));
                if(h.x<=0) continue;
                V3 u=b-a,r=c-a;
                float det=u.y*r.z-r.y*u.z;
                if(fabsf(det)<.000001f) continue;
                for(int y=std::max(0,int(ceilf(l.y)));y<=h.y&&y<ny;++y)
                    for(int z=std::max(0,int(ceilf(l.z)));z<=h.z&&z<nz;++z) {
                        float j=((y-a.y)*r.z-(z-a.z)*r.y)/det;
                        float k=(u.y*(z-a.z)-u.z*(y-a.y))/det;
                        if(j<-.00001f||k<-.00001f||j+k>1.00001f) continue;
                        auto& edge=outer[y*nz+z];
                        edge=fmaxf(edge,a.x+u.x*j+r.x*k);
                    }
            }
            int tested=0,miss=0;
            float least=1,atY=0,atZ=0;
            for(int y=0;y<ny;++y) for(int z=0;z<nz;++z) {
                float t=(z+.5f)*2/nz-1,h=base+(y+.5f)*dy;
                float width=boats::cutWidth(t,h);
                if(width<=0) continue;
                float guard=outer[y*nz+z]-width;
                if(guard<least) {least=guard;atY=h;atZ=t*boats::length;}
                if(guard<0) ++miss;
                ++tested;
            }
            std::cerr<<"Cut side "<<s<<" tested "<<tested<<" beyond shell "<<miss
                     <<" least outer reserve "<<least<<" m at y "<<atY<<" z "<<atZ<<"\n";
        }
    }
    void report() {
        dryCheck();
        std::cerr<<"ship\tx0\tz0\tx1\tz1\tmast\tseparation\tgalleySweep\tberthShelf\tsteps"
                    "\tquay\teastArm\tminDepthMargin\tminCamera\n";
        for(size_t i=0;i<survey.size();i++) {
            auto& b=list[i]; auto& a=survey[i];
            float separation=1e5f,galley=1e5f,pier=1e5f,steps=1e5f,apron=1e5f;
            float depth=1e5f,camera=1e5f;
            auto reserve=[](float x,float z,float x2,float z2){
                return Extent{{x,-5,z},{x2,5.1f,z2}};
            };
            for(int frame=0;frame<=FILM_FRAMES;frame++) {
                float t=frame/float(FILM_FPS);
                auto full=a.full.offset(b.velocity*t),low=a.low.offset(b.velocity*t);
                for(size_t k=0;k<list.size();k++) if(i!=k)
                    separation=std::min(separation,full.distance(survey[k].full.offset(list[k].velocity*t)));
                galley=std::min(galley,full.distance(reserve(-115,195,12,225)));
                pier=std::min(pier,low.distance(reserve(112,164,141,170)));
                apron=std::min(apron,low.distance(reserve(-150,136,150,150)));
                for(float x:{-10.f,62.f})
                    steps=std::min(steps,low.distance(reserve(x-2.13f,150,x+2.13f,154)));
                if(frame<FILM_FRAMES) {
                    V3 q=sampleFilm(frame).eye;
                    camera=std::min(camera,full.distance({q,q}));
                }
                if(frame==0) for(int index=1;index<=8;index++) {
                    V3 q=w.s.findCamera(std::to_string(index))->eye;
                    camera=std::min(camera,full.distance({q,q}));
                }
                // Stationary boats use the same XZ envelope throughout.
                // Test a conservative box reaching the lowest stock at
                // every point under the low envelope. Move in 1 s steps.
                if(frame%30 || (frame>0&&!b.underWay())) continue;
                for(int u=0;u<=9;u++) for(int v=0;v<=13;v++)
                    depth=std::min(depth,low.lo.y-ground(mix(low.lo.x,low.hi.x,u/9.f),
                                                        mix(low.lo.z,low.hi.z,v/13.f)));
            }
            std::cerr<<b.name<<'\t'<<a.full.lo.x<<'\t'<<a.full.lo.z<<'\t'<<a.full.hi.x<<'\t'
                     <<a.full.hi.z<<'\t'<<a.full.hi.y<<'\t'<<separation<<'\t'<<galley<<'\t'
                     <<pier<<'\t'<<steps<<'\t'<<apron<<'\t';
            if(b.name=="left"||b.name=="right"||b.name=="stair") std::cerr<<a.mole;
            else std::cerr<<"-";
            std::cerr<<'\t'<<depth<<'\t'<<camera<<'\n';
        }
        for(auto& wake:w.s.wakes)
            std::cerr<<"Wake "<<wake.stern.x<<","<<wake.stern.z<<" width "<<wake.width
                     <<" velocity "<<wake.velocity.x<<","<<wake.velocity.z<<" length "<<wake.length<<"\n";
    }
    void tie(const Launch& b) {
        Mesh m;
        Affine f=b.parent(),back=inverse(f);
        V3 a=b.leadA,d=b.leadB;
        if(point(back,a).z>point(back,d).z) std::swap(a,d);
        for(int k:{0,1}) {
            V3 target=k?d:a;
            for(const auto& fix:w.anchors) {
                if(fix.tag=="bollard" && length(fix.p-target)<.03f) {target=fix.p;break;}
            }
            V3 p=point(back,target);
            int side=p.x<0?-1:1;
            float t=k?.74f:-.582f;
            if(b.name=="left") t=k?.886f:-.277f;
            V3 bitt=b.form().bitt(t,side);
            float h=b.form().H(),r=.025f/b.scale;
            V3 lead=normalize(V3{p.x-bitt.x,0,p.z-bitt.z});
            V3 radius=normalize(cross(Y,lead));
            float ropeR=.127f*h+r;
            V3 fair=bitt+radius*ropeR+Y*(r*.97f);
            float sag=b.type==1?(k?.46f:.158f):(.15f+.052f*k);
            hawser(m,p,fair,r,sag/b.scale,0xe7d3c1);
            // Centre the turns on the loaded line, tangent to its sag.
            float u=.208f/(b.scale*length(p-fair)),drop=4*sag/b.scale;
            V3 stop=mix(fair,p,u)-Y*(drop*u*(1-u));
            V3 tangent=p-fair-Y*(drop*(1-2*u));
            // The turns bear directly on the serving at the foot of
            // the pin. Return the tail under the standing part.
            Line eye;
            eye.bend([&](float v) {
                float a=TAU*1.5f*v;
                return bitt+Y*(r*(.97f-3.16f*v))+(radius*cosf(a)-lead*sinf(a))*ropeR;
            },71);
            auto e=normalize(tangent);
            V3 down=normalize(e*e.y-Y);
            V3 capture=stop+down*(r*1.86f);
            eye.bow(eye.path.back()+e*.117f,capture-radius*.109f-e*.129f,capture-e*.071f,18);
            eye.to(capture+e*.089f);
            eye.bow(capture+e*.125f,stop+e*.144f+down*(2*r),stop+e*.207f+down*(3*r));
            eye.lay(m,r,0xdeccb4);
            whip(m,eye.path.back(),eye.path[eye.path.size()-2]-eye.path.back(),r);
            bindPair(m,stop,capture,e,r,.0075f/b.scale,7,0x9f805f);
            if(audit) {
                Motion m=b.roll();
                float travel=0;
                for(float a:{-1.f,1.f}) {
                    V3 v=m.pivot+vector(rotate(m.axis,m.angle*a),fair-m.pivot);
                    travel=std::max(travel,b.scale*length(v-fair));
                }
                float gap=1e4f;
                for(int j=0;j<96;++j) {
                    float z=(j+.5f)/96;
                    V3 local=mix(fair,p,z)-Y*(drop*z*(1-z));
                    V3 q=point(f,local);
                    for(int i=0;i<FILM_FRAMES;++i)
                        gap=std::min(gap,length(q-sampleFilm(i).eye));
                }
                std::cerr<<"Lead "<<target.x<<" travel "<<travel*1000
                         <<" mm lens clearance "<<gap-.025f<<" m\n";
            }
        }
        w.s.place(w.s.addMesh("ships.hawsers",std::move(m)),f);
    }
    void loads(const Launch& b) {
        Affine f=b.parent();
        Motion roll=b.roll();
        int style=int(&b-list.data());
        Rng rng(seed+uint32_t((b.harbour.x+222)*1100));
        auto load=[&](Item item,V3 p,float yaw,std::string label){
            Affine a=translate(p)*rotY(yaw);
            kit.place(item,f*a,"ships."+label,rng.next(),toChild(roll,a));
        };
        auto hand=[&](float x,float z,float yaw) {
            Motion m=roll;
            m.axis=normalize(vector(f,m.axis));
            m.pivot=point(f,m.pivot);
            w.anchors.push_back({b.underWay()?"crew-inbound":"person",point(f,{x,deck,z}),b.yaw+yaw,m});
        };
        if(b.small()) {
            if(b.name=="left") {
                for(int s:{-1,1}) make(b,"water-jar"+std::to_string(s),"freight",Y,
                    [&](Mesh& m){waterJar(m,s);},s<0?0xffedd9:0xfffbf5,false,
                    {s*.248f,.406f,2.925f},rotY(s<0?.101f:.723f)*polis::scale(s<0?1.f:.846f));
                make(b,"water-ties","freight",Y,[&](Mesh& m){waterTies(m);});
            }
            // Put cargo close to the boat centreline. Turn a slip around
            // each basket handle. The arms of the pot bridle ride over
            // the shoulder and meet a collar on the neck.
            int choice=style==7?0:style==8?1:style==10?2:style==12?3:style==13?4:style%3;
            int jar=choice==0||choice==3?1:choice==2?0:-1;
            for(int j:{-1,1}) {
                V3 q={choice==3?j*.143f:0,.406f,j*1.4625f};
                bool pot=j==jar;
                if(!pot&&choice==4&&j>0) continue;
                load(pot?Item::Freight:Item::Basket,q,0,pot?"freight":"baskets");
            }
            make(b,"ties"+std::to_string(choice),b.name,X,[&](Mesh& m){
                for(int j:{-1,1}) {
                    V3 q={choice==3?j*.143f:0,.406f,j*1.4625f};
                    bool pot=j==jar;
                    if(!pot&&choice==4&&j>0) continue;
                    if(pot) seize(m,q+Y*.68f,Y,.073f,.009f,3,0xb18f6b);
                    for(int s:{-1,1}) {
                        V3 eye=q+X*(s*.377f);
                        lashEye(m,eye,Z);
                        V3 start=eye+Y*.031f+X*(s*.017f);
                        if(pot) {
                            // Offset the thrown profile by the cord radius
                            // and carry it over the rounded shoulder beside
                            // the upper junction of the handle.
                            std::vector<Knot> cordage={{start,.008f}};
                            constexpr float profile[][2]={
                                {.484f,.190f},{.498f,.186f},
                                {.513f,.179f},{.527f,.169f},{.54f,.156f},{.553f,.137f},
                                {.563f,.116f},{.572f,.093f},{.581f,.078f},{.59f,.069f},
                                {.601f,.063f},{.615f,.060f}};
                            for(int k=1;k+1<int(std::size(profile));k++) {
                                float dy=profile[k+1][0]-profile[k-1][0];
                                float dr=profile[k-1][1]-profile[k+1][1];
                                float step=.010f/sqrtf(sq(dr)+sq(dy));
                                float x=sqrtf(sq(profile[k][1]+step*dy)-sq(.059f));
                                cordage.push_back({q+V3{x*s,profile[k][0]+step*dr,.059f},.008f});
                            }
                            cordage.push_back({q+V3{.049f*s,.669f,.056f},.008f});
                            tube(m,cordage,ROPE,10,0xb9956e);
                            hitch(m,eye,s,cordage[1].p);
                        } else {
                            V3 end=q+V3{s*.276f,.27f,.018f};
                            rope(m,start,end,.008f,.002f);
                            hitch(m,eye,s,end);
                            seize(m,end-Z*.018f,Z,.021f,.008f,3,0xd3a05f);
                        }
                    }
                }
                // Corked sounding line laid in a shallow spiral on the
                // last thwart of the two lighter tenders.
                if(choice>=2) {
                    V3 p={0,.424f,choice==4?1.4625f:-2.925f};
                    cord(m,[&](float u){
                        float a=TAU*5*u;
                        return p+V3{.224f*cosf(a),0,.081f*sinf(a)}*(1+u*.21f)
                                +V3{.114f*u*cosf(a),.041f*u,.101f*u*sinf(a)};
                    },162,.018f,ROPE,0xaa8e6d,8);
                    for(int s:{-1,1}) {
                        V3 mark=p+X*(s*.411f);
                        ellipsoid(m,mark+Y*.039f,{.053f,.057f,.038f},WOOD,12,8,0xaf976b);
                        rope(m,mark+Y*.038f,mark-X*(s*.112f),.011f,.002f);
                    }
                }
            });
            return;
        }
        // Transport jars stand on their reed collars below the retaining
        // battens. The hand-off lane (-4) and foredeck remain clear.
        constexpr int manifest[][4]={{4,4,4,4},{2,3,2,0},{0,2,3,0},{3,3,2,4},
                                     {1,3,4,4},{0,2,2,3},{0,0,3,1}};
        for(int i=0;i<4;i++) {
            int count=manifest[style][i];
            if(!count) continue;
            float x=(i-1.5f)*.451f;
            float z=2.75f+(((style+i)%2||style==4?4-count:0)-1.5f)*.492f;
            make(b,"cell"+std::to_string(count),"freight",Z,[&](Mesh& m){
                m=Bay{0,0,count}.cradle();
            },b.tint,false,{x,0,z});
            for(int j=0;j<count;j++)
                load(Item::Freight,{x,deck+.226f,z+j*.492f},rng.range(-.032f,.032f),"freight");
        }
        for(int i=0;i<3;i++) for(int j=0;j<2;j++)
            load(Item::Bale,{1.18f+.639f*j,deck,-2.285f+i*.47f},rng.range(-.048f,.048f),"bales");
        for(int j=0;j<2;j++) load(Item::Bale,{1.47f,deck+.325f,-2.02f+j*.48f},.032f,"bales");
        for(int j=0;j<3;j++) load(Item::Freight,{-1.379f,deck,-2.23f+j*.48f},0,"freight");
        make(b,"side-rack","freight",Z,[&](Mesh& m){sideRack(m);});
        if(style==0||style==3||style==6) {
            V3 shift{style==3?0.f:2.758f,0,style==3?-2.748f:-3.838f};
            for(int j=0;j<3;j++)
                load(Item::Freight,shift+V3{-1.379f,deck,-2.23f+j*.48f},0,"freight");
            make(b,"side-rack","freight",Z,[&](Mesh& m){sideRack(m);},b.tint,false,shift);
        }
        if(style!=1&&style!=5) load(Item::Basket,{1.59f,deck,-4.506f},.44f,"baskets");
        load(Item::Basket,{-1.26f,deck,-.42f},-.325f,"baskets");
        int group=style==4?0:style==0?1:style==3?2:style%2?3:4;
        auto cases=[&](auto pack){
            pack(V3{1.28f,deck,-3.11f},group==2||group==3);
            if(group!=3&&style!=0&&style!=6) pack(V3{1.28f,deck,-5.51f},group!=2);
            if(group==1||group==2||style==6) pack(V3{-1.20f,deck,-3.19f},group==1);
            if(group==1||group==4) pack(V3{-1.20f,deck,-4.23f},false);
            if(group==1) pack(V3{-1.20f,deck,-5.04f},true);
        };
        cases([&](V3 p,bool covered){
            load(style%3==2||p.x<0?Item::SlungCrate:Item::Crate,p,0,"crates");
            make(b,covered?"lid":"rolls","crates",X,[&](Mesh& m){
                packedCase(m,{},covered,1);
            },b.tint,false,p);
        });
        if(b.underWay()) {
            Motion m=roll;
            m.axis=normalize(vector(f,m.axis));
            m.pivot=point(f,m.pivot);
            w.anchors.push_back({"crew-rudder",point(f,helmFeet),b.yaw+PI-.07f,m});
            w.anchors.push_back({"crew-grip",point(f,steerPoint(b.scale)),b.yaw-.5f*PI,m});
            hand(-.099f,5.39f,.12f);
            hand(.41f,-.985f,-1.09f);
        } else if(b.type==1) {
            hand(.138f,-4.55f,-1.26f);
            hand(-1.44f,2.87f,1.48f);
        }
    }
    void cameras() {
        auto vis=[&](const std::string& subject,const std::string& suffix,V3 e,V3 p,float f){
            w.view("ships-"+subject+"-"+suffix,e,p,f);
        };
        std::vector<std::string> labels;
        for(auto& b:list) {
            if(std::find(labels.begin(),labels.end(),b.name)!=labels.end()) continue;
            labels.push_back(b.name);
            Affine f=b.parent();
            auto view=[&](std::string s,V3 e,V3 p,float angle){vis(b.name,s,point(f,e),point(f,p),angle);};
            if(!b.small()) {
                float sign=b.type==2&&b.yaw>0?-1.f:1.f;
                if(b.type==0) {
                    float x=b.name=="inbound"?-13:(b.name=="stair"?-7:(b.name=="roads"?-22:-3));
                    view("face",{x,7.4f,-26},{0,7.66f,0},42);
                    view("oblique",{18.4f,14,20.83f},{0,7.5f,0},46);
                    view("join",{-3.93f,4.25f,-10.57f},{-.95f,2.23f,-6.36f},36);
                } else {
                    view("face",{sign*23,8.4f,-17},{0,7.81f,0},41);
                    view("oblique",{-sign*16.1f,12.2f,19.5f},{0,7.58f,0},48);
                    view("join",{-3.5f*sign,3.623f,-8.44f},{-.916f*sign,1.97f,-5},35);
                }
                view("detail",{-4,2,8.18f},{-1.32f,1.626f,7.5f},29);
            } else {
                int s=point(inverse(f),b.leadA).x>0?-1:1;
                float y=b.type==5?.88f:3.5f;
                view("face",{s*13.6f,4.4f,-6},{0,y,0},b.type==5?25:39);
                view("oblique",{s*5.7f,6.1f,6},{0,1.21f,0},43);
                view("join",{s*-3.f,2.3f,-4.41f},{s*-.95f,.912f,-2.35f},29);
                view("detail",{s*1.32f,1.59f,-1.263f},{0,.49f,-.04f},37);
            }
        }
        using V=V3;
        auto set=[&](std::string name,int boat,V a,V b,V c,V d,V e,V f,V g,V i, V3 angles,float detail){
            Affine pose=boat<0 ? Affine{} : list.at(boat).parent();
            auto v=[&](const char* s,V3 eye,V3 p,float fov){vis(name,s,point(pose,eye),point(pose,p),fov);};
            v("face",a,b,angles.x);v("oblique",c,d,angles.y);v("join",e,f,angles.z);v("detail",g,i,detail);
        };
        for(int i=0;i<8;i++) {
            auto pose=list.at(i+7).parent();
            float z=i==2||i==7?-2.12f:i==1?.36f:2.14f;
            vis("bilge",std::to_string(i),point(pose,{.438f,1.897f,z-.728f}),
                    point(pose,{.012f,.11f,z+.103f}),64);
            vis("ashore",std::to_string(i),point(pose,{2.684f,.884f,z-1.2f}),
                    point(pose,{.92f,.134f,z+.124f}),38);
        }
        set("ferrule",10,{.493f,.777f,.134f},{.691f,.494f,.035f},
            {.823f,.621f,.097f},{.712f,.508f,.008f},
            {-.463f,.554f,-.086f},{-.65f,.514f,.024f},
            {-.721f,.602f,-.054f},{-.683f,.514f,.027f},{23,32,28},29);
        set("strap",7,{.236f,1.189f,3.164f},{-.071f,1.005f,2.909f},
            {.784f,1.012f,2.965f},{.365f,.911f,2.812f},
            {-.26f,1.139f,3.221f},{-.076f,.992f,2.904f},
            {-.149f,1.24f,3.147f},{-.149f,1.207f,2.917f},{36,30,30},26);
        set("float",7,{2.722f,.269f,2.332f},{.725f,.104f,2.195f},
            {1.574f,2.436f,3.548f},{.302f,.077f,2.037f},
            {-.348f,.791f,3.477f},{.382f,.078f,3.267f},
            {-.086f,.876f,2.681f},{-.552f,.121f,2.099f},{38,42,38},38);
        set("fold",4,{-3.7f,7.133f,-4.59f},{-3.69f,7.57f,.987f},
            {4.7f,7.3f,-2.401f},{3.94f,7.29f,-.301f},
            {-1.76f,7.451f,-.929f},{-1.914f,7.54f,.684f},
            {-4.133f,7.349f,-.417f},{-4.172f,7.37f,1.012f},{33,26,29},37);
        set("throat",7,{2.17f,6.439f,2.55f},{2.09f,6.324f,.521f},
            {.671f,5.84f,1.311f},{.65f,6.294f,.265f},
            {1.376f,6.379f,1.202f},{1.378f,6.353f,.414f},
            {2.187f,6.62f,1.013f},{2.034f,6.324f,.583f},{28,28,33},35);
        set("rests",10,{-.267f,1.113f,-.736f},{-.692f,.403f,-1.454f},
            {.451f,.832f,1.923f},{.693f,.438f,1.531f},
            {-.412f,.524f,-1.576f},{-.673f,.452f,-1.474f},
            {-.806f,.557f,-1.776f},{-.69f,.445f,-1.457f},{29,31,33},26);
        set("loom",10,{.92f,.747f,.381f},{.687f,.458f,0},
            {-.415f,.644f,1.923f},{-.676f,.474f,1.742f},
            {-.58f,.819f,-2.391f},{-.687f,.455f,-2.215f},
            {.829f,.657f,.042f},{.687f,.462f,.01f},{31,35,37},34);
        set("slipware",7,{-.102f,1.774f,3.463f},{-.235f,1.199f,2.938f},
            {.607f,1.548f,2.704f},{.264f,1.114f,2.888f},
            {-.72f,.964f,3.262f},{-.25f,.817f,2.908f},
            {-.333f,1.462f,3.143f},{-.241f,1.252f,2.923f},{34,33,36},34);
        set("immersed",4,{-3.3f,-.671f,-9.09f},{-2.06f,-.59f,-10.124f},
            {-1.03f,-1.032f,-11.16f},{-2.02f,-.451f,-9.977f},
            {-2.914f,-.172f,-10.393f},{-2.034f,-.477f,-10.081f},
            {-2.75f,-.671f,-9.812f},{-2.16f,-.849f,-10.408f},{51,62,46},46);
        set("shoe",4,{-6.362f,2.861f,-2.618f},{-6.997f,1.536f,-4.041f},
            {-7.639f,1.783f,-3.126f},{-6.968f,1.552f,-3.653f},
            {-7.502f,1.603f,-4.61f},{-6.999f,1.553f,-4.35f},
            {-7.441f,1.589f,-3.132f},{-7.034f,1.549f,-3.452f},{41,33,27},24);
        set("heel",4,{-.29f,2.96f,-4.08f},{-2.71f,1.43f,-4},
            {-3.63f,.77f,-5.67f},{-2.4f,1.43f,-4.37f},
            {-1.461f,1.68f,-4.859f},{-2.16f,1.47f,-4.532f},
            {-1.802f,1.68f,-3.046f},{-2.162f,1.458f,-3.36f},{43,44,31},27);
        set("scarf",4,{-3.46f,.853f,-9.646f},{-1.986f,.331f,-9.473f},
            {-.982f,.611f,-10.105f},{-1.963f,.344f,-9.542f},
            {-2.432f,.526f,-9.79f},{-1.982f,.346f,-9.478f},
            {-2.414f,.352f,-9.264f},{-1.985f,.342f,-9.457f},{49,43,36},36);
        set("fore",7,{-3,2.446f,6.361f},{-.32f,.85f,2.849f},
            {.177f,2.042f,1.017f},{-.321f,.869f,2.854f},
            {-1.723f,1.597f,3.946f},{-.77f,1.112f,3.126f},
            {-1.769f,.585f,3.084f},{-.969f,.687f,2.804f},{33,38,31},43);
        set("neck",7,{-.138f,1.887f,4.369f},{-.078f,.831f,2.932f},
            {.969f,1.938f,3.438f},{-.161f,.566f,2.903f},
            {-1.167f,1.692f,2.563f},{-.201f,1.024f,2.94f},
            {-.767f,1.666f,3.903f},{-.465f,1.206f,3.453f},{47,34,39},36);
        set("swags",7,{0,5.11f,9.29f},{0,6.196f,.127f},
            {5.42f,6.781f,4.11f},{.36f,6.222f,.329f},
            {1.737f,6.313f,2.423f},{1.844f,6.439f,.473f},
            {1.079f,6.713f,1.163f},{1.187f,6.334f,.346f},{33,31,31},37);
        set("tail",7,{-1.92f,.962f,4.529f},{-.99f,.706f,2.837f},
            {-1.91f,.943f,1.337f},{-1.017f,.927f,2.731f},
            {-1.552f,1.324f,2.238f},{-.956f,1.089f,2.809f},
            {-1.584f,.289f,3.65f},{-1.062f,.387f,2.965f},{42,40,33},32);
        set("rubs",10,{-2.749f,1.674f,-1.313f},{-1.127f,.784f,-1.306f},
            {-.717f,1.936f,-1.058f},{-1.189f,.946f,-1.362f},
            {-.159f,1.06f,-1.146f},{-.714f,.402f,-1.462f},
            {-.968f,.53f,-1.746f},{-.723f,.426f,-1.461f},{39,33,31},29);
        set("crush",10,{-.35f,1.143f,1.737f},{-.739f,.408f,1.444f},
            {.586f,.906f,.527f},{.749f,.394f,.091f},
            {-.397f,.686f,-1.127f},{-.737f,.412f,-1.258f},
            {-.573f,.496f,-1.052f},{-.689f,.418f,-1.346f},{35,33,32},27);
        set("plank",-1,{128,3.65f,171},{124,1.59f,171},{125,5.1f,168.3f},{124,1.38f,171.48f},
            {125.89f,1.88f,172.17f},{124,1.45f,173.74f},{124.82f,2,168.17f},{124.22f,1.59f,169.13f},{42,44,27},33);
        set("hawsers",-1,{133,4.43f,174},{129.1f,1.94f,171.6f},{125.4f,5.62f,169.2f},{129.77f,2,171.83f},
            {132.12f,2.4f,169.37f},{133,1.92f,169.77f},{126.16f,2.55f,172.75f},{125.59f,2.22f,173.68f},{47,46,32},34);
        set("rudders",4,{-6,2.43f,-8.5f},{-2.08f,1.64f,-8.1f},{-5.12f,4.73f,-10.59f},{-2,1.45f,-8.2f},
            {-3.16f,3.41f,-8.84f},{-1.67f,2.52f,-7.9f},{-2.38f,3.64f,-7.89f},{-1.51f,3.13f,-7.38f},{53,47,26},28);
        set("coils",4,{-5.03f,1.211f,3.33f},{-2.71f,1.856f,4.174f},{-4.13f,2.53f,2},{-2.56f,1.77f,4},
            {-2.62f,2.97f,4.81f},{-2.51f,2.115f,4},{-3.53f,1.96f,4.478f},{-2.757f,1.824f,4.191f},{32,33,30},38);
        set("furl",4,{0,8.4f,-19},{0,7.66f,0},{-10,8.99f,-8.09f},{-2,7.71f,0},
            {.11f,8.512f,-2.1f},{0,7.93f,0},{-2.65f,7.42f,-1.684f},{-2.41f,7.63f,.841f},{29,34,41},34);
        set("canvas",0,{-13,9,-15},{0,9,0},{14,10,-17},{0,9.2f,0},
            {2,15.9f,-1.85f},{0,14.64f,.21f},{6.17f,5.317f,-7.14f},{5.18f,4.44f,-4.64f},{39,38,33},42);
        set("net",7,{3.39f,.74f,1.96f},{1.22f,.654f,1.77f},{2.24f,2.1f,.49f},{1.29f,.922f,1.91f},
            {.61f,1.62f,2},{1.182f,1.016f,2},{1.704f,.631f,2.23f},{1.244f,.692f,1.965f},{41,41,28},34);
        set("freight",4,{.35f,3.81f,5.46f},{0,2,2.75f},{2.14f,2.95f,4.74f},{0,1.81f,2.75f},
            {-1.25f,1.857f,3.73f},{-.363f,1.685f,3.46f},{.58f,2.96f,1.14f},{.28f,2.211f,1.93f},{41,33,35},31);
        set("bales",4,{-.72f,2.77f,-2.13f},{1.51f,1.749f,-1.764f},{2.68f,3.058f,-3.24f},{1.48f,1.69f,-1.778f},
            {.51f,1.843f,-2.81f},{1.185f,1.45f,-2.33f},{1.33f,2.692f,-2.52f},{1.47f,2.018f,-1.928f},{27,36,29},26);
        set("baskets",7,{0,1.071f,-2.51f},{0,.534f,-1.462f},{-.742f,1.25f,-2.02f},{0,.534f,-1.462f},
            {.162f,.571f,-2.09f},{0,.448f,-1.462f},{.462f,1.007f,-1.795f},{.082f,.591f,-1.429f},{33,31,29},34);
        set("crates",4,{1.06f,2.157f,-4.41f},{1.28f,1.64f,-3.11f},{.21f,2.527f,-4.113f},{1.39f,1.63f,-3.11f},
            {.69f,1.54f,-3.876f},{1.02f,1.417f,-3.27f},{1.94f,2.164f,-3.619f},{1.53f,1.762f,-3.22f},{32,36,25},34);
        set("case",4,{1.06f,3.06f,-3.61f},{1.28f,1.74f,-3.11f},{1.21f,2.64f,-4.63f},{1.28f,1.64f,-5.51f},
            {1.42f,1.56f,-3.94f},{1.433f,1.482f,-3.39f},{.94f,2.19f,-3.13f},{1.29f,1.828f,-3.06f},{33,36,27},29);
        set("rack",4,{-1.18f,3.14f,-2.69f},{-1.38f,1.73f,-1.74f},{-.32f,2.45f,-2.66f},{-1.38f,1.74f,-1.74f},
            {-.65f,1.58f,-2.76f},{-1.18f,1.44f,-2.44f},{-.96f,2.22f,-2.85f},{-1.12f,1.83f,-2.46f},{49,43,34},35);
        set("wear",4,{-5.5f,1.92f,-6.64f},{-1.82f,1.42f,-6.53f},{-4,.46f,-11.8f},{-1.2f,1,-7.11f},
            {-3.9f,.33f,-5.17f},{-2.26f,.35f,-5.18f},{-3.83f,1.77f,-4.64f},{-2.24f,1.35f,-5.17f},{52,36,27},29);
        set("seats",10,{0,3.72f,-.73f},{0,.23f,-.61f},{1.21f,1.54f,-2.264f},{.51f,.41f,-1.56f},
            {.52f,.91f,-2.06f},{.371f,.442f,-1.46f},{.558f,1.045f,-1.818f},{.84f,.416f,-1.412f},{53,39,25},29);
        set("lines",7,{-7,4.2f,9.3f},{-3,1,2},{-9,3,-3},{0,1,1},
            {-2.16f,1.59f,4.65f},{-.435f,1.34f,4.07f},{-2.44f,1.37f,-1.75f},{-1.29f,1.11f,-1.27f},{56,46,31},34);
        set("steer",0,{2.86f,4.34f,-9.83f},{.03f,2.03f,-7.08f},{-2.73f,4.72f,-4.21f},{0,2.12f,-7.54f},
            {1.06f,1.76f,-7.07f},{.082f,1.489f,-7.03f},{.741f,3.027f,-7.968f},steerPoint(1),{40,40,32},26);
        set("ears",4,{-2.21f,2.26f,-2.29f},{-1.38f,1.88f,-1.8f},{-1.53f,2.83f,-.84f},{-1.38f,1.85f,-1.81f},
            {-.812f,2.31f,-1.85f},{-1.264f,1.96f,-2.23f},{-1.961f,2.195f,-2.13f},{-1.5f,1.967f,-1.75f},{54,45,29},31);
        set("tender",7,{0,2.14f,2.94f},{0,.788f,1.462f},{-.914f,1.186f,1.949f},{0,.892f,1.46f},
            {.752f,.74f,1.82f},{.343f,.458f,1.456f},{.306f,1.202f,1.918f},{0,1.012f,1.48f},{44,53,31},42);
        set("hitch",7,{.617f,.601f,1.725f},{.377f,.45f,1.461f},{-.482f,.692f,1.251f},{-.374f,.455f,1.459f},
            {.68f,.998f,1.453f},{.158f,.93f,1.462f},{-.605f,.962f,1.715f},{-.169f,.932f,1.462f},{24,28,33},30);
        set("binding",4,{1.26f,1.953f,-4.136f},{1.121f,1.697f,-3.357f},
            {1.482f,1.724f,-2.343f},{1.453f,1.624f,-2.844f},
            {.855f,1.574f,-3.612f},{1.125f,1.52f,-3.409f},
            {.913f,2.082f,-3.552f},{1.127f,1.861f,-3.357f},{39,46,34},31);
        set("stays",0,{-2.829f,2.73f,-8.43f},{-1.66f,2.438f,-7.956f},
            {2.28f,3.331f,-8.49f},{1.69f,2.443f,-7.917f},
            {-1.536f,2.812f,-8.727f},{-1.663f,2.426f,-7.924f},
            {-2.27f,2.901f,-7.49f},{-1.699f,2.552f,-7.812f},{34,42,32},29);
        set("blades",4,{-3.7f,.32f,-8.412f},{-1.795f,.327f,-9.42f},
            {-.21f,.671f,-10.82f},{-1.88f,.654f,-9.37f},
            {-2.618f,.698f,-9.894f},{-1.984f,.393f,-9.451f},
            {-2.276f,1.032f,-10.48f},{-1.984f,.416f,-9.435f},{58,51,39},32);
        set("leads",4,{-3.378f,2.741f,7.853f},{-1.84f,2.42f,7.011f},
            {-1.559f,3.744f,6.146f},{-1.84f,2.42f,7.011f},
            {-3.008f,2.838f,-6.106f},{-2.163f,2.264f,-5.576f},
            {-2.371f,2.766f,7.297f},{-1.84f,2.42f,7.011f},{42,36,32},32);
        set("cells",4,{.848f,2.761f,1.051f},{.536f,1.941f,2.483f},
            {1.406f,2.03f,3.996f},{.598f,1.968f,3.372f},
            {.823f,1.826f,1.094f},{.67f,1.675f,1.788f},
            {1.181f,2.311f,2.007f},{.752f,2.171f,2.011f},{37,34,29},26);
        set("reef",0,{-19,10,-18},{0,9,0},{-11,6,-19},{0,10,0},
            {-3.847f,10.68f,-1.344f},{-.898f,10.002f,3.006f},
            {-.472f,9.88f,2.055f},{.278f,9.873f,2.968f},{29,31,32},42);
        set("voyage",-1,{-58,11,343},{-30,7,344},{-14,4,373},{-31,6,345},
            {-46,3,347},{-30,2.5f,346},{-30,3.3f,363},{-30,2,356},{41,32,36},43);
        for(int i=0;i<7;i++) {
            auto& b=list[i];
            auto f=b.parent();
            vis("manifest",b.name,point(f,{1.7f,9.48f,-6.4f}),point(f,{0,deck,-1.9f}),68);
            vis("quarter",b.name,point(f,{-9,2.95f,-13.2f}),point(f,{-.81f,1.48f,-6.53f}),39);
            if(b.underWay()) {
                V3 grip=steerPoint(b.scale);
                for(int j:{0,1,2}) {
                    float sec=j==1?1.59236f:(j==2?4.77707f:0);
                    V3 p=point(f,grip)+b.velocity*sec;
                    vis("hold"+std::to_string(j),b.name,p+V3{.074f,.381f,0}+vector(rotY(b.yaw),{.292f,0,-.461f}),p,32);
                }
            }
        }
        vis("manifest","quay",{33,24,260},{12,2,159},33);
        vis("quarter","port",{30,10,196},{53,2,231},33);
        vis("fleet","face",{59,39,346},{0,4,179},36);
        vis("fleet","oblique",{-154,55,267},{14,3,171},39);
        vis("fleet","join",{80,5,199},{58,2,230},30);
        vis("fleet","detail",{128,2.45f,168.91f},{121,1.81f,173.61f},38);
        set("below",4,{-17,-3,-1},{0,.75f,0},{-11,-4,-13},{0,.04f,0},
            {-3.9f,-1.9f,-11.85f},{-.53f,-.43f,-8.88f},{-1.1f,-2.77f,1.17f},{0,-1.41f,1.5f},
            {40,34,34},27);
        set("hold",4,{.7f,1.21f,2},{-.96f,-.17f,.13f},{-.07f,-.12f,2.81f},{-1.2f,.31f,-.24f},
            {-.32f,-.18f,.914f},{0,-.935f,.14f},{-1.28f,.48f,1.21f},{-2.69f,.655f,1.192f},
            {53,49,42},45);
        set("tackle",4,{-4.91f,3.57f,-4.35f},{-1.943f,3.87f,-4.58f},
            {-2.85f,4.44f,-5.96f},{-1.99f,3.83f,-4.83f},
            {-.73f,14.078f,-1.43f},{0,13.928f,0},
            {-2.719f,4.43f,-4.51f},{-1.881f,4.156f,-4.654f},{40,53,43},35);
        // Reverse sides of the two remaining fishing boats and both
        // remaining tenders, including the landward purchase of the lines.
        for(int i:{11,12,13,14}) {
            auto& b=list[i];
            auto p=b.harbour;
            std::string n="quay"+std::to_string(i);
            V3 station=i==14?V3{-7.6f,5.16f,9.65f}:V3{4.4f,5.2f,13};
            vis(n,"face",p+station,p+Y*(b.type==5?.95f:3.95f),b.type==5?24:50);
            vis(n,"join",p+V3{-6.2f,3.18f,-5.01f},p+V3{-2,.93f,-1.58f},36);
        }
        for(int i:{0,115,215,216,244,287,360,431,504,575,864,990,1296,1583,1584,1618,1620,1655,1656,1764,1799})
            w.s.addCamera("ships-film-"+std::to_string(i),sampleFilm(i));
    }
};
void buildShips(World& w) {
    Fleet boats(w);
    boats.plans();
    for(auto& b:boats.list) boats.launch(b);
    if(boats.audit) boats.report();
    boats.cameras();
}
const WorldModule ships{"ships",65,buildShips};
} // namespace
} // namespace polis
