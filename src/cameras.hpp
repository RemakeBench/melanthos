#pragma once

#include "core.hpp"

namespace polis {

class Scene;

void addCameras(Scene& scene);

// The Last Crossing. Frame zero is the first downbeat. Use frame/FILM_FPS
// seconds for both the centred exposure and sound.
inline constexpr int FILM_FPS=30;
inline constexpr int FILM_BEAT=18;
inline constexpr int FILM_BAR=4*FILM_BEAT;
inline constexpr int FILM_FRAMES=25*FILM_BAR;
// Default and clearance bound. film.cpp shortens the offering to 120°.
inline constexpr float FILM_SHUTTER=.5f/FILM_FPS;

// Camera at the centre of the shutter, including the derivatives for that
// exposure only. Throws std::out_of_range outside [0,FILM_FRAMES).
Camera sampleFilm(int frame);

} // namespace polis
