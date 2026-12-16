#pragma once

#include "scene.hpp"

namespace polis {

// Populate placements and register cameras before calling Scene::build.
// Empty selects the whole city. Nonempty selects a comma-delimited module list.
void buildWorld(Scene& scene, std::string_view only);
void buildCalibration(Scene& scene);

} // namespace polis
