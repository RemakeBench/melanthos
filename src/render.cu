#include "render.hpp"

#include "gpu/sea.cuh"
#include "gpu/film.cuh"

#include <chrono>
#include <cstdio>
#include <stdexcept>

namespace polis::gpu {

DEV Ray cameraRay(Camera c,int x,int y,float tanHalf,int w,int h,Sampler& rng,float dt) {
    V3 eye=c.eye+dt*c.velocity;
    V3 view=c.target+dt*c.targetVelocity-eye;
    float focus=c.focus>0?c.focus:length(view);
    V3 forward=normalize(view),right=normalize(cross(forward,c.up)),up=cross(right,forward);
    float2 jitter=rng.pair(0);
    V3 d=forward+(right*(2*(x+jitter.x)-w)+up*(h-2*(y+jitter.y)))*(tanHalf/h);
    if(c.aperture>0) {
        V3 r=disk(rng.pair(1))*c.aperture;
        V3 offset=right*r.x+up*r.y;
        eye+=offset; d-=offset/focus;
    }
    return {eye,normalize(d)};
}

DEV Pixel path(const World& world,const wood::Lookup& grain,const Sky& sky,Ray ray,float dt,float cone,
               Sampler& rng,int maxBounces,bool clay,float& firstDistance) {
    V3 throughput(1);
    Pixel result{};
    bool reflected=false;
    int submerged=0,interfaces=0;
    uint32_t boundary=NONE;
    // A split at the first water interface continues its mirror ray here.
    // Diffuse/rough bounces are then sampled one lobe per surface.
    int depth=0;
    for(;;) {
        Hit hit=trace(world,ray,dt);
        bool primary=depth==0 && !reflected;
        V3& radiance=primary?result.direct:result.indirect;
        // Treat overlapping tongues as one luminous gas layer. The next
        // true surface supplies normal, depth and reflection guides.
        if(!clay && hit.instance!=NONE && flameGas(world.tris[hit.tri])) {
            if(primary) {
                Medium gas=burning(world,sky,ray,hit,dt);
                radiance+=gas.inscatter;
                throughput*=gas.tr;
            }
            hit=trace(world,ray,dt,INF,BEHIND_FIRE);
        }
        if(hit.instance==NONE) {
            V3 background=environment(sky,ray,primary,rng);
            if(primary && !clay && world.plumeCount) {
                Medium p=smoke(world,sky,ray,INF);
                background=background*p.tr+p.inscatter;
            }
            radiance+=throughput*background;
            break;
        }
        // Record the true first surface separately from the reflection
        // guide, whose inverse depth is deliberately biased at sea.
        if(primary && firstDistance==INF) firstDistance=hit.t;
        Surface h=surface(world,ray,hit);
        float footprint=cone*hit.t;
        if(submerged)
            radiance+=freshScatter(world,sky,ray,hit.t,dt,footprint,rng,throughput,boundary);
        if(primary) {
            Medium haze=air(sky,ray,hit.t);
            if(!clay && world.plumeCount) {
                Medium p=smoke(world,sky,ray,hit.t);
                haze.inscatter=haze.inscatter*p.tr+p.inscatter;
                haze.tr*=p.tr;
            }
            result.direct+=throughput*haze.inscatter;
            throughput*=haze.tr;
        }
        if(h.mat==WATER) {
            const Affine& inv=world.instances[hit.instance].inv;
            h.normal=freshRipples(h,inv,world.time+dt,footprint);
            if(!clay) {
                if(interfaces>=16) break;
                if(primary) {
                    result.depth=1/fmaxf(.01f,hit.t);
                    result.normal=h.normal;
                    result.albedo=V3(.59f);
                    // A small airborne drop transmits the primary ray
                    // into the ocean, including the refracted seabed.
                    reflected=hit.instance!=world.seaInstance;
                }
                const Tri& tri=world.tris[hit.tri];
                bool entering=hit.instance==world.seaInstance?hit.u>0:
                              dot(normal(inv,cross(tri.e1,tri.e2)),ray.d)<0;
                if(!submerged) boundary=hit.instance;
                float choice=rng.pair(7+interfaces).x;
                if(entering && !submerged) {
                    if(primary) {
                        float transmitted;
                        radiance+=throughput*freshMirror(world,sky,h,ray.d,footprint,rng,dt,transmitted);
                        throughput*=transmitted;
                        choice=1.f;
                    }
                    V3 l=sunSample(sky,rng);
                    V3 glint=glossy(h.normal,-ray.d,l,.025f,V3(.0204f));
                    if(sky.preset==8 && world.lampCount)
                        radiance+=throughput*lampLight(world,h,-ray.d,{},rng,dt,true);
                    else if(maxcomp(glint)>.0001f && visible(world,h,l,dt,INF,OPAQUE_ONLY))
                        radiance+=throughput*sky.direct*limit(glint,1.67f);
                }
                V3 d=freshDirection(h,ray.d,entering,choice,submerged);
                ++interfaces;
                ray={h.offset(d),d};
                continue;
            }
        }
        if(clay && h.mat==SEA && primary)
            h.normal=waves(world,h,-ray.d,footprint,dt).normal;
        if(!clay && h.mat==SEA) {
            if(!primary) {
                radiance+=throughput*seaBounce(sky,h,ray.d,waterFresnel(-dot(ray.d,h.ng)));
                break;
            }
            V3 direction;
            float fresnel;
            if(hit.t>2000) {
                float horizon=smoothStep(2000,3960,hit.t);
                result.direct=mix(result.direct,skyColor(sky,ray.d,ray.o.y),horizon);
                throughput*=1-horizon;
            }
            result.direct+=throughput*ocean(world,sky,h,-ray.d,rng,dt,footprint,direction,fresnel);
            throughput*=fresnel;
            // Denoise the incoming reflection on the water surface. Its
            // changing Fresnel weight goes back on after filtering. Keep
            // refraction, solar glints, foam and lamp strokes in direct.
            // Bound the relative guide gradient at grazing incidence.
            // Otherwise the depth stop rejects both neighbouring rows,
            // turning almost horizontal reflections into long streaks.
            float height=fabsf(ray.o.y-h.p.y);
            result.depth=1/fmaxf(.01f,hit.t)+.22f/fmaxf(.12f,height);
            result.normal=h.normal;
            result.albedo=V3(fmaxf(.06f,fresnel));
            if(fresnel<.0002f) break;
            ray={h.offset(direction),direction};
            reflected=true;
            continue;
        }
        if(reflected && depth==0 && !submerged) {
            // Light travelling from the opposite shore crosses a second
            // stretch of atmosphere before reaching the wave facet.
            Medium haze=air(sky,ray,hit.t);
            radiance+=throughput*haze.inscatter;
            throughput*=haze.tr;
        }
        const Instance* inst=&world.instances[hit.instance];
        Material m=evaluate(h,footprint,depth==0,clay,inst,hit.tri,grain,&world.blas[inst->root]);
        if(dot(h.normal,ray.d)>.0f) h.normal=h.ng;
        if(primary) {
            result.depth=1/fmaxf(.01f,hit.t);
            result.normal=h.normal;
            result.albedo=m.color;
        }
        V3 light=submerged && sky.preset!=8 ? poolLight(world,sky,h,-ray.d,m,rng,dt)
                                            : directLight(world,sky,h,-ray.d,m,rng,dt,depth);
        radiance+=throughput*light;
        if(depth==maxBounces) {
            // Hemispheric sky closure for the truncated tail, attenuated
            // for downward normals and on indirect paths.
            float vis=(.52f+.47f*h.normal.y)*(depth==0?1:.59f);
            radiance+=throughput*m.color*sky.ambient*vis;
            break;
        }
        V3 l=scatter(m,h,-ray.d,rng,depth,throughput);
        if(maxcomp(throughput)<.001f) break;
        ray={h.offset(l),l};
        if(m.transmit>0 && throughSheet(h,l)) crossSheet(world,h,ray,dt,INF);
        ++depth;
        if(depth>=3) {
            float survive=clamp(maxcomp(throughput),.14f,.91f);
            if(rng.next()>=survive) break;
            throughput/=survive;
        }
    }
    result.indirect=limit(result.indirect,sky.preset==8?.72f:1.37f);
    result.direct=limit(result.direct,18.f);
    result.moment=sq(luma(result.indirect));
    return result;
}

// 16 by 8 pixels per block. Keep three blocks resident when a close
// water or timber detail increases register pressure on the whole frame.
template<bool lens>
__global__ void __launch_bounds__(128,3)
integrate(World world,wood::Lookup grain,Sky sky,Camera camera,RenderOptions opt,
          Pixel* film,float tanHalf,int sample,LensStats* stats) {
    int x=blockIdx.x*blockDim.x+threadIdx.x,y=blockIdx.y*blockDim.y+threadIdx.y;
    if(x>=opt.w || y>=opt.h) return;
    int i=y*opt.w+x;
    Sampler rng{hash32(uint32_t(i)^hash32(opt.seed)),uint32_t(sample)};
    float dt=world.shutter*(rng.next()-.5f);
    Ray ray=cameraRay(camera,x,y,tanHalf,opt.w,opt.h,rng,dt);
    float distance=INF;
    Pixel value=path(world,grain,sky,ray,dt,2*tanHalf/opt.h,rng,opt.bounces,opt.clay,distance);
    if constexpr(lens) {
        V3 view=camera.target+dt*camera.targetVelocity-(camera.eye+dt*camera.velocity);
        float focus=camera.focus>0?camera.focus:length(view);
        float z=distance*dot(ray.d,normalize(view));
        LensStats m=lensSample(value.direct,z,focus,camera.aperture*opt.h/(2*tanHalf));
        if(sample) {
            m.energy+=stats[i].energy;
            m.spread+=stats[i].spread;
        }
        stats[i]=m;
    }
    if(sample) {
        Pixel prev=film[i];
        value.normal+=prev.normal; value.depth+=prev.depth;
        value.direct+=prev.direct; value.indirect+=prev.indirect;
        value.moment+=prev.moment; value.albedo+=prev.albedo;
    }
    film[i]=value;
}

void check(cudaError_t status,const char* op) {
    if(status!=cudaSuccess) throw std::runtime_error(std::string(op)+": "+cudaGetErrorString(status));
}

template<class T> struct Device {
    T* ptr=nullptr;
    size_t capacity=0;
    Device()=default;
    Device(const Device&)=delete;
    ~Device() { if(ptr) cudaFree(ptr); }
    T* reserve(size_t n) {
        if(n>capacity) {
            if(ptr) check(cudaFree(ptr),"free");
            ptr=nullptr;
            capacity=0;
            check(cudaMalloc(&ptr,n*sizeof(T)),"GPU allocation");
            capacity=n;
        }
        return ptr;
    }
    T* upload(const std::vector<T>& data) {
        if(data.empty()) return nullptr;
        reserve(data.size());
        check(cudaMemcpy(ptr,data.data(),data.size()*sizeof(T),cudaMemcpyHostToDevice),"scene upload");
        return ptr;
    }
};

} // namespace polis::gpu

