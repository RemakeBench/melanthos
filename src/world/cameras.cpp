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

struct Move {
    int endBeat; // exclusive, counted from beat zero
    float mm,fNumber,focus;
    int lighting;
    Track eye,aim;
    // When focus is zero, pull with the subject. Offset in metres along the
    // optical axis places the focal plane through the lip rather than the
    // centre of the group. The lens never zooms during a shot.
    float focusOffset=0;
};

constexpr V3 moleEye{54.6f,4.1f,243},moleAim{13.9f,8.4f,145};

// The Last Crossing. The edit lives in beats. The last two keys of a shot
// never participate in interpolation with a different shot.
constexpr Move edit[]={
    // 1–3. The ship takes us from dark water into the light on the crag.
    {12,32,5.6f,160,9,
        {{-6,56.5f,486},{4,59,484},{21,64,482},{33,66,480}},
        drift({-53,-26,0},{-32,-28,0},.85f,.9f)},
    // 4–6. Taut rope, a bank of oars, the handles of jars in their rack.
    {16,27,5.6f,10,6,
        drift({139.2f,3.35f,169.1f},{137,3.04f,168.9f},.9f,1),
        drift({115,1.9f,175.3f},{115,3,175.6f})},
    {20,48,5.6f,33,6,
        drift({-61,7.8f,245},{-71,6.5f,242},1,1),
        drift({-76,1.1f,210},{-73,1.15f,210},1,1)},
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
        {{-6.6f,24.35f,31.5f},{-7.5f,24,33},{-9,21,43},{-10.6f,19.81f,53}}},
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
    {60,28,11,13,10,
        {{48,74.25f,-23},{48,84.8f,-32.5f},{48,86.35f,-43.15f},{48,86.35f,-47.15f}},
        {{48,87.6f,-58},{48,86.3f,-60.5f},{48.2f,86.5f,-63},{48.5f,86.7f,-65.2f}}},
    {64,28,11,13,10,
        {{48,86.35f,-47.15f},{48,86.35f,-51.15f},{48.1f,86.5f,-58.85f},{49.7f,86.9f,-63.9f}},
        {{48.5f,86.7f,-65.2f},{48.8f,86.9f,-67.4f},{57,89.8f,-76},{69,92.2f,-84}}},
    // 17–18. Paint, then a bronze hand with a bowl. Cut on the rim.
    {70,35,6.3f,0,10,
        {{123,88.1f,-57},{120,88,-61.5f},{113.54f,86.25f,-68.18f},{113.1f,86.05f,-68.8f}},
        {{96,90.4f,-80},{98,90.5f,-81},{100.21f,85.92f,-75.9f},{100.5f,85.63f,-75.3f}}},
    {72,180,5.625f,0,10,
        drift({103.69f,85.948f,-74.14f},{103.46f,85.94f,-74.30f},1.25f,.05f),
        hold({100.98f,86.125f,-75.963f}),.009f},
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
    {98,29.33f,8,55,8,
        drift({54.45f,3.85f,241.6f},moleEye,1,0),
        drift({13,7.6f,145},moleAim,1,0)},
    {100,29.33f,8,55,8,hold(moleEye),hold(moleAim)}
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
            float focus=move.focus>0 ? move.focus : length(aim-eye)+move.focusOffset;
            Camera c=lens(eye,aim,move.mm,move.fNumber,focus,move.lighting);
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
        lens({26,66,491},{-35,-25,0},focal(34.6f),8,185,1),
        lens({123,88.1f,-57},{96,90.4f,-80},focal(32.2f),8,39,2),
        lens({-10.85f,16.65f,81.1f},{-6.6f,24.35f,31.5f},focal(50.75f),11,5,3),
        lens({101.2f,23.65f,7},{110,18,39},32,11,6,4),
        lens({-142,42.5f,-66.7f},{-117,32.45f,-38.9f},focal(46.3f),11,14,5),
        lens({138,3.17f,168.9f},{113,1.84f,175.6f},focal(40.5f),8,10,6),
        lens({-220.9f,74.67f,-121.6f},{-49,-17.5f,90},focal(44),11,42,7),
        lens(moleEye,moleAim,29.33f,8,55,8)
    };
    int index=1;
    for(const auto& view:views) scene.addCamera(std::to_string(index++),view);
}

} // namespace polis
