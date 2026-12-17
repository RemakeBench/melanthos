#include "cameras.hpp"
#include "scene.hpp"

#include <cmath>
#include <span>
#include <stdexcept>
#include <string>

namespace polis {
namespace {

// 36 mm wide gate, cropped to 16:9. The renderer takes full vertical degrees.
Camera lens(V3 eye,V3 target,float mm,float fNumber,float focus,int lighting) {
    Camera view;
    view.eye=eye;
    view.target=target;
    view.vfov=360.f/PI*std::atan(10.125f/mm);
    view.aperture=mm/(2000*fNumber);
    view.focus=focus;
    view.lighting=lighting;
    return view;
}

float focal(float verticalDegrees) {
    return 10.125f/std::tan(radians(verticalDegrees)*.5f);
}

struct Track {
    V3 a,b,c,d; // cubic Bezier, world metres

    V3 sample(float u,float duration,V3& velocity) const {
        V3 x=mix(a,b,u), y=mix(b,c,u), z=mix(c,d,u);
        V3 p=mix(x,y,u), q=mix(y,z,u);
        velocity=(q-p)*(3.f/duration);
        return mix(p,q,u);
    }
};

// End speeds are multiples of the mean speed. A cut can enter a shot
// already in motion. A rest needs zero velocity at the preceding endpoint.
constexpr Track drift(V3 a,V3 d,float start=.7f,float end=.7f) {
    return {a,mix(a,d,start/3),mix(d,a,end/3),d};
}
constexpr Track hold(V3 a) { return {a,a,a,a}; }

// The end marks are at shutter centres. Store both derivatives so unequal
// intervals share the same world velocities at a key.
struct Key {
    int frame;
    V3 eye,aim,velocity,targetVelocity;
};

Key interpolate(std::span<const Key> keys,int frame) {
    if(frame==keys.front().frame) return keys.front();
    if(frame==keys.back().frame) return keys.back();
    while(frame>=keys[1].frame) keys=keys.subspan(1);
    const auto& a=keys[0];
    const auto& b=keys[1];
    float duration=(b.frame-a.frame)/float(FILM_FPS);
    float u=(frame-a.frame)/float(b.frame-a.frame);
    auto spline=[&](V3 x,V3 v,V3 y,V3 w,V3& velocity) {
        return Track{x,x+v*(duration/3),y-w*(duration/3),y}.sample(u,duration,velocity);
    };
    Key k{};
    k.frame=frame;
    k.eye=spline(a.eye,a.velocity,b.eye,b.velocity,k.velocity);
    k.aim=spline(a.aim,a.targetVelocity,b.aim,b.targetVelocity,k.targetVelocity);
    return k;
}

struct Move {
    int endBeat; // exclusive, counted from beat zero
    float mm,fNumber,focus;
    int lighting;
    Track eye,aim;
    // When focus is zero, pull with the subject. Offset in metres along the
    // optical axis places the focal plane through the lip rather than the
    // centre of the group. The market alone has a variable focal length.
    float focusOffset=0;
    // Optional keys take over from the two tracks at their first frame.
    std::span<const Key> keys{};
};

constexpr V3 quayEye{54.45f,3.65f,243.29f},quayAim{14.82f,8.65f,145};
constexpr float quayLens=28;
constexpr V3 bowl{100.98f,86.125f,-75.963f},insertEye{103.69f,85.948f,-74.14f};

// Leave the fruit and wheel in the opening. At bar 10 enter the lift at
// the incoming position and velocity. Put the palm over sunlit earth.
constexpr Key greetingKeys[]={
    {648,{-10.3850002f,16.4799995f,80.5387497f},{-8.41198444f,22.9562607f,39.0444565f},
         {.215625763f,-.106250048f,-.282812119f},{-.952480137f,-1.41404748f,4.89932299f}},
    {719,{-10.2147293f,18.656271f,79.801033f},{-11.1268301f,15.2357864f,52.7798576f},
         {-.0922694206f,.209999993f,-.198592201f},{-.927717686f,-1.75922823f,4.19720888f}}
};

// Preserve the cornice and bowl cuts, including their shutter motion.
// Keep the full pedestal in view for the beat centred on frame 1224.
constexpr Key offeringKeys[]={
    {1152,{84,91,-61},{93.7129898f,94.5321274f,-80.9857941f},
          {13.5833368f,-1.66666675f,0},{4.64501715f,-1.47020984f,.309651703f}},
    {1200,{104.73f,87.81f,-67.21f},{100.06f,86.29f,-77.48f},
          {4.18f,-3.15f,-8.08f},{1.34f,-3.25f,3.72f}},
    {1215,{105.42f,86.45f,-70.86f},{100.65f,85.36f,-76.23f},
          {-.45f,-1.35f,-2.83f},{.43f,-.32f,.82f}},
    {1233,{105.10f,86.10f,-71.69f},{100.765f,85.302f,-76.115f},
          {-.94f,-.43f,-2.43f},{.22f,.43f,.09f}},
    {1259,{103.736893f,85.946106f,-74.104332f},{100.979996f,86.1250153f,-75.9630051f},
          {-1.46186841f,.0338490829f,-1.23784387f},{.000432332366f,-.00158945727f,.000877380429f}}
};

// The Last Crossing. The edit lives in beats. The last two keys of a shot
// never participate in interpolation with a different shot.
constexpr Move edit[]={
    // 1–3. The ship takes us from dark water into the light on the crag.
    {12,30,8,94,9,
        {{-35,44,464},{-17,44,443},{-4,41,430},{2,36.65f,418}},
        drift({-12,-25,0},{-42,-37,0},.85f,.9f)},
    // 4–6. Taut rope, a bank of oars, the handles of jars in their rack.
    {16,27,5.6f,10,6,
        drift({139.2f,3.35f,169.1f},{137,3.04f,168.9f},.9f,1),
        drift({115,1.9f,175.3f},{115,3,175.6f})},
    {20,33,8,29,6,
        {{-44,7,227},{-47,7.3f,235},{-54.5f,7.7f,242},{-68,8,245}},
        drift({-65,2,210},{-71.5f,2.4f,210},1,.7f)},
    {24,116.9f,6.55f,0,6,
        drift({137.7f,2.75f,169.65f},{136.8f,2.53f,169.65f},1,.5f),
        drift({132.34f,2.21f,168.33f},{132.51f,2.13f,168.37f},.8f,0),.15f},
    // 7–10. Match clay lips. Follow the stair down to a loaded donkey.
    // Step between the stalls. Keep the cart and baskets on opposite sides.
    {28,100.55f,7.15f,0,4,
        drift({101.1f,23.5f,7},{101.57f,23.43f,7.25f},.35f,.9f),
        drift({103.588f,22.405f,9.995f},{103.66f,22.35f,10.38f},.1f,1),-.205f},
    {32,32,8,7,4,
        drift({101.2f,23.65f,7},{101.95f,23.18f,8.6f},.35f,1),
        drift({110,18,39},{105,19.1f,35})},
    {40,22,8,7,10,
        {{-10.85f,16.65f,81.1f},{-10.71f,16.62f,80.82f},{-9.96f,16.37f,80.32f},{-10.22f,16.22f,79.79f}},
        {{-6.6f,24.35f,31.5f},{-7.5f,25,33},{-9,22,43},{-11.195872f,18.300091f,52.855663f}},0,greetingKeys},
    // 11–14. Pick up the crossing figures in front of the stone tiers.
    // Travel along the stage, then look back across the same tiers to sea.
    {48,33,6.3f,14,10,
        {{-138.6f,37.4f,-36.14f},{-137.3f,37.76f,-35.79f},
         {-135.9f,38.12f,-35.57f},{-134.65f,38.48f,-35.57f}},
        drift({-127.48f,35.55f,-45},{-127.22f,35.35f,-45})},
    {55,25,8,44,10,
        drift({-147,50.6f,-81},{-155,68,-87},.9f,0),
        drift({-117,37,-46},{-80,27,-30},.75f,0)},
    {56,25,8,44,10,hold({-155,68,-87}),hold({-80,27,-30})},
    // 15–16. One continuous lift. At beat 60 both tangents agree,
    // the eye travels horizontally and the sightline clears the lintel.
    {60,24,11,12,10,
        {{43,76,-15},{47,84.7f,-25},{48,86.5f,-48.1f},{48,86.5f,-52.2f}},
        {{48,85,-55},{48,86.8f,-56},{48.3f,86.7f,-63},{48.5f,86.8f,-65.2f}}},
    {64,24,11,12,10,
        {{48,86.5f,-52.2f},{48,86.5f,-56.3f},{49.7f,87.8f,-56.5f},{52,89,-57.2f}},
        {{48.5f,86.8f,-65.2f},{48.7f,86.9f,-67.4f},{60,88.9f,-72.4f},{81,91,-81}}},
    // 17–18. Round the corner, settle on the figure, then approach the hand.
    {70,35,6.3f,0,10,{},{},0,offeringKeys},
    {72,180,5.625f,0,10,
        drift(insertEye,{103.46f,85.94f,-74.30f},1.25f,.05f),
        hold(bowl),.009f},
    // 19–22. The sunlit theatre carries the continuous curve of the bowl.
    // Back away from its rim as the harbour opens beyond the city.
    {88,23.3f,11.5f,100,7,
        {{-129.5f,97,-143},{-143,119,-156},{-199,148,-181},{-233,147,-163}},
        {{-116,36.3f,-45},{-100,40,-9},{-39,42,66},{-58,34,88}}},
    // 23–25. The same linen is now gathered along the yard. The last
    // two beats keep the camera still while the reflections continue.
    {92,40,4,18,8,
        drift({138,3.05f,169.5f},{137.1f,3.25f,169.5f}),
        drift({120,8.4f,175.45f},{120,8.64f,175.1f})},
    // Pick up the merchant's yard on the smaller mast at the east mole.
    // Sightlines of about 105 m at both ends keep the downward tilt gradual.
    {98,quayLens,8,30,8,
        drift({44.4f,6.35f,240},quayEye,.32f,0),
        drift({6.51654f,34.87859f,146.31992f},quayAim,.32f,0)},
    {100,quayLens,8,30,8,hold(quayEye),hold(quayAim)}
};

static_assert([]{
    int beat=0;
    for (const auto& move:edit) {
        if (move.endBeat<=beat) return false;
        auto keys=move.keys;
        if (!keys.empty()) {
            if (keys.size()<2 || keys.front().frame<beat*FILM_BEAT ||
                keys.back().frame!=move.endBeat*FILM_BEAT-1) return false;
            for (std::size_t i=1;i<keys.size();++i)
                if (keys[i].frame<=keys[i-1].frame) return false;
        }
        beat=move.endBeat;
    }
    return beat*FILM_BEAT==FILM_FRAMES;
}());

} // namespace

Camera sampleFilm(int frame) {
    int start=0;
    for (const auto& move:edit) {
        int end=move.endBeat*FILM_BEAT;
        if (frame>=start && frame<end) {
            float u=float(frame-start)/(end-start);
            float duration=float(end-start)/FILM_FPS;
            V3 velocity,targetVelocity,eye,aim;
            if (move.keys.empty() || frame<move.keys.front().frame) {
                eye=move.eye.sample(u,duration,velocity);
                aim=move.aim.sample(u,duration,targetVelocity);
            } else {
                auto k=interpolate(move.keys,frame);
                eye=k.eye;
                aim=k.aim;
                velocity=k.velocity;
                targetVelocity=k.targetVelocity;
            }
            float focus=move.focus>0 ? move.focus : length(aim-eye)+move.focusOffset;
            float mm=move.mm;
            // Two beats to read the market, six to pick out the raised
            // hand. Zero slope at the start of the zoom and on frame 719.
            if (move.endBeat==40) {
                float t=saturate(float(frame-start-FILM_BEAT*2)/(end-start-1-FILM_BEAT*2));
                mm+=6*t*t*(3-2*t);
            }
            Camera c=lens(eye,aim,mm,move.fNumber,focus,move.lighting);
            c.velocity=velocity;
            c.targetVelocity=targetVelocity;
            return c;
        }
        start=end;
    }
    throw std::out_of_range("film frame outside edit");
}

void addCameras(Scene& scene) {
    const Camera views[]={
        lens({-3,41.4f,451},{-26,-22.5f,0},focal(34.5f),8,130,1),
        lens({123,88.1f,-57},{96,90.4f,-80},focal(32.2f),8,39,2),
        lens({-10.85f,16.65f,81.1f},{-6.6f,24.35f,31.5f},focal(50.75f),11,5,3),
        lens({101.2f,23.65f,7},{110,18,39},32,11,6,4),
        lens({-142.3f,47.5f,-75.6f},{-120.65f,34.15f,-37},focal(41),11,31,5),
        lens({138,3.17f,168.9f},{113,1.84f,175.6f},focal(40.5f),8,10,6),
        lens({-220.9f,74.67f,-121.6f},{-49,-17.5f,90},focal(44),11,42,7),
        lens(quayEye,quayAim,quayLens,8,30,8)
    };
    int index=1;
    for(const auto& view:views) scene.addCamera(std::to_string(index++),view);
}

} // namespace polis
