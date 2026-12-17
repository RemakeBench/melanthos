#pragma once

// Melanthos, the living cast. Coordinates in the figure's own frame, +Z out
// through the chest, +X its left. Section tables are surveyed in millimetres.
#include "geom.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>

namespace polis::cast {
using geo::Rng;
using geo::Knot;
using geo::tube;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr uint64_t seed=0x75a8cb416feull;
constexpr Tint hide=0x765b52, edge=0xa9907e;
constexpr V3 mm(float x,float y,float z){return {x*.001f,y*.001f,z*.001f};}
inline float sinus(float t){return sinf(PI*t);}
inline float sq(float v){return v*v;}
inline float cubic(float v){v=saturate(v);return v*v*(3-2*v);}
inline float bump(float x){return expf(-sq(x));}
inline Tint tone(Tint c,float amount){return tint(untint(c)*amount);}
inline float fade(float x,float a,float b){return cubic((x-a)/(b-a));}
inline V3 inPlane(V3 p,V3 norm){return normalize(p-norm*dot(p,norm));}
inline V3 radial(float a){return {sinf(a),0,cosf(a)};}

// Smooth sampled rings. The derivatives are computed on the unsplit surface,
// before the reverse wall and turned edges of a garment are added.
struct Net {
    int cols, rows;
    bool wrap;
    std::vector<V3> pos,norm;
    Net(int n,int m,bool loop=true) : cols(n),rows(m),wrap(loop),pos(n*m),norm(n*m){}
    int at(int i,int j) const{
        return std::clamp(j,0,rows-1)*cols+(wrap?(i+cols)%cols:std::clamp(i,0,cols-1));
    }
    V3& operator()(int i,int j){return pos[at(i,j)];}
    V3 n(int i,int j)const{return norm[at(i,j)];}
    void slopes(){
        for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
            V3 a=(*this)(i,j);
            V3 di=normalize((*this)(i+1,j)-a)+normalize(a-(*this)(i-1,j));
            V3 dj=normalize((*this)(i,j+1)-a)+normalize(a-(*this)(i,j-1));
            norm[at(i,j)]=normalize(cross(di,dj));
        }
    }
    template<class Dye>
    void dress(Mesh& mesh,Mat material,Dye dye,float thickness=0){
        slopes();
        for(int j=0;j<rows-1;j++)for(int i=0;i<cols-!wrap;i++){
            int a=at(i,j),b=at(i+1,j),c=at(i+1,j+1),d=at(i,j+1);
            Tint t=dye(i,j);
            auto tri=[&](int u,int v,int w){
                mesh.smooth(pos[u],pos[v],pos[w],norm[u],norm[v],norm[w],material,t);
            };
            if((i+j)&1){tri(a,b,c);tri(a,c,d);}else{tri(d,a,b);tri(d,b,c);}
            if(thickness>0){
                auto back=[&](int k){return pos[k]-norm[k]*thickness;};
                auto selvedge=[&](int u,int v){
                    mesh.quad(pos[u],back(u),back(v),pos[v],material,tone(t,.82f));
                };
                mesh.smooth(back(b),back(a),back(d),-norm[b],-norm[a],-norm[d],material,t);
                mesh.smooth(back(b),back(d),back(c),-norm[b],-norm[d],-norm[c],material,t);
                if(!j)selvedge(a,b);
                if(j==rows-2)selvedge(c,d);
                if(!wrap&&!i)selvedge(d,a);
                if(!wrap&&i==cols-2)selvedge(b,c);
            }
        }
    }
    void close(Mesh& m,Mat material,Tint t=WHITE){
        dress(m,material,[&](int,int){return t;});
        for(int j:{0,rows-1}){
            V3 middle;
            for(int i=0;i<cols;i++)middle+=(*this)(i,j)/float(cols);
            for(int i=0;i<cols;i++){
                V3 a=(*this)(i,j),b=(*this)(i+1,j);
                if(!j)std::swap(a,b);
                m.tri(middle,a,b,material,t);
            }
        }
    }
    void stitch(Mesh& m,int row,float radius,Tint t,Mat mat=FABRIC,int sides=6,float lift=0){
        std::vector<Knot> line;
        for(int i=0;i<cols+int(wrap);i++)
            line.push_back({(*this)(i,row)+n(i,row)*lift,radius});
        tube(m,line,mat,sides,t);
    }
};

// The five values give station, transverse radii and the drift of the two
// centres. A Catmull interpolation is limited to the section interval.
struct Cut { float h,a,b,dz=0,dx=0; };
template<class Warp>
Net carve(int n,std::initializer_list<Cut> profile,Warp warp,int subdivisions=2){
    int last=int(profile.size())-1;
    Net net(n,last*subdivisions+1);
    auto at=[&](int i){return profile.begin()[std::clamp(i,0,last)];};
    for(int j=0;j<net.rows;j++){
        int k=std::min(j/subdivisions,last-1);
        float u=float(j-k*subdivisions)/subdivisions;
        Cut a=at(k-1),b=at(k),c=at(k+1),d=at(k+2);
        auto spline=[&](float Cut::*member){
            float p=a.*member,q=b.*member,r=c.*member,s=d.*member;
            return mix(q,r,u)+.5f*u*(1-u)*mix(2*q-p-r,2*r-q-s,u);
        };
        float h=mix(b.h,c.h,u),rx=spline(&Cut::a),rz=spline(&Cut::b);
        for(int i=0;i<n;i++){
            float t=TAU*i/n;
            V3 p=mm(spline(&Cut::dx)+rx*sinf(t),h,spline(&Cut::dz)+rz*cosf(t));
            net(i,j)=warp(p,t);
        }
    }
    return net;
}
void shape(Mesh& m,int n,std::initializer_list<Cut> profile,Mat mat,Tint c=WHITE,int divisions=2,
           Affine frame={}){
    auto a=carve(n,profile,[&](V3 p,float){return point(frame,p);},divisions);
    a.close(m,mat,c);
}
template<class F>
void curve(Mesh& m,int k,Mat mat,Tint c,F f,int sides=8){
    std::vector<Knot> a;
    for(int i=0;i<=k;i++)a.push_back(f(float(i)/k));
    tube(m,a,mat,sides,c);
}
inline V3 bezier(V3 a,V3 b,V3 c,V3 d,float t){
    float u=1-t;
    return a*(u*u*u)+b*(3*u*u*t)+c*(3*u*t*t)+d*(t*t*t);
}
void draw(Mesh& m,V3 a,V3 b,V3 c,V3 d,float w0,float w1,Mat mat,Tint t=WHITE,int samples=9,int sides=8){
    curve(m,samples,mat,t,[&](float u){return Knot{bezier(a,b,c,d,u),mix(w0,w1,cubic(u))};},sides);
}

