#include "score.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace crossing {
namespace {
void save(const std::filesystem::path& path,const Audio& master) {
    if(path.has_parent_path()) std::filesystem::create_directories(path.parent_path());
    std::ofstream out;
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out.open(path,std::ios::binary);
    auto word=[&](uint32_t x,int n=4) {
        for(int i=0;i<n;i++) out.put(char((x>>(8*i))&255u));
    };
    out.write("RIFF",4);
    word(36+length*6);
    out.write("WAVEfmt ",8);
    word(16); word(1,2); word(2,2);
    word(rate); word(rate*6); word(6,2); word(24,2);
    out.write("data",4); word(length*6);
    Dice dither{0x263fca71};
    for(auto y:master) {
        for(double x:{y.l,y.r}) {
            if(!(std::abs(x)<1.)) throw std::runtime_error("master clipped");
            double a=dither.bipolar(),b=dither.bipolar();
            word(uint32_t(std::lround(x*8388607.+.50*(a+b))),3);
        }
    }
    out.close();
}
} // namespace
} // namespace crossing

int main(int argc, char** argv) try {
    using namespace crossing;
    bool check=argc==3 && std::string_view(argv[1])=="--check";
    if(!check && argc!=2) {
        std::cerr<<"usage: score [--check] FILE.wav\n";
        return 2;
    }
    const char* path=argv[argc-1];
    if(!check) save(path,mix(compose()));
    measure(path);
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"score: "<<error.what()<<"\n";
    return 1;
}
