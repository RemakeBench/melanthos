// Working fires in Melanthos. Model the vessel or the fuel bed first.
// Flame roots, light samples and smoke all use that same support frame.
#include "world.hpp"
#include "geom.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace polis {
namespace {
using namespace geo;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1},breeze{-.47f,0,-.88f};
constexpr uint64_t seed=0xcbad749a;
using Name=std::string_view;
float sq(float x) {return x*x;}
Affine at(float x,float y,float z) {return translate({x,y,z});}
Tint dim(Tint c,float s) {return tint(untint(c)*s);}

// A round forged moulding. Reuse in horizontal support hoops, bail eyes,
// banded pottery and turned feet. Radius is measured to the bead centre.
void bead(Mesh& m,float y,float r,float wire,Mat mat,Tint c=WHITE,int n=48) {
    std::vector<Knot> circle;
    for(int i=0;i<n;i++) {
        float a=i*TAU/n;
        circle.push_back({{r*cosf(a),y,r*sinf(a)},wire});
    }
    circle.push_back(circle.front());
    tube(m,circle,mat,9,c);
}

// Seams of light between chunks of charcoal. A broken skin of ash sits
// on each fragment. Either soot or exposed hot material fills the cracks.
void coal(Mesh& m,Rng& g,Affine pose,bool hot,bool dusk) {
    Mesh chip;
    Rng skin(seed+uint64_t(fabsf(pose.p.x*93481.f+pose.p.z*278347.f)));
    float energy=g.range(.34f,.865f);
    Tint glow=tint({energy,.32f*energy*energy,0});
    Tint shell=g.chance(.12f)?0x736b63:g.chance(.18f)?0x433e37:0x19151a;
    constexpr int n=8;
    V3 p[4][n];
    for(int i=0;i<n;i++) {
        float a=TAU*(i+g.range(-.2f,.2f))/n;
        V3 dir{cosf(a),0,sinf(a)};
        float r=g.range(.78f,1.16f);
        p[0][i]=dir*(r*.67f)-Y*.68f;
        p[1][i]=dir*r+Y*g.range(-.54f,-.06f);
        p[2][i]=dir*(r*.89f)+Y*g.range(.22f,.57f);
        p[3][i]=dir*(r*g.range(.44f,.81f))+Y*g.range(.53f,.79f);
    }
    V3 top{.07f,g.range(.71f,1.f),.08f};
    for(int i=0;i<n;i++) {
        int k=(i+1)%n;
        chip.tri(-.68f*Y,p[0][i],p[0][k],SOIL,0x0d0907);
        for(int j=0;j<4;++j) {
            V3 a=p[j][i],b=p[j][k],c=j==3?top:p[j+1][i],d=j==3?top:p[j+1][k];
            Tint crust=dim(shell,g.range(.51f,1.06f));
            if(hot && !dusk && j<3 && g.chance(j==1?.76f:j==2?.53f:.27f)) {
                // Dark, undercut faces around a recessed clinker. The
                // bright throat narrows as it meets the cap of grey ash.
                float left=g.range(.04f,.41f),right=g.range(.49f,.96f);
                V3 e=mix(mix(a,b,left),mix(c,d,left),g.range(.01f,.4f));
                V3 f=mix(mix(a,b,right),mix(c,d,right),g.range(.01f,.38f));
                float pinch=g.range(.02f,.89f);
                V3 h=mix(mix(c,d,mix(right,left,pinch)),mix(a,b,right),g.range(.04f,.39f));
                V3 l=mix(mix(c,d,left),mix(a,b,left),g.range(.12f,.53f));
                e*=.91f; f*=.94f; l*=.96f; h*=.896f;
                V3 centre=(e+l+h+f)*.225f;
                // A ragged crust breaks into the fissure from all four
                // sides. The narrowest slots still catch slivers of heat.
                auto edge=[&](V3 outside,V3 next,V3 u,V3 v,Tint shell) {
                    float split=skin.range(.31f,.74f);
                    V3 tooth=mix(mix(u,v,split),centre,skin.range(-.079f,.81f));
                    chip.tri(outside,next,tooth,SOIL,shell);
                    chip.tri(outside,tooth,u,SOIL,dim(shell,.56f));
                    chip.tri(tooth,next,v,SOIL,dim(shell,.84f));
                    chip.tri(u,tooth,centre,EMITTER,dim(glow,skin.range(.54f,1)));
                    chip.tri(tooth,v,centre,EMITTER,dim(glow,skin.range(.56f,1)));
                };
                edge(a,c,e,l,crust); edge(c,d,l,h,dim(crust,.41f));
                edge(d,b,h,f,crust); edge(b,a,f,e,dim(crust,.38f));
            } else {
                V3 e=mix(a,b,g.range(.026f,.13f)),f=mix(c,d,g.range(.04f,.16f));
                chip.quad(a,c,f,e,SOIL,0x0c0807);
                chip.quad(e,f,d,b,SOIL,crust);
            }
        }
    }
    // Flakes lie across the crest. Follow each piece's longest axis.
    if(hot && !dusk) for(int j=0;j<7;j++) {
        int i=skin.index(n);
        V3 c=mix(p[3][i],top,skin.range(.02f,.84f));
        V3 radii{skin.range(.074f,.169f),skin.range(.033f,.087f),skin.range(.109f,.267f)};
        ellipsoid(chip,c,radii,SOIL,7,3,skin.chance(.27f)?0x857d72:0x241d1b);
    }
    append(m,chip,pose);
}

// A cracked stick burnt through along the grain. Two close vertices
// either side of each split form a carbon lip, with red heat down in
// the trough. The fracture pinches out in patches below the ash.
void clinker(Mesh& m,Rng& g,V3 a,V3 b,float radius) {
    V3 along=normalize(b-a);
    V3 side=normalize(cross(Y,along)),up=cross(along,side);
    constexpr int n=9,rows=19;
    V3 edge[rows+1][n*3];
    float start[n],length[n],depth[n],phase[n];
    for(int i=0;i<n;i++) {
        start[i]=g.range(.02f,.59f);
        length[i]=g.range(.18f,.54f);
        depth[i]=g.range(.73f,1.08f);
        phase[i]=g.range(0,TAU);
    }
    for(int j=0;j<=rows;j++) {
        float t=float(j)/rows;
        V3 axis=mix(a,b,t)+side*(radius*.161f*sinf(4*t));
        for(int i=0;i<n;i++) {
            float q=TAU*i/n+.063f*sinf(11*t+phase[i])+.21f*t;
            float width=.043f+.063f*(.5f+.5f*sinf(23*t+phase[i]));
            float r=radius*depth[i]*(1-.22f*t)*g.range(.88f,1.06f);
            for(int k=0;k<3;k++) {
                float u=q+width*(k-1);
                V3 lip=axis+(side*cosf(u)+up*sinf(u))*(k==1?.814f*r:r);
                if(j==0||j==rows) lip+=along*(radius*g.range(-.14f,.14f));
                edge[j][3*i+k]=lip;
            }
        }
    }
    for(int i=0;i<3*n;i++) {
        int h=(i+1)%(3*n);
        m.tri(a,edge[0][h],edge[0][i],SOIL,0x312722);
        m.tri(b,edge[rows][i],edge[rows][h],SOIL,0x53453b);
        for(int j=0;j<rows;j++) {
            int sector=i/3; float s=float(j)/rows-start[sector];
            bool ember=i%3!=2 && s>0 && s<length[sector] && g.chance(.92f);
            Tint colour=i%3==2?(g.chance(.12f)?0x80786f:0x2a201c):0x110c0a;
            if(ember) colour=tint({g.range(.51f,.96f),.12f,0});
            m.quad(edge[j][i],edge[j][h],edge[j+1][h],edge[j+1][i],
                ember?EMITTER:SOIL,ember?colour:dim(colour,g.range(.48f,1.01f)));
        }
    }
}

// Wavering gas envelope, rising along local Y. Curved faces are useful in
// clay. In colour the hot core shifts towards yellow, thinning at the tip.
Mesh tongue(int variant) {
    Mesh m;
    constexpr int n=24,k=40;
    V3 grid[k+1][n];
    for(int j=0;j<=k;++j) {
        float t=float(j)/k;
        float radius=powf(1-t,variant?.89f:1.16f)*(.184f+1.05f*(1-expf(-13*t)));
        float a=variant*1.71f;
        float q=(5.8f+.66f*variant)*t;
        V3 centre{t*(.71f*sinf(q+a)+.32f*cosf(2.39f*q)),t,.59f*t*cosf(q*1.19f-a)};
        if(!variant) {
            centre={t*(.53f*sinf(8*t)+.17f*sinf(13*t)),t,-.562f*t*t+.15f*t*cosf(10*t)};
            radius*=.69f+.263f*expf(-44*(t-.28f)*(t-.28f))+.074f*sinf(15*t);
        } else radius*=1+.156f*sinf(1.84f*q+a)+.127f*sinf(3.12f*q);
        for(int i=0;i<n;++i) {
            float u=TAU*i/n;
            float swell=variant?.197f*cosf(3*u-8*t+a)+.105f*cosf(4*u+14*t)+.17f*cosf(2.29f*q+u):
                .16f*cosf(2*u-4*t)+.091f*cosf(3*u+8*t);
            grid[j][i]=centre+V3(cosf(u),0,sinf(u))*(radius*(1+swell));
        }
    }
    auto normalAt=[&](int j,int i) {
        j=std::min(k-1,j);
        return normalize(cross(grid[j+1][i]-grid[std::max(j-1,0)][i],
                               grid[j][(i+1)%n]-grid[j][(i+n-1)%n]));
    };
    for(int j=0;j<k;j++) for(int i=0;i<n;i++) {
        int h=(i+1)%n;
        V3 a=grid[j][i],b=grid[j+1][i],c=grid[j+1][h],d=grid[j][h];
        V3 na=normalAt(j,i),nb=normalAt(j+1,i),nc=normalAt(j+1,h),nd=normalAt(j,h);
        if(!j) m.tri({},a,d,EMITTER,0x331718);
        m.smooth(a,b,c,na,nb,nc,EMITTER);
        m.smooth(a,c,d,na,nc,nd,EMITTER);
    }
    return m;
}