// Axial length 311, 251, 429 and 416, respectively. The radius and drift
// of the posterior surfaces reverse at the elbows and knees. Side is baked
// before instancing to keep tendon and thumb placement unambiguous.
enum Limb {Arm,Fore,Thigh,Calf,WalkingCalf};
Mesh anatomy(Limb l,int side){
    Mesh m;
    auto contour=[&](std::initializer_list<Cut> cuts){
        auto s=carve(24,cuts,[&](V3 p,float a){
            float h=p.y,z=cosf(a),x=sinf(a);
            if(l==Arm){
                p.x+=side*(.007f*bump((h-.04f)/.047f)+.004f*bump((h-.195f)/.073f));
                p.z+=.006f*bump((h-.156f)/.072f)*z*z*z;
                p.z-=.0018f*bump((h-.297f)/.014f)*sq(std::min(0.f,z));
            }
            if(l==Fore){
                p.x+=side*fade(h,.0f,.046f)*fade(h,.25f,.213f)*(.008f*bump((h-.071f)/.068f)-.003f*bump((h-.206f)/.039f));
                p.z+=.0023f*bump((h-.223f)/.014f)*sq(x);
                p.z+=.0012f*bump((h-.18f)/.052f)*sq(x)*z;
                p.z+=.00087f*bump((h-.227f)/.015f)*bump((x+.27f)/.092f)*z;
            }
            if(l==Thigh){
                p.x+=side*(.006f*bump((h-.166f)/.081f)-.012f*bump((h-.35f)/.045f));
                p.z+=.007f*bump((h-.42f)/.038f)*sq(std::max(0.f,z));
            }
            if(l==Calf||l==WalkingCalf){
                p.x+=side*.005f*bump((h-.178f)/.047f);
                p.z+=.004f*powf(std::max(0.f,z),11.f)*bump((h-.23f)/.14f);
                p.z-=.007f*powf(std::max(0.f,-z),12.f)*bump((h-.33f)/.071f);
                p.x+=.007f*x*bump((h-.405f+side*x*.008f)/.015f);
            }
            return p;
        });
        s.close(m,SKIN);
    };
    switch(l){
    case Arm:
        contour({{-59,17,18},{-50,41,43},{-35,58,59},{-14,60,64},{5,60,66},
                 {33,59,62,-2},{76,55,58,-4},{116,51,57,-2},{155,50,59,0},
                 {188,49,55,-2},{229,43,47,-6},{263,39,42,-3},{283,37.5f,39,-1},
                 {300,37,37},{311,37,37},{319,36,36},{327,33.3f,33.3f},{337,26,26},
                 {343,18.6f,18.6f},{347,8.4f,8.4f},{348,1,1}});
        break;
    case Fore:
        // Both ends turn back on a continuous round of skin. Give the
        // olecranon the same arc on both bones. Flexion exposes the
        // outside of that turn and closes the fold on the inside.
        contour({{-37,1,1},{-36,8.3f,8.3f},{-32,18.5f,18.5f},{-26,26,26},
                 {-16,33.3f,33.3f},{-8,36,36},{0,37,37},{14,37.5f,37.5f,0},
                 {32,39,40,1},{53,41,42,3},{75,42,42,6},{108,38,38,5},
                 {147,33,31,4},{185,29,25,2},{208,28,22,1},{226,27,21,0},
                 {240,26,20,0},{251,25,20,0},{258,24,18.7f,0},{264,20,15,0},
                 {269,13,8.7f,0},{271,2,2,0}});
        break;
    case Thigh:
        contour({{144,20,36,-5},{175,44,61,-5},{241,61,76,0},{316,61,67,1},{356,57,54,4},
                 {389,51,49,0},{417,52,52,0},{439,50,48,-1},{461,37,34},{473,14,13}});
        break;
    case WalkingCalf:
        // The upper end lies inside the opaque folds, behind the hem.
        contour({{144,14,17,-18},{169,37,43,-20},{192,49,57,-20},
                 {214,48,55,-18},{272,36,43,-13},{316,32,37,-9},{371,29,34,-4},
                 {397,28,35,-2},{416,27,33,0},{436,26,30,-4},{452,15,18,-5}});
        break;
    case Calf:
        contour({{-43,14,14},{-32,33,36},{-10,48,50},{17,49,52},{43,46,48,-3},
                 {74,46,52,-9},{111,51,63,-15},{142,54,65,-20},{173,54,63,-20},
                 {214,48,55,-18},{272,36,43,-13},{316,32,37,-9},{371,29,34,-4},
                 {397,28,35,-2},{416,27,33,0},{436,26,30,-4},{452,15,18,-5}});
        break;
    }
    return m;
}

// The sole is lasted to the metatarsals. The wedge under the heel has a
// separately cut outsole, a raised waist, V thong and returning ankle tie.
Mesh sandal(int side){
    Mesh m;
    // Length runs along +Z. A rocker keeps the ends clear of the ground.
    auto along=[&](std::initializer_list<Cut> cuts,Mat mat,Tint t){
        auto v=carve(32,cuts,[&](V3 p,float a){
            float d=std::max(0.f,-cosf(a));
            if(mat==SKIN)p.z-=d*d*(.003f+.005f*bump((p.y-.02f)/.026f));
            return V3{p.x*side,p.z,p.y};
        });
        if(side>0)for(int j=0;j<v.rows;j++) for(int i=1;i<v.cols/2;i++)
            std::swap(v(i,j),v(v.cols-i,j));
        v.close(m,mat,t);
    };
    along({{-72,10,1.8f,8},{-65,28,6,7},{-49,37,7,7},{-15,38,7,7},
           {19,36,7,7,3},{51,38,6.7f,7,6},{84,46,6,6,5},{106,50,6,6,3},
           {133,54,6,6,1},{153,52,6,6,-1},{176,41,5,8,-6},
           {191,20,4,12,-15},{194,6,2,14,-16}},LEATHER,hide);
    along({{-64,7,5,40},{-61,21,16,37},{-49,30,30,41},{-30,33,41,51},
           {-9,34,48,62},{10,34,48,65},{33,35,36,56,2},{48,36,29,45,4},
           {76,40,22,35,5},{98,45,20,32,3},{115,47,17,29,2},{132,42,14,26},
           {143,30,8,23}},SKIN,WHITE);
    for(int i=0;i<5;i++){
        float x=(-31.f+i*17)*side,z=177-1.54f*i*i+(i==0?3:0),r=12.f/(1+.12f*i);
        auto toe=translate(mm(x,9+r,z))*rotX(.5f*PI)*scale({r*.001f,(z-119)*.001f,r*.001f});
        // Rescale the longitudinal stations to spread each toe into the
        // ball of the foot, leaving a separate nail bed on top.
        shape(m,14,{{-1000,881,900,-345},{-772,1030,1060,-201},{-502,930,960,-112},
                    {-337,837,887,-53},{-180,917,883,5},{-89,806,830,5},{-9,639,632,0},
                    {28,214,202}},SKIN,WHITE,2,toe);
        shape(m,12,{{-230,421,112,-846},{-195,572,126,-887},{-118,543,131,-858},
                     {-42,409,119,-776},{-27,204,88,-746}},SKIN,0xffdac8,2,toe);
    }
    for(int k:{-1,1}){
        float a=k;
        draw(m,mm(-19*side,7,154),mm(-14*side,49,119),mm(61*a,67,112),mm(47*a,5,108),
             .0048f,.007f,LEATHER,edge);
        draw(m,mm(31*a,6,-24),mm(49*a,89,-45),mm(34*a,111,42),mm(-22*a,81,49),
             .006f,.006f,LEATHER,hide);
        draw(m,mm(33*a,5,36),mm(58*a,43,56),mm(40*a,81,72),mm(0,75,48),
             .006f,.006f,LEATHER,edge);
        draw(m,mm(34*a,78,-4),mm(38*a,98,32),mm(21*a,93,39),mm(3*a,81,48),
             .0045f,.004f,LEATHER,hide);
        draw(m,mm(3*a,81,48),mm(21*a,75,63),mm(18*a,60,74),mm(25*a,50,96),
             .004f,.002f,LEATHER,hide);
    }
    draw(m,mm(-33,75,0),mm(-36,75,-52),mm(35,75,-53),mm(33,75,0),.005f,.005f,LEATHER,hide);
    draw(m,mm(4,82,46),mm(-13,98,56),mm(23,87,46),mm(-8,76,51),.005f,.004f,LEATHER,edge);
    return m;
}

