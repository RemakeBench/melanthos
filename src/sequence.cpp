// Picture checks and planar input to the external encoder.
#include "cameras.hpp"
#include "image.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

namespace fs=std::filesystem;
void checkMP4(const fs::path& file,int w,int h,int frames);

namespace {
using namespace polis;
constexpr auto usage=R"(POLIS • The Last Crossing
  sequence check DIR       Read every PNG. Write TSV to stdout and findings to stderr.
  sequence yuv DIR         Write raw planar yuv420p to stdout, BT.709 matrix, TV range.
  sequence mp4 FILE        Check the muxed video and audio sample tables.

  --start N --end M        Absolute frame range [N,M), default [0,1800).
  --w W --h H              Expected picture dimensions, default 960 x 540.
  --half                   Only for yuv. Halve both input dimensions before conversion.
  The MP4 must contain M-N frames at 30 fps and a matching 48 kHz stereo AAC track.
)";

struct Request {
    fs::path path;
    int start=0,end=FILM_FRAMES,w=960,h=540;
    bool half=false;

    Image read(int n) const {
        std::ostringstream name;
        name<<std::setfill('0')<<std::setw(4)<<n<<".png";
        Image im=readPNG(path/name.str());
        if (im.w!=w || im.h!=h)
            throw std::runtime_error(name.str()+" has size "+std::to_string(im.w)+"x"+std::to_string(im.h));
        return im;
    }
};

Request parse(int argc,char** argv) {
    Request r{argv[2]};
    for (int i=3;i<argc;i++) {
        std::string key=argv[i];
        if (key=="--half" && std::string_view(argv[1])=="yuv") {
            r.half=true;
            continue;
        }
        if (++i==argc) throw std::invalid_argument("missing value for "+key);
        std::string_view value=argv[i];
        int n;
        auto last=value.data()+value.size();
        auto result=std::from_chars(value.data(),last,n);
        if (result.ec!=std::errc{} || result.ptr!=last) throw std::invalid_argument("invalid value for "+key);
        if (key=="--w") r.w=n;
        else if (key=="--h") r.h=n;
        else if (key=="--start") r.start=n;
        else if (key=="--end") r.end=n;
        else throw std::invalid_argument("unknown option "+key);
    }
    if (r.start<0 || r.start>=r.end || r.end>FILM_FRAMES || r.w<1 || r.h<1 || r.w>32768 || r.h>32768)
        throw std::invalid_argument("invalid dimensions or frame range");
    return r;
}

double luma(const uint8_t* p) { return .2126*p[0]+.7152*p[1]+.0722*p[2]; }

// Use absolute indices to keep short tests on the same timeline as the cut.
constexpr std::array cuts{216,288,360,432,504,576,720,864,1008,1152,1260,1296,1584,1656};
struct Reading {
    int shot=0;
    bool cut=false,pair=false;
    double mean=0,sigma=0,step=0,mae=0;
    std::string error,warning;
};

void measure(Reading& row,const Image& im,const Image& prev) {
    double sum=0,squares=0;
    uint64_t diff=0;
    for (size_t i=0;i<im.rgb.size();i+=3) {
        double y=luma(&im.rgb[i]);
        sum+=y;
        squares+=y*y;
    }
    double count=im.w*im.h;
    row.mean=sum/count;
    row.sigma=std::sqrt(std::max(0.,squares/count-row.mean*row.mean));
    if (row.sigma<1) row.error="blank";
    else if (row.mean<5 || row.mean>250 || row.sigma<4) row.warning="exposure ";
    if (prev.rgb.empty()) return;
    for (size_t i=0;i<im.rgb.size();i++) diff+=std::abs(im.rgb[i]-prev.rgb[i]);
    row.mae=double(diff)/im.rgb.size();
    row.pair=true;
}

// Compare each transition to the surrounding four on each side of it.
// Omit the transition itself, cuts, gaps and transitions in another shot.
void inspect(std::vector<Reading>& rows,int n) {
    auto& r=rows[n];
    if (!r.pair) return;
    if (r.cut) {
        if (r.mae<2) r.warning+="weak-cut ";
        return;
    }
    std::vector<double> motion,change;
    for (int i=std::max(0,n-4);i<=std::min(n+4,int(rows.size())-1);i++) {
        auto& other=rows[i];
        if (i==n || !other.pair || other.cut || r.shot!=other.shot) continue;
        motion.push_back(other.mae);
        change.push_back(std::abs(other.step));
    }
    auto median=[](std::vector<double>& v) {
        std::sort(v.begin(),v.end());
        return .5*(v[(v.size()-1)/2]+v[v.size()/2]);
    };
    if (r.mae>50 || (motion.size()>=3 && r.mae>3+2.5*median(motion))) r.warning+="jump ";
    if (std::abs(r.step)>10 || (change.size()>=3 && std::abs(r.step)>2+3*median(change))) r.warning+="brightness ";
    if (n+1<int(rows.size())) {
        const auto& next=rows[n+1];
        if (next.pair && !next.cut && r.step*next.step<0 && std::min(std::abs(r.step),std::abs(next.step))>2)
            r.warning+="flash ";
    }
}