// Freestanding bronze tray on splayed feet, placed inside the open
// northern door leaf. The middle tie sits between two riveted rails.
constexpr V3 threshold{87.27f,85.06f,-91.657f};
Mesh trestle() {
    Mesh m;
    constexpr Tint bronze=0xb9a386, aged=0x87785e;
    block(m,{0,1.631f,0},{.4f,.018f,.931f},BRONZE,.005f,aged);
    for(float i:{-1.f,1.f}) {
        block(m,{0,1.642f,i*.461f},{.386f,.027f,.011f},BRONZE,.004f,bronze);
        block(m,{i*.194f,1.642f,0},{.011f,.027f,.923f},BRONZE,.004f,bronze);
        beam(m,{i*.156f,1.603f,-.424f},{i*.156f,1.603f,.424f},
             .024f,.042f,BRONZE,.003f,aged);
        beam(m,{i*.167f,.382f,-.414f},{i*.167f,.382f,.414f},
             .016f,.027f,BRONZE,.003f,aged);
        beam(m,{-.17f,.38f,i*.405f},{.17f,.38f,i*.405f},
             .018f,.023f,BRONZE,.003f,bronze);
        for(float j:{-1.f,1.f}) {
            V3 foot{i*.174f,0,j*.416f};
            V3 head{i*.156f,1.608f,j*.393f};
            lathe(m,foot,{{-.003f,.043f},{.006f,.047f},{.013f,.045f},
                {.017f,.034f},{.027f,.027f},{.053f,.02f},{.064f,.022f},
                {.075f,.024f},{.081f,.021f}},BRONZE,26,bronze);
            post(m,foot+Y*.064f,head,.019f,.023f,BRONZE,18,.004f,aged);
            for(float h:{.092f,.363f,.404f,1.28f,1.304f,1.521f,1.561f}) {
                Mesh casting;
                bead(casting,0,.021f+.003f*h,.006f,BRONZE,bronze,22);
                append(m,casting,translate(mix(foot,head,h/1.608f)));
            }
            V3 centre=mix(foot,head,.905f);
            tube(m,{{centre-Y*.158f,.012f},{centre-Y*.099f-X*i*.018f,.013f},
                {centre-Y*.019f-X*i*.068f,.011f},{centre+Y*.094f-X*i*.136f,.013f},
                {centre+Y*.154f-X*i*.155f,.016f}},BRONZE,12,bronze);
            for(V3 p:{head,mix(foot,head,.237f)}) {
                post(m,p-X*.026f,p+X*.026f,.006f,.006f,BRONZE,12,0,bronze);
                ellipsoid(m,p+X*i*.026f,{.006f,.011f,.011f},BRONZE,16,7);
            }
        }
    }
    beam(m,{0,1.61f,-.415f},{0,1.61f,.415f},.032f,.025f,BRONZE,.003f,bronze);
    return m;
}

// The twisted strands leave the oil, curve over the channel lip and
// end in a small carbonized nib just inside the envelope of the flame.
constexpr V3 tip{0,.0605f,.1065f};
void wick(Mesh& m) {
    auto axis=[](float t){
        float v=std::max(0.f,(t-.61f)/.39f);
        return V3{0,.019f+.027f*t+.0145f*v*v,.021f+.106f*t-.0205f*v*v};
    };
    for(int j=0;j<3;++j) {
        std::vector<Knot> flax;
        for(int i=0;i<=80;i++) {
            float t=i/80.f,a=TAU*(t*6+j/3.f);
            V3 v=normalize(axis(t+.002f)-axis(t-.002f));
            V3 p=axis(t)+(X*sinf(a)+cross(v,X)*cosf(a))*.0022f;
            flax.push_back({p,.00233f});
        }
        tube(m,flax,ROPE,7,0xa98356);
    }
    tube(m,{{axis(.867f),.0044f},{axis(.932f),.00485f},{tip,.0037f},{tip+.003f*Y,.002f}},SOIL,11,0x17131b);
}

// Wheel-thrown lamp. Draw out the softened rim at the front while leaving
// the filling hole open. Return down the interior to close the oil well.
Mesh lamp() {
    Mesh m;
    struct Ring {float y,r,draw; Tint slip;};
    constexpr Tint red=0xeeb886,black=0x231c20,soot=0x563623;
    constexpr Ring profile[]={
        {.000f,.033f,0,red},{.001f,.036f,0,red},{.004f,.036f,0,black},
        {.006f,.034f,0,black},{.009f,.037f,0,red},{.012f,.046f,0,red},
        {.017f,.055f,.13f,red},{.024f,.062f,.44f,black},{.027f,.063f,.63f,red},
        {.029f,.0638f,.75f,black},{.034f,.064f,.9f,black},{.039f,.062f,.96f,red},
        {.041f,.059f,1,black},{.043f,.054f,1,black},{.044f,.049f,1,red},
        {.0445f,.046f,1,black},{.045f,.043f,1,red},{.045f,.042f,1,black},
        {.0444f,.039f,1,soot},{.043f,.038f,1,soot},{.041f,.038f,1,black},
        {.040f,.045f,.84f,black},{.037f,.052f,.76f,black},{.034f,.057f,.63f,black},
        {.029f,.056f,.38f,black},{.024f,.053f,.20f,black},{.019f,.047f,.09f,black},
        {.014f,.035f,0,black},{.013f,.028f,0,black}};
    auto p=[&](int j,float a) {
        Ring r=profile[j];
        float nose=expf(-10.3f*(1-cosf(a)))*r.draw;
        return V3{sinf(a)*r.r*(1+.37f*nose),r.y+nose*.0055f,
                  cosf(a)*r.r+(.056f+.25f*(.060f-r.r))*nose};
    };
    auto norm=[&](int j,float a) {
        int h=std::min(int(std::size(profile))-1,j+1);
        return normalize(cross(p(j,a+.004f)-p(j,a-.004f),p(h,a)-p(std::max(0,j-1),a)));
    };
    constexpr int n=144,rows=int(std::size(profile))-1;
    for(int i=0;i<n;++i) {
        float a=TAU*i/n,b=TAU*(i+1)/n;
        m.tri({},p(0,b),p(0,a),CERAMIC,red);
        m.tri(.013f*Y,p(rows,a),p(rows,b),CERAMIC,black);
        for(int j=0;j<rows;j++) {
            V3 x=p(j,a),y=p(j,b),z=p(j+1,b),w=p(j+1,a);
            V3 u=norm(j,a),v=norm(j,b),s=norm(j+1,b),t=norm(j+1,a);
            float stain=expf(-22*(1-cosf(a)))*profile[j].draw;
            Tint c=dim(profile[j].slip,1-.87f*stain);
            m.smooth(x,y,z,u,v,s,CERAMIC,c);
            m.smooth(x,z,w,u,s,t,CERAMIC,c);
        }
    }
    // Dark reflective meniscus and the thumb loop applied to the shoulder.
    lathe(m,{},{{.026f,.051f},{.031f,.0574f},{.0334f,.0569f},{.033f,.052f}},
          BRONZE,64,0x735817);
    tube(m,{{{-.029f,.031f,-.051f},.011f},{{-.029f,.031f,-.068f},.0087f},
        {{-.025f,.032f,-.080f},.0072f},{{-.016f,.033f,-.087f},.0068f},
        {{0,.034f,-.090f},.0068f},{{.016f,.033f,-.087f},.0068f},
        {{.025f,.032f,-.080f},.0072f},{{.029f,.031f,-.068f},.0087f},
        {{.029f,.031f,-.051f},.011f}},CERAMIC,14,black);
    for(int s:{-1,1}) ellipsoid(m,{s*.029f,.031f,-.055f},{.012f,.0116f,.012f},CERAMIC,20,9,black);
    wick(m);
    return m;
}

Mesh saucer() {
    Mesh m;
    lathe(m,{},{{0,.062f},{.002f,.066f},{.005f,.067f},{.009f,.064f},{.011f,.067f},
        {.014f,.087f},{.023f,.106f},{.026f,.107f},{.028f,.106f},{.028f,.103f},
        {.022f,.095f},{.017f,.084f},{.015f,.073f}},CERAMIC,64,0xd79772);
    bead(m,.0263f,.1044f,.002f,CERAMIC,0x351f1a);
    return m;
}

// Hollow ceramic stand. The thick flared foot lowers the centre of mass.
// A ledge and raised rim keep the saucer on the stand even when bumped.
Mesh stand() {
    Mesh m;
    constexpr Tint band=0x30201c;
    lathe(m,{},{{-.003f,.171f},{.005f,.179f},{.029f,.178f},{.040f,.167f},
        {.044f,.147f},{.049f,.149f},{.061f,.143f},{.091f,.121f},{.138f,.103f},
        {.167f,.101f},{.182f,.107f},{.192f,.107f},{.206f,.099f},{.231f,.098f},
        {.263f,.108f},{.295f,.104f},{.357f,.081f},{.439f,.067f},{.631f,.054f},
        {.682f,.061f},{.715f,.081f},{.735f,.095f},{.746f,.092f},{.749f,.085f},
        {.766f,.086f},{.776f,.104f},{.788f,.131f},{.805f,.140f},{.815f,.141f},
        {.825f,.138f},{.827f,.126f},{.804f,.12f},{.800f,.115f},
        {.8f,.049f},{.77f,.048f},{.62f,.034f},{.38f,.048f},
        {.30f,.062f},{.24f,.072f},{.14f,.076f},{.082f,.095f},{.04f,.119f},
        {-.003f,.128f}},TERRACOTTA,56,0xceb9a5);
    // Floor of the tray, seated on the lip above the hollow shaft.
    post(m,Y*.782f,Y*.8f,.055f,.0491f,TERRACOTTA,48,0,0xccaf96);
    struct Ring {float height,radius,width;};
    for(auto [y,r,w]:{Ring{.034f,.172f,.007f},Ring{.173f,.103f,.006f},
            Ring{.193f,.104f,.005f},Ring{.712f,.08f,.0035f},Ring{.721f,.086f,.0035f},
            Ring{.758f,.084f,.005f},Ring{.821f,.137f,.005f}}) bead(m,y,r,w,CERAMIC,band);
    return m;
}