enum Grasp {Relax,Open,Receive,Pinch,Lead,Bar,Steer,Clutch,Cradle,Lap,Wave,Cup};
inline float radius(Grasp g){
    return g==Lead?.008f:(g==Bar||g==Cradle)?.014f:g==Steer?.026f:g==Clutch?.041f:0;
}
// The palmar arch is oriented along +Z with the extensor tendons
// on +Y. Radial side is +X on the right hand. The transverse axis
// through a straight grip is X, including the oblique cradle grip.
inline V3 centre(Grasp g,float side=0){
    return (g==Cradle?mm(-49*side,-16,61):mm(0,-16,77))-Y*radius(g);
}
inline V3 fingerRoot(int side,Grasp g,int i){
    if(i==4)return mm(-side*(g==Cradle?42:26),-6,g==Cradle?19:27);
    float z=i==3?65:i==0?74:i==2?72:77;
    return mm(-side*(29.4f-19.6f*i+(g==Cradle?49.f:0.f)),i==3?-3:-1,z-(g==Cradle?16:0));
}
Mesh palm(int side,Grasp g){
    Mesh m;
    auto skin=carve(72,{{-20,2,2},{-18,13,8.72f},{-13,20,15.1f},{-7,24,18.7f},
                      {0,25,20},{9,26,20},{19,30,20},{29,34,19},{47,39,18},
                      {61,41,16},{70,40.5f,14},{76,39.4f,12},{81,37,10.2f},
                      {85,33,7},{88,25,4},{90,12,2}},[&](V3 p,float a){
        float width=fade(p.y,.01f,.048f);
        float dorsal=fade(-cosf(a),0,.45f);
        float x=p.x*(-side),z=p.y,c=cosf(a);
        float tendons=0,knuckle=0;
        for(int i=0;i<4;i++){
            float mid=(.0294f-.0196f*i)*mix(.39f,1,saturate(z/.069f));
            tendons+=bump((x-mid)/.0041f);
            knuckle+=bump((x-mid)/.0071f)*bump((z-(i==3?.063f:.07f))/.011f);
        }
        // Full thenar and hypothenar eminences and hollow of the palm.
        float heel=.009f*bump((x-.024f)/.015f)*bump((z-.036f)/.027f)
                  +.005f*bump((x+.024f)/.015f)*bump((z-.036f)/.032f);
        float hollow=.0045f*bump((x+.001f)/.016f)*bump((z-.042f)/.02f);
        p.z+=width*(.0051f*c*sq(sinf(a))+.0011f*c+.0019f*sq(x/.04f));
        float flex=radius(g)>0||g==Pinch||g==Cup?1.f:.45f;
        float furrow=.0017f*bump((z-.054f-.23f*x-.004f*sinf(113*x))/.0019f)
                   +.0012f*bump((z-.037f+.34f*x-.003f*sinf(106*x))/.0017f);
        p.z+=width*mix(heel-hollow-furrow-.003f*fade(z,.05f,.066f),
             -(.0009f+.00086f*flex)*tendons*fade(z,.082f,.063f)-(.0023f+.0016f*flex)*knuckle,dorsal);
        p.z+=width*flex*(.0047f*sq(x/.04f)+x*.039f);
        p.y-=width*(.006f*sq(std::max(0.f,-x/.04f))+.002f*sq(x/.04f));
        if(g==Cradle){
            float k=fade(p.y,.004f,.063f);
            p.x=p.x*(.841f+.159f*k)-p.y*.634f*side;
            p.y=p.y*.822f+p.x*(1.f-k)*.37f*side;
        }
        return V3{p.x,-p.z,p.y};
    },3);
    skin.dress(m,SKIN,[&](int i,int j){
        float a=TAU*(i+.5f)/skin.cols;
        float warm=fade(cosf(a),-.32f,.46f)*fade(j,.0f,12.f);
        float knuckle=bump((j-31.f)/4.56f);
        return tint(V3{1,.996f-.077f*warm-.034f*knuckle,.995f-.092f*warm-.037f*knuckle});
    });
    for(int j:{0,skin.rows-1}){
        V3 centre{};
        for(int i=0;i<skin.cols;i++)centre+=skin(i,j)/float(skin.cols);
        for(int i=0;i<skin.cols;i++){
            V3 a=skin(i,j),b=skin(i+1,j);
            if(!j)std::swap(a,b);
            m.tri(centre,a,b,SKIN);
        }
    }
    return m;
}
// Tapered phalanges. Preserve breadth across the knuckles, let the
// tendon stand clear of the back, flatten the finger pad on a working
// surface. The nail follows the last joint all the way over its curve.
V3 pinchPivot(int side,int i){
    V3 root=fingerRoot(side,Pinch,i);
    float r=sqrtf(sq(50.f)-sq(root.x*1000.f));
    return mm(root.x*1000.f,-56+r*cosf(.94f),80+r*sinf(.94f))-root;
}
// Hinge at the second knuckle for a hand that lets a round stave go.
// The centre is also used by the attached animation channel.
V3 releaseJoint(int side,int i){
    float r=i==3?.00848f:i==2?.00964f:i==1?.01041f:.01014f;
    float radiusAtFinger=radius(Steer)+r*.881f;
    float arc=i==3?.058f:i==2?.076f:i==1?.081f:.072f;
    float angularReach=arc/radiusAtFinger+.219f;
    float start=i==0?.048f:i==1?.138f:i==2?.065f:-.178f;
    float angle=.487f*angularReach+.513f*start;
    V3 p=centre(Steer)+mm(-side*(29.4f-19.6f*i),0,0);
    p+=(Y*cosf(angle)+Z*sinf(angle))*(radiusAtFinger+.003f);
    p-=X*(side*(1.34f-i)*.0023f*sq(.487f));
    return p-fingerRoot(side,Steer,i);
}
Mesh phalanges(int side,Grasp g,int i,bool distal=false,bool release=false){
    Mesh m;
    bool thumb=i==4,loaded=radius(g)>0||g==Pinch||g==Cup;
    V3 base=fingerRoot(side,g,i);
    float sign=-side,x=sign*(29.4f-19.6f*i);
    float r=thumb?.01255f:i==3?.00848f:i==2?.00964f:i==1?.01041f:.01014f;
    V3 a,b,c,d,across=X;
    if(thumb){
        a=mm(sign*37,-12,43);b=mm(sign*44,-17,61);
        c=mm(sign*52,-23,77);d=mm(sign*57,-32,94);
        if(radius(g)>0){
            // Roll the thumb behind the shaft before bringing its pad back
            // across the fingertips. The diameter controls the reach.
            float guard=radius(g)+.0118f;
            V3 eye=centre(g,side);
            float theta=g==Steer?2.43f:g==Clutch?2.02f:g==Lead?3.11f:2.85f;
            auto pad=[&](float edge,float v){return eye+V3{sign*edge,guard*cosf(v),-guard*sinf(v)};};
            a=mix(base,pad(.044f,.94f),.62f);
            b=pad(.048f,1.425f);
            c=pad(g==Cradle?.034f:.036f,theta*.807f);
            d=pad(g==Lead?.006f:g==Steer?.024f:.016f,theta);
        }else if(g==Pinch){
            // Oppose the long and ring fingers below the equator of the fruit.
            a=mm(sign*37,-13,31);b=mm(sign*39,-35,40);
            c=mm(sign*29,-60,36);d=mm(sign*9,-83,36);
        }else if(g==Cup){
            a=mm(sign*38,-11,35);b=mm(sign*45,-23,43);
            c=mm(sign*48,-36,59);d=mm(sign*49,-41,76);
        }else if(g==Lap||g==Open||g==Receive){
            a=mm(sign*35,-9,42);b=mm(sign*42,-12,55);
            c=mm(sign*48,-14,69);d=mm(sign*55,-17,g==Lap?83:93);
        }
    }else if(g==Cup){
        float rr=sqrtf(sq(51.5f)-sq(x));
        V3 fruit=mm(x,-55,68);
        auto pad=[&](float t){return fruit+mm(0,rr*cosf(t),rr*sinf(t));};
        a=pad(.414f);b=pad(.641f);c=pad(.792f+.03f*i);
        d=pad(i==3?1.117f:i==2?1.201f:i==1?1.234f:1.264f);
    }else if(g==Pinch){
        float rr=sqrtf(sq(50.f)-sq(x));
        V3 fruit=mm(x,-56,80);
        auto pad=[&](float t){return fruit+mm(0,rr*cosf(t),rr*sinf(t));};
        a=pad(.447f);b=pad(.94f);c=pad(i==3?1.38f:1.651f);d=pad(i==3?1.906f:i==0?2.241f:i==1?2.479f:2.342f);
    }else if(loaded){
        float rr=radius(g)+r*.881f;
        V3 o=centre(g,side)+X*(x*.001f);
        float arc=i==3?.058f:i==2?.076f:i==1?.081f:.072f;
        float reach=std::min((i==0?3.119f:i==1?3.581f:i==2?3.801f:3.317f),arc/rr+.219f);
        float heel=i==0?.048f:i==1?.138f:i==2?.065f:-.178f;
        auto turn=[&](float v,float lift){
            float p=v*reach+heel*(1-v);
            return o+(Y*cosf(p)+Z*sinf(p))*(rr+lift)
                +X*(sign*(1.34f-i)*.0023f*sq(v));
        };
        a=turn(.188f,.0026f);b=turn(.487f,.003f);
        c=turn(.773f,.0021f);d=turn(1,0);
    }else{
        float curl=g==Relax?.368f+i*.166f:g==Receive?.178f+.074f*i:g==Lap?.139f+.044f*i:
                   g==Wave?.151f+.078f*i:.080f+.042f*i;
        float len=i==0?.069f:i==1?.078f:i==2?.072f:.055f;
        float dx=sign*(2.3f-i*1.39f)*(g==Wave?.008f:g==Open?.0042f:.0035f);
        auto joint=[&](V3 p,float angle,float f){
            return p+V3{dx,-sinf(angle)*len,cosf(angle)*len}*f;
        };
        a=joint(base,curl*.31f,.24f);
        b=joint(a,curl*.51f,.232f);
        c=joint(b,curl*1.39f,.306f);
        d=joint(c,curl*1.972f,.222f);
    }
    V3 root=base-Z*(thumb?.019f:.017f)-X*(thumb?.02f*sign:x*.00019f);
    V3 end=normalize(d-c);
    std::array<V3,10> ctrl={root,mix(root,base,.61f),base,a,b,c,d,d+end*(r*.36f),
                               d+end*(r*.62f),d+end*(r*.71f)};
    constexpr int sides=24,divs=6;
    Net net(sides,divs*9+1);
    float radial[]={.55f,1.136f,1.155f,.887f,1.015f,.844f,.871f,.716f,.495f,.116f};
    if(thumb){radial[1]=1.237f;radial[2]=1.358f;radial[3]=1.207f;}
    for(int j=0;j<net.rows;j++){
        int u=std::min(j/divs,8);
        auto at=[&](int i){return ctrl[std::clamp(i,0,9)];};
        V3 p=at(u),q=at(u+1);
        float t=float(j-u*divs)/divs,w=j/float(divs);
        float h=length(q-p)*.34f;
        V3 r1=p+normalize(q-at(u-1))*h,r2=q-normalize(at(u+2)-p)*h;
        V3 pt=bezier(p,r1,r2,q,t);
        V3 f=normalize(bezier(p,r1,r2,q,t+.01f)-bezier(p,r1,r2,q,t-.01f));
        V3 up=thumb?inPlane(normalize(X*sign+Y*.21f-Z*.17f),f):normalize(cross(f,across));
        if(thumb&&loaded){
            V3 outward=g==Pinch?normalize(-Y*.45f-Z):g==Cup?X*sign:normalize(pt-centre(g,side)-X*(pt.x-centre(g,side).x));
            up=normalize(mix(up,inPlane(outward,f),fade(w,3.55f,5.2f)));
        }
        V3 axis=normalize(cross(f,up));
        float span=r*mix(radial[u],radial[u+1],cubic(t));
        float crease=bump((w-4.f)/.12f)+bump((w-5.02f)/.104f);
        for(int col=0;col<sides;col++){
            float angle=TAU*col/sides,s=sinf(angle),co=cosf(angle);
            float knuckle=bump((w-4)/.29f)+bump((w-5)/.24f);
            float ridge=bump((w-3.54f)/.57f);
            float flesh=.924f+.044f*sq(s)+.112f*sq(s)*fade(w,4.91f,5.8f);
            float extensor=1+.119f*knuckle+.071f*ridge*bump(s/.22f)-.069f*crease;
            extensor-=.025f*bump((w-4.173f-.055f*s)/.069f);
            extensor*=1-.163f*fade(w,5.27f,6.32f)*fade(co,.526f,.84f);
            float pad=1.023f+.085f*sinus(w)*sinus(w)-.107f*crease;
            if(loaded)pad*=1-.127f*fade(-co,.582f,.911f);
            float k=co>0?extensor:pad;
            net(col,j)=pt+axis*(span*flesh*s)+up*(co*span*k)-base;
        }
    }
    bool bend=(g==Pinch||(g==Steer&&release))&&!thumb;
    int start=distal?4*divs:0;
    Net section(sides,bend&&!distal?4*divs+1:net.rows-start);
    for(int row=0;row<section.rows;row++)for(int col=0;col<sides;col++)
        section(col,row)=net(col,start+row);
    section.dress(m,SKIN,[&](int col,int j){
        j+=start;
        float w=(j+.5f)/divs,c=cosf((col+.5f)*TAU/sides);
        float joint=bump((w-4)/.46f)+bump((w-5)/.37f);
        auto tone=V3{1,.99f-.053f*joint,.974f-.069f*joint};
        if(loaded&&c<-.48f&&w>3.1f)tone=mix(tone,V3{1,.92f,.854f},fade(-c,.48f,.95f));
        return tint(tone);
    });
    if(bend){
        // Both knuckles meet on the joint plane. As the finger opens
        // the common return rolls around that joint to cover the back.
        V3 pivot=b-base;
        V3 axis=normalize(c-a);
        Net joint(sides,7);
        for(int row=0;row<joint.rows;row++)for(int col=0;col<sides;col++){
            float angle=(distal?row-6:row)*.255f;
            V3 radius=net(col,4*divs)-pivot;
            joint(col,row)=pivot+axis*(r*sinf(angle))+radius*cosf(angle);
        }
        joint.dress(m,SKIN,[](int,int){return 0xffeee7u;});
    }
    V3 tip=ctrl[9]-base;
    for(int i=0;i<sides;i++){
        if(!bend||distal)m.tri(tip,net(i,net.rows-1),net(i+1,net.rows-1),SKIN);
        if(!distal)m.tri(root-base,net(i+1,0),net(i,0),SKIN);
    }
    if(bend&&!distal)return m;
    Net nail(13,17,false);
    auto sample=[&](float x,float y){
        int col=int(floorf(x)),row=int(floorf(y));
        return mix(mix(net(col,row),net(col+1,row),x-col),
                   mix(net(col,row+1),net(col+1,row+1),x-col),y-row);
    };
    for(int j=0;j<nail.rows;j++)for(int k=0;k<nail.cols;k++){
        float v=j/16.f,u=k/6.f-1;
        float col=u*((thumb?2.33f:i==3?1.85f:2.1f)+.127f*sinus(v))+.107f*sign*(1.6f-i);
        float row=mix(5.382f+.147f*sq(u)+.027f*i,
             6.519f-.107f*sq(sq(u))-.044f*i+.035f*sign*u,v)*divs;
        V3 p=sample(col,row),n=normalize(cross(sample(col+.3f,row)-sample(col-.3f,row),
                          sample(col,row+.3f)-sample(col,row-.3f)));
        nail(k,j)=p+n*(.000286f+.000195f*(1-sq(u))*sinus(v));
    }
    nail.dress(m,SKIN,[](int,int j){return j>13?0xffe8d7u:0xffd8d0u;},.00049f);
    return m;
}

