#include "score.hpp"

#include <initializer_list>

namespace crossing {
namespace {

constexpr int F1=29, G1=31, A1=33, Bb1=34,
    C2=36, D2=38, E2=40, F2=41, G2=43, A2=45, Bb2=46, B2=47,
    C3=48, D3=50, E3=52, F3=53, G3=55, A3=57, Bb3=58, B3=59,
    C4=60, D4=62, E4=64, F4=65, G4=67, A4=69, Bb4=70, B4=71,
    C5=72, D5=74, E5=76, F5=77, G5=79, A5=81;

struct Note { double on, key, beats, level, shape=0, scoop=0; };

struct Players : Score {
    void line(Voice v, double seat, std::initializer_list<Note> notes) {
        for (auto n:notes)
            add({v,n.on,n.key,n.beats,n.level,seat,n.shape,n.scoop});
    }

    // The right hand at the waterline and the unison melody in the wide
    // reverse use exactly the same five intervals. Lean into the high F.
    void sail(double on, Voice v, double seat, double level, int transpose=0) {
        constexpr Note call[]={
            {0,A4,.49,.84,0,-21}, {.51,D5,.96,.96,.10,-40},
            {1.52,E5,.46,.69,.04,-17}, {1.985,F5,1.47,1,.13,-24},
            {3.52,E5,.46,.70,-.04,16}, {4,D5,1.40,.91,-.20,24}};
        for (auto n:call) {
            double len=n.beats;
            if (v==Lyre) len+=.29;
            add({v,on+n.on,n.key+transpose,len,n.level*level,seat,n.shape,n.scoop});
        }
    }

    void ripple(double on, double seat, double level, std::initializer_list<int> notes,
                double step=.5, double ring=1.22) {
        constexpr double weight[]={1,.66,.80,.95,.63,.73,.94,.65};
        Dice hand{1u+uint32_t(on*421)};
        int i=0;
        // A softer, inward-facing accompanist when another part leads.
        if(on>=32 && on<88) level*=.80;
        if(seat<0) seat*=.54;
        for (int key:notes) {
            if (key) add({Lyre,on+i*step+(i?.014*hand.bipolar():0),double(key),
                          ring,level*weight[i%8],seat+.035*hand.bipolar()});
            ++i;
        }
    }

    void beatSkin(double on, double level, double seat, bool rim=false) {
        add({rim?Edge:Drum,on,rim?50.:38.,1,level,seat});
    }

    void deep(double on, int key, double level) {
        add({Earth,on,double(key),2.4,level,0});
    }

    // Three footfalls, moving between the centre of the skin and the edge.
    // Others join the dance in the theatre. The weak strokes belong to
    // the left hand, slightly late. Every second bar turns around.
    void dance(int bar, double level, bool group) {
        const double on=(bar-1)*4;
        Dice time{uint32_t(5311*bar)};
        beatSkin(on,level,-.26);
        beatSkin(on+.78,.20*level,.21,true);
        beatSkin(on+1.024,.27*level,.32,true);
        beatSkin(on+1.50,.83*level,-.16,bar%2==0);
        beatSkin(on+2.02,.33*level,.30,true);
        beatSkin(on+2.52,.48*level,.16,true);
        beatSkin(on+3,.90*level,-.18,true);
        if (bar%2==0) {
            beatSkin(on+3.49,.43*level,.30,true);
            beatSkin(on+3.76,.38*level,.07);
        } else beatSkin(on+3.53,.27*level,.21);
        for (int i=0;i<8;i++) {
            double w=(i==0||i==3||i==6)?.92:(i%2?.71:.43);
            add({Seeds,on+i*.5+.021+.023*time.bipolar(),0,.21,level*w,.51});
        }
        if (group) {
            for (double at:{1.5,3.}) {
                add({Hands,on+at+.010,0,.3,.76*level,-.45});
                add({Hands,on+at+.041,0,.3,.70*level,.66});
            }
            deep(on+1./60,D2,.55*level);
        }
    }

