#include "score.hpp"

namespace crossing {
namespace {

// A time in seconds throughout the instrument models. Events are rendered
// separately, so a release can keep sounding across another player's attack.
struct Spot {
    Audio& out;
    Pair gains;
    int first;

    Spot(Audio& a, double when, double position, double level) : out(a) {
        double theta = (1 + std::clamp(position,-1.,1.))*tau/8;
        gains={std::cos(theta)*level,std::sin(theta)*level};
        first=int(std::round(when*rate));
    }
    void put(int i, double signal) {
        if (unsigned(first+i)<out.size()) out[first+i]+=gains*signal;
    }
};

struct LP {
    double pole, state=0;
    explicit LP(double hz) : pole(1-std::exp(-tau*hz/rate)) {}
    double operator()(double x) { return state+=pole*(x-state); }
};

struct Band {
    LP bottom,top;
    Band(double a,double b): bottom(a),top(b){}
    double operator()(double x) {
        double y=top(x);
        return y-bottom(y);
    }
};

double formant(double x, double hz, double half) {
    return 1/(1+sq((x-hz)/half));
}

// Per-player periodic component built from partials up to 12 kHz. The two
// registers share phase so the spectrum can brighten continuously as bow
// pressure, breath pressure or the opening of a vowel changes.
struct Colours {
    static constexpr int size=2048;
    std::array<double,size+1> calm{}, bright{};

    Colours(Voice voice, double hz, Dice& rng) {
        double body=1+.036*rng.bipolar();
        double point=.123+.045*rng.bipolar();
        double openness=.93+.055*rng.bipolar();
        double energy=0;
        for (int k=1;k<=72 && k*hz<12000;++k) {
            double f=k*hz*body;
            double p=0;
            if (voice==Vowels) {
                // A breathy, open "ah" with a small nasal component.
                p=(.16+2.3*formant(f,710*openness,121)+1.57*formant(f,1140,134)
                     +.87*formant(f,2630,191)+.51*formant(f,3330,221))
                    /std::pow(k,.99);
            } else if (voice==Reed) {
                double bore=1.14-.22*std::cos(k*tau*.5);
                p=bore*(.46+1.13*formant(f,491,245)+1.10*formant(f,1170,316)
                        +.99*formant(f,2070,416)+.38*formant(f,3800,631))
                    /std::pow(k,1.07);
            } else {
                // Harmonic comb set by distance from bridge, filtered by
                // the broad cavity and closely spaced plate resonances.
                double sizeFactor=voice==Bass?1.90:voice==Bow?1.23:1.;
                double cavity=f*sizeFactor;
                double wood=.56+.96*formant(cavity,282,71)+.90*formant(cavity,462,73)
                    +.83*formant(cavity,550,88)+.79*formant(cavity,938,142)
                    +.67*formant(cavity,1330,203)+1.17*formant(cavity,2620,745);
                double bow=.41+.59*std::abs(std::sin(point*k*tau/2));
                p=wood*bow/std::pow(k,.85);
                if (k==1) p*=voice==Bass?2.33:1.12;
                if (k==2 && voice==Bass) p*=1.37;
            }
            p*=(1+.16*rng.bipolar())/(1+sq(f/6460));
            double dark=p*(.25+.75/(1+sq(f/(710+.97*hz))));
            double phase=tau*.22*rng.bipolar();
            energy+=sq(.45*dark+.55*p);
            double w=k*tau/size;
            double a=std::sin(phase),b=std::sin(phase-w),c=2*std::cos(w);
            for (int i=0;i<size;i++) {
                calm[i]+=a*dark;
                bright[i]+=a*p;
                double next=c*a-b;
                b=a; a=next;
            }
        }
        double adjust=1/std::sqrt(energy);
        for (int i=0;i<size;i++) { calm[i]*=adjust; bright[i]*=adjust; }
        calm[size]=calm[0]; bright[size]=bright[0];
    }