// Low knot, temple curls, short crop or salt-grey waves. The brow, cheeks,
// eye hollows and chin belong to the same continuous skin as the skull.
struct Features {
    int model;
    bool female()const{return model>=14;}
    bool elder()const{return model==5||model==9||model==22;}
    bool beard()const{return !female()&&(model%3!=0||elder());}
    Tint locks()const{
        constexpr Tint colors[]={0x281d15,0x352826,0x5f4535,0x914e28,0xd89f72,0x625139,0x593929};
        return elder()?0x625346:colors[model%7];
    }
};
Mesh head(Features f){
    Mesh m;
    Rng r(seed+771*f.model);
    float jaw=f.female()?.88f:r.range(.912f,1.045f),eyes=r.range(.98f,1.1f),
          age=f.elder()?1.f:0.f,width=r.range(.966f,1.044f);
    auto skull=carve(80,{{-4,10,20,54},{0,24,29,57},{6,38,41,47},
        {17,51,54,35},{27,57,63,28},{35,61,72,22},{45,64,75,18},
        {53,66,79,12},{65,69,83,5},{79,71,87,0},{92,72,88,-3},
        {100,73,89,-4},{108,74,91,-5},{119,75,95,-6},{131,76,94,-8},
        {149,77,92,-9},{172,75,87,-11},{193,64,74,-11},{210,41,51,-9},
        {219,21,29,-4},{222,6,9,-4}},[&](V3 p,float angle){
            float y=p.y*1000,u=fabsf(p.x)*1000,x=(u-32*eyes)/16;
            float brow=bump((y-111)/9)*(7*bump(x*.67f)+5*bump(u/13));
            float cheek=bump((y-77)/12)*(7*bump((u-42)/20)-5*bump((u-20)/6)*age);
            float hollow=9*bump((y-95+1.4f*x)/8)*bump(x);
            float lips=4*bump((y-36)/6)*bump(u/21);
            p.z+=.001f*(brow+cheek+lips-hollow)*fade(cosf(angle),.31f,.80f);
            p.x*=width*mix(jaw,1,fade(y,25,87));
            return p;
        },2);
    skull.close(m,SKIN);
    float tip=f.female()?-.004f:r.range(-.003f,.004f);
    shape(m,22,{{54,4,3,91},{57,11,7,94},{61,15,11,96},{65,14,13,96},
                {69,12,14,95},{74,9,14,92},{88,8,12,86},{102,8,9,83},
                {112,10,6,83},{117,9,5,81}},SKIN,0xffead7,2,translate(Z*tip));
    Tint locks=f.locks(),brow=0x402f29;
    Mat fibre=f.elder()?FABRIC:HAIR;
    for(float s:{-1.f,1.f}){
        draw(m,mm(6*s,58,100)+Z*tip,mm(9*s,60,104)+Z*tip,mm(12*s,60,100)+Z*tip,
           mm(13*s,59,96)+Z*tip,.002f,.0012f,SKIN,0x54322a);
        V3 a=mm(14*s,95,84),b=mm(46*s*eyes,96,69);
        draw(m,a,mm(24*s,103,83),mm(35*s,103,79),b,.0033f,.0017f,SKIN,0xaf9581);
        draw(m,a,mm(24*s,89,83),mm(34*s,87,79),b,.0031f,.0013f,SKIN,0xecc7ac);
        draw(m,a-Y*.0005f,mm(25*s,97,84),mm(35*s,98,80),b,.0018f,.00175f,HAIR,0x725d49);
        draw(m,mm(10*s,111,91),mm(23*s,112,96),mm(39*s,117,84),mm(53*s,105,65),
             .0042f,.0013f,HAIR,brow);
        draw(m,mm(0,37,98),mm(6*s,42,98),mm(11*s,37,97),mm(22*s,36,89),
             .0034f,.0013f,SKIN,0xf79481);
        draw(m,mm(0,33,98),mm(10*s,32,98),mm(14*s,34,95),mm(21*s,36,89),
             .0042f,.0011f,SKIN,0xf49a7d);
        draw(m,mm(0,36,101),mm(7*s,36,100),mm(14*s,37,97),mm(21*s,36,90),
             .00095f,.0006f,SKIN,0x68352c,7);
        auto ear=translate(mm(71*s,78,-8))*rotZ(-.204f*s)*rotX(-.22f);
        shape(m,17,{{-25,3,6,3},{-19,8,11},{-1,10,16},{19,10,14},{30,8,11},
            {34,3,5}},SKIN,0xeecabd,2,ear);
        curve(m,14,SKIN,0xffe7ce,[&](float u){
            float v=mix(-.12f,4.75f,u);
            return Knot{point(ear,mm(s*7,5+24*cosf(v),-10*sinf(v))),.0035f};
        });
    }
    if(f.beard()){
        float drop=f.model%2?.78f:.18f;
        auto bearded=[&](float a,float v){
            float s=sinf(a),c=cosf(a);
            float y=mix(43+36*sq(s)*sq(s),-4-36*drop+53*sq(s),v);
            return mm(s*(69-16*v),y,(91+sinus(v)*7+drop*8*v-20*v*v)*c+5+5*v);
        };
        for(int j=0;j<33;j++){
            float a=mix(-1.512f,1.512f,j/32.f),l=r.range(.83f,1.06f);
            curve(m,11,fibre,tone(locks,r.range(.57f,.98f)),[&](float t){
                return Knot{bearded(a+.028f*sinf(a*8+t*7),t*l),
                    .003f+.0054f*sinus(t*.96f)+.002f*(1-t)};
            });
        }
        for(float s:{-1.f,1.f})
            draw(m,mm(1*s,48,95),mm(11*s,51,102),mm(23*s,47,96),mm(31*s,28,99),
                .006f,.009f,fibre,locks);
    }

    // Curls sprout at different distances from the crown. The cap below
    // ends below the hairline and keeps the part and temple whorls joined.
    float bald=f.model==9?.76f:f.model==5?.32f:0.f;
    auto hair=[&](float a,float v){
        float c=cosf(a),s=sinf(a);
        float angle=mix(2.449f,1.15f-bald,fade(c,-.81f,.67f))
               +.088f*sinf(7*a)+.179f*bump((fabsf(a)-1.15f)/.18f);
        float k=v*angle;
        float height=f.model%4==0?96:f.female()?109:101;
        float length=(!f.female()&&f.model%3==0)?22:0;
        return mm((83+2*cosf(9*a))*s*sinf(k),
                  126+height*cosf(k)-length*fade(-c,.22f,1.f)*fade(v,.56f,1.f),
                  -7+97*c*sinf(k)-9*(1-c));
    };
    Net cap(64,20);
    for(int i=0;i<cap.cols;i++)for(int j=0;j<cap.rows;j++)
        cap(i,j)=hair(i*TAU/cap.cols,1-.985f*j/(cap.rows-1));
    cap.close(m,fibre,tone(locks,.69f));
    float tuft=(f.model%4)*.0028f;
    for(int j=0;j<64;j++){
        float a=TAU*(j+r.range(-.15f,.15f))/64,offset=r.range(.03f,.19f),
              ripple=r.range(.028f,.114f),curl=r.range(-.07f,.11f),scale=r.range(.83f,1.17f);
        Tint c=tone(locks,r.range(.55f,1.11f));
        curve(m,16,fibre,c,[&](float u){
            float k=mix(offset,1.f+curl,u);
            V3 p=hair(a+.26f*sinus(u)+ripple*sinf(u*12+a*4),k);
            p+=normalize(p-mm(0,130,-10))*(.003f*sinf(u*14+a*11)+tuft);
            return Knot{p,.0025f+scale*(.0065f+.003f*sinf(4*u+a))*sinus(.83f*u+.14f)};
        },7);
        if(!f.female()&&f.model%3!=1&&f.model!=9){
            V3 w=hair(a,1);
            draw(m,w+Y*.013f,w+radial(a)*.024f,w+radial(a-.2f)*.021f-Y*.02f,
                w+radial(a+.15f)*.007f-Y*.025f,.013f,.005f,fibre,c,7);
        }
    }
    if(f.female()&&f.model!=14&&f.model!=19){
        float up=f.model%3*.036f;
        V3 knot=mm(4,82,-118)+Y*up;
        shape(m,28,{{-49,18,12},{-43,37,25},{-19,48,41},{13,51,44},
             {40,35,32},{51,10,13}},fibre,locks,2,translate(knot));
        for(int i=0;i<15;i++){
            float a=i*TAU/15;
            curve(m,14,fibre,tone(locks,r.range(.6f,1)),[&](float u){
                float t=mix(.19f,3.32f,u);
                return Knot{knot+mm(0,46*cosf(t),0)+radial(a+1.6f*u)*(.046f*sinf(t)),.0069f};
            });
        }
        Tint band=f.model%2?0xe2ac63:0x80312c;
        curve(m,45,FABRIC,band,[&](float u){
            return Knot{mm(92*sinf(u*TAU),151+27*cosf(u*TAU),-11+99*cosf(u*TAU)),.0055f};
        });
        geo::post(m,knot+mm(-52,30,0),knot+mm(55,-17,0),.004f,.002f,BRONZE,10);
    }
    return m;
}