    void landfall() {
        // The first sound is the string. The drone grows underneath it.
        ripple(0,-.35,.61,{D3,A3,D4},.066,4.6);
        sail(0,Lyre,.12,1.02);
        line(Bass,0,{{.1,D2,10.7,.57,.33}});
        line(Bow,-.32,{{.7,A2,7.6,.40,.34},{5,D4,6.65,.27,.32}});
        line(Bow,.4,{{2,F3,2.12,.26,.21},{4,G3,3.6,.33,-.18},{8,F3,3.9,.36,.22}});
        line(Lyre,.11,{{5.56,A4,.94,.66},{6.62,G4,.61,.53},{7.12,A4,1.65,.59}});
        ripple(4,-.42,.59,{G3,D4,B3,0,A3,0,D4},.5,2.14);
        ripple(8,-.38,.60,{D3,A3,F4,0,A3,D4,0,A4});
        line(Reed,-.07,{{6.80,A3,1.08,.50,.14,-25},{7.9,D4,1.54,.78,.17,-46},
            {9.46,E4,.48,.62,0,-17},{9.95,F4,.99,.81,.17,-16},
            {10.97,E4,.46,.64,-.08,20},{11.45,D4,1.29,.70,-.32,20}});
    }

    void quay() {
        deep(12,D2,.64);
        line(Bass,0,{{12,D2,3.72,.63,-.34},{16,C2,3.75,.60,-.27},
                     {20,A2,2.45,.47,-.44},{28,G2,1.8,.49,.14},{30,A2,1.95,.6,.23}});
        line(Bow,.21,{{12,A3,2.46,.39,-.23},{15.48,G3,3.52,.43,.20},
                      {19.1,A3,4.8,.32,-.43},{27.3,D3,4.41,.42,.35}});
        ripple(12,-.33,.80,{D3,0,A3,D4,0,A4,F4,A3});
        ripple(16,-.34,.76,{C3,G3,D4,E4,G3,A4,G4,E4});
        beatSkin(12,.80,-.29);
        beatSkin(13.53,.47,.01);
        beatSkin(15,.63,.20,true);
        beatSkin(15.76,.22,.25,true);
        beatSkin(16,.80,-.25);
        beatSkin(17.47,.72,-.27);
        beatSkin(18.52,.32,.14,true);
        beatSkin(19,.65,.22,true);

        // The same little rising figure on either side of the clay match.
        // The first resonates, the other is almost dry.
        for (int on:{20,24}) {
            const bool far=on==20;
            const double seat=far?.36:-.20;
            add({Pot,double(on),D4,.48,far?.74:.81,seat,far?1.35:.61});
            add({Pot,on+1.51,A4,.3,far?.54:.63,seat-.1,far?1.20:.78});
            add({Pot,on+1.82,D5,.3,.29,seat+.14,.72});
            ripple(on+.06,far?-.33:.26,.75,{A3,D4,E4,F4},.5,1.05);
        }
        line(Lyre,-.15,{{22.27,E4,.69,.6},{23.05,C4,.69,.55},
             {26.32,E4,.65,.59},{27.11,D4,1.55,.77}});
        ripple(28,-.36,.71,{G3,D4,G4,B4,A3,E4,A4,G4},.50,.89);
        line(Reed,.05,{{27.46,A3,.46,.51,0,-18},{28,G3,1.18,.65,.15,26},
            {29.25,B3,.75,.61,0,-23},{30,A3,1.41,.71,.19,19},
            {31.52,C4,.42,.74,.04,-37}});
        beatSkin(28,.50,-.14);
        beatSkin(29.53,.46,.22,true);
        beatSkin(31,.63,.09,true);
        for (int i=0;i<4;i++) add({Seeds,30.03+i*.49,0,.22,.39+.10*i,.51});
    }

