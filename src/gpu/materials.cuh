#pragma once

#include "trace.cuh"
#include "../terrain.hpp"

namespace polis::gpu {

// Linear albedo, perceptual roughness, metallic fraction, and fraction of
// diffuse energy transmitted through a thin surface. All lengths in metres.
struct Material {
    V3 color;
    float rough=.8f, metal=0, transmit=0;
};
DEV Material palette(Mat m) {
    switch(m) {
        case SOIL:       return {{.34f,.246f,.151f},.91f};
        case SAND:       return {{.65f,.537f,.359f},.90f};
        case SCRUB:      return {{.188f,.162f,.074f},.94f};
        case LIMESTONE:  return {{.59f,.493f,.376f},.76f};
        case CRAG:       return {{.338f,.291f,.226f},.89f};
        case WET_ROCK:   return {{.124f,.115f,.093f},.27f};
        case MARBLE:     return {{.823f,.769f,.677f},.42f};
        case PLASTER:    return {{.795f,.738f,.642f},.82f};
        case OCHRE:      return {{.635f,.354f,.122f},.79f};
        case MUD_BRICK:  return {{.411f,.241f,.132f},.89f};
        case TERRACOTTA: return {{.485f,.174f,.079f},.72f};
        case CERAMIC:    return {{.568f,.249f,.126f},.46f};
        case DRY_CLAY:   return {{.795f,.738f,.642f},.82f};
        case WOOD:       return {{.293f,.157f,.071f},.67f};
        case DARK_WOOD:  return {{.128f,.066f,.036f},.62f};
        case BARK:       return {{.157f,.105f,.065f},.91f};
        case BRONZE:     return {{.538f,.315f,.138f},.32f,.91f};
        case IRON:       return {{.179f,.154f,.127f},.47f,.87f};
        case GOLD:       return {{.941f,.649f,.242f},.24f,.99f};
        case RED_PAINT:  return {{.491f,.067f,.036f},.59f};
        case BLUE_PAINT: return {{.031f,.092f,.215f},.57f};
        case PIGMENT:    return {V3(.91f),.62f};
        case SKIN:       return {{.477f,.241f,.135f},.55f,.0f,.035f};
        case HAIR:       return {{.057f,.031f,.018f},.6f};
        case FUR:        return {{.53f,.458f,.353f},.86f,.0f,.071f};
        case LEATHER:    return {{.259f,.118f,.059f},.57f};
        case FABRIC:     return {{.839f,.794f,.701f},.9f,.0f,.095f};
        case ROPE:       return {{.438f,.283f,.151f},.93f};
        case SAIL:       return {{.834f,.71f,.514f},.91f,.0f,.26f};
        case LEAF:       return {{.165f,.208f,.074f},.63f,.0f,.27f};
        case GRASS:      return {{.341f,.293f,.099f},.76f,.0f,.3f};
        case FLAT:       return {V3(1),.89f};
        default:         return {V3(.53f),.77f};
    }
}

DEV V3 perturb(V3 n,V3 g,V3 ng) {
    V3 perturbed=normalize(n-(g-n*dot(g,n)));
    return dot(ng,perturbed)>.11f?perturbed:n;
}

// Oblique solid-noise lattices avoid axis-aligned squares on flat ground
// and walls. The reflection is its own transpose for transforming slopes.
DEV V3 skew(V3 p) { return p-V3((p.x+p.y+p.z)*(2.f/3.f)); }
DEV Noise field(V3 p,float frequency,float pixel) {
    float pass=smoothStep(1.05f,.16f,pixel*frequency);
    if(pass<=0) return {.5f,{}};
    Noise a=noiseGrad(skew(p)*frequency+V3(2.84f,7.15f,-.59f));
    return {.5f+(a.value-.5f)*pass,skew(a.grad)*pass};
}

// Small stones pressed into the dusty top layer. Let their denser,
// dark collars and worn pale crowns vanish together at a distance.
DEV V3 gravel(Material& m,V3 p,float pixel,float density) {
    if(pixel>.16f) return {};
    Noise a=field(p,8.9f,pixel);
    Noise b=field(p+V3(.007f*a.value),54.f,pixel);
    Noise c=field(p,138.f,pixel);
    float hump=b.value+.23f*(a.value-.5f)+.42f*(c.value-.5f);
    float rim=smoothStep(.72f,.82f,hump)*density;
    float stone=smoothStep(.80f,.88f,hump)*density;
    float powder=(c.value-.5f)*.75f+(b.value-.5f)*.52f+(a.value-.5f)*.32f;
    m.color*=1+powder-.32f*rim;
    m.color=mix(m.color,V3(.264f,.194f,.123f)*(1+powder),stone*.58f);
    return a.grad*.21f+b.grad*(.31f+.83f*rim*(1-stone))+c.grad*.33f;
}

DEV V3 earth(Material& m,const Surface& h,float pixel,bool detail) {
    V3 p=h.p;
    if(h.mat==SAND && p.y<-.13f) {
        // Refracted floor rays skip the normal-detail pass. Keep the
        // sand channels and colonies of darker growth in their albedo.
        float inlet=fractal(p*.073f,3)-.5f;
        Noise bed=field(p+V3(4,-.41f,-2.51f)*inlet,.58f,pixel);
        float channel=bed.value-.5f;
        Noise turf=field(p+V3(.053f*channel),2.18f,pixel);
        float weeds=smoothStep(.034f,.166f,inlet+.46f*channel+.239f*(turf.value-.5f));
        float rib=dot(p,V3(1.27f,.28f,4.08f))+2*inlet+.76f*channel;
        float ripple=sinf(TAU*rib)*smoothStep(.139f,.032f,pixel);
        float fade=smoothStep(-.13f,-.61f,p.y);
        V3 tint=mix(V3(.91f,.942f,.862f),V3(.155f,.278f,.201f),weeds);
        tint*=1+.24f*channel+.36f*(turf.value-.5f)+.127f*ripple;
        m.color*=mix(V3(1),tint,fade);
    }
    Noise sweep=field(p,.38f,pixel);
    float drift=sweep.value-.5f;
    m.color*=1+drift*.25f;
    if(!detail) return {};
    V3 q=p+V3(.31f,-.09f,.45f)*drift;
    Noise patch=field(q,1.77f,pixel);
    float bed=patch.value-.5f;
    Noise crust=field(p+V3(.034f*bed),5.04f,pixel);
    float dry=smoothStep(-.4f,.19f,drift+.81f*bed+.4f*(crust.value-.5f));
    m.color*=mix(V3(.885f,.826f,.779f),V3(1.027f,1.046f,1.052f),dry);
    m.color*=1+.17f*(crust.value-.5f);
    m.rough+=.065f*(dry-1);
    float compact=h.mat==SAND?.47f:.65f;
    V3 grit=gravel(m,p,pixel,.53f+.41f*(1-dry));
    return sweep.grad*.043f+patch.grad*.079f+crust.grad*.134f+grit*compact;
}

// A common bedded parent stone for the outcrop, rough quarry faces,
// exposed wet footings and dressed blocks. Finer translucent veins and
// less micro-relief for marble. All layers follow the same dip.
DEV V3 masonry(Material& m,const Surface& h,float pixel,bool detail) {
    bool wet=h.mat==WET_ROCK;
    bool ledge=h.mat==CRAG || wet;
    bool marble=h.mat==MARBLE;
    V3 p=h.p;
    float base=ledge?.39f:1.47f;
    Noise mass=field(p,base,pixel);
    float warm=mass.value-.5f;
    if(wet || (ledge && p.y<.72f)) {
        float wash=.263f+.146f*warm+.211f*(field(p,7.97f,pixel).value-.5f);
        float water=smoothStep(wash+.124f,wash-.047f,p.y);
        m.color*=wet?mix(1.56f,.79f,water):mix(1.f,.336f,water);
        m.rough=wet?mix(.53f,.24f,water):mix(m.rough,.289f,water);
    }
    m.color*=V3(1.02f,.963f,.891f)*(1+(ledge?.596f:.213f)*warm);
    if(!detail) return {};
    V3 q=p+V3(.41f,.259f,-.36f)*(warm/base);
    Noise face=field(q,base*4.13f,pixel);
    float chalk=face.value-.5f;
    Noise flaw=field(p+V3(.023f*chalk),base*20.9f,pixel);
    Noise grit=field(p,base*85.f,pixel);
    Noise pore=field(p,base*316.f,pixel);
    float dust=grit.value-.5f, chip=flaw.value-.5f, pit=pore.value-.5f;
    float resistance=.66f*warm+.61f*chalk+.5f*chip+.29f*dust;
    float stain=smoothStep(-.113f,-.359f,resistance+.12f*pit);
    float bleed=smoothStep(.09f,.24f,chip+.56f*dust+.25f*pit+.41f*chalk+.4f*warm);
    // Offset the sediment layers at inclusions. Their dark part is
    // a narrow cleft flanked by a broader, paler vein of calcite.
    float freq=ledge?.78f:1.7f;
    float dip=dot(p,V3(.194f,1,-.158f))*freq;
    float bed=dip+.65f*warm+.28f*chalk+.11f*chip+.039f*dust+.012f*pit;
    float d=phase(bed)-.5f;
    float line=smoothStep(.039f,.004f,fabsf(d))*smoothStep(.11f,.019f,pixel*freq);
    float white=smoothStep(.104f,.012f,fabsf(d+.03f))*(1-line)*smoothStep(.20f,.04f,pixel*freq);
    float flawMask=smoothStep(.10f,.34f,fabsf(chalk+.64f*chip)+stain*.16f);
    float seam=flawMask*line;
    float cavity=smoothStep(-.227f,-.397f,pit+.36f*dust+.23f*chip)*(.29f+.7f*stain);
    float strength=ledge?1.f:(marble?.27f:.73f);
    m.color*=1+strength*(.34f*chalk+.29f*chip+.232f*dust+.15f*pit+.077f*white
                   -.56f*seam-.395f*cavity);
    m.color*=mix(V3(1),V3(.798f,.693f,.604f),stain*(marble?.59f:1));
    m.color*=mix(V3(1),V3(1.14f,1.177f,1.24f),bleed*strength);
    if(marble) m.color*=mix(V3(1),V3(.81f,.73f,.57f),line);
    m.rough=clamp(m.rough+.1f*stain+.075f*cavity-.074f*bleed,.19f,.99f);
    float relief=ledge?.40f:(marble?.032f:.123f);
    V3 g=mass.grad*.18f+face.grad*.54f+flaw.grad*.81f+grit.grad*(.64f+.41f*stain)+
           pore.grad*(.71f+.82f*cavity);
    if(ledge) g+=V3(.194f,1,-.158f)*(.96f*seam*signNZ(d));
    return g*relief;
}

// Bedrock, ochre scree and low evergreen cover, in world metres. Vary
// growing conditions across catchments and down to individual bushes.
DEV V3 hillside(Material& m,const Surface& h,float pixel,bool detail) {
    V3 p=h.p;
    float inland=smoothStep(360,850,-p.z);
    float high=smoothStep(208,474,p.y);
    float salt=1-smoothStep(.8f,5.7f,p.y);
    float south=h.normal.z+.33f*h.normal.x;
    float drainage=fractal(p*.0087f,3)-.5f;
    V3 q=p+V3(18,-7,24)*drainage;
    Noise ledge=field(q,.068f,pixel);
    float beds=ledge.value-.5f;
    Noise patch=field(p+V3(-2,1,3)*beds,.317f,pixel);
    Noise bush=detail?field(p+V3(patch.value*.43f),1.42f,pixel):Noise{.5f,{}};
    float broken=(patch.value-.5f)*.54f+(bush.value-.5f)*.3f;
    float exposure=1-h.normal.y+.12f*high+.36f*salt+.25f*drainage+.42f*beds;
    float bare=smoothStep(.27f,.47f,exposure+broken*.81f);
    float cover=smoothStep(-.126f,.144f,.127f-.116f*south-.26f*salt+
        .73f*drainage-.46f*beds+broken*1.41f-.07f*high);
    float dry=saturate(.25f+.37f*south-.67f*drainage+.92f*beds+.7f*broken);
    V3 shrub=mix(V3(.036f,.042f,.015f),V3(.131f,.116f,.039f),dry);
    V3 dirt=mix(V3(.171f,.105f,.046f),V3(.316f,.213f,.088f),dry);
    V3 stone=V3(.268f,.187f,.117f)*(.94f+.74f*beds+.99f*broken);
    V3 color=mix(mix(dirt,shrub,cover),stone,bare);
    float foliage=cover*(1-bare);
    // Deep, wooded ranges. Atmospheric extinction and in-scatter are
    // applied separately to all surfaces by the integrator.
    m.color=color*h.tint*(1-inland*.62f);
    float path=0;
    if(p.x<-194 && p.x>-932 && p.z>-37 && p.z<103) {
        float offset=p.z-farmRoadZ(p.x);
        if(fabsf(offset)<3.6f) {
            // Follow the actual wheel grooves in the cut, fading through
            // the stony drainage ditch into the same scrub as the banks.
            float d=fabsf(offset+.073f*(patch.value-.5f));
            float worn=__expf(-sq((d-.69f)/.182f));
            float breakUp=(bush.value-.5f)*.47f+broken*.35f;
            float verge=smoothStep(1.31f,2.05f,d+breakUp);
            path=smoothStep(2.89f,1.88f,d+breakUp)*smoothStep(-194,-197,p.x)*smoothStep(-932,-927,p.x);
            V3 track=mix(V3(.426f,.303f,.185f),V3(.145f,.096f,.044f),verge);
            track*=1-.282f*worn+.29f*broken+.21f*(bush.value-.5f);
            m.color=mix(m.color,track*h.tint,path);
            m.rough-=path*.083f*worn;
        }
    }
    if(!detail) return {};
    Noise grain=field(p,6.2f,pixel);
    float v=bush.value-.5f;
    m.color*=1+v*(.56f+1.02f*foliage)*(1-path)+(grain.value-.5f)*(.61f-.44f*path);
    m.rough-=.09f*bare;
    V3 fine=gravel(m,p,pixel,.66f+.34f*bare);
    V3 relief=ledge.grad*.28f+patch.grad*.39f+bush.grad*(.48f+.37f*foliage)+grain.grad*.32f;
    return relief*(1-.88f*path)+fine*(1-.36f*path);
}

// A cut follows the tree even when a mast rocks or a door turns.
// Use the placement tint for variation across repeated timbers. Triangle
// tints can change from face to face, even within a single drying check.
DEV float stock(const Instance* inst) {
    return inst?unit(hash32(inst->tint)):0;
}
DEV V3 modelGradient(const Instance* inst,V3 slope) {
    return inst?normal(inst->inv,slope)*length(slope):slope;
}

// Thin lime paint wears through at the friable edges of older coats.
// The fissure field is independent of the staining, so only parts of
// each hairline are open and the sloping returns share the same cracks.
DEV V3 limewash(Material& m,const Surface& h,float pixel,bool detail) {
    V3 p=h.p;
    bool brick=h.mat==MUD_BRICK;
    bool ochre=h.mat==OCHRE;
    Noise damp=field(p*V3(1,.68f,1),1.43f,pixel);
    float wash=damp.value-.5f;
    m.color*=ochre?V3(.93f,.801f,.668f):V3(.97f,.949f,.918f);
    m.color*=1+.207f*wash;
    if(!detail) return {};
    Noise patch=field(p+V3(-.21f,.07f,.131f)*wash,6.4f,pixel);
    float lime=patch.value-.5f;
    Noise edge=field(p+V3(.018f*lime),31.3f,pixel);
    Noise drag=field(p*V3(1,.31f,1)+V3(.017f*wash),18.2f,pixel);
    Noise sand=field(p,113.f,pixel);
    Noise pore=field(p,347.f,pixel);
    float chip=edge.value-.5f, streak=drag.value-.5f;
    float grain=sand.value-.5f, grit=pore.value-.5f;
    float old=.72f*wash+.60f*lime+.31f*streak+.39f*chip+.21f*grain+.139f*grit;
    float stain=smoothStep(-.02f,-.28f,old);
    float loss=smoothStep(-.28f,-.38f,old);
    float crown=smoothStep(-.18f,-.29f,old)*(1-loss);
    Noise fault=field(p*V3(1,.68f,1)+V3(.137f*lime+.028f*chip),3.32f,pixel);
    float line=fault.value-.5f+.058f*chip+.027f*grain+.012f*grit;
    float crack=smoothStep(.0097f,.0005f,fabsf(line))*smoothStep(.009f,.0011f,pixel);
    crack*=smoothStep(-.037f,-.246f,old);
    float flake=smoothStep(.218f,.358f,grain+.48f*grit+.49f*chip)*stain;
    if(!brick) {
        V3 under=ochre?V3(.336f,.186f,.091f):V3(.391f,.281f,.169f);
        m.color=mix(m.color,under*h.tint,loss*.91f);
        m.color=mix(m.color,V3(.724f,.607f,.442f)*h.tint,flake*.68f);
    }
    m.color*=mix(V3(1),V3(.91f,.832f,.758f),stain);
    m.color*=1+.122f*lime+.192f*chip+.134f*grain+.19f*grit-.623f*crack+.079f*crown;
    m.rough=clamp(m.rough+.092f*loss+.044f*grain,.59f,.99f);
    V3 g=patch.grad*.084f+edge.grad*.118f+drag.grad*V3(.061f,.019f,.061f)+
         sand.grad*.139f+pore.grad*.133f;
    g+=fault.grad*(signNZ(line)*crack*.37f);
    return g*(1+.81f*crown+.72f*loss);
}

// The impervious slip on finished ware takes a polish. Unfired pots
// keep the throwing lines and a powdery bloom. Fired tiles and freight
// jars carry patchy mineral salts on a rougher, iron-rich body.
DEV V3 pottery(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst) {
    bool dry=h.mat==DRY_CLAY, fired=h.mat==TERRACOTTA;
    V3 p=h.local+V3(.714f,1.29f,-1.57f)*stock(inst);
    Noise batch=field(p,5.71f,pixel);
    float kiln=batch.value-.5f;
    m.color*=1+kiln*(dry?.12f:.34f);
    if(!detail) return {};
    Noise iron=field(p+V3(kiln*.027f),23.6f,pixel);
    Noise bloom=field(p,91.3f,pixel);
    Noise temper=field(p,384.f,pixel);
    float red=iron.value-.5f, slip=bloom.value-.5f, pit=temper.value-.5f;
    float salt=.59f*kiln+.69f*red+.58f*slip+.46f*pit;
    V3 g=iron.grad*.41f+bloom.grad*.66f+temper.grad*.79f;
    float up=saturate(h.normal.y);
    if(fired) {
        float trace=smoothStep(.163f,.342f,salt-.061f*up);
        float salts=smoothStep(.314f,.406f,salt-.044f*up);
        float scorch=smoothStep(-.064f,-.304f,salt);
        m.color*=mix(V3(1),V3(.824f,.846f,.887f),scorch);
        m.color=mix(m.color,V3(.696f,.514f,.306f)*h.tint,(.101f*trace+.50f*salts)*(1-.54f*up));
        m.color*=1+.17f*red+.165f*slip+.176f*pit;
        m.rough+=.11f*salts-.086f*red;
        return modelGradient(inst,g*(.112f+.038f*trace));
    }
    Noise turn=field(p*V3(.014f,1,.014f)+V3(red*.001f),81.f,pixel);
    float ridge=turn.value-.5f;
    Noise score=field(p*V3(.006f,1,.006f)+V3((slip+red)*.0007f),271.f,pixel);
    float thrown=(ridge+.6f*(score.value-.5f))*(1-up);
    float lip=smoothStep(.59f,.96f,up+.12f*red);
    m.color*=1+red*.083f+slip*.079f+pit*.13f+thrown*(dry?.261f:.135f)+lip*.066f;
    g+=turn.grad*V3(.014f,1.037f,.014f)+score.grad*V3(.006f,.74f,.006f);
    m.rough-=.061f*lip;
    if(dry) {
        m.color*=mix(V3(.869f,.655f,.58f),V3(.992f,.831f,.756f),smoothStep(-.32f,.34f,salt));
        m.rough+=.084f*slip;
    } else {
        float rub=smoothStep(.204f,.339f,salt+.24f*ridge);
        float glaze=1-smoothStep(.07f,.55f,maxcomp(h.tint));
        m.color*=mix(V3(1),V3(1.142f,1.187f,1.231f),rub);
        m.rough+=.113f*red+.093f*rub-.106f*glaze;
    }
    return modelGradient(inst,g*(dry?.066f:.032f));
}

DEV V3 metalwork(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst) {
    V3 p=h.local+V3(.54f,.97f,.43f)*stock(inst);
    bool bronze=h.mat==BRONZE, gold=h.mat==GOLD;
    Noise age=field(p,9.7f,pixel);
    float a=age.value-.5f;
    Noise hammer=field(p,71.5f,pixel);
    Noise spot=detail?field(p,341.f,pixel):Noise{.5f,{}};
    float b=hammer.value-.5f, c=spot.value-.5f;
    float stain=.43f*a+.46f*b+.48f*c-.046f*h.normal.y;
    float dark=smoothStep(-.19f,.24f,stain);
    float oxide=smoothStep(.202f,.328f,stain)*(gold?0.f:.83f);
    // Oiled iron, brown bronze with islands of deeper green oxidation,
    // burnished high points and a rougher response across the patina.
    V3 rust=bronze?V3(.071f,.089f,.062f):V3(.128f,.063f,.029f);
    m.color*=1-dark*(gold?.09f:.32f);
    m.color=mix(m.color,rust*h.tint,oxide);
    m.metal*=1-.96f*oxide;
    m.rough=clamp(m.rough+.121f*dark+.32f*oxide-.032f*(1-dark)+.087f*c,.19f,.89f);
    if(!detail) return {};
    return modelGradient(inst,hammer.grad*.076f+spot.grad*(.081f+.24f*oxide));
}

// Alternate the raised thread at crossings. Weight the three projections
// by their alignment to the cloth, including folded hems and curved sacks.
DEV void weave(Material& m,V3& g,const Surface& h,V3 p,float pixel,const Instance* inst) {
    float pitch=h.mat==SAIL?.0036f:.00245f;
    float pass=smoothStep(.96f,.174f,pixel/pitch);
    if(pass<=0) return;
    V3 w=inst?vector(inst->inv,h.normal):h.normal;
    w=w*w;
    w=w*w/fmaxf(dot(w,w),1.e-8f);
    V3 a=p*(PI/pitch),s,c;
    __sincosf(a.x,&s.x,&c.x);
    __sincosf(a.y,&s.y,&c.y);
    __sincosf(a.z,&s.z,&c.z);
    V3 rise=c*V3(c.z*w.y-c.y*w.z,c.x*w.z-c.z*w.x,c.y*w.x-c.x*w.y);
    V3 amount=(V3(1)-w+rise)*.5f;
    float yarn=dot(amount,V3(1)-2*s*s);
    m.color*=1+(.264f*yarn-.032f)*pass;
    m.transmit*=1-.64f*yarn*pass;
    g+=s*c*amount*(-.83f*pass);
}

DEV V3 textile(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst) {
    bool rope=h.mat==ROPE, sail=h.mat==SAIL;
    V3 p=h.local+V3(.69f,.741f,.36f)*stock(inst);
    Noise age=field(p,rope?19.f:4.43f,pixel);
    float fold=age.value-.5f;
    m.color*=.957f+.26f*fold;
    if(!detail) return {};
    Noise stain=field(p+V3(.017f*fold),rope?56.f:17.7f,pixel);
    Noise slub=field(p,rope?233.f:103.f,pixel);
    Noise fibre=field(p,776.f,pixel);
    float dust=stain.value-.5f, tuft=slub.value-.5f, hair=fibre.value-.5f;
    float dirty=smoothStep(-.104f,-.315f,.7f*fold+.59f*dust+.41f*tuft+.22f*hair+.037f*h.normal.y);
    m.color*=mix(V3(1),V3(.845f,.798f,.715f),dirty);
    m.color*=1+.14f*dust+.231f*tuft+.32f*hair;
    m.rough=clamp(m.rough-.124f+.076f*dirty+.078f*tuft,.58f,.94f);
    V3 g=stain.grad*.065f+slub.grad*.099f+fibre.grad*.19f;
    if(pixel<.00065f) {
        Noise nap=field(p+V3(.00036f*hair),1860.f,pixel);
        m.color*=1+(nap.value-.5f)*(rope?.49f:.31f);
        g+=nap.grad*.176f;
    }
    if(rope) {
        // Geometry supplies the laid strands. A fine oblique binder
        // and shorter pale fibres run over each in an unbroken pattern.
        float pass=smoothStep(.0041f,.00073f,pixel);
        float a=TAU*(dot(p,V3(128.f,103.f,-87.f))+.336f*dust+.153f*tuft);
        float s,c;
        __sincosf(a,&s,&c);
        float braid=.52f-sq(.5f+.5f*s);
        m.color*=1+pass*(.56f*braid+.25f*tuft+.41f*hair);
        m.rough=clamp(m.rough-pass*.22f*braid,.48f,.97f);
        g+=V3(.714f,.564f,-.481f)*(-.58f*pass*c*(1+s));
    } else {
        V3 warp=p+V3(.0057f*fold,-.0021f*dust,.0037f*fold)+V3(.0004f*tuft);
        weave(m,g,h,warp,pixel,inst);
        m.transmit*=1+(sail?.37f:.27f)*fold-.28f*dirty;
    }
    return modelGradient(inst,g);
}

DEV V3 timber(Material& m,const Surface& h,float pixel,bool detail,const Instance* inst) {
    float seed=stock(inst);
    V3 p=h.local;
    // Decking, rafters and shutters can contain several boards in the
    // same local frame. Limit the radius to that of a typical log. This
    // keeps lateral cuts curved even far from the assembly's origin.
    V3 center=p+V3(.036f*(seed-.5f),0,.038f*(seed+.37f));
    center.x-=.263f*floorf(center.x/.263f+.5f);
    center.z-=.263f*floorf(center.z/.263f+.5f);
    V3 origin=V3(seed*1.8f,seed-.73f,seed*2.4f);
    Noise curl=field(p*V3(1,.52f,1)+origin,9.7f,pixel);
    float knot=smoothStep(.68f,.91f,curl.value);
    float bend=.008f*(curl.value-.5f)+.012f*knot;
    V3 warped=p+origin+V3(bend,0,-.82f*bend);
    Noise cut=field(warped*V3(1,.097f,1),29.f,pixel);
    float grain=cut.value-.5f;
    float tone=.816f+.483f*grain-.203f*knot;
    if(!detail) { m.color*=tone; return {}; }

    V3 axis=modelGradient(inst,{0,1,0});
    float end=smoothStep(.56f,.97f,fabsf(dot(axis,h.ng)));
    float figure=grain*.0038f;
    V3 q=warped+V3(figure,0,figure*.79f);
    Noise fibre=field(q*V3(1,.038f,1),137.f,pixel);
    Noise splinter=field(q*V3(1,.081f,1),354.f,pixel);
    Noise gouge=field(warped*V3(1,.48f,1),57.f,pixel);
    Noise pore=field(p+origin,292.f,pixel);
    float wear=gouge.value-.5f, f=fibre.value-.5f, s=splinter.value-.5f;
    float split=smoothStep(-.242f,-.369f,f+.23f*grain+.39f*s+.11f*wear);
    float checks=smoothStep(-.19f,-.286f,s+.22f*f+.15f*wear);
    float side=1-end;
    float wash=smoothStep(.016f,.26f,.41f*wear+.4f*grain+.55f*f+.79f*s+.103f*h.ng.y);
    m.color*=mix(V3(.93f,.93f,.94f),V3(1.055f,1.21f,1.48f),wash);
    tone+=side*(.58f*f+.69f*s)+.194f*wear+.42f*(pore.value-.5f);
    tone*=1-side*(.48f*split+.33f*checks);
    V3 g=(cut.grad*.166f+fibre.grad*(.25f+.28f*split)+splinter.grad*.195f)
          *V3(side,.068f*side,side)+gouge.grad*.071f+pore.grad*.12f;
    if(pixel<.00082f) {
        Noise husk=field((q+V3(.00068f*(s+wear)))*V3(1,.123f,1),1471.f,pixel);
        Noise grit=field(p,2146.f,pixel);
        tone+=.37f*(husk.value-.5f)+.286f*(grit.value-.5f);
        g+=husk.grad*V3(.162f,.016f,.162f)+grit.grad*.103f;
    }

    // Irregular annual increments continue from the end into the side
    // grain. Radial splits narrow toward the heart of the tree.
    float pass=smoothStep(.0036f,.00054f,pixel);
    if(pass>0) {
        V3 r=V3(center.x+bend,0,center.z-.61f*bend)*V3(1,1,.925f);
        float rad=length(r);
        float angle=TAU*(rad*(181.f+44.f*rad)+grain*.76f+wear*.26f+.51f*knot);
        float sap,delta;
        __sincosf(angle,&delta,&sap);
        float ring=sq(.5f+.5f*sap);
        float weight=pass*(.31f+.69f*end);
        tone*=1+(.071f-.303f*ring)*weight;
        g+=normalize(r)*(.192f*weight*delta);
        if(end>0) {
            float a=r.x+.316f*r.z+wear*.003f;
            float b=r.z-.773f*r.x+(f+wear)*.0022f;
            float taper=smoothStep(.002f,.048f,rad);
            float seam=smoothStep(.0019f,.00016f,fminf(fabsf(a),fabsf(b)));
            tone*=1-end*pass*(.102f+.82f*seam*taper);
        }
    }
    m.color*=fmaxf(tone,.065f);
    m.rough=clamp(m.rough+.11f*wash+.08f*split-.11f*grain,.39f,.91f);
    return modelGradient(inst,g);
}

// World projection for building materials, model projection for moving
// objects. Roll off fine noise as one pixel approaches the feature size.
__device__ __noinline__ Material evaluate(Surface& h,float footprint,bool detail,bool clay,
                                          const Instance* inst=nullptr) {
    if(clay) return {V3(.48f),.84f};
    Material m=palette(h.mat);
    m.color*=h.tint;
    V3 g;
    float tone=1;
    if(h.mat==SCRUB) {
        g=hillside(m,h,footprint,detail);
    } else if(h.mat==SOIL || h.mat==SAND) {
        g=earth(m,h,footprint,detail);
    } else if(h.mat>=LIMESTONE && h.mat<=MARBLE) {
        g=masonry(m,h,footprint,detail);
    } else if(h.mat>=PLASTER && h.mat<=MUD_BRICK) {
        g=limewash(m,h,footprint,detail);
    } else if(h.mat==TERRACOTTA || h.mat==CERAMIC || h.mat==DRY_CLAY) {
        g=pottery(m,h,footprint,detail,inst);
    } else if(h.mat==WOOD || h.mat==DARK_WOOD) {
        g=timber(m,h,footprint,detail,inst);
    } else if(h.mat==BARK) {
        V3 q=h.local*V3(9.4f,1.23f,8.7f);
        q.z+=stock(inst)*17.f;
        float figure=noise(q);
        tone=.71f+.54f*figure;
        if(detail) {
            float fine=smoothStep(.082f,.002f,footprint);
            Noise streak=noiseGrad(q*V3(6.f,2.f,6.f)+V3(figure));
            tone*=1+(streak.value-.5f)*fine*.82f;
            float split=smoothStep(.17f,.053f,streak.value);
            tone*=1-.41f*split*fine;
            g=modelGradient(inst,streak.grad*(fine*.111f));
        }
    } else if(h.mat==BRONZE || h.mat==IRON || h.mat==GOLD) {
        g=metalwork(m,h,footprint,detail,inst);
    } else if(h.mat==SAIL || h.mat==FABRIC || h.mat==ROPE) {
        g=textile(m,h,footprint,detail,inst);
    } else if(h.mat==LEAF || h.mat==GRASS) {
        float growth=noise(h.local*V3(4.3f,.78f,4.8f));
        m.color*=mix(V3(.61f,.741f,.539f),V3(1.28f,1.13f,1.51f),growth);
    }
    if(detail) h.normal=perturb(h.normal,g,h.ng);
    m.color=clamp(m.color*tone,.003f,.954f);
    return m;
}

} // namespace polis::gpu
