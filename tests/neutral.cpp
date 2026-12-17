// Standalone proof archive tool. Share the project's PNG primitives and
// canonical RGB writer without introducing a second production encoder.
#include "../src/image.cpp"

#include <atomic>
#include <iostream>
#include <set>
#include <thread>

namespace {
using namespace polis;
namespace fs=std::filesystem;

Bytes contents(const fs::path& file) {
    auto n=fs::file_size(file);
    check(n>0 && n<(1ull<<31),"invalid file size");
    Bytes bytes(n);
    std::ifstream in(file,std::ios::binary);
    check(bool(in.read(reinterpret_cast<char*>(bytes.data()),n)),"file read failed");
    return bytes;
}

// One sample per pixel. Never average, rescale or colour-convert.
Bytes greyPNG(const Image& image) {
    Bytes raw;
    raw.reserve(size_t(image.w+1)*image.h);
    for (int y=0;y<image.h;y++) {
        raw.push_back(4);
        auto row=image.rgb.data()+size_t(3)*image.w*y;
        for (int x=0;x<image.w;x++) {
            auto p=row+3*x;
            if (p[0]!=p[1] || p[0]!=p[2]) return {};
            int a=x?p[-3]:0,b=y?p[-3*image.w]:0,c=x&&y?p[-3*image.w-3]:0;
            raw.push_back(uint8_t(*p-paeth(a,b,c)));
        }
    }
    Bytes header, png(std::begin(signature),std::end(signature));
    append(header,image.w);
    append(header,image.h);
    header.insert(header.end(),{8,0,0,0,0});
    chunk(png,"IHDR",header);
    chunk(png,"sRGB",{0});
    chunk(png,"IDAT",deflate(raw));
    chunk(png,"IEND",{});
    return png;
}

// Create a private directory beside the destination. A hard link installs
// the finished, verified file only if the destination is still absent.
struct Stage {
    fs::path dir;
    explicit Stage(const fs::path& dest) : dir(dest.string()+".checking") {
        if (dest.has_parent_path()) fs::create_directories(dest.parent_path());
        check(fs::create_directory(dir),"staging directory already exists");
    }
    ~Stage() {
        std::error_code ec;
        fs::remove(dir/"rgb.png",ec);
        fs::remove(dir/"grey.png",ec);
        fs::remove(dir,ec);
    }
};

void samePixels(const Image& a,const Image& b) {
    check(a.w==b.w && a.h==b.h && a.rgb==b.rgb,"pixels or dimensions changed");
}

void expand(const fs::path& src,const fs::path& dest) {
    auto bytes=contents(src);
    Image image=decode(bytes);
    check(greyPNG(image)==bytes,"expected a packed neutral proof");
    Stage stage(dest);
    auto rgb=stage.dir/"rgb.png";
    writePNG(rgb,image);
    samePixels(image,readPNG(rgb));
    fs::create_hard_link(rgb,dest);
}

struct Result {
    uint64_t before=0,after=0,samples=0;
    std::string reason;
};

Result pack(const fs::path& src,const fs::path& dest) {
    auto original=contents(src);
    auto image=decode(original);
    auto grey=greyPNG(image);
    if (grey.empty()) return {original.size(),0,0,"unequal channels"};
    if (grey.size()>=original.size()) return {original.size(),0,0,"no savings"};
    Stage stage(dest);
    auto compact=stage.dir/"grey.png",rgb=stage.dir/"rgb.png";
    std::ofstream out(compact,std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out.write(reinterpret_cast<const char*>(grey.data()),grey.size());
    out.close();
    auto saved=contents(compact);
    check(saved==grey,"packed bytes changed on disk");
    auto decoded=decode(saved);
    samePixels(image,decoded);
    writePNG(rgb,decoded);
    if (contents(rgb)!=original) return {original.size(),0,0,"noncanonical original"};
    fs::create_hard_link(compact,dest);
    return {original.size(),saved.size(),image.rgb.size()/3,{}};
}

int batch(const fs::path& root,const fs::path& list,const fs::path& dest) {
    std::ifstream in(list);
    std::vector<std::string> paths;
    std::set<std::string> seen;
    for (std::string path;std::getline(in,path);) {
        fs::path file(path);
        check(path.starts_with("out/scratch/") && file.extension()==".png" &&
              file.lexically_normal().string()==path && seen.insert(path).second,
              "invalid or duplicate proof path");
        paths.push_back(path);
    }
    check(in.eof() && !in.bad() && !paths.empty(),"cannot read manifest");
    check(fs::create_directory(dest),"output directory must be new");
    std::vector<Result> results(paths.size());
    std::atomic<size_t> next{0};
    std::atomic<bool> failed{false};
    auto worker=[&] {
        for (;;) {
            size_t i=next++;
            if (i>=paths.size()) return;
            try { results[i]=pack(root/paths[i],dest/paths[i]); }
            catch (const std::exception& e) { results[i].reason=e.what(); failed=true; }
        }
    };
    {
        std::vector<std::jthread> threads;
        for (int i=0;i<6;i++) threads.emplace_back(worker);
    }
    std::ofstream accepted(dest/"accepted.txt");
    accepted.exceptions(std::ios::badbit|std::ios::failbit);
    uint64_t before=0,after=0,count=0,pixelCount=0;
    for (size_t i=0;i<paths.size();i++) {
        const auto& result=results[i];
        if (!result.reason.empty()) {
            std::cout<<"skipped\t"<<result.reason<<'\t'<<paths[i]<<'\n';
            continue;
        }
        before+=result.before;
        after+=result.after;
        pixelCount+=result.samples;
        count++;
        accepted<<paths[i]<<'\n';
    }
    accepted.close();
    std::cout<<"accepted "<<count<<" of "<<paths.size()<<", "<<pixelCount<<" pixels\n"
             <<"accepted bytes "<<before<<" -> "<<after<<", saved "<<before-after<<'\n';
    return failed?1:0;
}
}

int main(int argc,char** argv) {
    try {
        if (argc==5 && std::string_view(argv[1])=="--pack") return batch(argv[2],argv[3],argv[4]);
        if (argc==4 && std::string_view(argv[1])=="--expand") {
            expand(argv[2],argv[3]);
            return 0;
        }
        std::cerr<<"neutral --pack SOURCE_ROOT MANIFEST NEW_DIRECTORY\n"
                   "neutral --expand PACKED.png NEW_RGB.png\n";
        return 2;
    } catch (const std::exception& e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