void checkFrames(const Request& req) {
    std::vector<Reading> rows(req.end);
    std::unordered_map<size_t,int> seen;
    Image prev;
    for (int n=req.start;n<req.end;n++) {
        auto& r=rows[n];
        r.shot=1+int(std::upper_bound(cuts.begin(),cuts.end(),n)-cuts.begin());
        r.cut=std::binary_search(cuts.begin(),cuts.end(),n);
        try {
            Image im=req.read(n);
            measure(r,im,prev);
            if (r.pair) r.step=r.mean-rows[n-1].mean;
            // Hash only to find candidates. Confirm repeats byte for byte.
            std::string_view rgb(reinterpret_cast<const char*>(im.rgb.data()),im.rgb.size());
            auto [it,fresh]=seen.emplace(std::hash<std::string_view>{}(rgb),n);
            if (!fresh) {
                int first=it->second;
                bool equal=first==n-1 ? im.rgb==prev.rgb : im.rgb==req.read(first).rgb;
                if (equal) r.error="duplicate-of-"+std::to_string(first);
            }
            prev=std::move(im);
        } catch (const std::runtime_error& e) {
            std::cerr<<"Frame "<<n<<" failed input check: "<<e.what()<<'\n';
            r.error="invalid";
            prev={};
        }
        if ((n+1-req.start)%100==0) std::cerr<<"Inspected "<<n+1-req.start<<" frames\n";
    }
    std::cout<<"frame\tshot\tcut\tmean_Y\tsd_Y\tdelta_mean_Y\tRGB_MAE\terror\treview\n"
             <<std::fixed<<std::setprecision(5);
    int errors=0,warnings=0,transitions=0;
    for (int n=req.start;n<req.end;n++) {
        inspect(rows,n);
        auto& r=rows[n];
        if (r.cut && r.pair) transitions++;
        if (!r.error.empty()) errors++;
        if (!r.warning.empty()) { r.warning.pop_back(); warnings++; }
        if (!r.error.empty() || !r.warning.empty())
            std::cerr<<"Frame "<<n<<"  "<<r.error<<"  "<<r.warning<<'\n';
        std::cout<<n<<'\t'<<r.shot<<'\t'<<r.cut<<'\t';
        if (r.error=="invalid") std::cout<<"NA\tNA";
        else std::cout<<r.mean<<'\t'<<r.sigma;
        if (r.pair) std::cout<<'\t'<<r.step<<'\t'<<r.mae;
        else std::cout<<"\tNA\tNA";
        std::cout<<'\t'<<r.error<<'\t'<<r.warning<<'\n';
    }
    std::cerr<<"Checked ["<<req.start<<','<<req.end<<") at "<<req.w<<'x'<<req.h<<", "
             <<transitions<<" planned cuts compared, "<<errors<<" errors, "<<warnings<<" for review\n";
    if (errors) throw std::runtime_error("sequence failed");
}

// Preserve display-referred RGB codes. Quantize luma per pixel and centred
// chroma once per 2x2 block, averaging before rounding to studio range.
void yuv(const Request& req) {
    int scale=req.half?2:1;
    if (req.w%(2*scale) || req.h%(2*scale))
        throw std::invalid_argument("yuv420p needs even dimensions after scaling");
    int w=req.w/scale,h=req.h/scale;
    size_t pixels=size_t(w)*h;
    std::vector<uint8_t> out(pixels+pixels/2);
    for (int n=req.start;n<req.end;n++) {
        Image im=req.read(n);
        if (req.half) im=resize(im,w,h);
        size_t uv=pixels;
        for (int y=0;y<h;y+=2) for (int x=0;x<w;x+=2) {
            double cb=0,cr=0;
            for (int j=0;j<2;j++) for (int i=0;i<2;i++) {
                size_t k=(y+j)*w+x+i;
                auto p=&im.rgb[3*k];
                double l=luma(p);
                out[k]=uint8_t(16.5+219*l/255);
                cb+=p[2]-l;
                cr+=p[0]-l;
            }
            out[uv]=uint8_t(128.5+cb*224/(4*255*2*(1-.0722)));
            out[uv+pixels/4]=uint8_t(128.5+cr*224/(4*255*2*(1-.2126)));
            uv++;
        }
        std::cout.write(reinterpret_cast<const char*>(out.data()),out.size());
        if ((n+1-req.start)%100==0 || n+1==req.end)
            std::cerr<<"Wrote "<<n+1-req.start<<" frames at "<<w<<'x'<<h<<'\n';
    }
}
} // namespace

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);
    std::cout.exceptions(std::ios::failbit|std::ios::badbit);
    if (argc==2 && std::string_view(argv[1])=="--help") { std::cout<<usage; return 0; }
    if (argc<3) throw std::invalid_argument("expected command and path");
    auto req=parse(argc,argv);
    std::string_view op=argv[1];
    if (op=="check") checkFrames(req);
    else if (op=="yuv") yuv(req);
    else if (op=="mp4") checkMP4(req.path,req.w,req.h,req.end-req.start);
    else throw std::invalid_argument("unknown command");
    std::cout.flush();
} catch (const std::exception& e) {
    std::cerr<<"sequence: "<<e.what()<<"\nUse --help for options.\n";
    return 1;
}