    void square() {
        for (int i=9;i<=13;i++) dance(i,(i==13?.86:.79+.061*(i-9)),i>=11);
        line(Bass,0,{{32,D2,3.8,.75,-.25},{36,C2,1.87,.63,-.20},
            {38,B2,1.92,.63,.12},{40,D2,3.89,.77,-.20},{44,C2,1.89,.71,-.19},
            {46,B2,1.88,.75,.09},{48,Bb2,1.9,.85,.18},
            {50,C2,1.86,.87,.18},{52,D2,2.44,.90,-.41}});
        for (int on:{32,40}) {
            ripple(on,-.42,.78,{D3,A3,A4,F4,D4,A3,D4,on==40?A4:E4},.5,.88);
            ripple(on+4,-.39,.81,{C3,G3,D4,E4,B2,G3,D4,G4},.5,.91);
            ripple(on+1.5,.41,.48,{A3,D4,A4},.054,1.41);
            ripple(on+5.5,.38,.5,{G3,C4,G4},.061,1.38);
        }

        // The reed plays the sail figure with a grace note and a different
        // ending. A quieter answering pipe first enters on the left.
        line(Reed,.13,{{32,D4,1.14,.86,.12,-35},{33.25,E4,.25,.62},{33.49,F4,.81,.86,0,-23},
            {34.36,E4,.13,.52},{34.5,D4,.45,.71},{35,A3,.84,.68,-.18,27},
            {36,C4,.69,.77,.04,-18},{36.75,D4,.22,.56},{37,E4,.51,.72},
            {37.52,G4,.68,.88,.06,-29},{38.28,F4,.21,.58},{38.5,E4,.42,.69},
            {39,D4,.53,.65,-.13,18},{39.59,C4,.23,.54}});
        line(Reed,-.36,{{33.53,A3,1.37,.32,.12,-20},{36.03,G3,1.91,.31,.16,-20},
            {38.11,B3,1.31,.30,-.12,-25},{40,D4,1.41,.32,.13,-17},
            {42.51,A3,1.35,.41,.12,-15},{44.04,C4,1.42,.36,-.15,-17},
            {46,G3,1.65,.38,.13,-13}});
        line(Reed,.15,{{40,A3,.51,.79,0,-12},{40.53,D4,.89,.88,.14,-34},
            {41.41,E4,.13,.63},{41.56,F4,.83,.94,.14,-15},
            {42.46,A4,.42,.90,.04,-28},{42.96,G4,.47,.82},{43.44,F4,.39,.68},
            {43.88,D4,.12,.51},{44,E4,1.02,.85,.1,24},{45,D4,.44,.65},
            {45.50,C4,.68,.76,0,12},{46.22,B3,.25,.56},
            {46.5,D4,.39,.76},{47,G4,.74,.86,.12,-33}});
        for (double on:{40.,44.}) {
            for (double step:{0.,1.5,3.})
                add({Bow,on+step,double(on==40?D3:step<2?C3:B2),.61,.57,.26,-.47});
        }
        ripple(48,-.38,.77,{Bb2,F3,D4,F4,C3,G3,E4,G4},.50,1.08);
        ripple(52,-.35,.85,{D3,A3,D4,A4,D5},.50,.57);
        line(Bow,-.31,{{48,F3,2,.58,.22},{50,G3,1.94,.57,.25},{52,A3,2.32,.66,-.31}});
        line(Bow,.25,{{48,D4,4,.49,.21},{52,F4,2.35,.51,-.18}});
        line(Reed,.07,{{48,F4,.98,.88,.02,-14},{49,D4,.46,.68,0,22},
            {49.5,F4,.49,.75},{50,G4,1.47,.90,.10,-24},
            {51.49,E4,.43,.67},{52,A4,1.38,.93,-.09,-44},
            {53.5,F4,.46,.80},{54,D4,.40,.74,-.24,28}});
        deep(52,D2,.75);
        beatSkin(52,1,-.2);
        beatSkin(53.5,.82,.18,true);
        beatSkin(54,.94,-.10);
        add({Hands,54.022,0,.35,.66,.25});
    }