    double at(double phase,double drive) const {
        double u=phase*size;
        int j=int(u);
        double a=calm[j]+drive*(bright[j]-calm[j]);
        double b=calm[j+1]+drive*(bright[j+1]-calm[j+1]);
        return a+(b-a)*(u-j);
    }
};

void sustain(Audio& out,const Entry& e,Dice& rng) {
    bool reed=e.voice==Reed, bass=e.voice==Bass, voice=e.voice==Vowels;
    int count=reed?1:bass?2:e.voice==Bow?4:voice?8:7;
    double panWidth=reed?.025:bass?.08:voice?.58:.42;
    double dur=e.duration*quarter;
    bool accent=e.start==72 || e.start==56;
    for(int k=0;k<count;k++) {
        double cents=(voice?12:bass?3:reed?3:8)*rng.bipolar();
        double hz=pitch(e.key+cents*.01);
        double seat=e.seat+panWidth*(count==1?0.:(k*2./(count-1)-1));
        double late=(accent?.009:reed?.005:voice?.031:.018)*rng.bipolar();
        double when=e.start*quarter+(accent?std::abs(late):late);
        double level=e.intensity*(.99+.08*rng.bipolar())/std::sqrt(count);
        Spot place(out,when,seat,level);
        Colours tone(e.voice,hz,rng);
        Band fuzz(reed?990:voice?1100:2020,reed?7400:voice?6200:9650);
        Band body(.74*hz,1.98*hz);
        LP drift(5.8),pressure(14.2);
        double phase=.5+.49*rng.bipolar();
        double vibrato=4.98+.56*rng.bipolar()+(reed?.39:0);
        double depth=(reed?14:voice?23:bass?4:16)*(1+.30*rng.bipolar());
        double color=.63*e.intensity+(bass?.02:.08)+.093*rng.bipolar();
        double offset=tau*rng.bipolar(), shift=tau*rng.bipolar();
        double move=e.bend+(reed?7.:11.)*rng.bipolar();
        double attack=std::min(.41*dur,(accent?.057:reed?.033:voice?.31:bass?.15:.128)
                                *(1+.23*rng.bipolar()));
        double release=std::min(.3*dur,(reed?.048:voice?.21:.13)*(1+.23*rng.bipolar()));
        double length=dur+release;
        int frames=int(length*rate);
        for (int i=0;i<frames;i++) {
            double t=double(i)/rate, pos=t/length;
            double wind=rng.bipolar();
            double bow=pressure(rng.bipolar());
            double touch=ramp(t/attack), off=ramp((length-t)/(release*1.40));
            double vibr=std::sin(vibrato*tau*t+offset+.26*std::sin(t*6.2+shift));
            double change=depth*vibr*ramp(t/.24) + 183*drift(rng.bipolar())
                +move*sq(1-ramp(t/(reed?.063:.128)))-(reed?13:5)*(1-off);
            double shimmer=.056*std::sin(t*6.9+shift)+.023*vibr+1.23*bow;
            double effort=1+e.shape*(2*pos-1)+shimmer;
            double drive=std::clamp(color*(.31+.69*touch*off)*effort,0.,1.);
            double noise=fuzz(wind)*(reed?.166:voice?.030:.053)*(1+2*sq(1-touch));
            noise+=body(wind)*(reed?.35:voice?.09:.21);
            double sound=tone.at(phase,drive);
            phase+=(hz/rate)*(1+change*.000577623);
            if (phase>=1.) phase-=1.;
            place.put(i,off*effort*(touch*sound+ramp(4*t/attack)*noise));
        }
    }
}

// Decaying modes. Each partial can shed pitch at the instant of release.
// This is especially audible on the drum skin and on low, hard plucks.
struct Mode {
    double x,y,c,s,bend;
    Mode(double hz, double amplitude, double decay, double phase=0, double slack=0)
        : x(amplitude*std::sin(phase)),y(amplitude*std::cos(phase)) {
        double w=tau*hz/rate, damping=std::exp(-1./(rate*decay));
        c=damping*std::cos(w); s=damping*std::sin(w);
        bend=w*slack;
    }
    double step(double tension) {
        double value=x, delta=bend*tension;
        // Small extra angle, Taylor to second order.
        double a=x*c+y*s, b=y*c-x*s;
        x=a*(1-.5*delta*delta)+b*delta;
        y=b*(1-.5*delta*delta)-a*delta;
        return value;
    }
};

void pluck(Audio& out,const Entry& e,Dice& rng) {
    double hz=pitch(e.key+.029*rng.bipolar());
    double position=.185+.039*rng.bipolar();
    double time=e.start*quarter+(e.start==72||e.start==0?0:.0045*rng.bipolar());
    Spot place(out,time,e.seat,e.intensity);
    std::vector<Mode> modes;
    double full=0;
    for (int k=1;k<=36 && k*hz<12200;k++) {
        double f=k*hz*std::sqrt(1+.000040*k*k);
        double body=.68+.65*formant(f,228,87)+.71*formant(f,391,104)+
                    .43*formant(f,757,121)+.72*formant(f,1791,447)+.56*formant(f,2960,517);
        double power=body*std::sin(k*position*tau*.5)/std::pow(k,1.23);
        power*=1/(1+sq(f/(1850+3350*e.intensity)));
        double rt=1./(.97+.0019*f+.34*k);
        double phase=.24*rng.bipolar()+.41*k;
        modes.emplace_back(f,power,rt,phase,.004);
        if(k<=7) modes.emplace_back(f*1.00281,.24*power,1.21*rt,phase+.70,.002);
        full+=sq(power);
    }
    double scale=1/std::sqrt(full), end=e.duration*quarter+.135;
    double tense=1, relax=std::exp(-1./(rate*.036)), transient=1;
    Band finger(1300,8800), nail(433,1020);
    for (int i=0;i<int(end*rate);i++) {
        double t=double(i)/rate, a=0;
        for (auto& m:modes) a+=m.step(tense);
        double hit=rng.bipolar();
        double hiss=transient*(.43*finger(hit)+1.38*nail(hit));
        double lift=ramp(t/.0016)*ramp((end-t)/.147);
        place.put(i,lift*(scale*a+hiss));
        tense*=relax;
        transient*=.99784;
    }
}

void strike(Audio& out,const Entry& e,Dice& rng) {
    bool deep=e.voice==Earth, edge=e.voice==Edge, pot=e.voice==Pot,
         metal=e.voice==Bronze;
    double hz=pitch(e.key+((pot||metal)?.03:.54)*rng.bipolar());
    Spot place(out,e.start*quarter,e.seat,e.intensity);
    std::vector<Mode> modes;
    if (pot) {
        modes.emplace_back(hz,.86,.136*e.shape);
        modes.emplace_back(hz*1.746,.35,.077*e.shape,.6);
        modes.emplace_back(hz*2.58,.33,.064*e.shape,-.66);
        modes.emplace_back(hz*4.39,.25,.053*e.shape,.9);
        modes.emplace_back(hz*6.05,.16,.039*e.shape,-.31);
        modes.emplace_back(hz*7.91,.12,.025*e.shape,.1);
    } else if (metal) {
        constexpr double ratios[]={1.,1.998,2.706,4.19,5.39,7.18,9.11,11.97,15.83,20.97};
        for (double f:ratios) {
            double a=std::pow(f,-.86);
            double decay=1.33/(1+.29*f);
            modes.emplace_back(f*hz,a,decay,.35*rng.bipolar());
            modes.emplace_back(f*hz*1.0039,.68*a,.75*decay,.51*rng.bipolar());
        }
    } else {
        double d=(deep?.327:edge?.079:.175)*(1+.095*rng.bipolar());
        constexpr double ratios[]={1,1.588,2.128,2.303,2.653,2.918,3.29,3.71,4.6,5.08,7.04};
        constexpr double middle[]={1,.34,.18,.32,.103,.132,.127,.056,.071,.056,.049};
        constexpr double rim[]={.55,.71,.57,.21,.33,.27,.13,.09,.09,.079,.082};
        for (int i=0;i<11;i++) {
            double f=ratios[i];
            double a=(edge?rim[i]:middle[i])*(1+.15*rng.bipolar());
            modes.emplace_back(f*hz,a,d/std::pow(f,.79),rng.bipolar(),.42/std::sqrt(f));
        }
        if (deep) {
            modes.emplace_back(hz*.996,.44,d*1.18,1.30,.22);
            modes.emplace_back(hz*2.004,.35,d*.98,.69,.14);
        }
    }
    double end=metal?quarter*e.duration:pot?.88:deep?2.58:edge?.55:1.13;
    double bend=1, relax=std::exp(-1./(rate*(deep?.046:edge?.009:.019)));
    Band skin(edge?800:136,edge?8500:deep?2100:5310);
    Band thump(93,deep?391:964);
    double sharp=1, decay=std::exp(-1./(rate*(metal?.031:pot?.005:deep?.041:.015)));
    for (int i=0;i<int(end*rate);i++) {
        double t=double(i)/rate, a=0;
        for (auto& m:modes) a+=m.step(bend);
        double hit=rng.bipolar();
        double timbre=(edge?1.19:metal?.31:.54)*skin(hit)+(pot?.67:metal?.09:1.61)*thump(hit);
        double env=ramp(t/(metal?.004:pot?.00076:.0017))*ramp((end-t)/(metal?.45:.05));
        place.put(i,env*(a+sharp*timbre));
        bend*=relax; sharp*=decay;
    }
}

void texture(Audio& out,const Entry& e,Dice& rng) {
    bool air=e.voice==Air, seeds=e.voice==Seeds;
    Spot place(out,e.start*quarter,e.seat,e.intensity);
    Band soft(air?125:seeds?5800:1190,air?750:seeds?13400:6770);
    Band hard(air?1240:seeds?3130:610,air?5130:seeds?11640:2130);
    LP scatter(air?2870:8190);
    LP gust(.92);
    double duration=e.duration*quarter;
    double spurts=0;
    for(int i=0;i<int(duration*rate);i++) {
        double t=double(i)/rate,x=t/duration;
        double n=rng.bipolar(), a=soft(n), b=hard(n);
        if (air) {
            double u=x+e.shape*(x*x-x);
            double wave=std::sin(tau*.5*u)*(1+.151*std::sin(4*t)+20*gust(n));
            place.put(i,sq(wave)*scatter(a+.17*b));
        } else if (seeds) {
            if(rng.bipolar()>.973) spurts+=.71+.31*rng.bipolar();
            spurts*=.963;
            place.put(i,ramp(t/.045)*sq(1-x)*spurts*(a+.49*b));
        } else {
            if(i==0||i==166||i==449||i==819||i==1192)
                spurts+=(1+.28*rng.bipolar())*std::exp(-t/.022);
            spurts*=.9971;
            place.put(i,ramp(t/.0005)*ramp((1-x)*3)*spurts*(a+.87*b));
        }
    }
}
} // namespace

Audio play(const Part& music) {
    Audio out(length);
    unsigned index=0;
    for(const auto& entry:music) {
        Dice rng{0xbca711u+uint32_t(entry.voice)*0x7fae11u+(++index)*0x2393bb21u};
        switch(entry.voice) {
            case Bass: case Bow: case Soaring: case Reed: case Vowels:
                sustain(out,entry,rng); break;
            case Lyre: pluck(out,entry,rng); break;
            case Drum: case Edge: case Earth: case Pot: case Bronze:
                strike(out,entry,rng); break;
            default: texture(out,entry,rng);
        }
    }
    return out;
}

} // namespace crossing
