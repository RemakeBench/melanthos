#include "cameras.hpp"
#include "image.hpp"
#include "render.hpp"

#include <array>
#include <bit>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <future>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>

namespace {
using namespace polis;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;

// One complete shot uses 120 degrees. Keep the wider 180-degree exposure
// for the rest pose and for the director's conservative clearance survey.
constexpr int offeringFirst=1152, offeringLast=1259;
constexpr float offeringShutter=1.f/(3*FILM_FPS);
constexpr float shutterFor(int n) {
    return n>=offeringFirst && n<=offeringLast ? offeringShutter : FILM_SHUTTER;
}
static_assert(shutterFor(1151)==FILM_SHUTTER && shutterFor(1152)==1.f/90 &&
              shutterFor(1259)==1.f/90 && shutterFor(1260)==FILM_SHUTTER);

constexpr auto usage=R"(POLIS • render selected frames of The Last Crossing
  ./build/film --load build/city.bin --out build/check --frames 108,432,1296
  ./build/film --load build/city.bin --out build/check --start 990 --end 991 --clay

  --load FILE --out DIR     Use a frozen scene cache and a dedicated frame directory.
  --start N --end M         Render frames N through M-1. The edit spans [0,1800).
  --frames N,M,...          Alternatively, request individual frames in list order.
  --w W --h H               Default 960 x 540. Supply one dimension for 16:9.
  --spp N --bounces B       Default 2 samples, 2 indirect bounces.
  --seed N                  Same seed for every frame, default 42.
  --exposure EV --clay --no-denoise

  30 fps. Frames 1152 through 1259 use a centred 1/90 s shutter (120 degrees).
  All others use 1/60 s (180 degrees). Frame names run from 0000.png to 1799.png.
  Repeating a command validates the PNGs against .resume/ and replaces stale,
  corrupt or incomplete frames. Keep different passes in separate directories.
)";

struct Request {
    fs::path cache,output;
    RenderOptions options{960,540,2,2};
    std::vector<int> frames;
};

template<class T> T number(std::string_view text) {
    T v{};
    auto end=text.data()+text.size();
    auto result=std::from_chars(text.data(),end,v);
    if (result.ec!=std::errc{} || result.ptr!=end || !std::isfinite(v))
        throw std::invalid_argument("invalid number: "+std::string(text));
    return v;
}

Request parse(int argc,char** argv) {
    Request r;
    auto& o=r.options;
    std::optional<int> start,end,w,h;
    for (int i=1;i<argc;i++) {
        std::string key=argv[i];
        auto value=[&]() -> std::string_view {
            if (++i>=argc || !*argv[i] || std::string_view(argv[i]).starts_with("--"))
                throw std::invalid_argument("missing value for "+key);
            return argv[i];
        };
        if (key=="--load") r.cache=value();
        else if (key=="--out") r.output=value();
        else if (key=="--w") w=number<int>(value());
        else if (key=="--h") h=number<int>(value());
        else if (key=="--spp") o.spp=number<int>(value());
        else if (key=="--bounces") o.bounces=number<int>(value());
        else if (key=="--seed") o.seed=number<uint32_t>(value());
        else if (key=="--exposure") o.exposure=number<float>(value());
        else if (key=="--clay") o.clay=true;
        else if (key=="--no-denoise") o.denoise=false;
        else if (key=="--start") start=number<int>(value());
        else if (key=="--end") end=number<int>(value());
        else if (key=="--frames") {
            if (!r.frames.empty()) throw std::invalid_argument("repeated --frames");
            std::array<bool,FILM_FRAMES> seen{};
            auto list=value();
            for (;;) {
                auto comma=list.find(',');
                int n=number<int>(list.substr(0,comma));
                if (n<0 || n>=FILM_FRAMES || seen[n])
                    throw std::invalid_argument("out of range or duplicate frame "+std::to_string(n));
                seen[n]=true;
                r.frames.push_back(n);
                if (comma==list.npos) break;
                list.remove_prefix(comma+1);
            }
        } else throw std::invalid_argument("unknown option: "+key);
    }
    if (r.cache.empty() || r.output.empty())
        throw std::invalid_argument("specify --load FILE and --out DIR");
    if (r.frames.empty()) {
        if (!start || !end || *start<0 || *start>=*end || *end>FILM_FRAMES)
            throw std::invalid_argument("specify --frames or a nonempty range with 0 <= --start < --end <= 1800");
        for (int n=*start;n<*end;n++) r.frames.push_back(n);
    } else if (start || end) throw std::invalid_argument("choose --frames or --start and --end");
    if (w) o.w=*w;
    if (h) o.h=*h;
    if (o.w<1 || o.h<1 || o.w>32768 || o.h>32768 || o.spp<1 || o.bounces<0)
        throw std::invalid_argument("invalid dimensions, spp or bounces");
    if (w && !h) o.h=(o.w*9+8)/16;
    if (h && !w) o.w=(o.h*16+4)/9;
    if (int64_t(o.w)*o.h>(1<<28)) throw std::invalid_argument("image exceeds PNG pixel limit");
    return r;
}

