#include "world.hpp"
#include "figures.hpp"
#include "cameras.hpp"
#include "props.hpp"
#include <cstdlib>
#include <iostream>
#include <string>

namespace polis {
namespace {
using namespace cast;
using props::Item;
using Name=std::string_view;

enum Job {
    Talk, Listen, Signal, Watch, Helm, Handle, Chorus, Sale, Inspect,
    CarryJar, CarryWater, CarryBale, CarryBasket, Offer, Sit, Stride, Coil, Greeting, Tend, Haul, Pass, Take
};
struct Mark {
    V3 p;
    float yaw=0;
};
struct Actor {
    Anchor mark;
    Job job=Talk;
    CutPlan cloth{Chiton,0};
    Name label="life.neighbours";
    int person=0,beat=0;
    float weight=1,height=1,pace=1,phase=0,period=5;
    float attitude=0,turn=0,footBed[2]{-15.f/36,-15.f/36};
    Tint skin=WHITE,fabric=WHITE,drape=WHITE;
    V3 grip{},axis{};
    std::vector<Mark> ways;
    bool gait()const{return !ways.empty();}
    bool exchange()const{return job==Sale||job==Inspect;}
    bool group()const{return job==Chorus;}
    bool burden()const{return (job>=CarryJar&&job<=Offer);}
    bool relay()const{return job==Pass||job==Take;}
    int samples()const{return relay()?196:group()?144:gait()?12*ways.size():exchange()?72:36;}
    Affine frame()const{return translate(mark.p)*rotY(mark.yaw)*scale(height);}
    int steps()const{return int(ways.size());}
    Mark step(int stepID)const{return ways[(stepID+steps()*2)%steps()];}
    bool female()const{return Features{person}.female();}
};

// Aim one bone with a fixed roll reference. The second solution of the
// cosine rule is excluded with the anatomical plane's flexion direction.
V3 hinge(V3 a,V3 b,float r,float s,V3 pole){
    V3 e=b-a;
    float d=std::max(.001f,length(e));
    float x=clamp((d*d+r*r-s*s)/(2*d),0,r);
    float y=sqrtf(std::max(.0001f,r*r-x*x));
    if(d>r+s)x=d*r/(r+s);
    return a+e*(x/d)+inPlane(pole,e/d)*y;
}
Affine segment(V3 a,V3 b,V3 face,float len,float width){
    V3 d=normalize(b-a),u=normalize(cross(d,face));
    if(length2(u)<.95f)u=normalize(cross(d,X));
    return {u*width,(b-a)/len,cross(u,d)*width,a};
}
Affine axes(V3 z,V3 back,V3 wrist){
    z=normalize(z);V3 x=normalize(cross(back,z));
    if(length2(x)<.5f)x=normalize(cross(X,z));
    return {x,cross(z,x),z,wrist};
}
Affine hold(V3 grip,Grasp g,V3 x,V3 approach,float side=0){
    x=normalize(x);
    V3 z=inPlane(approach,x);
    return Affine{x,cross(z,x),z,grip}*translate(-centre(g,side));
}
float shortArc(float a,float b,float k){return a+k*remainderf(b-a,TAU);}
float beatDistance(float frame,float at){
    return std::abs(remainderf(frame-at,144.f));
}

struct Body {
    Affine waist,skirt,chest,head,prop,tail;
    Affine feet[2],thigh[2],calf[2],arm[2],fore[2],hand[2];
    float relax[2]{},fan[2]{},line[2]{};
    Grasp grasp[2]={Relax,Relax};
};
struct Soles {
    Affine sole[2],basis;
    float lift=0,stride=0,sway=0,slope=0;
};
// Every step is an address on a finished walking surface. Feet move only
// in the flight interval. The heel peels up about the ball at departure,
// and the trailing sole rolls down about the heel after contact.
Soles pace(const Actor& a,float time){
    float f=time*a.steps();
    int index=int(f);
    float u=f-index;
    auto target=[&](int j){
        Mark at=a.step(j);
        float s=j%2?1.f:-1.f;
        return translate(at.p)*rotY(at.yaw)*translate({s*.086f,0,-.058f})*rotY(.081f*s);
    };
    Mark p=a.step(index-1),q=a.step(index),r=a.step(index+1);
    float slopeA=q.p.y-p.p.y,slopeB=r.p.y-q.p.y;
    float rise=std::max(std::abs(slopeA),std::abs(slopeB));
    float b=fade(u,.065f,.935f);
    if(rise>.09f)b=fade(u,.142f,.858f);
    int still=index%2,free=1-still;
    Soles out;
    out.sole[still]=target(index);
    float turn=shortArc(p.yaw,q.yaw,.5f);
    turn=shortArc(turn,shortArc(q.yaw,r.yaw,.5f),u);
    V3 mid=mix(mix(p.p,q.p,.5f),mix(q.p,r.p,.5f),u);
    out.basis=translate(mid)*rotY(turn);
    out.lift=.022f*sinus(u)-.032f*fade(rise,.02f,.17f);
    out.sway=(still?1.f:-1.f)*sinus(u);
    out.stride=(still?1.f:-1.f)*cosf(u*PI);
    out.slope=.5f*(slopeA+slopeB);
    float sign=free?1.f:-1.f;
    auto t0=target(index-1),t1=target(index+1);
    V3 passer=mix(t0.p,t1.p,b);
    float lift=sinus(b);
    // Climb early on ascent, delay the drop when going down. With a
    // quarter foot length in front of the ankle avoid the next riser.
    float pickup=fade(u,.028f,.361f),lower=fade(u,.639f,.972f);
    float low=std::min(t0.p.y,t1.p.y),high=std::max(t0.p.y,t1.p.y);
    passer.y=low+(high-low)*(t0.p.y<t1.p.y?pickup:1-lower)+.098f*lift;
    passer+=out.basis.x*(sign*.018f*lift);
    float roll=(.43f-.20f*fade(rise,.01f,.15f))*sinf(2*PI*b)*lift;
    V3 pivot=Z*(roll>0?.153f:-.048f);
    out.sole[free]=translate(passer)*rotY(shortArc(p.yaw,r.yaw,b)+.081f*sign)
             *translate(pivot)*rotX(roll)*translate(-pivot);
    return out;
}

// A group at the caller's feet gives three accents. The wider arc
// opposite answers on the next three. The point of contact, the two
// free wrists and the foot that takes the weight are individual.
struct Answer {
    V3 meet, right, left; // relative to the belt, metres
    float angle, bend, reach, rock, lead, base, delay;
};
constexpr Answer part[]={
    {},
    // Beside the caller: a turn from the shoulder, a scoop, a high
    // answer from the second row, a low reply turned across the body.
    {{-.127f,.283f,.308f},{-.536f,.391f,.246f},{.221f,.041f,.313f},
       -.35f,.142f,.23f,-.28f,.139f,.128f,2.4f},
    {{.107f,.034f,.286f},{-.377f,-.052f,.261f},{.473f,.284f,.303f},
       .82f,.357f,-.28f,.46f,-.131f,.166f,-1.13f},
    {{.107f,.284f,.331f},{-.407f,.099f,.344f},{.477f,.542f,.203f},
       -.11f,-.149f,.27f,.26f,.108f,.119f,.28f},
    {{-.214f,.22f,.262f},{-.473f,.185f,.194f},{.069f,.327f,.287f},
       -.74f,.178f,.301f,-.36f,-.113f,.173f,1.51f},
    // Across the gap: two answering hands, one withdrawn elbow, a
    // half turn from the stage and a short quick step on the near side.
    {{.148f,.141f,.351f},{-.335f,.057f,.378f},{.655f,.48f,.029f},
       -.44f,.304f,-.391f,.41f,.172f,.157f,-1.74f},
    {{-.154f,.379f,.273f},{-.524f,.573f,.177f},{.367f,-.025f,.087f},
       .613f,-.194f,.26f,-.16f,.074f,.116f,2.2f},
    {{.041f,.064f,.358f},{-.382f,-.073f,.149f},{.283f,.138f,.308f},
       .127f,.389f,-.311f,-.52f,.161f,.158f,-1.331f},
    {{-.139f,.293f,.316f},{-.439f,.231f,.372f},{.315f,.527f,.226f},
       -.767f,.146f,.382f,.23f,-.08f,.122f,-.1f},
    // One short stroke from the rear against the stage-side pair.
    {{.013f,.152f,.263f},{-.116f,.236f,.232f},{.641f,.121f,.181f},
       .536f,-.126f,.114f,.359f,-.17f,.151f,1.732f},
    {{.183f,.266f,.34f},{-.481f,.129f,.28f},{.337f,.053f,.097f},
       .78f,.291f,-.399f,.449f,.115f,.167f,-.751f},
    {{.048f,.151f,.284f},{-.239f,.216f,.168f},{.501f,.479f,.167f},
       -.37f,.056f,.202f,-.172f,.104f,.141f,1.07f}
};
constexpr bool west(int beat){return beat<5;}
struct AnswerPose {
    float drive, open, prepare, recoil, side, centre;
    V3 reach[2], contact, up;
};
AnswerPose answerAt(int beat,float frame){
    if(!beat)return {};
    const Answer& p=part[beat];
    // The centre of each palm meets on the metrical instant. The time
    // to pull apart and time to draw in have different lengths. Each
    // break also has time to settle before the next intake of breath.
    float bar=remainderf(frame-(west(beat)?27:99),144.f);
    float turn=(bar+18.f)/144*TAU;
    float drive=1-fade(std::abs(bar),29.4f,45.f);
    float pace=sinf(turn+p.delay);
    float open=0,prepare=0,recoil=0,close=0;
    float side=0;
    for(int i:{-1,0,1}){
        float age=bar-27*i;
        float closeTime=age<0?6.f+p.delay:5.442f-p.delay*.73f;
        close=std::max(close,1-fade(fabsf(age),.24f,closeTime));
        float dt=age-8.43f+p.delay;
        float bloom=1-fade(fabsf(dt),.48f,dt<0?8.4f-p.delay:9.27f+.52f*p.delay);
        open=std::max(open,bloom);
        float breathe=age+7.11f-.47f*p.delay;
        prepare=std::max(prepare,1-fade(fabsf(breathe),.74f,breathe>0?7.26f:9.74f));
        recoil=std::max(recoil,1-fade(fabsf(age-1.41f),.24f,7.6f));
        side+=float((i+beat)%2?1:-1)*(1-fade(fabsf(age-2),.8f,12.7f));
    }
    float q=clamp(bar/27.f,-1.f,1.f);
    AnswerPose pose{drive,open,prepare,recoil,side,close,{},{},{}};
    pose.contact=p.meet+V3{q*.102f,-q*p.rock*.23f,.035f*q};
    pose.contact.y=clamp(pose.contact.y,.069f,.405f);
    pose.contact.x=clamp(pose.contact.x,-.187f,.187f);
    pose.up={0,.637f+p.angle*.51f,.946f-.36f*p.angle};
    for(int j:{0,1}){
        float s=j*2.f-1;
        bool high=(beat%2)==j;
        V3 wind=j?p.left:p.right;
        V3 drawBack={s*(.244f+.057f*pace),high?.224f:-.065f,.191f+.053f*pace};
        float invitation=fade(cosf(turn+p.delay),-.82f,.846f);
        float ready=.588f+.366f*open-.273f*prepare;
        float amount=mix(.351f+.618f*invitation,ready,drive);
        V3 wrist=mix(drawBack,wind,amount);
        wrist+=V3{s*.061f,.097f*(high?1.f:-.31f),.105f}*open;
        wrist+=V3{-s*.034f,.086f*pace,-.044f}*prepare;
        pose.reach[j]=wrist;
    }
    return pose;
}

// Both workers refer to the same pair of lifting bars. The mark centres
// lie 1.514 m apart on the quay. The two transverse staves ride on the
// bindings of the bale. It can tip into a single grip between exchanges.
constexpr float halfSpan=.757f;
V3 barPoint(float s){return {s*.217f,.492f,-.144f};}
Body sample(const Actor& a,float t){
    Body out;
    bool dance=a.group(),stand=!a.gait(),sit=a.job==Sit;
    float frame=144*t,w=TAU*t,S=sinf(w),C=cosf(w);
    float h=a.attitude,secondary=sinf(2*w+.78f+h);
    float check=fade(cosf(w),-.77f,.47f);
    float clap=0,opening=0,foot=0,accent=0;
    float delay=sin(a.beat*4.233f),style=cosf(a.beat*1.677f),stance=sinf(a.beat*.769f);
    // Measured from the lower eye along the working part of the line.
    float cargo=a.job==Take?-1.f:1.f;
    float away=cargo*S;
    float freeHand=fade(away,.211f,.79f);
    float loaded=fade(-away,.339f,.983f);
    float shared=1-fade(fabsf(S),.239f,.905f);
    float strain=fade(.52f-.48f*C+.054f*S,.07f,.94f);
    float wave=(a.job==Greeting||a.beat>=40)?1-fade(fabsf(remainderf((t-a.phase/TAU)*a.period-24.f,a.period)),.08f,1.09f):0;
    float respond=sit&&a.mark.p.y>30?fade(-C,-.42f,.92f):0;
    float answer=dance?fade(beatDistance(frame,0),1.5f,10.f):0;
    float support=0,landing=0;
    auto reply=answerAt(dance?a.beat:0,frame);
    if(dance){
        int count=0;
        for(int frame0:{0,27,54,72,99,126}){
            bool primary=(frame0<72)==west(a.beat);
            float d=beatDistance(frame,float(frame0));
            float level=primary?1.f:.37f+.18f*delay;
            if(a.beat>=7&&!primary)level=.12f+.12f*(1+style);
            if(a.beat==0&&frame0==0)level=0;
            if(a.beat==0&&frame0==126)level=.35f;
            clap=std::max(clap,level*(1-fade(d,.29f,primary?6.8f+1.9f*delay:9.7f)));
            float length=primary?1.f:a.beat?.244f+.27f*(1+style):.64f;
            // Each reply opens on its own elbow. The fast contraction
            // on the clap eases into a delayed pivot of the loaded leg.
            float lag=(a.beat<7?1.5f:2.73f)*delay+style*1.46f;
            float age=remainderf(frame-frame0,144.f);
            float follow=age-9.f-lag;
            float recovery=follow<0?9.2f+lag:9.26f+2.14f*stance-1.8f*delay;
            opening=std::max(opening,length*(1-fade(fabsf(follow),.3f,recovery)));
            float before=age+8-1.52f*delay+(a.beat>=7?2.17f*style:0.f);
            float step=length*(1-fade(fabsf(before),.11f,before<0?8.6f+lag:7.93f-1.52f*delay));
            bool left=((a.beat+count++)%2)==1;
            foot+=(left?1.f:-1.f)*step;
            landing+=(left?1.f:-1.f)*length*(1-fade(fabsf(age-.7f),.5f,6.3f));
            support+=(left?1.f:-1.f)*length*(1-fade(fabsf(before+1),.67f,8.6f));
            accent+=step;
        }
    }
    bool leader=a.job==Chorus&&a.beat==0;
    float cue=leader?(1-fade(beatDistance(frame,0),1.f,15.f)):0;
    float move=.48f*S+.26f*secondary+.19f*sinf(3*w-h);
    Soles k;
    if(a.gait())k=pace(a,t);
    if(dance){
        // The two feet straddle the middle of each dressed bed.
        k.basis=Affine{};
    }
    float ankles=sit?.11f:dance?.127f:a.cloth.floor()?.101f+.008f*h:
                       a.burden()?.124f:.117f+.023f*h;
    float back=(a.cloth.floor()?.059f:.081f)*(h<0?-1:1);
    for(int j:{0,1}){
        float side=float(2*j-1);
        if(a.gait())out.feet[j]=k.sole[j];
        else if(sit){
            float y=(a.mark.p.y>30?a.footBed[j]:-.482f)/a.height;
            out.feet[j]=translate({side*(.123f+.024f*style),y,.387f+side*(.034f+.027f*h)+.052f*delay})*rotY(.147f*side+.06f*h);
        }else{
            float angle=side*(.133f+.089f*h)+.081f*h;
            float spread=side*(dance?.035f+.063f*style:back);
            if(a.job==Handle&&a.mark.p.x>90){
                spread=-side*.142f;
                ankles=.153f;
            }
            if(a.job==Helm||a.job==Tend){spread=-side*.147f;ankles=.156f;}
            if(a.label=="life.helmsman"){
                spread=-side*.205f;ankles=.184f;angle+=side*.16f;
            }
            if(a.relay()){
                spread=side*(a.job==Take?-.212f:.167f);
                ankles=a.job==Take?.18f:.152f;
                angle+=side*.136f;
            }
            if(a.job==Haul){spread=-side*.218f;ankles=.181f;angle+=side*.195f;}
            if(dance){
                if(a.beat){
                    ankles=part[a.beat].base;
                    spread=side*part[a.beat].lead;
                    angle+=side*.155f;
                }
                float step=std::max(side*foot,0.f);
                float sweep=.032f+.051f*style;
                float turn=stance*.205f+side*.181f+.266f*delay;
                V3 travel=V3{side*sweep,.088f+.024f*delay,.126f*stance+.073f*side}*step;
                out.feet[j]=k.basis*translate(V3{side*ankles,0,spread-.061f}+travel)
                      *rotY(angle+turn*step)*rotX(step*(.227f+.094f*style));
            }else out.feet[j]=translate({side*ankles,0,spread-.061f})*rotY(angle);
        }
    }
    float shift=stand?.022f*move+.024f*h:.026f*k.sway;
    float sway=.047f*move+.032f*h;
    float step=k.stride;
    float bend=.04f+.031f*move+.022f*h+.057f*step;
    float y=1.013f+.008f*secondary;
    float z=-.045f+.016f*move;
    float neck=.146f*secondary+.115f*move+a.turn;
    float nod=.065f*secondary+.087f*h;
    float twist=.052f*move+.066f*h;
    if(a.gait()){
        y=.996f+k.lift;
        z=-.039f;
        bend=.073f+.037f*step+.48f*k.slope;
        twist=.105f*step;
        neck+=.085f*step;
        sway=-.028f*k.sway;
    }
    if(sit){
        y=.212f;z=-.006f;
        shift*=.32f;
        twist=.131f*style+.091f*move;
        bend=.228f+.079f*move+.143f*style;
        neck+=.11f*S+.118f*delay;
        nod+=.064f*style;
        if(a.mark.p.y>30){
            float listen=(a.beat%2?.76f:-.68f)*respond;
            neck+=listen*.66f;
            twist+=listen*.396f;
            nod-=.118f*respond;
            bend+=respond*(a.beat%3?.12f:-.143f);
            sway+=.12f*listen;
        }
    }
    if(a.beat==40||a.beat==44){
        neck-=wave*.62f;
        twist-=wave*.32f;
        bend+=.062f*wave;
    }
    if(a.beat==42||a.beat==43){
        neck+=wave*(a.beat==42?-.735f:.396f);
        twist+=wave*(a.beat==42?-.289f:.144f);
        nod+=.082f*wave;
    }
    if(a.job==Greeting){
        // Turn through the waist to call back over the right shoulder.
        // The palm rises against the dark bay between awnings.
        neck+=wave*.778f;
        nod-=wave*.185f;
        twist+=wave*.51f;
        bend-=.086f*wave;
        sway+=.048f*wave;
    }
    if(dance){
        float rhythm=sinf(4*w+h*.89f+delay);
        bend=.079f+(.124f+.062f*delay)*clap-.071f*cue-.057f*opening;
        neck=.19f*secondary+.146f*style+.202f*cosf(2*w+delay)*opening;
        nod=.094f+.098f*clap-.18f*opening+.106f*delay;
        shift=.023f*rhythm-.081f*foot+answer*(.029f*landing-.028f*support);
        z+=.032f*stance+.031f*clap;
        y=.987f-.036f*clap+.009f*opening-.035f*accent;
        sway=-.081f*rhythm+.109f*foot;
        twist=.174f*S+.057f*move+.181f*style+.146f*foot;
        float accentTurn=answer*(west(a.beat)?.71f:1.f);
        sway+=accentTurn*(.087f*landing+.104f*opening*delay-.087f*support);
        twist+=accentTurn*(.216f*landing-.21f*support+.256f*opening*stance);
        bend+=accentTurn*(.1f*support+.091f*clap*style-.062f*delay*opening);
        neck-=accentTurn*(.17f*landing-.09f*support+.235f*opening*stance);
        z+=accentTurn*(.027f*opening*style+.024f*landing);
        y+=accentTurn*(.017f*opening*style-.018f*clap*stance-.026f*accent);
        if(a.beat){
            // Seat the pelvis above the loaded ankle and counter-rotate
            // the shoulders towards the free arm. An open breath while
            // listening gives way to the first turn before the clap.
            const auto& p=part[a.beat];
            float breath=sinf(w-1.35f+p.delay);
            float load=reply.recoil-.31f*reply.open;
            float atRest=1-reply.drive;
            float balance=.777f*foot+.197f*support;
            float bendKnee=std::max(0.f,p.bend);
            shift=-balance*p.base+.092f*reply.side+.074f*atRest*breath;
            z=-.058f+.078f*reply.side*copysignf(1,p.lead)-.041f*reply.prepare
                +.06f*reply.open-.04f*atRest*breath;
            y=.966f-.045f*accent-.305f*bendKnee*reply.recoil+.041f*reply.open
                 -.031f*reply.prepare+.023f*atRest*breath;
            sway=.088f*balance-.137f*reply.side-.477f*p.rock*load
                +atRest*.126f*breath;
            twist=p.reach*(1.15f*load-.692f*reply.prepare)
                +p.rock*(reply.open-atRest*.771f)+.174f*breath;
            bend=.083f+p.bend*load+.162f*reply.prepare-.082f*reply.open
                +atRest*(.079f+.172f*breath);
            float view=atan2f(-131.f-a.mark.p.x,-43.32f-a.mark.p.z);
            float look=remainderf(view-a.mark.yaw-twist,TAU);
            neck=clamp(look,-.847f,.847f)*(.966f-.492f*reply.open)
                +.172f*p.rock*reply.open-.136f*breath;
            nod=.079f+.146f*reply.prepare-.159f*reply.open+.118f*breath;
        }
        if(leader){
            bend+=.063f*(1-cue)*S;
            neck+=.125f*sinf(w-.3f)-.12f*cue;
            nod+=.083f*landing-.132f*cue;
        }
        step=foot*.57f;
    }
    if(a.mark.tag=="stallside"&&a.beat>=48){
        float spindle=sin(w+.47f*style);
        float side=a.beat<=49?-1.f:1.f;
        float idea=.5f+.5f*spindle;
        float stress=fade(idea,.23f,.9f);
        twist+=side*(.19f*stress-.075f);
        shift+=side*.032f*idea;
        neck-=side*.167f*stress;
        nod+=.16f*secondary-.093f*idea;
        bend+=a.job==Talk?.175f*idea:.075f*(1-idea);
        y-=.027f*stress;
    }
    if(a.job==CarryBale){
        shift+=.019f;z+=.014f;
        bend+=.104f;
        sway-=.104f;
        neck+=.107f;
        nod+=.137f;
    }
    if(a.job==CarryJar||a.job==CarryWater||a.job==CarryBasket||a.job==Offer){
        z-=.021f;
        bend-=.092f;
        nod+=.205f;
        if(a.job==CarryBasket&&!a.gait()){
            y-=.108f*check;
            bend+=.554f*check;
            nod+=.256f*check;
            z-=.049f*check;
        }
    }
    if(a.job==CarryWater){
        float lift=.5f+.5f*sinf(4*w);
        shift-=.029f;
        z-=.026f;
        sway+=.063f+.044f*step;
        bend-=.048f+.046f*lift;
        twist+=.084f;
        nod+=.056f+.083f*lift;
    }
    // The buyer lifts the fruit off the seller's palm, weighs it, then
    // replaces it. Both frames refer to the same point through contact.
    float test=fade(S,.065f,.819f);
    float present=fade(S,-.757f,-.054f);
    if(a.exchange()){
        check=a.job==Sale?present*(1-.731f*test):present;
        bend=.133f+.184f*check;
        z=-.046f+.048f*check;
        nod=.32f*check+.088f*secondary;
        neck=.079f*secondary-.071f;
        twist=.062f+.031f*check;
        if(a.job==Inspect){
            float pass=fade(-S,.53f,.97f);
            // After putting it down the buyer turns to the seller and
            // answers with a free, empty palm in front of the body.
            twist-=.26f*pass;
            neck+=.348f*pass;
            nod-=.084f*pass;
        }
    }
    if(a.job==Handle){
        neck=-.32f+.217f*S;nod=.157f+.165f*secondary;twist=-.18f+.168f*move;
        float stepBack=a.mark.p.x>90?fade(-C,-.811f,.94f):0;
        shift+=.038f*S+.063f*stepBack;z+=.024f*secondary-.047f*stepBack;
        bend+=.076f*C+.119f*stepBack;
        y-=.065f*stepBack;
        twist+=.142f*stepBack;
        sway-=.124f*stepBack;
    }
    if(a.job==Helm){
        bool low=a.label=="life.helm";
        bend=(low?.286f:.13f)+.066f*S;
        y-=low?.071f+.036f*check:.034f*check;
        z+=low?.074f+.026f*move:.038f*move;
        shift-=.037f+.045f*S;
        neck=.43f*S-.108f;nod=.035f+.091f*secondary;
        twist=.114f*secondary+.06f;
        sway=.055f+.065f*move;
    }
    if(a.label=="life.helmsman"){
        y=.967f-.042f*check;
        shift=-.108f+.045f*S;
        z=-.017f-.067f*S;
        bend=.167f+.139f*S;
        twist=-.26f+.135f*secondary;
        sway=.068f+.107f*C;
    }
    if(a.relay()){
        bool receive=a.job==Take;
        // A bent knee and loaded shoulder precede the hand. As the
        // partner closes both hands, unload, straighten and turn out.
        float attend=fade(shared,.02f,1.f);
        y=.991f-(receive?.099f:.072f)*attend-.037f*loaded;
        z=-.033f+(receive?.073f:.097f)*attend-.066f*loaded;
        shift=cargo*(.056f*attend-.062f*loaded)+.013f*secondary;
        bend=(receive?.30f:.261f)*attend+.057f+.114f*freeHand;
        sway=-.048f*away+.068f*cargo*attend;
        neck=.041f*S+.254f*cargo*freeHand;
        nod=.157f+.23f*loaded-.041f*C;
        twist=cargo*(.093f*attend-.313f*freeHand+.211f*loaded);
        out.prop=translate({.053f*away,.643f+.152f*shared-.067f*sq(S),
                           halfSpan+.263f*cargo*std::copysign(fade(fabsf(S),.204f,1.f),S)})
            *rotX(.212f*away)*rotZ(.069f*C*cargo);
    }
    if(a.job==Tend){
        y-=.068f+.042f*check;
        z+=.05f*check;
        bend=.41f+.28f*check;
        twist=.22f+.089f*move;
        shift-=.04f+.029f*S;
        nod=.297f;neck=-.196f+.084f*S;
    }
    if(a.job==Watch){nod=-.073f+.074f*S;neck=.42f*secondary;}
    if(a.job==Haul){
        // The upper hand leads. The near hand checks the fall and
        // slides up to it, then slips back after the body has risen.
        float open=fade(-S,.104f,.913f);
        float regrip=fade(S,.46f,.98f);
        out.line[0]=1.744f-.083f*open;
        out.line[1]=2.017f-.135f*regrip;
        out.relax[0]=-.613f*open;
        out.relax[1]=-.773f*regrip;
        out.fan[0]=.531f*open;
        out.fan[1]=.676f*regrip;
        y=.994f-.168f*strain+.017f*S;
        shift=-.094f+.176f*strain;
        z=.047f-.116f*strain+.012f*S;
        bend=.201f+.028f*strain+.023f*S;
        sway=.055f+.058f*strain-.117f*S;
        twist=-.148f+.363f*strain;
        nod=-.162f+.433f*strain+.107f*S;
        neck=-.511f+.206f*strain+.169f*S;
        float dip=.181f+.185f*strain,az=.672f+.028f*strain+.027f*S;
        V3 d={sinf(az)*cosf(dip),-sinf(dip),-cosf(az)*cosf(dip)};
        out.prop=axes(d,Y,a.grip);
        out.tail=out.prop*translate(Z*2.106f)*rotZ(.619f*strain-.187f*C+.297f*S)
               *rotX(.134f*C)*translate(-Z*2.106f);
    }
    if(a.job==Signal){neck=.232f*C+a.turn;nod=-.068f+.048f*move;}
    Affine centre= k.basis*translate({shift,y,z});
    out.waist=centre*rotY(-.12f*step)*rotZ(-sway*.31f);
    if(a.job==Haul)out.waist=out.waist*rotY(-.19f+.46f*strain)*rotX(.209f-.36f*strain);
    out.chest=centre*rotZ(sway)*rotX(bend)*rotY(twist);
    out.head=out.chest*translate({0,.466f,.016f})*rotY(neck)*rotX(nod-.58f*bend)
        *rotZ(-sway*.53f+.041f*secondary+(a.job==CarryBale?-.193f:0.f));
    V3 knees[2];
    for(int j:{0,1}){
        float s=float(j*2-1);
        V3 toe=point(out.feet[j],{0,.084f,0});
        V3 hip=point(out.waist,{s*.094f,-.106f,0});
        V3 lead=normalize(k.basis.z+out.feet[j].z*.34f+k.basis.x*(s*.024f));
        V3 knee=hinge(hip,toe,.429f,.416f,lead+Y*.091f);
        if(sit)knee=point(k.basis,{s*.116f,.121f,.418f});
        out.thigh[j]=segment(hip,knee,lead,.429f,a.weight);
        out.calf[j]=segment(knee,toe,lead,.416f,a.weight);
        knees[j]=point(inverse(centre),knee);
    }
    // The twisted hip shifts the whole weight into one side of the
    // garment. Its lower edge follows the leading knee and the breeze.
    float knee=.5f*(knees[0].z+knees[1].z);
    float lead=.5f*(knees[0].z-knees[1].z);
    float loose=a.cloth.floor()?1.f:.68f;
    float broad=1.f+.024f*std::abs(step)+.25f*std::abs(k.slope)
        +(a.job==CarryBasket?.073f*check:0);
    V3 breeze=vector(rotY(-a.mark.yaw),{-.47f,0,-.88f});
    float wind=(.010f+.015f*C+.009f*secondary)*loose;
    Affine form;
    form.y.x=shift*1.07f-breeze.x*wind;
    form.y.z=-knee*(a.cloth.floor()?.52f:1.94f)-breeze.z*wind+.023f;
    form.z.z=1.f+.51f*std::abs(lead)+.14f*std::abs(step)+.16f*std::abs(k.slope);
    form.x.z=-.87f*lead;
    form.x.x=broad;
    form.y.y=1-.137f*std::abs(k.slope)-.115f*sq(bend);
    if(a.cloth.floor()){
        // On a long dress the feet, rather than the knees, part the
        // lower folds. Bring the opening over the middle of the two
        // ankles, and pay out ease in the direction of the long step.
        Affine inv=inverse(centre);
        V3 left=point(inv,out.feet[1].p),right=point(inv,out.feet[0].p);
        V3 mean=(left+right)*.5f;
        form.y.x=-mean.x-.24f*breeze.x*wind;
        form.y.z=-mean.z-.11f*knee-.44f*breeze.z*wind;
        form.z.z=1.02f+.25f*fade(fabsf(left.z-right.z),.18f,.43f);
        form.x.z=.19f*(left.z-right.z);
        form.x.x=1.f+.034f*fade(fabsf(left.x-right.x),.16f,.32f);
    }
    if(dance&&a.cloth.floor()){
        // Dress hems sweep clear of the ankle on the side that rises.
        // Keep the top of the opening tucked inside the waist wrap.
        form.y.y=std::min(form.y.y,(y-.203f-.063f*accent)/a.cloth.depth());
        form.x.y+=.138f*foot;
        form.z.y+=.056f*accent;
    }
    if(dance&&!a.cloth.floor()){
        form.y.x=-(knees[0].x+knees[1].x)-.51f*breeze.x*wind;
        form.x.z=-.95f*lead;
        form.z.z+=.097f*accent;
        form.x.x+=.047f*accent;
    }
    if(sit)form=Affine{};
    out.skirt=centre*form;
    if(a.cloth.floor()){
        // The fabric rests against the outside of the shin. Re-centre
        // the hidden top of its short rigid section inside each fold.
        auto inv=inverse(out.skirt);
        for(int j:{0,1}){
            auto& leg=out.calf[j];
            V3 ankle=point(leg,Y*.416f);
            V3 shin=point(inv,point(leg,Y*.201f));
            shin.x=clamp(shin.x,-.078f,.078f);
            shin.z=clamp(shin.z,-.067f,.067f);
            leg.y=(ankle-point(out.skirt,shin))/.215f;
            leg.p=ankle-leg.y*.416f;
        }
    }
    if(a.job==CarryBale){
        // The gathered neck lies forward, held by one hand on the cord.
        out.prop=out.chest*translate({-.242f,.577f,-.258f})*rotX(1.724f);
    }
    if(a.job==CarryJar||a.job==CarryWater||a.job==CarryBasket||a.job==Offer){
        float base=a.job==CarryJar?-.447f:a.job==CarryWater?-.334f:a.job==CarryBasket?-.242f:.143f;
        float reach=a.job==CarryBasket?.406f:a.job==Offer?.362f:a.job==CarryWater?.345f:.432f;
        if(a.job==CarryWater){base+=.037f*sinf(4*w);reach+=.013f*step;}
        if(a.job==CarryBasket&&!a.gait()){
            base-=.153f*check;
            reach+=.107f*check;
            if(a.mark.tag=="person")reach+=.063f+.021f*check;
        }
        out.prop=centre*translate({.020f*move+(a.job==CarryWater?.051f:0),base+.031f*secondary,reach+.017f*C})
            *rotY(twist*.54f)*rotX(.044f*move)*rotZ(.024f*S);
    }
    if(a.job==Coil){
        out.prop=centre*translate({-.124f+.016f*S,.171f+.043f*move,.375f+.023f*C})
            *rotY(twist*.611f)*rotX(-.05f+.052f*move)*rotZ(.145f*S);
    }
    if(a.job==Sale)
        out.prop=translate({-.135f,1.10f+.157f*test+.034f*(1-present),.665f-.26f*(1-present)+.221f*test})
             *rotZ(-1.184f+.12f*test);
    if(a.job==Tend){
        V3 tip={-.236f+.034f*C,.644f+.041f*(1-check),1.033f+.065f*check};
        V3 dir=normalize(V3{-.347f+.121f*check,-.887f+.078f*check,1});
        out.prop=axes(dir,Y,tip-dir*.692f);
    }

    for(int j:{0,1}){
        float s=float(2*j-1);
        bool right=j==0;
        V3 shoulder=point(out.chest,{.176f*s*a.weight,.365f,.001f});
        V3 wrist=point(out.chest,{s*(.258f+.027f*h),-.146f,.119f+.053f*move});
        V3 pole={s*.375f,-.67f,-1};
        V3 fingers={s*.085f,-1,.27f};
        V3 palm={s,.06f,.32f};
        Affine& hand=out.hand[j];
        Grasp& grasp=out.grasp[j];
        bool fixed=false,alignGrip=false;
        V3 loadedElbow;
        auto anchored=[&](V3 contact,V3 tangent,V3 aim){
            // Roll about the line while the elbows tuck underneath it.
            // Average the nearby solutions to avoid a change of branch
            // at the reversal of the pull.
            V3 across=cross(tangent,aim);
            auto solve=[&](float theta){
                V3 reach=aim*cosf(theta)+across*sinf(theta);
                hand=hold(contact,grasp,tangent,reach);
                V3 prefer=hand.p-shoulder-reach*.251f+V3{s*.043f,-.047f,.009f};
                loadedElbow=hinge(shoulder,hand.p,.311f,.251f,prefer);
                float cosine=dot(normalize(hand.p-loadedElbow),reach);
                return cosine-.069f*sq(theta)-.436f*(loadedElbow.y-1.14f)
                    +.442f*s*loadedElbow.x+.16f*loadedElbow.z;
            };
            float sum=0,angle=0;
            for(int n=-24;n<=24;n++){
                float turn=.048f*n;
                float merit=expf(41.f*(solve(turn)-.995f));
                sum+=merit;
                angle+=merit*turn;
            }
            solve(angle/sum);
            fixed=true;alignGrip=true;
        };
        if(a.gait()){
            wrist=point(out.chest,{s*(.26f+.026f*h+.023f*step),-.101f+.081f*sq(step)+.027f*secondary,.11f+step*s*(.208f+.036f*h)});
            fingers.z=.27f+step*s*.39f;
            pole={s*(.6f+.25f*step),-.48f,-1};
        }
        if(a.job==Listen&&h<-.34f&&!right){
            wrist=point(out.chest,{.192f,.011f,.083f});
            pole={1,-.35f,-.5f};
            fingers={.08f,-1,.21f};
        }
        bool gesturing=(a.job==Talk&&((a.person%3!=1)==right))||(a.job==Listen&&!right&&a.attitude>.04f)
                  ||(a.job==Stride&&a.attitude>.78f&&right);
        if(gesturing){
            float reach=.5f+.5f*S;
            wrist=point(out.chest,{s*(.212f+.092f*secondary),.078f+.169f*move+.068f*h,.332f+.091f*reach+.06f*h});
            fingers={s*(.27f+.6f*move),.15f+.39f*secondary,1};
            palm={s*.64f,-.84f,.2f};
            grasp=Receive;
        }
        if(a.mark.tag=="stallside"&&a.beat>=48){
            bool near=(a.beat==48||a.beat==51)==right;
            bool speak=a.job==Talk;
            float idea=.5f+.5f*sinf(w+.47f*style);
            float flourish=fade(idea,.1f,.94f);
            if(near&&speak){
                wrist=point(out.chest,{s*(.326f+.119f*secondary),.176f+.274f*flourish,.364f+.055f*S});
                fingers={s*(.243f-.46f*secondary),.245f+flourish,.786f-.32f*flourish};
                palm={s*.712f,-.546f,-.24f};grasp=Receive;
                pole={s*.89f,-1,-.29f};
            }else if(!near&&speak){
                wrist=point(out.chest,{s*(.226f+.036f*C),.145f-.082f*secondary,.238f+.047f*S});
                fingers={s*(-.429f+.196f*C),.315f+.144f*secondary,.926f};
                palm={s*.617f,-1,.136f};grasp=Receive;
            }else if(near){
                wrist=point(out.chest,{s*(.216f+.089f*h),-.045f+.071f*move,.183f});
                fingers={-.315f*s,-.31f,.77f};
                palm={s,.13f,.069f};grasp=Relax;
            }else{
                wrist=point(out.chest,{s*(.161f+.033f*C),.136f+.196f*flourish,.213f+.033f*h});
                fingers={-.432f*s,.447f+.526f*flourish,.337f};
                palm={s,.226f,.178f};grasp=Receive;
            }
        }
        if(a.job==Greeting&&right){
            wrist=mix(wrist,point(out.chest,{-.476f,.724f,.189f}),wave);
            fingers=mix(fingers,{-.098f,1,.185f},wave);
            palm=mix(palm,{-.89f,.12f,.376f},wave);
            grasp=Wave;
            pole={-.261f,-1,.138f};
        }
        if(a.job==Greeting&&!right){
            wrist=mix(wrist,point(out.chest,{.611f,.313f,-.117f}),wave);
            fingers=mix(fingers,{.706f,.726f,.265f},wave);
            palm=mix(palm,{.77f,-.69f,-.061f},wave);
            pole={.62f,-1,-.312f};grasp=Receive;
        }
        if((a.beat==40||a.beat==44)&&right){
            wrist=mix(wrist,point(out.chest,{-.291f,.152f,.376f}),wave);
            fingers=mix(fingers,{.04f,.664f,1},wave);
            palm=mix(palm,{-.783f,-.431f,.25f},wave);
            grasp=Receive;
        }
        if(a.job==Watch&&right){
            wrist=point(out.chest,{-.137f,.502f+.091f*check,.252f});
            fingers={.73f,.38f,.19f};
            palm={.04f,.88f,.36f};grasp=Open;
            pole={-.89f,-.7f,.08f};
        }
        if(a.job==Signal&&right){
            wrist=point(out.chest,{-.423f+.179f*move,.32f+.41f*check,.265f});
            fingers={-.28f+.29f*secondary,.52f+.56f*check,.94f-check*.84f};
            palm={-.19f,.49f,-1};grasp=Open;
            pole={-1,-.4f,-.2f};
        }
        if((a.job==Helm||a.job==Handle)&&right){
            grasp=a.job==Helm?Steer:Lead;
            // Solve the ulnar angle around the fixed handle as the chest
            // rolls. Keep the wrist in the forearm's plane of movement.
            V3 aim=normalize(V3{0,a.grip.y>1.15f?.5f:-.45f,1});
            if(a.job==Helm)pole={-.29f,-.68f,-.43f};
            for(int k=0;k<5;k++){
                hand=hold(a.grip,grasp,a.axis,aim);
                V3 elbow=hinge(shoulder,hand.p,.311f,.251f,vector(out.chest,pole));
                aim=normalize(mix(aim,inPlane(hand.p-elbow,a.axis),.57f));
            }
            fixed=true;
        }
        if(a.job==Handle){
            if(right){
                hand=hold(a.grip,grasp,a.axis,vector(rotate(a.axis,.172f*S),hand.z));
                out.relax[j]=-.067f*(.5f+.5f*S);
            }else{
                wrist=point(out.chest,{.27f+.062f*S,-.078f+.106f*S,.112f+.15f*S});
                fingers={.11f,-1,.42f+.45f*C};
            }
        }
        if(a.label=="life.helmsman"){
            // Two adjacent palms across the served end of the tiller.
            // On the smallest hull the inboard end is 128 mm from centre.
            grasp=Steer;
            V3 grip=a.grip+a.axis*(right?-.063f:.061f);
            anchored(grip,a.axis,inPlane({-.16f,.36f,1},a.axis));
        }else if(a.job==Helm&&!right){
            wrist=point(out.chest,{.308f+.049f*S,-.009f+.064f*move,.198f+.04f*secondary});
            fingers={.24f,-.42f,.72f};
            palm={1,.65f,.03f};
        }
        if(a.job==Tend){
            if(right){
                grasp=Bar;
                // The bent arm turns the shaft on the way into the fire.
                // Solve the elbow circle for each natural roll of the hand.
                // A broad optimum avoids flipping branches at full flexion.
                auto solve=[&](float angle){
                    V3 reach=out.prop.x*cosf(angle)+out.prop.y*sinf(angle);
                    hand=hold(out.prop.p,Bar,-out.prop.z,reach);
                    V3 prefer=(hand.p-shoulder)-reach*.251f+V3{-.049f,-.031f,0};
                    loadedElbow=hinge(shoulder,hand.p,.311f,.251f,prefer);
                    float cosine=dot(normalize(hand.p-loadedElbow),reach);
                    return cosine-.16f*sq(angle-.23f)-.43f*loadedElbow.x-.49f*loadedElbow.y;
                };
                float sum=0,angle=0;
                for(int i=-24;i<=32;i++){
                    float turn=i*.039f;
                    float merit=expf(69.f*(solve(turn)-.52f));
                    angle+=turn*merit; sum+=merit;
                }
                solve(angle/sum);
                fixed=true;alignGrip=true;
            }else{
                wrist=point(out.chest,{.275f+.087f*move,.318f+.153f*check,.266f+.084f*secondary});
                fingers={-.45f+.26f*S,.68f,.276f+.34f*C};
                out.fan[j]=.76f*check;out.relax[j]=.58f*(1-check);
                palm={.27f,.18f,-1};grasp=Open;
                pole={.76f,-1,.01f};
            }
        }
        if(a.job==Haul){
            grasp=Bar;
            V3 contact=point(out.prop,Z*out.line[j]);
            anchored(contact,out.prop.z,inPlane(Z+Y*.86f,out.prop.z));
        }
        if(a.relay()){
            grasp=Steer;
            float slip=fade(away,.176f,.363f);
            float draw=fade(away,.23f,.841f);
            float relax=fade(away,.105f,.203f);
            out.relax[j]=relax-.232f*draw;
            out.fan[j]=.79f*relax;
            V3 grip=point(out.prop,barPoint(s));
            grip+=V3{s*.033f*slip,.112f*slip,-.025f*slip};
            V3 retreat=point(out.chest,{s*(.285f+.036f*S),.012f+.094f*s*cargo,
                                       .233f+.028f*s});
            grip=mix(grip,retreat,draw);
            V3 axis=normalize(mix(out.prop.x,vector(out.chest,{1,.29f*s,.17f*s}),draw));
            V3 aim=inPlane({0,.35f,1},axis);
            // Rotate the palm about the bar until it lies along the
            // forearm. A downward pole keeps the elbow on the low arc.
            pole={s*.559f,-1,-.692f};
            for(int k=0;k<6;k++){
                hand=hold(grip,grasp,axis,aim);
                V3 elbow=hinge(shoulder,hand.p,.311f,.251f,pole);
                aim=normalize(mix(aim,inPlane(hand.p-elbow,axis),.58f));
            }
            loadedElbow=hinge(shoulder,hand.p,.311f,.251f,pole);
            fixed=true;alignGrip=true;
        }
        if(a.job==Coil){
            grasp=right?Steer:Lead;
            V3 grip=right?V3{}:mm(329,-84,0);
            hand=out.prop*hold(grip,grasp,X,{0,right?.217f:.081f,1});
            pole={s*.69f,-.378f,-.8f};
            fixed=true;
        }
        if(a.job==CarryBale&&!right){
            wrist=point(out.chest,{.331f+.056f*C,-.071f+.061f*secondary,.142f-.166f*step});
            fingers={.28f+.35f*move,-.82f,.389f-.337f*step};
            pole={.69f,-.53f,-1};
        }
        if(a.job==CarryBale&&right){
            grasp=Clutch;
            hand=out.prop*hold(mm(-10,510,0),grasp,-Y,{.76f,0,-.81f});
            fixed=true;pole={-1,-.52f,.17f};
        }
        if(a.job==CarryJar||a.job==CarryBasket||a.job==CarryWater){
            grasp=a.job==CarryJar?Bar:Cradle;
            V3 grip=a.job==CarryJar?props::amphoraGrip:a.job==CarryWater?
                   props::hydriaGrip:props::basketGrip;
            grip.x*=s;
            V3 tangent=a.job==CarryJar?V3{-.13f*s,1,0}:Z*(-s);
            V3 approach=a.job==CarryJar?V3{-.42f*s,0,1}:V3{-.25f*s,-1,0};
            if(a.job==CarryWater)approach={-.02f*s,-1,0};
            hand=out.prop*hold(grip,grasp,tangent,approach,s);
            if(!right&&a.job==CarryJar)
                hand=out.prop*hold(grip,grasp,-tangent,approach);
            fixed=true;pole=grasp==Bar?V3{s*.63f,-1,-.57f}:V3{s*.82f,-.05f,.53f};
            if(grasp==Cradle){
                pole={s*.89f,-.046f,.391f};
                // Seat the palm in the handle, then roll forward along
                // its tangent to carry the load into the forearm.
                for(int n=0;n<3;n++){
                    V3 elbow=hinge(shoulder,hand.p,.311f,.251f,vector(out.chest,pole));
                    V3 fore=vector(inverse(out.prop),hand.p-elbow);
                    V3 reach=normalize(mix(approach,inPlane(fore,tangent),.673f));
                    hand=out.prop*hold(grip,grasp,tangent,reach,s);
                }
            }
        }
        if(a.job==Offer){
            grasp=Receive;
            hand=out.prop*translate({s*.045f,-.014f,-.076f})*rotZ(PI)*rotY(s*.11f);
            fixed=true;
        }
        if(a.job==Sale&&right){
            grasp=Cup;
            out.relax[j]=-.31f*test;out.fan[j]=.51f*test;
            V3 meet={-.135f,1.10f-.091f*test+.034f*(1-present),.665f-.26f*(1-present)-.156f*test};
            hand=translate(meet+V3{0,-.055f,-.068f})*rotZ(PI);
            fixed=true;
        }
        if(a.job==Inspect&&right){
            grasp=Pinch;
            out.relax[j]=fade(-S,.048f,.478f);
            V3 target={-.135f,1.10f+.157f*test+.127f*(1-present),.665f-.221f*test-.22f*(1-present)};
            float open=out.relax[j];
            float reply=fade(-S,.53f,.97f);
            target+=V3{-.084f*reply,.022f*open-.104f*reply,-.134f*reply};
            // The fruit rolls with the wrist as it comes closer to the eye.
            // Pivot about its centre. Treat the final radius as the combined
            // reach of forearm, palm and the measured offset of the fruit.
            pole={-.61f,-.89f,-.37f};
            V3 elbow=hinge(shoulder,target,.311f,.3357f,vector(out.chest,pole));
            V3 d=normalize(target-elbow);
            V3 tangent=normalize(d*.331f+inPlane(Y,d)*.056f);
            auto reach=axes(tangent,Y,target);
            float pivot=.082f+.907f*test+.63f*open;
            hand=axes(mix(Z,reach.z,pivot),mix(Y,reach.y,pivot),target)*translate(mm(0,56,-80));
            fixed=true;
        }
        if(a.exchange()&&!right){
            wrist=point(centre,{.24f,.032f+.035f*move,.161f});
            fingers={-.31f,-.78f,.35f};
            palm={.86f,-.06f,.34f};
        }
        if(a.job==Inspect&&!right){
            float reply=fade(-S,.264f,.933f);
            wrist=mix(wrist,point(out.chest,{.298f,.221f,.353f}),reply);
            fingers=mix(fingers,{-.238f,.446f,1},reply);
            palm=mix(palm,{.195f,-.66f,.432f},reply);
            pole={.91f,-1,-.57f};
            grasp=Receive;
        }
        if(leader){
            float height=.262f+.045f*sinf(w*2+h)+.067f*stance+.047f*style;
            height-=.104f*opening+.122f+.044f*(1-fade(beatDistance(frame,92),5,19));
            float spread=.253f+.141f*opening+.082f*delay;
            float apart=mix(spread,.0195f,clap);
            float ease=1-clap;
            V3 beat={.109f*delay,height,.396f+.039f*style};
            V3 arc={0,(.115f*style*s+.062f*delay)*opening-.124f,
                -.125f*opening-.037f*stance*s};
            float exchange=answer*opening*.54f;
            height-=exchange*.036f;
            beat.y=height-.023f*answer;
            arc+=V3{.066f*delay,.084f*s*stance,-.045f*s*style}*exchange;
            float tilt=.327f*style+.162f*secondary-.072f*opening+.21f*answer*landing;
            float roll=.243f*delay-.225f*opening+.217f*answer*support;
            auto align=rotY(tilt)*rotZ(roll);
            for(float side:{-1.f,1.f}){
                auto d=beat+align.x*(side*.0195f)-V3{.176f*side*a.weight,.365f,0};
                float reach=sqrtf(std::max(0.f,sq(.544f)-sq(d.x)-sq(d.y)));
                beat.z-=std::max(0.f,d.z-reach);
            }
            wrist=beat+arc*ease+align.x*(s*apart);
            fingers=vector(align,{s*.57f*ease,.69f+.44f*stance,.74f});
            palm=vector(align,{s,.31f*ease,.14f*ease});
            wrist=mix(wrist,{s*(.428f+.094f*j),.732f-.317f*j,.203f},cue);
            if(right){
                wrist+=V3{-.061f,-.117f,.025f}*sq(sq(sq(cue)));
                V3 arc=frame<72?V3{.139f,.069f,.237f}:V3{-.072f,-.041f,-.032f};
                wrist+=arc*sq(sinus(cue));
            }
            V3 rel=wrist-V3{.176f*s*a.weight,.365f,0};
            float scale=std::min(1.f,.548f/length(rel));
            wrist=shoulder+vector(out.chest,rel*scale);
            fingers=mix(fingers,{.134f*s,1,.225f},cue);grasp=Open;
            float elbow=answer*(.174f*landing+.29f*s*opening*delay+.131f*style);
            pole={s*(.71f+elbow),-1+elbow*1.27f,-.3f+.51f*exchange*stance};
            fingers+=V3{.21f*s*delay,.106f*stance,-.055f*style}*exchange*ease;
        }
        if(dance&&!leader){
            const auto& p=part[a.beat];
            float c=reply.centre;
            float tilt=p.angle*.387f+.168f*secondary;
            float roll=p.angle+.181f*reply.side;
            auto align=rotY(tilt)*rotZ(roll);
            // Bring the meeting plane within both reach circles. At the
            // strike the two palm normals are opposite and both sets of
            // fingers follow the same tangent in that plane.
            V3 beat=reply.contact;
            for(float sign:{-1.f,1.f}){
                V3 d=beat+align.x*(sign*.0195f)-V3{.176f*sign*a.weight,.365f,0};
                float reach=sqrtf(std::max(.021f,sq(.536f)-sq(d.x)-sq(d.y)));
                beat.z-=std::max(0.f,d.z-reach);
            }
            V3 set=beat+align.x*(s*.0195f);
            V3 pose=mix(reply.reach[j],set,c);
            V3 rel=pose-V3{.176f*s*a.weight,.365f,0};
            wrist=shoulder+vector(out.chest,rel*std::min(1.f,.546f/length(rel)));
            V3 amplitude=normalize(rel+V3{-.066f*s,.227f,.113f});
            fingers=normalize(mix(amplitude,vector(align,reply.up),c));
            palm=mix(V3{s,.196f*reply.open,-.273f},s*align.x,c);
            pole={s*(.742f+.317f*p.angle+.171f*reply.recoil),
                   -.78f-.19f*reply.prepare,-.43f+.404f*p.rock};
            grasp=Open;
            clap=c;
        }
        if(sit){
            float travel=.023f*move+.021f*style+.017f*s;
            wrist=point(centre,{s*(.112f+.011f*style),-.023f,.231f+travel});
            hand=axes({(.066f+.098f*h)*s,-.058f+.016f*move,1},{s*.134f,1,.012f},wrist);
            grasp=Lap;fixed=true;
            if(a.mark.p.y>30&&!right&&a.beat%3!=1){
                // A hand lifts from the cloth, opening as its neighbour
                // turns. Start and return to the same resting wrist.
                V3 reach={.164f+.097f*style,.227f+.159f*secondary,.348f+.058f*style};
                V3 up=normalize(V3{-.249f+.48f*S,.61f+.319f*secondary,.684f});
                V3 back=normalize(V3{.837f,-.39f,-.289f});
                auto raise=axes(mix(hand.z,up,respond),mix(hand.y,back,respond),
                     mix(wrist,point(centre,reach),respond));
                hand=raise;
            }
            if(a.beat%2&&right){
                wrist=point(centre,{-.109f,.212f+.062f*move,.302f});
                fingers={.77f,.47f+.52f*move,.73f};
                palm={-1,-.52f,.34f};grasp=Receive;
                fixed=false;
            }
        }
        if(!fixed)hand=axes(vector(out.chest,fingers),vector(out.chest,palm),wrist);
        V3 elbow=alignGrip?loadedElbow:hinge(shoulder,hand.p,.311f,.251f,vector(out.chest,pole));
        out.arm[j]=segment(shoulder,elbow,out.chest.z+out.chest.x*(s*.112f),.311f,a.weight);
        V3 fore=normalize(hand.p-elbow);
        if(!fixed&&!dance&&a.job!=Inspect&&dot(fore,hand.z)<.69f){
            V3 direction=normalize(hand.z+fore);
            hand=axes(direction,hand.y,wrist);
        }
        out.fore[j]=segment(elbow,hand.p,hand.y,.251f,1);
        if(dance){
            out.relax[j]=(.52f+.36f*style)*opening+.31f*(1-clap)*(1-cue);
            out.fan[j]=opening*(.67f+.26f*delay)+.25f*cue;
        }else if(grasp==Relax){
            out.relax[j]=-.09f+.19f*move+.084f*step*s;
        }else if(grasp==Receive&&!fixed){
            out.relax[j]=.21f+.29f*secondary;
            out.fan[j]=.54f-.32f*S;
        }else if(grasp==Receive&&a.job==Sale&&right){
            out.relax[j]=.66f*test;
        }else if(grasp==Lap){
            out.relax[j]=-.074f+.093f*move+.067f*h;
            out.fan[j]=-.27f-.12f*S+.94f*respond;
            out.relax[j]-=.233f*respond;
        }else if(grasp==Wave)out.relax[j]=.62f*(1-wave);
    }
    return out;
}

// A five-turn hemp coil on the right hand with one loose end checked
// by the left. The first tangent at each crown is along the grasp axis.
// One continuous centreline carries the three strands through both tails.
Mesh coiledLine(){
    Mesh line;
    std::vector<V3> path;
    auto knot=[&](V3 a,V3 b,V3 c,V3 d,int n){
        for(int i=0;i<n;i++)path.push_back(bezier(a,b,c,d,float(i)/n));
    };
    V3 start=mm(-145,-327,43);
    knot(start,mm(-117,-235,51),mm(-191,18,0),mm(0,18,0),109);
    for(int k=0;k<5;k++){
        float phi=k*1.25f;
        auto crown=[](float a){return mm(0,18*cosf(a),18*sinf(a));};
        V3 top=crown(phi);
        float bottom=-.414f+.014f*sinf(phi);
        V3 returnSide=mm(-147+13*cosf(phi),-175,29*sinf(phi));
        V3 away=mm(141-14*cosf(phi),-173,25*sinf(phi+.1f));
        V3 low={-.011f*cosf(phi),bottom,.028f*sinf(phi+.4f)};
        knot(top,top+X*.121f,away+Y*.104f,away,68);
        knot(away,away-Y*.119f,low+X*.119f,low,81);
        knot(low,low-X*.099f,returnSide-Y*.164f,returnSide,87);
        V3 next=k==4?mm(0,0,0):crown(phi+1.25f);
        knot(returnSide,returnSide+Y*.138f,next-X*.127f,next,68);
    }
    knot({},mm(147,0,0),mm(135,-84,0),mm(245,-84,0),72);
    knot(mm(245,-84,0),mm(312,-84,0),mm(359,-84,0),mm(402,-84,0),47);
    knot(mm(402,-84,0),mm(596,-84,0),mm(405,-371,14),mm(491,-528,11),155);
    path.push_back(mm(491,-528,11));
    std::array<std::vector<Knot>,3> rope;
    float lay=0;
    V3 u=Z;
    for(int i=0;i<int(path.size());i++){
        V3 d=normalize(path[std::min(i+1,int(path.size())-1)]-path[std::max(0,i-1)]);
        u=inPlane(u,d);
        V3 v=cross(d,u);
        if(i)lay+=length(path[i]-path[i-1])*TAU/.067f;
        for(int j=0;j<3;j++){
            float angle=lay+TAU*j/3;
            auto at=path[i]+(u*cosf(angle)+v*sinf(angle))*.0041f;
            rope[j].push_back({at,.0041f});
        }
    }
    for(int i=0;i<3;i++)tube(line,rope[i],ROPE,7,i?0xcfb181:0xca9f68);
    for(int start:{0,int(path.size())-1}){
        V3 z=normalize(path[start?start-7:7]-path[start]);
        V3 a=inPlane(X,z),b=cross(z,a);
        curve(line,106,ROPE,0xe6be7e,[&](float t){
            float turn=8*TAU*t;
            return Knot{path[start]+z*(.011f+.021f*t)+(a*cosf(turn)+b*sinf(turn))*.0081f,.00164f};
        },6);
    }
    return line;
}

// Three laid strands, separate centreline and whipping. The two palms
// stay on the same stations throughout the downward pull. The last 41 cm
// turn to the loose side and fall clear of the aft leg.
void lay(Mesh& m,const std::vector<V3>& path){
    std::array<std::vector<Knot>,3> cord;
    float lay=0;
    V3 u=Y;
    for(int i=0;i<int(path.size());i++){
        V3 d=normalize(path[std::min(i+1,int(path.size())-1)]-path[std::max(0,i-1)]);
        u=inPlane(u,d);
        V3 v=cross(d,u);
        if(i)lay+=length(path[i]-path[i-1])*TAU/.119f;
        for(int j=0;j<3;j++){
            float a=lay+TAU*j/3;
            cord[j].push_back({path[i]+(u*cosf(a)+v*sinf(a))*.0067f,.0074f});
        }
    }
    for(int j=0;j<3;j++)tube(m,cord[j],ROPE,8,j?0xbd9c71:0xd3b186);
}
Mesh liftingBars(){
    Mesh m;
    for(float end:{-1.f,1.f}){
        float z=end*.144f;
        constexpr float y=.492f;
        geo::post(m,{-.29f,y,z},{.29f,y,z},.024f,.025f,WOOD,24,.005f,0x94613f);
        for(float side:{-1.f,1.f}){
            float x=.137f*side;
            curve(m,126,ROPE,0x936642,[&](float t){
                float a=t*TAU*8;
                return Knot{{side*(.121f+.032f*t),y+.026f*cosf(a),z+.026f*sinf(a)},.0025f};
            },7);
            for(float cross:{-1.f,1.f}){
                // Turn round the existing transverse tie and back over
                // the stave. Lash both legs of the bight against slip.
                float left=x+side*cross*.009f;
                std::vector<Knot> p;
                for(int i=0;i<=32;i++){
                    float a=i*PI/32;
                    p.push_back({{left,y+.035f*sinf(a),z+.035f*cosf(a)},.0067f});
                }
                for(int i=0;i<=24;i++){
                    float a=i*PI/24;
                    p.push_back({{left-.013f*cosf(a),.299f-.012f*sinf(a),
                                  z-.035f*cosf(a)},.0067f});
                }
                p.push_back(p.front());
                tube(m,p,ROPE,9,0xa57b4e);
            }
            // Heel collars retain the outboard palm as the weight tips.
            curve(m,67,ROPE,0xcea674,[&](float t){
                float a=TAU*4*t;
                return Knot{{side*(.263f+.021f*t),y+.026f*cosf(a),z+.026f*sinf(a)},.0031f};
            },8);
        }
    }
    return m;
}
Mesh haulingPart(){
    Mesh m;
    std::vector<V3> points;
    for(int i=0;i<=300;i++)points.push_back(Z*(i*2.106f/300));
    lay(m,points);
    return m;
}
Mesh runningEnd(){
    Mesh m;
    std::vector<V3> points;
    for(int i=0;i<=57;i++)points.push_back(bezier(mm(0,0,2106),mm(0,0,2225),
                                              mm(-145,-141,2247),mm(-151,-345,2223),i/57.f));
    lay(m,points);
    V3 d=normalize(points.back()-points[50]),a=inPlane(X,d),b=cross(d,a);
    curve(m,106,ROPE,0x8c3a20,[&](float t){
        float turn=TAU*7*t;
        return Knot{points.back()-d*(.009f+.028f*t)+(a*cosf(turn)+b*sinf(turn))*.0138f,.0022f};
    },7);
    return m;
}
V3 pullAside(V3 y){return inPlane({.615f,-.21f,-.79f},y);}
Mesh hitch(V3 y){
    Mesh m;
    V3 x=pullAside(y),z=cross(y,x);
    std::vector<V3> points;
    for(int i=0;i<=156;i++){
        float t=i/156.f,angle=TAU*2.316f*t;
        points.push_back(x*(.066f*cosf(angle)-.066f)+z*(.066f*sinf(angle))+y*(.029f-.065f*t));
    }
    V3 p=points.back();
    for(int i=1;i<=31;i++)points.push_back(bezier(p,p-x*.095f,-x*.121f-y*.075f,-x*.066f-y*.103f,i/31.f));
    lay(m,points);
    curve(m,134,ROPE,0xbc9054,[&](float t){
        float a=t*TAU*8;
        return Knot{-x*.066f+y*(-.066f-.034f*t)+(x*cosf(a)+z*sinf(a))*.036f,.0027f};
    },7);
    return m;
}

// A ripe pomegranate offered for inspection above the bare board.
Mesh sampleFruit(){
    Mesh m;
    auto skin=carve(43,{{-43,11,12},{-39,22,24},{-26,35,34},{-9,42,40},
                  {10,41,40},{26,36,37},{36,26,26},{39,12,13},{37,7,7}},
              [](V3 p,float a){return p*(1+.028f*sinf(5*a+.43f));},3);
    skin.dress(m,RIND,[](int i,int j){
        float u=TAU*i/43;
        return tone(0xb74e39,.90f+.071f*cosf(3*u+.16f*j)+.061f*sinf(u-.14f*j));
    },.0019f);
    // The small stem scar, pressed in at the base. A fluted calyx dries
    // into six folded crowns around the throat at the other end.
    shape(m,24,{{-43,10,10},{-42,12,12},{-40,11,11}},RIND,0x91462f);
    shape(m,24,{{-43.8f,2,2},{-43,4,4},{-40,4,4}},RIND,0x54261d);
    shape(m,24,{{34,9,9},{38,8,8},{40,6,6},{41,4,4}},RIND,0x76301d);
    Net star(66,14);
    for(int i=0;i<star.cols;i++)for(int j=0;j<star.rows;j++){
        float a=TAU*i/star.cols,t=j/float(star.rows-1);
        float bud=sq(.5f+.5f*cosf(6*a));
        float h=36+t*(9.f+6.f*bud+cosf(2*a)-1.5f*sinf(5*a));
        float r=7.4f+.67f*sinf(a*6)+2.7f*t*t+1.6f*bud*t;
        star(i,j)=mm(r*sinf(a),h,r*cosf(a));
    }
    star.dress(m,RIND,[](int,int j){return j<8?0x9c4621:0x75391c;},.00066f);
    return m;
}
// The whipping sits over the join in the handler's lead, with a rolled
// lip, leather collar and two waxed turns. Its origin is the join itself.
Mesh stop(){
    Mesh m;
    shape(m,32,{{-14,9,9},{-13,11,11},{-11,12,12},{-7,12,12},{-4,13,13},
        {-2,14.8f,14.8f},{1,15,15},{4,13,13},{7,12,12},{11,12,12},
        {13,11,11},{14,9,9}},LEATHER,0x985c32,2,rotZ(-PI*.5f));
    for(float s:{-1.f,1.f})curve(m,49,ROPE,0xd39760,[&](float t){
        float v=TAU*2*t;
        return Knot{mm(s*(6.9f+4.6f*t),12*cosf(v),12*sinf(v)),.00116f};
    },7);
    return m;
}
// Charcoal rake. The wood sleeve swells at the heel. Its burnt iron
// ferrule grips a tapering shank, ending in a small raking curl.
Mesh rake(){
    Mesh m;
    shape(m,23,{{-95,5,5},{-93,14,14},{-89,19,19},{-80,18,18},{-71,15,15},
        {-42,14,14},{0,14,14},{59,14,14},{103,15,15},{134,14,14},{137,11,11}},
        WOOD,0x9d754d,2,rotX(PI*.5f));
    shape(m,18,{{111,15,15},{114,16,16},{132,16,16},{143,13,13},{146,9,9},
        {494,8,8},{631,7,7},{654,7,7}},IRON,0x66534b,2,rotX(PI*.5f));
    draw(m,mm(0,0,651),mm(0,0,701),mm(0,-13,706),mm(0,-47,677),
         .007f,.004f,IRON,0x715039,12);
    return m;
}
constexpr Tint linens[]={0xffe6bb,0xf8eddb,0xeae6cd,0xfff1dc,0xe3c895,0xdfbf8b,0xe2daaf,
    0x25456c,0x71271d,0x8d4532,0xbc6a28,0x313946,0x84815e,0x743d34,0x315051};
constexpr Tint cloaks[]={0x62251c,0x293955,0x92602e,0xe6b375,0xe1c99e,0x48645b};
struct Troupe {
    World& w;
    props::Kit vessels;
    std::map<int,MeshId> parts;
    std::map<Name,int> numbers;
    std::map<Name,float> reach;
    struct Sight {V3 head,hand[2];};
    std::array<std::array<Sight,144>,12> chorusScreen{};
    struct Track { Name role; V3 start; std::vector<V3> chest; };
    std::vector<Track> tracks;
    bool audit=std::getenv("POLIS_LIFE_CONTACTS")!=nullptr;
    int count=0;
    size_t triangles,instances=0;
    float maxPlant=0,maxGrip=0,maxLoad=0,maxArm=0,minFace=100;
    float clapGap=0,clapOverlap=0,groundRadius=0,wheelClear=100;
    int closeFrame=-1,inFrame=-1;
    float inView=100,clear=100,marketClear=100,handClear=100;
    std::string near,where,longest;
    explicit Troupe(World& world):w(world),vessels(world.s),triangles(w.s.tris.size()){}
    template<class F> MeshId mesh(int index,F make){
        auto i=parts.find(index);
        if(i!=parts.end())return i->second;
        auto id=w.s.addMesh("life",make());
        return parts[index]=id;
    }
    Actor castAt(Anchor spot,Job job,Name label,Costume style,int id){
        Actor a;
        Rng roll(seed+uint64_t(id+1701)*281);
        a.mark=spot;a.job=job;a.label=label;
        bool female=(style==Peplos||(style==Long&&roll.chance(.61f)))&&job!=Chorus;
        a.person=female?14+roll.index(10):roll.index(14);
        a.height=roll.range(female?.884f:.947f,female?.991f:1.055f);
        a.weight=roll.range(female?.83f:.921f,female?.907f:1.081f);
        a.cloth={style,int(roll.index(5))};
        float tan=roll.range(.55f,1.f);
        a.skin=tint(V3{1,roll.range(.76f,1),roll.range(.71f,.993f)}*tan);
        a.fabric=linens[roll.chance(.62f)?roll.index(7):7+roll.index(8)];
        a.fabric=tone(a.fabric,roll.range(.73f,1));
        a.drape=cloaks[roll.index(6)];
        a.phase=TAU*roll.unit();a.period=roll.range(3.32f,7.91f);
        a.pace=roll.range(1.69f,1.98f);
        a.attitude=roll.range(-1,1);a.turn=roll.range(-.212f,.202f);
        if(job==Helm||job==Handle||a.exchange()||job==Sit)a.height=1;
        if(a.exchange()){a.period=4.8f;a.phase=0;}
        if(a.group()){a.period=4.8f;a.phase=0;}
        return a;
    }
    // A closed path with rounded corners. Each station is the centreline
    // between heel plants. Repeat a walk only after completing both turns.
    void circuit(Actor& a,float distance,float radius,float beats=0){
        int straight=std::max(3,int(roundf(distance/((a.cloth.floor()?.403f:.497f)*a.height))));
        int curve=std::max(5,int(roundf(PI*radius/(.396f*a.height))));
        auto station=[&](float x,float z,float yaw){
            a.ways.push_back({V3{x,0,z}/a.height,yaw});
        };
        for(int i=0;i<straight;i++)station(0,distance*i/straight,0);
        for(int i=0;i<curve;i++){
            float angle=PI*i/curve;
            station(radius*(1-cosf(angle)),distance+radius*sinf(angle),angle);
        }
        for(int i=0;i<straight;i++)station(2*radius,distance*(1-i/float(straight)),PI);
        for(int i=0;i<curve;i++){
            float angle=PI*(1.f+i/float(curve));
            station(radius*(1-cosf(angle)),radius*sinf(angle),angle);
        }
        a.period=a.steps()/(beats>0?beats:a.pace);
    }
    Actor walkOn(V3 from,V3 to,float width,Job j,Name name,Costume style,int seedID){
        V3 d=to-from;
        auto a=castAt({"lane",from,atan2f(d.x,d.z)},j,name,style,seedID);
        circuit(a,length(d),width);
        return a;
    }
    void checkMotion(const Actor& a,const std::vector<Body>& poses){
        float elbowGap=2,kneeGap=2,waistGap=2;
        float wrist=1,delta=1;
        for(int i=0;i<a.samples();i++){
            const auto& b=poses[i];
            bool striking=west(a.beat)?(i==27||i==54||(i==0&&a.beat!=0)):(i==72||i==99||i==126);
            if(a.group())for(auto sole:b.feet)if(sole.p.y<.002f)
                for(float x:{-.054f,.054f})for(float z:{-.066f,.19f}){
                    V3 q=point(sole,{x,0,z});
                    groundRadius=std::max(groundRadius,sqrtf(sq(q.x)+sq(q.z))*a.height);
                }
            if(a.group()&&striking){
                auto centre=[](Affine h){return point(h,mm(0,-19.5f,46));};
                V3 d=centre(b.hand[0])-centre(b.hand[1]);
                clapGap=std::max(clapGap,length(d));
                clapOverlap=std::max(clapOverlap,-dot(d,b.hand[0].y));
            }
            for(int j:{0,1}){
                float lengthArm=length(b.arm[j].y)*.311f+length(b.fore[j].y)*.251f;
                if(audit&&((a.job==Tend&&!j)||a.job==Haul||(a.job==Inspect&&!j)
                        ||(a.job==CarryBasket&&a.mark.tag=="person")||(a.job==Helm&&(!j||a.label=="life.helmsman"))||a.relay()||a.job==CarryWater
                        ||a.job==CarryJar||(a.job==Handle&&!j))){
                    auto& prev=poses[(i+a.samples()-1)%a.samples()];
                    V3 dir=b.hand[j].z;
                    if(b.grasp[j]==Cradle)dir=normalize(dir+b.hand[j].x*(j?-.827f:.827f));
                    wrist=std::min(wrist,dot(normalize(b.fore[j].y),dir));
                    delta=std::min(delta,dot(prev.hand[j].z,b.hand[j].z));
                }
                reach[a.label]=std::max(reach[a.label],lengthArm);
                if(lengthArm>maxArm){longest=a.label;maxArm=lengthArm;}
                if(a.label=="life.helmsman"){
                    V3 g=a.grip+a.axis*(j?.061f:-.063f);
                    maxGrip=std::max(maxGrip,length(point(b.hand[j],centre(Steer))-g));
                }else if((a.job==Handle||a.job==Helm)&&!j)
                    maxGrip=std::max(maxGrip,length(point(b.hand[j],centre(b.grasp[j]))-a.grip));
                if(a.relay()){
                    V3 g=point(b.prop,barPoint(float(2*j-1)));
                    float gap=length(point(b.hand[j],centre(Steer))-g);
                    if(!b.relax[j])maxLoad=std::max(maxLoad,gap);
                    auto clearance=[&](V3 q){
                        return length(maxv(absv(point(inverse(b.prop),q)-Y*.157f)-V3{.29f,.161f,.21f},V3{}));
                    };
                    for(int k=0;k<=20;k++){
                        float p=k*.05f;
                        elbowGap=std::min(elbowGap,clearance(mix(b.fore[j].p,b.hand[j].p,p))-(.062f-.023f*p));
                        kneeGap=std::min(kneeGap,clearance(mix(b.thigh[j].p,b.calf[j].p,p))-.085f);
                        waistGap=std::min(waistGap,clearance(point(b.chest,{0,p*.37f,0}))-.16f);
                    }
                    if(audit&&a.phase==0&&i%7==0&&!j){
                        V3 wrist=b.hand[j].p;
                        std::cerr<<"Relay "<<a.label<<" "<<i<<" gap "<<gap<<" wrist "
                              <<wrist.y<<" elbow "<<b.fore[j].p.y<<" pelvis "<<b.waist.p.y
                              <<" bale "<<b.prop.p.y<<" "<<b.prop.p.z<<" reach "<<lengthArm<<'\n';
                    }
                }
                if(a.job==Haul||a.job==Tend){
                    if(a.job==Haul||!j){
                        V3 grip=point(b.prop,Z*(a.job==Tend?0.f:b.line[j]));
                        if(audit&&a.job==Haul&&i%3==0){
                            V3 wrist=b.hand[j].p,elbow=b.fore[j].p;
                            std::cerr<<"Pull "<<i*4<<" "<<j<<" reach "<<lengthArm
                                     <<" wrist "<<wrist.y<<" elbow "<<elbow.y
                                     <<" grip "<<b.line[j]<<"\n";
                        }
                        maxLoad=std::max(maxLoad,length(point(b.hand[j],centre(Bar))-grip));
                    }
                }
                if(a.job==CarryBasket||a.job==CarryWater||a.job==CarryJar||a.job==Coil||
                        (a.job==CarryBale&&!j)){
                    V3 grip=a.job==CarryBasket?props::basketGrip:a.job==CarryWater?props::hydriaGrip:
                        a.job==CarryJar?props::amphoraGrip:a.job==Coil?(j?mm(329,-84,0):V3{}):mm(-10,510,0);
                    if(a.job!=Coil&&a.job!=CarryBale&&!j)grip.x*=-1;
                    V3 grasped=point(b.hand[j],centre(b.grasp[j],float(2*j-1)));
                    maxLoad=std::max(maxLoad,length(grasped-point(b.prop,grip)));
                }
                if(a.gait()&&(i%12)!=11&&i/12%2==j)
                    maxPlant=std::max(maxPlant,length(b.feet[j].p-poses[i+1].feet[j].p));
            }
        }
        if(audit){
            if(a.job==Tend){
                float radius=0,low=2,high=0;
                for(auto& body:poses){
                    V3 tip=point(a.frame()*body.prop,mm(0,-47,677))-V3{95.8f,1.5f,138.5f};
                    radius=std::max(radius,sqrtf(sq(tip.x)+sq(tip.z)));
                    low=std::min(low,tip.y); high=std::max(high,tip.y);
                }
                std::cerr<<"Forge curl radius "<<radius<<", height "<<low<<" to "<<high<<" m\n";
            }
            if(a.relay())std::cerr<<"Bound "<<a.label<<" forearm "<<elbowGap<<" thigh "<<kneeGap<<" waist "<<waistGap<<'\n';
            if(wrist<1)std::cerr<<"Wrist "<<a.label<<" minimum cosine "<<wrist<<", between keys "<<delta<<'\n';
            Track track{a.label,a.mark.p,{}};
            for(int f=0;f<FILM_FRAMES;f++){
                auto camera=sampleFilm(f);
                V3 eye=camera.eye;
                float seconds=f/float(FILM_FPS);
                float alpha=seconds/a.period+a.phase/TAU;
                float u=(alpha-floorf(alpha))*a.samples();
                int at=int(u)%a.samples(),next=(at+1)%a.samples();
                float weight=u-floorf(u);
                auto m=a.mark.carrier;
                float wave=sinf(TAU*m.hz*seconds+m.phase);
                Affine frame=a.frame();
                if(m.angle!=0)frame=translate(m.pivot)*rotate(m.axis,m.angle*wave)*translate(-m.pivot)*frame;
                frame.p+=m.velocity*seconds+m.amplitude*wave;
                auto lerp=[&](Affine Body::*pose,V3 v){
                    return point(frame,mix(point(poses[at].*pose,v),point(poses[next].*pose,v),weight));
                };
                track.chest.push_back(lerp(&Body::chest,{0,.21f,0}));
                V3 q=lerp(&Body::head,{0,.094f,.062f});
                float d=length(eye-q);
                if(d<minFace){near=a.label;minFace=d;closeFrame=f;}
                float slope=tanf(.5f*camera.vfov*PI/180);
                if(a.mark.tag=="crossing"||a.mark.tag=="stallside"){
                    marketClear=std::min(marketClear,d);
                    for(int j:{0,1}){
                        auto tip=mix(point(poses[at].hand[j],Z*.177f),point(poses[next].hand[j],Z*.177f),weight);
                        handClear=std::min(handClear,length(eye-point(frame,tip)));
                        auto sole=mix(poses[at].feet[j].p,poses[next].feet[j].p,weight);
                        for(V3 p:{point(frame,tip),point(frame,sole),q,track.chest.back()}){
                            V3 q=p;
                            q.x=clamp(p.x,-7.77f,-3.06f);
                            q.z=clamp(p.z,73.12f,75.40f);
                            wheelClear=std::min(wheelClear,length(p-q));
                        }
                    }
                }
                if((a.group()&&f>=720&&f<864)||(a.job==Greeting&&f==719)){
                    V3 z=normalize(camera.target-eye),x=normalize(cross(z,Y)),y=cross(x,z);
                    auto project=[&](V3 p){
                        p-=eye;
                        float s=.5f/dot(p,z)/slope;
                        return V3{.5f+s*dot(p,x)*.5625f,.5f-s*dot(p,y),s};
                    };
                    Sight stock;auto& sample=f==719?stock:chorusScreen[a.beat][f%144];
                    sample.head=project(q);
                    for(int j:{0,1}){
                        V3 digit=mix(point(poses[at].hand[j],Z*.12f),
                                     point(poses[next].hand[j],Z*.12f),weight);
                        sample.hand[j]=project(point(frame,digit));
                    }
                    if(f==719||f==720||f==846||f==863){
                        auto print=[](V3 p){std::cerr<<" "<<p.x<<","<<p.y;};
                        std::cerr<<"Screen "<<f<<" "<<a.beat;
                        print(sample.head);print(sample.hand[0]);print(sample.hand[1]);
                        print(project(lerp(&Body::chest,{0,.14f,0})));
                        std::cerr<<'\n';
                    }
                }
                if(d<inView&&dot(normalize(q-eye),normalize(camera.target-eye))>
                        1.f/sqrtf(1+4.18f*slope*slope)){
                    inView=d;where=a.label;inFrame=f;
                }
            }
            for(auto& other:tracks){
                float d=10000;
                for(int f=0;f<FILM_FRAMES;f++)d=std::min(d,length2(track.chest[f]-other.chest[f]));
                clear=std::min(clear,sqrtf(d));
                if(d<.57f*.57f)
                    std::cerr<<"Traffic "<<track.role<<" "<<track.start.x<<" "<<track.start.z<<" / "
                        <<other.role<<" "<<other.start.x<<" "<<other.start.z<<" at "<<sqrtf(d)<<" m\n";
            }
            tracks.push_back(std::move(track));
        }
    }
    void add(const Actor& a){
        int n=a.samples();
        Affine frame=a.frame();
        Motion support=a.mark.carrier;
        auto inv=inverse(frame);
        support.pivot=point(inv,support.pivot);
        support.axis=normalize(vector(inv,support.axis));
        std::vector<Body> poses(n);
        for(int i=0;i<n;i++)poses[i]=sample(a,i/float(n));
        checkMotion(a,poses);
        ++count;
        auto countBefore=instances;
        uint32_t id=0;
        auto animate=[&](uint32_t first,int count,auto move){
            std::vector<Affine> pose(n);
            for(int i=0;i<n;i++)pose[i]=move(poses[i]);
            for(int j=0;j<count;j++)
                w.s.animate(first+j,pose,1.f/a.period,a.phase);
        };
        auto part=[&](MeshId mid,Tint tint,auto move){
            id=w.s.place(mid,frame,INHERIT,tint,support,a.label);
            animate(id,1,move);
            ++instances;
        };
        CutPlan plan=a.cloth;
        float width=a.weight;
        auto shirtScale=scale({a.female()?width/.902f:width,1,.985f+.20f*(width-1)});
        int design=plan.style*10+plan.variant;
        part(mesh(20+a.person,[&]{return head({a.person});}),a.skin,
               [](const Body& b){return b.head;});
        part(mesh(70+a.female(),[&]{return torso(a.female());}),a.skin,
               [&](const Body& b){return b.chest*shirtScale;});
        part(mesh(100+design,[&]{return coat(plan);}),a.fabric,
               [&](const Body& b){return b.chest*shirtScale;});
        if(plan.fold()||plan.style==Mantle)
            part(mesh(((a.job==Greeting||(a.group()&&!a.beat))?1000:200)+design,[&]{
                return plan.fold()?overlap(plan):cloak(plan,a.job==Greeting||(a.group()&&!a.beat));}),
               a.drape,[&](const Body& b){return b.chest*shirtScale;});
        part(mesh(300+design+(a.group()&&!plan.floor()?600:0),[&]{return skirt(plan,a.group()&&!plan.floor());}),a.fabric,
               [](const Body& b){return b.skirt;});
        part(mesh(400+plan.variant,[&]{return belt(plan.variant);}),plan.variant%3?0x82624d:a.drape,
               [&](const Body& b){return b.waist*scale({std::max(1.f,width),1,1.021f});});
        for(int j:{0,1}){
            int side=2*j-1;
            part(mesh(500+j,[&]{return sandal(side);}),a.skin,[&](const Body& b){return b.feet[j];});
            if(!plan.floor()&&plan.style!=Seated)
                part(mesh(502+j,[&]{return anatomy(Thigh,side);}),a.skin,[&](const Body& b){return b.thigh[j];});
            if(plan.floor()||plan.style==Seated)
                part(mesh(510+j,[&]{return anatomy(WalkingCalf,side);}),a.skin,[&](const Body& b){return b.calf[j];});
            else part(mesh(504+j,[&]{return anatomy(Calf,side);}),a.skin,[&](const Body& b){return b.calf[j];});
            part(mesh(506+j,[&]{return anatomy(Arm,side);}),a.skin,[&](const Body& b){return b.arm[j];});
            part(mesh(508+j,[&]{return anatomy(Fore,side);}),a.skin,[&](const Body& b){return b.fore[j];});
            auto grasp=poses[0].grasp[j];
            part(mesh(520+2*grasp+j,[&]{return palm(side,grasp);}),a.skin,
                 [&](const Body& b){return b.hand[j];});
            for(int digit=0;digit<5;digit++){
                V3 root=fingerRoot(side,grasp,digit);
                auto proximal=[&](const Body& b){
                    float curl=b.relax[j],spread=b.fan[j];
                    float bend=(.246f+digit*.049f)*curl;
                    float abduct=spread*(1.32f-digit)*(-side*.063f);
                    if(grasp==Pinch){
                        bend=-curl*(.594f-.041f*digit);
                        abduct=curl*(1.66f-digit)*(-side*.058f);
                    }
                    if(digit==4){
                        bend=grasp==Pinch?-.62f*curl:curl*.159f;
                        abduct=-side*(grasp==Pinch?.253f*curl:.127f*spread);
                    }
                    if(a.relay()){
                        bend=digit==4?.621f*curl:-(.562f+.043f*digit)*curl;
                        if(digit==4)abduct=-side*.408f*curl;
                    }
                    return b.hand[j]*translate(root)*rotY(abduct)*rotX(bend);
                };
                int code=600+grasp*20+j*10+digit;
                if(a.relay())code=1200+j*10+digit;
                part(mesh(code,[&]{return phalanges(side,grasp,digit,false,a.relay());}),a.skin,proximal);
                if((grasp==Pinch||a.relay())&&digit<4){
                    V3 p=a.relay()?releaseJoint(side,digit):pinchPivot(side,digit);
                    part(mesh(code+5,[&]{return phalanges(side,grasp,digit,true,a.relay());}),a.skin,
                         [&](const Body& b){
                            float angle=a.relay()?1.107f-.045f*digit:.823f-.059f*digit;
                            return proximal(b)*translate(p)*rotX(-b.relax[j]*angle)*translate(-p);
                         });
                }
            }
        }
        if(a.job==Pass){
            part(mesh(558,liftingBars),WHITE,[](const Body& b){return b.prop;});
            vessels.place(Item::Bale,frame,a.label,a.person,support);
            animate(id+1,1,[](const Body& b){return b.prop;});
            ++instances;
        }
        if(a.job==Tend)part(mesh(552,rake),WHITE,[](const Body& b){return b.prop;});
        if(a.job==Handle){
            w.s.place(mesh(553,stop),frame*translate(a.grip-a.axis*.075f),INHERIT,WHITE,support,a.label);
            ++instances;
        }
        if(a.job==Coil)part(mesh(551,coiledLine),WHITE,[](const Body& b){return b.prop;});
        if(a.job==Haul){
            part(mesh(557,runningEnd),WHITE,[](const Body& b){return b.tail;});
            part(mesh(555,haulingPart),WHITE,[](const Body& b){return b.prop;});
            w.s.place(mesh(556,[&]{return hitch(a.axis);}),frame*translate(a.grip),INHERIT,WHITE,support,a.label);
            ++instances;
        }
        if(a.job==Sale)part(mesh(550,sampleFruit),WHITE,[](const Body& b){return b.prop;});
        if(a.burden()){
            Item item=a.job==CarryJar?Item::Amphora:a.job==CarryBale?Item::Sack:
                      a.job==CarryWater?Item::Hydria:a.job==Offer?Item::Bowl:Item::Basket;
            if(item==Item::Basket&&(a.beat==42||a.mark.tag=="porter"))item=Item::Pomegranates;
            vessels.place(item,frame,a.label,a.person,support);
            int sub=item==Item::Amphora?2:1;
            animate(id+1,sub,[](const Body& b){return b.prop;});
            instances+=sub;
            if(item==Item::Pomegranates){
                // Preserve the individually seated fruit transforms inside
                // the moving basket. Conjugate its lift into each local frame.
                for(uint32_t k=id+2;k<w.s.placementCount();k++){
                    Affine local=inv*inverse(w.s.placementInstance(k).inv);
                    Affine undo=inverse(local);
                    animate(k,1,[&](const Body& b){return undo*b.prop*local;});
                    ++instances;
                }
            }
        }
        numbers[a.label]++;
        if(audit){
            V3 p=a.mark.p;
            std::cerr<<"life "<<a.label<<' '<<a.mark.tag<<" "<<p.x<<" "<<p.y<<" "<<p.z<<" "
                     <<a.mark.yaw<<" h "<<a.height<<" n "<<instances-countBefore
                     <<" cast "<<a.person<<" t "<<a.phase/TAU*a.period<<" / "<<a.period<<'\n';
        }
    }
    void totals(){
        if(audit){
            for(auto [label,n]:numbers)std::cerr<<label<<' '<<n<<" reach "<<reach[label]<<'\n';
            if(chorusScreen[0][0].head.x>0)for(int i=0;i<12;i++){
                float worst=100;int other=-1,at=-1;
                for(int j=0;j<12;j++)for(int f=0;f<144;f++){
                    V3 q=chorusScreen[j][f].head;
                    for(auto p:chorusScreen[i][f].hand){
                        float gap=sqrtf(sq((p.x-q.x)*16/9)+sq(p.y-q.y))-.119f*q.z-.065f*p.z;
                        if(gap<worst){worst=gap;other=j;at=f;}
                    }
                }
                std::cerr<<"Sight "<<i<<" hand / "<<other<<" face, clearance "
                         <<worst<<" of height at "<<720+at<<'\n';
            }
            std::cerr<<"Claps: centre mismatch "<<clapGap<<" m, projected overlap "
                     <<clapOverlap<<" m\n";
            std::cerr<<"Stance corners "<<groundRadius<<" m from mark, cart reserve "<<wheelClear<<" m\n";
            std::cerr<<"Market reserve: closest party or stallside head "<<marketClear
                <<" m, closest extended fingertip target "<<handClear<<" m\n";
            std::cerr<<"Life check: maximum planted sole displacement "<<maxPlant
                <<" m, grip error "<<maxGrip<<" m, load grip "<<maxLoad<<" m, longest arm "<<maxArm
                <<" m ("<<longest<<"), closest people "<<clear<<" m, closest visible "<<inView<<" m in "
                <<where<<" at "<<inFrame<<", nearest face "<<minFace<<" m in "<<near<<" at frame "<<closeFrame<<'\n';
        }
        std::cerr<<"Life: "<<count<<" people, "<<w.s.tris.size()-triangles
                 <<" unique triangles, "<<instances<<" placements.\n";
    }
    void harbour();
    void market();
    void theatre();
    void sacred();
    void lanes();
    void crews();
    void leading();
    void show(Name subject,V3 eye,V3 aim,float fov,int lighting=1){
        w.view("life-"+std::string(subject),eye,aim,fov,lighting);
    }
    void views(Name subject,const Actor& a,V3 detail,V3 joint,V3 side,V3 front={.7f,1.5f,3.6f},
               V3 oblique={-2.7f,1.7f,-2.4f},float h=.886f,float fov=35,float faceFov=0){
        auto camera=[&](std::string suffix,V3 e,V3 p,float degrees){
            auto f=a.frame();
            show(std::string(subject)+suffix,point(f,e),point(f,p),degrees);
        };
        camera("-face",front,{0,h,0},faceFov>0?faceFov:fov);
        camera("-oblique",oblique,{0,h,0},fov);
        camera("-join",joint+side,joint,32);
        camera("-detail",detail+side*.59f,detail,26);
    }
};

void Troupe::crews(){
    auto track=[&](std::string name,V3 velocity,float time,std::string suffix){
        auto camera=*w.s.findCamera("life-"+name);
        camera.eye+=velocity*time;
        camera.target+=velocity*time;
        camera.velocity=camera.targetVelocity=velocity;
        w.s.addCamera("life-"+name+suffix,camera);
    };
    int helm=0,sail=0,deck=0,rudder=0;
    for(size_t i=0;i<w.anchors.size();i++){
        auto at=w.anchors[i];
        if(at.tag=="crew-galley"){
            bool steering=helm++==0;
            Actor a=castAt(at,steering?Helm:Watch,steering?"life.helm":"life.lookout",
                           steering?Exomis:Chiton,112+helm);
            a.skin=0xbc9e85;a.fabric=steering?0xf7e3bf:0xc68d64;
            a.axis=vector(rotY(-at.yaw),-Z);
            a.grip=vector(rotY(-at.yaw),{.41f,.89f,.26f});
            add(a);
            if(steering)views("helm",a,a.grip,{.004f,.082f,0},{.54f,.39f,.75f},
                              {-1.72f,1.65f,3.03f},{2.69f,1.74f,-1.61f},.91f,39);
            else views("lookout",a,{.127f,1.342f,.057f},{.11f,.074f,.028f},{.24f,.53f,.798f},
                       {-2.83f,1.69f,2.16f},{-1.66f,2.06f,-2.79f},.912f,38);
            if(steering){
                show("helm-palm",point(a.frame(),a.grip+V3{-.242f,-.307f,.329f}),point(a.frame(),a.grip),29);
                track("helm-detail",at.carrier.velocity,.6f,"-stroke");
                track("helm-face",at.carrier.velocity,.6f,"-stroke");
                track("helm-face",at.carrier.velocity,2.8f,"-lean");
                track("helm-detail",at.carrier.velocity,2.8f,"-lean");
            }
        }else if(at.tag=="crew-rudder"&&i+1<w.anchors.size()&&w.anchors[i+1].tag=="crew-grip"){
            const auto& handle=w.anchors[i+1];
            auto a=castAt(at,Helm,"life.helmsman",Exomis,160+rudder);
            a.grip=point(inverse(a.frame()),handle.p);
            a.axis=rotY(handle.yaw-at.yaw).z;
            if(a.axis.x<0)a.axis=-a.axis;
            a.fabric=0xfff8eb;
            a.cloth={Chiton,0};a.weight=1.064f;a.skin=0xebceab;
            add(a);
            if(!rudder++){
                views("helmsman",a,a.grip,{0,.085f,0},{-.992f,.34f,.251f},
                      {-1.703f,1.557f,.197f},{.33f,1.518f,-1.889f},.929f,63);
                auto steering=[&](Name n,V3 offset,float fov){
                    V3 g=point(a.frame(),a.grip);
                    show(n,g+vector(a.frame(),offset),g,fov);
                };
                steering("helmsman-below",{.091f,-.13f,.109f},73);
                steering("helmsman-hand",{.311f,-.193f,-.044f},38);
                steering("helmsman-both",{.086f,.346f,.472f},34);
                steering("helmsman-low",{-.053f,-.146f,.145f},59);
                steering("helmsman-tip",{.212f,-.054f,.111f},46);
                steering("helmsman-stern",{1.883f,.21f,.137f},57);
                steering("helmsman-quarter",{2.031f,.923f,-.778f},53);
                show("helmsman-palm",point(a.frame(),a.grip+V3{-.184f,-.111f,-.232f}),point(a.frame(),a.grip),38);
                show("helmsman-nail",point(a.frame(),a.grip+V3{.048f,.219f,.269f}),point(a.frame(),a.grip),39);
                for(auto s:{"helmsman-face","helmsman-detail","helmsman-both","helmsman-low","helmsman-stern"}){
                    track(s,at.carrier.velocity,1.59236f,"-port");
                    track(s,at.carrier.velocity,4.77707f,"-starboard");
                }
            }
        }else if(at.tag=="crew-inbound"){
            float heading=atan2f(at.carrier.velocity.x,at.carrier.velocity.z);
            float rel=remainderf(at.yaw-heading,TAU);
            bool rear=rel>.201f,mid=rel<-.39f;
            auto a=castAt(at,mid?Coil:rear?Listen:Signal,"life.deckhand",mid?Exomis:Chiton,190+sail);
            a.fabric=mid?0x985735:0xe9dcbc;
            a.turn=mid?-.21f:.17f;
            if(mid&&sail<2){
                V3 bunch=sample(a,a.phase/TAU).prop.p;
                views("deckhand",a,bunch,{.073f,.106f,0},
                    {-.59f,.31f,.75f},{-1.37f,1.81f,2.83f},{2.55f,2.29f,-1.63f},.93f,41);
                show("deckhand-tail",point(a.frame(),bunch+V3{.298f,.206f,.532f}),
                                     point(a.frame(),bunch+V3{.312f,-.123f,0}),37);
            }
            if(mid&&sail<2)for(auto s:{"deckhand-join","deckhand-face"}){
                track(s,at.carrier.velocity,1.59236f,"-port");
                track(s,at.carrier.velocity,4.77707f,"-starboard");
            }
            ++sail;
            add(a);
        }else if(at.tag=="person"&&at.carrier.angle!=0){
            auto a=castAt(at,deck?Coil:Haul,"life.deckhand",deck?Chiton:Exomis,234+deck);
            a.fabric=deck?0x7c2c22:0xd8ba87;a.turn=-.31f;
            a.period=4.8f;
            if(!deck){
                // Ring under the aftermost lower block on the port side.
                // Resolve in this actor's axes before inheriting the hull roll.
                float t=-.582f,k=t*t,m=k*k;
                V3 bitt={-(.087f*.86f+(2.88f-.087f*.86f)*(1-.44f*k-.56f*m)*.968f)+.103f,
                       1.845f+.31f*k+(.82f-.12f*t)*m*m+.243f,9.50f*t};
                V3 d=normalize(V3{-.123f,14.23f,0}-bitt);
                a.axis=vector(rotY(1.26f),d);
                V3 ring=vector(rotY(1.26f),bitt+d*(1.12f-.196f)-V3{.138f,1.38f,-4.55f});
                a.grip=ring+pullAside(a.axis)*.066f;
                a.phase=0;a.height=1;
                V3 g=a.grip+sample(a,0).prop.z*1.75f;
                views("haul",a,g,a.grip,{.58f,.17f,.32f},{2.63f,1.77f,2.91f},
                    {-2.19f,1.53f,1.05f},.925f,48,34);
                auto extra=[&](Name n,V3 p,V3 e,float f){show(n,point(a.frame(),e),point(a.frame(),p),f);};
                extra("haul-wide",a.grip*.47f+Y*.24f,{1.974f,1.476f,2.574f},42);
                extra("haul-turn",a.grip,a.grip+V3{-.212f,.156f,-.46f},34);
                extra("haul-bend",a.grip,a.grip+V3{.329f,-.166f,-.139f},36);
                extra("haul-shoulder",a.grip*.46f+Y*.31f,{-2.345f,2.1f,-1.184f},46);
                extra("haul-quarter",a.grip*.355f+Y*.51f,{-2.53f,1.673f,.273f},42);
                extra("haul-hands",g+mm(96,-170,-90),{.653f,1.357f,1.14f},38);
                extra("haul-tail",g+mm(231,-383,-324),g+mm(99,-291,869),36);
                extra("haul-fall",g+mm(203,-273,-278),g+mm(-596,-327,862),36);
                extra("haul-control",g+mm(48,-156,-145),g+mm(-651,-21,622),36);
                extra("haul-press",g+mm(129,-144,-165),g+mm(814,-231,281),32);
                extra("haul-brace",{.091f,.923f,.128f},{2.68f,1.362f,-.721f},43);
                extra("haul-sole",{0,.197f,-.015f},{.64f,.46f,1.24f},34);
                extra("haul-load",a.grip+sample(a,.5f).prop.z*2.016f,{.756f,1.19f,.64f},23);
                if(audit)std::cerr<<"Haul grip "<<a.grip.x<<" "<<a.grip.y<<" "<<a.grip.z<<"\n";
            }
            add(a);
            if(!deck++)show("deckhand-unload",{124,3.92f,170.02f},at.p+Y*.98f,29);
        }
    }
}

void Troupe::harbour(){
    int berth=0,quay=0,sailor=0;
    for(auto at:w.anchors){
        if(at.tag=="porter"&&at.p.z>165){
            // Unloading the bent quay. Offset the carrier's circuit enough
            // to miss the gangway, keep his neighbour on the cargo side.
            if(!berth){
                auto a=walkOn({124.47f,1.5f,167.63f},{121.78f,1.5f,167.63f},.415f,
                       CarryBale,"life.porter",Chiton,610);
                a.phase=0;a.period=9.6f;
                a.fabric=0xdfdbbc;a.skin=0xc9a484;a.height=1.026f;
                a.attitude=-.73f;
                add(a);
                V3 support=point(sample(a,0).prop,mm(-10,510,0));
                auto f=a.frame();
                show("porter-weight",point(f,{1.39f,1.572f,2.711f}),point(f,{0,.977f,.105f}),42);
                show("porter-cord",point(f,support+V3{-.262f,.32f,.235f}),point(f,support),39);
                show("porter-shoulder",point(f,{-.826f,1.263f,1.375f}),point(f,{-.178f,1.379f,.036f}),40);
                views("porter",a,support,support,
                    {-.69f,.412f,-.179f},{-2.91f,1.5f,2.32f},{-2.27f,1.54f,-2.84f},.906f,38);
                show("porter-sole",{125.33f,1.84f,166.47f},{124.47f,1.61f,167.72f},28);
                show("porter-passage",{129.64f,3.26f,169.65f},{121,2.44f,167.62f},24);
            }else if(berth==1){
                auto a=castAt(at,CarryJar,"life.amphora",Exomis,635);
                a.fabric=0xf9dba5;a.skin=0xb9957b;a.height=.991f;
                a.phase=.21f;a.attitude=.49f;a.turn=.04f;
                add(a);
                V3 handle=point(sample(a,a.phase/TAU).prop,props::amphoraGrip);
                show("amphora-palm",point(a.frame(),handle+V3{.32f,-.21f,.123f}),point(a.frame(),handle),35);
                show("amphora-nails",point(a.frame(),handle+V3{.304f,.187f,-.281f}),point(a.frame(),handle),31);
                views("amphora",a,{.135f,1.196f,.442f},{0,1.148f,.456f},{.74f,.34f,.71f},
                      {1.99f,1.77f,2.89f},{2.96f,1.96f,-1.71f},.89f,39);
            }else{
                auto a=castAt(at,CarryBasket,"life.basket",Chiton,650);
                a.fabric=0x234b78;a.skin=0xb87e61;
                a.phase=0;a.period=4.8f;a.turn=.01f;
                add(a);
                Body pose=sample(a,0);
                V3 g=point(pose.prop,props::basketGrip);
                show("basket-palm",point(a.frame(),g+V3{.31f,-.194f,.295f}),point(a.frame(),g),32);
                show("basket-far",point(a.frame(),g+V3{.263f,-.23f,-.39f}),point(a.frame(),g),34);
                show("basket-offer",point(a.frame(),{1.276f,1.26f,1.97f}),point(a.frame(),{0,.953f,.238f}),32);
                views("basket",a,point(pose.prop,props::basketGrip),pose.prop.p+Y*.26f,
                       {.76f,.53f,.43f},{1.2f,1.39f,3.51f},{-2.83f,1.33f,-1.18f},.77f,41);
            }
            ++berth;
        }else if(at.tag=="porter"){
            int k=quay++;
            Job jobs[]={CarryBale,CarryJar,Talk,CarryBasket,Listen,CarryBale,CarryJar,Talk};
            auto a=castAt(at,jobs[k%8],k%8==0||k%8==5?"life.porter":
                k%8==1||k%8==6?"life.amphora":k%8==3?"life.basket":"life.neighbours",
                k%3?Exomis:Chiton,690+k);
            add(a);
        }else if(at.tag=="person"&&at.p.y==1.50f&&fabsf(at.p.z-148.27f)<.01f){
            int k=sailor++;
            auto a=castAt(at,k%3==1?Watch:Talk,k%3==1?"life.lookout":"life.neighbours",
                          k%3?Chiton:Exomis,724+k);
            add(a);
            if(k%3!=1){
                at.p+=rotY(at.yaw).z*1.27f;at.yaw+=PI+.119f;
                add(castAt(at,Listen,"life.neighbours",k%2?Chiton:Mantle,772+k));
            }
        }
    }
    if(!berth)return;
    Actor smith=castAt({"hearth",{96.66f,1.50f,139.21f},-2.05f},Tend,"life.attendant",Exomis,746);
    smith.height=1;smith.phase=0;smith.period=4.8f;smith.fabric=0x8c4d30;smith.skin=0xbf906c;
    smith.person=5;
    auto fire=sample(smith,0);
    views("attendant",smith,fire.prop.p,point(fire.prop,Z*.64f),{-.358f,.317f,.759f},
          {-2.88f,1.81f,1.69f},{1.24f,2.17f,-2.46f},.881f,39);
    show("attendant-iron",point(smith.frame(),fire.prop.p+V3{.38f,.312f,.312f}),point(smith.frame(),fire.prop.p),31);
    auto pulled=sample(smith,.5f);
    show("attendant-palm",point(smith.frame(),fire.prop.p+V3{.513f,-.195f,.19f}),point(smith.frame(),fire.prop.p),24);
    show("attendant-draw",point(smith.frame(),pulled.prop.p+V3{-.652f,.046f,.296f}),point(smith.frame(),pulled.prop.p),24);
    show("attendant-side",{96.77f,2.899f,141.98f},{96.23f,2.24f,138.84f},34);
    add(smith);
    auto loose=walkOn({116.58f,1.5f,167.75f},{119.42f,1.5f,167.75f},.43f,
                       CarryBale,"life.porter",Exomis,747);
    loose.phase=1.993f;loose.fabric=0xb57831;
    add(loose);
    for(int i=0;i<3;i++)for(int j:{0,1}){
        float yaw=i==0?-1.41f:1.24f;
        V3 base[]={{33.98f,1.5f,148.09f},{-53.f,1.5f,148.39f},{15.82f,1.5f,148.19f}};
        V3 p=base[i]+rotY(yaw).z*(1.137f*j);
        auto a=castAt({"quaylight",p,yaw+j*(PI-.162f)},j?Talk:Listen,
                 "life.neighbours",i%2==j?Chiton:Exomis,751+2*i+j);
        a.fabric=i==j?0xd2afa1:0xead790;
        add(a);
    }
    show("neighbours-lamps",{34.75f,3.57f,154.17f},{33.49f,2.42f,148.27f},23,8);
    // The gangs waiting for the next cargo are broken into small
    // conversations facing the men on the steps or the incoming ships.
    struct Party {float x,z,yaw;Job load;};
    constexpr Party landings[]={
        {-40.26f,148.19f,1.576f,CarryBale},{-27.17f,148.265f,1.288f,CarryJar},
        {-21.06f,148.57f,1.937f,CarryBasket},{-13.788f,147.89f,1.29f,Signal},
        {-7.28f,147.728f,1.613f,Coil},{-3.32f,148.779f,2.177f,CarryBale},
        {4.18f,148.125f,1.234f,CarryJar},{9.76f,148.42f,1.787f,CarryBasket},
        {18.51f,147.94f,1.649f,Watch},{28.3f,148.46f,2.13f,CarryBale},
        {39.07f,148.17f,1.384f,Coil},{48.52f,148.331f,1.81f,CarryBasket}
    };
    for(int n=0;n<int(std::size(landings));n++){
        auto site=landings[n];
        V3 start{site.x,1.5f,site.z};
        if(n==2||n==5||n==9){
            for(int j=0;j<2;j++){
                float face=n==5?1.725f:n==9?1.342f:1.88f;
                auto p=start+rotY(face).z*(2*halfSpan*j);
                auto a=castAt({"transfer",p,face+j*PI},j?Take:Pass,
                             j?"life.receiver":"life.giver",j?Exomis:Chiton,3180+2*n+j);
                a.height=1;a.period=196.f/30;a.phase=(n==2?-.34f:n==9?.141f:0.f);
                a.fabric=j?0xffffea:n==2?0x793025:n==5?0x24475e:0xa43c23;
                a.skin=j?0xe4bf95:0xc5947a;
                a.weight=j?1.072f:.949f;
                add(a);
                if(!j&&n==5){
                    V3 bar=point(sample(a,0).prop,barPoint(-1));
                    views("giver",a,bar,{0,.1f,0},{-.389f,.266f,.335f},
                          {-3.003f,1.387f,.835f},{2.726f,1.703f,1.59f},.946f,43);
                    auto f=a.frame();
                    auto hold=[&](Name n,V3 p,V3 o,float fov,int light=1){
                        show(n,point(f,p+o),point(f,p),fov,light);
                    };
                    V3 cargo{0,1.113f,halfSpan};
                    hold("relay-load",cargo,{-1.62f,.245f,.104f},36);
                    hold("relay-under",cargo,{-1.316f,-.357f,-.489f},38);
                    hold("relay-above",cargo,{.611f,1.043f,.047f},49);
                    hold("relay-full",{0,.88f,halfSpan},{-3.17f,.083f,-.686f},41);
                    hold("relay-dusk",{0,.88f,halfSpan},{-4.17f,.237f,.219f},36,8);
                    hold("relay-brace",{0,.211f,halfSpan},{-2.38f,.116f,.33f},32);
                    hold("relay-reverse",{0,.85f,halfSpan},{3.156f,.534f,.587f},41);
                }
                if(j&&n==5){
                    V3 bar=point(sample(a,0).prop,barPoint(1));
                    views("receiver",a,bar,bar,{.431f,.115f,.247f},
                          {2.37f,1.61f,.381f},{-2.767f,1.292f,1.078f},.866f,48);
                }
                if(!j&&n==9){
                    show("relay-east",{30.11f,2.909f,154.87f},{29.21f,2.56f,148.45f},29,8);
                }
            }
            continue;
        }
        for(int j=0;j<2;j++){
            Job job=j?Talk:site.load;
            Name label=job==CarryBasket?"life.basket":job==CarryBale?"life.porter":
                       job==CarryJar?"life.amphora":job==Coil?"life.deckhand":"life.neighbours";
            auto p=start+rotY(site.yaw).z*(1.281f*j);
            float face=site.yaw+(j?PI-.19f:.173f);
            if(job==Signal||job==Watch)face=.435f;
            auto a=castAt({"landing",p,face},job,label,j?n%2?Chiton:Mantle:n%3?Exomis:Chiton,3180+2*n+j);
            if(!j)a.fabric=n%3==1?0xe7cc8a:n%3?0xe3c0a3:0xfedfb3;
            if(j){
                a.beat=50+n%2;a.mark.tag="stallside";
                a.turn=.042f;a.phase=TAU*(n*.292f+.114f);
            }
            if(!j&&n==2)a.phase=.14f;
            if(!j&&n==4)a.period=4.8f;
            add(a);
        }
    }
    // The clear central passage spans the apron and continues
    // under the open leaves. Keep both circuits inside the returns.
    for(int k=0;k<2;k++){
        float x=k?-9.61f:-11.81f;
        auto a=walkOn({x,1.5f,136.514f},{x,1.5f,146.62f},.532f,
             k?CarryBale:CarryBasket,k?"life.porter":"life.basket",k?Exomis:Chiton,3220+k);
        a.fabric=k?0xa4442b:0xe6d1ab;
        a.period=k?29.4f:34.1f;
        a.phase=k?3.125f:1.177f;
        a.attitude=-.172f;
        add(a);
        auto escort=a;
        escort.job=Stride;escort.label="life.walkers";escort.person=k?4:11;
        escort.cloth={k?Chiton:Exomis,2+k};
        escort.fabric=k?0xdec692:0x467577;
        escort.phase+=.98f*PI;
        escort.turn=k?.23f:-.072f;
        add(escort);
    }
    show("shore-handover",{-17.75f,4.324f,154.844f},{-20.32f,2.393f,148.47f},32);
    show("shore-bales",{-3.6f,3.6f,153.766f},{-2.612f,2.395f,148.92f},32);
    show("shore-line",{-6.18f,3.153f,152.76f},{-6.786f,2.335f,148.64f},34);
    show("shore-east",{31.68f,4.79f,162.66f},{14.117f,2.38f,148.42f},24,8);
    show("shore-west",{-32.18f,4.621f,162.24f},{-19.642f,2.43f,148.67f},26);
    show("shore-steps",{-10.676f,6.323f,160.5f},{-10.075f,3.5f,139.63f},34);
    show("shore-queue",{-6.575f,4.066f,146.271f},{-10.22f,2.514f,140.728f},36);
    show("shore-market",{-9.735f,7.814f,174.648f},{-12.59f,3.54f,143.452f},34,8);
    // A free strip down the inner apron, then a handful walking each mole.
    int index=0;
    for(auto& p:w.paths)if(p.tag=="quay"&&p.width>=2.56f){
        for(size_t i=1;i<p.points.size();i++){
            V3 a=p.points[i-1],b=p.points[i];
            float l=length(b-a);
            if(l<26)continue;
            V3 dir=normalize(b-a),x=cross(Y,dir);
            int n=int(l/(p.width>3?36.f:14.f));
            for(int k=0;k<n;k++){
                V3 offset=x*(p.width<3?.12f:-.51f);
                V3 from=mix(a,b,(k+.17f)/n)+offset;
                V3 to=mix(a,b,(k+.74f)/n)+offset;
                if(std::abs(from.x+10)<4||std::abs(to.x+10)<4)continue;
                if(std::min(std::abs(from.x-55.f),std::abs(to.x-55.f))<13&&from.z>220)continue;
                if(from.z>220&&from.x>0&&std::min(from.x,to.x)<75)continue;
                auto opt=walkOn(from,to,.46f,Stride,"life.walkers",index%2?Chiton:Exomis,813+index);
                add(opt);
                if(p.width<3&&k%2==0){opt.phase+=PI;opt.fabric=0xa6845d;add(opt);}
                ++index;
            }
        }
    }
}
void Troupe::leading(){
    for(size_t i=0;i+1<w.anchors.size();i++){
        auto& spot=w.anchors[i];
        auto& grip=w.anchors[i+1];
        if(spot.tag!="handler"||grip.tag!="handler-grip")continue;
        bool stair=spot.p.x>90;
        auto a=castAt(spot,Handle,"life.handler",stair?Chiton:Exomis,stair?910:912);
        a.grip=point(inverse(a.frame()),grip.p);
        a.axis=rotY(grip.yaw-spot.yaw).z;
        if(a.axis.x<0)a.axis=-a.axis;
        a.fabric=stair?0xe7d6ae:0xe8ba89;a.skin=0xb98463;
        a.attitude=-.36f;
        add(a);
        if(!stair){
            show("lead-purchase",point(a.frame(),a.grip+V3{-.082f,-.291f,.321f}),point(a.frame(),a.grip),29);
            show("lead-heel",point(a.frame(),a.grip+V3{.074f,.244f,.371f}),point(a.frame(),a.grip),29);
        }
        if(stair)views("handler",a,a.grip,a.grip,{.236f,.433f,.58f},
            {.88f,1.52f,3.77f},{.75f,1.87f,-3.71f},.90f,35);
        else views("lead",a,a.grip,a.grip,{-.651f,.313f,.438f},
            {.90f,1.64f,4.54f},{-3.91f,2.29f,-2.31f},.90f,32);
    }
}
void Troupe::theatre(){
    int rehearsal=0,seats=0,stage=0;
    for(auto at:w.anchors){
        V3 p=at.p;
        if(at.tag=="chorus"){
            int i=rehearsal++;
            if(i){
                constexpr float face[]={0,.478f,.711f,-.25f,-.574f,
                    -1.733f,-2.134f,-1.416f,-.924f,-.785f,-2.24f,-1.441f};
                at.yaw=face[i];
            }
            Actor a=castAt(at,Chorus,i?"life.chorus":"life.leader",i%3?Long:Mantle,1000+i);
            a.beat=i;
            constexpr int hair[]={4,13,6,5,9,12,1,6,4,11,2,9};
            a.person=hair[i];
            if(i){
                constexpr Costume dress[]={Mantle,Long,Chiton,Mantle,Exomis,Chiton,Mantle,
                    Chiton,Long,Long,Exomis,Mantle};
                constexpr float heights[]={1,1.056f,.946f,.993f,.911f,1.017f,.972f,
                    .936f,1.059f,.96f,.966f,1.061f};
                constexpr float build[]={1,1.052f,.94f,1.06f,.896f,1.f,.925f,
                    .985f,1.072f,.944f,.958f,1.058f};
                a.cloth={dress[i],i%5};
                a.height=heights[i];a.weight=build[i];
            }
            constexpr Tint wear[]={0xa3351d,0xfceacb,0x997e5c,0xffefcb,0x427476,0xb87929,
                0x87523b,0xf8dab0,0xe8cc9a,0xb4926e,0x486d73,0xe5d5ae};
            a.fabric=wear[i];
            a.drape=!i?0xa12919:i==6?0x784938:i==11?0xba8c47:0x594638;
            a.turn=.09f;
            if(!i){
                a.height=1.055f;a.weight=1.019f;a.person=4;
                views("leader",a,{.118f,1.213f,.124f},{0,.091f,.02f},
                   {.214f,.39f,.89f},point(inverse(a.frame()),{-129.77f,35.63f,-44.47f}),
                   {1.14f,1.28f,-2.42f},1.01f,53,77);
                show("chorus-pair",{-138,37.53f,-51.1f},{-127,34.95f,-45},29);
                show("chorus-answer",{-121.89f,36.69f,-50.49f},{-122.5f,34.97f,-44.77f},34);
                show("chorus-cluster",{-127.72f,36.553f,-50.385f},{-122.62f,34.85f,-44.637f},29);
                show("chorus-lobes",{-128.6f,42.93f,-53.12f},{-126.384f,34.82f,-44.82f},44);
                show("chorus-near",{-128.68f,36.259f,-43.534f},{-124.847f,34.93f,-44.644f},33);
                show("chorus-far",{-124.836f,36.244f,-45.74f},{-121.266f,34.928f,-43.726f},39);
                show("chorus-reply",{-131.4f,36.57f,-49.71f},{-130.69f,34.92f,-44.41f},36);
                show("chorus-angle",{-126.14f,35.79f,-47.87f},{-128.52f,34.91f,-43.78f},33);
                show("chorus-lift",{-123.895f,35.329f,-48.566f},{-124.839f,34.432f,-44.893f},31);
                show("chorus-ground",{-126.16f,34.472f,-46.261f},{-124.814f,34.39f,-45.014f},32);
                show("chorus-heel",{-124.827f,34.412f,-46.709f},{-124.784f,34.412f,-45.012f},29);
                show("chorus-plant",{-126.517f,34.318f,-44.553f},{-124.779f,34.302f,-45.023f},25);
                show("chorus-step",{-122.77f,35.282f,-48.47f},{-121.57f,34.943f,-43.64f},34);
                show("chorus-feet",{-121.3f,34.72f,-46.63f},{-121.93f,34.31f,-44.12f},24);
                show("arc-left",{-133.35f,37.34f,-52.35f},{-131,34.84f,-46.43f},36);
                show("arc-right",{-125.66f,38.51f,-50.39f},{-123.3f,34.83f,-44.39f},41);
                show("arc-wide",{-127.67f,46.35f,-34.1f},{-126.69f,34.34f,-45.51f},33);
                show("rank-west",{-137.5f,38.72f,-58.12f},{-143.0f,40.2f,-61.76f},31);
            }else if(i==7){
                auto f=a.frame();
                show("arc-shift",point(f,{-.55f,1.23f,2.97f}),point(f,{0,.88f,0}),38);
                show("arc-toe",point(f,{-.376f,.421f,1.432f}),point(f,{0,.198f,.083f}),21);
                show("arc-foot",point(f,{1.138f,.326f,-.493f}),point(f,{0,.198f,.083f}),32);
                V3 q=point(sample(a,72.f/144.f).hand[0],{0,-.0195f,.046f});
                show("arc-cup",point(f,q+V3{.403f,.253f,.548f}),point(f,q),29);
                show("arc-strike",point(f,q+V3{-.15f,.734f,.25f}),point(f,q),25);
            }else if(i==3){
                Body b=sample(a,0);
                auto f=a.frame();
                auto clap=sample(a,27.f/144.f);
                V3 pivot=point(clap.hand[0],{0,-.0195f,.042f});
                show("chorus-strike",point(f,pivot+V3{-.48f,.179f,.546f}),point(f,pivot),26);
                show("chorus-rest",point(f,{-.57f,1.634f,1.174f}),point(f,{-.089f,1.153f,.348f}),35);
                views("chorus",a,point(b.hand[0],{0,0,.079f}),{0,.105f,.026f},
                     {.662f,.234f,.684f},point(inverse(a.frame()),{-129.58f,35.70f,-46.2f}),
                     {.411f,1.73f,-3.42f},.927f,42,53);
            }
            add(a);
        }else if(at.tag=="seat"&&p.y>30){
            int index=seats++;
            auto a=castAt(at,Sit,"life.spectator",Seated,1051+index);
            a.turn=.23f-.111f*index;a.beat=index;
            a.weight=.98f;
            if(!index){a.phase=0;a.period=4.8f;}
            if(index==1){a.phase=1.2f;a.period=4.8f;}
            constexpr int patrons[]={5,12,1,8,3};
            a.person=patrons[index%5];
            if(index==0)views("spectator",a,{.1f,.158f,.39f},{.083f,.053f,.103f},
                {-.79f,.33f,.51f},{.09f,.944f,2.92f},{-2.32f,1.06f,-.78f},.352f,37);
            add(a);
        }else if(at.tag=="person"&&p.y==35&&p.x<-110&&p.z>-36&&p.z<-30){
            auto a=castAt(at,stage?Talk:Listen,"life.neighbours",stage?Long:Mantle,1081+stage);
            a.turn=stage?.027f:-.1f;
            if(stage)show("chorus-stage",p+V3{1.24f,1.39f,-4.21f},p+Y*.91f,34);
            ++stage;
            add(a);
        }
    }
    if(!seats)return;
    // A few latecomers beyond the five lower spectators. Sample the
    // local dressed stone twice, under the sitter and under each sole.
    constexpr V3 centre={-127,34,-45};
    std::vector<uint32_t> stone;
    for(uint32_t id=0;id<w.s.placementCount();id++)if(w.s.label(id)=="theatre.benches"
            &&length(w.s.placementPose(id).p-centre)<.001f)
        stone.push_back(w.s.placementInstance(id).root);
    auto bed=[&](V3 p){
        float h=0;
        auto trace=[&](auto& trace,uint32_t id)->void{
            auto& n=w.s.blas[id];
            if(n.hi.y<=h||p.x<n.lo.x||p.x>n.hi.x||p.z<n.lo.z||p.z>n.hi.z)return;
            if(!n.count){trace(trace,n.first);trace(trace,n.first+1);return;}
            for(uint32_t k=0;k<n.count;k++){
                auto& t=w.s.tris[n.first+k];
                float det=t.e1.x*t.e2.z-t.e1.z*t.e2.x;
                if(fabsf(det)<1e-8f)continue;
                V3 d=p-t.a;
                float a=(d.x*t.e2.z-d.z*t.e2.x)/det,b=(t.e1.x*d.z-t.e1.z*d.x)/det;
                if(a>=0&&b>=0&&a+b<=1)h=std::max(h,t.a.y+t.e1.y*a+t.e2.y*b);
            }
        };
        for(auto root:stone)trace(trace,root);
        return h;
    };
    constexpr int rows[]={10,10,15,9,13,14,11,7,7,8,12,13,13,15,7,7};
    constexpr float angles[]={.244f,.285f,.607f,.996f,-.784f,-.775f,.761f,-.33f,-.373f,-.404f,-.666f,.873f,.932f,-.143f,.698f,.737f};
    for(int i=0;i<int(std::size(rows));i++){
        float t=angles[i],v=saturate(1-sq(t/.657f));
        float r=13.707f+rows[i]*.75f;
        V3 p={r*sinf(t),0,r*(.057f*v*v*v-cosf(t))};
        p.y=bed(p);
        if(p.y<1)continue;
        auto a=castAt({"seat",p+centre,atan2f(-p.x,-p.z)},Sit,"life.spectator",Seated,1093+i);
        a.beat=i+5;a.turn=i?.128f*sinf(7*i):.434f;
        auto body=sample(a,0);
        for(int j:{0,1})a.footBed[j]=bed(point(rotY(a.mark.yaw),body.feet[j].p)+p)-p.y;
        if(audit)std::cerr<<"Audience "<<i<<" "<<p.y<<" "<<a.footBed[0]<<" "<<a.footBed[1]<<"\n";
        add(a);
    }
    show("spectator-turn",{-134.74f,38.393f,-58.295f},{-133.68f,37.926f,-63.219f},31);
    show("spectator-ranks",{-126,38,-49},{-119,39,-64},43);
}
void Troupe::market(){
    int pair=0,room=0,benches=0,deal=0;
    bool seen=false;
    for(auto at:w.anchors){
        V3 p=at.p;
        if(at.tag=="vendor"||at.tag=="buyer"){
            bool seller=at.tag=="vendor";
            bool trading=deal==2||deal==6||deal==9;
            Job role=trading?(seller?Sale:Inspect):(seller?Talk:Listen);
            Name group=trading?(seller?"life.seller":"life.buyer"):"life.neighbours";
            auto a=castAt(at,role,group,seller?(deal%3==0?Exomis:Chiton):
                        deal%2?Long:Peplos,1400+deal*2+seller);
            if(trading){
                a.phase=deal==6?0:deal==2?1.868f:4.586f;
                a.attitude=seller?.13f:-.31f;
            }
            if(deal==6){
                a.fabric=seller?0xd9ae78:0xc39c5a;
                a.drape=seller?0xe5c882:0x485a68;
                V3 fruit={-13.88f,16.10f,32.845f};
                if(seller){
                    show("seller-face",{-15.75f,16.38f,34.96f},{-14,15.92f,32.62f},36);
                    show("seller-oblique",{-12.18f,16.79f,34.44f},{-13.81f,16.01f,32.5f},44);
                    show("seller-join",fruit+V3{-.742f,.35f,.392f},fruit,29);
                    show("seller-detail",fruit+V3{.373f,.088f,.143f},fruit-Y*.037f,31);
                }else{
                    show("buyer-face",{-12.34f,16.25f,30.67f},{-14,15.93f,33.37f},38);
                    show("buyer-oblique",{-15.81f,16.51f,32.66f},{-14,15.99f,32.93f},57);
                    show("buyer-join",fruit+V3{.87f,.39f,-.34f},fruit,29);
                    show("buyer-test",fruit+V3{1.461f,.318f,-.018f},fruit+V3{0,.076f,.011f},42);
                    show("buyer-withdraw",fruit+V3{1.083f,.306f,.129f},fruit+V3{-.04f,.073f,.189f},38);
                    show("buyer-under",fruit+V3{-.472f,.089f,.351f},fruit+Y*.165f+Z*.221f,28);
                    show("buyer-pad",fruit+V3{.393f,.091f,.312f},fruit+Y*.157f+Z*.221f,29);
                    show("buyer-lift",fruit+V3{.573f,.34f,-.224f},fruit+Y*.174f+Z*.216f,27);
                    show("buyer-return",fruit+V3{.492f,.285f,-.263f},fruit+Y*.144f+Z*.081f,31);
                    show("buyer-release",fruit+V3{.521f,.275f,-.307f},fruit+Y*.192f+Z*.251f,25);
                    show("buyer-detail",fruit+V3{-.34f,.14f,-.104f},fruit+Y*.033f,33);
                }
            }
            add(a);
            if(!seller)++deal;
        }
        if(at.tag=="seat"&&p.y<17&&p.y>15&&p.z>15&&p.z<70){
            if(benches++%3==1)add(castAt(at,Sit,"life.spectator",Seated,1660+benches));
        }
        if(at.tag!="person"||p.z<14||p.z>82||p.x<-60||p.x>34||p.y<14.997f||p.y>16.3f)continue;
        seen=true;
        if(std::abs(p.y-15)<.001f){
            int i=pair++;
            auto a=castAt(at,i%2?Listen:Talk,"life.neighbours",
                     i%3==1?Mantle:i%4==2?Peplos:Long,1200+i);
            if(i<2){
                a.person=i?2:11;a.weight=i?.989f:1.057f;
                a.turn=i?.059f:-.069f;
                a.fabric=i?0xb57744:0xe2cd9d;
                a.drape=0x7e281f;a.phase=i?3.97f:1.01f;a.period=4.8f;
                if(i){
                    V3 c={-15.07f,15,56.62f};
                    show("neighbours-face",c+V3{1.127f,1.41f,3.74f},c+Y*.94f,31);
                    show("neighbours-oblique",c+V3{-1.458f,1.76f,-2.72f},c+Y*.91f,38);
                    show("neighbours-join",c+V3{.37f,.469f,1.06f},p+Y*.121f,29);
                    show("neighbours-detail",c+V3{.36f,1.371f,.642f},p+Y*1.097f,28);
                }
            }
            add(a);
        }else if(std::abs(p.y-15.342f)<.003f&&p.x<-28&&p.z>70){
            if(p.x>-34){
                auto a=castAt(at,CarryWater,"life.water",Peplos,1247);
                a.fabric=0xdabf8f;a.drape=0x486469;a.turn=-.259f;
                add(a);
                show("water-spring",{-32.f,16.83f,74.95f},at.p+Y*.889f,39);
            }else add(castAt(at,Listen,"life.neighbours",Long,1246));
        }else{
            auto a=castAt(at,room%3?Talk:Listen,"life.neighbours",
                    room%5?Long:Mantle,1270+room);
            ++room;
            if(room%5!=4)add(a);
        }
    }
    if(!seen)return;
    // A greeting travels through the nearest three walkers at the cut.
    // At 24 s the nearest mantle passes in front of the stalls, its
    // raised hand continuing to the chorus leader on the next frame.
    for(int i=0;i<5;i++){
        bool near=i<3,signal=i==1;
        float x0=near?-18.3f:-12.8f;
        float x1=near?-5.7f:-2.2f;
        constexpr float x[]={-14.14f,-12,-10.31f,-9.05f,-6.96f};
        constexpr float z[]={66.88f,67.f,66.64f,63.34f,63.864f};
        constexpr Tint wear[]={0x275165,0xb33419,0xeace92,0xb77843,0xe9d8ac};
        constexpr Costume cuts[]={Chiton,Mantle,Peplos,Long,Exomis};
        Job role=signal?Greeting:i==2?CarryBasket:Stride;
        auto a=castAt({"crossing",{x0,15,z[i]},PI*.5f},role,"life.walkers",cuts[i],1321+i);
        a.beat=40+i;
        a.height=signal?1.064f:i==2?.932f:i==3?.905f:.964f;
        float radius=near?.906f:.781f;
        circuit(a,x1-x0,radius);
        int straight=int(roundf((x1-x0)/((a.cloth.floor()?.403f:.497f)*a.height)));
        // Splay the party along the road, drawing the carriers back
        // together as they round each bend.
        constexpr float drift[]={1.008f,-.687f,.268f,.878f,.316f};
        for(auto& k:a.ways){
            float f=saturate(k.p.z*a.height/(x1-x0));
            k.p.x+=drift[i]*sq(sinus(f))/a.height;
            k.yaw+=atanf(drift[i]*PI*sinf(TAU*f)/(x1-x0));
        }
        constexpr float cadence[]={41.84f,41.6f,41.76f,35.25f,34.91f};
        a.period=cadence[i];
        a.phase=TAU*((.5f+straight*(x[i]-x0)/(x1-x0))/a.steps()-24/a.period);
        a.fabric=wear[i];a.drape=signal?0xa12919:i?0x9c6747:0x427282;
        a.turn=signal?.12f:i%2?-.31f:.298f;
        add(a);
    }
    show("walkers-welcome",{-11.148f,16.593f,73.063f},{-11.785f,15.947f,66.44f},32);
    show("walkers-greeting",{-12.58f,16.627f,72.87f},{-12.06f,15.911f,67},26);
    show("walkers-answer",{-11.88f,17.17f,61.28f},{-12.02f,15.849f,67},34);
    show("walkers-company",{-11.69f,17.21f,74.45f},{-10.49f,15.86f,66.17f},32);
    // Nearby observers face each other across the two stalls' outer
    // approaches. Neither group enters the aisle or its camera reserve.
    constexpr V3 pairs[]={{-14.11f,15,69.43f},{-7.01f,15,68.72f},
         {-38.15f,15,46.41f},{-38.22f,15,55.04f},{-30.74f,15,34.12f}};
    for(int i=0;i<5;i++)for(int j:{0,1}){
        float yaw=i==0?1.39f:i==1?-1.185f:i%2?-.87f:1.127f;
        V3 p=pairs[i]+rotY(yaw).z*(j*1.145f);
        auto a=castAt({"stallside",p,yaw+j*(PI-.211f)},j?Talk:Listen,
                 "life.neighbours",i%2==j?Chiton:i%2?Mantle:Peplos,2900+2*i+j);
        if(i<2){
            a.beat=48+2*i+j;
            a.phase=(j?1.13f:4.193f)-1.49f*i;
            a.period=4.8f;
            a.turn=j?.031f:-.13f;
        }
        if(i==0){a.fabric=j?0xe6b45b:0x965132;a.drape=0x883326;}
        if(i==1){a.fabric=j?0x584e32:0xc4976e;a.drape=0xd2ba71;}
        add(a);
    }
    show("shade-west",{-13.351f,16.582f,72.849f},{-13.51f,15.913f,69.51f},37);
    show("shade-east",{-8.86f,16.54f,72.113f},{-7.53f,15.91f,68.882f},39);
    show("walkers-cart",{-10.291f,17.756f,77.64f},{-7.91f,15.78f,70.15f},37);
    for(int i=0;i<4;i++)for(int j=0;j<2;j++){
        V3 p={-20.f+i*9.57f+j*.985f,15.f,33.6f+.32f*sinf(i*2.4f+j)};
        auto a=castAt({"aisle",p,(j?-1.46f:1.36f)+.23f*cosf(i*2.2f+j)},j?Talk:Listen,
                       "life.neighbours",i%2==j?Peplos:Chiton,1340+i*2+j);
        add(a);
    }
    // Leave the three metre camera corridor and its continuation free.
    // Market travellers cross ahead of the speaking pair, pass behind the
    // donkey and collect water in the avenue east of the fountain.
    auto hydria=walkOn({-29,15,65.3f},{-21.13f,15,65.3f},.49f,CarryWater,"life.water",Peplos,1310);
    hydria.phase=0;hydria.fabric=0xe4cfac;hydria.drape=0x674137;
    Body water=sample(hydria,0);
    views("water",hydria,point(water.prop,props::hydriaGrip),water.prop.p+Y*.244f,
         {.621f,.12f,.711f},{2.59f,1.54f,2.73f},{-2.86f,1.36f,-2.38f},.885f,39);
    V3 handle=point(water.prop,props::hydriaGrip);
    show("water-palm",point(hydria.frame(),handle+V3{.274f,-.293f,.241f}),point(hydria.frame(),handle),32);
    show("water-heel",point(hydria.frame(),handle+V3{.331f,.057f,-.124f}),point(hydria.frame(),handle),32);
    add(hydria);
    auto walk=walkOn({-14,15,51.91f},{-5.01f,15,51.91f},.53f,Stride,"life.walkers",Peplos,1311);
    walk.fabric=0x41536c;walk.drape=0xd1994d;walk.phase=.006f;walk.period=24;
    walk.attitude=-.561f;walk.turn=-.227f;
    add(walk);
    views("walkers",walk,{-.13f,1.264f,.087f},{0,.087f,0},{-.79f,.27f,.691f},
          {2.491f,1.46f,2.87f},{-2.32f,1.67f,-2.51f},.891f,34);
    show("walkers-toe",{-13.81f,15.319f,53.3f},{-13.8f,15.235f,51.86f},30);
    show("walkers-side",{-12.89f,15.83f,55.23f},{-12.96f,15.83f,51.98f},32);
    show("neighbours-wing",{-12.54f,17.104f,72.54f},{-4.87f,15.99f,63.88f},37);
    show("neighbours-eaves",{-26.51f,17.458f,38.4f},{-15.01f,15.98f,33.21f},25);
    int n=0;
    auto crossing=[&](float x0,float z0,float x1,float z1,Costume clothing,float t,int copies=1){
        for(int i=0;i<copies;i++){
            auto v=walkOn({x0,15,z0},{x1,15,z1},.51f,Stride,"life.walkers",clothing,1350+n);
            v.phase=TAU*(t+i*.5f);
            add(v);++n;
        }
    };
    crossing(-35,56,-34,40,Chiton,.11f,2);
    crossing(-29,42,-19,42,Long,.48f,2);
    crossing(-5,42,14,42,Peplos,.22f,2);
    crossing(1.2f,48.8f,8,48.8f,Mantle,.23f);
    crossing(21,35,27,35,Chiton,.52f);
    crossing(-20.65f,61,-25.85f,61,Long,.18f);
    crossing(-9,36.22f,4,36.22f,Chiton,.66f);
    crossing(-24,35.6f,-16,35.6f,Exomis,.11f);
    crossing(26.12f,40,32,40,Long,.79f);
    for(int i=0;i<3;i++){
        V3 pos{3.41f+.758f*i,15,56.99f-.608f*(i==1)};
        auto a=castAt({"square",pos,-.858f*i-.44f},i==0?Talk:Listen,"life.neighbours",
             i==0?Long:i==1?Peplos:Mantle,1375+i);
        if(i==1){a.fabric=0x2d416e;a.drape=0x22375b;}
        else if(i==2){a.fabric=0xc89747;a.drape=0xb27531;}
        add(a);
    }
    show("water-second",{-28.67f,16.619f,63.09f},{-28.25f,15.94f,65.19f},48);
    show("water-road",{-25.69f,16.83f,69.216f},{-30.84f,16.01f,65.39f},29);
    show("neighbours-crowd",{-9.86f,17.14f,69.39f},{-7.65f,16.22f,43.42f},39);
}

// The two pivots are danced in place between ascents and descents. Each
// path contains finished, ordered tops. A station includes the expected
// ankle landing, with no tangential component during its load phase.
void stairCycle(Actor& a,const Path& path,int first,int last,V3 offset){
    auto p=path.points[first]+offset,q=path.points[last]+offset;
    a.mark.p=p;
    a.mark.yaw=atan2f(q.x-p.x,q.z-p.z);
    a.height=std::min(a.height,1.f);
    auto f=inverse(a.frame());
    auto place=[&](int i,float yaw){
        a.ways.push_back({point(f,path.points[i]+offset),yaw});
    };
    for(int j=first;j<=last;j++)place(j,0);
    for(int k=1;k<=4;k++)place(last,k*PI/5);
    for(int j=last;j>=first;j--)place(j,PI);
    for(int k=1;k<=4;k++)place(first,PI+k*PI/5);
    a.period=a.steps()/1.49f;
}

void Troupe::sacred(){
    int precinct=0,landings=0;
    for(auto at:w.anchors)if(at.tag=="person"){
        auto p=at.p;
        if(p.y>=83.99f&&p.z<-43&&p.z>-126&&p.x>22&&p.x<140){
            bool votive=p.x>105&&p.z>-83&&p.z<-80;
            auto a=castAt(at,votive?Offer:precinct%4==3?Talk:Listen,
                votive?"life.offering":"life.worshippers",
                precinct%5==2?Peplos:precinct%3==2?Mantle:Long,1700+precinct);
            if(votive){
                a.mark.yaw=atan2f(110-p.x,-79-p.z);
                if(p.x>106.1f){
                    a.person=9;a.cloth={Mantle,2};a.fabric=0xffefd5;a.drape=0xf0d2a2;
                    a.turn=-.089f;a.height=1.04f;
                    V3 bowl=sample(a,a.phase/TAU).prop.p;
                    views("offering",a,bowl,bowl,{.72f,.27f,.45f},
                        {2.9f,1.88f,2.76f},{1.88f,1.73f,-2.61f},.927f,36);
                }
            }
            if(a.mark.p.x<75||a.mark.p.x>92)a.fabric=tone(0xffead1,.82f+precinct%4*.051f);
            if(a.cloth.style!=Mantle)a.drape=precinct%2?0xc2a279:0xd1b284;
            else a.drape=0xc6a27d;
            if(precinct==0){a.person=9;a.job=Talk;a.turn=-.284f;a.fabric=0xfff2d2;}
            if(precinct==1){a.person=18;a.turn=.302f;a.cloth={Peplos,0};}
            if(precinct==0)views("worshippers",a,{-.127f,1.358f,.044f},{0,.117f,.038f},
                {-.46f,.32f,.88f},{-1.31f,1.29f,3.99f},{2.136f,1.8f,-3.6f},.906f,31);
            ++precinct;
            add(a);
        }else if(p.x>38&&p.x<58&&p.z>-43&&p.z<37&&p.y>17.98f){
            auto a=castAt(at,landings%2?Listen:Talk,"life.worshippers",Long,1760+landings);
            a.fabric=landings%3==2?0xd5ae67:0xecd6ae;
            add(a);++landings;
        }
    }
    if(!precinct)return;
    // A wool-clad traveller crosses the open court past the jambs.
    // The centreline stays behind the last sight test at the doorway.
    auto crossing=walkOn({44.45f,84,-69.26f},{51.55f,84,-69.26f},.452f,Stride,
             "life.worshippers",Mantle,1800);
    crossing.period=23.8f;
    int straight=int(roundf(7.1f/(.497f*crossing.height)));
    crossing.phase=TAU*((straight*.5f+.5f)/crossing.steps()-35.6f/crossing.period);
    crossing.fabric=0xa43823;crossing.drape=0xf2cf8b;crossing.turn=.216f;
    crossing.attitude=.37f;
    add(crossing);
    show("court-profile",{48.274f,85.68f,-64.51f},{48.153f,84.926f,-69.084f},31);
    show("court-turn",{51.38f,85.39f,-66.30f},{48.032f,84.975f,-69.253f},32);
    for(int i=0;i<4;i++){
        auto a=walkOn({64,84,-71},{87,84,-71},.644f,i==0?Offer:Stride,
                  i==0?"life.offering":"life.worshippers",i%2?Long:Peplos,1801+i);
        a.phase=.98f+.215f*i;a.period=57.6f;
        a.fabric=i==1?0xceaf89:0xf3deba;a.drape=i==0?0xb78857:0xf8e1ae;
        add(a);
    }
    show("offering-procession",{80,86.31f,-65.33f},{75,84.96f,-71.15f},26);
    for(auto& path:w.paths)if(path.tag=="steps"&&path.points.size()>350&&path.width<1.2f){
        int n=0;
        auto climb=[&](int lo,int hi,V3 offset,float phase,Costume cloth){
            auto a=castAt({"stair",{}},Stride,"life.ascent",cloth,1822+n);
            stairCycle(a,path,lo,hi,offset);
            a.phase=phase*TAU;
            a.fabric=n%3==1?0xb88852:0xf3e0c1;
            if(n==0){
                a.phase=TAU*4.f/a.steps();
                auto b=sample(a,a.phase/TAU);
                V3 centre=b.waist.p;
                V3 toe=point(b.feet[0],{0,.055f,.059f});
                show("ascent-face",point(a.frame(),centre+V3{.84f,1.267f,2.89f}),point(a.frame(),centre),41);
                show("ascent-oblique",point(a.frame(),centre+V3{1.91f,.34f,-2.53f}),point(a.frame(),centre),42);
                show("ascent-join",point(a.frame(),toe+V3{-1.12f,.43f,-.234f}),point(a.frame(),toe),38);
                show("ascent-detail",point(a.frame(),toe+V3{-.612f,.249f,-.159f}),point(a.frame(),toe),28);
            }
            ++n;add(a);
        };
        climb(8,21,{1.23f,0,0},.09f,Chiton);
        climb(27,42,{-1.86f,0,0},.13f,Exomis);
        for(int k=0;k<4;k++){
            int j=47+31*k;
            climb(j+3,j+26,{-1.84f,0,0},.13f+k*.283f,k%2?Chiton:Exomis);
            if(k%2==0)climb(j+4,j+25,{.84f,0,0},.38f+k*.092f,Chiton);
        }
        // The last flight and the gateway axis stay free for the camera.
        for(int k=0;k<5;k++){
            int j=173+42*k;
            climb(j+2,j+36,{0,0,.281f},.341f+k*.264f,k%2?Exomis:Chiton);
        }
    }
}

void Troupe::lanes(){
    int home=0,street=0,approach=0;
    show("shore-approach",{-11.713f,6.481f,130.074f},{-10.2f,8.528f,112.84f},32);
    show("shore-rise",{-12.91f,9.77f,117.09f},{-10.34f,9.964f,104.08f},35);
    for(auto at:w.anchors){
        V3 p=at.p;
        if(at.tag=="potters-vendor"||at.tag=="potters-buyer"){
            bool potter=at.tag=="potters-vendor";
            auto a=castAt(at,potter?Talk:Listen,"life.neighbours",potter?Exomis:Long,potter?2000:2001);
            add(a);
            if(potter)show("neighbours-workshop",{112.644f,17.92f,73.38f},{110.691f,17.23f,73.18f},52);
            continue;
        }
        if(at.tag!="person"||at.carrier.angle!=0)continue;
        if(std::abs(p.z-24.58f)<.03f&&p.x>98&&p.x<105){
            if(p.x<101)add(castAt(at,Listen,"life.neighbours",Long,2004));
            continue;
        }
        if(p.y<1.59f||p.y>62||p.z>135)continue;
        if(p.x>=-60&&p.x<=34&&p.z>=14&&p.z<=82)continue;
        if(p.x>=38&&p.x<=58&&p.z>=-44&&p.z<=42)continue;
        if(p.x>=-173&&p.x<=-81&&p.z>=-91&&p.z<=-18)continue;
        if(p.x>86&&p.x<118&&p.z>4&&p.z<124)continue;
        ++home;
        if(home%4!=1)continue;
        auto a=castAt(at,home%3?Listen:Talk,"life.neighbours",home%3?Chiton:Peplos,2100+home);
        if(home==1){
            a.job=CarryBasket;
            a.fabric=0xc39362;
            a.turn=-.24f;
            a.attitude=.59f;
            a.phase=1.06f;
            a.period=4.8f;
        }
        add(a);
        if(home==1){
            auto f=a.frame();
            auto grip=point(f,sample(a,a.phase/TAU+.5f).prop.p+props::basketGrip);
            show("house-clear",point(f,{.791f,.82f,.311f}),point(f,{.155f,.76f,.42f}),35);
            for(int i=0;i<3;i++){
                float t=i==0?0:i==1?.21f:.73f;
                auto b=sample(a,a.phase/TAU+t/a.period);
                V3 h=point(b.prop,props::basketGrip);
                show(i==0?"house-palm":i==1?"house-curl":"house-thumb",point(f,h+V3{.301f,-.298f,.222f}),point(f,h),29);
                show(i==0?"house-back":i==1?"house-rise":"house-down",point(f,h+V3{.328f,.224f,.237f}),point(f,h),29);
            }
            show("house-lift",grip+vector(f,{.374f,.202f,.412f}),grip,32);
        }
        if(home==1)views("house",a,point(sample(a,a.phase/TAU).prop,props::basketGrip),{0,.091f,.013f},
            {.59f,.46f,.62f},{-.94f,1.68f,2.04f},{-1.467f,1.76f,-1.774f},.89f,53);
    }
    for(auto& path:w.paths){
        if(path.points.size()<2)continue;
        V3 p=path.points.front(),q=path.points.back();
        if(path.tag=="lane"&&path.points.size()==2&&path.width>1.78f&&
           length(q-p)>9&&fabsf(p.y-q.y)<.001f&&p.z<134){
            if(street++%2)continue;
            V3 dir=normalize(q-p),mid=mix(p,q,.5f),side=cross(Y,dir);
            if(p.x<118&&q.x>86&&p.z>3&&p.z<125)continue;
            float size=std::min(7.f,length(q-p)*.29f);
            add(walkOn(mid-dir*size-side*.372f,mid+dir*size-side*.372f,.361f,Stride,
                 "life.walkers",street%3?Chiton:Long,2300+street));
        }else if(path.tag=="steps"&&path.width>7&&fabsf(p.x+10)<.1f&&path.points.size()>=12){
            int n=int(path.points.size());
            if(std::min(p.z,q.z)<89)continue;
            auto a=castAt({"approach",{}},Stride,"life.ascent",Chiton,2580+approach);
            stairCycle(a,path,1,n-2,{-2.106f,0,0});
            auto b=castAt({"approach",{}},Stride,"life.ascent",Exomis,2620+approach);
            stairCycle(b,path,1,n-2,{1.783f,0,0});
            add(a);add(b);
            auto c=castAt({"approach",{}},approach%2?CarryBale:CarryBasket,
                       approach%2?"life.porter":"life.basket",Chiton,3291+approach);
            stairCycle(c,path,1,n-2,{-.184f,0,0});
            c.fabric=approach%2?0x8c3623:0xd7ab6c;
            c.phase=.81f+1.163f*approach;
            add(c);
            ++approach;
        }else if(path.tag=="steps"&&p.x>101.9f&&p.x<102.1f&&path.points.size()>100){
            for(int j:{27,40,68,101}){
                if(j>=int(path.points.size()))continue;
                V3 at=path.points[j]+V3{j%2?.865f:-.718f,-.012f,0};
                auto a=castAt({"potter",at,j%2?.12f:3.076f},Listen,"life.neighbours",Long,2700+j);
                a.fabric=0xeadabc;
                add(a);
            }
        }else if(path.tag=="farm-road"&&path.points.size()>300){
            for(int k:{29,89,183,261}){
                auto p0=path.points[k];
                float angle=atan2f(path.points[k+1].x-p0.x,path.points[k+1].z-p0.z);
                auto a=castAt({"farmer",p0,angle},Listen,"life.neighbours",Exomis,2840+k);
                add(a);
            }
        }
    }
}
void buildPeople(World& w){
    Troupe team(w);
    team.crews();
    team.harbour();
    team.leading();
    team.theatre();
    team.market();
    team.sacred();
    team.lanes();
    team.totals();
    for(int f:{0,108,216,252,287,324,504,540,575,576,648,696,703,707,719,720,726,727,729,736,747,765,774,784,792,807,812,819,830,833,846,856,863,864,936,
                   1008,1044,1068,1080,1116,1152,1259,1260,1295,1296,1583,1584,1764,1799})
        w.s.addCamera("life-f"+std::to_string(f),sampleFilm(f));
}
const WorldModule people{"life",100,buildPeople};
} // namespace
} // namespace polis
