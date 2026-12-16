#include "vegetation_ray.hpp"
#include <map>
using namespace polis;

int main(int argc,char** argv) {
    if(argc!=2) {std::puts("usage: vegetation_foot SCENE.bin");return 2;}
    auto s=Scene::load(argv[1]);
    std::map<std::string,int> seats;
    int rejected=0,all=0;
    float worst=-100,low=1e5f;
    for(const auto& i:s.instances) {
        auto name=s.label(i.id);
        if(!name.starts_with("vegetation.")) continue;
        // Only a bole reaches both the buried rootstock and the crown.
        const auto& b=s.blas[i.root];
        if(b.lo.y>-.75f||b.hi.y<1.62f) continue;
        auto a=inverse(i.inv);
        V3 base=a.p;
        plant_test::Ray ray{base+V3{0,.27f,0},{.0001f,-1,.0001f}};
        ray.cast(s,[](auto label) {
            return label.starts_with("terrain.")||label.starts_with("theatre.")||
                   label.starts_with("agora.")||label.starts_with("houses.")||
                   label.starts_with("potters.")||label.starts_with("acropolis.");
        });
        std::string bed=ray.id==NONE?"empty":std::string(s.label(ray.id));
        seats[bed]++;
        all++;
        float gap=ray.best-.27f;
        worst=std::max(worst,gap);
        low=std::min(low,base.y);
        if(base.y<0||bed=="terrain.seabed")
            std::printf("%s over %s at %.4f %.4f %.4f seat Y %.4f\n",
                        std::string(name).c_str(),bed.c_str(),base.x,base.y,base.z,base.y-gap);
        if(gap>length(a.y)*.71f||base.y<0) {
            std::printf("gap %.3f at %.4f %.4f %.4f depth %.3f\n",gap,base.x,base.y,base.z,length(a.y)*.78f);
            rejected++;
        }
    }
    for(auto& [label,n]:seats) std::printf("%s %d\n",label.c_str(),n);
    std::printf("Tested %d trees. Lowest origin %.4f. Unsupported %d. Lowest seat %.4f m below origin.\n",
                all,low,rejected,worst);
    return !all||rejected>0;
}