// Anatomical origin at the waist. Shoulder station 372, chin station 469.
Mesh torso(bool female){
    Mesh m;
    auto skin=carve(52,{{-64,132,99,-2},{-14,133,99,0},{40,141,104,-4},
            {103,148,105,-8},{159,154,107,-8},{224,163,108,-6},
            {272,169,110,-3},{306,173,105,-5},{346,180,93,-10},
            {369,186,78,-9},{391,175,58,-7},{405,135,53,-7},
            {422,96,56,-4},{438,69,57,-3},{455,58,56,0},{479,55,58,5},
            {511,54,57,8},{528,43,51,6}},[&](V3 p,float a){
        float s=sinf(a),c=cosf(a),x=fabsf(p.x),h=p.y;
        float collar=.37f-.033f*sinf(26*x);
        float pec=.012f*bump((h-.282f)/.063f)*bump((x-.078f)/.062f);
        float clav=.007f*bump((h-collar)/.011f);
        float throat=.006f*bump((h-.48f)/.029f)*bump((x-.018f)/.011f);
        p.z+=fade(c,.14f,.65f)*(pec+clav+throat);
        p.z-=.009f*bump((h-.31f)/.10f)*sq(s*2*c)*fade(-c,0,.6f);
        p.x*=female?.92f:1;
        return p;
    });
    skin.close(m,SKIN);
    return m;
}