// The fire bowl sits by its own weight in a bronze hoop. A lower hoop
// keeps the three splayed strap legs from spreading. Double peened studs
// attach each leg to the upper collar and a single stud to the stretcher.
Mesh tripod() {
    Mesh m,leg;
    constexpr Tint aged=0x6d6466;
    lathe(m,{},{{1.180f,.294f},{1.186f,.307f},{1.205f,.315f},
        {1.254f,.322f},{1.262f,.319f},{1.265f,.299f},{1.23f,.289f},
        {1.195f,.273f},{1.18f,.277f}},BRONZE,72,aged);
    for(float h:{1.194f,1.248f}) bead(m,h,h<1.2f?.309f:.319f,.005f,BRONZE,0xb89f85);
    lathe(m,{},{{.454f,.351f},{.461f,.356f},{.486f,.354f},{.491f,.346f},
        {.486f,.336f},{.459f,.338f},{.454f,.342f}},BRONZE,64,aged);
    // A casting with a broad grounded foot, a narrow shaft and curled head.
    lathe(leg,Z*.448f,{{-.006f,.062f},{.003f,.069f},{.017f,.068f},
        {.024f,.061f},{.028f,.047f},{.037f,.041f}},BRONZE,24,aged);
    tube(leg,{{{0,.024f,.448f},.037f},{{0,.053f,.448f},.044f},
        {{0,.089f,.436f},.045f},{{0,.127f,.415f},.034f},
        {{0,.169f,.404f},.029f},{{0,.363f,.391f},.024f},
        {{0,.471f,.378f},.028f},{{0,.557f,.372f},.024f},
        {{0,1.059f,.332f},.034f},{{0,1.153f,.342f},.038f},
        {{0,1.203f,.345f},.039f},{{0,1.251f,.350f},.035f},
        {{0,1.281f,.367f},.024f},{{0,1.284f,.392f},.015f},
        {{0,1.267f,.407f},.009f},{{0,1.251f,.396f},.007f}},BRONZE,16,aged);
    for(auto q:{V3{.14f,.415f,.035f},V3{.164f,.405f,.029f},V3{.44f,.381f,.027f},
            V3{.507f,.375f,.027f},V3{1.088f,.334f,.036f},V3{1.116f,.339f,.036f}}) {
        Mesh collar;
        bead(collar,q.x,q.z,.0059f,BRONZE,0xcbb298,24);
        append(leg,collar,translate(Z*q.y));
    }
    for(auto p:{V3{0,.471f,.376f},V3{0,1.199f,.348f},V3{0,1.235f,.35f}}) {
        post(leg,p-Z*.042f,p+Z*.045f,.009f,.009f,BRONZE,12,.002f);
        ellipsoid(leg,p+Z*.044f,{.014f,.014f,.008f},BRONZE,16,6);
    }
    for(int i=0;i<3;i++) append(m,leg,rotY(TAU*(i+.5f)/3));
    return m;
}

Mesh brazier() {
    Mesh m,ear;
    lathe(m,{},{{1.079f,.112f},{1.085f,.157f},{1.107f,.202f},
        {1.139f,.232f},{1.187f,.269f},{1.23f,.294f},{1.265f,.31f},
        {1.306f,.326f},{1.352f,.336f},{1.372f,.346f},{1.38f,.361f},
        {1.391f,.364f},{1.399f,.358f},{1.401f,.341f},{1.394f,.331f},
        {1.373f,.324f},{1.338f,.318f},{1.29f,.305f},{1.242f,.283f},
        {1.194f,.254f},{1.153f,.223f},{1.125f,.196f},{1.103f,.146f}},
        BRONZE,88,0x867566);
    bead(m,1.377f,.355f,.008f,BRONZE,0xceb08a,88);
    // Both carrying rings swing through cast eyes riveted under the lip.
    for(int s:{-1,1}) {
        V3 p{s*.036f,1.336f,.341f};
        ellipsoid(ear,p-Z*.012f,{.031f,.031f,.016f},BRONZE,24,9);
        Mesh eye;
        bead(eye,0,.023f,.009f,BRONZE);
        append(ear,eye,translate(p+Z*.017f)*rotZ(PI*.5f));
        for(int t:{-1,1}) ellipsoid(ear,p+V3{t*.018f,.011f,.0003f},
            {.006f,.006f,.006f},BRONZE,11,5);
    }
    tube(ear,{{{-.044f,1.336f,.36f},.009f},{{.044f,1.336f,.36f},.009f},
        {{.07f,1.331f,.366f},.009f},{{.089f,1.306f,.383f},.009f},
        {{.092f,1.27f,.404f},.010f},{{.082f,1.243f,.42f},.011f},
        {{.055f,1.224f,.431f},.012f},{{0,1.218f,.434f},.012f},
        {{-.055f,1.224f,.431f},.012f},{{-.082f,1.243f,.42f},.011f},
        {{-.092f,1.27f,.404f},.010f},{{-.089f,1.306f,.383f},.009f},
        {{-.07f,1.331f,.366f},.009f},{{-.044f,1.336f,.36f},.009f}},BRONZE,13);
    for(int s:{-1,1}) append(m,ear,rotY(s*PI*.5f));
    lathe(m,{},{{1.097f,.114f},{1.16f,.236f},{1.24f,.288f},{1.313f,.315f},
        {1.349f,.263f},{1.38f,.133f}},SOIL,48,0x3b3533);
    Rng g(seed+5);
    for(int i=0;i<158;i++) {
        float a=g.range(0,TAU),f=sqrtf(g.unit()),r=f*.268f;
        V3 p{r*cosf(a),1.383f-.036f*f*f,r*sinf(a)};
        float k=g.range(.024f,.065f);
        coal(m,g,translate(p)*rotY(g.range(0,PI))*scale({k,.73f*k,.69f*k}),false,true);
    }
    // Split, charred olive wood with its outer layer breaking into flakes.
    for(int i=0;i<7;i++) {
        Affine f=rotY((i%2)*1.51f+g.range(-.32f,.32f))*
            at(.079f*(i%4-1.5f),1.407f+.032f*(i%2),0)*rotX(g.range(-.17f,.17f));
        Mesh fuel;
        float l=g.range(.111f,.206f);
        post(fuel,-Z*l,Z*l,.031f,.028f,BARK,9,.003f,0x302628);
        post(fuel,Z*(l-.005f),Z*(l+.001f),.026f,.023f,WOOD,10,.001f,0x76574a);
        for(int k=0;k<9;k++) {
            float z=-l;
            while(z<l-.015f) {
                float len=std::min(l-z,g.range(.027f,.084f));
                Affine loc=rotZ(k*TAU/9)*at(0,.028f,z+.5f*len);
                coal(fuel,g,loc*scale({.011f,.0065f,len*.49f}),false,true);
                z+=len;
            }
        }
        append(m,fuel,f);
    }
    return m;
}

// Rounded damage on a laid brick. Split the original bevels as well
// as the flat faces so the same displacement meets across an arris.
// The throat and the shoulders of both air channels blacken first.
Mesh scorched(const Mesh& block,float phase,float radius) {
    Mesh m;
    auto erode=[&](V3 a) {
        float wobble=sinf(67*a.x+12*a.z+phase)*cosf(98*a.y+37*a.z);
        float nick=sinf(154*a.x+33*a.y-75*a.z);
        float bruise=std::max(0.f,wobble+.58f*nick-.44f);
        return a+V3(.0028f*wobble,.0031f*nick-.006f*bruise,
            .0025f*nick-.005f*bruise);
    };
    for(auto t:block.tris) {
        auto face=[&](auto&& self,V3 a,V3 b,V3 c,int depth)->void {
            if(depth>0) {
                V3 u=.5f*(a+b),v=.5f*(b+c),w=.5f*(c+a);
                self(self,a,u,w,depth-1); self(self,u,b,v,depth-1);
                self(self,v,c,w,depth-1); self(self,u,v,w,depth-1);
                return;
            }
            V3 p=(a+b+c)/3.f;
            float noise=sinf(88*p.x-13*p.z+phase)*cosf(43*p.z+51*p.y);
            float inner=saturate((radius-p.z)*6.14f+.16f*noise);
            float mouth=saturate(1.6f-fabsf(p.x)*9.05f);
            float soot=saturate((p.y-.375f)*4.88f)*(inner+.11f*noise+.21f*mouth);
            Tint q=tint(mix(untint(t.tint)*(.88f+.12f*noise),
                untint(0x261b1a),saturate(soot)));
            m.tri(erode(a),erode(b),erode(c),t.mat,q);
        };
        face(face,t.a,t.a+t.e1,t.a+t.e2,2);
    }
    return m;
}

