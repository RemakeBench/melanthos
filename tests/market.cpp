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

struct Measurement {
    float outerLeft=-1.e6f,outerRight=1.e6f,hand=1.e6f;
    Bounds cart,red,blue;
    V3 tread[2]{V3(1.e6f),V3(1.e6f)};
    int hits=0;
    std::map<std::string,Bounds> pieces;
    void inspect(const Scene& scene,const Instance& inst,bool initial){
        auto label=std::string(scene.label(inst.id));
        auto& bounds=pieces[label];
        auto pose=inverse(inst.inv);
        bool isWheel=label=="market.wheels";
        auto corner=[&](V3 p){
            bounds.add(p);
            if(p.z>69){
                if(p.x<-10)outerLeft=std::max(p.x,outerLeft);
                else outerRight=std::min(p.x,outerRight);
                if(label=="market.madder")red.add(p);
                if(label=="market.stripe")blue.add(p);
                if(p.z<75.82f)cart.add(p);
                int side=p.z>74.094f;
                if(isWheel&&p.y<tread[side].y)tread[side]=p;
            }
        };
        auto inspectTri=[&](const Tri& t){
            V3 a=point(pose,t.a),b=a+vector(pose,t.e1),c=a+vector(pose,t.e2);
            corner(a);corner(b);corner(c);
            float d=1;
            V3 eye{-10,16.65f,81.5f};
            if(ray(eye,V3{85,95,-80}-eye,a,b,c,d))++hits;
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
    Measurement result;
    scene.update(0,FILM_SHUTTER);
    std::vector<Affine> previous(scene.instances.size());
    std::map<std::string,std::set<uint32_t>> moved;
    for(auto& i:scene.instances)if(scene.label(i.id).starts_with("market.")){
        result.inspect(scene,i,true);
        previous[i.id]=i.inv;
    }
    // All triangles of all market placements have been checked at
    // t=0. A rigid or sampled mesh can change only via its transform.
    // Retest every changed instance irrespective of shape, label or size.
    for(int k=576;k<=719;k++){
        scene.update(k/float(FILM_FPS),FILM_SHUTTER);
        for(const auto& i:scene.instances){
            auto label=scene.label(i.id);
            if(!label.starts_with("market."))continue;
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
    std::printf("Passage X %.6f ... %.6f, frieze ray hits %d\n",r.outerLeft,r.outerRight,r.hits);
    std::printf("Madder X %.6f ... %.6f, stripe X %.6f ... %.6f\n",
                r.red.low.x,r.red.high.x,r.blue.low.x,r.blue.high.x);
    std::printf("Cart X %.6f ... %.6f, Z %.6f ... %.6f\n",c.low.x,c.high.x,c.low.z,c.high.z);
    std::printf("Minimum clearance to exchange %.6f m excluding counter 0.240 m below\n",r.hand);
    bool ok=moved["market.madder"].size()==1&&moved["market.stripe"].size()==1&&
            moved["market.shades"].size()==10&&r.outerLeft<=-11.5f&&r.outerRight>=-8.5f&&
            r.hits==0&&r.hand>.12f&&r.hand<1e6f&&
            r.red.low.x>=-14&&r.red.high.x<=-11.5f&&r.blue.low.x>=-7.4f&&r.blue.high.x<=-5&&
            c.low.x<c.high.x&&c.low.x>=-8.5f&&c.high.x<=-3&&c.low.z>=70&&c.high.z<=76;
    for(auto p:r.tread){
        float gap=r.ground(scene,p);
        std::printf("Tyre at %.6f %.6f %.6f relative to soil %.6f m\n",p.x,p.y,p.z,gap);
        if(gap>.002f||gap<-.011f)ok=false;
    }
    return ok?0:1;
}