double seconds(Clock::time_point t) {
    return std::chrono::duration<double>(Clock::now()-t).count();
}

// Non-cryptographic checksum of every byte, including a length-delimited
// tail. Process cache files in whole blocks to keep temporary memory bounded.
uint64_t checksum(uint64_t state,const uint8_t* data,size_t n) {
    auto mix=[&](uint64_t x) { state=std::rotl(state^x,23)*0x9e3779b185ebca87ULL; };
    mix(n);
    while (n>=8) {
        uint64_t x;
        std::memcpy(&x,data,8);
        mix(x);
        data+=8;
        n-=8;
    }
    uint64_t tail=0;
    std::memcpy(&tail,data,n);
    mix(tail);
    return state;
}

uint64_t fingerprint(const fs::path& file) {
    std::ifstream input(file,std::ios::binary);
    if (!input) throw std::runtime_error("cannot fingerprint "+file.string());
    std::array<uint8_t,65536> block;
    uint64_t result=0;
    while (input.read(reinterpret_cast<char*>(block.data()),block.size()) || input.gcount())
        result=checksum(result,block.data(),input.gcount());
    if (!input.eof() || input.bad()) throw std::runtime_error("read failed on "+file.string());
    return result;
}

std::string settings(const Request& r,const fs::path& executable) {
    const auto& o=r.options;
    std::ostringstream out;
    out<<"film-v1 cache="<<std::hex<<fingerprint(r.cache)<<" build="<<fingerprint(executable)
       <<std::dec<<" size="<<o.w<<'x'<<o.h<<" spp="<<o.spp<<" bounces="<<o.bounces
       <<" seed="<<o.seed<<" clay="<<o.clay<<" denoise="<<o.denoise
       <<" fps="<<FILM_FPS<<" shutter="<<std::hexfloat<<FILM_SHUTTER
       <<" shutter["<<offeringFirst<<".."<<offeringLast<<"]="<<offeringShutter
       <<" ev="<<o.exposure;
    return out.str();
}

struct Frame {
    int index;
    fs::path png,receipt;
    std::string key;

    Frame(int n,const fs::path& directory,const std::string& settings):index(n) {
        std::ostringstream name;
        name<<std::setfill('0')<<std::setw(4)<<n;
        png=directory/(name.str()+".png");
        receipt=directory/".resume"/(name.str()+".txt");
        key=settings+" frame="+std::to_string(n);
    }
    float time() const { return index/float(FILM_FPS); }

    bool complete(const RenderOptions& o) const {
        if (!fs::is_regular_file(receipt) || fs::file_size(receipt)>1024) return false;
        std::ifstream input(receipt);
        std::string line;
        uintmax_t bytes;
        uint64_t expected;
        if (!std::getline(input,line) || line!=key || !(input>>bytes>>expected) ||
            input.get()!='\n' || input.peek()!=EOF || bytes!=fs::file_size(png)) return false;
        // A valid but unrelated PNG of the same dimensions also fails this check.
        try {
            auto image=readPNG(png);
            return image.w==o.w && image.h==o.h &&
                   checksum(0,image.rgb.data(),image.rgb.size())==expected;
        } catch (const std::runtime_error& e) {
            std::cerr<<"Invalid frame: "<<e.what()<<'\n';
            return false;
        }
    }

    double save(const Image& image) const {
        auto start=Clock::now();
        // writePNG itself uses a sibling temporary and rename. Record the
        // original RGB so an interruption between renames is recoverable.
        writePNG(png,image);
        auto temp=receipt;
        temp+=".tmp."+std::to_string(start.time_since_epoch().count());
        try {
            std::ofstream out(temp);
            out.exceptions(std::ios::badbit|std::ios::failbit);
            out<<key<<'\n'<<fs::file_size(png)<<' '<<checksum(0,image.rgb.data(),image.rgb.size())<<'\n';
            out.close();
            fs::rename(temp,receipt);
        } catch (...) {
            std::error_code ec;
            fs::remove(temp,ec);
            throw std::runtime_error("cannot commit "+receipt.string());
        }
        return seconds(start);
    }
};