// A small repair fire above a bed of refractory earth. Two short earthen
// tubes enter at grate height through gaps in the upper course of the curb.
Mesh furnace() {
    Mesh m;
    Rng g(seed+9);
    lathe(m,{},{{-.009f,.563f},{.031f,.572f},{.082f,.559f},{.118f,.499f},
        {.25f,.48f},{.43f,.465f},{.48f,.429f},{.51f,.388f}},MUD_BRICK,52,0x876341);
    for(int j=0;j<4;++j) {
        for(int i=0;i<16;i++) {
            if(j==3 && (i==0 || i==14)) continue;
            float a=(i+(j%2)*.5f)*TAU/16;
            float r=.573f-.019f*j+g.range(-.008f,.006f);
            float top=.151f+.142f*j+g.range(-.009f,.003f);
            V3 p{0,top,r};
            Mesh block;
            slab(block,p+X*(-.193f*r),p+X*(.193f*r),
                { .193f*(r-.175f),top-.006f,r-.175f},
                {-.193f*(r-.175f),top-.006f,r-.175f},
                .146f,j<2?LIMESTONE:MUD_BRICK,g.range(.006f,.018f),
                dim(j==0?0x918570:j==1?0xaa9472:j==2?0xa9855a:0x8e644c,g.range(.56f,1)));
            append(m,scorched(block,g.range(0,TAU),r),
                rotY(a-PI*.5f+TAU*.5f/16+g.range(-.012f,.012f)));
        }
    }
    for(int s:{-1,1}) {
        Mesh pipe;
        lathe(pipe,{},{{.207f,.052f},{.232f,.055f},{.59f,.066f},{.67f,.069f},
            {.715f,.067f},{.733f,.071f},{.755f,.074f},{.765f,.066f},
            {.765f,.041f},{.71f,.04f},{.28f,.026f},{.207f,.024f}},TERRACOTTA,36,0xaa7651);
        // Mortar packed around the taper where the pipe meets the brick.
        lathe(pipe,{},{{.331f,.071f},{.362f,.094f},{.51f,.104f},{.534f,.09f},
            {.545f,.058f},{.331f,.049f}},MUD_BRICK,14,0x4a3a33);
        for(int j=0;j<31;++j) {
            float a=TAU*j/31;
            float d=g.range(.066f,.088f),h=g.range(.484f,.532f);
            V3 p{d*cosf(a),h,d*sinf(a)};
            ellipsoid(pipe,p,{.018f,g.range(.02f,.046f),.018f},MUD_BRICK,
                9,4,dim(0x735e4b,g.range(.31f,.83f)));
        }
        append(m,pipe,rotY(-PI*.5f+s*TAU/16)*at(0,.501f,0)*rotX(1.49f));
    }
    lathe(m,{},{{.453f,.351f},{.51f,.36f},{.55f,.334f},{.583f,.251f},
        {.599f,.136f}},SOIL,48,0x292227);
    for(int j=0;j<294;++j) {
        float a=g.range(0,TAU),d=.302f*sqrtf(g.unit());
        float h=.638f-.55f*d*d+g.range(-.031f,.005f);
        float r=g.range(.017f,.063f);
        coal(m,g,at(d*cosf(a),h,d*sinf(a))*rotY(a+g.range(-1,1))*
            scale({r,.841f*r,.75f*r}),d<.217f||cosf(a)<-.71f||g.chance(.34f),false);
    }
    for(int i=0;i<27;i++) {
        float angle=g.range(0,TAU),r=.241f*sqrtf(g.unit());
        V3 p{r*cosf(angle),.622f-.49f*r*r,r*sinf(angle)};
        V3 dir=normalize(V3(sinf(angle),g.range(-.21f,.21f),-cosf(angle)));
        clinker(m,g,p-dir*.081f,p+dir*g.range(.033f,.108f),g.range(.013f,.031f));
    }
    // A short hot seam runs from each air inlet into the fuel.
    for(int side:{-1,1}) for(int i=0;i<32;++i) {
        float d=g.range(.221f,.368f),r=g.range(.014f,.036f);
        float h=.586f-(d-.221f)*.175f+g.range(-.006f,.012f);
        coal(m,g,rotY(-PI*.5f+side*TAU/16)*at(g.range(-.057f,.044f),h,d)*
             rotY(g.range(-.63f,.72f))*scale({r,.78f*r,.86f*r}),g.chance(.79f),false);
    }
    for(int j=0;j<87;++j) {
        float a=g.range(-1.62f,1.62f),d=.589f+.46f*g.unit()*g.unit();
        float r=g.range(.003f,.026f);
        coal(m,g,at(d*sinf(a),r*.14f,d*cosf(a))*rotY(a)*scale({r,.47f*r,.72f*r}),false,false);
    }
    return m;
}

// A soft bag bellows. A stitched hide joins two long grip rails. Opening
// the mouth between the rails admits air. Close both grips with one hand
// on the downstroke. A bound neck fits over the clay nozzle.
Mesh bellows(float height) {
    Mesh m;
    Rng g(seed+34+int(height*100));
    ashlar(m,{0,.064f,1.169f},{.415f,.146f,.839f},LIMESTONE,g.next(),.015f,0x857a6d);
    for(int j=0;j<2;j++)
        ashlar(m,{0,.195f+.116f*j,1.16f},{.381f,.117f,.81f},MUD_BRICK,g.next(),.007f,0x7f553d);
    ashlar(m,{0,.381f,1.143f},{.437f,.029f,.882f},LIMESTONE,g.next(),.008f,0x96806a);
    for(int i=0;i<83;++i) {
        float z=g.range(.737f,1.561f),x=g.range(.154f,.209f);
        if(z>1.37f) x*=g.unit();
        float r=g.range(.001f,.012f);
        coal(m,g,at(g.chance(.5f)?x:-x,.395f,z)*
            rotY(g.range(0,PI))*scale({r,.45f*r,.68f*r}),false,false);
    }
    // The bag spreads out onto the sill. Its shoulder gathers in folds
    // around the outlet and its belly flattens against the lower stone.
    auto shape=[&](float t,float a){
        float lift=std::min(1.f,t*5);
        float width=.058f+.127f*std::min(1.f,t*3.4f)-.097f*std::max(0.f,(t-.63f)/.37f);
        float s=sinf(a),c=cosf(a);
        float pinches=expf(-5*t)+expf(-5*(1-t));
        float fold=cosf(8*a+7*t+height*42);
        float folds=.014f*sinf(6*a+7*t)+.009f*cosf(13*a-5*t)+.012f*sinf(23*t+2*a)
            +pinches*(.009f*fold-.012f*sinf(93*t+3*a+fold));
        float x=c*(width+folds*.57f);
        float y=.397f+.5f*height+(.5f*height+folds)*s;
        y=mix(.559f+.052f*s,y,lift);
        float rim=std::max(0.f,(t-.735f)/.265f);
        rim=rim*rim*(3-2*rim);
        return V3{x*(1-rim*.83f),std::max(.393f,y)+rim*.039f, .702f+.749f*t+.012f*c};
    };
    std::vector<V3> leather;
    for(int j=0;j<=72;j++) for(int i=0;i<=92;++i) leather.push_back(shape(float(j)/72,TAU*i/92));
    Mesh hide;
    sheet(hide,93,73,leather,.005f,LEATHER,0xbc937a);
    for(auto& t:hide.tris) {
        V3 p=t.a+(t.e1+t.e2)/3.f;
        float stain=saturate(1-(p.z-.715f)*4.81f+.15f*sinf(32*p.x+54*p.y));
        float polish=.90f+.10f*sinf(32*p.x)*cosf(23*p.z+34*p.y);
        t.tint=dim(t.tint,(1-.71f*stain)*polish);
    }
    append(m,hide,Affine{});
    // A single, hand-sewn reinforcement over the rubbing point. Carry
    // the stitches along the shoulder so they follow the deformed bag.
    if(height>.2f) {
        auto patch=[&](float x,float z) {
            float t=.317f+z*.168f+x*.016f;
            float a=.943f+x*.718f-.081f*z;
            return shape(t,a)+V3(cosf(a),sinf(a),0)*.0032f;
        };
        std::vector<V3> skin;
        for(int i=0;i<=14;i++) for(int j=0;j<=14;++j) skin.push_back(patch(j/14.f,i/14.f));
        sheet(m,15,15,skin,.0041f,LEATHER,0x956652);
        for(int i=0;i<10;++i) for(float side:{0.f,1.f}) {
            float u=(i+.5f)/10;
            for(int dir=0;dir<2;dir++) {
                auto stitch=[&](float v) {return dir?patch(u,v):patch(v,u);};
                tube(m,{{stitch(side-.048f)-Y*.006f,.0015f},
                    {stitch(side)+Y*.0018f,.0016f},
                    {stitch(side+.048f)-Y*.006f,.0015f}},ROPE,6,0xc59b74);
            }
        }
    }
    for(int s:{-1,1}) {
        float a=s<0?PI:0;
        std::vector<Knot> seam;
        for(int i=0;i<=36;i++) seam.push_back({shape(i/36.f,a),.0043f});
        tube(m,seam,LEATHER,9,0x714a36);
        for(int i=3;i<35;i++) {
            float t=i/36.f;
            tube(m,{{shape(t-.008f,a-.071f),.0019f},
                {shape(t,a)+s*X*.005f,.0019f},
                {shape(t+.008f,a+.071f),.0019f}},ROPE,6,0xa47d5b);
        }
        // Paired jaws along the mouth. Leather handle loops feed through
        // secured ends, leaving the two grips free to part and close.
        V3 end{s*.024f,.491f+height,1.45f};
        beam(m,end-Y*(height+.071f),end,.021f,.023f,WOOD,.004f,0xcda883,Z);
        V3 lower=end-Y*(height*.71f+.059f);
        tube(m,{{lower,.009f},{lower+Z*.071f+Y*.022f,.011f},
            {lower+Z*.076f+Y*.076f,.011f},{end+Z*.063f-Y*.019f,.009f},
            {end-Y*.014f,.009f}},LEATHER,9,0x846f56);
        for(V3 p:{lower,end-Y*.012f})
            post(m,p-Z*.021f,p+Z*.015f,.0052f,.0052f,BRONZE,12);
    }
    for(int i=0;i<5;i++) {
        Mesh cord;
        bead(cord,0,.074f-.0009f*i,.0048f,ROPE,0xac845e);
        append(m,cord,at(0,.558f,.716f+i*.009f)*rotX(PI/2));
    }
    return m;
}

// Vessel on the repair table. A patch goes over a torn side of the pan.
// Peen the rivets from the two sides. Two pierced ears take a turned bail.
Mesh pan(bool patched) {
    Mesh m;
    lathe(m,{},{{0,.097f},{.002f,.103f},{.006f,.104f},{.009f,.11f},{.017f,.137f},
        {.029f,.152f},{.041f,.165f},{.067f,.177f},{.101f,.185f},{.128f,.187f},
        {.136f,.19f},{.138f,.195f},{.144f,.196f},{.146f,.192f},{.145f,.187f},
        {.14f,.184f},{.129f,.181f},{.099f,.179f},{.068f,.171f},{.044f,.16f},
        {.032f,.148f},{.023f,.133f},{.014f,.107f},{.012f,.089f}},
        BRONZE,72,0xc8a987);
    for(int s:{-1,1}) {
        Mesh ear;
        bead(ear,0,.018f,.006f,BRONZE);
        append(m,ear,at(s*.187f,.154f,0)*rotZ(PI/2));
        ellipsoid(m,{s*.19f,.127f,0},{.008f,.019f,.029f},BRONZE,16,9);
        for(int sign:{-1,1}) post(m,{s*.178f,.125f,sign*.017f},{s*.201f,.125f,sign*.017f},
            .004f,.005f,BRONZE,11);
    }
    std::vector<Knot> handle{{{.169f,.154f,0},.005f}};
    for(int i=0;i<=40;i++) {
        float a=PI*i/40;
        handle.push_back({{.212f*cosf(a),.154f+.19f*sinf(a),-.139f*sinf(a)},.0054f});
    }
    handle.push_back({{-.169f,.154f,0},.005f});
    tube(m,handle,BRONZE,11);
    for(int s:{-1,1}) ellipsoid(m,{s*.168f,.154f,0},{.007f,.009f,.009f},BRONZE,16,8);
    // Shallow depressions left beneath the hammer face while raising
    // the pan. Carry a few long dents around the rolled edge.
    auto planished=[&](V3 p) {
        float a=atan2f(p.x,p.z),t=saturate((p.y-.007f)/.064f);
        float strike=.0014f*sinf(29*a+7*p.y)*sinf(114*p.y-3*a);
        float edge=.0057f*expf(-93.f*(1-cosf(a+.81f)));
        if(!patched) edge+=.012f*expf(-185.f*(1-cosf(a-.46f)));
        return p+V3{sinf(a),.16f,cosf(a)}*((strike-edge)*t);
    };
    for(auto& tri:m.tris) {
        V3 a=planished(tri.a),b=planished(tri.a+tri.e1),c=planished(tri.a+tri.e2);
        tri.a=a; tri.e1=b-a; tri.e2=c-a;
        float stain=.66f+.25f*saturate(a.y*9)+.06f*cosf(83*a.x+61*a.z);
        tri.tint=dim(tri.tint,stain);
    }
    if(!patched) return m;
    auto skin=[&](float a,float t) {
        float r=.180f+.016f*t-.006f*t*t+.0021f*cosf(32*a)*sinf(11*t);
        return planished({sinf(a)*r,.066f+.063f*t+.001f*cosf(a*19),cosf(a)*r});
    };
    std::vector<V3> patch;
    for(int j=0;j<=6;j++) for(int i=-10;i<=10;i++) patch.push_back(skin(
        .033f*i*(1-.17f*powf(fabsf((j-3)/3.f),7)),j/6.f));
    sheet(m,21,7,patch,.0036f,BRONZE,0xfbb97b);
    for(int j:{1,5}) for(int i=-8;i<=8;i+=4) {
        V3 p=skin(.033f*i,j/6.f);
        ellipsoid(m,p,{.005f,.005f,.004f},BRONZE,12,6);
        V3 q=p-V3{p.x,0,p.z}*.062f;
        post(m,q,p,.0024f,.0027f,BRONZE,11,.0003f);
        ellipsoid(m,q,{.005f,.005f,.004f},BRONZE,12,6);
    }
    tube(m,{{skin(-.22f,.52f)-.012f*Z,.0017f},{skin(-.11f,.44f)-.011f*Z,.0021f},
        {skin(-.037f,.591f)-.011f*Z,.0022f},{skin(.113f,.37f)-.011f*Z,.001f}},
        SOIL,7,0x341b16);
    return m;
}

