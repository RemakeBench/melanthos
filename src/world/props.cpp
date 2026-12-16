#include "props.hpp"
#include "geom.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace polis::props {
namespace {

using geo::Knot;
using geo::Rng;
constexpr V3 up{0,1,0};
V3 radial(float angle) { return {cosf(angle),0,sinf(angle)}; }
float sq(float x) { return x*x; }
float bell(float x) { return expf(-x*x); }
Tint fade(Tint t,float factor) { return tint(untint(t)*factor); }

struct Coat { Mat mat; Tint color; float wear=0; };
struct Vertex { V3 p,n; };

// Split the face at the edge of a chip. Both the exposed clay and the
// surrounding finish share these vertices, with no overlaid decals.
void potteryFace(Mesh& m,Vertex a,Vertex b,Vertex c,Coat paint,Rng& rng) {
    if(paint.wear==0 || !rng.chance(paint.wear)) {
        m.smooth(a.p,b.p,c.p,a.n,b.n,c.n,paint.mat,paint.color);
        return;
    }
    // Use an irregular pit inside the incircle. Its outline should be
    // independent of the individual cuts between pottery rings.
    float x=length(c.p-b.p),y=length(a.p-c.p),z=length(b.p-a.p);
    V3 p=(a.p*x+b.p*y+c.p*z)/(x+y+z),n=normalize(a.n*x+b.n*y+c.n*z);
    float radius=length(cross(b.p-a.p,c.p-a.p))/(x+y+z);
    float depth=std::min(.00042f,radius*.16f);
    float scale=radius*rng.range(.50f,.95f);
    std::array<Vertex,3> edge{a,b,c};
    std::array<Vertex,6> flake;
    for(int i=0;i<3;i++) {
        Vertex e=edge[i],f=edge[(i+1)%3];
        for(int j=0;j<2;j++) {
            float t=j==0 ? 0.f : rng.range(.4f,.6f);
            V3 d=normalize(mix(normalize(e.p-p),normalize(f.p-p),t));
            float r=scale*rng.range(.55f,1.f);
            flake[i*2+j]={p+d*r-n*depth*.32f,normalize(n-d*.043f)};
        }
    }
    Tint clay=fade(paint.mat==TERRACOTTA ? 0xb56b39 : 0x753a19,rng.range(.71f,1.13f));
    for(int i=0;i<3;i++) {
        Vertex e=edge[i],f=edge[(i+1)%3],h=flake[i*2+1];
        m.smooth(e.p,f.p,h.p,e.n,f.n,h.n,paint.mat,paint.color);
        for(int j=0;j<2;j++) {
            Vertex u=flake[i*2+j],v=flake[(i*2+j+1)%6];
            Vertex anchor=j==0 ? e:f;
            m.smooth(anchor.p,v.p,u.p,anchor.n,v.n,u.n,paint.mat,paint.color);
            m.smooth(p-n*depth,u.p,v.p,n,u.n,v.n,PIGMENT,clay);
        }
    }
}

// Sections go up the exterior and back down the interior. Evaluating
// closed rings once keeps adjacent strips coincident through warps.
template<class Sample,class Surface>
void thrown(Mesh& m,int rows,int sides,Sample sample,Surface surface,Rng& rng) {
    std::vector<V3> points(rows*sides);
    for(int i=0;i<rows;i++) for(int j=0;j<sides;j++)
        points[i*sides+j]=sample(i,TAU*j/sides);
    auto at=[&](int i,int j) {return points[i*sides+(j+sides)%sides];};
    for(int i=0;i+1<rows;i++) {
        auto pair=[&](int j) {
            V3 a=at(i,j),b=at(i+1,j);
            V3 dir=normalize(b-a);
            auto smooth=[&](V3 other) {
                V3 v=normalize(other);
                return dot(dir,v)>.50f ? dir+v : dir;
            };
            V3 u=i ? smooth(a-at(i-1,j)) : dir;
            V3 v=i+2<rows ? smooth(at(i+2,j)-b) : dir;
            Vertex p{a,normalize(cross(u,at(i,j+1)-at(i,j-1)))};
            Vertex q{b,normalize(cross(v,at(i+1,j+1)-at(i+1,j-1)))};
            return std::pair{p,q};
        };
        auto [a,b]=pair(0);
        for(int j=1;j<=sides;j++) {
            auto [d,c]=pair(j);
            Coat coat=surface(i,(j-.5f)*TAU/sides);
            potteryFace(m,a,b,c,coat,rng);
            potteryFace(m,a,c,d,coat,rng);
            a=d;
            b=c;
        }
    }
    for(int i:{0,rows-1}) {
        V3 centre{};
        for(int j=0;j<sides;j++) centre+=at(i,j);
        centre=centre/sides;
        Coat coat=surface(i?i-1:i,0);
        for(int j=0;j<sides;j++)
            m.tri(centre,at(i,j+(i!=0)),at(i,j+(i==0)),coat.mat,coat.color);
    }
}

// In millimetres. Each mark colours the strip to the following sample.
// 'Wave' bends the painted line along the shoulder of black-slip vessels.
enum Mark { Plain, Line, Wave, Black, Lip, Inside };
struct Band { float y,r; Mark mark=Plain; };

constexpr Band transit[]={
    {0,14},{1,20},{6,24},{17,26},{39,29},{57,34},{68,39},{80,46},
    {110,64},{150,87},{201,115},{242,136},{286,155},{330,172},
    {372,185},{402,191},{428,193},{450,192},{464,190},{478,186},
    {493,179},{507,169},{520,156},{533,137},{543,116},{552,93},
    {561,78},{570,69},{581,63},{595,60},{612,59},{630,59},
    {646,60},{657,61},{659,62,Line},{661,62},{664,62},{673,64},
    {680,68},{684,73},{688,78,Lip},{693,81,Lip},{700,81,Lip},
    {706,77,Lip},{709,71,Lip},{710,63,Lip},{708,58,Lip},{703,55,Inside},
    {692,54,Inside},{676,52,Inside},{644,49,Inside},{610,48,Inside},
    {591,49,Inside},{571,54,Inside},{553,67,Inside},{541,91,Inside},
    {527,124,Inside},{514,146,Inside},{498,162,Inside},{478,174,Inside},
    {451,181,Inside},{412,181,Inside},{375,174,Inside},{330,161,Inside},
    {283,143,Inside},{240,124,Inside},{202,104,Inside},{153,76,Inside},
    {117,55,Inside},{87,36,Inside},{71,24,Inside},{66,15,Inside}
};

constexpr Band waterJar[]={
    {6,53},{5,68},{1,74},{0,81},{1,86,Black},{4,90,Black},{10,89,Black},
    {13,85,Black},{17,75,Black},{20,73,Black},{25,75,Black},{33,85,Black},
    {48,103,Black},{68,122},{73,126,Line},{77,129},{96,143},{121,157},
    {145,168},{171,177},{200,184},{227,187},{244,187},{248,187,Line},
    {251,187},{255,187,Black},{262,186},{267,186,Wave},{274,185},
    {281,184},{286,183,Line},{291,182},{294,181,Black},{307,176,Black},
    {319,170,Black},{332,160,Black},{344,146,Black},{355,129,Black},
    {365,105,Black},{373,84,Black},{380,74,Black},{389,69,Black},
    {399,67},{404,67,Line},{407,67},{427,69},{437,72,Black},{445,78,Black},
    {454,89,Black},{457,95,Black},{462,101,Lip},{470,101,Lip},
    {475,97,Lip},{478,91,Lip},{478,85,Lip},{475,80,Lip},{468,77,Inside},
    {450,69,Inside},{426,59,Inside},{401,57,Inside},{384,60,Inside},
    {370,72,Inside},{356,99,Inside},{337,137,Inside},{319,156,Inside},
    {294,171,Inside},{274,175,Inside},{243,177,Inside},{212,176,Inside},
    {170,167,Inside},{135,154,Inside},{96,130,Inside},{58,99,Inside},
    {42,80,Inside},{35,60,Inside}
};

constexpr Band ewer[]={
    {3,34},{2,43},{0,47},{0,53},{1,57,Black},{4,59,Black},{8,58,Black},
    {12,54,Black},{16,54},{23,61},{35,70},{53,82},{76,94},{97,102},
    {117,106},{124,107,Line},{126,107},{129,107,Black},{132,107},
    {141,107},{154,106},{161,105},{165,104,Line},{168,103},{171,102,Black},
    {181,98,Black},{193,91,Black},{205,81,Black},{216,68,Black},
    {226,53,Black},{235,44,Black},{244,39},{249,38,Line},{252,38},
    {267,38},{282,40},{291,43,Black},{299,48,Black},{303,53,Black},
    {306,58,Lip},{310,60,Lip},{315,59,Lip},{318,55,Lip},{319,50,Lip},
    {317,46,Lip},{312,44,Inside},{291,36,Inside},{270,31,Inside},
    {250,31,Inside},{233,36,Inside},{219,49,Inside},{200,76,Inside},
    {174,94,Inside},{150,100,Inside},{120,99,Inside},{96,95,Inside},
    {69,84,Inside},{46,68,Inside},{27,51,Inside},{21,37,Inside}
};

constexpr Band storeJar[]={
    {5,57},{4,69},{0,75},{0,85},{2,90,Black},{6,92,Black},{13,90,Black},
    {18,84,Black},{23,80,Black},{30,80},{38,86},{63,105},{87,121},
    {115,137},{144,150},{173,162},{201,170},{230,175},{253,177},
    {268,177},{273,177,Line},{276,177},{280,176,Black},{286,176},
    {293,175,Wave},{301,174},{308,172},{312,171,Black},{317,170},{321,168,Line},
    {324,167,Black},{339,160,Black},{353,150,Black},{367,136,Black},
    {379,119,Black},{390,98,Black},{400,82,Black},{410,76},{418,74},
    {422,74,Line},{425,74},{437,75},{450,79},{461,86,Black},{467,94,Black},
    {472,99,Lip},{479,100,Lip},{485,97,Lip},{489,91,Lip},{490,85,Lip},
    {488,80,Lip},{482,77,Inside},{457,70,Inside},{438,65,Inside},{415,64,Inside},
    {398,70,Inside},{384,88,Inside},{359,130,Inside},{335,150,Inside},
    {302,164,Inside},{264,167,Inside},{230,165,Inside},{201,159,Inside},
    {147,140,Inside},{91,111,Inside},{60,90,Inside},{36,68,Inside},{29,51,Inside}
};

constexpr Band dish[]={
    {5,34},{4,45},{0,51},{0,60},{2,64,Black},{7,63,Black},{13,55,Black},
    {17,54,Black},{21,58,Black},{24,74},{28,87},{36,101},{46,111},
    {57,119},{66,124,Line},{69,126},{72,127,Black},{81,130},{96,133},
    {101,136,Black},{103,139,Lip},{108,140,Lip},{113,138,Lip},{115,134,Lip},
    {114,130,Lip},{110,127,Black},{97,125,Black},{77,120,Black},
    {63,112,Black},{52,104,Line},{49,101},{44,94,Line},{42,90},
    {37,79},{34,65,Black},{31,48,Black},{30,33},{30,23,Black}
};


// A pulled strap is broadest where a thumb pressed it into the wall.
void grip(Mesh& m,std::initializer_list<Knot> mm,Coat coat) {
    std::vector<Knot> path,points(mm);
    for(size_t i=0;i+1<points.size();i++) {
        auto [p,r]=points[i];
        auto [q,s]=points[i+1];
        V3 prev=i ? points[i-1].p : p;
        V3 next=i+2<points.size() ? points[i+2].p : q;
        V3 mid=(p+q)*.5f+(p+q-prev-next)*.0625f;
        path.push_back({p*.001f,r*.001f});
        path.push_back({mid*.001f,(r+s)*.0005f});
    }
    path.push_back({points.back().p*.001f,points.back().radius*.001f});
    geo::tube(m,path,coat.mat,16,coat.color);
}

void handles(Mesh& m,Item item,Coat coat) {
    for(float d:{-1.f,1.f}) {
        if(item==Item::Amphora) {
            grip(m,{
                {{d*146,520,0},26},{{d*147,531,0},23},{{d*147,548,0},19},
                {{d*144,574,0},16},{{d*140,610,0},15},{{d*136,640,0},15},
                {{d*132,654,0},15},{{d*125,665,0},16},{{d*115,672,0},16},
                {{d*103,675,0},16},{{d*89,671,0},17},{{d*73,664,0},19},
                {{d*56,663,0},16}},coat);
            geo::ellipsoid(m,{d*.146f,.521f,0},{.027f,.016f,.027f},coat.mat,16,8,coat.color);
        }
        if(item==Item::Jar || item==Item::DryJar) {
            grip(m,{
                {{d*142,353,0},25},{{d*148,367,0},21},{{d*151,385,0},17},
                {{d*151,406,0},14},{{d*149,423,0},14},{{d*143,438,0},14},
                {{d*134,448,0},14},{{d*123,453,0},14},{{d*110,451,0},15},
                {{d*90,444,0},16},{{d*72,444,0},13}},coat);
        }
        if(item==Item::Hydria) {
            grip(m,{
                {{d*168,234,-66},22},{{d*192,242,-71},18},{{d*212,255,-71},15},
                {{d*226,265,-65},14},{{d*235,270,-53},13},{{d*240,272,-35},13},
                {{d*241,272,0},13},{{d*240,272,35},13},{{d*235,270,53},13},
                {{d*226,265,65},14},{{d*212,255,71},15},{{d*192,242,71},18},
                {{d*168,234,66},22}},coat);
        }
    }
    if(item==Item::Hydria) {
        grip(m,{
            {{0,340,-142},25},{{0,355,-155},20},{{0,373,-162},16},
            {{0,401,-166},14},{{0,428,-165},14},{{0,447,-161},14},
            {{0,459,-154},15},{{0,467,-143},15},{{0,470,-128},16},
            {{0,466,-114},16},{{0,457,-99},18},{{0,457,-80},13}},coat);
    }
    if(item==Item::Jug || item==Item::DryJug) {
        grip(m,{
            {{0,192,-86},18},{{0,205,-95},14},{{0,221,-102},11},
            {{0,236,-105},10},{{0,248,-106},10},{{0,266,-105},10},
            {{0,278,-101},10},{{0,287,-94},10},{{0,293,-86},11},
            {{0,296,-76},11},{{0,293,-66},11},{{0,286,-54},12},
            {{0,285,-38},9}},coat);
    }
}

Mesh vessel(Item item,unsigned style) {
    Mesh m;
    bool dry=item==Item::DryJug || item==Item::DryJar || item==Item::DryBowl;
    bool cargo=item==Item::Amphora, pitcher=item==Item::Jug || item==Item::DryJug;
    std::span<const Band> shape;
    if(cargo) shape=transit;
    else if(item==Item::Hydria) shape=waterJar;
    else if(pitcher) shape=ewer;
    else if(item==Item::Jar || item==Item::DryJar) shape=storeJar;
    else shape=dish;
    float height=std::max_element(shape.begin(),shape.end(),[](auto a,auto b) {
        return a.y<b.y;
    })->y;
    Rng rng(74931u+int(item)*500u+style);
    float phase=rng.range(0,TAU);
    auto sample=[&](int i,float a) {
        auto [y,r,mark]=shape[i];
        float v=y/height;
        float h=saturate(1.f-(height-y)/28);
        float rim=h*h;
        float lip=powf(fmaxf(sinf(a),0),12.f);
        if(pitcher) {
            float draw=saturate((v-.84f)*6.25f);
            r+=draw*(13*lip-6*bell((sinf(a)-.75f)*7));
            y+=draw*(1.8f*lip-1.2f*bell((sinf(a)-.75f)*7));
        }
        // Waviness of wet edges, and one or two missing flakes at the lip.
        float wave=sinf(a*2+phase)+.49f*sinf(a*5+phase*2);
        float loss=dry ? 0 : 3.3f*bell((1-cosf(a-phase))*185)
                             +1.9f*bell((1-cosf(a+phase-.6f))*226);
        y+=saturate(y/28)*(.56f*wave+.35f*sinf(a+v*5)) + rim*(wave-loss);
        r*=1+.0065f*wave+.003f*sinf(v*35+phase);
        r+=saturate(y/30)*(.42f*sinf(y*.24f+phase)+.18f*sinf(13*a+v*9));
        r-=loss*rim*.56f;
        if(!dry && style==1 && (mark==Wave || (i>0 && shape[i-1].mark==Wave))) {
            // Move both boundaries on the same turning profile.
            float scroll=3.9f*sinf(12*a+phase)+.66f*sinf(24*a+phase*2);
            y+=scroll;
            r+=scroll*(shape[i+1].r-shape[i-1].r)/(shape[i+1].y-shape[i-1].y);
        }
        return (radial(a)*r+up*y)*.001f;
    };
    bool figured=!cargo && !dry && style==1;
    Coat slip{CERAMIC,0x151e2a,.012f};
    Coat clay=cargo ? Coat{TERRACOTTA,0xfffcf7} : Coat{CERAMIC,0xe8c7b3};
    if(dry) clay={DRY_CLAY,0xd29f76};
    auto surface=[&](int i,float a)->Coat {
        auto [y,r,mark]=shape[i];
        if(dry) {
            float wet=.91f+.045f*cosf(y*.068f+phase);
            return {clay.mat,fade(clay.color,wet)};
        }
        if(mark==Inside) return {clay.mat,fade(clay.color,.77f)};
        if((mark==Black || mark==Line || mark==Lip || mark==Wave) && figured) {
            if(mark==Wave) return {CERAMIC,0x251d24,.023f};
            if(mark==Lip) return {CERAMIC,0x151c27,.10f};
            return slip;
        }
        if(mark==Line && (!cargo || style))
            return {CERAMIC,style ? 0x924e34u:0x6d3f2au,.04f};
        float rub=bell((y-404-13*cosf(3*a+phase))/39)+bell((y-71)/24);
        float impact=.46f+.42f*sinf(7*a+phase)+.21f*cosf(y*.043f+a*3);
        float wear=cargo ? .006f+rub*saturate(impact)*.43f : .003f;
        if(mark==Lip) return {CERAMIC,0xeac8ac,.078f};
        return {clay.mat,fade(clay.color,.96f+.032f*sinf(y*.17f+phase)),wear};
    };
    thrown(m,int(shape.size()),figured ? 84:64,sample,surface,rng);
    handles(m,item,figured ? slip : clay);
    return m;
}

void hoop(Mesh& m,V3 c,float radius,float wire,Mat mat,Tint color,int steps=54) {
    std::vector<Knot> p;
    for(int j=0;j<steps;j++) p.push_back({c+radial(TAU*j/steps)*radius,wire});
    p.push_back(p.front());
    geo::tube(m,p,mat,8,color);
}

Mesh stopper() {
    Mesh m;
    // Staved plug with an expanded head, fibres squeezed below the flange
    // and a pair of retaining turns taken over the crown.
    geo::lathe(m,{},{{.673f,.046f},{.682f,.052f},{.704f,.054f},
        {.710f,.061f},{.713f,.066f},{.721f,.066f},{.725f,.062f}},
        WOOD,36,0xd0bca2);
    hoop(m,{0,.708f,0},.060f,.0051f,SAIL,0xc0a584);
    for(int i=0;i<3;i++)
        hoop(m,{0,.664f+.0058f*i,0},.065f+.0013f*i,.0032f,ROPE,0xa57b63);
    for(float s:{-1.f,1.f}) {
        float x=s*.016f;
        geo::tube(m,{
            {{x,.667f,.063f},.003f},{{x,.676f,.070f},.003f},
            {{x,.686f,.079f},.003f},{{x,.693f,.083f},.003f},
            {{x,.701f,.083f},.003f},{{x,.710f,.079f},.003f},
            {{x,.721f,.067f},.003f},{{x,.726f,.061f},.003f},
            {{x,.728f,.054f},.003f},{{x,.728f,-.054f},.003f},
            {{x,.726f,-.061f},.003f},{{x,.721f,-.067f},.003f},
            {{x,.710f,-.079f},.003f},{{x,.701f,-.083f},.003f},
            {{x,.693f,-.083f},.003f},{{x,.686f,-.079f},.003f},
            {{x,.676f,-.070f},.003f},{{x,.667f,-.063f},.003f}},ROPE,7,0x9a7568);
    }
    geo::tube(m,{
        {{-.016f,.666f,.065f},.003f},{{-.010f,.661f,.067f},.003f},
        {{0,.665f,.071f},.003f},{{.004f,.671f,.071f},.003f},
        {{.002f,.677f,.066f},.003f},{{-.005f,.675f,.067f},.003f},
        {{-.009f,.668f,.071f},.003f},{{-.006f,.656f,.074f},.003f},
        {{.003f,.635f,.071f},.003f},{{.008f,.613f,.069f},.002f}},ROPE,7,0xbf946c);
    return m;
}


Tint cane(Rng& rng) {
    return fade(0xf9e3bd,rng.range(.64f,1.f));
}

void matting(Mesh& m,float radius,Rng& rng) {
    // Checker-weave through a circular footprint. Both sets of ends
    // disappear into the binding hoop.
    float pitch=.013f;
    int count=int(radius/pitch);
    for(int d:{-1,1}) for(int i=-count;i<=count;i++) {
        float x=pitch*i;
        float reach=sqrtf(sq(radius)-sq(x));
        int half=int((reach-.003f)/pitch);
        std::vector<Knot> p;
        auto point=[&](float z,float dy) {
            V3 base=d==1 ? V3{x,.010f,z} : V3{z,.010f,x};
            p.push_back({base+up*(d*dy),.0045f});
        };
        point(-reach,0);
        for(int j=-half;j<=half;j++) point(j*pitch,((i+j)&1)?.004f:-.004f);
        point(reach,0);
        geo::tube(m,p,ROPE,5,cane(rng));
    }
    hoop(m,{0,.010f,0},radius,.010f,ROPE,0xe1cbab);
}

void carryLoop(Mesh& m,float sign) {
    std::vector<Knot> path;
    for(int i=0;i<=20;i++) {
        float a=i*PI/20;
        V3 p{sign*(.218f+.058f*sinf(a)),.205f+.063f*sinf(a),.089f*cosf(a)};
        path.push_back({p,.010f});
    }
    geo::tube(m,path,ROPE,9,0xcda581);
    // Twined two-ply covering follows the lifted arch.
    for(int j=0;j<2;j++) {
        std::vector<Knot> wrap;
        for(int i=0;i<=130;i++) {
            float a=i*PI/130,turn=a*26+PI*j;
            V3 axis=normalize(V3{sign*.058f,.063f,0});
            V3 n=cross(axis,{0,0,1});
            V3 v=axis*sinf(a)+V3{0,0,cosf(a)};
            V3 p{sign*(.218f+.058f*sinf(a)),.205f+.063f*sinf(a),.089f*cosf(a)};
            wrap.push_back({p+(n*cosf(turn)+v*sinf(turn))*.0098f,.0033f});
        }
        geo::tube(m,wrap,ROPE,5,j ? 0xf8dcaa : 0xe7b78a);
    }
}

Mesh basket(bool freight) {
    Mesh m;
    Rng rng(freight ? 1179:12912);
    float base=freight ? .145f:.166f;
    float height=freight ? .394f:.220f;
    int stakes=freight ? 16:26;
    auto radius=[=](float v) {
        return freight ? base+.051f*v : base+.067f*sinf(1.46f*v);
    };
    auto p=[&](float a,float v,float offset=0) {
        float h=mix(.010f,height,v)+v*.0022f*sinf(3*a+.4f);
        float r=radius(v)+offset+.0013f*sinf(a*5-.5f)*v;
        return radial(a)*r+up*h;
    };
    matting(m,base,rng);
    for(int j=0;j<stakes;j++) {
        float a=TAU*j/stakes;
        std::vector<Knot> path;
        for(int k=0;k<=8;k++) {
            float v=k/8.f;
            float drift=.009f*sinf(a*4+v*7)*sinf(PI*v);
            path.push_back({p(a+drift,v),mix(.0068f,.0053f,v)});
        }
        geo::tube(m,path,ROPE,7,cane(rng));
    }
    // The weft crosses one stake outside and the next inside.
    int turns=freight ? 10:17;
    for(int i=0;i<turns;i++) {
        std::vector<Knot> path;
        int samples=4*stakes;
        float v=freight ? (.064f+(i/2)*.208f+(i%2)*.031f) : (.064f+i*.055f);
        float thick=rng.range(.0056f,.0066f);
        for(int j=0;j<samples;j++) {
            float a=TAU*j/samples;
            float d=.0119f*cosf(j*PI*.25f+PI*i);
            float dv=.006f*sinf(5*a+i*.8f)+.0018f*sinf(19*a+i);
            path.push_back({p(a,v+dv,d),thick*(1+.055f*cosf(8*a))});
        }
        path.push_back(path.front());
        geo::tube(m,path,ROPE,6,cane(rng));
    }
    // Border core bound between two diagonally running pairs of rushes.
    for(int i=-1;i<3;i++) {
        std::vector<Knot> path;
        for(int j=0;j<stakes*9;j++) {
            float a=TAU*j/(stakes*9),b=2*a*stakes+i*TAU/3;
            float t=i<0 ? 0:.0074f;
            path.push_back({p(a,1,t*cosf(b))+up*(t*sinf(b)),i<0 ? .0063f:.0047f});
        }
        path.push_back(path.front());
        geo::tube(m,path,ROPE,6,cane(rng));
    }
    // Turn the uprights over the border and tie to the row below.
    for(int j=0;j<stakes;j++) {
        float a=j*TAU/stakes;
        for(int k=0;k<2;k++) {
            std::vector<Knot> binding;
            for(int i=0;i<=12;i++) {
                float u=i/12.f;
                float b=TAU*u;
                float shift=(k-.5f)*.025f+.038f*sinf(b-.7f);
                V3 q=p(a+shift,1,.0134f*cosf(b))+up*(.023f*sinf(b)-.010f);
                binding.push_back({q,.0027f});
            }
            binding.back()=binding.front();
            geo::tube(m,binding,ROPE,5,cane(rng));
        }
    }
    if(freight) {
        // The toe rests on the mat and the jar bears on coiled packing
        // under the shoulder. Lash the pads through the loose side weave.
        for(float y:{.263f,.277f}) {
            float r=.145f+(y-.263f)*.5f;
            for(int j=0;j<3;j++) hoop(m,{0,y,0},r+.012f*j,.0075f,ROPE,cane(rng));
        }
        for(int i=0;i<8;i++) {
            float a=TAU*i/8;
            std::vector<Knot> tie;
            for(int j=0;j<14;j++) {
                float b=TAU*j/14;
                float h=.019f*sinf(b);
                tie.push_back({radial(a)*(.166f+.027f*cosf(b)+.4f*h)+up*(.270f+h),.003f});
            }
            tie.push_back(tie.front());
            geo::tube(m,tie,ROPE,6,0xbba27a);
        }
    } else {
        carryLoop(m,1);
        carryLoop(m,-1);
    }
    return m;
}


float sizeOf(Item item) {
    return item==Item::Figs ? .035f : item==Item::Onions ? .041f : .046f;
}

Mesh fruit(Item item,unsigned style) {
    Mesh m;
    bool fig=item==Item::Figs,onion=item==Item::Onions;
    float size=sizeOf(item);
    Rng rng(4376+style);
    constexpr Band figs[]={
        {-.94f,.05f},{-1,.18f},{-.92f,.44f},{-.75f,.70f},{-.50f,.90f},
        {-.23f,.99f},{.08f,.98f},{.36f,.86f},{.65f,.58f},{.89f,.32f},
        {1.1f,.15f},{1.26f,.11f},{1.29f,.09f}
    };
    constexpr Band onions[]={
        {-.90f,.09f},{-.87f,.29f},{-.74f,.59f},{-.56f,.81f},{-.29f,.95f},
        {-.05f,1.f},{.21f,.96f},{.45f,.84f},{.62f,.63f},{.73f,.43f},
        {.84f,.25f},{1.06f,.125f},{1.13f,.09f}
    };
    constexpr Band pom[]={
        {-.96f,.10f},{-.99f,.25f},{-.89f,.48f},{-.71f,.74f},{-.39f,.94f},
        {-.10f,1.f},{.24f,.97f},{.52f,.84f},{.74f,.63f},{.86f,.41f},
        {.90f,.23f},{.97f,.17f},{1.08f,.19f},{1.12f,.16f},{.98f,.08f}
    };
    std::span<const Band> shape=pom;
    if(fig) shape=figs;
    else if(onion) shape=onions;
    // Rounded ribs and a taper to an individual stalk. Insert a curved
    // sample between every two bands before applying the longitudinal folds.
    std::vector<Band> curved;
    for(size_t i=0;i+1<shape.size();i++) {
        auto a=shape[i],b=shape[i+1];
        auto left=i ? shape[i-1] : a;
        auto right=i+2<shape.size() ? shape[i+2] : b;
        curved.push_back(a);
        curved.push_back({(a.y+b.y)*.5f+(a.y+b.y-left.y-right.y)*.0625f,
                          (a.r+b.r)*.5f+(a.r+b.r-left.r-right.r)*.0625f});
    }
    curved.push_back(shape.back());
    int sides=fig ? 54:56;
    auto sample=[&](int i,float a) {
        auto [y,r,mark]=curved[i];
        float fold=fig ? cosf(9*a+.32f*y) : onion ? cosf(12*a+.38f*y) : cosf(5*a);
        float rib=fig ? .016f: onion ? .009f : .012f;
        float radius=r*(1+rib*fold+.020f*sinf(3*a+.7f*y+style));
        if(!fig && !onion && i>=24 && i<=26)
            y+=.17f*std::max(0.f,fold);
        V3 p=radial(a)*radius+up*y;
        p.x+=sq(saturate(y))*(.064f+.046f*style);
        p.z+=.042f*y*r*sinf(2*a+style);
        if(fig && i>=20) {
            p.x+=(y-1.1f)*.28f;
            p.z-=(y-1.1f)*.15f;
        }
        return p*size;
    };
    auto coat=[&](int i,float a)->Coat {
        float y=curved[i].y;
        if(fig) {
            V3 peel=untint(style==2 ? 0x373308 : style ? 0x1c0811:0x09050e);
            V3 flesh=untint(style==2 ? 0x806017:0x6b4920);
            float rib=powf(std::max(0.f,cosf(9*a+y*.32f)),4.f);
            float green=saturate(y-.54f+.09f*cosf(6*a+.33f));
            if(i>=20) return {PIGMENT,0x53400a};
            auto pigment=mix(peel,flesh,rib*.10f+green*.57f);
            return {PIGMENT,tint(pigment*(.89f+.105f*sinf(4*a+y)))};
        }
        if(onion) {
            float t=.76f+.09f*cosf(12*a+y*.38f)+.055f*sinf(3*a)+.05f*cosf(23*a+y);
            return {PIGMENT,fade(style ? 0xb54d1b : 0xa33209,t)};
        }
        float t=.5f+.36f*cosf(a)+.14f*cosf(4*a+y*2);
        if(i>=22) return {PIGMENT,0x431102};
        float bloom=.93f+.04f*sinf(17*a+13*y)+.02f*sinf(37*a-11*y);
        return {PIGMENT,tint(mix(untint(0x520504),untint(style ? 0xb0200a:0xbb4512),t)*bloom)};
    };
    thrown(m,int(curved.size()),sides,sample,coat,rng);
    if(fig) {
        V3 heel{0,-.961f*size,0};
        geo::ellipsoid(m,heel,{.0029f,.0015f,.0031f},PIGMENT,11,5,0x3e160a);
    }
    if(onion) {
        // Dry twists of papery leaf and a short tuft of roots at the heel.
        for(int k=0;k<5;k++) {
            std::vector<V3> leaf;
            float a=k*TAU/5;
            float h=rng.range(.41f,.68f);
            for(int i=0;i<=4;i++) {
                float t=i/4.f,angle=a+.65f*t;
                V3 v{.08f+.27f*sq(t),.82f+t*h-.09f*sq(t),.11f*t};
                float width=.65f-.5f*t;
                for(int j=-1;j<=1;j++)
                    leaf.push_back((v+radial(angle+width*j)*(.19f-.09f*sinf(t*PI)))*size);
            }
            geo::sheet(m,3,5,leaf,.0006f,SAIL,k%2?0x9a5c27:0x623215);
        }
        for(int k=0;k<7;k++) {
            V3 d=radial(TAU*k/7);
            geo::tube(m,{{(d*.12f-up*.84f)*size,.0011f},
                         {(d*.14f-up*.94f)*size,.001f},
                         {(d*.22f-up*.98f)*size,.0003f}},ROPE,4,0x8d6b43);
        }
    }
    return m;
}

// Drop each fruit onto the lowest of a set of possible seats. Account
// for both the preceding layers and the inward taper below the rim.
template<class Add>
void fill(Item item,uint32_t seed,Add add) {
    Rng rng(87533u+seed);
    struct Seat { V3 p; float r; };
    std::vector<Seat> layer;
    for(int i=0;i<220;i++) {
        float scaleFactor=rng.range(.88f,1.075f);
        float r=sizeOf(item)*scaleFactor;
        Seat best{};
        float limit=.291f;
        for(int j=0;j<32;j++) {
            float reach=(.215f-r)*sqrtf(rng.unit());
            V3 p=radial(TAU*rng.unit())*reach;
            float atWall=asinf(clamp((reach+r-.152f)/.067f,0,1.f))*.144f+.010f;
            p.y=std::max(.017f+r*.94f,atWall);
            for(const auto& [v,radius]:layer) {
                float d2=sq(p.x-v.x)+sq(p.z-v.z);
                float h2=sq(.967f*(radius+r))-d2;
                if(h2>0) p.y=std::max(p.y,v.y+sqrtf(h2));
            }
            float score=p.y+.062f*sq(reach/.18f);
            if(score<limit) {
                best={p,r};
                limit=score;
            }
        }
        if(!best.r) break;
        layer.push_back(best);
        float spin=rng.range(0,TAU),tilt=rng.range(-.68f,.88f);
        if(rng.chance(.16f)) tilt+=1.15f;
        // Stand the bottom layer on its heels so stems cannot poke
        // through gaps in the checker work under the load.
        if(best.p.y<.085f) tilt*=.065f;
        Affine pose=translate(best.p)*rotY(spin)*rotZ(tilt)*scale(scaleFactor);
        Tint color=fade(WHITE,rng.range(.64f,1.f));
        unsigned style=rng.index(2);
        if(item==Item::Figs && rng.chance(.19f)) style=2;
        add(pose,color,style);
    }
}


Mesh sack() {
    Mesh m;
    Rng rng(47713);
    constexpr Band bag[]={
        {3,73},{0,130},{2,161},{9,176},{20,189},{42,199},{57,202},
        {72,204},{91,207},{111,207},{136,208},{173,208},{222,204},
        {265,198},{297,194},{330,187},{365,178},{392,166},{418,146},
        {441,124},{458,95},{473,69},{486,51},{493,44},{499,43},
        {511,42},{524,41},{530,46},{539,53},{554,62},{570,75},
        {592,86},{603,89},{603,84},{592,81},{570,70},{554,57},
        {539,48},{530,41},{512,36},{501,25}
    };
    auto point=[&](int i,float a) {
        auto [y,r,mark]=bag[i];
        float h=y*.001f;
        float loose=saturate((h-.524f)*26);
        float pull=bell((h-.510f)*50);
        float fan=bell((h-.449f)*11);
        float gather=sinf(12*a+h*22)+.45f*sinf(19*a-h*13);
        float crease=bell((sinf(6*a+.55f*sinf(4*a+h*8)+h*4))/.47f);
        float fold=(.003f+.007f*fan+.007f*loose)*gather-.013f*crease;
        float diagonal=.069f*sinf(a*2+1)+.022f*sinf(a*4);
        fold+=.012f*bell((h-diagonal-.153f)*48)-.009f*bell((h-diagonal-.127f)*67);
        float shift=fold*(1-pull)*saturate((h-.02f)*17)*(1-.21f*saturate((h-.40f)*14));
        float rr=r*.001f+shift;
        float warp=.008f*sinf(a*5+2)+.004f*sinf(a*9);
        V3 v=radial(a)*rr;
        v.z*=.81f;
        v.x+=.027f*sinf(h*10.4f)*h;
        v.y=h+loose*warp;
        return v;
    };
    auto cloth=[](int i,float)->Coat {
        return {FABRIC,i>=33 ? 0x8a6d50u:0xd6b788u};
    };
    constexpr int pleats=144;
    thrown(m,int(std::size(bag)),pleats,point,cloth,rng);
    std::vector<Knot> cord;
    for(int i=0;i<=111;i++) {
        float t=i/111.f,a=t*TAU*3.5f;
        V3 p=radial(a)*.046f;
        p.z*=.835f;
        p.x-=.012f;
        p.y=.495f+t*.033f;
        cord.push_back({p,.0054f});
    }
    geo::tube(m,cord,ROPE,7,0x997555);
    geo::tube(m,{
        {{.031f,.526f,0},.005f},{{.038f,.521f,.012f},.005f},
        {{.042f,.507f,.016f},.005f},{{.039f,.496f,.014f},.005f},
        {{.030f,.493f,.004f},.005f},{{.036f,.504f,-.005f},.005f},
        {{.046f,.518f,.000f},.005f},{{.052f,.517f,.016f},.005f},
        {{.066f,.500f,.036f},.005f},{{.085f,.461f,.056f},.005f},
        {{.104f,.438f,.065f},.005f},{{.125f,.414f,.081f},.004f}},
        ROPE,7,0x997555);
    for(float a:{.05f,PI+.05f}) {
        std::vector<Knot> welt;
        for(int i=2;i<=31;i++) welt.push_back({point(i,a),.003f});
        geo::tube(m,welt,FABRIC,6,0xa08158);
    }
    std::vector<Knot> hem;
    for(int j=0;j<pleats;j++) hem.push_back({point(32,TAU*j/pleats),.003f});
    hem.push_back(hem.front());
    geo::tube(m,hem,FABRIC,5,0xab8f60);
    return m;
}

// A padded bundle pulled tight around three circumferences. Sample the
// cord and the fabric on the same surface, including the channels made
// by pressure from the binding.
Mesh bale() {
    Mesh m;
    auto cloth=[](V3 p) {
        float u=p.x,v=p.y,w=p.z;
        float bite=bell((fabsf(u)-.5f)*16.f)+bell(w*14.f);
        float pinch=.0085f*bite;
        float fold=.0026f*sinf(w*5-v*3+u*7)+.0015f*sinf(u*12+w*9+v*4);
        float end=sq(u*u);
        fold+=.0048f*sinf(16*w+6*v+u*3)*end;
        fold-=end*.017f*bell((fabsf(v)-.65f*fabsf(w))*8);
        fold+=.004f*bell((fabsf(u)-.5f)*6)*sinf(v*15+w*17+u*9);
        fold*=1-.6f*std::min(1.f,bite);
        float curve=powf(sq(sq(u)*u)+sq(sq(v)*v)+sq(sq(w)*w),-1.f/6.f);
        V3 q=p*curve;
        V3 a=q*V3{.286f,.154f,.205f};
        a+=q*(fold-pinch);
        a.y+=.157f;
        a.y=fmaxf(.003f,a.y);
        return a;
    };
    constexpr int N=32;
    for(int axis=0;axis<3;axis++) for(float side:{-1.f,1.f}) {
        auto sample=[&](float i,float j) {
            V3 p;
            p[axis]=side;
            p[(axis+1)%3]=i;
            p[(axis+2)%3]=j*side;
            return cloth(p);
        };
        std::array<Vertex,(N+1)*(N+1)> verts;
        for(int y=0;y<=N;y++) for(int x=0;x<=N;x++) {
            float u=x*2.f/N-1,v=y*2.f/N-1;
            V3 a=sample(u+.035f,v)-sample(u-.035f,v);
            V3 b=sample(u,v+.035f)-sample(u,v-.035f);
            verts[y*(N+1)+x]={sample(u,v),normalize(cross(a,b))};
        }
        for(int y=0;y<N;y++) for(int x=0;x<N;x++) {
            int i=y*(N+1)+x;
            auto a=verts[i],b=verts[i+1],c=verts[i+N+2],d=verts[i+N+1];
            m.smooth(a.p,b.p,c.p,a.n,b.n,c.n,FABRIC,0xd2b485);
            m.smooth(a.p,c.p,d.p,a.n,c.n,d.n,FABRIC,0xd2b485);
        }
    }
    // Leave the overlap a little proud at each folded end and stitch it.
    for(float s:{-1.f,1.f}) {
        for(float sign:{-1.f,1.f}) {
            std::vector<Knot> welt;
            for(int j=0;j<=N;j++) {
                float w=j*2.f/N-1;
                float v=.67f*fabsf(w)*sign;
                V3 p=cloth({s,v,w});
                welt.push_back({p,.0032f});
                if((j&1) && fabsf(w)>.13f)
                    geo::tube(m,{{cloth({s,v-.05f,w}),.0016f},
                                {p+V3{.0047f*s,0,0},.0016f},
                                {cloth({s,v+.05f,w}),.0016f}},ROPE,5,0xceb383);
            }
            geo::tube(m,welt,FABRIC,6,0xc8b89a);
        }
    }
    for(int k=-1;k<=1;k++) {
        std::vector<Knot> wrap;
        for(int face=0;face<4;face++) for(int i=0;i<N;i++) {
            float t=i*2.f/N-1;
            float v=face==0 ? 1.f : face==1 ? -t : face==2 ? -1.f : t;
            float w=face==0 ? t : face==1 ? 1.f : face==2 ? -t : -1.f;
            V3 q=k ? V3{.5f*k,v,w} : V3{w,v,0};
            V3 n=normalize({q.x*sq(sq(q.x)),q.y*sq(sq(q.y)),q.z*sq(sq(q.z))});
            float high=k ? 0 : .011f*bell((fabsf(w)-.5f)*8.f);
            V3 p=cloth(q)+n*(.005f+high);
            p.y=fmaxf(p.y,.006f);
            wrap.push_back({p,.006f});
        }
        wrap.push_back(wrap.front());
        geo::tube(m,wrap,ROPE,7,0x785938);
    }
    geo::tube(m,{
        {{.130f,.300f,0},.006f},{{.133f,.311f,.010f},.006f},
        {{.142f,.316f,.016f},.006f},{{.156f,.312f,.008f},.006f},
        {{.158f,.303f,-.005f},.006f},{{.146f,.304f,-.014f},.006f},
        {{.142f,.315f,-.007f},.006f},{{.154f,.319f,.003f},.006f},
        {{.173f,.316f,.025f},.006f},{{.201f,.312f,.073f},.005f}},ROPE,7,0x785938);
    return m;
}


// Assemble boards by grain direction. Each set is returned with local
// grain on Y and brought back into the crate frame at placement.
Affine grain(int axis) {
    if(axis==3) return rotZ(-atan2f(.355f,.271f));
    return axis==0 ? rotZ(-PI/2) : axis==1 ? Affine{} : rotX(PI/2);
}

void laidHandle(Mesh& m,float s) {
    constexpr V3 points[]={
        {246,337,-92},{295,337,-92},{323,331,-92},{343,317,-82},
        {355,300,-59},{359,285,-27},{359,282,0},{359,285,27},
        {355,300,59},{343,317,82},{323,331,92},{295,337,92},{246,337,92}
    };
    std::vector<V3> curve;
    for(size_t i=0;i+1<std::size(points);i++) {
        V3 p=points[i],q=points[i+1];
        V3 u=(q-(i ? points[i-1] : p))*.5f;
        V3 v=((i+2<std::size(points) ? points[i+2] : q)-p)*.5f;
        int steps=int(length(q-p)/3.6f)+1;
        for(int j=0;j<steps;j++) {
            float t=float(j)/steps;
            curve.push_back((p*((1+2*t)*sq(1-t))+q*(sq(t)*(3-2*t))
                           +u*(t*sq(1-t))-v*(sq(t)*(1-t)))*V3{s,1,1}*.001f);
        }
    }
    curve.push_back(points[std::size(points)-1]*V3{s,1,1}*.001f);
    for(int ply=0;ply<3;ply++) {
        std::vector<Knot> strand;
        float angle=TAU*ply/3;
        for(size_t i=0;i<curve.size();i++) {
            V3 a=curve[i?i-1:0],b=curve[std::min(i+1,curve.size()-1)];
            V3 dir=normalize(b-a),x=normalize(cross(dir,up)),y=cross(dir,x);
            angle+=TAU*length(curve[i]-a)/.048f;
            V3 d=x*cosf(angle)+y*sinf(angle);
            strand.push_back({curve[i]+d*.0055f,.0056f});
        }
        geo::tube(m,strand,ROPE,7,fade(0xba8754,1-.10f*ply));
    }
}

Mesh crate(int axis) {
    Mesh m;
    Rng rng(63457+axis);
    auto plank=[&](V3 p,V3 size,float bevel=.003f) {
        geo::ashlar(m,p,size,WOOD,rng.next(),bevel,fade(0xacc6da,rng.range(.68f,1.f)));
    };
    auto pin=[&](V3 a,V3 b) {
        geo::post(m,a,b,.0066f,.0075f,DARK_WOOD,9,.0012f,0xeacce1);
    };
    // Floor boards on two skids, inside four uprights and outside cleats.
    if(axis==0) for(int i=-2;i<=2;i++)
        plank({0,.039f,i*.089f},{.58f,.024f,.088f},.0022f);
    for(float s:{-1.f,1.f}) {
        if(axis==2) {
            plank({s*.241f,.0135f,0},{.056f,.027f,.444f});
            plank({s*.305f,.087f,0},{.030f,.068f,.444f});
            plank({s*.305f,.424f,0},{.03f,.072f,.444f});
            for(float x:{-.244f,.244f}) for(float y:{.089f,.175f,.244f,.332f,.422f})
                pin({x,y,s*.143f},{x,y,s*.254f});
        }
        if(axis==1) for(float x:{-.244f,.244f}) {
            plank({x,.255f,s*.174f},{.048f,.408f,.048f});
            plank({x,.255f,s*.236f},{.05f,.408f,.028f});
        }
        if(axis==0) {
            for(float z:{-.172f,.172f}) for(float y:{.081f,.173f,.245f,.338f,.421f})
                pin({s*.215f,y,z},{s*((y<.12f || y>.39f)?.324f:.294f),y,z});
            plank({0,.085f,s*.236f},{.438f,.066f,.028f});
            plank({0,.425f,s*.236f},{.438f,.069f,.028f});
        }
        for(int k=0;k<5;k++) {
            float y=.052f+.082f*(k+.5f);
            if(axis==0) plank({0,y,s*.210f},{.580f,.078f,.024f});
            if(axis!=2) continue;
            if(k!=3) {
                plank({s*.279f,y,0},{.022f,.078f,.396f});
            } else {
                // Openings through the end board take the knotted grips.
                plank({s*.279f,y-.027f,0},{.022f,.024f,.396f},.0018f);
                plank({s*.279f,y+.027f,0},{.022f,.024f,.396f},.0018f);
                plank({s*.279f,y,0},{.022f,.030f,.152f},.0018f);
                for(float d:{-1.f,1.f})
                    plank({s*.279f,y,d*.153f},{.022f,.030f,.090f},.0018f);
            }
        }
        if(axis!=1) continue;
        laidHandle(m,s);
        for(float d:{-1.f,1.f}) {
            std::vector<Knot> knot;
            for(int j=0;j<=20;j++) {
                float a=j*TAU/16;
                knot.push_back({{s*(.254f-.019f*j/20),.337f+cosf(a)*.014f,
                                 d*(.092f+.014f*sinf(a))},.0094f});
            }
            knot.push_back({{s*.232f,.328f,d*.106f},.0094f});
            knot.push_back({{s*.224f,.316f,d*.108f},.0094f});
            knot.push_back({{s*.207f,.297f,d*.111f},.009f});
            geo::tube(m,knot,ROPE,7,0xba8754);
        }
    }
    // Both diagonals are housed against the rails. Keep the grain
    // parallel to their long faces and peg both ends into the boards.
    if(axis==3) {
        geo::slab(m,{-.216f,.119f,.249f},{-.139f,.119f,.249f},
                   {.216f,.390f,.249f},{.139f,.390f,.249f},.026f,WOOD,.003f,0x91898b);
        geo::slab(m,{-.139f,.119f,-.249f},{-.216f,.119f,-.249f},
                   {.139f,.390f,-.249f},{.216f,.390f,-.249f},.026f,WOOD,.003f,0x91898b);
    }
    if(axis==2) for(float s:{-1.f,1.f}) for(float d:{-1.f,1.f})
        pin({.148f*d,.255f+.110f*d,s*.193f},{.148f*d,.255f+.110f*d,s*.254f});
    if(axis==1) return m;
    Mesh local;
    geo::append(local,m,inverse(grain(axis)));
    return local;
}

} // namespace

