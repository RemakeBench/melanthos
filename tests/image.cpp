#include "image.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace polis;
namespace fs=std::filesystem;

void require(bool ok,const char* what) {
    if (!ok) throw std::runtime_error(what);
}

int main(int argc,char** argv) {
    fs::path file="test_image_"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count())+".png";
    try {
        require(argc==2,"expected reference directory");
        auto roundTrip=[&](const Image& a) {
            writePNG(file,a);
            Image b=readPNG(file);
            require(b.w==a.w && b.h==a.h && b.rgb==a.rgb,"PNG data changed");
        };
        roundTrip({1,1,{0,127,255}});
        Image flat{193,273,std::vector<uint8_t>(193*273*3,27)};
        roundTrip(flat);
        std::mt19937 rng(54321);
        for (auto& v:flat.rgb) v=uint8_t(rng());
        roundTrip(flat);
        Image small{2,1,{0,0,0,255,255,255}};
        require(resize(small,1,1).rgb[0]==188,"expected linear light average");
        require(crop(small,1,0,1,1).rgb[1]==255,"crop failed");
        require(compare(small,small).w==4,"comparison size");
        for (int i=1;i<=8;i++) {
            auto path=fs::path(argv[1])/("ref"+std::to_string(i)+".png");
            auto image=readPNG(path);
            roundTrip(image);
            std::cout<<path.filename()<<' '<<image.w<<'x'<<image.h<<" exact RGB, "
                     <<fs::file_size(file)<<" encoded bytes\n";
        }
        fs::resize_file(file,fs::file_size(file)-1);
        bool rejected=false;
        try { readPNG(file); }
        catch (const std::exception&) { rejected=true; }
        require(rejected,"truncation not detected");
        fs::remove(file);
    } catch (const std::exception& e) {
        std::cerr<<e.what()<<'\n';
        fs::remove(file);
        return 1;
    }
}