    void lift() {
        // B natural becomes B flat. Open up the intervals, then let the
        // voices sustain the suspension as the camera approaches the bowl.
        deep(56,Bb1,.95);
        deep(60,G1,.73);
        deep(64,A1,.87);
        line(Bass,0,{{56,Bb1,3.96,.95,.18},{60,G1,3.92,.92,.27},
            {64,A1,1.98,.94,.08},{66,Bb1,1.94,.98,.15},{68,C2,2.93,.95,-.26}});
        line(Bow,-.43,{{56,Bb2,3.97,.67,.27},{60,G2,3.98,.72,.23},
            {64,A2,1.9,.64},{66,Bb2,1.95,.72},{68,C3,2.50,.62,-.31}});
        line(Bow,.39,{{56,F3,3.94,.66,.19},{60,D3,1.97,.64,.16},{62,E3,1.98,.66,.19},
            {64,F3,3.91,.77,.17},{68,G3,3.63,.70,-.31}});
        line(Vowels,.02,{{56.05,D3,5.84,.42,.49},{62,C3,3.93,.57,.21},
            {66,D3,1.96,.62},{68,E3,3.89,.63,-.16}});
        line(Vowels,-.29,{{58,F4,1.96,.39,.29},{60,D4,3.98,.57,.32},
            {64,C4,3.96,.57,.20},{68,D4,3.78,.53,-.16}});
        line(Soaring,.14,{{56,D4,1.49,.67,.16,-20},{57.51,F4,1.47,.71,.15,-17},
            {59,A4,.96,.74,.16,-28},{60,G4,1.54,.81,.16,16},
            {61.51,D5,2.36,.88,.19,-27},{64,C5,1.5,.91,.12,19},
            {65.5,A4,.5,.78},{66,Bb4,.96,.84,.14,-24},{67,D5,.94,.86,.17,-27},
            {68,C5,1.94,.91,-.22,23},{70,G4,1.92,.54,.39,-22}});
        for (int on:{56,60,64,66,68}) {
            int root=on==60?G2:on==64?A2:on==68?C3:Bb2;
            int top=on==60?D4:on==64?F4:on==68?G4:F4;
            ripple(on,-.43,.75,{root,top-12,top,top+7},.24,.96);
            if (on<68) {
                beatSkin(on+1.50,.65,-.25);
                if(on<64) beatSkin(on+3,.69,.13,true);
            }
        }
        // Bronze hangs in the space left by the lower strings.
        add({Bronze,70,G4,4.1,.69,.30});
        add({Bronze,70.13,C5,3.1,.33,-.39});
        line(Lyre,-.12,{{70.55,D5,.91,.58},{71.39,E5,.51,.67}});
    }