void run(const Request& r,const fs::path& executable) {
    auto start=Clock::now();
    const auto& o=r.options;
    fs::create_directories(r.output/".resume");
    auto cacheVersion=fs::last_write_time(r.cache);
    auto key=settings(r,executable);
    std::cerr<<std::fixed<<std::setprecision(3)<<key<<"\nChecking "<<r.frames.size()
             <<" frames in "<<r.output<<'\n';
    std::vector<Frame> jobs;
    for (int n:r.frames) {
        Frame frame(n,r.output,key);
        if (fs::exists(frame.png)) {
            if (!fs::is_regular_file(frame.png)) throw std::runtime_error("not a file: "+frame.png.string());
            if (frame.complete(o)) {
                std::cerr<<"Skip verified "<<frame.png<<'\n';
                continue;
            }
            std::cerr<<"Replacing stale or incomplete "<<frame.png<<'\n';
        }
        jobs.push_back(std::move(frame));
    }
    auto skipped=r.frames.size()-jobs.size();
    std::cerr<<"Checked in "<<seconds(start)<<" s, "<<skipped<<" skipped, "<<jobs.size()<<" to render\n";
    if (jobs.empty()) return;

    auto load=Clock::now();
    Scene scene=Scene::load(r.cache);
    if (cacheVersion!=fs::last_write_time(r.cache)) throw std::runtime_error("scene cache changed during startup");
    if (scene.instances.empty()) throw std::runtime_error("empty scene");
    std::cerr<<"Loaded "<<r.cache<<" in "<<seconds(load)<<" s, "<<scene.meshCount()<<" meshes, "
             <<scene.tris.size()<<" triangles, "<<scene.instances.size()<<" instances, "
             <<scene.tlas.size()<<" TLAS nodes, "<<scene.lamps.size()<<" lamps, "
             <<scene.plumes.size()<<" plumes, "<<scene.wakes.size()<<" wakes\n";

    auto refit=[&scene](int index) {
        auto t=Clock::now();
        scene.update(index/float(FILM_FPS),shutterFor(index));
        return seconds(t);
    };
    // The shelf survey and fittings are built once. Use the same rest
    // pose in every process, including after a resume or a cut.
    auto init=Clock::now();
    scene.update(0,FILM_SHUTTER);
    Renderer renderer(scene);
    std::cerr<<"Renderer setup and rest pose upload "<<seconds(init)<<" s\n";

    // The GPU owns a copy of the current pose after update(). While it
    // traces, refit the host TLAS for the next frame and save the last RGB.
    // At most one write and one refit may be outstanding.
    auto begin=Clock::now();
    std::future<double> next,write;
    auto commit=[&](size_t done) {
        double png=write.get();
        double average=seconds(begin)/done;
        std::cerr<<'['<<done<<'/'<<jobs.size()<<"] Saved "<<jobs[done-1].png<<", PNG "<<png
                 <<" s, average "<<average<<" s, ETA "<<average*(jobs.size()-done)<<" s\n";
    };
    for (size_t i=0;i<jobs.size();i++) {
        const auto& frame=jobs[i];
        double update=i?next.get():refit(frame.index);
        auto t=Clock::now();
        renderer.update(scene);
        double upload=seconds(t);
        if (i+1<jobs.size())
            next=std::async(std::launch::async,refit,jobs[i+1].index);
        Camera camera=sampleFilm(frame.index);
        std::cerr<<"Frame "<<frame.index<<", time "<<frame.time()<<" s, shutter 1/"
                 <<int(std::lround(1.f/shutterFor(frame.index)))<<" s, lighting "
                 <<(o.clay?1:camera.lighting)<<", refit "<<update<<" s, reupload "<<upload<<" s\n";
        Image image{o.w,o.h,renderer.render(camera,o)};
        if (i) commit(i);
        write=std::async(std::launch::async,&Frame::save,&frame,std::move(image));
    }
    commit(jobs.size());
    std::cerr<<"Rendered "<<jobs.size()<<", skipped "<<skipped<<", "<<seconds(begin)
             <<" s including PNG, "<<seconds(start)<<" s total\n";
}
} // namespace

int main(int argc,char** argv) {
    try {
        if (argc==2 && (std::string_view(argv[1])=="--help" || std::string_view(argv[1])=="-h")) {
            std::cout<<usage;
            return 0;
        }
        run(parse(argc,argv),argv[0]);
    } catch (const std::exception& e) {
        std::cerr<<"film: "<<e.what()<<"\nUse --help for options.\n";
        return 1;
    }
}