void Kit::place(Item item,const Affine& pose,std::string_view label,uint32_t seed,
                const Motion& motion) {
    if(label.empty()) throw std::invalid_argument("props need a placement label");
    // Cache shapes, never world positions, scene-global IDs or per-copy tints.
    auto add=[&](Item group,unsigned variant,auto build,Affine local={},Tint color=WHITE) {
        uint32_t key=32u*uint32_t(group)+variant;
        auto it=parts.find(key);
        if(it==parts.end()) {
            MeshId mesh=s.addMesh("props."+std::to_string(key),build());
            it=parts.emplace(key,mesh).first;
        }
        Motion follow=motion;
        if(motion.angle!=0) {
            // Child transforms are rigid with optional uniform scale.
            Affine inv=inverse(local);
            follow.pivot=point(inv,motion.pivot);
            follow.axis=normalize(vector(inv,motion.axis));
        }
        s.place(it->second,pose*local,INHERIT,color,follow,label);
    };
    Rng rng(13524u+seed);
    Tint tone=tint(V3{1,rng.range(.81f,1),rng.range(.76f,1)}*rng.range(.77f,1.f));
    switch(item) {
    case Item::Amphora:
    case Item::OpenAmphora:
    case Item::Freight: {
        Affine offset;
        if(item==Item::Freight) {
            add(Item::Freight,0,[]{return basket(true);},{},fade(WHITE,rng.range(.73f,1.f)));
            offset=translate({0,.020f,0});
        }
        add(Item::Amphora,seed%2,[&]{return vessel(Item::Amphora,seed%2);},offset,tone);
        if(item!=Item::OpenAmphora) add(Item::Amphora,2,stopper,offset);
        return;
    }
    case Item::Jug:
    case Item::Bowl:
    case Item::Jar:
    case Item::Hydria:
        add(item,seed%2,[&]{return vessel(item,seed%2);},{},tone);
        return;
    case Item::DryJug:
    case Item::DryBowl:
    case Item::DryJar:
        add(item,0,[&]{return vessel(item,0);},{},fade(WHITE,rng.range(.84f,1.f)));
        return;
    case Item::Basket:
    case Item::Figs:
    case Item::Onions:
    case Item::Pomegranates:
        add(Item::Basket,0,[]{return basket(false);},{},tone);
        if(item!=Item::Basket)
            fill(item,seed,[&](const Affine& fruitPose,Tint color,unsigned style) {
                add(item,style,[&]{return fruit(item,style);},fruitPose,color);
            });
        return;
    case Item::Crate:
        for(int i=0;i<4;i++)
            add(item,i,[i]{return crate(i);},grain(i),fade(WHITE,rng.range(.73f,1.f)));
        return;
    case Item::Sack: add(item,0,sack,{},tone); return;
    case Item::Bale: add(item,0,bale,{},tone); return;
    }
    throw std::invalid_argument("unknown prop");
}

} // namespace polis::props
