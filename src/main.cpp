#include "image.hpp"
#include "cameras.hpp"
#include "render.hpp"
#include "world.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace {
using namespace polis;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

constexpr auto usage = R"(POLIS • render a still or a batch
  ./build/render --shot 1 --quality preview --out out/scratch/test.png --compare
  ./build/render --shot 1,3,market --load build/town.bin --out out/scratch/
  ./build/render --only terrain,harbour --inventory out/scratch/quay.tsv
  ./build/render --benchmark --quality final --out build/calibration.png

  --shot 1..8|all|NAME        Defaults to 1. 'all' covers 1 to 8. Comma lists OK.
  --quality draft|preview|final
        draft     640 x 360    2 spp   1 indirect bounce
        preview  1280 x 720    8 spp   2 indirect bounces  (default)
        final    3840 x 2160  16 spp   2 indirect bounces
  --w W --h H                 Specify either for 16:9, both for arbitrary aspect
  --spp N --bounces N         Override quality defaults in any argument order
  --time T --shutter S        Absolute seconds and full centred exposure (0, 1/60)
  --seed N --clay --no-denoise --exposure EV
  --lighting 1..10            1–6 morning, 7 golden hour, 8 dusk, 9 dawn, 10 noon
  --pos X,Y,Z --target X,Y,Z --vfov DEG --focus M --aperture M (lens radius)
  --out FILE.png|DIR          Default out/scratch/shotNAME.png. Use DIR for batches.
  --compare [REF.png]         Write *.compare.png, reference left. Default refs/refN.png.
  --only MODULE[,MODULE...]   Build selected modules
  --benchmark                 Use only the synthetic calibration field
  --cache FILE --load FILE    Save or restore a built scene including cameras
  --inventory [FILE.tsv]      Write placement inventory (out/scratch/inventory.tsv)
  --list-cameras [FILE.tsv]   Print or save available shots, one per row
                              Inventory and camera listing skip rendering.
)";

struct Request {
    RenderOptions options;
    std::string shot="1",only;
    fs::path output="out/scratch",cache,load,inventory,cameraList,reference;
    std::optional<V3> eye,target;
    std::optional<float> vfov,focus,radius,time,shutter;
    std::optional<int> lighting;
    bool benchmark=false,comparison=false,list=false;
};

template<class T> T number(std::string_view token) {
    T value{};
    auto end=token.data()+token.size();
    auto result=std::from_chars(token.data(),end,value);
    if (result.ec!=std::errc{} || result.ptr!=end || !std::isfinite(value))
        throw std::invalid_argument("invalid number: "+std::string(token));
    return value;
}

std::vector<std::string> split(std::string_view text) {
    std::vector<std::string> result;
    for (;;) {
        auto i=text.find(',');
        if (i==0 || text.empty()) throw std::invalid_argument("empty value in list");
        result.emplace_back(text.substr(0,i));
        if (i==text.npos) return result;
        text.remove_prefix(i+1);
    }
}