    void lastSun() {
        // The bass takes F–E away to B flat. Suspensions in the upper
        // parts resolve independently on the way back to D.
        line(Bass,0,{{72,F1,3.94,1.12,.08},{76,E2,3.93,1.00,.07},
            {80,Bb1,3.94,1.08,.15},{84,C2,3.87,.96,-.33}});
        line(Bow,.38,{{72,F2,3.94,.99,.16},{76,C3,3.99,.93,.15},
            {80,Bb2,3.95,.98,.12},{84,G2,3.76,.83,-.35}});
        line(Bow,-.43,{{72,C3,3.90,.75,.19},{76,G3,3.94,.82,.09},
            {80,F3,3.96,.92,.18},{84,E3,3.88,.79,-.33}});
        line(Bow,.04,{{72,F3,1.55,.68,.14},{73.53,A3,2.36,.72,.15},
            {76,G3,1.87,.66},{78,E3,1.96,.75,.12},
            {80,D3,3.88,.80,.21},{84,C3,3.68,.74,-.29}});
        line(Vowels,-.12,{{72,A3,3.96,.74,.29},{76,G3,3.96,.72,.23},
            {80,Bb3,3.98,.73,.17},{84,G3,3.75,.62,-.39}});
        line(Vowels,.27,{{72,C4,3.95,.67,.28},{76,E4,3.95,.70,.15},
            {80,F4,3.91,.77,.18},{84,D4,1.93,.60,.17},{86,C4,1.89,.54,-.39}});
        sail(72,Soaring,-.13,1.10);
        sail(72,Reed,.12,.73,-12);
        sail(72,Lyre,.31,.81);
        line(Soaring,-.14,{{77.46,C5,.51,.75,0,14},{78,E5,.98,.97,.16,-26},
            {79,G5,.95,1.03,.13,-22},{80,F5,.96,1.08,.13,19},
            {81,D5,.49,.88},{81.5,A5,1.46,1.06,.19,-32},
            {83,G5,.44,.91,0,18},{83.5,F5,.49,.86},
            {84,D5,1.49,.99,-.13,23},{85.52,E5,.89,.89,-.17,-19},
            {86.5,C5,1.34,.81,-.43,26}});
        line(Reed,.10,{{77.49,C4,.43,.53},{78,E4,1.02,.67,.11,-31},
            {79,G4,.97,.75,.14,-21},{80,F4,.87,.71,.10,24},
            {81,D4,.47,.58},{81.5,A4,1.44,.83,.12,-31},{83,G4,.47,.61},
            {83.5,F4,.47,.58},{84,D4,1.49,.70,-.13,20},
            {85.52,E4,.85,.60,-.10,-21},{86.52,C4,1.22,.56,-.31,22}});
        ripple(72,-.43,.97,{F3,C4,A4,C5,F4,C4,A4,C5});
        ripple(76,-.42,.96,{E3,G3,E4,C5,G3,C4,E4,G4});
        ripple(80,-.41,1.01,{Bb2,F3,D4,F4,D4,F4,A4,D5});
        ripple(84,-.42,.83,{C3,G3,C4,G4,E4,C4,G3});
        for(int on:{72,76,80,84}) {
            double k=on==72?1.1:on==84?.84:1.;
            deep(on,on==72?F1:on==80?Bb1:C2,k);
            beatSkin(on,k,-.25);
            beatSkin(on+1.51,.77*k,-.12);
            beatSkin(on+2.54,.56*k,.20,true);
            beatSkin(on+3,.89*k,-.18,on!=80);
            if (on!=84) {
                add({Hands,on+3.04,0,.27,.61,.53});
                add({Seeds,on+.55,0,.22,.65,.46});
                beatSkin(on+3.74,.36,.36,true);
            }
        }
        add({Bronze,72,F4,5,.76,-.53});
        add({Bronze,80,D5,3,.39,.50});
    }

    void dusk() {
        line(Bass,0,{{88,D2,6.6,.64,-.54}});
        line(Bow,-.24,{{88,A2,6.14,.45,-.48}});
        line(Bow,.34,{{88,F3,3.86,.48,-.38},{92,D3,3.85,.30,-.49}});
        line(Reed,.09,{{88,D4,2.34,.68,-.32,-22},{90.58,A3,1.34,.47,-.34,26}});
        ripple(88,-.33,.65,{D3,A3,F4},.098,3.6);
        line(Lyre,-.15,{{89.56,E4,.72,.41},{90.56,D4,1.72,.49}});
        sail(92,Lyre,.07,.75,-12);
        ripple(92,-.41,.41,{D3,A2},.083,4.1);
        ripple(96,-.40,.49,{D3,A3,D5},.079,4.4);
    }

    void wind() {
        // Onshore, then between the columns. The final two strokes are
        // almost below hearing by the time the camera stops.
        line(Air,-.77,{{0,0,10,.68},{15.1,0,3.5,.44},{46.8,0,7.96,.55},
            {56,0,5,.51,.7},{68.5,0,4.6,.79,.8},{76.5,0,7.6,.61},
            {87,0,6,.58},{92.4,0,5.56,.49}});
        line(Air,.77,{{.3,0,6.8,.71},{7.1,0,5,.39},{15.46,0,3.47,.37},
            {47.27,0,7.33,.42},{56.48,0,5,.55,.7},{69.6,0,4,.83,.8},
            {76.2,0,6.3,.52},{87.8,0,5.4,.65},{93.06,0,4.68,.48}});
    }
};
} // namespace

Score compose() {
    Players ensemble;
    ensemble.landfall();
    ensemble.quay();
    ensemble.square();
    ensemble.lift();
    ensemble.lastSun();
    ensemble.dusk();
    ensemble.wind();
    return ensemble;
}

} // namespace crossing
