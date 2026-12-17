// Inspect a cached agora + market. Check the actual entering light
// ray and the passage through the moving stall hems. The box enclosing
// a turned wheel includes its corners, so probe the tyre vertices.
#include "scene.hpp"
#include "cameras.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <set>
#include <string>

using namespace polis;
namespace {
struct Bounds {
    V3 low{1.e6f},high{-1.e6f};
    void add(V3 p){ low=minv(low,p);high=maxv(high,p); }
};
struct Produce {
    int loads=0,count=0,lastCount=0;
    bool empty=false;
    float beyond=-1,low=1;
};
template<class Visit>
void triangles(const Scene& scene,uint32_t root,Visit& visit) {
    auto& n=scene.blas[root];
    if(!n.count) {
        triangles(scene,n.first,visit);
        triangles(scene,n.first+1,visit);
    }else for(uint32_t i=0;i<n.count;i++)visit(scene.tris[n.first+i]);
}
bool ray(V3 origin,V3 v,V3 a,V3 b,V3 c,float& dist) {
    V3 p=cross(v,c-a);
    float det=dot(b-a,p);
    if(fabsf(det)<1.e-12f)return false;
    float u=dot(origin-a,p)/det;
    if(u<0||u>1)return false;
    V3 q=cross(origin-a,b-a);
    float w=dot(v,q)/det;
    if(w<0||w+u>1)return false;
    float t=dot(c-a,q)/det;
    if(t<0||t>=dist)return false;
    dist=t;
    return true;
}

// Reconstruct the moving warp grid from the affine cells in placement
// order. Adjacent triangles should give the same result on every shared
// corner. Check the rail at t=0, each hinge on the way down, the fringe
// roots and the excursions of the cloth itself at the moving hem.
bool webCheck(Scene& scene,const std::set<uint32_t>& ids,const char* label,int nx,int ny){
    if(ids.size()!=size_t(nx*(ny*2+1)))return false;
    std::vector<uint32_t> order(ids.begin(),ids.end());
    std::vector<V3> pins;
    std::vector<Bounds> travel(nx+1),body(nx+1);
    struct Node{bool seen=false;V3 p{};};
    std::vector<Node> grid((nx+1)*(ny+1));
    float gap=0,root=0,drift=0;
    auto pose=[&](int k){return inverse(scene.placementInstance(order[k]).inv);};
    auto index=[&](int i,int j){return j*(nx+1)+i;};
    for(int sample=-1;sample<432;sample++){
        scene.time=sample<0?0:(576+sample/3)/float(FILM_FPS)+(sample%3-1)*FILM_SHUTTER*.5f;
        std::fill(grid.begin(),grid.end(),Node{});
        auto check=[&](int i,int j,V3 p){
            Node& n=grid[index(i,j)];
            if(n.seen)gap=std::max(gap,length(p-n.p));
            else n={true,p};
        };
        int serial=0;
        for(int j=0;j<ny;j++)for(int i=0;i<nx;i++)for(int flip:{0,1}){
            int x=i+flip,y=j+flip,d=flip?-1:1;
            auto tx=pose(serial++);
            check(x,y,tx.p);
            check(x+d,y,tx.p+.05f*tx.x);
            check(x,y+d,tx.p+.05f*tx.y);
        }
        for(int i=0;i<=nx;i++){
            V3 top=grid[i].p,hem=grid[index(i,ny)].p;
            if(sample<0)pins.push_back(top);
            else{
                drift=std::max(drift,length(top-pins[i]));
                travel[i].add(hem);
                body[i].add(grid[index(i,ny*2/3)].p);
            }
            if(i<nx){
                V3 seat=(hem+grid[index(i+1,ny)].p)*.5f;
                root=std::max(root,length(pose(serial++).p-seat));
            }
        }
    }
    auto stats=[&](const std::vector<Bounds>& positions){
        V3 sum{};
        for(auto bounds:positions)sum+=bounds.high-bounds.low;
        return sum/float(positions.size());
    };
    V3 avg=stats(travel),mid=stats(body);
    std::printf("%s at rest and 432 samples. Rail drift %.7f m, seam gap %.7f m, fringe pin %.7f m\n",
                label,drift,gap,root);
    std::printf("Mean X and Y ranges at 2/3 drop %.6f %.6f m and hem %.6f %.6f m\n",
                mid.x,mid.y,avg.x,avg.y);
    return drift<.001f&&gap<.002f&&root<.002f&&mid.x>.055f&&avg.x>.11f&&avg.y>.055f;
}
bool attachment(Scene& scene,const std::set<uint32_t>& red,const std::set<uint32_t>& blue){
    bool a=webCheck(scene,red,"Madder",192,18);
    bool b=webCheck(scene,blue,"Stripe",168,16);
    return a&&b;
}

struct Measurement {
    V3 eye{};
    float outerLeft=-1.e6f,outerRight=1.e6f,hand=1.e6f;
    Bounds cart,red,blue;
    V3 tread[2]{V3(1.e6f),V3(1.e6f)};
    int hits=0,lowerHits=0;
    V3 feet[2]{V3(1.e6f),V3(1.e6f)};
    float diagonal=1e6f,crossing=1e6f;
    std::map<std::string,Produce> produce;
    void baskets(const Scene& scene){
        // Kit emits the wicker before its load. Work in basket space,
        // accounting for both the placement scale and the fruit pose.
        std::map<std::string,Affine> basket;
        std::map<std::string,uint32_t> root;
        for(uint32_t id=0;id<scene.placementCount();id++){
            auto name=std::string(scene.label(id));
            if(name!="market.onions"&&name!="market.figs"&&name!="market.pomegranates")continue;
            auto i=scene.placementInstance(id);
            auto& d=produce[name];
            if(!root.contains(name))root[name]=i.root;
            if(root[name]==i.root){
                if(d.loads&&d.lastCount==d.count)d.empty=true;
                d.lastCount=d.count;
                basket[name]=i.inv;
                d.loads++;
                continue;
            }
            auto rel=basket[name]*inverse(i.inv);
            auto check=[&](V3 p){
                d.low=std::min(d.low,p.y);
                if(p.y>.230f)return;
                float y=saturate((p.y-.010f)/.21f);
                float outer=.166f+.067f*sinf(1.46f*y)+.019f;
                d.beyond=std::max(d.beyond,sqrtf(p.x*p.x+p.z*p.z)-outer);
            };
            auto visit=[&](const Tri& t){
                auto a=point(rel,t.a);
                check(a);check(a+vector(rel,t.e1));check(a+vector(rel,t.e2));
            };
            triangles(scene,i.root,visit);
            ++d.count;
        }
    }
    std::map<std::string,Bounds> pieces;
    void inspect(const Scene& scene,const Instance& inst,bool initial){
        auto label=std::string(scene.label(inst.id));
        auto& bounds=pieces[label];
        auto pose=inverse(inst.inv);
        bool isWheel=label=="market.wheels";
        auto corner=[&](V3 p){
            bounds.add(p);
            // Distances in plan to the diagonal and the two passing
            // groups. The entrance lane has its own strict X limits.
            V3 q{p.x+10,0,p.z-69},v{40,0,-27};
            float ds=length2(q-v*saturate(dot(q,v)/length2(v)));
            if(ds<diagonal)diagonal=ds;
            V3 passage{clamp(p.x,-19.6f,-.98f),p.y,clamp(p.z,62.f,68.3f)};
            crossing=std::min(crossing,length2(p-passage));
            if(p.z>69){
                if(p.x<-10)outerLeft=std::max(p.x,outerLeft);
                else outerRight=std::min(p.x,outerRight);
                if(label=="market.madder")red.add(p);
                if(label=="market.stripe")blue.add(p);
                if(p.z<75.82f&&p.x>-10)cart.add(p);
                int side=p.z>74.094f;
                if(isWheel&&p.y<tread[side].y)tread[side]=p;
                if(label=="market.shafts"){
                    int leg=p.z>74.564f;
                    if(p.y<feet[leg].y)feet[leg]=p;
                }
            }
        };
        auto inspectTri=[&](const Tri& t){
            V3 a=point(pose,t.a),b=a+vector(pose,t.e1),c=a+vector(pose,t.e2);
            corner(a);corner(b);corner(c);
            float d=1;
            if(ray(eye,V3{85,95,-80}-eye,a,b,c,d))++hits;
            d=1;
            if(ray(eye,V3{85,90,-80}-eye,a,b,c,d))++lowerHits;
        };
        triangles(scene,inst.root,inspectTri);
        // Conservative clearance boxes above the ten working tables.
        if(initial&&pose.p.z<61&&label!="market.trestles"){
            constexpr V3 targets[]={{-40.155f,16.10f,36.33f},{-40.155f,16.10f,42.72f},
                {-40.155f,16.10f,51.37f},{-40.155f,16.10f,57.86f},{-33.68f,16.10f,32.845f},
                {-26.35f,16.10f,32.845f},{-13.88f,16.10f,32.845f},{-5.28f,16.10f,32.845f},
                {5.33f,16.10f,32.845f},{13.84f,16.10f,32.845f}};
            Bounds box;
            const auto& node=scene.blas[inst.root];
            for(int j=0;j<8;j++)
                box.add(point(pose,{j&1?node.lo.x:node.hi.x,j&2?node.lo.y:node.hi.y,j&4?node.lo.z:node.hi.z}));
            for(auto h:targets)hand=std::min(hand,length(h-maxv(box.low,minv(h,box.high))));
        }
    }
    float ground(const Scene& scene,V3 p){
        float distance=1;
        for(auto& inst:scene.instances)if(scene.label(inst.id)=="agora.earth"){
            Affine pose=inverse(inst.inv);
            auto test=[&](const Tri& t){
                V3 a=point(pose,t.a);
                ray(p+V3{0,.15f,0},{0,-1,0},a,a+vector(pose,t.e1),a+vector(pose,t.e2),distance);
            };
            triangles(scene,inst.root,test);
        }
        return distance-.15f;
    }
};
}
int main(int argc,char** argv){
    if(argc!=2){std::fprintf(stderr,"usage: market_check scene.bin\n");return 2;}
    Scene scene=Scene::load(argv[1]);
    const auto* view=scene.findCamera("3");
    if(!view){std::fprintf(stderr,"missing registered market still\n");return 2;}
    Measurement result;
    result.eye=view->eye;
    scene.time=0;
    scene.shutter=FILM_SHUTTER;
    result.baskets(scene);
    std::vector<Affine> previous(scene.instances.size());
    std::vector<uint32_t> market;
    std::map<std::string,std::set<uint32_t>> moved;
    for(uint32_t id=0;id<scene.placementCount();id++)if(scene.label(id).starts_with("market.")){
        auto i=scene.placementInstance(id);
        market.push_back(id);
        result.inspect(scene,i,true);
        previous[i.id]=i.inv;
    }
    // All triangles of all market placements have been checked at
    // t=0. A rigid or sampled mesh can change only via its transform.
    // Retest every changed instance irrespective of shape, label or size.
    for(int k=576;k<=719;k++){
        // placementInstance evaluates the current time without
        // rebuilding the unrelated TLAS of a whole city cache.
        scene.time=k/float(FILM_FPS);
        for(auto id:market){
            auto i=scene.placementInstance(id);
            auto label=scene.label(i.id);
            auto& p=previous[i.id];
            auto& n=i.inv;
            if(length2(p.p-n.p)+length2(p.x-n.x)+length2(p.y-n.y)+length2(p.z-n.z)>0){
                moved[std::string(label)].insert(i.id);
                result.inspect(scene,i,false);
                p=n;
            }
        }
    }
    auto& r=result;
    int missing=0;
    for(auto suffix:{"poles","lashing","madder","curtain","trestles","figs","onions","linen",
                     "jugs","bowls","hydria","jars","sacks","pomegranates","baskets","amphorae",
                     "stripe","crates","bales","shades","balance","weights","olives","bread",
                     "wheels","cart","shafts","cargo"}){
        std::string name="market."+std::string(suffix);
        if(!r.pieces.contains(name)){
            std::fprintf(stderr,"Missing %s\n",name.c_str());
            ++missing;
        }
    }
    if(missing)return 1;
    for(const auto& [name,ids]:moved)
        std::printf("Moving %s placements %zu\n",name.c_str(),ids.size());
    auto& c=r.cart;
    std::printf("Passage X %.6f ... %.6f, ray hits to (85,95,-80) %d, (85,90,-80) %d\n",
                r.outerLeft,r.outerRight,r.hits,r.lowerHits);
    std::printf("Madder X %.6f ... %.6f, stripe X %.6f ... %.6f\n",
                r.red.low.x,r.red.high.x,r.blue.low.x,r.blue.high.x);
    std::printf("Cart X %.6f ... %.6f, Z %.6f ... %.6f\n",c.low.x,c.high.x,c.low.z,c.high.z);
    std::printf("Minimum clearance to exchange %.6f m excluding counter 0.240 m below\n",r.hand);
    std::printf("Closest vertex to diagonal %.6f m, to group reserve %.6f m\n",
                sqrtf(r.diagonal),sqrtf(r.crossing));
    bool ok=attachment(scene,moved["market.madder"],moved["market.stripe"])&&
            moved["market.shades"].size()==80&&r.outerLeft<=-11.5f&&r.outerRight>=-8.5f&&
            r.hits==0&&r.lowerHits==0&&r.hand>.12f&&r.hand<1e6f&&r.diagonal>=2.25f&&r.crossing>.16f&&
            r.red.low.x>=-14&&r.red.high.x<=-11.5f&&r.blue.low.x>=-7.4f&&r.blue.high.x<=-5&&
            c.low.x<c.high.x&&c.low.x>=-8.5f&&c.high.x<=-3&&c.low.z>=70&&c.high.z<=76;
    for(auto p:r.tread){
        float gap=r.ground(scene,p);
        std::printf("Tyre at %.6f %.6f %.6f relative to soil %.6f m\n",p.x,p.y,p.z,gap);
        if(gap>.002f||gap<-.011f)ok=false;
    }
    for(auto p:r.feet){
        float gap=r.ground(scene,p);
        std::printf("Stand foot at %.6f %.6f %.6f relative to soil %.6f m\n",p.x,p.y,p.z,gap);
        if(gap>.002f||gap<-.016f)ok=false;
    }
    // Require every group of loaded baskets, and an actual crop in
    // each. Empty transport baskets have their own inventory label.
    const std::map<std::string,int> expected{{"market.figs",5},{"market.onions",8},{"market.pomegranates",10}};
    for(auto& [label,n]:expected){
        const auto& d=r.produce[label];
        std::printf("%s baskets %d fruit %d lowest %.6f m max beyond outer weave %.6f m\n",
                    label.c_str(),d.loads,d.count,d.low,d.beyond);
        if(d.loads!=n||d.empty||d.count==d.lastCount||d.low<0||d.beyond>0)ok=false;
    }
    return ok?0:1;
}