namespace polis {
using namespace gpu;

struct Renderer::Impl {
    World world{};
    uint32_t seaPlacement=NONE;
    wood::Lookup grain{};
    Device<wood::Fitting> fittings;
    Device<uint32_t> slots;
    Device<wood::Piece> pieces;
    Device<Tri> tris;
    Device<Smooth> normals;
    Device<Node> tlas,blas;
    Device<Instance> instances;
    Device<Lamp> lamps;
    Device<Plume> plumes;
    Device<Wake> wakes;
    Device<float> shelf;
    Device<Pixel> film;
    Device<LensStats> lens;
    Device<Signal> a,b;
    Device<V3> sky;
    Device<uint8_t> output;
};

Renderer::Renderer(const Scene& scene) : impl_(std::make_unique<Impl>()) {
    int device;
    check(cudaGetDevice(&device),"CUDA device");
    cudaDeviceProp prop{};
    check(cudaGetDeviceProperties(&prop,device),"device properties");
    std::fprintf(stderr,"CUDA %s, sm_%d%d, %.1f GiB\n",prop.name,prop.major,prop.minor,
                 double(prop.totalGlobalMem)/1073741824);
    auto& r=*impl_;
    r.world.tris=r.tris.upload(scene.tris);
    r.world.smooth=r.normals.upload(scene.smooth);
    r.world.blas=r.blas.upload(scene.blas);
    // Both the ocean volume and the calibration rectangle are horizontal,
    // at world datum. Retain the actual proxy for bounds and identity.
    r.world.seaInstance=r.world.seaTriangle=NONE;
    for(const Instance& inst:scene.instances) {
        const Node* n=&scene.blas[inst.root];
        if(n->lo.y>0 || n->hi.y<0 || inst.mat!=INHERIT) continue;
        while(!n->count) n=&scene.blas[n->first];
        if(scene.tris[n->first].mat==SEA) {
            r.seaPlacement=inst.id;
            r.world.seaTriangle=n->first;
            break;
        }
    }
    auto start=std::chrono::steady_clock::now();
    wood::Stock stock(scene);
    r.grain={r.fittings.upload(stock.fittings),r.slots.upload(stock.slots),r.pieces.upload(stock.pieces)};
    double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    size_t bytes=sizeof(wood::Fitting)*stock.fittings.size()+sizeof(uint32_t)*stock.slots.size()+
                 sizeof(wood::Piece)*stock.pieces.size();
    std::fprintf(stderr,"Timber %zu pieces, %zu panels, %zu pulls, %.1f MiB in %.3f s\n",
                 stock.pieces.size(),stock.panels,stock.pulls,bytes/1048576.,seconds);
    update(scene);
    // Static soundings survive refits and changing cameras. Skip dry
    // sections and the small calibration tank.
    if(r.world.seaInstance!=NONE) {
        const Node& proxy=scene.blas[scene.instances[r.world.seaInstance].root];
        if(proxy.hi.z>445) {
            constexpr size_t count=3*CHART_N;
            Device<float> raw;
            dim3 block(16,8),grid(CHART_W/16,CHART_H/8,3);
            auto before=std::chrono::steady_clock::now();
            soundings<<<grid,block>>>(r.world,raw.reserve(count));
            check(cudaGetLastError(),"shore soundings");
            filterShelf<<<grid,block>>>(raw.ptr,r.shelf.reserve(count));
            check(cudaDeviceSynchronize(),"shore filter");
            r.world.shelf=r.shelf.ptr;
            std::fprintf(stderr,"Sea shelf %.1f MiB in %.3f s\n",count*sizeof(float)/1048576.,
                         std::chrono::duration<double>(std::chrono::steady_clock::now()-before).count());
        }
    }
}
Renderer::~Renderer()=default;

void Renderer::update(const Scene& scene) {
    auto& r=*impl_; auto& w=r.world;
    // Refitting preserves instance order. A full TLAS rebuild may reorder it.
    if(r.seaPlacement!=NONE && (w.seaInstance>=scene.instances.size() ||
                              scene.instances[w.seaInstance].id!=r.seaPlacement)) {
        w.seaInstance=NONE;
        for(uint32_t i=0;i<scene.instances.size();++i)
            if(scene.instances[i].id==r.seaPlacement) { w.seaInstance=i; break; }
    }
    w.tlas=r.tlas.upload(scene.tlas);
    w.instances=r.instances.upload(scene.instances);
    w.lamps=r.lamps.upload(scene.lamps);
    w.plumes=r.plumes.upload(scene.plumes);
    w.wakes=r.wakes.upload(scene.wakes);
    w.lampCount=int(scene.lamps.size()); w.plumeCount=int(scene.plumes.size());
    w.wakeCount=int(scene.wakes.size());
    w.time=scene.time; w.shutter=scene.shutter;
}

std::vector<uint8_t> Renderer::render(const Camera& camera,const RenderOptions& opt) {
    using Clock=std::chrono::steady_clock;
    if(opt.w<1 || opt.h<1 || int64_t(opt.w)*opt.h>715827882 || opt.spp<1 || opt.bounces<0)
        throw std::invalid_argument("invalid render dimensions or sampling options");
    if(camera.vfov<=0 || camera.vfov>=180 || length2(cross(camera.target-camera.eye,camera.up))<1.e-14f)
        throw std::invalid_argument("invalid camera view");
    auto start=Clock::now();
    auto& r=*impl_;
    int n=opt.w*opt.h;
    Pixel* film=r.film.reserve(n);
    Signal *a=r.a.reserve(n),*b=opt.denoise?r.b.reserve(n):nullptr;
    auto out=r.output.reserve(3*n);
    dim3 block(16,8),grid((opt.w+15)/16,(opt.h+7)/8);
    auto sky=skyPreset(opt.clay?1:camera.lighting,r.sky.reserve(SKY_W*SKY_H),r.world.time);
    r.world.lightMode=opt.clay?0:(sky.preset==8?2:1);
    prepareSky<<<dim3((SKY_W+15)/16,(SKY_H+7)/8),block>>>(sky,r.sky.ptr);
    check(cudaGetLastError(),"prepareSky");
    float tangent=tanf(radians(camera.vfov)*.5f);
    // The far-field radius also bounds all objects down to half the
    // focus distance. Skip the close-focus pass entirely on deep views.
    float focus=camera.focus>0?camera.focus:length(camera.target-camera.eye);
    bool close=opt.denoise && opt.spp>1 && camera.aperture*opt.h>SHARP_RADIUS*2*tangent*focus;
    LensStats* lens=close?r.lens.reserve(n):nullptr;
    for(int s=0;s<opt.spp;++s) {
        if(close) integrate<true><<<grid,block>>>(r.world,r.grain,sky,camera,opt,film,tangent,s,lens);
        else integrate<false><<<grid,block>>>(r.world,r.grain,sky,camera,opt,film,tangent,s,nullptr);
        check(cudaGetLastError(),"integrate");
    }
    check(cudaDeviceSynchronize(),"integrate sync");
    auto traceEnd=Clock::now();
    resolve<<<(n+255)/256,256>>>(film,a,n,1.f/opt.spp);
    check(cudaGetLastError(),"resolve");
    if(opt.denoise) {
        int passes=opt.spp<12?4:3;
        for(int j=0;j<passes;++j) {
            float floor=(sky.preset==8?.026f:.102f)/sqrtf(1+j);
            filterLight<<<grid,block>>>(film,a,b,opt.w,opt.h,1<<j,floor);
            check(cudaGetLastError(),"filterLight");
            std::swap(a,b);
        }
    }
    if(close) {
        lensResolve<<<(n+255)/256,256>>>(film,a,lens,b,n,opt.spp);
        check(cudaGetLastError(),"lensResolve");
        filterLens<<<grid,block>>>(b,lens,a,opt.w,opt.h,1.f/opt.spp);
        check(cudaGetLastError(),"filterLens");
    }
    finish<<<(n+255)/256,256>>>(film,a,close,out,opt.w,opt.h,sky.preset,opt.exposure,opt.clay);
    check(cudaGetLastError(),"finish");
    std::vector<uint8_t> rgb(3*n);
    check(cudaMemcpy(rgb.data(),out,rgb.size(),cudaMemcpyDeviceToHost),"RGB download");
    double t=std::chrono::duration<double>(traceEnd-start).count();
    double post=std::chrono::duration<double>(Clock::now()-traceEnd).count();
    std::fprintf(stderr,"trace %.3f s, %.2f M camera samples/s, post+download %.3f s, frame %.3f s\n",
                 t,double(n)*opt.spp/t/1.e6,post,t+post);
    return rgb;
}

} // namespace polis
