#include "scene.hpp"
#include "gpu/sea.cuh"
#include <cstdio>
#include <cstdlib>
using namespace polis;
using namespace polis::gpu;
template<class T> T* send(const std::vector<T>& v) {
    T* ptr=nullptr;
    if(!v.empty()) {
        if(cudaMalloc(&ptr,v.size()*sizeof(T))!=cudaSuccess) std::abort();
        if(cudaMemcpy(ptr,v.data(),v.size()*sizeof(T),cudaMemcpyHostToDevice)!=cudaSuccess) std::abort();
    }
    return ptr;
}

// Recreate the actual shelf survey from a terrain,harbour,ships,life
// cache. Test the analytic interface before the opaque strakes can
// conceal an error. The two outside columns clear the widest strake.
// The centre seven stand on the working sole (at local Y = 93 mm).
struct Result {float delta,h; int exposed,wrong;};
constexpr int grid=32*9;
__global__ void test(World w,Result* out) {
    int index=blockIdx.x*blockDim.x+threadIdx.x;
    if(index>=8*1800*grid) return;
    int ix=index%9-4,iz=index/9%32,boat=index/grid/1800,frame=index/grid%1800;
    float time=frame/30.f;
    w.time=time;
    auto b=boats::berth(boat);
    float heel=boats::roll*sinf(TAU*b.hz()*time+b.phase());
    V3 q{abs(ix)==4?ix*.368f:ix*.126f,.093f,(iz-15.5f)*.22f};
    V3 r=b.pivot()+vector(rotZ(heel),q-b.pivot());
    V3 p=V3(b.x,0,b.z)+vector(rotY(b.yaw),r)*b.scale;
    V3 start{p.x,1,p.z},d{0,-1,0};
    float h=swellAt(w,p,time,wakeCandidates(w,start,d,2,time)).height;
    float stop=2,dx=0,dz=0;
    bool hit=seaCrossing(w,{start,d},V3(1e20f,-1,1e20f),0,stop,dx,dz);
    start.y=-1;
    float rise=2;
    bool reverse=seaCrossing(w,{start,-d},V3(1e20f,1,1e20f),0,rise,dx,dz);
    bool outer=abs(ix)==4;
    out[index]={h-p.y,h,!outer && h>p.y,outer?(!hit||!reverse||fabsf(1-stop-h)>.00011f||fabsf(rise-1-h)>.00011f):((hit||reverse)&&h>p.y)};
}
int main(int argc,char** argv) {
    if(argc!=2) {std::fprintf(stderr,"usage: crest <scene.bin>\n");return 1;}
    auto s=Scene::load(argv[1]); s.update(0,1.f/60);
    World w{};
    w.tris=send(s.tris); w.blas=send(s.blas); w.tlas=send(s.tlas);
    w.instances=send(s.instances); w.wakes=send(s.wakes);w.wakeCount=s.wakes.size();
    w.seaInstance=NONE;
    for(size_t i=0;i<s.instances.size();++i) {
        const Instance& inst=s.instances[i];
        const Node* n=&s.blas[inst.root];
        if(n->lo.y>0 || n->hi.y<0 || inst.mat!=INHERIT) continue;
        while(!n->count) n=&s.blas[n->first];
        if(s.tris[n->first].mat==SEA) { w.seaInstance=i; w.seaTriangle=n->first;break; }
    }
    if(w.seaInstance==NONE || w.wakeCount<4) return 2;
    float *raw,*shelf;
    cudaMalloc(&raw,3*CHART_N*sizeof(float));cudaMalloc(&shelf,3*CHART_N*sizeof(float));
    dim3 block(16,8),dim(CHART_W/16,CHART_H/8,3);
    soundings<<<dim,block>>>(w,raw); filterShelf<<<dim,block>>>(raw,shelf);
    w.shelf=shelf;
    std::vector<Result> ans(8*1800*grid);
    auto output=send(ans);
    test<<<(ans.size()+127)/128,128>>>(w,output);
    cudaError_t err=cudaDeviceSynchronize();
    if(err!=cudaSuccess){std::fprintf(stderr,"%s\n",cudaGetErrorString(err));return 5;}
    if(cudaMemcpy(ans.data(),output,ans.size()*sizeof(Result),cudaMemcpyDeviceToHost)!=cudaSuccess) return 6;
    std::puts("boat_x\tmax_crest_above_sole_m\tcrest_y_m\tframe\tlocal_x\tlocal_z\tinner_samples\tovertops\tleaks\touter_samples\tmissing_or_displaced");
    bool ok=true;
    for(int boat=0;boat<8;++boat) {
        int count=0,miss=0,leak=0,best=0;float peak=-5;
        auto a=ans.data()+boat*1800*grid;
        for(int j=0;j<1800*grid;++j) {
            if(j%9==0||j%9==8) {miss+=a[j].wrong;continue;}
            count+=a[j].exposed;leak+=a[j].wrong;
            if(a[j].delta>peak) {peak=a[j].delta;best=j;}
        }
        if(miss||leak) ok=false;
        std::printf("%.2f\t%.6f\t%.6f\t%d\t%.3f\t%.3f\t%d\t%d\t%d\t%d\t%d\n",
           boats::berth(boat).x,peak,a[best].h,best/grid,(best%9-4)*.126f,(best/9%32-15.5f)*.22f,
           1800*32*7,count,leak,1800*32*2,miss);
    }
    return ok?0:7;
}
