#include "cameras.hpp"
#include "scene.hpp"

#include <cmath>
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

struct Move {
    int endBeat; // exclusive, counted from beat zero
    float mm,fNumber,focus;
    int lighting;
    Track eye,aim;
};

// The Last Crossing. The edit lives in beats. The last two keys of a shot
// never participate in interpolation with a different shot.
constexpr Move edit[]={
    // 1–3. The ship takes us from dark water into the light on the crag.
    {12,41,5.6f,160,9,
        {{-9,20,469},{-8,21,464},{-4,26,455},{-1,28.5f,447}},
        drift({-12,14,184},{-12,7,159})},
    // 4–6. Taut rope, a bank of oars, the handles of jars in their rack.
    {16,29,5.6f,10,1,
        drift({139,3.35f,169.1f},{136.7f,3.04f,169.1f},.9f,1),
        drift({120,3,176},{120,2,176})},
    {20,53,5.6f,33,1,
        drift({-61,7,245},{-72,6.5f,242},1,1),
        drift({-74.48f,1.4f,210},{-71.6f,1.4f,210},1,1)},
    {24,50,2.8f,4.75f,1,
        drift({137.7f,2.75f,169.65f},{136.8f,2.53f,169.65f},1,.5f),
        hold({132.5f,2.25f,168.4f})},
    // 7–10. Match clay lips. Let the empty stair disclose a loaded donkey,
    // then leave the edge of the awning and enter the crowd's rhythm.
    {28,45,3.2f,3.75f,1,
        drift({101.1f,23.5f,7},{101.35f,23.45f,7.18f},.5f,1),
        hold({103.7f,22.4f,9.9f})},
    {32,32,8,7,1,
        drift({101.2f,23.65f,7},{101.95f,23.18f,8.6f},.35f,1),
        drift({110,18,39},{105,19.1f,35})},
    {40,22,8,7,10,
        {{-10,16.65f,81.5f},{-10,16.65f,79},{-9.8f,16.74f,74},{-10.2f,16.74f,70}},
        drift({-7,24,31.5f},{-14,17.3f,26},.25f,.45f)},
    // 11–14. The dance and its audience of rooftops. One silent beat
    // with a stationary lens before the rising phrase.
    {48,54,5.6f,28,10,
        {{-140,44,-68},{-143,45,-67},{-147,46.5f,-65},{-149,47.5f,-62}},
        hold({-127,35.3f,-45})},
    {55,25,8,44,10,
        drift({-147,50.6f,-81},{-155,68,-87},.9f,0),
        drift({-117,37,-46},{-80,27,-30},.75f,0)},
    {56,25,8,44,10,hold({-155,68,-87}),hold({-80,27,-30})},
    // 15–16. One continuous lift. At beat 60 both tangents agree,
    // the eye travels horizontally and the sightline clears the lintel.
    {60,25,8,14,10,
        {{48,71,-22},{48,78.2f,-28.666667f},{48,86.2f,-35.333333f},{48,86.2f,-42}},
        drift({48,86.2f,-58},{48,86.2f,-65},1,1)},
    {64,25,8,14,10,
        {{48,86.2f,-42},{48,86.2f,-48.666667f},{48,86.2f,-55.333333f},{48,86.8f,-62}},
        {{48,86.2f,-65},{48,86.2f,-67.333333f},{52,88,-75},{67,91,-84}}},
    // 17–18. Paint, then a bronze hand with a bowl. Cut on the rim.
    {70,38,8,42,10,
        drift({126,87.4f,-54},{121.8f,88.5f,-54.5f},.55f,.9f),
        drift({98,91,-77},{95,92,-81})},
    {72,75,3.5f,7,10,
        drift({106.6f,86.05f,-71.4f},{106.1f,86.1f,-71.3f},1,.3f),
        hold({101,86.1f,-76})},
    // 19–22. Reverse at frame 1296. The curved line is now the port.
    {88,24,8,180,7,
        {{-105,134,-160},{-124,139,-175},{-161,145,-184},{-175,143,-185}},
        drift({-20,38,60},{-32,50,98},.9f,.45f)},
    // 23–25. The same linen is now gathered along the yard. The last
    // two beats keep the camera still while the reflections continue.
    {92,48,4,18,8,
        drift({138,3.05f,169.5f},{137.1f,3.25f,169.5f}),
        hold({120,8,176})},
    {98,23,8,55,8,
        drift({54.8f,3.35f,242.8f},{55,3.35f,244},1,0),
        drift({8,9,145},{9,10,145},1,0)},
    {100,23,8,55,8,hold({55,3.35f,244}),hold({9,10,145})}
};

static_assert([]{
    int beat=0;
    for (const auto& move:edit) {
        if (move.endBeat<=beat) return false;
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
            V3 velocity,targetVelocity;
            V3 eye=move.eye.sample(u,duration,velocity);
            V3 aim=move.aim.sample(u,duration,targetVelocity);
            Camera c=lens(eye,aim,move.mm,move.fNumber,move.focus,move.lighting);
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
        lens({0,36,507},{-17,-7,-3},45,8,230,1),
        lens({126,87.4f,-54},{98,91,-77},38,8,42,2),
        lens({-10,16.65f,81.5f},{-7,24,31.5f},22,11,5,3),
        lens({101.2f,23.65f,7},{110,18,39},32,11,6,4),
        lens({-147,50.6f,-81},{-117,37,-46},24,8,18,5),
        lens({138,3.1f,169},{113,2,177},27,8,10,6),
        lens({-264,125,-170},{-172,22,68},23,11,100,7),
        lens({55,3.35f,244},{9,10,145},23,8,55,8)
    };
    int index=1;
    for(const auto& view:views) scene.addCamera(std::to_string(index++),view);
}

} // namespace polis
