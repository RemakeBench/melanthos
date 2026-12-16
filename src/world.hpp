#pragma once

#include "scene.hpp"

namespace polis {

// Optional hand-offs between builders. Coordinates are world metres. An
// anchor's +Z faces along rotY(yaw). Path points lie on the finished surface
// (or at the actual suspension points of a line), width is full clearance.
struct Anchor {
    std::string tag;
    V3 p;
    float yaw=0;
    // Rigid motion of the support. Anchor coordinates are the rest
    // pose. Both the pivot and axis here are in WORLD coordinates.
    Motion carrier{};
};
struct Path {
    std::string tag;
    std::vector<V3> points;
    float width;
};

class World {
public:
    explicit World(Scene& scene) : s(scene) {}
    Scene& s;
    std::vector<Anchor> anchors;
    std::vector<Path> paths;

    // Coarse plan footprints of structures and reserved open space. Use
    // min/max corners in XZ. A shared edge does not count as an overlap.
    void occupy(float x0,float z0,float x1,float z1);
    bool occupied(float x0,float z0,float x1,float z1) const;

    // Module-specific inspection camera. Name it <module>-<object>-<view>.
    void view(std::string_view name,V3 eye,V3 target,float vfov,int lighting=1);

private:
    struct Footprint { float x0,z0,x1,z1; };
    std::vector<Footprint> footprints_;
};

// One file-scope registrar per module, inside an anonymous namespace.
// e.g. const WorldModule module{"terrain",10,buildTerrain};
struct WorldModule {
    using Builder = void (*)(World&);
    WorldModule(std::string_view name,int order,Builder build);
};

// Populate placements and register cameras before calling Scene::build.
// Empty selects the whole city. Nonempty selects a comma-delimited module list.
void buildWorld(Scene& scene, std::string_view only);
void buildCalibration(Scene& scene);

} // namespace polis