enum Costume {Exomis,Chiton,Peplos,Mantle,Long,Seated};
struct CutPlan {
    Costume style;
    int variant;
    float phase()const{return 2.318f*variant+float(style)*1.512f;}
    bool open()const{return style==Exomis||style==Mantle;}
    bool fold()const{return style==Peplos;}
    bool floor()const{return style==Long||fold()||style==Mantle;}
    float depth()const{
        if(style==Seated)return .40f;
        if(floor())return (style==Mantle?.715f:.799f)+.026f*(variant%4);
        return (style==Exomis?.373f:.416f)+.018f*(variant%4);
    }
    Tint stripe()const{
        constexpr Tint colours[]={0x75301e,0x3c455f,0x874329,0xbd7a32,0xb3a27d,0x695434};
        return colours[(style+variant)%6];
    }
    float wrinkle(float a,float t)const{
        float p=phase();
        float phi=a+.17f*t*sinf(3*a+p)+.041f*sinf(5*a+t*2)
              +.024f*sinf(t*7+4*a+p)+.015f*sinf(t*11-3*a-p);
        float fold=(.73f*sinf(12*phi+p)+.33f*sinf(23*phi-p)+.17f*sinf(38*phi+3*p));
        return fold*(.84f+.24f*sinf(7*phi-t*3+p));
    }
};

