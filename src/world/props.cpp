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

// Split the face at the edge of a chip or a bruise. Both surfaces
// share the same edge vertices through the recess.
void surfaceFace(Mesh& m,Vertex a,Vertex b,Vertex c,Coat paint,Rng& rng) {
    if(paint.wear==0 || !rng.chance(paint.wear)) {
        m.smooth(a.p,b.p,c.p,a.n,b.n,c.n,paint.mat,paint.color);
        return;
    }
    // Use an irregular pit inside the incircle. Its outline should be
    // independent of the individual cuts between pottery rings.
    float x=length(c.p-b.p),y=length(a.p-c.p),z=length(b.p-a.p);
    V3 p=(a.p*x+b.p*y+c.p*z)/(x+y+z),n=normalize(a.n*x+b.n*y+c.n*z);
    float radius=length(cross(b.p-a.p,c.p-a.p))/(x+y+z);
    bool fruit=paint.mat==SKIN || paint.mat==FUR || paint.mat==PIGMENT || paint.mat==RIND;
    float depth=std::min(.00042f,radius*(fruit ? .08f:.16f));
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
    if(fruit) {
        V3 base=paint.mat==FUR ? V3{.53f,.458f,.353f}:V3{.477f,.241f,.135f};
        if(paint.mat==RIND) base={.53f,.264f,.128f};
        V3 flesh=untint(paint.color)*(paint.mat==PIGMENT ? V3(.91f):base);
        V3 scar=untint(rng.chance(.40f) ? 0x130a04:0x864e23);
        clay=tint(mix(flesh,scar,rng.range(.18f,.57f)));
    }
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
            surfaceFace(m,a,b,c,coat,rng);
            surfaceFace(m,a,c,d,coat,rng);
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

// Pull a wide ribbon of wet clay up from the shoulder and work the
// free end back into the neck. The two flared ends follow the curved
// thrown wall as they flatten under the potter's thumb.
void transportEar(Mesh& m,float side,unsigned style,Coat coat) {
    struct Station {float x,y,r,width;};
    constexpr Station high[]={
        {146,545,20,21},{145,556,18,19},{143,579,16,17},
        {140,610,15,16},{138,631,15,16},{135,647,15,16},
        {130,659,15,17},{122,668,15,17},{111,672,15,18},
        {101,671,15,18},{91,666,16,18},{83,659,16,19},
        {76,653,17,20},{70,650,18,21}
    };
    constexpr Station bowed[]={
        {149,545,19,22},{149,557,17,19},{145,579,15,18},
        {140,610,15,16},{135,630,14,16},{129,643,14,17},
        {122,653,14,17},{114,659,14,18},{105,661,14,19},
        {97,661,14,19},{89,658,15,19},{83,654,15,20},
        {77,650,16,21},{71,647,17,22}
    };
    const auto& rail=style ? bowed:high;
    const float bias=side*(style ? -1.f:1.f);
    auto sample=[&](int i,float a) {
        float c=cosf(a),s=sinf(a);
        float thumb=bell((c-.05f)*3)*.075f;
        float x,y,z;
        if(i<4) {
            // Trace the footprint over the actual radius of the belly.
            constexpr float span[]={35,32,27,23};
            constexpr float rise[]={-3.3f,.4f,2.4f,6.7f};
            float w=span[i]*(1+.04f*bias*s);
            x=rail[0].x+w*c;
            z=w*(style?.94f:.86f)*s;
            float r=sqrtf(x*x+z*z);
            float h=transit[20].y;
            for(int j=18;j<26;j++) {
                auto p=transit[j],q=transit[j+1];
                if(p.r>=r && r>=q.r) h=mix(p.y,q.y,(r-p.r)/(q.r-p.r));
            }
            y=h+rise[i]+.63f*sinf(a*3+bias);
            if(i==3) y=mix(y,540.f,.44f);
        } else if(i<31) {
            // Half steps on the bend keep the inner edge of the strap
            // continuous even where the section comes round the crown.
            int j=(i-4)/2;
            float t=((i-4)%2)*.5f;
            auto at=[&](int k) { return rail[std::clamp(k,0,13)]; };
            auto u=at(j-1),p=at(j),q=at(j+1),v=at(j+2);
            V3 e{p.x,p.y,0},f{q.x,q.y,0};
            V3 m0=(f-V3{u.x,u.y,0})*.5f,m1=(V3{v.x,v.y,0}-e)*.5f;
            V3 mid=mix(e,f,t*t*(3-2*t))+m0*(t*sq(1-t))-m1*(sq(t)*(1-t));
            V3 tangent=normalize(mix(m0,m1,t));
            float pressure=1-.083f*bell(s*4.f)*saturate(c)+.023f*sinf(a*3+bias);
            float arm=mix(p.r,q.r,t)*c*pressure;
            x=mid.x+tangent.y*arm;
            y=mid.y-tangent.x*arm;
            z=mix(p.width,q.width,t)*s*(1-thumb);
            float bend=saturate((mid.y-613)/45);
            y+=bias*2.4f*bend;
            z+=bias*2.7f*bend;
            float join=saturate((96-mid.x)/25);
            x=mix(x,mid.x+1.8f,join);
            y=mix(y,(style ? 644.f:647.f)+17*c+1.5f*bias-5*sq(saturate(c)),join);
        } else {
            constexpr float height[]={18,20,22,24};
            constexpr float width[]={22,24,26,28};
            constexpr float bulge[]={8.6f,4.4f,1.54f,-1.87f};
            int j=i-31;
            y=(style ? 644.f:647.f)+height[j]*c+1.5f*bias-5*sq(saturate(c));
            z=width[j]*s+2.7f*bias;
            float r=59.f+clamp((y-630.f)*.075f,0,2.45f);
            x=sqrtf(r*r-z*z)+bulge[j]+.37f*sinf(a*4+bias);
        }
        return V3{x*side,y,z*side}*.001f;
    };
    Rng rng(4340+style);
    thrown(m,35,28,sample,[&](int i,float) {
        float press=bell((i-2.f)*.32f)+bell((i-33.f)*.27f);
        return Coat{coat.mat,fade(coat.color,.972f-.047f*press)};
    },rng);
}

void handles(Mesh& m,Item item,Coat coat,unsigned style) {
    for(float d:{-1.f,1.f}) {
        if(item==Item::Amphora) transportEar(m,d,style,coat);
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
        if(dry) {
            // A thumb closes the wet lip, with a slight depression
            // at each grip attachment before the clay has hardened.
            float press=bell((1-cosf(2*a+.4f))*12.f);
            y-=rim*(.25f+1.05f*press);
            r+=rim*(.58f-.83f*press);
            r+=.36f*saturate(y/31)*sinf(.51f*y+.19f*cosf(a+phase));
        }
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
            float wet=.91f+.045f*cosf(y*.068f+phase)+.031f*cosf(.22f*y+.23f*sinf(a));
            if(mark==Lip) wet+=.079f;
            if(mark==Inside) wet*=.91f;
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
        // Packing bears against the body at two heights. The toe
        // scrapes when turned into place and the neck takes the lash.
        float rub=bell((y-376-11*cosf(3*a+phase))/28)+.64f*bell((y-249)/16)
                 +.94f*bell((y-17)/21)+.76f*bell((y-666)/16);
        float impact=.46f+.42f*sinf(7*a+phase)+.21f*cosf(y*.043f+a*3);
        float wear=cargo ? rub*sq(saturate(impact))*.027f : .002f;
        if(mark==Lip) return {CERAMIC,0xeac8ac,cargo ? .011f:.078f};
        return {clay.mat,fade(clay.color,.96f+.032f*sinf(y*.17f+phase)),wear};
    };
    thrown(m,int(shape.size()),figured ? 84:64,sample,surface,rng);
    handles(m,item,figured ? slip : clay,style);
    return m;
}

void hoop(Mesh& m,V3 c,float radius,float wire,Mat mat,Tint color,int steps=54) {
    std::vector<Knot> p;
    for(int j=0;j<steps;j++) p.push_back({c+radial(TAU*j/steps)*radius,wire});
    p.push_back(p.front());
    geo::tube(m,p,mat,8,color);
}

// Unlay the end of the cord. The bundle starts inside the cut, then
// opens into different lengths of tow and a few escaping fibres.
void fringe(Mesh& m,V3 end,V3 lead,float radius,unsigned seed) {
    Rng rng(seed);
    V3 y=normalize(lead);
    V3 x=normalize(cross(y,{1,0,0})),z=cross(x,y);
    for(int j=0;j<19;j++) {
        float a=rng.range(0,TAU);
        V3 d=x*cosf(a)+z*sinf(a);
        float reach=radius*rng.range(.8f,3.4f);
        float fan=radius*rng.range(.84f,2.f);
        V3 start=end+d*(radius*rng.range(.12f,.80f));
        V3 tip=start+y*reach+d*fan-up*(reach*.28f);
        float t=radius*rng.range(.092f,.251f);
        geo::tube(m,{{start-y*radius,t},{start,t},
            {mix(start,tip,.52f)+y*radius*.22f,t*.73f},{tip,t*.11f}},
            ROPE,5,fade(0xba865a,rng.range(.66f,1.f)));
    }
}

Mesh stopper(unsigned style) {
    Mesh m;
    // A pared plug closes on a wad of fibre. Draw the crown in under
    // the two cords, leaving a little swelling between their tracks.
    float spread=style?.020f:.014f;
    constexpr Band plug[]={{673,46},{682,52},{704,54},{710,61},{713,66},
        {719,66},{722,65},{724,62},{725,57},{725,46},{725,29},{725,9}};
    auto sample=[&](int i,float a) {
        float y=plug[i].y,r=plug[i].r;
        float head=saturate((y-710)/13);
        float irregular=1.12f*sinf(3*a+style)+.43f*sinf(8*a+1.21f*style);
        float crush=bell((fabsf(r*cosf(a))-spread*1000)/6);
        float nick=bell((1-cosf(a-1.14f-2.31f*style))*108);
        r+=head*(irregular-1.5f*style-.91f*nick);
        y+=head*(-1.23f+.41f*irregular-.77f*crush-.94f*nick);
        return (radial(a)*r+up*y)*.001f;
    };
    Rng rng(29453+style);
    thrown(m,int(std::size(plug)),48,sample,[&](int i,float){
        return Coat{WOOD,fade(style?0xb99571:0xd0bca2,i==6?1.14f:1.f)};
    },rng);
    for(int layer=0;layer<2;layer++) {
        std::vector<Knot> packing;
        for(int j=0;j<54;j++) {
            float a=TAU*j/54;
            V3 p=radial(a)*(.060f+layer*.0037f+.00081f*sinf(6*a+style));
            p.y=.707f+.0033f*layer+.00084f*sinf(8*a+style);
            packing.push_back({p,.0038f+.00068f*sinf(3*a+.2f)});
        }
        packing.push_back(packing.front());
        geo::tube(m,packing,SAIL,7,layer?0xae8751:0x82623f);
    }
    // One continuous binding rises in a spiral under the rolled lip.
    std::vector<Knot> binding;
    for(int j=0;j<=150;j++) {
        float t=j/150.f,a=PI*.5f+TAU*(3*t+.031f);
        float r=.0642f+.0039f*t+.00042f*sinf(5*a);
        float y=.662f+.0174f*t+.00065f*sinf(3*a+style);
        binding.push_back({radial(a)*r+up*y,.00331f});
    }
    geo::tube(m,binding,ROPE,8,style?0xb48854:0x95663e);
    for(float s:{-1.f,1.f}) {
        float x=s*spread;
        float side=.084f-.001f*style;
        std::vector<Knot> tie;
        constexpr Band path[]={{666,64},{670,69},{677,72},{685,79},{690,82},
            {695,84},{702,84},{709,81},{715,75},{721,68},{725,63},{727,59},{728,52}};
        auto lead=[&](int i,float sign) {
            float y=path[i].y*.001f;
            y-=.00123f*saturate((y-.713f)/.014f);
            float b=saturate((y-.678f)/.012f);
            float r=path[i].r*.001f+b*(side-.084f);
            tie.push_back({{x,y,sign*r},.0034f+.00031f*sinf(i*.65f)});
        };
        for(int i=0;i<13;i++) lead(i,1);
        for(int i=-5;i<=5;i++) {
            float t=i*.2f;
            tie.push_back({{x+.0009f*cosf(t*PI),.72637f+.00038f*sq(t),-.046f*t},.00343f});
        }
        for(int i=12;i>=0;i--) lead(i,-1);
        geo::tube(m,tie,ROPE,9,style?0xb68b64:0x96633e);
        // A loose strand sits proud where the cord leaves the crown,
        // then compresses against the plug before passing over its edge.
        std::vector<Knot> ridge;
        for(int j=0;j<=83;j++) {
            float t=j/83.f,a=TAU*5*t;
            float z=.056f-.112f*t;
            float y=.72647f+.00026f*sq(2*t-1);
            float r=.00332f+.00039f*sq(2*t-1);
            ridge.push_back({{x+.00082f*cosf((2*t-1)*PI)+r*cosf(a),y+r*sinf(a),z},.00061f});
        }
        geo::tube(m,ridge,ROPE,5,style?0xc69d75:0xba8662);
    }
    float dip=style?.621f:.603f;
    float sweep=style?-.027f:.006f;
    V3 end{sweep,dip,.066f};
    geo::tube(m,{{{-spread,.666f,.064f},.0034f},{{-.016f,.663f,.069f},.0035f},
        {{-.008f,.662f,.073f},.0034f},{{0,.666f,.074f},.0033f},
        {{.001f,.673f,.072f},.0034f},{{-.005f,.677f,.070f},.0034f},
        {{-.012f,.673f,.076f},.0033f},{{-.012f,.666f,.079f},.0034f},
        {{-.012f,.655f,.077f},.0033f},{{sweep*.54f-.004f,.642f,.070f},.0032f},
        {end,.00261f}},ROPE,8,0xaf7a4d);
    fringe(m,end,{sweep*.46f+.004f,dip-.642f,-.004f},.00261f,73121+style);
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
            float drift=(freight?.027f:.009f)*sinf(a*4+v*7)*sinf(PI*v);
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
            float pinch=1;
            if(freight) {
                float bound=sq(cosf(8*a));
                pinch=1-.13f*bound;
                d*=1-.072f*bound;
                dv+=.0065f*sinf(3*a+.32f*i);
                a+=.027f*sinf(a*4+v*7)*sinf(PI*v);
            }
            path.push_back({p(a,v+dv,d),thick*(1+.055f*cosf(8*a))*pinch});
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
            float bias=freight ? .004f*cosf(j*2.1f):0;
            std::vector<Knot> binding;
            for(int i=0;i<=12;i++) {
                float u=i/12.f;
                float b=TAU*u;
                float shift=(k-.5f)*(.025f+bias)+.038f*sinf(b-.7f);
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

// Clamp the border against a replaced stake with two turns taken
// down through the upper crossing. Reeve the end under both turns.
Mesh cageKnot() {
    Mesh m;
    std::vector<Knot> tie;
    for(int i=0;i<=48;i++) {
        float t=i/48.f,b=TAU*2*t;
        float x=.195f+.0133f*cosf(b)+.0018f*sinf(b);
        float y=.374f+.032f*sinf(b);
        float z=.017f*(t-.5f)+.004f*sinf(b+.92f);
        tie.push_back({{x,y,z},.00291f-.00034f*sq(sinf(b))});
    }
    tie.push_back({{.209f,.381f,.009f},.00291f});
    tie.push_back({{.208f,.384f,.001f},.00291f});
    tie.push_back({{.205f,.380f,-.006f},.0028f});
    tie.push_back({{.200f,.372f,-.008f},.0028f});
    tie.push_back({{.202f,.365f,-.004f},.0028f});
    tie.push_back({{.207f,.364f,.004f},.0028f});
    tie.push_back({{.209f,.359f,.012f},.0026f});
    tie.push_back({{.204f,.343f,.019f},.0023f});
    tie.push_back({{.201f,.326f,.025f},.0019f});
    geo::tube(m,tie,ROPE,7,0xc4a270);
    fringe(m,tie.back().p,{-.003f,-.017f,.006f},.0019f,85137);
    return m;
}


// Each of these has its own rounded section, with the overall shape
// skewed under the weight of the flesh. Dimensions are in fruit radii.
struct Crop {
    Item kind;
    unsigned type;
    float size,aspect,phase;
    std::vector<Band> shape;

    explicit Crop(Item k,unsigned t):kind(k),type(t) {
        constexpr Band figs[]={
            {-.80f,.055f},{-.893f,.137f},{-.93f,.281f},{-.879f,.505f},
            {-.735f,.747f},{-.548f,.905f},{-.29f,.993f},{-.035f,.978f},
            {.188f,.89f},{.423f,.716f},{.616f,.504f},{.791f,.298f},
            {.955f,.182f},{1.062f,.146f},{1.085f,.105f}
        };
        constexpr Band onions[]={
            {-.801f,.086f},{-.831f,.223f},{-.792f,.397f},{-.675f,.623f},
            {-.457f,.849f},{-.22f,.963f},{-.015f,1.f},{.24f,.94f},
            {.454f,.8f},{.619f,.585f},{.747f,.341f},{.822f,.224f},
            {.927f,.146f},{1.038f,.066f}
        };
        constexpr Band pom[]={
            {-.692f,.061f},{-.793f,.14f},{-.867f,.309f},{-.856f,.484f},
            {-.787f,.65f},{-.627f,.835f},{-.453f,.935f},{-.264f,.979f},
            {-.065f,.998f},{.212f,.975f},{.432f,.896f},{.604f,.767f},
            {.726f,.623f},{.806f,.448f},{.843f,.317f},{.901f,.228f},
            {.957f,.204f},{.974f,.155f},{.923f,.105f}
        };
        std::span<const Band> profile=pom;
        constexpr float figLengths[]={.94f,1.08f,.87f,1.01f,.97f,1.11f};
        constexpr float onionLengths[]={.87f,1.11f,.97f,1.06f,.92f,1.16f};
        constexpr float pomLengths[]={1.f,1.072f,.90f,.96f,1.08f,1.02f};
        aspect=pomLengths[t];
        size=.047f;
        if(k==Item::Figs) {profile=figs;aspect=figLengths[t];size=.033f;}
        if(k==Item::Onions) {profile=onions;aspect=onionLengths[t];size=.040f;}
        phase=2.4f*t+.153f;
        for(size_t i=0;i+1<profile.size();i++) {
            auto a=profile[i],b=profile[i+1];
            auto left=i ? profile[i-1] : a;
            auto right=i+2<profile.size() ? profile[i+2] : b;
            shape.push_back(a);
            shape.push_back({(a.y+b.y)*.5f+(a.y+b.y-left.y-right.y)*.0625f,
                             (a.r+b.r)*.5f+(a.r+b.r-left.r-right.r)*.0625f});
        }
        shape.push_back(profile.back());
    }

    V3 axis(float y) const {
        float stem=kind==Item::Figs ? .203f : .082f;
        return up*(y*aspect)+radial(phase)*(.038f*y+sq(saturate(y))*stem);
    }

    // A narrow cleft follows the bending neck of a fig. Shallow ribs
    // die away at the heel and run together below its stalk.
    float rib(float a,float y) const {
        float b=a+phase+.17f*y+.12f*sinf(2*a+.69f*y+phase);
        float flute=cosf((7+type%3)*b+.4f*cosf(b*3-.82f*y));
        return (.44f*flute+.56f*sq(saturate(flute)))*bell((y-.34f)*1.17f);
    }

    float bruise(float a,float y) const {
        float b=a-phase-.31f*y;
        float high=-.32f+.144f*(type%5);
        return bell((1-cosf(b+.27f))*12)*bell((y-high)*3.2f)
              +.65f*bell((1-cosf(b+2.20f))*16)*bell((y+.27f)*4.2f);
    }

    V3 point(float row,float a) const {
        int i=std::min(int(shape.size())-2,int(row));
        float y=mix(shape[i].y,shape[i+1].y,row-i);
        float r=mix(shape[i].r,shape[i+1].r,row-i);
        float b=a+.11f*y+phase;
        float warp=.037f*sinf(b*2+y*.9f)+.023f*cosf(b*3-.81f*y);
        float lobe=.012f*cosf(5*b+phase*.7f);
        if(kind==Item::Figs) {
            // Irregular creases follow the narrowing shoulder. Leave a
            // shallow cleft above the heavy, off-centre lower cheek.
            float crease=bell((1-cosf(b-.32f*y))*38);
            warp+=.048f*sinf(b+2*y)-.095f*crease*bell((y-.024f)*1.58f);
            warp+=(type%3-1.f)*.15f*bell((y-.59f)*3.8f);
            lobe=-.065f*rib(a,y)-.093f*bruise(a,y);
        } else if(kind==Item::Onions) {
            warp+=.05f*sinf(3*b+.5f*y)*bell(y*1.4f);
            lobe=.005f*cosf(8*b+.72f*sinf(3*b));
        } else {
            // The seed chambers push shallow unequal faces into the rind.
            int chambers=5+type%3;
            float ribs=cosf(chambers*b+.24f*sinf(3*b));
            lobe=(-.031f*ribs-.028f*sq(saturate(ribs)))*bell(.65f*y);
            warp+=.044f*sinf(2*b+phase)*bell((y-.51f)*2)-.066f*bruise(a,y);
        }
        float sag=.047f*sinf(b+phase)+.012f*cosf(3*b+.5f);
        V3 v=axis(y)+radial(a)*(r*(1+warp+lobe))+up*(r*sag);
        return v*size;
    }

    Coat skin(float row,float a) const {
        float y=mix(shape[int(row)].y,shape[int(row)+1].y,row-int(row));
        // Project pigment across the skin in space. Every change in
        // hue dies out smoothly around the eye and stem of the fruit.
        V3 p=point(row,a)/size;
        float x=dot(p,radial(phase)),z=dot(p,radial(phase+PI*.5f));
        float blush=.47f*x+.21f*sinf(2*z+1.3f*y+phase)+.16f*cosf(1.9f*x-2.5f*y);
        float freckles=.024f*sinf(15*x+13*y)*cosf(11*z-8*y)+.013f*sinf(22*z+19*x-17*y);
        float pressure=bruise(a,y);
        float specks=sinf(13*x+3*z+phase)*sinf(18*z-4*y)*sinf(15*y+3*x);
        float bloom=saturate(.49f+.26f*sinf(3*x-2*y)+.19f*cosf(4*z+3*y+.645f*type)
                    +.016f*specks+.058f*cosf(6*x+6*z)-.43f*pressure);
        V3 color;
        if(kind==Item::Figs) {
            constexpr Tint pigment[]={0x140512,0x0b050e,0x250a11,0x1b080e,0x423609,0x221e09};
            V3 skin=untint(pigment[type]);
            V3 neck=untint(type<4 ? 0x30220b : 0x584419);
            float tip=saturate((y-.37f+.12f*blush+.041f*rib(a,y))*1.45f);
            color=mix(skin,neck,tip*tip*(3-2*tip));
            color*=1+.26f*blush+freckles+.13f*rib(a,y)+.028f*specks;
            color=mix(color,V3{.103f,.090f,.138f},.40f*sq(bloom)*saturate(1-y));
            color=mix(color,V3{.048f,.012f,.012f},pressure*.51f);
            float patch=.86f+.32f*sinf(5*x+2*y)+.28f*cosf(3*z+8*y);
            if(type!=2 && type!=4)
                return {FUR,tint(color/V3{.53f,.458f,.353f}),.016f*patch};
            return {PIGMENT,tint(color/.91f),.016f*patch};
        }
        // Leave the fine fibre and pore structure to the continuous
        // material fields. The mesh carries only broad shifts in colour.
        if(kind==Item::Onions) {
            constexpr Tint pigment[]={0x722c09,0x57240a,0x713f19,0x662510,0x561b0c,0x603709};
            float dry=.17f+.18f*blush-.16f*y;
            color=mix(untint(pigment[type]),V3{.54f,.276f,.122f},saturate(dry));
            return {BULB,tint(color/V3{.63f,.32f,.16f}),0};
        }
        constexpr Tint pigment[]={0x4e0a06,0x671409,0x460609,0x580e04,0x49150a,0x530409};
        float fair=saturate(.31f+.51f*blush+.23f*y+.045f*type);
        color=mix(untint(pigment[type]),V3{.434f,.136f,.048f},fair*fair);
        color*=1-.31f*saturate((y-.71f)*3.8f);
        color=mix(color,V3{.065f,.024f,.008f},pressure*.43f);
        return {RIND,tint(color/V3{.53f,.264f,.128f}),.003f+.004f*pressure};
    }
};

void figEnds(Mesh& m,const Crop& f,Rng& rng) {
    V3 stem=f.axis(1.04f)*f.size;
    V3 slant=radial(f.phase);
    float length=rng.range(.0088f,.0185f);
    V3 side=normalize(slant*rng.range(.45f,1.35f)+up);
    V3 tip=stem+side*length+cross(side,up)*(.0036f*cosf(f.phase));
    geo::tube(m,{{stem-up*.002f,.0045f},{stem+side*(length*.32f),.0036f},
                {tip-side*(length*.23f),.0028f},{tip,.0024f}},
                PIGMENT,12,0x3a3108);
    // The sap dries around an angled break. Thin fibres project past it.
    geo::post(m,tip-side*.0006f,tip+side*.00037f,.00241f,.0022f,PIGMENT,11,.0001f,0x796326);
    for(int i=0;i<5;i++) {
        V3 v=radial(TAU*i/5);
        geo::tube(m,{{tip+v*.0017f-side*.0009f,.00048f},
                     {tip+v*.002f+side*rng.range(.0003f,.0019f),.00012f}},
                     PIGMENT,5,0x725121);
    }
    V3 eye=f.axis(-.834f)*f.size;
    geo::ellipsoid(m,eye,{.0036f,.0019f,.0036f},PIGMENT,12,5,0x2f0603);
    for(int i=0;i<6;i++) {
        V3 d=radial(TAU*i/6);
        geo::tube(m,{{eye+d*.0017f,.00067f},
                     {eye+d*.0028f-up*.0014f,.0008f},
                     {eye+d*.0048f-up*.0023f,.0004f}},PIGMENT,5,0x6a2820);
    }
}

void corkScars(Mesh& m,const Crop& f,Rng& rng) {
    // The cork on the side of a rubbed fruit breaks into short tapered
    // fissures with a few smaller dry forks. Keep the dark heart visible.
    for(unsigned j=0;j<1+f.type%3;j++) {
        float a=f.phase+1.83f*j;
        float start=f.shape.size()*rng.range(.17f,.67f);
        float span=f.shape.size()*rng.range(.053f,.155f);
        float lean=rng.range(-.23f,.23f);
        std::vector<Knot> crack;
        for(int q=0;q<=9;q++) {
            float t=q/9.f;
            float angle=a+lean*t+rng.range(-.019f,.019f);
            V3 p=f.point(start+t*span,angle);
            float width=.00013f+.00038f*sinf(t*PI);
            crack.push_back({p,width});
            if(q==4 || (j==0 && q==6)) {
                float offset=q==4 ? .083f:-.067f;
                geo::tube(m,{{p,.00035f},
                    {f.point(start+(t+.11f)*span,angle+offset*.56f),.00028f},
                    {f.point(start+(t+.36f)*span,angle+offset),.00007f}},
                    PIGMENT,5,0x491c0c);
            }
        }
        geo::tube(m,crack,PIGMENT,5,j%2 ? 0x481e0d : 0x642f18);
        for(auto& knot:crack) {
            knot.p+=radial(a)*(knot.radius*.78f);
            knot.radius*=.34f;
        }
        geo::tube(m,crack,PIGMENT,4,0x310b05);
    }
}

void calyx(Mesh& m,const Crop& f,Rng& rng) {
    V3 throat=f.axis(.932f)*f.size;
    int leaves=5+f.type%3;
    geo::ellipsoid(m,throat,{.0076f,.0018f,.0076f},RIND,12,4,0x491505);
    constexpr float turns[]={.69f,1.84f,-.49f,1.24f,2.05f,.23f};
    constexpr float lengths[]={.015f,.013f,.018f,.0117f,.0146f,.0165f};
    constexpr Tint colors[]={0x9d3313,0xbd572e,0x6f271a,0x82230c,0x986536,0x772212};
    // Thick recurved sepals, creased down their midribs. One side
    // of a crown gets pressed in, or a brittle tip breaks away.
    for(int k=0;k<leaves;k++) {
        float phase=TAU*k/leaves+.064f*sinf(k*4+f.phase);
        float height=lengths[f.type]*rng.range(.75f,1.28f);
        bool broken=k==0 || (f.type==3 && k==leaves-2);
        float lost=broken ? rng.range(.26f,.55f):0;
        float bend=turns[f.type]+.67f*sinf(phase+f.phase)+rng.range(-.36f,.51f);
        bend=clamp(bend,-.56f,2.25f);
        float drift=rng.range(-.35f,.42f);
        float tilt=rng.range(-.48f,.57f);
        std::vector<V3> patch;
        for(int i=0;i<=7;i++) for(int j=-3;j<=3;j++) {
            float t=i/7.f,u=j/3.f;
            float v=t*(1-lost*(1+.064f*sinf(8*u+f.phase)*sq(t)));
            float opening=bend*v;
            float r=.0074f+(fabsf(bend)>.001f ? (1-cosf(opening))/bend:0)*height;
            float y=-.0012f+(fabsf(bend)>.001f ? sinf(opening)/bend:v)*height;
            float angle=phase+v*drift;
            V3 across=cross(radial(angle),up);
            float w=.0084f*(3.5f/leaves)*(1-.91f*sq(v));
            float fold=w*(.21f*(1-fabsf(u))+.044f*sinf(7*u+phase+v));
            V3 p=throat+radial(angle)*r+up*y+across*(w*u);
            p+=(radial(angle)*cosf(opening)-up*sinf(opening))*
                (fold+tilt*w*u*v-.00056f*sq(u)*sinf(PI*v));
            patch.push_back(p);
        }
        geo::sheet(m,7,8,patch,.00019f,RIND,fade(colors[f.type],rng.range(.61f,1.07f)));
    }
    for(unsigned i=0;i<10+2*f.type;i++) {
        V3 direction=radial(TAU*i*.618f);
        V3 start=throat+direction*rng.range(.001f,.0043f);
        V3 middle=start+direction*.0013f+up*rng.range(.0027f,.0054f);
        V3 end=middle+cross(up,direction)*rng.range(-.002f,.0019f)+up*rng.range(.0007f,.0033f);
        geo::tube(m,{{start,.00057f},{middle,.00034f},{end,.00017f}},PIGMENT,4,0x482006);
        if(i%3) geo::ellipsoid(m,end,{.00056f,.00077f,.00041f},PIGMENT,5,3,
                               rng.chance(.56f) ? 0x1c0e02:0x663c0b);
    }
    V3 heel=f.axis(-.747f)*f.size;
    geo::post(m,heel+up*.004f,heel-up*.0027f,.0046f,.003f,BARK,12,.0005f);
    if(f.type%2) geo::tube(m,{{heel,.0027f},{heel-up*.005f,.0023f},
        {heel+V3{.004f,-.010f,-.002f},.00145f}},BARK,8);
}

void onionSkin(Mesh& m,const Crop& f,Rng& rng) {
    // Start each torn flap underneath its neighbour. Broad lower tunics
    // follow the bulb. Thin free edges crinkle and turn back in the air.
    // Model the creases as folds with actual edges along the two tears.
    for(int k=0;k<2;k++) for(int side=0;side<2;side++) {
        constexpr int cols=14,rows=17;
        V3 outer[rows][cols],inner[rows][cols];
        float a=f.phase+2.98f*k+.67f*side;
        float from=rng.range(2.8f,7.7f)+side*3.1f,to=rng.range(18.f,23.3f);
        float width=rng.range(1.02f,1.65f)-side*.38f;
        float lift=rng.range(.0031f,.0063f)+side*.0025f;
        float tear=rng.range(.24f,.76f),twist=rng.range(-.31f,.22f);
        float phase=a+TAU*rng.unit();
        float torn=rng.range(1.72f,3.53f);
        float crinkle=rng.range(13.f,20.f);
        Tint color=fade(side ? 0xf8bd69:0xf2a355,rng.range(.78f,.99f));
        for(int i=0;i<cols;i++) {
            float u=i/float(cols-1);
            float split=bell((u-tear)*11);
            float top=to+1.25f*sinf(u*6+phase)+rng.range(-.37f,.37f)-torn*split;
            float low=from+rng.range(-.36f,.36f)+u*1.75f;
            for(int j=0;j<rows;j++) {
                float t=j/float(rows-1);
                float rag=twist*t+.077f*sinf(t*6+phase)+rng.range(-.015f,.015f)*sq(2*u-1);
                float roll=saturate((u-.56f)*2.273f)*saturate((t-.14f)*1.56f);
                float angle=a+rag+(u-.5f)*width-.267f*sq(roll)*roll+.034f*sinf(11*t+phase)*u;
                float row=mix(low,top,t);
                float edge=1.39f*sq(roll)+.87f*sq(t)*sq(t)*(.83f+.44f*sinf(9*u+phase));
                float gap=mix(-.00082f,.00095f+.0013f*side,saturate(t*3.7f));
                float folds=(sinf(crinkle*u+1.8f*t)+.53f*sinf(11*u-2.8f*t+phase))*t*.00078f;
                float rise=gap+lift*edge+folds;
                V3 p=f.point(row,angle)+radial(angle)*rise;
                p.y+=lift*(.61f*edge-.42f*sq(t)*split)+.00050f*sinf(15*u+t*3);
                outer[j][i]=p;
            }
        }
        V3 normal[rows][cols];
        for(int j=0;j<rows;j++) for(int i=0;i<cols;i++) {
            V3 v=outer[std::min(rows-1,j+1)][i]-outer[std::max(0,j-1)][i];
            V3 u=outer[j][std::min(cols-1,i+1)]-outer[j][std::max(0,i-1)];
            normal[j][i]=normalize(cross(v,u));
            inner[j][i]=outer[j][i]-normal[j][i]*.000185f;
        }
        auto tissueFace=[&](V3 a,V3 b,V3 c,V3 na,V3 nb,V3 nc,Tint tone) {
            V3 n=normalize(cross(b-a,c-a));
            auto blend=[&](V3 v) {return dot(n,v)<.30f ? n:v;};
            m.smooth(a,b,c,blend(na),blend(nb),blend(nc),PEEL,tone);
        };
        for(int j=0;j+1<rows;j++) for(int i=0;i+1<cols;i++) {
            V3 a=outer[j][i],b=outer[j+1][i],c=outer[j+1][i+1],d=outer[j][i+1];
            V3 e=inner[j][i],g=inner[j+1][i],h=inner[j+1][i+1],l=inner[j][i+1];
            V3 na=normal[j][i],nb=normal[j+1][i],nc=normal[j+1][i+1],nd=normal[j][i+1];
            tissueFace(a,b,c,na,nb,nc,color);
            tissueFace(a,c,d,na,nc,nd,color);
            tissueFace(e,l,h,-na,-nd,-nc,color);
            tissueFace(e,h,g,-na,-nc,-nb,color);
            if(j==0) m.quad(a,d,l,e,PEEL,color);
            if(j==rows-2) m.quad(b,g,h,c,PEEL,0xffd695);
            if(i==0) m.quad(a,e,g,b,PEEL,color);
            if(i==cols-2) m.quad(c,h,l,d,PEEL,0xffd583);
        }
    }
    // A longitudinal tear at a shoulder leaves a little scroll still
    // attached to the bulb. Its dry end rolls outward past the tangent.
    for(unsigned i=0;i<1+f.type%2;i++) {
        float a=f.phase+.50f+i*2.98f;
        V3 start=f.point(16,a)-radial(a)*.00082f;
        V3 across=cross(radial(a),up);
        std::vector<V3> strip;
        float span=.011f+.002f*cosf(f.phase);
        float turn=2.83f+.44f*sinf(f.phase+2*i);
        for(int j=0;j<=16;j++) for(int k=-2;k<=2;k++) {
            float t=j/16.f,u=k*.5f;
            float bend=t*turn-.38f;
            V3 p=start+up*(span*(sinf(bend)+sinf(.38f)));
            p+=radial(a)*(span*(cosf(.38f)-cosf(bend)));
            p+=across*(.0045f*u*(1-.73f*t)+.0052f*t*t);
            p+=(radial(a)*cosf(bend)-up*sinf(bend))*(.0016f*sq(u)+.00073f*sinf(t*7+u));
            strip.push_back(p);
        }
        geo::sheet(m,5,17,strip,.000185f,PEEL,i ? 0xffc78e:0xe7ad66);
    }
    V3 neck=f.axis(.85f)*f.size;
    V3 direction=radial(f.phase);
    // A clipped neck dries down to a pinched cluster of folded
    // inner fibres. The six outer wrappings curl away as it shrinks.
    V3 centre=f.axis(1.018f)*f.size;
    for(int k=0;k<4;k++) {
        float a=TAU*k/4+f.phase;
        V3 d=radial(a),across=cross(d,up);
        V3 base=centre+d*.00146f;
        float h=.0048f+.0029f*sinf(4*a+1.08f*k);
        std::vector<V3> pith;
        for(int j=0;j<=4;j++) for(int i=-2;i<=2;i++) {
            float u=i*.5f,t=j*.25f;
            float y=h*t*(1+.16f*u-.10f*u*u);
            pith.push_back(base+up*y+across*(.00166f*u)+
                           d*(.00049f*(1-u*u)+.0021f*sq(t))+.00034f*t*direction);
        }
        geo::sheet(m,5,5,pith,.00026f,PEEL,k%2 ? 0xeeae52:0xfad678);
    }
    for(int k=0;k<6;k++) {
        float a=k*TAU/6;
        float h=rng.range(.016f,.030f),bend=rng.range(.003f,.016f);
        std::vector<V3> leaf;
        float turn=rng.range(.96f,2.95f);
        V3 along=normalize(radial(a)+direction*.58f);
        V3 across=cross(along,up);
        V3 base=neck+radial(a)*.0059f;
        for(int i=0;i<=14;i++) for(int j=-2;j<=2;j++) {
            float t=i/14.f,u=j*.5f;
            float curl=turn*saturate(2*t-1);
            V3 centre=base+up*(h*.5f*(std::min(2*t,1.f)+sinf(curl)/turn));
            centre+=along*((h*.5f+bend*.16f)*(1-cosf(curl))/turn);
            V3 folded=along*cosf(curl)-up*sinf(curl);
            V3 p=centre+across*((.0038f-.0026f*t)*u);
            p+=folded*(.0013f*(1-u*u)+.00052f*t*u*sinf(k));
            leaf.push_back(p);
        }
        geo::sheet(m,5,15,leaf,.00021f,PEEL,k%2 ? 0xffdb99:0xf7ba64);
    }
    V3 heel=f.axis(-.811f)*f.size;
    geo::ellipsoid(m,heel,{.007f,.0022f,.007f},PIGMENT,12,5,0x77401b);
    for(int k=0;k<18;k++) {
        V3 d=radial(TAU*k/18);
        V3 start=heel+d*rng.range(.001f,.0055f);
        float len=rng.range(.004f,.0135f);
        V3 bent=normalize(d*rng.range(.16f,.85f)-up);
        V3 stray=cross(up,d)*rng.range(-.004f,.004f);
        geo::tube(m,{{start,.00052f},{start+bent*len*.4f,.00040f},
                     {start+bent*len*.77f+stray*.39f,.00032f},
                     {start+bent*len+stray,.00012f}},
                     ROPE,5,k%2?0x8d6b43:0xb08f6a);
    }
}

Mesh fruit(Item item,unsigned style) {
    Mesh m;
    Rng rng(4376+style);
    Crop f(item,style);
    int samples=int(f.shape.size()-1)*(item==Item::Onions ? 2:3)/2;
    float step=(f.shape.size()-1)/float(samples);
    auto point=[&](int row,float angle) {return f.point(row*step,angle);};
    auto coat=[&](int row,float angle) {return f.skin((row+.5f)*step,angle);};
    Rng bloom(27428+style);
    thrown(m,samples+1,60,point,coat,bloom);
    if(item==Item::Figs) figEnds(m,f,rng);
    else if(item==Item::Onions) onionSkin(m,f,rng);
    else calyx(m,f,rng);
    if(item!=Item::Onions) corkScars(m,f,rng);
    return m;
}

// Drop each fruit onto the lowest seat, allowing for the taper of the
// basket and the change in height as flatter fruit tip onto their sides.
template<class Add>
void fill(Item item,uint32_t seed,Add add) {
    Rng rng(87533u+seed);
    struct Seat { V3 p; float r,h; };
    std::vector<Seat> layer;
    for(int i=0;i<220;i++) {
        unsigned style=rng.index(6);
        if(item==Item::Figs && style>=4 && rng.chance(.58f)) style=rng.index(4);
        Crop crop(item,style);
        float scaleFactor=rng.range(.81f,1.08f);
        float yaw=rng.range(0,TAU),roll=rng.range(0,TAU);
        float tilt=acosf(rng.range(-.58f,1.f));
        if(rng.chance(.48f)) tilt*=.47f;
        float r=crop.size*scaleFactor;
        float aspect=crop.aspect*(item==Item::Onions ? .86f:.93f);
        float h=r*mix(1.f,aspect,sq(cosf(tilt)));
        Seat best{};
        float limit=std::min(item==Item::Pomegranates ? .270f:.289f,
                            .353f-r*std::max(1.08f,1.55f*crop.aspect*cosf(tilt)));
        for(int j=0;j<38;j++) {
            float reach=(.216f-r)*sqrtf(rng.unit());
            V3 p=radial(TAU*rng.unit())*reach;
            float atWall=asinf(clamp((reach+r-.152f)/.067f,0,1.f))*.144f+.010f;
            p.y=std::max(.018f+r,atWall);
            for(const auto& other:layer) {
                float d2=sq(p.x-other.p.x)+sq(p.z-other.p.z);
                float supported=1-d2/sq(.966f*(other.r+r));
                if(supported>0) p.y=std::max(p.y,other.p.y+sqrtf(supported)*(other.h+h)*.971f);
            }
            float score=p.y+.056f*sq(reach/.18f);
            if(score<limit) {
                best={p,r,h};
                limit=score;
            }
        }
        if(!best.r) break;
        if(best.p.y<.085f) {
            // Keep the crown above the weave with the heel on the mat.
            tilt*=.05f;
            best.h=r*aspect;
        }
        layer.push_back(best);
        Affine pose=translate(best.p)*rotY(yaw)*rotZ(tilt)*rotY(roll)*scale(scaleFactor);
        Tint color=tint({rng.range(.74f,1),rng.range(.68f,1),rng.range(.66f,1)});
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
    auto cloth=[&](int i,float a)->Coat {
        float h=bag[i].y;
        float grit=bell(h/86.f)*(.18f+.06f*sinf(3*a+h*.016f));
        float rub=.09f*bell((h-524)/16);
        return {FABRIC,fade(i>=33 ? 0x8a6d50u:0xd6b788u,1-grit-rub)};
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
    fringe(m,{.125f,.414f,.081f},{.021f,-.024f,.016f},.004f,85871);
    for(float a:{.05f,PI+.05f}) {
        std::vector<Knot> welt;
        for(int i=2;i<=31;i++) welt.push_back({point(i,a),.003f});
        geo::tube(m,welt,FABRIC,6,0xa08158);
    }
    std::vector<Knot> hem;
    for(int j=0;j<pleats;j++) hem.push_back({point(32,TAU*j/pleats),.003f});
    hem.push_back(hem.front());
    geo::tube(m,hem,FABRIC,5,0xab8f60);
    for(int j=1;j<pleats;j+=4) {
        float a=TAU*j/pleats;
        V3 start=point(31,a);
        V3 edge=point(32,a);
        geo::tube(m,{{start,.00066f},{edge+radial(a)*.0028f,.00072f},
                 {edge+up*.0034f,.00071f},{point(33,a),.00061f}},ROPE,5,0x986c3f);
    }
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
        float pinch=.0114f*bite;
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
        a.y=fmaxf(.002f,a.y-.003f*bell(a.y/.036f));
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
            float stain=bell(a.p.y/.060f)*(.19f+.04f*sinf(a.p.z*21+a.p.x*12));
            Tint flax=fade(0xd2b485,1-stain);
            m.smooth(a.p,b.p,c.p,a.n,b.n,c.n,FABRIC,flax);
            m.smooth(a.p,c.p,d.p,a.n,c.n,d.n,FABRIC,flax);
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
    fringe(m,{.201f,.312f,.073f},{.024f,-.006f,.048f},.005f,22198);
    return m;
}


// Assemble boards by grain direction. Each set is returned with local
// grain on Y and brought back into the crate frame at placement.
Affine grain(int axis) {
    if(axis==3) return {};
    return axis==0 ? rotZ(-PI/2) : axis==1 ? Affine{} : rotX(PI/2);
}

// Split timber dressed with an adze. Run broad and narrow facets along
// the grain, taking larger bites out of two edges near the end checks.
void riven(Mesh& m,Rng& rng,V3 centre,V3 size,Tint color) {
    V3 run,width;
    if(size.x>size.y && size.x>size.z) {run={1,0,0};width=up;}
    else if(size.y>size.z) {run=up;width={0,0,1};}
    else {run={0,0,1};width={1,0,0};}
    V3 thick=cross(run,width);
    float h=dot(run,size)*.5f,x=dot(width,size)*.5f,z=dot(thick,size)*.5f;
    V3 bow=(width*rng.range(-1.f,1.f)+thick*rng.range(-1.f,1.f))*.0016f;
    V3 taper=width*rng.range(-.0014f,.0014f)+thick*rng.range(-.0012f,.0012f);
    float c=rng.range(.0014f,.0026f);
    constexpr float stations[]={0,.012f,.041f,.108f,.28f,.49f,.66f,.841f,.927f,.986f,1};
    int check=rng.index(4),scuff=rng.index(4);
    int station=2+rng.index(7);
    using Ring=std::array<V3,8>;
    Ring prev{};
    for(int i=0;i<11;i++) {
        float t=stations[i];
        float u=2*t-1;
        bool end=i==0||i==10;
        V3 p=centre+run*(h*u)+bow*(1-u*u)+taper*u;
        float a=x-rng.range(.0001f,.0012f)-(end ? .002f:0);
        float b=z-rng.range(.0001f,.0012f)-(end ? .002f:0);
        Ring row;
        for(int k=0;k<4;k++) {
            float sx=k==0||k==3 ? 1.f:-1.f,sz=k<2 ? 1.f:-1.f;
            float chip=k==check ? .008f*bell((i-station)*1.44f):0.f;
            if(k==scuff) chip+=.009f*bell((i-9.5f)*.82f);
            float cut=std::min(std::min(a,b)*.86f,c*rng.range(.72f,1.18f)+chip);
            V3 tip=p+width*(a*sx)+thick*(b*sz);
            tip-=width*(sx*chip*.48f)+thick*(sz*chip*.23f);
            if(end) tip-=run*(u*rng.range(0,.0054f));
            row[2*k]=tip-(k%2 ? width*sx:thick*sz)*cut;
            row[2*k+1]=tip-(k%2 ? thick*sz:width*sx)*cut;
            if(centre.y<.02f) {
                row[2*k].y=fmaxf(row[2*k].y,0.f);
                row[2*k+1].y=fmaxf(row[2*k+1].y,0.f);
            }
        }
        for(int j=0;j<8;j++) {
            int k=(j+1)%8;
            if(i>0) {
                float exposed=j%2 ? 1 : rng.range(1.08f,1.27f);
                m.quad(prev[j],prev[k],row[k],row[j],WOOD,fade(color,exposed));
            }
            if(i==0) m.tri(p,row[k],row[j],WOOD,color);
            if(i==10) m.tri(p,row[j],row[k],WOOD,color);
        }
        prev=row;
    }
}

// Two holes bored in one plank. A round core with softened arrises
// broadens under the hanging rope. Keep the wear on the exit face.
void boredEnd(Mesh& m,float s,Rng& rng,Tint color) {
    constexpr int n=48;
    for(float d:{-1.f,1.f}) {
        float z0=.092f*d;
        float z1=d>0?0:-.198f,z2=d>0?.198f:0;
        V3 corners[]={{0,.384f,z1},{0,.384f,z2},{0,.279f,z2},{0,.279f,z1}};
        V3 ring[13][n];
        float phase=rng.range(0,TAU);
        for(int j=0;j<n;j++) {
            int k=j/(n/4);
            V3 edge=mix(corners[k],corners[(k+1)%4],float(j%(n/4))/(n/4));
            float angle=(j-n/8)*TAU/n;
            V3 dir{0,cosf(angle),sinf(angle)};
            V3 mid{0,.336f,z0};
            float bite=sq(saturate(-dir.y+.096f*dir.z));
            float off=.00028f*sinf(3*angle+phase)+.00011f*cosf(7*angle);
            V3 hole=dir*(.0136f+off+.00044f*bite);
            V3 lip=dir*(.0039f+.0035f*bite+.00030f*sinf(5*angle-phase));
            V3 bevel=edge;
            bevel.y=clamp(edge.y,.281f,.382f);
            bevel.z=clamp(edge.z,-.196f,.196f);
            if(fabsf(edge.z)<.000001f) bevel.z=0;
            V3 run{s,0,0};
            ring[0][j]=edge+run*.270f;
            ring[1][j]=bevel+run*.268f;
            ring[2][j]=mid+hole+lip*.76f+run*.268f;
            ring[3][j]=mid+hole+lip*.32f+run*.26842f;
            ring[4][j]=mid+hole+lip*.09f+run*.26945f;
            ring[5][j]=mid+hole+run*.271f;
            ring[6][j]=mid+hole+run*.285f;
            ring[7][j]=mid+hole+lip*.14f+run*.28745f;
            ring[8][j]=mid+hole+lip*.52f+run*.28932f;
            ring[9][j]=mid+hole+lip+run*.290f;
            ring[10][j]=bevel+run*.290f;
            ring[11][j]=edge+run*.288f;
            ring[12][j]=ring[0][j];
        }
        constexpr float wear[]={1,1,1.05f,.95f,.85f,.76f,.88f,1.06f,1.13f,1,1,1};
        for(int i=0;i<12;i++) for(int j=0;j<n;j++) {
            int k=(j+1)%n;
            if(i==11 && fabsf(ring[11][j].z)<1.e-6f && fabsf(ring[11][k].z)<1.e-6f) continue;
            Tint tone=fade(color,wear[i]);
            int a=s>0?k:j,b=s>0?j:k;
            m.quad(ring[i][a],ring[i][b],ring[i+1][b],ring[i+1][a],WOOD,tone);
        }
    }
}

void laidHandle(Mesh& m,float s) {
    constexpr V3 points[]={
        {265,337,-92},{295,337,-92},{323,331,-92},{343,317,-82},
        {355,300,-59},{359,285,-27},{359,282,0},{359,285,27},
        {355,300,59},{343,317,82},{323,331,92},{295,337,92},{265,337,92}
    };
    // An overhand stopper is an open trefoil. Lift the alternating
    // crossings off one another, then draw the tail down the inside.
    // Continue the three strands all the way through to the cut.
    std::vector<V3> curve;
    auto stopper=[&](float d) {
        std::vector<V3> knot;
        for(int i=0;i<=63;i++) {
            float t=mix(-150.f,132.f,i/63.f)*PI/180;
            // Flatten the knot against the end board under tension,
            // leaving a clear 426 mm across the rolls of wool.
            V3 p{242.5f-10.1f*(cosf(t)-2*cosf(2*t)),321+13*(sinf(t)+2*sinf(2*t)),
                 105+13*sinf(3*t)};
            knot.push_back(p*V3{s,1,d}*.001f);
        }
        for(int j=1;j<=12;j++) {
            float a=(84-10.5f*j)*PI/180;
            V3 p{243.7f+15*cosf(a),289.9f+15*sinf(a),112.64f+11*sinf(j*PI/24)};
            knot.push_back(p*V3{s,1,d}*.001f);
        }
        for(int j=1;j<=4;j++) {
            V3 p{254.85f-3*j,279.86f-3.33f*j,123.64f};
            knot.push_back(p*V3{s,1,d}*.001f);
        }
        fringe(m,knot.back()-up*.0048f,{-s*.017f,-.012f,d*.003f},.0079f,5411+int(23*s+13*d));
        if(d<0) curve.insert(curve.end(),knot.rbegin(),knot.rend());
        else curve.insert(curve.end(),knot.begin(),knot.end());
    };
    stopper(-1);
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
    stopper(1);
    // The unloaded grip rests against the bottom of the bored hole.
    for(V3& p:curve) p.y-=.0048f;
    std::vector<Knot> strand[3];
    V3 old{},x;
    float twist=0;
    for(size_t i=0;i<curve.size();i++) {
        V3 p=curve[i],a=curve[i?i-1:0],b=curve[std::min(i+1,curve.size()-1)];
        V3 dir=normalize(normalize(p-a)+normalize(b-p));
        // Parallel transport avoids a half-turn where the working
        // end of the rope dips vertically through the loop.
        if(i==0) x=normalize(cross(dir,up));
        else {
            V3 k=cross(old,dir);
            x=normalize(x+cross(k,x)+cross(k,cross(k,x))/(1+dot(old,dir)));
        }
        old=dir;
        V3 y=cross(dir,x);
        float slack=saturate((fabsf(p.x)-.262f)*42);
        float r=mix(.00420f,.0055f,slack);
        twist+=TAU*length(p-a)/mix(.056f,.048f,slack);
        for(int ply=0;ply<3;ply++) {
            float angle=TAU*ply/3+twist;
            V3 d=x*cosf(angle)+y*sinf(angle);
            strand[ply].push_back({p+d*r,r+.00010f});
        }
    }
    for(int ply=0;ply<3;ply++)
        geo::tube(m,strand[ply],ROPE,8,fade(0xba8754,1-.10f*ply));
    // Serve the side that rubs against the lower edge of each bore.
    for(float d:{-1.f,1.f}) {
        std::vector<Knot> whipping;
        for(int j=0;j<=96;j++) {
            float a=TAU*j/16.f,t=j/96.f;
            V3 p={s*(.293f+.016f*t),.3324f-.0021f*t,.092f*d};
            p+=V3{0,sinf(a),cosf(a)}*.0107f;
            whipping.push_back({p,.0014f});
        }
        geo::tube(m,whipping,ROPE,6,0x94703d);
    }
}

Mesh grips(bool slung) {
    Mesh m;
    for(float s:{-1.f,1.f}) laidHandle(m,s);
    if(!slung) return m;
    // Ease in the deeper fall beyond the serving. Bend all three
    // wound plies together so the frames of the two stopper knots
    // stay fixed. Transport smooth normals by the inverse transpose.
    auto bend=[](V3 p,uint32_t* normal) {
        constexpr float start=.312f, width=.033f, span=.095f;
        float t=saturate((fabsf(p.x)-start)/width);
        if(!t) return p;
        float side=p.x<0 ? -1.f:1.f;
        float k=t*t*(3-2*t);
        float h=.034f*std::max(0.f,1-sq(p.z/span));
        if(normal) {
            float dk=6*t*(1-t)*side/width;
            float dh=h ? -.068f*p.z/sq(span):0;
            V3 n=unpackNormal(*normal);
            n.x=(n.x+dk*h*n.y)/(1-side*.0008f*dk);
            n.z+=k*dh*n.y;
            *normal=packNormal(n);
        }
        return p-V3{side*.0008f,h,0}*k;
    };
    for(auto& t:m.tris) {
        if(fabsf(t.a.x)<.30f) continue;
        Smooth* n=t.smooth==NONE ? nullptr:&m.normals[t.smooth];
        V3 a=bend(t.a,n?&n->a:nullptr);
        V3 b=bend(t.a+t.e1,n?&n->b:nullptr);
        V3 c=bend(t.a+t.e2,n?&n->c:nullptr);
        t.a=a;
        t.e1=b-a;
        t.e2=c-a;
    }
    return m;
}

Mesh crate(int axis) {
    Mesh m;
    Rng rng(63457+axis);
    auto plank=[&](V3 p,V3 size) {
        Tint tone=fade(rng.chance(.18f) ? 0xe8d3b4:0xcce4f5,rng.range(.63f,1.f));
        riven(m,rng,p,size,tone);
    };
    auto pin=[&](V3 a,V3 b,V3 fibre) {
        V3 dir=normalize(b-a),side=cross(dir,fibre);
        V3 shift=fibre*rng.range(-.010f,.010f)+side*rng.range(-.006f,.006f);
        float r=rng.range(.0053f,.0075f);
        a+=shift+fibre*rng.range(-.003f,.003f);
        b+=shift+dir*rng.range(.0012f,.0035f);
        Tint oak=fade(0xe0caa2,rng.range(.72f,1.08f));
        // Leave some of the facets of the drawknife and an angled
        // cut end. One corner shears off where the mallet caught it.
        int n=6+rng.index(4);
        float phase=rng.range(0,TAU),slope=rng.range(-.0013f,.0011f);
        float aspect=rng.range(.76f,.96f);
        V3 toe[9],rim[9],end[9];
        for(int j=0;j<n;j++) {
            float angle=phase+TAU*(j+rng.range(-.15f,.15f))/n;
            V3 along=fibre*cosf(angle)+side*(aspect*sinf(angle));
            float w=r*rng.range(.88f,1.16f);
            float height=slope*sinf(angle)+rng.range(-.00038f,.00032f);
            toe[j]=a+along*(w*.78f);
            rim[j]=b+along*w+dir*(height-(j ? .0012f:.0026f));
            end[j]=b+along*(w*(j ? .91f:.59f))+dir*height;
        }
        for(int j=0;j<n;j++) {
            int k=(j+1)%n;
            m.tri(a,toe[k],toe[j],DARK_WOOD,oak);
            m.quad(toe[j],toe[k],rim[k],rim[j],DARK_WOOD,oak);
            m.quad(rim[j],rim[k],end[k],end[j],DARK_WOOD,fade(oak,1.12f));
            m.tri(b,end[j],end[k],DARK_WOOD,oak);
        }
    };
    constexpr V3 east{1,0,0},south{0,0,1};
    if(axis==0) {
        constexpr float floor[]={-.223f,-.157f,-.074f,.044f,.139f,.223f};
        for(int i=0;i<5;i++)
            plank({0,.039f,(floor[i]+floor[i+1])*.5f},{.58f,.025f,floor[i+1]-floor[i]-.001f});
        // The front has upright boards between ledges. The opposite
        // wall carries two vertical battens over longer horizontal boards.
        constexpr float courses[]={.051f,.121f,.227f,.302f,.396f,.459f};
        for(int i=0;i<5;i++)
            plank({0,(courses[i]+courses[i+1])*.5f,-.210f},
                   {.577f+rng.range(0,.006f),courses[i+1]-courses[i]-.001f,.026f});
        plank({-.003f,.087f,.235f},{.435f,.066f,.027f});
        plank({-.003f,.413f,.235f},{.436f,.088f,.027f});
        // Narrow shoulders of the two ledges fit into the corner
        // stiles. The lower and upper transverse pegs pin these tongues.
        for(float s:{-1.f,1.f}) for(float y:{.086f,.417f})
            plank({s*.222f,y,.235f},{.072f,.034f,.016f});
        for(float z:{-.174f,.174f}) for(float s:{-1.f,1.f})
            for(float y:{.090f,.160f,.238f,.341f,.422f})
                pin({s*.222f,y,z},{s*((y<.12f || y>.39f)?.319f:.290f),y,z},south);
    }
    for(float s:{-1.f,1.f}) {
        if(axis==2) {
            plank({s*.241f,.0134f,0},{.056f,.028f,.441f});
            plank({s*.304f,.085f,0},{.030f,.064f,.448f});
            plank({s*.304f,.424f,0},{.030f,.069f,.444f});
            plank({s*.279f,.422f,0},{.023f,.072f,.396f});
            float a=s>0?.119f:.137f,b=s>0?.205f:.191f;
            float edges[]={.051f,a,b,.279f};
            for(int k=0;k<3;k++)
                plank({s*.279f,(edges[k]+edges[k+1])*.5f,0},
                       {.023f,edges[k+1]-edges[k]-.001f,.396f});
            boredEnd(m,s,rng,s>0 ? 0xc9c3ac:0xc0c3cf);
            for(float x:{-.245f,.244f}) {
                float ys[]={.085f,.176f,.263f,.347f,.422f};
                for(float y:ys)
                    pin({x,y,s*.151f},{x,y,s*.249f},up);
            }
            if(s<0) for(float y:{.090f,.171f,.259f,.351f,.422f})
                pin({.057f,y,-.200f},{.057f,y,-.249f},up);
        }
        if(axis==1) {
            for(float x:{-.244f,.244f}) {
                plank({x,.255f,s*.174f},{.050f,.408f,.049f});
                plank({x,.255f,s*.236f},{x>0?.058f:.047f,.409f,.028f});
            }
            for(float z:{-.178f,-.094f,.009f,.087f,.176f})
                pin({s*.241f,.013f,z},{s*.241f,.050f,z},east);
        }
    }
    if(axis==3) {
        constexpr float edges[]={-.291f,-.192f,-.105f,.038f,.114f,.211f,.289f};
        for(int i=0;i<6;i++) {
            float top=.456f+rng.range(-.006f,.004f);
            float x=(edges[i]+edges[i+1])*.5f;
            plank({x,(top+.051f)*.5f,.210f},{edges[i+1]-edges[i]-.001f,top-.051f,.026f});
            if(i==0 || i==5) continue;
            for(float y:{.086f,.416f})
                pin({x,y,.201f},{x,y,.248f},east);
        }
        plank({.057f,.255f,-.236f},{.043f,.402f,.028f});
    }
    if(axis==1 || axis==3) return m;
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
            for(unsigned i=0;i<2+(seed%2);i++) {
                unsigned stake=((seed>>3)+i*(seed%2 ? 5u:7u))%16;
                add(Item::Freight,1,cageKnot,rotY(stake*TAU/16),tone);
            }
            offset=translate({0,.020f,0});
        }
        add(Item::Amphora,seed%2,[&]{return vessel(Item::Amphora,seed%2);},offset,tone);
        if(item!=Item::OpenAmphora) {
            unsigned plug=seed%2;
            // Carried amphorae and their stoppers share one animation
            // track. Keep both in the same local frame for the hands.
            float twist=item==Item::Freight ? rng.range(-.33f,.33f):0;
            add(Item::Amphora,2+plug,[plug]{return stopper(plug);},offset*rotY(twist));
        }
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
    case Item::SlungCrate: {
        Affine facing=rotY(seed%2 ? PI:0.f);
        Tint board=WHITE;
        for(int i=0;i<4;i++) {
            board=fade(WHITE,rng.range(.73f,1.f));
            add(Item::Crate,i,[i]{return crate(i);},facing*grain(i),board);
        }
        add(item,4,[item]{return grips(item==Item::SlungCrate);},facing,board);
        return;
    }
    case Item::Sack: add(item,0,sack,{},tone); return;
    case Item::Bale: add(item,0,bale,{},tone); return;
    }
    throw std::invalid_argument("unknown prop");
}

} // namespace polis::props