// Broad worn boards. Roll back the outside edge under the worker's
// hand and cut a deeper hollow where metal is dragged to the stake.
void board(Mesh& m,int lane,Rng& g) {
    constexpr int n=86,top=11,cols=top+9;
    using Section=std::array<V3,cols>;
    Section prev{};
    float z=lane*.231f;
    for(int j=0;j<=n;j++) {
        float x=(2*j-float(n))*(.725f/n);
        float gouge=lane==1?expf(-sq((x+.39f)/.083f)):.08f;
        float worn=.004f+.007f*gouge+g.range(.0002f,.0027f);
        float rear=z-.113f+g.range(-.0012f,.0015f);
        float front=z+.113f-gouge*.0082f+g.range(-.003f,.001f);
        float y=.7065f-.002f*powf(fabsf(x/.725f),20);
        Section row{};
        row[0]={x,.6521f,rear+.006f};
        row[1]={x,.6571f,rear};
        row[2]={x,y-.009f,rear};
        row[3]={x,y-.0031f,rear+.002f};
        for(int i=0;i<=top;i++) {
            float t=float(i)/top;
            row[4+i]={x,y-gouge*t*t*.0041f,mix(rear+.008f,front-worn,t)};
        }
        row[5+top]={x,y-.48f*worn,front-.25f*worn};
        row[6+top]={x,y-worn*1.42f,front};
        row[7+top]={x,.659f,front-.0009f};
        row[8+top]={x,.6521f,front-.007f};
        if(j==0||j==n) for(auto& p:row) p.x+=g.range(-.003f,.003f);
        for(int i=0;i<cols;i++) {
            int k=(i+1)%cols;
            if(j>0) {
                V3 p=(row[i]+prev[k])*.5f;
                float d=sqrtf(sq(p.x+.48f)+sq(p.z+.073f));
                float burn=expf(-sq(d/.191f))*(.85f+.12f*sinf(199*p.z+56*p.x));
                Tint c=dim(lane==-1?0xad845d:lane?0xb98a63:0xc6a176,(1-burn)*g.range(.903f,1.11f));
                m.quad(prev[i],prev[k],row[k],row[i],WOOD,c);
            }
            if(j==0||j==n) m.tri({x,.68f,z},row[j?i:k],row[j?k:i],WOOD,dim(0xbf906b,g.range(.78f,1)));
        }
        prev=row;
    }
}

Mesh bench() {
    Mesh m;
    Rng g(seed+722);
    // Splayed legs, crossheads and tenoned long stretcher.
    for(float side:{-1,1}) {
        float x=side*.521f;
        for(float sign:{-1,1}) {
            float z=sign*.237f;
            beam(m,{x,-.008f,z+.048f*sign},{x,.554f,z+.006f*sign},.098f,.103f,WOOD,.009f);
            block(m,{x,.599f,z},{.063f,.111f,.065f},WOOD,.004f,0x845638);
            post(m,{x-.064f,.579f,z},{x+.063f,.579f,z},.011f,.012f,DARK_WOOD,11);
            beam(m,{x,.354f,z},{x-side*.181f,.652f,z},.051f,.056f,WOOD,.005f,0x926845);
            post(m,{x-.059f,.387f,z},{x+.061f,.387f,z},.009f,.009f,DARK_WOOD,10);
            block(m,{x,.225f,sign*.33f},{.061f,.061f,.098f},DARK_WOOD,.003f,0x996649);
            post(m,{x-.052f,.226f,sign*.263f},{x+.054f,.226f,sign*.263f},.008f,.009f,DARK_WOOD,11);
        }
        beam(m,{x,.225f,-.354f},{x,.225f,.354f},.083f,.086f,WOOD,.006f,0xbb9267);
        beam(m,{x,.596f,-.344f},{x,.596f,.344f},.113f,.111f,WOOD,.007f,0xc7aa8b);
        beam(m,{x+side*.074f,.167f,0},{x+side*.087f,.307f,0},.027f,.034f,DARK_WOOD,.003f,0x845737,Z);
        block(m,{x+side*.066f,.225f,0},{.133f,.057f,.047f},WOOD,.004f,0x955f3e);
    }
    beam(m,{-.492f,.225f,0},{.492f,.225f,0},.083f,.092f,WOOD,.007f);
    for(int j=-1;j<=1;++j) {
        float z=j*.231f;
        board(m,j,g);
        for(int s:{-1,1}) post(m,{s*.521f,.632f,z},{s*.521f,.707f,z},.012f,.013f,DARK_WOOD,11);
    }
    for(int i=0;i<87;i++) {
        float x=g.range(-.671f,-.087f),z=g.range(-.288f,.288f);
        if(sq(x+.48f)+sq(z+.073f)<.033f) continue;
        float angle=g.range(-.74f,.62f);
        V3 a{x,.7067f,z},v{cosf(angle),0,sinf(angle)};
        tube(m,{{a,.00032f},{a+v*.012f,.00123f},{a+v*g.range(.027f,.058f),.00027f}},
            DARK_WOOD,5,0x64442b);
    }
    return m;
}

Mesh repairs() {
    Mesh m;
    append(m,pan(true),at(-.013f,0,.074f)*rotY(.16f));
    append(m,pan(false),at(.439f,0,-.086f)*rotY(-.79f)*scale(.86f));
    // Round-faced stake bedded in a short, iron-bound timber block.
    V3 foot{-.48f,0,-.073f};
    lathe(m,foot,{{0,.169f},{.014f,.174f},{.216f,.156f},
        {.224f,.148f}},BARK,36,0x55443b);
    Rng g(seed+431);
    for(int j=0;j<54;j++) {
        float a=TAU*(j+g.range(-.43f,.43f))/54;
        V3 normal{sinf(a),0,cosf(a)},side=cross(Y,normal);
        float d=g.range(.0012f,.0051f);
        V3 p=foot+normal*.174f+Y*.014f;
        V3 q=foot+normal*.155f+Y*.214f;
        tube(m,{{mix(p,q,g.range(0,.221f)),.0013f},{mix(p,q,.26f)+side*g.range(-.009f,.006f),d},
            {mix(p,q,.51f)-side*g.range(-.004f,.012f),d*.77f},
            {mix(p,q,.71f)+side*g.range(-.003f,.009f),d*.94f},
            {mix(p,q,g.range(.74f,1)),.0011f}},BARK,7,dim(0x896147,g.range(.43f,1)));
        if(j%3==0) {
            float r=g.range(.043f,.114f);
            tube(m,{{foot+Y*.224f+normal*r,.0006f},
                {foot+Y*.224f+normal*(r+.021f)+side*.002f,.00144f},
                {q+Y*.009f,.0006f}},SOIL,5,0x291811);
        }
    }
    for(float y:{.042f,.175f}) {
        float r=.176f-.085f*y;
        lathe(m,{-.48f,y,-.073f},{{0,r},{.026f,r-.002f},{.027f,r-.011f},
            {0,r-.009f}},IRON,36,0x867c71);
        for(int j=0;j<6;j++) {
            float a=j*TAU/6;
            ellipsoid(m,{-.48f+r*sinf(a),y+.012f,-.073f+r*cosf(a)},
                {.006f,.006f,.006f},IRON,9,5);
        }
    }
    lathe(m,foot+Y*.214f,{{0,.048f},{.014f,.052f},{.022f,.046f},{.079f,.039f},
        {.096f,.044f},{.111f,.056f},{.121f,.074f},{.13f,.085f},
        {.143f,.094f},{.153f,.094f},{.162f,.091f},{.17f,.085f},
        {.178f,.074f},{.186f,.058f},{.192f,.024f},{.193f,.009f}},IRON,48,0xb2a495);
    for(int j=0;j<3;j++) {
        Mesh wedge;
        block(wedge,{0,.225f,.049f},{.017f,.018f,.013f},WOOD,.002f,0xa06a38);
        append(m,wedge,translate(foot)*rotY(TAU*j/3));
    }
    // Forged eye surrounds an oval haft. A hardwood wedge locks the
    // protruding split. The face lies flat while the peen rises clear.
    V3 centre{-.277f,.036f,.175f};
    Mesh handle;
    lathe(handle,{},{{-.372f,.012f},{-.365f,.019f},{-.34f,.022f},
        {-.305f,.021f},{-.249f,.018f},{-.204f,.016f},{-.112f,.017f},
        {-.066f,.022f},{-.045f,.023f},{-.033f,.017f},{.032f,.018f},
        {.042f,.019f},{.046f,.015f}},WOOD,26,0x99765a);
    for(int i=0;i<6;i++) bead(handle,-.345f+i*.0069f,.0216f,.0037f,LEATHER,0x5c3728,23);
    auto axis=translate(centre)*rotY(.067f)*rotZ(-1.535f);
    append(m,handle,axis*scale({.86f,1,1.034f}));
    Mesh eye;
    lathe(eye,{},{{-.034f,.023f},{-.031f,.031f},{-.021f,.034f},
        {.024f,.034f},{.031f,.03f},{.034f,.023f},{.034f,.017f},
        {.028f,.016f},{-.026f,.016f},{-.034f,.017f}},IRON,32,0x89786e);
    append(m,eye,axis*scale({.96f,1,1.16f}));
    block(m,point(axis,{0,.046f,0}),{.009f,.004f,.028f},DARK_WOOD,.001f,0x66341d);
    Mesh head;
    lathe(head,{},{{-.094f,.031f},{-.091f,.036f},{-.071f,.034f},
        {-.054f,.026f},{-.036f,.022f},{-.025f,.024f}},IRON,26,0x928476);
    lathe(head,{},{{.026f,.023f},{.041f,.023f},{.062f,.021f},
        {.08f,.017f},{.093f,.011f},{.097f,.005f}},IRON,20,0x89796b);
    append(m,head,translate(centre)*rotY(.067f)*rotX(PI/2));
    for(int j=0;j<4;j++) {
        Mesh blank;
        float size=g.range(.049f,.074f);
        slab(blank,{-size,0,.041f},{size,0,.043f},{size-.004f,0,-.037f},
            {-.83f*size,0,-.046f},.004f,BRONZE,.00086f,dim(0xc39a65,g.range(.61f,1)));
        append(m,blank,at(.366f+.03f*j,.004f+j*.00396f,.196f)*rotY(g.range(-.24f,.26f)));
    }
    for(int i=0;i<6;i++) {
        V3 p{.518f+g.range(.025f,.107f),.0047f,.172f+i*.017f};
        V3 tip=p+V3(g.range(.019f,.04f),-.002f,g.range(-.019f,.019f));
        post(m,p,tip,.0031f,.0027f,BRONZE,11);
        ellipsoid(m,p,{.0051f,.0051f,.0051f},BRONZE,11,5);
    }
    return m;
}