Mesh coat(CutPlan plan){
    Mesh m;
    float phase=plan.phase();
    constexpr int n=112;
    // Front and back pulled from the belt toward each fastening. The low
    // saddle at each armpit clears the full swing of the upper arm.
    Net v(n,36);
    for(int i=0;i<n;i++){
        float a=TAU*i/n,s=sinf(a),c=cosf(a),q=fabsf(s);
        float h= .322f+.013f*fade(-c,-.5f,.9f)+.069f*fade(q,.03f,.65f)
                 -.164f*fade(q,.744f,.992f);
        if(plan.open()){
            float low=plan.style==Mantle?.19f:.162f;
            float bias=fade(s,-.74f,.665f);
            h=mix(low+.021f*c*c,.397f,bias)-.159f*fade(s,.745f,.998f);
        }
        h+=.005f*sinf(a*9+phase)+.003f*cosf(a*12-phase);
        for(int j=0;j<v.rows;j++){
            float t=j/float(v.rows-1);
            float y=mix(-.028f,h,t);
            float bust=fade(y,.04f,.267f),neck=fade(y,.312f,.436f);
            float pull=plan.open()?s*.45f:.13f*q;
            float drape=plan.wrinkle(a+pull*(1-t),t);
            float splay=fade(y,.31f,.416f);
            float swell=.016f+.015f*bump((y-.070f+.025f*sinf(3*a+phase))/.052f);
            float amp=.010f*fade(y,-.014f,.042f)+.004f;
            float rolled=.012f*bump((t-.98f)/.034f);
            float base=1+.008f*sinf(a+2*phase)+.017f*cosf(5*a);
            float w=(swell*(1-splay*.58f)+amp*drape*(plan.fold()?.39f:1.f)+rolled*.38f)*fade(y,-.015f,.067f);
            float x=s*(mix(.144f,.167f,bust)+w-.012f*neck);
            float z=c*(mix(.111f,.124f,bust)+w-.043f*neck)-.006f;
            // Make room for the clavicle and the crested shoulder caps.
            z+=signNZ(c)*splay*(.010f+.013f*q);
            x*=base;
            if(plan.fold()){
                x*=.93f;
                z+=.021f*bump((y-.253f)/.086f)*std::max(0.f,c);
            }
            float loosen=.015f*sinus(t)*sinf(4*a+phase+.8f*t);
            float tuck=.035f*sinus(t)*bump((t-.28f)/.23f)*sinf(a*3+phase);
            v(i,j)={x,y+loosen+tuck,z};
        }
    }
    v.dress(m,FABRIC,[&](int i,int j){
        float dust=.955f+.034f*sinf(2*i*TAU/n+phase)+.011f*sinf(i*31.1f);
        return tone(j==v.rows-3?plan.stripe():WHITE,dust);
    },.003f);
    v.stitch(m,v.rows-1,.0035f,0xe6d5b7);
    for(float side:{-1.f,1.f}){
        if(side<0&&plan.open()) continue;
        float cx=side*(plan.fold()?.121f:.123f);
        // Fold the chiton back over the body. A strip is gathered in from
        // each edge, lifted over the clavicle and pinned through both layers.
        Net seam(26,24,false);
        for(int j=0;j<seam.rows;j++)for(int i=0;i<seam.cols;i++){
            float u=i/(seam.cols-1.f),t=j/(seam.rows-1.f);
            float span=.037f+.01f*sq(2*t-1)-.011f*bump((t-.26f)/.16f);
            float x=cx+(u*2-1)*span;
            float y=.307f+.125f*powf(std::max(0.f,sinus(t)),.564f)
                 +.007f*sinf(u*24+phase+t)+.005f*cosf(u*14-5*t)
                 +.007f*u*side-.006f*side;
            float z=mix(.099f,-.106f,t)+.009f*sinf(u*6)*sinus(t);
            seam(i,j)={x,y,z};
        }
        seam.dress(m,FABRIC,[&](int i,int){return i==1||i==23?plan.stripe():WHITE;},.004f);
        V3 fast={cx,.416f-.003f*side,.042f};
        geo::post(m,fast+mm(-20,-13,-3),fast+mm(21,-6,-6),.0022f,.001f,BRONZE,9);
        draw(m,fast+mm(-21,-14,-5),fast+mm(-30,17,11),fast+mm(23,24,8),fast+mm(21,-7,-5),
             .0036f,.0027f,BRONZE);
        auto rose=translate(fast)*rotX(.81f);
        shape(m,16,{{-5,7,7},{1,13,13},{5,12,12},{7,8,8},{10,5,5},{11,1,1}},BRONZE,WHITE,1,rose);
    }
    return m;
}

Mesh overlap(CutPlan plan){
    Mesh m;
    float p=plan.phase();
    // The overfold of the wool dress, a double thickness. The edge dips
    // between its pins. Alternating stripes are woven in across the weft.
    Net v(112,32);
    for(int i=0;i<v.cols;i++){
        float a=TAU*i/v.cols,s=sinf(a),c=cosf(a);
        float floor=.099f+.031f*sinf(a*2+p)+.017f*sinf(a*7+p*.5f);
        float top=.322f+.063f*fade(fabsf(s),.03f,.68f)-.149f*fade(fabsf(s),.701f,1);
        for(int j=0;j<v.rows;j++){
            float t=j/(v.rows-1.f),h=mix(floor,top,t);
            float fold=plan.wrinkle(a+.037f*sinf(6*a)*t,1-t);
            float w=fold*.014f+.003f*cosf(8*a+8*t)+.009f*bump(t/.096f);
            float x=s*(.207f+w-.009f*t);
            float z=c*(.174f+w+.024f*bump((h-.235f)/.085f)*std::max(0.f,c)
                   -.024f*fade(h,.3f,.41f))-.007f;
            v(i,j)={x,h+.009f*sinf(5*a-2*t)*sinus(t),z};
        }
    }
    v.dress(m,FABRIC,[&](int i,int j){
        return (j==1||j==4||((i%4)<2&&j==3))?plan.stripe():WHITE;
    },.004f);
    v.stitch(m,0,.0037f,0xc09863);
    return m;
}
Mesh cloak(CutPlan plan,bool call=false){
    // A wool mantle rising diagonally to the pinned (left) shoulder. One
    // end crosses the ribs in deep descending folds and turns toward the
    // back below the working arm.
    Mesh m;
    float phase=plan.phase();
    Net v(94,39,false);
    for(int i=0;i<v.cols;i++){
        float u=i/(v.cols-1.f);
        float a=mix(-4.041f,.832f,u),s=sinf(a),c=cosf(a);
        float top=.213f+.216f*fade(s,-.77f,.76f)-.042f*fade(-s,.75f,.98f);
        float bottom=-.097f+.263f*fade(s,-.19f,.86f)+.052f*sinf(a*2+phase);
        for(int j=0;j<v.rows;j++){
            float t=j/(v.rows-1.f);
            float fold=.012f*sinf(t*29+2*a+phase)+.006f*sinf(t*59-a)+.003f*cosf(9*a+t*67);
            float k=.019f*sinus(t)*sinf(3*a-4*t);
            float h=mix(bottom,top,t)+k;
            float wrap=.175f+.028f*bump((h-.15f)/.24f)+fold;
            if(call){
                float excess=1-t;
                // A second turn of the wool is pulled through the left
                // shoulder pin. Deep folds fan out toward the loose hem.
                wrap+=.013f+.021f*excess+.009f*sinf(34.f*t+5.f*a+sin(6*a));
                h+=.036f*t*fade(s,.12f,.78f)+excess*(.028f*sinf(8*a)-.076f);
            }
            v(i,j)={wrap*s,h,(wrap-.033f)*c-.008f};
        }
    }
    v.dress(m,FABRIC,[&](int,int j){return j==1||j==4?plan.stripe():WHITE;},.004f);
    v.stitch(m,0,.004f,0xdcbf91);
    // Return the free end over the shoulder. Gathered channels narrow over
    // the top and fall open again down the back.
    Net fall(48,42,false);
    for(int i=0;i<fall.cols;i++)for(int j=0;j<fall.rows;j++){
        float u=i/(fall.cols-1.f),t=j/(fall.rows-1.f);
        float a=sinus(u*5+.141f*sinf(9*t))+.57f*sinf(52*u+phase+t*2);
        float x=.124f-.123f*sq(t)+(2*u-1)*(.057f+.123f*sq(t));
        float z=.136f-.322f*fade(t,0,.47f)-.021f*sq(t)+.014f*a;
        float y=.210f+.239f*fade(t,0,.204f)-.625f*powf(saturate((t-.204f)/.796f),1.31f)
                 +.009f*a+.054f*(2*u-1)*t;
        if(call){
            x+=(2*u-1)*(.019f+.067f*sq(t))+.053f*t;
            y+=.012f-.155f*sq(t)+.035f*t*sinf(15*u+4*t);
            z-=.034f*t+.028f*sq(t)*a;
        }
        fall(i,j)={x,y,z};
    }
    fall.dress(m,FABRIC,[&](int i,int j){return i==1||i==3||j==38?plan.stripe():WHITE;},.004f);
    fall.stitch(m,41,.0035f,plan.stripe());
    return m;
}
Mesh belt(int v){
    Mesh m;
    float phase=v*2.5f;
    Net band(80,8);
    for(int i=0;i<band.cols;i++){
        float a=TAU*i/band.cols;
        for(int j=0;j<band.rows;j++){
            float t=j/(band.rows-1.f);
            float y=mix(-.023f,.031f,t)+.003f*sinf(5*a+phase)+.004f*sinf(2*a);
            float w=.002f*cosf(t*11);
            band(i,j)={sinf(a)*(.167f+w),y,cosf(a)*(.14f+w)-.005f};
        }
    }
    Mat kind=v%3?LEATHER:FABRIC;
    band.dress(m,kind,[&](int,int j){return j==1||j==5?0xbb986bu:edge;},.006f);
    band.stitch(m,7,.003f,0xbca381,kind);
    band.stitch(m,0,.003f,0x877d69,kind);
    float a=-.41f-.85f*sinf(phase);
    V3 knot={.166f*sinf(a),.012f,.14f*cosf(a)};
    for(int k:{-1,1}){
        draw(m,knot+mm(k*32,4,-10),knot+mm(-32,-5,16),knot+mm(-4,12,28),knot+mm(19*k,-19,7),
             .011f,.009f,kind,edge);
        draw(m,knot+mm(19*k,-19,7),knot+mm(5*k,-36,28),knot+mm(3*k,-117,36),knot+mm(21*k,-140+k*33,53),
             .009f,.0065f,kind,hide,14);
    }
    return m;
}