Request parse(int argc,char** argv) {
    Request r;
    auto& o=r.options;
    std::string quality="preview";
    std::optional<int> w,h,spp,bounces;
    for (int i=1;i<argc;i++) {
        std::string key=argv[i];
        auto hasValue=[&] { return i+1<argc && !std::string_view(argv[i+1]).starts_with("--"); };
        auto value=[&]() -> std::string {
            if (!hasValue()) throw std::invalid_argument("missing value for "+key);
            return argv[++i];
        };
        auto vector3=[&] {
            auto v=split(value());
            if (v.size()==1) { v.push_back(value()); v.push_back(value()); }
            if (v.size()!=3) throw std::invalid_argument("expected X,Y,Z after "+key);
            return V3{number<float>(v[0]),number<float>(v[1]),number<float>(v[2])};
        };
        if (key=="--shot") r.shot=value();
        else if (key=="--quality") quality=value();
        else if (key=="--w") w=number<int>(value());
        else if (key=="--h") h=number<int>(value());
        else if (key=="--spp") spp=number<int>(value());
        else if (key=="--bounces") bounces=number<int>(value());
        else if (key=="--seed") o.seed=number<uint32_t>(value());
        else if (key=="--clay") o.clay=true;
        else if (key=="--no-denoise") o.denoise=false;
        else if (key=="--exposure") o.exposure=number<float>(value());
        else if (key=="--time") r.time=number<float>(value());
        else if (key=="--shutter") r.shutter=number<float>(value());
        else if (key=="--pos") r.eye=vector3();
        else if (key=="--target") r.target=vector3();
        else if (key=="--vfov") r.vfov=number<float>(value());
        else if (key=="--focus") r.focus=number<float>(value());
        else if (key=="--aperture") r.radius=number<float>(value());
        else if (key=="--lighting") r.lighting=number<int>(value());
        else if (key=="--out") r.output=value();
        else if (key=="--only") r.only=value();
        else if (key=="--cache") r.cache=value();
        else if (key=="--load") r.load=value();
        else if (key=="--benchmark") r.benchmark=true;
        else if (key=="--inventory") r.inventory=hasValue()?value():"out/scratch/inventory.tsv";
        else if (key=="--list-cameras") { r.list=true; if (hasValue()) r.cameraList=value(); }
        else if (key=="--compare") { r.comparison=true; if (hasValue()) r.reference=value(); }
        else throw std::invalid_argument("unrecognized option: "+key);
    }
    if (quality=="draft") { o.w=640; o.h=360; o.spp=2; o.bounces=1; }
    else if (quality=="final") { o.w=3840; o.h=2160; o.spp=16; }
    else if (quality!="preview") throw std::invalid_argument("unknown quality: "+quality);
    if (w) o.w=*w;
    if (h) o.h=*h;
    if (spp) o.spp=*spp;
    if (bounces) o.bounces=*bounces;
    if (o.w<1 || o.h<1 || o.w>32768 || o.h>32768 || o.spp<1 || o.bounces<0)
        throw std::invalid_argument("invalid dimensions, spp or bounces");
    if (w && !h) o.h=(o.w*9+8)/16;
    if (h && !w) o.w=(o.h*16+4)/9;
    if (r.shot=="bench") { r.benchmark=true; r.shot="1"; }
    if ((!r.load.empty() && (!r.only.empty() || r.benchmark)) || (r.benchmark && !r.only.empty()))
        throw std::invalid_argument("choose one of --benchmark, --only, --load");
    if (r.shot=="all") r.shot="1,2,3,4,5,6,7,8";
    return r;
}

double elapsed(Clock::time_point start) {
    return std::chrono::duration<double>(Clock::now()-start).count();
}

std::ofstream openTable(const fs::path& file) {
    if (file.has_parent_path()) fs::create_directories(file.parent_path());
    std::ofstream out;
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out.open(file);
    out<<std::setprecision(9);
    return out;
}

void tablePosition(std::ostream& out,V3 p) {
    out<<'\t'<<p.x<<'\t'<<p.y<<'\t'<<p.z;
}

void inventory(const Scene& s,const fs::path& file) {
    auto out=openTable(file);
    out<<"label\tinstances\ttriangles\tmin_x\tmin_y\tmin_z\tmax_x\tmax_y\tmax_z\n";
    for (const auto& row:s.inventory()) {
        out<<row.label<<'\t'<<row.instances<<'\t'<<row.triangles;
        tablePosition(out,row.lo);
        tablePosition(out,row.hi);
        out<<'\n';
    }
    out.close();
    std::cerr<<"Inventory saved to "<<file<<'\n';
}

void cameras(const Scene& s,std::ostream& out) {
    out<<std::setprecision(9)<<"name\teye_x\teye_y\teye_z\taim_x\taim_y\taim_z\tvfov\tlighting\tfocus\taperture\n";
    for (const auto& v:s.cameras) {
        auto& c=v.camera;
        out<<v.name;
        tablePosition(out,c.eye);
        tablePosition(out,c.target);
        out<<'\t'<<c.vfov<<'\t'<<c.lighting<<'\t'<<c.focus<<'\t'<<c.aperture<<'\n';
    }
}

Camera selectCamera(const Scene& s,const std::string& name,const Request& r) {
    const Camera* view=s.findCamera(name);
    if (!view) throw std::invalid_argument("unknown shot: "+name+" (try --list-cameras)");
    Camera c=*view;
    if (r.eye) c.eye=*r.eye;
    if (r.target) c.target=*r.target;
    if (r.vfov) c.vfov=*r.vfov;
    if (r.focus) c.focus=*r.focus;
    if (r.radius) c.aperture=*r.radius;
    if (r.lighting) c.lighting=*r.lighting;
    if (!(c.vfov>0 && c.vfov<180) || c.focus<0 || c.aperture<0 || c.lighting<1 || c.lighting>10)
        throw std::invalid_argument("invalid lens or lighting");
    if (length2(c.target-c.eye)<1e-10f) throw std::invalid_argument("eye coincides with target");
    if (length2(cross(c.target-c.eye,c.up))<1e-10f)
        c.up={0,0,c.target.y<c.eye.y?-1.f:1.f};
    return c;
}

