#include "score.hpp"

#include <deque>
#include <iostream>
#include <iomanip>

namespace crossing {
namespace {

struct Filter {
    double a0,a1,a2,b1,b2;
    Pair z1,z2;
    Filter(double hz,bool highpass,double q=.7071) {
        double w=tau*hz/rate,c=std::cos(w),d=std::sin(w)/(2*q);
        double sign=highpass?-1.:1.;
        a0=a2=(1-sign*c)*.5/(1+d);
        a1=2*a0*sign;
        b1=-2*c/(1+d);
        b2=(1-d)/(1+d);
    }
    Pair tick(Pair x) {
        Pair y=x*a0+z1;
        z1=x*a1+y*(-b1)+z2;
        z2=x*a2+y*(-b2);
        return y;
    }
};

// A gently moving, energy-preserving feedback matrix. Eight lines have
// independent damping and feedback according to the time of flight.
struct Reflection {
    int size;
    std::vector<double> ring;
    double loss, low=0, hp=0;
    double wave, prior, twice;
    Reflection(int delay,double speed,double phase) : size(delay+24), ring(size) {
        loss=std::pow(.001,delay/(rate*2.42));
        double step=tau*speed/rate;
        wave=std::sin(phase); prior=std::sin(phase-step);
        twice=2*std::cos(step);
    }
    double read(int i) {
        double after=twice*wave-prior;
        prior=wave; wave=after;
        double u=24+wave*5.52;
        int k=int(u),a=(i+k)%size,b=(a+1)%size;
        double raw=ring[a]+(u-k)*(ring[b]-ring[a]);
        low+=.478*(raw-low);
        hp+=.0056*(low-hp);
        return loss*(low-hp);
    }
    void write(int i,double v) { ring[i%size]=v; }
};

void space(Audio& main,Audio& send) {
    Filter low(124,true),top(8900,false);
    for(auto& x:send) x=low.tick(top.tick(x));
    Reflection lines[]={{1831,.32,.37},{2267,.17,1.7},{2711,.59,2.55},{3259,.31,1.2},
                        {3617,.46,2.94},{4111,.29,2.14},{4663,.67,1.89},{5147,.39,.95}};
    for(int i=0;i<length;i++) {
        auto at=[&](int n) { return i<n?Pair{}:send[i-n]; };
        Pair early={.37*at(673).r+.30*at(1003).l-.21*at(1519).r+.15*at(1907).l,
                    .34*at(709).l+.28*at(1217).r+.24*at(1411).l-.17*at(2011).r};
        double v[8];
        for(int k=0;k<8;k++) v[k]=lines[k].read(i);
        Pair late={v[0]-v[2]+v[4]+v[6],v[1]+v[3]-v[5]-v[7]};
        for(int d=1;d<8;d*=2) {
            for(int k=0;k<8;k++) if((k&d)==0) {
                double a=v[k],b=v[k+d];
                v[k]=a+b; v[k+d]=a-b;
            }
        }
        Pair x=at(887)+early*.57;
        for(int k=0;k<8;k++) {
            double feed=(k&1?x.l:x.r)*((k&2)?.50:-.50);
            lines[k].write(i,v[k]*.35355339059327376+feed);
        }
        double beatTime=double(i)/beat;
        double reveal=ramp((beatTime-71.9)/.3)*(1-ramp((beatTime-87.6)/1.1));
        main[i]+=early+late*(.69+.11*reveal);
    }
}

// Preserve the hand transients. Apply the same gain to both channels
// throughout, with a gentle knee above the target and 5 ms of look-ahead.
void master(Audio& main) {
    Filter sub(29,true),presence(1950,true),side(117,true),mid(295,false),
           dehiss(10800,false),body(435,false),rumble(149,true);
    double energy=0;
    for(int i=0;i<length;i++) {
        Pair x=dehiss.tick(sub.tick(main[i]));
        x+=rumble.tick(body.tick(x))*(-.187);
        Pair s=side.tick(x), m=mid.tick(x);
        double centre=.5*(x.l+x.r), width=.59*(s.l-s.r);
        x=Pair{centre+width,centre-width}+presence.tick(x)*.17+m*(-.026);
        x.l*=.974;
        x.r*=1.026;
        // The one-beat rest is an arranged stop. Cut the tail gradually
        // toward the top of the lift. Let the last string die naturally.
        double b=double(i)/beat;
        double space=1-.989*ramp((b-54.81)/.75)*(1-ramp((b-55.95)/.05));
        double env=space*ramp(i/(.004*rate))*ramp((length-i-1)/(.81*rate));
        main[i]=x*env;
        energy+=main[i].power()/length;
    }
    double pre=gain(-18.1)/std::sqrt(energy);
    double level=0,slow=0;
    for(auto& x:main) {
        x=x*pre;
        double power=x.power();
        level+=(power>level?.00123:.000155)*(power-level);
        double target=.235*std::max(0.,db(std::sqrt(level))+14.5);
        slow+=(target>slow?.00184:.000174)*(target-slow);
        x=x*gain(-slow);
    }
    constexpr int lead=rate/200;
    std::deque<int> queue;
    double attenuation=0,worst=0,peak=0;
    for(int i=-lead;i<length;i++) {
        int j=i+lead;
        if (j<length) {
            while(!queue.empty()&&main[queue.back()].peak()<=main[j].peak()) queue.pop_back();
            queue.push_back(j);
        }
        if(i<0) continue;
        double overshoot=std::max(0.,db(main[queue.front()].peak())+1.85);
        attenuation+=(overshoot>attenuation?.046:.00031)*(overshoot-attenuation);
        main[i]=main[i]*gain(-attenuation);
        if(i==queue.front()) queue.pop_front();
        worst=std::max(worst,attenuation);
        peak=std::max(peak,main[i].peak());
    }
    std::cout<<"Master peak "<<db(peak)<<" dBFS, max peak reduction "<<worst<<" dB\n";
}
} // namespace

Audio mix(const Score& music) {
    struct Fader {
        const char* name;
        double volume, lowCut, room;
    };
    static constexpr Fader levels[]={
        {"lyre", .70,80,.33}, {"reed",.55,130,.39}, {"bass",.51,33,.19},
        {"bow",.32,79,.43}, {"soaring",.53,169,.51}, {"vowels",.29,149,.64},
        {"drum",.94,49,.23},{"rim",.68,92,.28},{"earth",1.02,29,.32},
        {"seeds",1.45,1700,.15},{"hands",.92,290,.31},{"pot",.71,229,.25},
        {"bronze",.29,193,.57},{"air",.85,140,.11}
    };
    static_assert(std::size(levels)==Count);
    Audio main(length),send(length);
    std::cout<<std::fixed<<std::setprecision(2)<<"Dry relative levels (dB):\n";
    for(int v=0;v<Count;v++) {
        const auto& part=music.parts[v];
        auto f=levels[v];
        Audio tape=play(part);
        Filter cut(f.lowCut,true);
        double power=0,peak=0;
        for (int i=0;i<length;i++) {
            Pair x=cut.tick(tape[i])*f.volume;
            main[i]+=x;
            send[i]+=x*f.room;
            power+=x.power()/length;
            peak=std::max(peak,x.peak());
        }
        std::cout<<std::setw(8)<<f.name<<"  "<<std::setw(3)<<part.size()
                 <<" notes, RMS "<<db(std::sqrt(power))<<" peak "<<db(peak)<<"\n";
    }
    space(main,send);
    master(main);
    return main;
}

} // namespace crossing