Mesh skirt(CutPlan cut,bool moving=false){
    Mesh m;
    float phase=cut.phase(),depth=cut.depth();
    bool longFall=cut.floor(),sitting=cut.style==Seated;
    Net v(132,44);
    for(int i=0;i<v.cols;i++){
        float a=TAU*i/v.cols,s=sinf(a),c=cosf(a);
        float open=.021f*sinf(3*a+phase)+.015f*cosf(5*a-phase)+.012f*sinf(a*8+phase);
        for(int j=0;j<v.rows;j++){
            float t=1-j/(v.rows-1.f);
            float swell=fade(t,.02f,longFall?.24f:.52f);
            float hip=bump((t*depth-.148f)/.103f);
            // Thin rolling creases fan from two points under the girdle.
            // The wider hanging folds run down to the calf and converge
            // on the high side of the hem.
            float offset=.21f*sinf(phase+2*a)*t+.065f*sinf(phase-6*t)*t;
            float fan=cut.wrinkle(a+offset,t);
            float fold=(.006f+.012f*swell)*fan;
            float roll=.005f*sinf(16*t+5*c+6*s+phase)*sinus(t);
            if(longFall)roll+=.004f*sinf(t*36-6*s)*sq(c)*sinus(t);
            float radius=.147f+.044f*swell+.010f*hip+.026f*t+fold+roll;
            float deep=.103f+.053f*swell+.011f*hip+(longFall?.082f:.055f)*t+fold+roll;
            if(moving){
                // Extra bias below the girdle lets the side hem clear
                // the outside of the lifted knee during a crossing step.
                radius+=.035f*fade(t,.32f,.84f);
                deep+=.019f*fade(t,.43f,.93f);
            }
            float x=s*radius*(1+.082f*c*c);
            float z=c*deep*(1+.18f*s*s)-.006f-.007f*hip;
            float h=.022f-(depth+open)*t+.009f*sinf(15*a+phase)*sq(t);
            if(sitting){
                // From the belt over the bent thighs to the back of the
                // bench and the hanging return just in front of the knees.
                float f=fade(c,-.37f,.41f);
                float turn=fade(t,.60f,.84f),run=fade(t,.025f,.74f);
                float ridge=bump((fabsf(s)-.53f)/.316f);
                float hollow=bump(s/.256f);
                float hipfold=fade(t,.04f,.30f);
                x=s*(.149f+.061f*hipfold+fold*(.71f+.49f*turn))*(1+.058f*c*c);
                z=c*(.115f+fold*.68f)+.361f*run*f;
                z+=(.041f*ridge-.028f*hollow+.016f*s)*turn;
                z-=.025f*fade(t,.81f,1.f)*(1.f-ridge*.4f);
                float pull=t+.084f*sin(2.6f*s+phase)+.077f*sq(s);
                float pinch=bump((pull-.566f)/.032f)-.51f*bump((pull-.608f)/.03f);
                pinch+=.68f*bump((pull-.379f)/.024f)-.46f*bump((pull-.412f)/.027f);
                float crease=.009f*sinf(31*t-8*s+phase)*sinus(t)+.013f*pinch;
                z+=.015f*pinch*sinus(t)+.006f*fan;
                float thigh=-.068f+.041f*ridge-.028f*hollow-.033f*sq(s);
                float lap=mix(.016f,thigh,hipfold)+crease*(1-.68f*ridge);
                lap+=.012f*fan*(.26f+turn)+.012f*s*turn;
                lap-=.0065f*ridge*bump((t-.453f)/.13f);
                lap-=(.212f+.035f*sin(6*a+phase))*fade(t,.65f,1);
                h=mix(mix(.018f,-.205f,t)-.006f*hipfold,lap,f);
                h+=.010f*sq(s)*sinf(9*t+3*a)*sinus(t);
            }
            v(i,j)={x,h,z};
        }
    }
    v.dress(m,FABRIC,[&](int i,int j){
        float rubbed=.96f+.021f*sinf(i*8+phase)+.012f*cosf(i*21.18f);
        bool band=j==1||((j==3||j==4)&&longFall&&cut.variant%3!=2);
        if(cut.style==Mantle&&j==5&&(i%6==2||i%6==3))band=true;
        return tone(band?cut.stripe():WHITE,rubbed-(j==0?.15f:0.f));
    },longFall?.004f:.003f);
    v.stitch(m,0,.0035f,longFall?0xdac9a2:0xe4d7bd);
    // The outside seam follows the drape into the hem. A short turned-over
    // edge continues the slit under the closing thread.
    int col=24+cut.variant*3;
    for(int offset:{0,1}){
        std::vector<Knot> edgePath;
        for(int j=0;j<v.rows;j++)edgePath.push_back({v(col+offset,j),.0023f});
        tube(m,edgePath,FABRIC,6,offset?0xe9dcd1:0xae9c88);
    }
    return m;
}
} // namespace polis::cast