struct Fires {
    World& w;
    Scene& s;
    MeshId lampId=NONE,dishId=NONE,standId=NONE,tripodId=NONE,bowlId=NONE;
    MeshId tongues[9]{NONE,NONE,NONE,NONE,NONE,NONE,NONE,NONE,NONE};
    void put(Name label,Mesh m,Affine f) {
        s.place(s.addMesh(label,std::move(m)),f);
    }
    void light(V3 p,float radius,float power,float day=0) {
        s.lamps.push_back({p,radius,V3(1,.35f,.054f)*power,day});
    }
    void plume(V3 p,float height,float radius,float density,Rng& g,bool lamp=false) {
        float wind=lamp?g.range(.203f,.415f):g.range(.261f,.594f);
        s.plumes.push_back({p,height,breeze*(height*wind),radius,density,
            (lamp?-1:1)*g.range(1,217)});
    }
    // The sampled transforms stretch and shear the moving gas, with a
    // common root fixed to the wick. Short tongues peel off at the side.
    void flame(Name label,V3 p,float r,float h,bool dusk,bool oil,Rng& g) {
        int type=oil?0:1+g.index(8);
        auto& mesh=tongues[type];
        if(mesh==NONE) mesh=s.addMesh("effects.tongue",tongue(type));
        // Take each stem back down into its fuel, including over the
        // spaces between crossed sticks. Hold the moving tip in place
        // as the lower skin reaches the bed. The wick already touches.
        float seat=oil||label=="effects.forge-fire"?0:
            label=="effects.altar-fire"?.020f:label=="effects.hearth-fire"?.046f:
            label=="effects.kiln-fire"?.039f:label=="effects.gate-fire"?.018f:.032f;
        auto id=s.place(mesh,translate(p-Y*seat),dusk?EMITTER:INHERIT,WHITE,{},label);
        float a=g.range(-PI,PI),wander=oil?.79f:1.f;
        std::array<Affine,40> frames;
        for(unsigned i=0;i<frames.size();i++) {
            float q=TAU*i/frames.size();
            float lift=wander*(.251f*sinf(3*q+a)+.207f*cosf(2*q)+.143f*sinf(5*q+a));
            float width=r*(1-.53f*lift+.12f*sinf(q)+.079f*sinf(6*q+a));
            float tilt=.052f+.14f*sinf(q+a)+.094f*cosf(5*q);
            float gust=wander*(.16f+.146f*cosf(3*q)+.163f*sinf(q));
            V3 axis=breeze*gust+V3(.88f,0,-.47f)*(tilt*wander)+Y*(1+lift);
            Affine f=rotY(a+.74f*sinf(2*q)+.45f*sinf(q)+.193f*cosf(4*q+a));
            frames[i]={f.x*width,axis*h+Y*seat,f.z*(width*(.96f+.178f*sinf(4*q))),{}};
        }
        s.animate(id,frames,g.range(.84f,1.73f),g.range(-PI,PI));
    }
    void fire(Name label,V3 p,float r,float h,bool dusk,Rng& g) {
        int count=h>.39f?23:h>.24f?17:h>.125f?12:6;
        for(int i=0;i<count;i++) {
            float d=i?g.range(.13f,.91f):0,a=g.range(0,TAU);
            float width=r*g.range(.111f,.243f)*(1-.39f*d);
            V3 root=p+V3(cosf(a),0,sinf(a))*(r*d);
            flame(label,root,width,h*(1-.72f*d)*g.range(.68f,1.21f),dusk,false,g);
        }
    }
    void brazierAt(Anchor anchor,bool gate=false,float landing=0,float output=0) {
        Rng g(seed+int(anchor.p.x+180)*241);
        if(bowlId==NONE) {
            tripodId=s.addMesh("effects.tripod",tripod());
            bowlId=s.addMesh("effects.brazier",brazier());
        }
        float x=anchor.p.x;
        float scaleY=landing?landing:gate?.61f:g.range(.94f,1.06f);
        float k=landing?landing*.87f:gate?.48f:1.f;
        float yaw=g.range(-.64f,.71f);
        if(x==0||x==32||x==127) yaw-=.16f; // clear the last coping joint
        Affine f=translate(anchor.p)*rotY(yaw)*scale({k,scaleY,k});
        s.place(tripodId,f,INHERIT,dim(WHITE,g.range(.61f,1)));
        s.place(bowlId,f,INHERIT,dim(WHITE,g.range(.72f,1)));
        V3 base=point(f,{.014f,1.406f,.032f});
        float heat=landing?output:gate?(anchor.p.y>80?2.45f:1.66f):
            x==-58?.93f:x==-24?3.74f:x==0?6.17f:x==32?4.34f:x==35?.67f:
            x==58?2.41f:x==91?2.67f:x==127?1.67f:2.39f;
        float size=(.72f+.092f*heat)*scaleY;
        fire(gate?"effects.gate-fire":"effects.quay-fire",base,(.157f+.011f*heat)*k,.478f*size,true,g);
        light(base+Y*(.236f*size),landing?.128f:.14f*scaleY,heat*(gate?1.74f:2.62f));
        plume(base,(gate?2.f:1.47f)*size,.132f*k,.064f,g,true);
    }
    void lampAt(Anchor a) {
        bool window=a.tag=="lamp-window", votive=a.tag=="votive";
        bool inside=a.p.y>86, sacred=a.p.y>84;
        bool civic=a.p.y>15.3f && a.p.y<15.6f && a.p.z>14 && a.p.z<82;
        if(lampId==NONE) {
            lampId=s.addMesh("effects.lamp",lamp());
            dishId=s.addMesh("effects.saucer",saucer());
        }
        Rng g(seed+int(a.p.x+240)*275+int(a.p.z+240)*321);
        float top=0;
        if(!sacred && !window) {
            if(standId==NONE) standId=s.addMesh("effects.stand",stand());
            float k=civic?1.16f:g.range(.83f,1.03f);
            top=k*.8f;
            s.place(standId,translate(a.p)*scale({1,k,1}),INHERIT,dim(WHITE,g.range(.73f,1)));
        }
        float k=votive?(a.p.z<-91.9f?1.29f:a.p.z>-91.5f?1.31f:1.443f):
            window?.94f:inside?1.55f:sacred?1.74f:civic?1.14f:g.range(.84f,1.13f);
        float yaw=a.yaw+(a.p.x>30 && a.p.x<32 && sacred?PI*.5f:0);
        Affine f=translate(a.p+Y*top)*rotY(yaw+(votive?0:g.range(-.33f,.31f)))*scale(k);
        s.place(dishId,f);
        Affine lampSeat=f*at(0,.015f,-.005f);
        s.place(lampId,lampSeat,INHERIT,dim(WHITE,g.range(.64f,.988f)));
        V3 base=point(lampSeat,tip+Y*.0023f);
        flame("effects.wick",base,(votive?.017f:.011f)*k,(votive?.092f:.062f)*k,!inside,true,g);
        float power=votive?.22f*k*k:window?g.range(.146f,.393f):inside?.37f:sacred?.39f:civic?.154f:.084f;
        light(base+Y*(.036f*k),(window?.032f:.026f)*k,power,votive?.21f:inside?.072f:0);
        // In the draught between the two open shutters the oil gives
        // off a small wisp. Keep the pool of scattered light inside.
        if(window) s.plumes.push_back({base-Y*.037f,.898f,breeze*.083f,
            .037f,.034f,-g.range(1,217)});
        if(votive) s.plumes.push_back({base,.46f,breeze*.055f,.021f,.017f,g.range(1,217)});
    }
    void shrine() {
        put("effects.trestle",trestle(),translate(threshold));
        lampAt({"votive",threshold+V3{-.018f,1.64f,-.306f},PI*.5f-.147f});
        lampAt({"votive",threshold+V3{ .024f,1.64f,-.003f},PI*.5f+.203f});
        lampAt({"votive",threshold+V3{ .011f,1.64f, .303f},PI*.5f+.162f});
    }
    // These floor-standing lights are inland of the mooring line.
    // A pair picks out the jambs. Leave the cart route and the long
    // east-west passage on the apron clear.
    void landings() {
        brazierAt({"landing",{-15,1.5f,146.61f}},false,.871f,3.92f);
        brazierAt({"landing",{19,1.5f,146.61f}},false,.745f,2.57f);
        brazierAt({"landing",{48,1.5f,146.61f}},false,.582f,.89f);
        brazierAt({"landing",{-15,1.5f,138.38f}},false,.71f,2.68f);
        brazierAt({"landing",{-5,1.5f,138.38f}},false,.759f,3.13f);
    }
    void forge(V3 site) {
        Rng g(seed+96);
        Affine base=translate(site);
        put("effects.forge",furnace(),base);
        for(float side:{-1,1})
            put("effects.bellows",bellows(side<0?.181f:.239f),base*rotY(-PI*.5f+side*TAU/16));
        Affine table=base*at(1.875f,0,-.228f)*rotY(PI*.49f);
        put("effects.bench",bench(),table);
        put("effects.repairs",repairs(),table*at(0,.7065f,0));
        V3 bed=site+Y*.614f;
        fire("effects.forge-fire",bed,.199f,.309f,false,g);
        light(bed+Y*.125f,.103f,1.48f,.354f);
        plume(bed+.061f*Y,15.8f,.116f,.217f,g);
    }
    void kiln(V3 flue) {
        Rng g(seed+11+int(flue.x)*61);
        float side=flue.x>102?1:-1;
        V3 mouth=V3(sinf(1.378f)*side,0,cosf(1.378f));
        V3 bed=flue-Y*1.357f+.314f*mouth;
        Mesh embers;
        // Bank the hottest embers back under the crossing billet. A
        // scatter comes forward between the stoking logs at the mouth.
        V3 across=cross(Y,mouth);
        for(int i=0;i<132;i++) {
            float a=g.range(0,TAU),d=sqrtf(g.unit()),r=g.range(.014f,.043f);
            V3 p=across*(.219f*d*sinf(a))+mouth*(.257f*d*cosf(a)-.063f);
            p.y=g.range(-.018f,.041f)-d*d*.027f;
            if(i>=82) {
                float length=g.range(.09f,.384f);
                p=mouth*length+across*((i%2?1:-1)*g.range(.046f,.106f))-
                    Y*(g.range(-.008f,.021f)+length*.112f);
            }
            coal(embers,g,translate(p)*rotY(a)*scale({r,.73f*r,.71f*r}),i<108||g.chance(.29f),false);
        }
        for(int j=0;j<22;j++) {
            V3 root=mouth*g.range(-.122f,.291f)+across*g.range(-.173f,.148f);
            root+=Y*(.016f-.142f*dot(root,mouth)+g.range(-.011f,.009f));
            clinker(embers,g,root-.043f*across,root+across*g.range(.023f,.097f)+
                mouth*g.range(-.061f,.103f),g.range(.009f,.027f));
        }
        put("effects.kiln",std::move(embers),translate(bed));
        fire("effects.kiln-fire",bed-.061f*mouth,.157f,.231f,false,g);
        fire("effects.kiln-fire",bed+.163f*mouth-.061f*across-.026f*Y,.054f,.121f,false,g);
        light(bed+Y*.142f,.093f,1.14f,.283f);
        // Light admitted between two stoking logs catches the underside
        // of the crossing billet, the lip and the near face of each log.
        light(bed+.292f*mouth+.039f*Y-.061f*across,.039f,.472f,.388f);
        plume(flue-.048f*Y,side>0?19.4f:12.8f,.069f,.313f,g);
    }
    void hearth(V3 p) {
        bool altar=p.y>80;
        bool potter=p.x>=86 && p.x<=118 && p.z>4 && p.z<124;
        // Only a fraction of the cooking hearths are lit at this hour.
        // Tie selections to actual courts so partial builds agree.
        auto near=[&](float x,float z){return fabsf(p.x-x)<.65f && fabsf(p.z-z)<.65f;};
        if(!altar && !near(-88,-112) && !near(-43,-68) && !near(-137,-5) &&
           !near(-58,-6) && !near(-163,60) && !near(-80,90) && !near(20,9) &&
           !near(36,91) && !near(182,-68) && !near(129,9) &&
           !near(94,17) && !near(110,80)) return;
        Rng g(seed+int(p.x+200)*547+int(p.z+200)*73);
        Mesh embers;
        for(int i=0;i<(altar?118:106);i++) {
            float a=g.range(0,TAU),d=sqrtf(g.unit()),r=g.range(.017f,.048f);
            if(!altar) r*=g.range(.39f,.86f);
            float x=cosf(a)*d*(altar?.476f:.174f);
            float z=sinf(a)*d*(altar?.235f:.174f);
            float jitter=g.range(-.009f,.015f);
            float h=jitter-(potter?.043f:.067f)-.026f*d*d;
            if(altar) {
                // Follow the raked surface built by the acropolis mason.
                auto sq=[](float v){return v*v;};
                float u=sq(x/.901f)+sq(z/.546f);
                float ripple=.008f*sinf(22*x-7*z)+.005f*sinf(54*z+24*x)+.002f*sinf(75*x-52*z);
                h=-.108f+.118f*sq(1-.63f*u)+ripple+.32f*r+.18f*jitter;
            }
            coal(embers,g,at(x,h,z)*rotY(g.range(0,PI))*scale({r,.78f*r,.74f*r}),
                 g.chance(altar?.78f:.67f),false);
        }
        if(!altar) for(int j=0;j<14;j++) {
            float a=g.range(-PI,PI),d=g.range(.025f,.132f);
            V3 centre=V3{d*cosf(a),potter?-.031f:-.049f,d*sinf(a)};
            V3 dir{sinf(a),g.range(-.117f,.213f),-cosf(a)};
            clinker(embers,g,centre-dir*g.range(.018f,.061f),centre+dir*g.range(.034f,.102f),
                    g.range(.007f,.018f));
        }
        put(altar?"effects.altar":"effects.coals",std::move(embers),translate(p));
        V3 bed=p+Y*(altar?.022f:potter?-.045f:-.063f);
        light(p+.053f*Y,.071f,altar?.49f:.57f,altar?.151f:.334f);
        if(altar) {
            fire("effects.altar-fire",bed-.038f*X,.067f,.092f,false,g);
            fire("effects.altar-fire",bed+.077f*X+.022f*Z,.041f,.067f,false,g);
            plume(p+.044f*Y,3.65f,.049f,.177f,g);
        }
        else {
            fire("effects.hearth-fire",bed,.126f,g.range(.164f,.249f),false,g);
            float density=g.range(.117f,.231f);
            float radius=g.range(.059f,.107f);
            plume(p+.041f*Y,g.range(7.1f,21.8f),radius,density,g);
            auto label="effects-court-"+std::to_string(int(roundf(p.x)));
            w.view(label,p+V3{4.6f,11.2f,6.82f},p+V3{-.92f,5.6f,-1.01f},57,7);
        }
    }
};

