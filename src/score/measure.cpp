#include "score.hpp"

#include <fstream>
#include <complex>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <string>

namespace crossing {
namespace {
Audio read(const std::filesystem::path& file) {
    std::ifstream in;
    in.exceptions(std::ios::badbit|std::ios::failbit);
    in.open(file,std::ios::binary);
    auto check=[](bool ok){if(!ok) throw std::runtime_error("expected a 60 s 24-bit PCM master");};
    auto word=[&](int n=4) {
        unsigned u=0;
        for(int i=0;i<n;i++) u|=unsigned(in.get())<<(8*i);
        return u;
    };
    auto tag=[&](std::string text) { for(char c:text) check(in.get()==c); };
    check(std::filesystem::file_size(file)==44+6*length);
    tag("RIFF"); check(word()==36+length*6); tag("WAVEfmt ");
    check(word()==16 && word(2)==1 && word(2)==2 && word()==rate && word()==6*rate);
    check(word(2)==6 && word(2)==24); tag("data"); check(word()==length*6);
    auto sample=[&]() {int i=int(word(3)); return (i>=8388608?i-16777216:i)/8388608.;};
    Audio signal(length);
    for(auto& x:signal) x={sample(),sample()};
    return signal;
}

struct Section {
    double peak=0,sum=0,l=0,r=0,lr=0;
    int where=0,total=0;
    Section(const Audio& s,double from,double to) {
        for(int i=std::lround(from*beat);i<std::lround(to*beat);i++) {
            Pair x=s[i];
            if(x.peak()>peak) { peak=x.peak(); where=i; }
            l+=sq(x.l);
            r+=sq(x.r);
            lr+=x.l*x.r;
            sum+=x.power();
            ++total;
        }
    }
    double rms()const {return db(std::sqrt(sum/total));}
    double correlation()const {return lr/std::sqrt(l*r);}
    double balance()const {return db(std::sqrt(l/r));}
    void print(const char* name)const {
        std::cout<<std::setw(11)<<name<<std::setw(9)<<rms()<<std::setw(9)<<db(peak)
            <<std::setw(9)<<double(where)/rate<<std::setw(9)<<correlation()
            <<std::setw(9)<<balance()<<"\n";
    }
};

double reconstructed(const Audio& s) {
    // Peak estimate with 4x, 32-tap windowed sinc interpolation. Both
    // channels are evaluated even when the nearest sample isn't a peak.
    double kernels[3][32]{};
    for(int k=0;k<3;k++) {
        double sum=0;
        for(int j=0;j<32;j++) {
            double x=(j-15-(k+1)*.25)*tau/2;
            sum+=kernels[k][j]=std::sin(x)/x*(.42+.5*std::cos(x/16)+.08*std::cos(x/8));
        }
        for(auto& h:kernels[k]) h/=sum;
    }
    double peak=0;
    for(int i=15;i<length-16;i++) {
        peak=std::max(peak,s[i].peak());
        for(auto& h:kernels) {
            Pair y;
            for(int j=0;j<32;j++) y+=s[i+j-15]*h[j];
            peak=std::max(peak,y.peak());
        }
    }
    return db(peak);
}

// Integrated K-weighted loudness, 48 kHz digital coefficients. First a
// high shelf, then a high pass. Gate 400 ms blocks with 75% overlap.
double integrated(const Audio& s) {
    struct K {
        double a0,a1,a2,b1,b2;
        Pair d{},e{};
        Pair tick(Pair x) {
            Pair y=x*a0+d;
            d=x*a1+e+y*(-b1);
            e=x*a2+y*(-b2);
            return y;
        }
    };
    K shelf{1.53512485958697,-2.69169618940638,1.19839281085285,
            -1.69065929318241,.73248077421585};
    K roll{1.,-2.,1.,-1.99004745483398,.99007225036621};
    constexpr int stride=rate/10;
    std::vector<double> energy(length/stride);
    for(int i=0;i<length;i++) {
        energy[i/stride]+=2*roll.tick(shelf.tick(s[i])).power()/stride;
    }
    auto gate=[&](double threshold) {
        double sum=0;
        int n=0;
        for(size_t i=3;i<energy.size();i++) {
            double power=(energy[i-3]+energy[i-2]+energy[i-1]+energy[i])/4;
            if(power>=threshold) { sum+=power; ++n; }
        }
        return sum/std::max(n,1);
    };
    double floor=sq(gain(-70+.691));
    return -.691+db(std::sqrt(gate(std::max(floor,.1*gate(floor)))));
}

// Search a narrow band around each written target in the finished mono
// fold-down. This measures sound from the file, independent of note events.
void melody(const Audio& s,double on,int octave) {
    struct Tone {double start,hz; const char* name;};
    constexpr Tone notes[]={{0,440,"A"},{.51,587.330,"D"},{1.52,659.255,"E"},
                            {1.985,698.456,"F"},{3.52,659.255,"E"},{4,587.330,"D"}};
    for(auto note:notes) {
        int start=int((on+note.start+.03)*beat);
        int count=int(.40*beat);
        double target=note.hz*std::exp2(octave),best=0,hz=0;
        for(double f=target-12;f<=target+12;f+=.25) {
            double p=0,q=0,c=2*std::cos(tau*f/rate);
            for(int i=0;i<count;i++) {
                auto x=s[start+i];
                double y=(x.l+x.r)*.5*(1.-std::cos(tau*i/count))+c*p-q;
                q=p; p=y;
            }
            double power=p*p+q*q-c*p*q;
            if(power>best) {best=power; hz=f;}
        }
        std::cout<<"  "<<note.name<<" "<<hz<<" Hz ("<<db(2.*std::sqrt(best)/count)<<" dB)";
    }
    std::cout<<"\n";
}

// Average band levels across the file. Use a windowed transform at ~6 Hz
// spacing so the deep drum and the bass notes occupy several distinct bins.
void spectrum(const Audio& s) {
    constexpr int n=8192;
    constexpr double edges[]={0,35,90,180,355,710,1420,2840,5680,11360,24000};
    constexpr int bands=std::size(edges)-1;
    using Point=std::complex<double>;
    std::vector<Point> x(n), phasor(n);
    std::vector<int> perm(n);
    for(int i=0;i<n;i++) {
        phasor[i]=std::polar(1.,-tau*i/n);
        perm[i]=(perm[i/2]/2)+(i&1)*(n/2);
    }
    std::cout<<"Stereo band RMS dBFS below upper edge in Hz\n    ";
    for(int j=1;j<=bands;j++) std::cout<<std::setw(8)<<int(edges[j]);
    std::cout<<"\n";
    for(int from:{0,12,32,40,56,72,88}) {
        int end=from==0?12:from==12?32:from==32?40:from==40?55:from==56?72:from==72?88:100;
        int frames=0;
        double energy[bands]{};
        for(int i=from*beat;i+n<=end*beat;i+=n/2) {
            for(int k=0;k<n;++k) {
                auto y=s[i+k];
                x[perm[k]]=Point(y.l,y.r)*(.5-.5*phasor[k].real());
            }
            for(int m=1;m<n;m*=2)
                for(int k=0;k<n;k+=m*2)
                    for(int a=0;a<m;a++) {
                        auto t=phasor[a*n/(2*m)]*x[k+a+m];
                        x[k+a+m]=x[k+a]-t;
                        x[k+a]+=t;
                    }
            for(int k=0;k<n;k++) {
                double hz=std::min(k,n-k)*double(rate)/n;
                int j=0;
                while(hz>edges[j+1]) ++j;
                energy[j]+=std::norm(x[k]);
            }
            ++frames;
        }
        std::cout<<std::setw(4)<<from;
        for(double e:energy) std::cout<<std::setw(8)<<db(std::sqrt(e/(frames*.75*n*n)));
        std::cout<<"\n";
    }
}

} // namespace

void measure(const std::filesystem::path& file) {
    Audio s=read(file);
    std::cout<<std::fixed<<std::setprecision(2)
        <<file<<"  PCM24 stereo "<<rate<<" Hz  "<<length<<" pairs  "
        <<double(s.size())/rate<<" s\n"
        <<"    section      RMS     peak   peak s   L/R cc   L-R dB\n";
    Section all(s,0,100);
    all.print("all");
    Section(s,0,12).print("landfall");
    Section(s,12,24).print("quay");
    Section(s,24,32).print("clay");
    Section(s,32,40).print("market");
    Section(s,40,55).print("theatre");
    Section(s,55,56).print("breath");
    Section(s,56,70).print("lift");
    Section(s,70,72).print("bronze");
    Section(s,72,88).print("last sun");
    Section(s,88,92).print("flax");
    Section(s,92,98).print("lamps");
    Section(s,98,100).print("still");
    Section(s,99.98,100).print("last 12ms");
    std::cout<<"Bar RMS dBFS";
    for(int bar=0;bar<25;bar++) std::cout<<" "<<Section(s,4*bar,4*bar+4).rms();
    std::cout<<"\nOpening";
    melody(s,0,0);
    std::cout<<"Last sun";
    melody(s,72,0);
    std::cout<<"Reprise";
    melody(s,92,-1);
    spectrum(s);
    double loudness=integrated(s), peak=reconstructed(s);
    std::cout<<"Gated "<<loudness<<" LUFS, 4x peak "<<peak<<" dBTP, loudest sample pair "
             <<all.where<<" on frame "<<all.where/(rate/polis::FILM_FPS)<<"\n";
    if(!(peak<=-1 && loudness>-25 && loudness<-12 && all.correlation()>0)) {
        throw std::runtime_error("check levels and mono compatibility");
    }
    if(all.where/(rate/polis::FILM_FPS)!=72*polis::FILM_BEAT ||
       Section(s,55,56).rms()>-39. || Section(s,98,100).rms()>-39.) {
        throw std::runtime_error("recheck the cut, breath and decay");
    }
}
} // namespace crossing
