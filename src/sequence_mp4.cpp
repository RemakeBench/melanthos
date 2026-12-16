// Metadata checks for the project's flat MP4 encoder output. Read box
// headers and moov only. Compressed pictures and audio stay on disk.
#include "cameras.hpp"

#include <algorithm>
#include <bit>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
using polis::FILM_FPS;
using std::string_view;
constexpr int rate=48000,aacBlock=1024,maxPriming=2112;

void require(bool ok,const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

// All offsets below are relative to box payloads, after size and type.
struct Box {
    string_view data;
    uint64_t read(size_t pos,int len=4) const {
        require(pos<=data.size() && size_t(len)<=data.size()-pos,"truncated MP4 field");
        uint64_t value=0;
        for (int i=0;i<len;i++) value=(value<<8)|uint8_t(data[pos+i]);
        return value;
    }
    bool wide() const {
        require(read(0,1)<=1,"unsupported box version");
        return read(0,1)==1;
    }
    std::vector<Box> children(string_view type) const;
    Box one(string_view type,bool optional=false) const {
        auto matches=children(type);
        if (optional && matches.empty()) return {};
        require(matches.size()==1,"expected one "+std::string(type));
        return matches.front();
    }
};

struct Header {
    uint64_t size,skip;
    string_view type;
    Header(Box b,uint64_t available):size(b.read(0)),skip(8),type(b.data.substr(4,4)) {
        if (!size) size=available;
        else if (size==1) { size=b.read(8,8); skip=16; }
        require(size>=skip && size<=available,"invalid MP4 box length");
    }
};

std::vector<Box> Box::children(string_view type) const {
    std::vector<Box> matches;
    for (size_t i=0;i<data.size();) {
        Header h({data.substr(i)},data.size()-i);
        if (h.type==type) matches.push_back({data.substr(i+h.skip,h.size-h.skip)});
        i+=h.size;
    }
    return matches;
}

std::string movieHeader(const std::filesystem::path& file,uint64_t& mediaBytes) {
    uint64_t size=std::filesystem::file_size(file);
    std::ifstream in(file,std::ios::binary);
    in.exceptions(std::ios::failbit|std::ios::badbit);
    std::string moov;
    for (uint64_t pos=0;pos<size;) {
        char buffer[16];
        size_t n=std::min<uint64_t>(size-pos,sizeof(buffer));
        in.seekg(pos);
        in.read(buffer,n);
        Header h({{buffer,n}},size-pos);
        if (h.type=="moov") {
            require(moov.empty() && h.size>h.skip && h.size<=16*1024*1024,"invalid moov");
            moov.resize(h.size-h.skip);
            in.seekg(pos+h.skip);
            in.read(moov.data(),moov.size());
        } else if (h.type=="mdat") mediaBytes+=h.size-h.skip;
        pos+=h.size;
    }
    require(!moov.empty() && mediaBytes,"missing moov or mdat");
    return moov;
}

// mvhd and mdhd share the same clock fields. Movie/edit durations are
// rounded to movie ticks. Sample timestamps below must be exact.
struct Clock {
    uint64_t scale,duration;
    explicit Clock(Box box) {
        bool wide=box.wide();
        scale=box.read(wide?20:12);
        duration=box.read(wide?24:16,wide?8:4);
        require(scale && duration,"zero duration or timescale");
    }
};

// Only a single rate-one edit is expected. It removes the decoder delay
// for reordered video and the encoder priming for AAC.
int64_t editOffset(Box track,uint64_t duration) {
    auto edits=track.one("edts",true);
    if (edits.data.empty()) return 0;
    auto list=edits.one("elst");
    int width=list.wide()?8:4;
    require(list.read(4)==1 && list.read(8,width)==duration &&
            list.read(8+2*width)==65536,"invalid edit duration or rate");
    auto offset=list.read(8+width,width);
    require(offset<=0x7fffffff,"invalid edit offset");
    return offset;
}

// MPEG-4 descriptor lengths use one to four groups of seven bits.
Box descriptor(Box b,int tag) {
    require(b.read(0,1)==unsigned(tag),"unexpected audio descriptor");
    size_t len=0;
    for (int i=1;i<=4;i++) {
        auto byte=b.read(i,1);
        len=(len<<7)|(byte&127);
        if (byte<128) {
            require(len<=b.data.size()-i-1,"truncated audio descriptor");
            return {b.data.substr(i+1,len)};
        }
    }
    throw std::runtime_error("invalid audio descriptor length");
}

void audioFormat(Box sample) {
    require(sample.read(16,2)==2 && sample.read(24)==(uint64_t(rate)<<16),"expected 48 kHz stereo");
    // Check the AAC AudioSpecificConfig too. The sample entry alone may
    // advertise two channels even for a mono stream.
    Box esds=Box{sample.data.substr(28)}.one("esds");
    Box es=descriptor({esds.data.substr(4)},3);
    require((es.read(2,1)&0xe0)==0,"unsupported optional ES fields");
    Box cfg=descriptor({es.data.substr(3)},4);
    require(cfg.read(0,1)==0x40,"expected MPEG-4 audio");
    auto asc=descriptor({cfg.data.substr(13)},5).read(0,2);
    require((asc>>11)==2 && ((asc>>7)&15)==3 && ((asc>>3)&15)==2,"expected AAC-LC 48 kHz stereo");
}

// Expand decoding times in packet order, then apply composition offsets.
// Sorting distinguishes B-frame reordering from missing or repeated times.
uint64_t samples(Box table,Clock media,bool video,int frames,int64_t offset) {
    Box sizes=table.one("stsz"),times=table.one("stts");
    size_t count=sizes.read(8);
    int64_t audioLength=int64_t(frames)*rate/FILM_FPS;
    size_t maxPackets=(audioLength+maxPriming+aacBlock-1)/aacBlock;
    require(video ? count==size_t(frames) : count>0 && count<=maxPackets,"unexpected packet count");
    uint64_t bytes=0;
    for (size_t i=0;i<count;i++) {
        auto n=sizes.read(4);
        if (!n) n=sizes.read(12+4*i);
        require(n>0,"empty packet");
        bytes+=n;
    }
    std::vector<int64_t> pts;
    int64_t dts=0;
    for (size_t i=0;i<times.read(4);i++) {
        size_t run=times.read(8+8*i),delta=times.read(12+8*i);
        require(run && delta && run<=count-pts.size(),"invalid decode time run");
        if (video) require(delta*FILM_FPS==media.scale,"video cadence differs from 30 fps");
        else require(delta==aacBlock || (delta<aacBlock && run==1 && pts.size()+1==count),"unexpected AAC cadence");
        while (run--) {
            pts.push_back(dts-offset);
            dts+=delta;
        }
    }
    require(pts.size()==count,"packet counts differ between stts and stsz");
    std::cout<<count<<" packets, "<<media.duration<<'/'<<media.scale<<" s in mdhd, "
             <<dts<<" ticks in stts, "<<offset<<" leading ticks trimmed\n";
    // Some muxers report the edited AAC duration in mdhd, while stts
    // necessarily counts the priming packet as well. Accept only the
    // exact coded or exact presentation duration. Check the trim below.
    require(media.duration==uint64_t(dts) || (!video && media.duration==uint64_t(audioLength)),
            "media duration mismatch");
    Box ctts=table.one("ctts",true);
    if (!ctts.data.empty()) {
        require(video,"unexpected audio composition offsets");
        size_t j=0;
        for (size_t i=0;i<ctts.read(4);i++) {
            auto run=ctts.read(8+8*i);
            uint32_t delta=ctts.read(12+8*i);
            require(run && run<=count-j,"invalid composition time run");
            int64_t shift=ctts.wide()?int64_t(std::bit_cast<int32_t>(delta)):int64_t(delta);
            while (run--) pts[j++]+=shift;
        }
        require(j==count,"missing composition times");
    }
    if (video) {
        std::sort(pts.begin(),pts.end());
        for (int i=0;i<frames;i++)
            require(pts[i]*FILM_FPS==i*int64_t(media.scale),"gap or overlap in video timestamps");
    } else {
        int64_t pad=dts-offset-audioLength;
        require(media.scale==rate && offset<=maxPriming && pad>=0 && pad<aacBlock,"audio coverage or priming mismatch");
    }
    return bytes;
}
} // namespace

