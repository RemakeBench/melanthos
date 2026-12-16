#include "image.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
using namespace polis;
namespace fs=std::filesystem;

constexpr auto usage=R"(POLIS • PNG inspection
  ./build/analyze stats INPUT.png [MORE.png ...]
  ./build/analyze crop INPUT.png OUTPUT.png X Y WIDTH HEIGHT
  ./build/analyze resize INPUT.png OUTPUT.png WIDTH [HEIGHT]
  ./build/analyze compare REF.png RENDER.png OUTPUT.png [PANEL_WIDTH]
  ./build/analyze sheet OUTPUT.png COLUMNS PANEL_WIDTH INPUT.png [MORE.png ...]
Coordinates start at the top left. Comparisons show the reference on the left,
at the smaller source width unless overridden. Panels preserve aspect ratio.
Stats report display RGB and Rec.709 luma in code values (0..255), linear
relative luminance Y in percent, HSV saturation in percent and R minus B
warmth in code values. Histograms count 16 equal-width intervals per metric.
)";

int integer(std::string_view v) {
    int n=0;
    auto end=v.data()+v.size();
    auto result=std::from_chars(v.data(),end,n);
    if (result.ec!=std::errc{} || result.ptr!=end || n<0)
        throw std::invalid_argument("expected nonnegative integer: "+std::string(v));
    return n;
}

struct Metric {
    const char* name;
    int low=0,high=255;
    double sum=0,sum2=0;
    std::array<uint64_t,511> counts{};

    void add(double value) {
        sum+=value; sum2+=value*value;
        counts[std::clamp(int(std::lround(value)),low,high)-low]++;
    }
    void report(uint64_t n) const {
        double mean=sum/n;
        double sd=std::sqrt(std::max(0.,sum2/n-mean*mean));
        std::cout<<std::setw(12)<<name<<std::setw(9)<<mean<<std::setw(9)<<sd;
        for (int pct:{1,5,25,50,75,95,99}) {
            uint64_t rank=(n*pct+99)/100;
            int index=0;
            while (counts[index]<rank) { rank-=counts[index]; index++; }
            std::cout<<std::setw(6)<<index+low;
        }
        std::array<uint64_t,16> hist{};
        for (int i=0;i<=high-low;i++) hist[i*16/(high-low+1)]+=counts[i];
        std::cout<<"    [";
        for (int i=0;i<16;i++) std::cout<<(i?" ":"")<<hist[i];
        std::cout<<"]\n";
    }
};

void stats(const fs::path& file) {
    auto image=readPNG(file);
    uint64_t n=uint64_t(image.w)*image.h;
    Metric red{"R"},green{"G"},blue{"B"},luma{"Luma"},luminance{"Linear Y %",0,100},
           sat{"HSV S %",0,100},warm{"R - B",-255,255};
    constexpr double rw=.2126,gw=.7152,bw=.0722;
    std::array<double,256> linear{};
    for (int i=0;i<256;i++) {
        double x=i/255.;
        linear[i]=x<=.04045?x/12.92:std::pow((x+.055)/1.055,2.4);
    }
    uint64_t black=0,white=0;
    for (size_t i=0;i<image.rgb.size();i+=3) {
        int r=image.rgb[i],g=image.rgb[i+1],b=image.rgb[i+2];
        red.add(r); green.add(g); blue.add(b);
        luma.add(r*rw+g*gw+b*bw);
        luminance.add(100*(linear[r]*rw+linear[g]*gw+linear[b]*bw));
        auto [lo,hi]=std::minmax({r,g,b});
        sat.add(hi?100.*(hi-lo)/hi:0);
        warm.add(r-b);
        black+=hi<=3;
        white+=lo>=252;
    }
    std::cout<<std::fixed<<std::setprecision(3)<<file.string()<<"  "<<image.w<<" x "<<image.h
             <<"  all channels <=3 "<<black*100./n<<"%  >=252 "<<white*100./n<<"%\n"
             <<"      metric     mean       sd   p01   p05   p25   p50   p75   p95   p99    histogram\n"
             <<std::setprecision(2);
    for (auto m:{&red,&green,&blue,&luma,&luminance,&sat,&warm}) m->report(n);
}

void run(int argc,char** argv) {
    std::string_view command=argc>1?argv[1]:"--help";
    if (command=="--help" || command=="-h") std::cout<<usage;
    else if (command=="stats" && argc>=3) {
        for (int i=2;i<argc;i++) stats(argv[i]);
    } else if (command=="crop" && argc==8) {
        writePNG(argv[3],crop(readPNG(argv[2]),integer(argv[4]),integer(argv[5]),
                             integer(argv[6]),integer(argv[7])));
    } else if (command=="resize" && (argc==5 || argc==6)) {
        auto image=readPNG(argv[2]);
        int w=integer(argv[4]);
        int h=argc==6?integer(argv[5]):int(std::max<int64_t>(1,(int64_t(w)*image.h+image.w/2)/image.w));
        writePNG(argv[3],resize(image,w,h));
    } else if (command=="compare" && (argc==5 || argc==6)) {
        writePNG(argv[4],compare(readPNG(argv[2]),readPNG(argv[3]),argc==6?integer(argv[5]):0));
    } else if (command=="sheet" && argc>=6) {
        std::vector<fs::path> files(argv+5,argv+argc);
        writePNG(argv[2],sheet(files,integer(argv[3]),integer(argv[4])));
    } else throw std::invalid_argument("wrong command or argument count");
}
} // namespace

int main(int argc,char** argv) {
    try { run(argc,argv); }
    catch (const std::exception& e) {
        std::cerr<<"analyze: "<<e.what()<<"\nUse --help for options.\n";
        return 1;
    }
}