void run(const Request& r) {
    auto start=Clock::now();
    Scene s;
    if (!r.load.empty()) {
        s=Scene::load(r.load);
        s.update(r.time.value_or(s.time),r.shutter.value_or(s.shutter));
    } else {
        if (r.benchmark) buildCalibration(s);
        else buildWorld(s,r.only);
        s.build(r.time.value_or(0),r.shutter.value_or(1.f/60));
    }
    std::cerr<<std::fixed<<std::setprecision(3)
        <<"Scene "<<(r.load.empty()?"built":"loaded")<<" in "<<elapsed(start)<<" s, "
        <<s.meshCount()<<" meshes, "<<s.tris.size()<<" triangles, "<<s.instances.size()
        <<" instances, "<<s.lamps.size()<<" lamps, time "<<s.time<<", shutter "<<s.shutter<<" s\n";
    if (!r.cache.empty()) s.save(r.cache);
    if (!r.inventory.empty()) inventory(s,r.inventory);
    if (r.list) {
        if (r.cameraList.empty()) cameras(s,std::cout);
        else { auto out=openTable(r.cameraList); cameras(s,out); out.close(); }
    }
    if (r.list || !r.inventory.empty()) return;

    auto names=split(r.shot);
    bool singleFile=r.output.extension()==".png";
    if (names.size()>1 && singleFile) throw std::invalid_argument("batch --out needs a directory");
    std::vector<Camera> views;
    for (auto& name:names) {
        if (name.find('/')!=name.npos) throw std::invalid_argument("invalid shot name: "+name);
        views.push_back(selectCamera(s,name,r));
        if (r.comparison) {
            fs::path ref=r.reference;
            if (ref.empty()) ref=fs::path("refs")/("ref"+name+".png");
            if (!fs::is_regular_file(ref))
                throw std::invalid_argument("reference missing: "+ref.string()+" (use --compare FILE.png)");
        }
    }
    // Match the film's one-time shelf survey and fitting lookup even
    // for a single still at a custom time or shutter duration.
    float time=s.time, shutter=s.shutter;
    s.update(0,FILM_SHUTTER);
    Renderer renderer(s);
    if (time!=0 || shutter!=FILM_SHUTTER) {
        s.update(time,shutter);
        renderer.update(s);
    }
    const auto& o=r.options;
    for (size_t i=0;i<names.size();i++) {
        const std::string& name=names[i];
        fs::path file=singleFile?r.output:r.output/("shot"+name+".png");
        auto frame=Clock::now();
        std::cerr<<"Shot "<<name<<", "<<o.w<<'x'<<o.h<<", "<<o.spp<<" spp, "<<o.bounces
                 <<" indirect, "<<(o.clay?"clay":"colour")<<", lighting "<<views[i].lighting<<'\n';
        Image image{o.w,o.h,renderer.render(views[i],o)};
        auto encode=Clock::now();
        writePNG(file,image);
        std::cerr<<file<<" in "<<elapsed(frame)<<" s including PNG "<<elapsed(encode)<<" s\n";
        if (r.comparison) {
            fs::path ref=r.reference;
            if (ref.empty()) ref=fs::path("refs")/("ref"+name+".png");
            auto output=file;
            output.replace_extension(".compare.png");
            writePNG(output,compare(readPNG(ref),image));
            std::cerr<<"Reference left, render right in "<<output<<'\n';
        }
    }
    std::cerr<<"Total "<<elapsed(start)<<" s\n";
}
} // namespace

int main(int argc,char** argv) {
    try {
        if (argc==2 && (std::string_view(argv[1])=="--help" || std::string_view(argv[1])=="-h")) {
            std::cout<<usage;
            return 0;
        }
        run(parse(argc,argv));
    } catch (const std::exception& e) {
        std::cerr<<"render: "<<e.what()<<"\nUse --help for options.\n";
        return 1;
    }
}