void checkMP4(const std::filesystem::path& file,int w,int h,int frames) {
    uint64_t mediaBytes=0;
    auto storage=movieHeader(file,mediaBytes);
    Box moov{storage};
    Clock movie(moov.one("mvhd"));
    uint64_t expected=(frames*movie.scale+FILM_FPS-1)/FILM_FPS;
    require(movie.duration==expected,"unexpected movie duration");
    auto tracks=moov.children("trak");
    require(tracks.size()==2,"expected two tracks");
    std::cout<<file<<"  "<<movie.duration<<'/'<<movie.scale<<" s, "<<tracks.size()<<" tracks\n";
    bool picture=false,sound=false;
    uint64_t bytes=0;
    for (auto track:tracks) {
        Box tkhd=track.one("tkhd"),mdia=track.one("mdia");
        bool wide=tkhd.wide();
        require(tkhd.read(wide?28:20,wide?8:4)==expected,"unexpected track duration");
        auto offset=editOffset(track,expected);
        Clock media(mdia.one("mdhd"));
        auto handler=mdia.one("hdlr").data.substr(8,4);
        Box table=mdia.one("minf").one("stbl");
        Box stsd=table.one("stsd");
        require(stsd.read(4)==1,"expected one sample description");
        Box entries{stsd.data.substr(8)};
        auto codec=entries.data.substr(4,4);
        Box sample=entries.one(codec);
        if (handler=="vide") {
            require(codec=="avc1" || codec=="avc3" || codec=="hvc1" || codec=="hev1","expected H.264 or H.265");
            require(sample.read(24,2)==unsigned(w) && sample.read(26,2)==unsigned(h) &&
                    tkhd.read(wide?88:76)==(uint64_t(w)<<16) &&
                    tkhd.read(wide?92:80)==(uint64_t(h)<<16),"unexpected video dimensions");
            std::cout<<codec<<"  "<<w<<'x'<<h<<", "<<FILM_FPS<<" fps, ";
            picture=true;
        } else {
            require(handler=="soun" && codec=="mp4a","expected AAC audio");
            audioFormat(sample);
            std::cout<<"AAC-LC  "<<rate<<" Hz stereo, ";
            sound=true;
        }
        bytes+=samples(table,media,handler=="vide",frames,offset);
    }
    require(picture && sound && bytes<=mediaBytes,"missing track or insufficient media bytes");
    std::cout<<frames<<" picture times and "<<int64_t(frames)*rate/FILM_FPS
             <<" stereo sample periods covered from zero\n";
}
