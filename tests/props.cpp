// Run with no arguments as a host-side construction test, or supply a
// .bin filename to generate the inspection cache. See docs/evidence/props.md.
#include "props.hpp"
#include "geom.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>

namespace {
using namespace polis;
using props::Item;

constexpr std::pair<Item,const char*> items[]={
    {Item::Freight,"freight"},{Item::Amphora,"amphora"},{Item::OpenAmphora,"open"},
    {Item::Hydria,"hydria"},{Item::Jug,"jug"},{Item::DryJug,"dryJug"},
    {Item::Jar,"jar"},{Item::DryJar,"dryJar"},{Item::Bowl,"bowl"},
    {Item::DryBowl,"dryBowl"},{Item::Basket,"basket"},{Item::Figs,"figs"},
    {Item::Onions,"onions"},{Item::Pomegranates,"pomegranates"},
    {Item::Crate,"crate"},{Item::Sack,"sack"},{Item::Bale,"bale"},
    {Item::SlungCrate,"slung"}
};

void require(bool ok,const char* message) {
    if(!ok) throw std::runtime_error(message);
}

void checkTransport() {
    Scene s;
    props::Kit kit(s);
    for(unsigned style=0;style<2;style++) {
        auto begin=s.tris.size();
        auto id=s.placementCount();
        kit.place(Item::Amphora,{},"carried",style);
        require(s.placementCount()==id+2,"carrier needs body and stopper");
        Affine body=s.placementPose(id),cap=s.placementPose(id+1);
        require(length(body.p-cap.p)+length(body.x-cap.x)+length(body.y-cap.y)<1e-6f,
                "stopper changed the carrier's local frame");
        for(float sign:{-1.f,1.f}) {
            V3 grip=props::amphoraGrip;
            grip.x*=sign;
            V3 lo{1},hi{-1};
            for(auto j=begin;j<s.tris.size();j++) {
                auto t=s.tris[j];
                if(t.mat!=TERRACOTTA) continue;
                for(auto v:{t.a,t.a+t.e1,t.a+t.e2}) {
                    V3 d=v-grip;
                    if(fabsf(d.y)<.003f && length(d)<.026f) {
                        lo=minv(lo,d);
                        hi=maxv(hi,d);
                    }
                }
            }
            require(lo.x<-.012f && hi.x>.012f && lo.z<-.013f && hi.z>.013f,
                    "carried amphora no longer spans hand anchors");
        }
    }
}

void check() {
    checkTransport();
    Scene s;
    props::Kit kit(s);
    std::vector<std::array<float,3>> originalStops;
    float originalHang=0;
    size_t freightCost=0;
    for(auto [item,name]:items) {
        auto start=s.tris.size();
        auto meshes=s.meshCount();
        for(unsigned seed=0;seed<2;seed++) kit.place(item,{},name,seed);
        std::cout<<name<<" additional unique triangles "<<s.tris.size()-start<<"\n";
        int inverted=0;
        float knotRoom=1.f,hang=1.f;
        std::vector<std::array<float,3>> stops;
        bool slung=item==Item::SlungCrate;
        if(item==Item::Freight) {
            freightCost=s.tris.size()-start;
            require(freightCost<105224,"unexpected transport jar cost");
        }
        if(slung) {
            require(s.meshCount()==meshes+1,"slung crate copied the timber");
            require(start-freightCost+70224<500000,"original kit exceeded its budget");
            require(s.tris.size()-start<35000,"unexpected grip cost");
        }
        for(size_t i=start;i<s.tris.size();i++) {
            auto t=s.tris[i];
            V3 g=normalize(cross(t.e1,t.e2));
            require(length2(g)>.99f,"invalid triangle");
            // Grip fibres live in case space. A packed row has cores
            // at ±142 mm, with cloth and seizing reaching another 71.
            if(slung) require(t.mat==ROPE,"unexpected material in slung grip");
            if((item==Item::Crate || slung) && t.mat==ROPE) {
                float side=t.a.x<0 ? -1.f:1.f;
                for(auto p:{t.a,t.a+t.e1,t.a+t.e2}) {
                    knotRoom=std::min(knotRoom,side*p.x);
                    if(fabsf(p.x)<.30f) stops.push_back({p.x,p.y,p.z});
                    if(fabsf(p.x)>.335f) hang=std::min(hang,p.y);
                    if(slung) require(fabsf(p.x)<.370f,"sagged grip overshoots");
                }
            }
            if(t.smooth==NONE) continue;
            auto n=s.smooth.at(t.smooth);
            if(dot(g,unpackNormal(n.a))<=0 || dot(g,unpackNormal(n.b))<=0 ||
               dot(g,unpackNormal(n.c))<=0) {
                if(inverted<4) std::cout<<"  inverted "<<int(t.mat)<<" at "
                    <<t.a.x<<" "<<t.a.y<<" "<<t.a.z<<"\n";
                inverted++;
            }
        }
        if(item==Item::Crate || slung) {
            std::cout<<"clear width between stoppers "<<knotRoom*2<<" m, lower edge "<<hang<<" m\n";
            require(knotRoom>.213f && knotRoom<.22f,"unexpected wool clearance");
            std::sort(stops.begin(),stops.end());
            if(slung) {
                require(stops==originalStops,"sag moved the stoppers");
                require(fabsf(originalHang-hang-.034f)<.001f,"unexpected grip drop");
            } else {
                originalStops=std::move(stops);
                originalHang=hang;
            }
        }
        require(!inverted,"inverted shading normal");
    }
    auto count=s.tris.size();
    for(auto [item,name]:items) for(unsigned seed=2;seed<24;seed++)
        kit.place(item,{},name,seed);
    require(count==s.tris.size(),"kit failed to reuse meshes");
    require(count<570000,"unexpected number of unique triangles");
    s.build(0,1.f/60);
    require(s.inventory().size()==std::size(items),"inventory label mismatch");
    for(auto& row:s.inventory()) {
        V3 v=row.hi-row.lo;
        std::cout<<row.label<<" width "<<v.x<<" height "<<v.y<<" depth "<<v.z
                 <<" minY "<<row.lo.y<<"\n";
        require(row.lo.y>-.004f && row.lo.y<.004f,"missing floor contact");
        require(row.hi.y<=.76f && v.x<=.76f && v.z<=.55f,"unexpected kit bounds");
        if(row.label=="figs" || row.label=="onions" || row.label=="pomegranates")
            require(v.y<.36f,"fruit exceeds basket clearance");
        if(row.label=="crate" || row.label=="slung")
            require(row.hi.y<.463f && v.x<.742f && v.z<.510f,"case exceeds freight envelope");
        if(row.label=="freight")
            require(row.hi.y<.7515f && v.x<.425f && v.z<.425f,"jar exceeds freight rack");
    }
    std::cout<<s.meshCount()<<" meshes "<<count<<" unique triangles "
             <<s.instances.size()<<" placements\n";
    Scene moving;
    props::Kit k(moving);
    Motion motion;
    motion.pivot={.1f,-.05f,.3f};
    motion.axis={1,0,0};
    motion.angle=.65f;
    motion.velocity={.1f,0,.2f};
    for(auto [item,name]:items) k.place(item,{},name,0,motion);
    moving.build(0,1.f/60);
    auto first=moving.instances;
    moving.update(.25f,1.f/60);
    Affine parent=translate(motion.velocity*.25f+motion.pivot)
                 *rotate(motion.axis,motion.angle)*translate(-motion.pivot);
    for(size_t i=0;i<first.size();i++) {
        require(first[i].id==moving.instances[i].id,"TLAS refit changed placement order");
        Affine expected=parent*inverse(first[i].inv);
        Affine actual=inverse(moving.instances[i].inv);
        require(length(actual.p-expected.p)<.00001f && length(actual.y-expected.y)<.00001f,
                "child slipped away from the parent");
    }
}

void gripFixture(const char* file) {
    Scene s;
    props::Kit kit(s);
    Mesh stage;
    geo::block(stage,{0,-.10f,0},{150,.20f,150},LIMESTONE,.004f,0xdcbf9c);
    s.place(s.addMesh("fixture.stage",std::move(stage)));
    Affine facing=rotY(-PI*.5f);
    Affine right=translate({.313f,0,0})*facing;
    kit.place(Item::Crate,translate({-.313f,0,0})*facing,"props.crate",4);
    kit.place(Item::SlungCrate,right,"props.slung",4);
    s.addCamera("grip-a-face",{{0,.41f,1.74f},{0,.223f,0},{0,1,0},27});
    s.addCamera("grip-b-above",{{.52f,1.72f,1.26f},{0,.197f,.006f},{0,1,0},32});
    s.addCamera("grip-c-fall",{{.393f,.357f,.722f},{.313f,.283f,.312f},{0,1,0},28});
    s.addCamera("grip-d-stop",{point(right,{.057f,.463f,.05f}),
                               point(right,{-.239f,.311f,.073f}),{0,1,0},29});
    s.build(0,1.f/60);
    s.save(file);
}

void checkLeaningJars(const Scene& s) {
    // Rotated bounding boxes extend well below a narrow toe. Test
    // the actual triangular surfaces against the floor and support.
    for(auto label:{"props.amphora","props.open"}) {
        V3 lo{1.f};
        for(const auto& item:s.instances) if(s.label(item.id)==label) {
            Affine transform=inverse(item.inv);
            auto visit=[&](auto& self,uint32_t index)->void {
                const auto& node=s.blas[index];
                if(node.count) for(uint32_t i=0;i<node.count;i++) {
                    auto t=s.tris[node.first+i];
                    for(auto p:{t.a,t.a+t.e1,t.a+t.e2})
                        lo=minv(lo,point(transform,p));
                } else {
                    self(self,node.first);
                    self(self,node.first+1);
                }
            };
            visit(visit,item.root);
        }
        std::cout<<label<<" floor offset "<<lo.y<<" wall offset "<<lo.z+.312f<<"\n";
        require(fabsf(lo.y)<.001f && fabsf(lo.z+.312f)<.001f,
                "tilted transport jar lost contact with support");
    }
}

void fixture(const char* file,bool goodsOnly,bool cargo) {
    Scene s;
    props::Kit kit(s);
    Mesh stage;
    geo::block(stage,{14,-.1f,0},{150,.20f,150},LIMESTONE,.004f,0xdcbf9c);
    // Low workshop wall gives the unattached amphorae a bearing.
    if(!goodsOnly) geo::block(stage,{.54f,.44f,-.447f},{1.09f,.88f,.27f},OCHRE,.006f);
    s.place(s.addMesh("fixture.stage",std::move(stage)));
    float x=0;
    auto add=[&](Item item,float u,float z,float yaw,unsigned seed,float lean=0.f) {
        if(goodsOnly && (x<(cargo ? 20:15) || x>25)) return;
        std::string label;
        for(auto [kind,name]:items) if(kind==item) label=std::string("props.")+name;
        kit.place(item,translate({x+u,lean ? .0045f:0.f,z})*rotX(lean)*rotY(yaw),label,seed);
    };
    auto view=[&](const char* name,V3 eye,V3 aim,float vfov) {
        if(goodsOnly && (x<(cargo ? 20:15) || x>25)) return;
        s.addCamera(name,{eye+V3{x,0,0},aim+V3{x,0,0},{0,1,0},vfov});
    };
    add(Item::Freight,-.74f,-.045f,-.42f,2);
    add(Item::Freight,-.27f,.015f,.25f,1);
    add(Item::Amphora,.225f,0,-.14f,1,-.280f);
    add(Item::OpenAmphora,.675f,0,.30f,2,-.285f);
    view("cargo-a-face",{0,.71f,2.17f},{-.045f,.37f,0},30);
    view("cargo-b-above",{.85f,1.52f,1.48f},{.10f,.50f,0},34);
    view("cargo-c-binding",{-.01f,.41f,.76f},{-.265f,.288f,.015f},29);
    view("cargo-d-lip",{-.02f,1.07f,.61f},{-.281f,.66f,.015f},24);
    view("rims-a-face",{.445f,.43f,1.56f},{.45f,.354f,-.125f},30);
    view("rims-b-above",{.67f,1.37f,.43f},{.435f,.46f,-.195f},38);
    view("rims-c-bearing",{1.28f,.53f,-.071f},{.682f,.395f,-.184f},48);
    view("rims-d-mouth",{.682f,1.05f,-.025f},{.675f,.639f,-.194f},33);
    view("finish-a-toe",{.485f,.10f,.461f},{.255f,.069f,-.008f},26);

    x=5;
    add(Item::Hydria,-.32f,0,-.13f,1);
    add(Item::Hydria,.32f,0,2.48f,0);
    view("water-a-face",{0,.34f,1.60f},{0,.225f,0},25);
    view("water-b-above",{.26f,1.18f,1.24f},{0,.21f,0},28);
    view("water-c-handle",{.76f,.66f,.73f},{.26f,.385f,.045f},23);
    view("water-d-grip",{-.245f,.57f,.432f},{-.107f,.267f,.035f},23);

    x=10;
    add(Item::Jar,-.57f,-.12f,-.18f,1);
    add(Item::Jar,-.157f,-.130f,.33f,0);
    add(Item::DryJar,.248f,-.130f,-.21f,0);
    add(Item::DryJug,.59f,-.07f,-1.32f,1);
    add(Item::Jug,-.61f,.26f,1.24f,0);
    add(Item::Jug,-.343f,.26f,-1.23f,1);
    add(Item::Bowl,-.028f,.277f,.77f,1);
    add(Item::DryBowl,.32f,.266f,-.11f,0);
    add(Item::DryJug,.612f,.26f,1.32f,2);
    view("clay-a-face",{0,.79f,1.86f},{0,.215f,.05f},29);
    view("clay-b-above",{.65f,1.28f,1.16f},{.04f,.195f,.06f},36);
    view("clay-c-handle",{.85f,.53f,.815f},{.54f,.235f,.23f},25);
    view("clay-d-foot",{-.14f,.227f,.97f},{.045f,.084f,.288f},24);
    view("slip-a-face",{-.294f,.44f,1.34f},{-.286f,.232f,.02f},30);
    view("slip-b-above",{-.436f,.95f,.63f},{-.238f,.302f,-.056f},38);
    view("slip-c-grip",{-.63f,.42f,.79f},{-.483f,.214f,.267f},28);
    view("slip-d-wave",{-.75f,.527f,.425f},{-.494f,.306f,-.063f},27);
    view("finish-b-edge",{.335f,.677f,.295f},{.257f,.429f,-.082f},31);

    x=15;
    add(Item::Basket,-.31f,0,0,0);
    add(Item::Figs,.33f,0,-.18f,2);
    view("fruit-a-face",{0,.58f,1.36f},{0,.157f,0},30);
    view("fruit-b-above",{.14f,1.16f,.55f},{0,.11f,0},38);
    view("fruit-c-wrap",{-.088f,.38f,.52f},{-.104f,.215f,.043f},29);
    view("fruit-d-stem",{.40f,.621f,.592f},{.36f,.236f,.019f},25);
    view("harvest-a-fig",{.243f,.598f,.178f},{.287f,.254f,.041f},26);

    x=20;
    add(Item::Onions,-.31f,0,.11f,7);
    add(Item::Pomegranates,.33f,0,-.20f,1);
    view("food-a-face",{0,.58f,1.36f},{0,.157f,0},30);
    view("food-b-above",{.14f,1.16f,.55f},{0,.11f,0},38);
    view("food-c-bulb",{-.31f,.614f,.549f},{-.29f,.231f,.036f},26);
    view("food-d-rind",{.31f,.614f,.549f},{.31f,.231f,.036f},26);
    if(cargo) view("harvest-a-film",{-.711f,.386f,-.149f},{-.34f,.245f,-.038f},24);
    view("harvest-b-bulb",{-.45f,.574f,.229f},{-.335f,.235f,.048f},28);
    view("harvest-c-calyx",{.452f,.591f,.183f},{.368f,.255f,.039f},26);
    view("harvest-d-skin",{.646f,.493f,.094f},{.29f,.24f,-.056f},25);
    if(cargo) {
        view("film-a-fold",{-.587f,.244f,-.131f},{-.340f,.298f,-.051f},18);
        view("film-b-tip",{-.48f,.413f,.086f},{-.31f,.277f,.043f},22);
        view("film-c-crown",{.393f,.470f,.114f},{.367f,.298f,.031f},20);
        view("film-d-cheek",{.549f,.419f,.094f},{.325f,.266f,-.025f},16);
    }

    x=25;
    add(Item::Crate,-.325f,0,-.23f,4);
    add(Item::Crate,.46f,0,.33f,21);
    view("case-a-face",{0,.76f,1.87f},{.072f,.22f,0},30);
    view("case-b-above",{.51f,1.49f,1.14f},{0,.2f,0},35);
    view("case-c-join",{.05f,.375f,.792f},{-.114f,.230f,.258f},29);
    view("case-d-cord",{.11f,.512f,.443f},{.014f,.331f,.073f},27);
    view("joints-a-corner",{-.302f,.536f,.525f},{-.143f,.396f,.266f},31);
    view("joints-b-bore",{.116f,.394f,.302f},{-.064f,.331f,.158f},27);
    view("joints-c-knot",{-.238f,.670f,.117f},{-.575f,.324f,-.048f},23);
    view("joints-d-skid",{-.745f,.092f,.444f},{-.576f,.073f,.142f},29);
    if(cargo) {
        Affine m=translate({-.325f,0,0})*rotY(-.23f);
        auto detail=[&](const char* name,V3 eye,V3 target,float fov) {
            view(name,point(m,eye),point(m,target),fov);
        };
        detail("detail-a-pin",{.124f,.478f,.424f},{.228f,.403f,.249f},29);
        detail("detail-b-rim",{.415f,.372f,.154f},{.291f,.336f,.09f},29);
        detail("detail-c-loop",{-.074f,.382f,.068f},{-.234f,.312f,.096f},38);
        detail("detail-d-turn",{-.203f,.465f,.011f},{-.241f,.327f,.089f},27);
    }

    x=30;
    add(Item::Sack,-.36f,0,-.27f,12);
    add(Item::Bale,.254f,0,-.52f,2);
    view("linen-a-face",{0,.51f,1.55f},{-.024f,.293f,0},29);
    view("linen-b-above",{.55f,1.22f,1.13f},{0,.24f,0},35);
    view("linen-c-knot",{-.06f,.78f,.49f},{-.315f,.495f,.036f},33);
    view("linen-d-fold",{.86f,.61f,.729f},{.352f,.19f,.055f},28);
    view("finish-c-tow",{-.024f,.561f,.338f},{-.306f,.466f,.064f},32);
    view("finish-d-pressure",{.648f,.482f,.428f},{.367f,.278f,.133f},26);
    s.build(0,1.f/60);
    if(!goodsOnly) checkLeaningJars(s);
    std::cout<<s.meshCount()<<" meshes "<<s.tris.size()<<" unique triangles "
             <<s.instances.size()<<" placements\n";
    s.save(file);
}
} // namespace

int main(int argc,char** argv) {
    if(argc==1) check();
    else {
        std::string_view mode=argc==3 ? argv[2]:"";
        if(mode=="--grips") gripFixture(argv[1]);
        else fixture(argv[1],mode=="--goods" || mode=="--cargo",mode=="--cargo");
    }
}
