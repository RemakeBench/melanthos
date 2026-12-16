#include "vegetation_ray.hpp"
using namespace polis;

int main(int argc,char** argv) {
    if(argc!=2) {std::puts("usage: vegetation_shade SCENE.bin");return 2;}
    auto s=Scene::load(argv[1]);
    std::vector<int> before;
    // Centre of the sun disc in skyPreset(4) in src/gpu/sky.cuh.
    V3 towardSun=normalize(V3(.712f,.945f,.342f)),down{1.e-6f,-1,1.e-6f};
    auto all=[](auto){return true;};
    int changed=0;
    int frame=0;
    for(float time:{.24f,.93f,1.62f,2.31f,3.f,3.69f}) {
        s.update(time,0);
        int differences=0;
        int sun=0,tree=0,index=0,other=0,farSun=0,farTree=0;
        for(int j=0;j<400;j++) for(int i=0;i<192;i++) {
            plant_test::Ray paving{{100.08f+.02f*i,23.45f,11.51f+.02f*j},down};
            paving.cast(s,all);
            int bit=0;
            if(paving.id!=NONE&&s.label(paving.id)=="potters.stair") {
                V3 origin=paving.eye+down*paving.best+V3(0,.003f,0);
                plant_test::Ray light{origin,towardSun};
                light.cast(s,all);
                if(light.id==NONE) {sun++;bit=1;if(j>=200) farSun++;}
                else if(s.label(light.id)=="vegetation.potter") {tree++;bit=2;if(j>=200) farTree++;}
                else other++;
            }
            if(!frame) before.push_back(bit);
            else {
                if(bit&&before[index]&&before[index]!=bit) differences++;
                before[index]=bit;
            }
            index++;
        }
        std::printf("%.2f s. Direct sun %d, workshop tree first %d, other shade %d. Changes %d.\n",
                    time,sun,tree,other,differences);
        std::printf("    Through Z15.49 sun %d tree %d. From Z15.51 sun %d tree %d.\n",
                    sun-farSun,tree-farTree,farSun,farTree);
        changed+=differences;
        frame++;
    }
    std::printf("%d transitions between direct sun and workshop tree shadow.\n",changed);
    return changed==0;
}
