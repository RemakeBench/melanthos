// Self-contained PNG codec for non-interlaced, 8-bit images. The encoder
// produces RGB with a Paeth prefilter and a dynamic-Huffman DEFLATE block.
// The reader also handles greyscale and alpha (alpha is discarded).
#include "image.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <queue>
#include <stdexcept>
#include <string_view>

namespace polis {
namespace {
using Bytes=std::vector<uint8_t>;
using namespace std::string_view_literals;
namespace fs=std::filesystem;

constexpr uint8_t signature[]={137,80,78,71,13,10,26,10};
constexpr int lengthBase[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
constexpr int distBase[]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
constexpr int permutation[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
int lengthBits(int i) { return i<8 || i==28 ? 0 : i/4-1; }
int distBits(int i) { return i<4 ? 0 : i/2-1; }

void check(bool ok,const char* what) {
    if (!ok) throw std::runtime_error(what);
}

size_t pixels(int w,int h) {
    check(w>0 && h>0 && uint64_t(w)*h<=(1u<<28),"invalid or excessive image dimensions");
    return size_t(w)*h;
}

uint32_t adler(const Bytes& bytes) {
    uint32_t a=1,b=0;
    for (size_t i=0;i<bytes.size();) {
        size_t end=std::min(i+4096,bytes.size());
        for (;i<end;i++) { a+=bytes[i]; b+=a; }
        a%=65521; b%=65521;
    }
    return (b<<16)|a;
}

uint32_t crc(const uint8_t* p,size_t n) {
    static const auto table=[] {
        std::array<uint32_t,256> t{};
        for (uint32_t i=0;i<t.size();i++) {
            uint32_t v=i;
            for (int j=0;j<8;j++) v=(v>>1)^((v&1)?0xedb88320u:0u);
            t[i]=v;
        }
        return t;
    }();
    uint32_t value=~0u;
    for (size_t i=0;i<n;i++) value=(value>>8)^table[(value^p[i])&255];
    return ~value;
}

uint32_t bigEndian(const uint8_t* p) {
    return (uint32_t(p[0])<<24)|(p[1]<<16)|(p[2]<<8)|p[3];
}

void append(Bytes& v,uint32_t n) {
    for (int shift=24;shift>=0;shift-=8) v.push_back(n>>shift);
}

int paeth(int left,int above,int diagonal) {
    int a=std::abs(above-diagonal), b=std::abs(left-diagonal);
    int c=std::abs(left+above-2*diagonal);
    return a<=b && a<=c ? left : b<=c ? above : diagonal;
}

// DEFLATE packs bit fields least significant bit first, but transmits each
// canonical Huffman code starting at its most significant bit.
unsigned reverse(unsigned x,int n) {
    unsigned r=0;
    while (n--) { r=r*2+(x&1); x>>=1; }
    return r;
}

std::vector<unsigned> codes(const Bytes& bits) {
    unsigned count[16]{},next[16]{};
    for (int n:bits) if (n) count[n]++;
    for (int i=1;i<=15;i++) {
        next[i]=(next[i-1]+count[i-1])*2;
        check(next[i]+count[i]<=(1u<<i),"oversubscribed Huffman tree");
    }
    std::vector<unsigned> result;
    for (int n:bits) result.push_back(n ? reverse(next[n]++,n) : 0);
    return result;
}

struct Reader {
    const Bytes& bytes;
    size_t pos=16; // skip zlib header

    unsigned peek(int n) const {
        // The four-byte checksum provides a safe lookahead at the end.
        const uint8_t* p=&bytes[pos/8];
        return ((p[0]|(p[1]<<8)|(p[2]<<16))>>(pos%8)) & ((1u<<n)-1);
    }
    void skip(int n) {
        pos+=n;
        check(pos<=(bytes.size()-4)*8,"truncated DEFLATE stream");
    }
    unsigned take(int n) {
        unsigned v=peek(n);
        skip(n);
        return v;
    }
};

struct Decoder {
    int width;
    std::vector<uint16_t> table;

    explicit Decoder(const Bytes& bits)
        : width(*std::max_element(bits.begin(),bits.end())),table(1u<<width) {
        auto values=codes(bits);
        for (size_t i=0;i<bits.size();i++) if (int n=bits[i]) {
            for (size_t j=values[i];j<table.size();j+=1u<<n) table[j]=uint16_t((i<<4)|n);
        }
    }
    int symbol(Reader& r) const {
        uint16_t entry=table[r.peek(width)];
        check(entry!=0,"invalid Huffman code");
        r.skip(entry&15);
        return entry>>4;
    }
};

void trees(Reader& r,bool fixed,Bytes& literals,Bytes& distances) {
    if (fixed) {
        for (int i=0;i<288;i++) literals.push_back(i<144?8:i<256?9:i<280?7:8);
        distances.assign(32,5);
        return;
    }
    int nl=257+r.take(5);
    int nd=1+r.take(5);
    int nc=4+r.take(4);
    Bytes bits(19);
    for (int i=0;i<nc;i++) bits[permutation[i]]=r.take(3);
    Decoder alphabet(bits);
    while (int(literals.size())<nl+nd) {
        int code=alphabet.symbol(r);
        if (code<16) literals.push_back(code);
        else {
            check(code!=16 || !literals.empty(),"missing repeat code");
            unsigned n=code==16?3+r.take(2):code==17?3+r.take(3):11+r.take(7);
            uint8_t repeated=code==16?literals.back():0;
            literals.insert(literals.end(),n,repeated);
        }
    }
    check(int(literals.size())==nl+nd && literals[256]!=0,"invalid dynamic tree");
    distances.assign(literals.begin()+nl,literals.end());
    literals.resize(nl);
}

Bytes inflate(const Bytes& bytes,size_t expected) {
    check(bytes.size()>=8 && (bytes[0]&15)==8 && bytes[0]<128 && !(bytes[1]&32) &&
          (bytes[0]*256+bytes[1])%31==0,"invalid zlib header");
    Reader r{bytes};
    Bytes raw(expected);
    size_t j=0;
    bool last=false;
    do {
        last=r.take(1);
        unsigned type=r.take(2);
        check(type<3,"reserved DEFLATE block type");
        if (!type) {
            r.skip((8-r.pos%8)%8);
            unsigned n=r.take(16);
            check((n^r.take(16))==65535 && n<=expected-j,"bad stored block");
            size_t offset=r.pos/8;
            r.skip(n*8);
            std::memcpy(raw.data()+j,bytes.data()+offset,n);
            j+=n;
            continue;
        }
        Bytes a,b;
        trees(r,type==1,a,b);
        Decoder data(a),distance(b);
        for (;;) {
            int k=data.symbol(r);
            if (k<256) {
                check(j<expected,"too much image data");
                raw[j++]=uint8_t(k);
            } else if (k==256) break;
            else {
                int li=k-257;
                check(li<29,"bad copy length");
                unsigned len=lengthBase[li]+r.take(lengthBits(li));
                int di=distance.symbol(r);
                check(di<30,"bad copy distance");
                unsigned d=distBase[di]+r.take(distBits(di));
                check(j>=d && len<=expected-j,"invalid back reference");
                while (len--) { raw[j]=raw[j-d]; j++; }
            }
        }
    } while (!last);
    check(j==expected && (r.pos+7)/8==bytes.size()-4,"wrong DEFLATE size");
    check(adler(raw)==bigEndian(bytes.data()+bytes.size()-4),"bad Adler checksum");
    return raw;
}

// Small alphabets. If the tree exceeds DEFLATE's length limit, reduce the
// range of weights and rebuild. Nonzero counts stay nonzero.
Bytes treeLengths(std::vector<unsigned> weight) {
    using Entry=std::pair<unsigned,int>;
    int size=int(weight.size());
    for (;;) {
        std::priority_queue<Entry,std::vector<Entry>,std::greater<>> q;
        for (int i=0;i<size;i++) if (weight[i]) q.emplace(weight[i],i);
        for (int i=0;q.size()<2;i++) if (!weight[i]) q.emplace(1,i);
        std::vector<int> parent(size,-1);
        while (q.size()>1) {
            auto [a,i]=q.top(); q.pop();
            auto [b,j]=q.top(); q.pop();
            parent[i]=parent[j]=int(parent.size());
            q.emplace(a+b,int(parent.size()));
            parent.push_back(-1);
        }
        std::vector<int> depth(parent.size());
        for (int i=int(parent.size())-2;i>=0;i--)
            if (parent[i]>=0) depth[i]=depth[parent[i]]+1;
        if (*std::max_element(depth.begin(),depth.end())<=15)
            return Bytes(depth.begin(),depth.begin()+size);
        for (auto& w:weight) w=(w+1)/2;
    }
}

struct Writer {
    Bytes bytes{0x78,0x01};
    unsigned pending=0,count=0;
    void put(unsigned x,unsigned n) {
        pending|=x<<count;
        count+=n;
        while (count>=8) {
            bytes.push_back(uint8_t(pending));
            pending>>=8;
            count-=8;
        }
    }
};

template<size_t N> Bytes indices(const int (&bases)[N],int max) {
    Bytes result(max+1);
    for (int i=1;i<=max;i++) {
        int j=result[i-1];
        if (j+1<int(N) && i>=bases[j+1]) j++;
        result[i]=uint8_t(j);
    }
    return result;
}

Bytes deflate(const Bytes& raw) {
    static const Bytes lengthId=indices(lengthBase,258), distId=indices(distBase,32768);
    std::vector<unsigned> literal(286),distance(30);
    std::vector<uint32_t> tokens;
    tokens.reserve(raw.size());
    std::vector<uint32_t> previous(65536,~0u);
    // A single hash-table probe keeps the cost bounded on noisy photographs.
    // A four-byte minimum match avoids wasting bits on distant short copies.
    for (unsigned i=0;i<raw.size();) {
        unsigned n=0,d=0;
        if (i+4<=raw.size()) {
            uint32_t word;
            std::memcpy(&word,&raw[i],4);
            unsigned hash=(word*0x9e3779b1u)>>16;
            unsigned j=previous[hash];
            previous[hash]=i;
            if (j<i && i-j<=32768 && !std::memcmp(&raw[i],&raw[j],4)) {
                d=i-j; n=4;
                while (n<258 && i+n<raw.size() && raw[i+n]==raw[j+n]) n++;
            }
        }
        if (!n) {
            tokens.push_back(raw[i]);
            literal[raw[i++]]++;
        } else {
            tokens.push_back((d<<9)|n);
            literal[257+lengthId[n]]++;
            distance[distId[d]]++;
            i+=n;
        }
    }
    literal[256]++;
    auto lb=treeLengths(literal),db=treeLengths(distance);
    auto lc=codes(lb),dc=codes(db);
    Writer w;
    w.bytes.reserve(raw.size());
    w.put(5,3); // final, dynamic
    w.put(29,5); w.put(29,5); w.put(15,4);
    // Use the complete, fixed-width 0..15 code-length alphabet. A single
    // header costs 168 bytes regardless of image size.
    for (int symbol:permutation) w.put(symbol<16?4:0,3);
    for (int n:lb) w.put(reverse(n,4),4);
    for (int n:db) w.put(reverse(n,4),4);
    for (uint32_t token:tokens) {
        if (token<256) w.put(lc[token],lb[token]);
        else {
            unsigned n=token&511,d=token>>9;
            int i=lengthId[n],j=distId[d];
            w.put(lc[257+i],lb[257+i]);
            w.put(n-lengthBase[i],lengthBits(i));
            w.put(dc[j],db[j]);
            w.put(d-distBase[j],distBits(j));
        }
    }
    w.put(lc[256],lb[256]);
    if (w.count) w.put(0,8-w.count);
    append(w.bytes,adler(raw));
    return std::move(w.bytes);
}

void chunk(Bytes& file,std::string_view type,const Bytes& data) {
    append(file,uint32_t(data.size()));
    size_t at=file.size();
    file.insert(file.end(),type.begin(),type.end());
    file.insert(file.end(),data.begin(),data.end());
    append(file,crc(file.data()+at,4+data.size()));
}

Image decode(const Bytes& file) {
    check(file.size()>=33 && !std::memcmp(file.data(),signature,8),"bad PNG signature");
    Image image;
    int channels=0;
    bool done=false;
    Bytes compressed;
    for (size_t i=8;i+12<=file.size();) {
        const uint8_t* p=file.data()+i;
        size_t n=bigEndian(p);
        std::string_view type(reinterpret_cast<const char*>(p+4),4);
        check(n<=file.size()-i-12,"truncated PNG chunk");
        check(bigEndian(p+8+n)==crc(p+4,4+n),"bad PNG CRC");
        i+=n+12;
        if (type=="IHDR"sv) {
            check(n==13 && i==33,"invalid image header");
            image.w=bigEndian(p+8);
            image.h=bigEndian(p+12);
            pixels(image.w,image.h);
            unsigned color=p[17];
            channels=color==0?1:color==2?3:color==4?2:color==6?4:0;
            check(channels && p[16]==8 && !p[18] && !p[19] && !p[20],
                  "expected non-interlaced, 8-bit grey or RGB PNG");
        } else if (type=="IDAT"sv) compressed.insert(compressed.end(),p+8,p+8+n);
        else if (type=="IEND"sv) { done=true; break; }
        else check((p[4]&32) || type=="PLTE"sv,"unsupported critical PNG chunk");
    }
    check(done && channels,"missing PNG header or end marker");
    int stride=image.w*channels;
    Bytes raw=inflate(compressed,size_t(stride+1)*image.h);
    image.rgb.resize(pixels(image.w,image.h)*3);
    size_t j=0;
    for (int y=0;y<image.h;y++) {
        uint8_t* row=&raw[size_t(stride+1)*y+1];
        int method=row[-1];
        check(method<=4,"unknown scanline filter");
        for (int i=0;i<stride;i++) {
            int a=i>=channels?row[i-channels]:0;
            int b=y?row[i-stride-1]:0;
            int c=y && i>=channels?row[i-stride-1-channels]:0;
            int prediction=method==4?paeth(a,b,c):method==3?(a+b)/2:method==2?b:method==1?a:0;
            row[i]+=prediction;
        }
        for (int i=0;i<stride;i+=channels) {
            image.rgb[j++]=row[i];
            image.rgb[j++]=row[channels>=3?i+1:i];
            image.rgb[j++]=row[channels>=3?i+2:i];
        }
    }
    return image;
}

} // namespace

Image readPNG(const fs::path& file) {
    std::ifstream in(file,std::ios::binary|std::ios::ate);
    if (!in) throw std::runtime_error("cannot open "+file.string());
    auto length=in.tellg();
    check(length>0 && length<(1ll<<31),"invalid PNG file size");
    Bytes data(static_cast<size_t>(length));
    in.seekg(0);
    in.read(reinterpret_cast<char*>(data.data()),length);
    if (!in) throw std::runtime_error("cannot read "+file.string());
    try { return decode(data); }
    catch (const std::exception& e) { throw std::runtime_error(file.string()+": "+e.what()); }
}

void writePNG(const fs::path& file,const Image& image) {
    check(image.rgb.size()==pixels(image.w,image.h)*3,"invalid RGB buffer length");
    int stride=image.w*3;
    Bytes raw(size_t(stride+1)*image.h);
    size_t j=0;
    for (int y=0;y<image.h;y++) {
        raw[j++]=4;
        const uint8_t* row=&image.rgb[size_t(stride)*y];
        for (int i=0;i<stride;i++) {
            int a=i>=3?row[i-3]:0,b=y?row[i-stride]:0,c=y && i>=3?row[i-3-stride]:0;
            raw[j++]=uint8_t(row[i]-paeth(a,b,c));
        }
    }
    Bytes header;
    append(header,image.w);
    append(header,image.h);
    header.insert(header.end(),{8,2,0,0,0});
    auto compressed=deflate(raw);
    Bytes data(std::begin(signature),std::end(signature));
    data.reserve(70+compressed.size());
    chunk(data,"IHDR",header);
    chunk(data,"sRGB",{0});
    chunk(data,"IDAT",compressed);
    chunk(data,"IEND",{});
    if (file.has_parent_path()) fs::create_directories(file.parent_path());
    fs::path tmp=file;
    tmp+=".tmp."+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    try {
        std::ofstream out(tmp,std::ios::binary);
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.write(reinterpret_cast<const char*>(data.data()),data.size());
        out.close();
        fs::rename(tmp,file);
    } catch (...) {
        std::error_code ec;
        fs::remove(tmp,ec);
        throw std::runtime_error("cannot save "+file.string());
    }
}

Image crop(const Image& image,int x,int y,int w,int h) {
    check(x>=0 && y>=0 && w>0 && h>0 && x<=image.w-w && y<=image.h-h,"crop outside image");
    Image out{w,h,Bytes(pixels(w,h)*3)};
    for (int r=0;r<h;r++) {
        const auto* p=&image.rgb[(size_t(r+y)*image.w+x)*3];
        std::memcpy(&out.rgb[size_t(r)*w*3],p,w*3);
    }
    return out;
}

namespace {

// One-dimensional resampling spans. Integrate pixel coverage for reduction,
// interpolate adjacent centres for enlargement. Apply in linear sRGB.
struct Tap { int index; float weight; };
using Filter=std::vector<std::vector<Tap>>;
Filter filter(int src,int dest) {
    Filter result(dest);
    double step=double(src)/dest;
    for (int j=0;j<dest;j++) {
        if (src>=dest) {
            double left=j*step,right=std::min(double(src),(j+1)*step);
            for (int k=int(left);k<right;k++)
                result[j].push_back({k,float((std::min(right,k+1.)-std::max(left,double(k)))/step)});
        } else {
            double x=std::clamp((j+.5)*step-.5,0.,src-1.);
            int i=int(x);
            result[j].push_back({i,float(1-(x-i))});
            if (i+1<src) result[j].push_back({i+1,float(x-i)});
        }
    }
    return result;
}

void blit(Image& out,const Image& image,int x,int y) {
    check(x>=0 && y>=0 && x<=out.w-image.w && y<=out.h-image.h,"panel outside sheet");
    for (int i=0;i<image.h;i++)
        std::memcpy(&out.rgb[(size_t(i+y)*out.w+x)*3],&image.rgb[size_t(i)*image.w*3],3*image.w);
}

void panel(Image& out,const Image& source,int x,int y,int w,int h) {
    double factor=std::min(double(w)/source.w,double(h)/source.h);
    int width=std::max(1,int(std::round(source.w*factor)));
    int height=std::max(1,int(std::round(source.h*factor)));
    blit(out,resize(source,width,height),x+(w-width)/2,y+(h-height)/2);
}

int proportional(int w,const Image& source) {
    double h=std::round(w*double(source.h)/source.w);
    check(w>0 && h<=(1u<<28),"invalid panel size");
    return std::max(1,int(h));
}

} // namespace

Image resize(const Image& image,int w,int h) {
    if (w==image.w && h==image.h) return image;
    Image out{w,h,Bytes(pixels(w,h)*3)};
    static const auto linear=[] {
        std::array<float,256> a{};
        for (int i=0;i<256;i++) {
            double x=i/255.;
            a[i]=float(x<=.04045?x/12.92:std::pow((x+.055)/1.055,2.4));
        }
        return a;
    }();
    static const auto srgb=[] {
        std::array<uint8_t,65536> a{};
        for (int i=0;i<65536;i++) {
            double x=i/65535.;
            a[i]=uint8_t(std::round(255*(x<=.0031308?12.92*x:1.055*std::pow(x,1/2.4)-.055)));
        }
        return a;
    }();
    auto fx=filter(image.w,w),fy=filter(image.h,h);
    std::vector<float> row(size_t(w)*3);
    for (int y=0;y<h;y++) {
        std::fill(row.begin(),row.end(),0);
        for (auto [sourceY,wy]:fy[y]) {
            const auto* scanline=&image.rgb[size_t(sourceY)*image.w*3];
            for (int x=0;x<w;x++) for (auto [sourceX,wx]:fx[x]) {
                for (int c=0;c<3;c++) row[x*3+c]+=linear[scanline[sourceX*3+c]]*(wx*wy);
            }
        }
        for (int j=0;j<w*3;j++) out.rgb[size_t(y)*w*3+j]=srgb[std::clamp(int(row[j]*65535+.5f),0,65535)];
    }
    return out;
}

Image compare(const Image& reference,const Image& image,int panelWidth) {
    int w=panelWidth?panelWidth:std::min(reference.w,image.w);
    int h=proportional(w,image);
    check(pixels(w,h)<=(1u<<27),"comparison too large");
    Image out{2*w,h,Bytes(size_t(6)*w*h,25)};
    panel(out,reference,0,0,w,h);
    panel(out,image,w,0,w,h);
    return out;
}

Image sheet(const std::vector<fs::path>& files,int columns,int panelWidth) {
    check(!files.empty() && columns>0 && panelWidth>0,"empty contact sheet");
    columns=std::min(columns,int(files.size()));
    int rows=(int(files.size())+columns-1)/columns;
    Image first=readPNG(files[0]);
    int w=panelWidth,h=proportional(w,first);
    constexpr int gap=4;
    check(int64_t(columns)*(int64_t(w)+gap)<=(1u<<28) && int64_t(rows)*(h+gap)<=(1u<<28),
          "sheet dimensions too large");
    int width=columns*(w+gap)-gap,height=rows*(h+gap)-gap;
    Image out{width,height,Bytes(pixels(width,height)*3,25)};
    for (int i=0;i<int(files.size());i++) {
        auto source=i==0?std::move(first):readPNG(files[i]);
        panel(out,source,(i%columns)*(w+gap),(i/columns)*(h+gap),w,h);
    }
    return out;
}

} // namespace polis