struct View {V3 eye,aim;float field;};
void inspect(World& w) {
    auto group=[&](std::string subject,V3 p,int light,View a,View b,View c,View d) {
        auto view=[&](std::string which,View v){
            w.view("effects-"+subject+"-"+which,p+v.eye,p+v.aim,v.field,light);
        };
        view("face",a); view("oblique",b); view("join",c); view("detail",d);
    };
    V3 quay{0,1.5f,149};
    group("tripod",quay,8,
        {{1.46f,1.41f,2.92f},{-.138f,.9f,0},38},{{2.71f,2.72f,1.73f},{0,.91f,0},39},
        {{.67f,.177f,.922f},{.27f,.243f,.244f},46},{{.53f,1.18f,.664f},{.214f,1.18f,.084f},31});
    group("brazier",quay,8,
        {{0,1.67f,1.65f},{0,1.5f,0},37},{{.827f,2.102f,.884f},{0,1.443f,0},41},
        {{.459f,1.013f,.716f},{0,1.223f,.203f},22},{{.87f,1.586f,.31f},{.356f,1.318f,.121f},34});
    group("quay",quay,8,
        {{0,3.4f,39},{2,1.05f,-1},25},{{12,1.622f,7},{-.09f,1.002f,0},17},
        {{.34f,1.86f,.444f},{0,1.445f,0},46},{{.098f,1.745f,1.17f},{0,1.734f,0},46});
    V3 forge{95.8f,1.5f,138.5f};
    group("forge",forge,1,
        {{0,2.1f,4.3f},{.33f,.5f,0},36},{{-3.52f,2.18f,2.07f},{.12f,.51f,0},41},
        {{.94f,.358f,1.56f},{0,.297f,.143f},39},{{.632f,1.481f,.689f},{0,.557f,.052f},36});
    group("bellows",forge,1,
        {{-2.71f,1.384f,.248f},{-.95f,.48f,0},44},{{-1.65f,1.158f,1.532f},{-.965f,.52f,.034f},36},
        {{-.856f,.75f,.807f},{-.631f,.548f,.241f},29},{{-1.949f,.967f,.583f},{-1.281f,.59f,.529f},35});
    group("bench",forge,1,
        {{4.39f,1.19f,-.25f},{1.877f,.493f,-.219f},32},{{.454f,1.613f,1.378f},{1.915f,.523f,-.263f},38},
        {{1.183f,.192f,1.029f},{1.826f,.235f,.225f},32},{{2.483f,.716f,.843f},{1.856f,.531f,.264f},33});
    group("repairs",forge,1,
        {{3.597f,1.619f,-.226f},{1.85f,.806f,-.236f},32},{{2.842f,1.631f,.619f},{1.88f,.809f,-.121f},37},
        {{2.402f,1.48f,.633f},{1.921f,.785f,.161f},34},{{2.704f,.938f,-.288f},{2.093f,.81f,-.202f},29});
    group("kiln",{106.58f,21.26f,30.16f},1,
        {{2.76f,-.51f,.45f},{-.027f,-.63f,-.019f},56},{{1.61f,1.53f,1.28f},{.11f,-.89f,0},52},
        {{1.64f,-1.23f,.129f},{.727f,-1.283f,.106f},33},{{.191f,.66f,-.327f},{.016f,-.028f,-.005f},42});
    group("hearth",{-163.2412f,16.91f,60.2834f},1,
        {{2.746f,1.226f,.64f},{.06f,.56f,0},55},{{-.62f,2.294f,1.737f},{0,.043f,0},39},
        {{.798f,.239f,-.971f},{-.063f,.01f,.003f},37},{{.64f,.878f,.336f},{.03f,.012f,0},27});
    group("altar",{110,85.18f,-79},1,
        {{.34f,.41f,4.391f},{0,.107f,0},36},{{2.75f,1.45f,2.59f},{0,-.07f,0},36},
        {{.217f,.71f,1.13f},{0,.016f,0},32},{{.417f,.363f,.525f},{0,.053f,0},33});
    group("naos",{58.55f,86.62f,-91},1,
        {{3.2f,.24f,0},{0,-.218f,0},31},{{1.958f,.694f,1.579f},{0,-.064f,0},34},
        {{.478f,.072f,.87f},{.012f,.105f,.55f},34},{{.474f,.298f,.592f},{.063f,.082f,.563f},33});
    group("trestle",threshold,2,
        {{2.44f,.998f,.133f},{0,.936f,0},49},{{-1.06f,2.13f,1.43f},{0,1.611f,.004f},38},
        {{.211f,.264f,.904f},{.151f,.193f,.408f},52},{{.75f,1.66f,.36f},{.143f,1.526f,.368f},35});
    w.view("effects-from-court",{123,88.1f,-57},threshold+Y*1.744f,4,2);
    w.view("effects-by-leaf",{88.98f,87.13f,-90.742f},threshold+Y*1.722f,28,2);
    w.view("effects-outward",{85.02f,86.342f,-90.142f},threshold+Y*.958f,47,2);
    w.view("effects-dedication",{66.1f,87.46f,-90.71f},{58.55f,88.809f,-91},56,2);
    w.view("effects-stoke",{94.86f,2.369f,138.723f},{95.561f,2.129f,138.6f},38,1);
    w.view("effects-rake",{95.32f,2.573f,139.082f},{95.832f,2.157f,138.614f},31,1);
    w.view("effects-firebox",{107.73f,20.066f,30.357f},{106.93f,19.983f,30.197f},24,1);
    w.view("effects-lowbox",{96.34f,14.59f,93.895f},{97.057f,14.527f,93.784f},26,1);
    w.view("effects-upper-vent",{109.21f,22.41f,31.08f},{106.58f,21.49f,30.16f},39,1);
    w.view("effects-lower-vent",{94.7f,17,94.73f},{97.42f,16.04f,93.71f},39,1);
    group("lamp",{94.56f,85.491f,-117.092f},8,
        {{0,.266f,.893f},{0,.089f,0},31},{{.472f,.648f,.363f},{0,.067f,0},31},
        {{.338f,.077f,.414f},{0,.033f,.045f},26},{{.167f,.273f,.321f},{0,.143f,.142f},45});
    group("stand",{15.229f,15.534f,64.69f},8,
        {{-2.126f,.688f,-.06f},{0,.517f,0},35},{{-1.654f,1.412f,1.143f},{0,.608f,0},34},
        {{-.571f,.261f,.357f},{0,.114f,0},31},{{-.43f,1.135f,.314f},{0,.941f,0},29});
    group("home",{60.3741f,12.3186f,91.7343f},8,
        {{.78f,1.04f,-1.7f},{0,.478f,0},42},{{-.83f,1.361f,-1.251f},{0,.48f,0},41},
        {{.49f,.236f,-.478f},{0,.1f,0},32},{{.413f,1.07f,-.308f},{0,.812f,0},36});
    group("gate",{44.915f,85.302f,-46.95f},8,
        {{3.09f,1.02f,9.308f},{3.09f,1.13f,0},36},{{1.668f,1.678f,.81f},{0,.098f,0},49},
        {{.742f,.103f,.239f},{0,.104f,0},28},{{.698f,1.051f,.558f},{0,.836f,0},39});
    group("porch",{50.96f,43.13f,-15.14f},8,
        {{-2.96f,.575f,12.f},{-2.96f,.647f,0},28},{{-1.76f,1.19f,.49f},{0,.312f,0},51},
        {{-.641f,.222f,.476f},{0,.06f,0},31},{{-.624f,.91f,.424f},{0,.873f,0},45});
    group("window",{35.905f,3.672f,132.752f},8,
        {{0,.497f,2.27f},{0,.393f,0},39},{{-.185f,.428f,-.832f},{0,.174f,0},46},
        {{.015f,.135f,.383f},{0,.057f,.053f},37},{{.119f,.179f,.411f},{0,.053f,0},29});
    for(int light:{1,8}) {
        w.view(light==1?"effects-nozzle-day":"effects-nozzle-dusk",
               {94.71f,85.783f,-116.91f},{94.573f,85.597f,-116.964f},39,light);
        w.view(light==1?"effects-bowl-day":"effects-bowl-dusk",
               {.8f,3.79f,1.29f+149},{0,2.96f,149},36,light);
    }
    w.view("effects-town-gold",{-262,126.5f,-166},{-139,25,68},52,7);
    w.view("effects-town-hill",{-31,20,195},{-35,24,24},18,8);
    w.view("effects-town-gateway",{55,3.35f,244},{49,57,-31},23,8);
    w.view("effects-town-water",{55,3.35f,244},{16,.54f,152},14,8);
    w.view("effects-town-alley",{35.8f,3,141.8f},{35.8f,3.59f,133},26,8);
    w.view("effects-town-deck",{123,3.8f,185.5f},{114.8f,2.13f,169},19,8);
    w.view("effects-plume-forge",{98,3.71f,150.1f},{95,5.65f,137.5f},39,1);
    w.view("effects-plume-kiln",{114,26,38},{106,24,30},38,1);
    w.view("effects-plume-court",{-157.36f,23.6f,65.55f},{-164,20.4f,59.4f},38,7);
    w.view("effects-plume-altar",{113.1f,86.73f,-75.52f},{109.84f,86.38f,-79.4f},42,1);
    w.view("effects-potters-fire",{111.34f,17.28f,80.63f},{110.494f,16.591f,80.414f},44,1);
    w.view("effects-potters-kiln",{95.78f,14.60f,93.841f},{96.795f,14.54f,93.82f},33,1);
    w.view("effects-landing-face",{-8.98f,3.71f,158.11f},{-11.26f,2.98f,143.29f},25,8);
    w.view("effects-landing-oblique",{-18.87f,4.41f,149.44f},{-14.33f,2.24f,146.92f},36,8);
    w.view("effects-landing-join",{-14.11f,1.799f,147.63f},{-15,1.574f,146.61f},27,8);
    w.view("effects-landing-detail",{-13.76f,3.38f,146.26f},{-15,2.693f,146.61f},34,8);
    w.view("effects-jamb-face",{-10.12f,3.21f,147.44f},{-10,3.65f,136},45,8);
    w.view("effects-jamb-oblique",{-4.69f,3.06f,142.21f},{-5.52f,2.293f,138.38f},38,8);
    w.view("effects-east-light",{18.481f,3.93f,153.1f},{19,2.17f,146.7f},35,8);
    w.view("effects-end-light",{49.321f,3.52f,152.54f},{48,2.11f,146.74f},36,8);
    w.view("effects-water-gate",{54.6f,4.1f,243},{-9.77f,3.14f,144},6.34f,8);
    w.view("effects-oil-level",{36.079f,3.785f,132.985f},{35.919f,3.75f,132.832f},32,8);
    w.view("effects-smoulder",{96.488f,14.532f,93.813f},{96.98f,14.49f,93.776f},24,1);
    w.view("effects-quay-cross",{1.88f,3.32f,147.285f},{.01f,2.92f,149},33,8);
    w.view("effects-gate-view",{-13.7f,2.41f,143.8f},{-14.65f,2.22f,138.64f},36,8);
    w.view("effects-eastern-quay",{45.35f,3.35f,154.96f},{47.5f,2.21f,146.68f},24,8);
    w.view("effects-goods",{23.73f,3.06f,149.66f},{18.56f,2.36f,147.36f},31,8);
    auto table=translate(forge)*at(1.875f,0,-.228f)*rotY(PI*.49f);
    auto onBench=[&](Name view,V3 eye,V3 centre,float fov) {
        w.view(view,point(table,eye),point(table,centre),fov,1);
    };
    onBench("effects-rail",{.978f,.327f,.243f},{.559f,.235f,.041f},42);
    onBench("effects-pin",{.94f,.438f,.552f},{.525f,.558f,.224f},38);
    onBench("effects-strike",{-.186f,1.25f,.575f},{-.396f,.769f,.111f},37);
    onBench("effects-haft",{-.162f,.864f,.41f},{-.295f,.742f,.179f},34);
    onBench("effects-stake",{-.859f,1.184f,.212f},{-.478f,.916f,-.076f},47);
    onBench("effects-pan",{.107f,.908f,.565f},{.022f,.809f,.247f},37);
}

void build(World& w) {
    Fires f{w,w.s};
    for(const auto& a:w.anchors) {
        if(a.tag=="hearth") f.hearth(a.p);
        else if(a.tag=="forge") f.kiln(a.p);
        else if(a.tag=="lamp-window") {
            auto near=[&](float x,float z){
                return fabsf(a.p.x-x)<.61f && fabsf(a.p.z-z)<.61f && cosf(a.yaw)>.96f;
            };
            if(near(-101,-116)||near(-50,-103)||near(-50,-24)||near(-156,114)||
               near(-57,114)||near(-56,126)||near(-42,127)||near(-50,133)||
               near(65,4)||near(14,87)||near(26,100)||near(40,100)||near(20,113)||
               near(36,133)||near(68,133)||near(73,132)||near(166,127)) f.lampAt(a);
        } else if(a.tag=="lamp") {
            if(a.p.x>58 && a.p.x<59 && a.p.z==-91) f.shrine();
            if(a.p.y==1.5f && a.p.z>=149) {
                f.brazierAt(a);
                if(a.p.x==0) f.landings();
                if(a.p.x==91) f.forge({95.8f,1.5f,138.5f});
            } else if(a.p.x>42 && a.p.x<54 && a.p.z<0 && a.p.y>42)
                f.brazierAt(a,true);
            else f.lampAt(a);
        }
    }
    // Hot sources precede dusk-only lamps for a shorter daylight loop.
    std::stable_partition(w.s.lamps.begin(),w.s.lamps.end(),[](const Lamp& l){return l.pad>0;});
    std::stable_partition(w.s.plumes.begin(),w.s.plumes.end(),[](const Plume& p){return p.phase>=0;});
    inspect(w);
}
const WorldModule module{"effects",110,build};
} // namespace
} // namespace polis
