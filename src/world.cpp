#include "world.hpp"
#include "cameras.hpp"

#include <algorithm>
#include <set>
#include <stdexcept>

namespace polis {
namespace {

struct Module {
    std::string name;
    int order;
    WorldModule::Builder build;
};

// First use can be a registrar in any translation unit.
std::vector<Module>& registry() {
    static std::vector<Module> modules;
    return modules;
}

} // namespace

WorldModule::WorldModule(std::string_view name,int order,Builder build) {
    registry().push_back({std::string(name),order,build});
}

void World::occupy(float x0,float z0,float x1,float z1) {
    if (!(x0<x1 && z0<z1)) throw std::invalid_argument("empty or reversed footprint");
    footprints_.push_back({x0,z0,x1,z1});
}

bool World::occupied(float x0,float z0,float x1,float z1) const {
    if (!(x0<x1 && z0<z1)) return false;
    for (const auto& f:footprints_)
        if (x0<f.x1 && x1>f.x0 && z0<f.z1 && z1>f.z0) return true;
    return false;
}

void World::view(std::string_view name,V3 eye,V3 target,float vfov,int lighting) {
    Camera camera{eye,target};
    camera.vfov=vfov;
    camera.lighting=lighting;
    s.addCamera(name,camera);
}

void buildWorld(Scene& scene, std::string_view only) {
    if (only=="calibration") return buildCalibration(scene);

    // Resolve the entire selection before mutating the scene. Neither link
    // order nor the argument order may change the order of placements.
    auto modules=registry();
    std::sort(modules.begin(),modules.end(),[](const Module& a,const Module& b) {
        return a.order==b.order ? a.name<b.name : a.order<b.order;
    });
    std::set<std::string_view> known,selected;
    for (const auto& m:modules) {
        if (!m.build || m.name.empty() || m.name=="calibration" || m.name.find(',')!=m.name.npos)
            throw std::logic_error("invalid world module: "+m.name);
        if (!known.insert(m.name).second) throw std::logic_error("duplicate world module: "+m.name);
    }
    if (!only.empty()) for (;;) {
        auto comma=only.find(',');
        auto name=only.substr(0,comma);
        if (name.empty()) throw std::invalid_argument("empty module in --only");
        if (name=="calibration") throw std::invalid_argument("calibration must run alone");
        if (!known.contains(name)) throw std::invalid_argument("unknown module: "+std::string(name));
        selected.insert(name);
        if (comma==only.npos) break;
        only.remove_prefix(comma+1);
    }
    addCameras(scene);
    World world(scene);
    for (const auto& m:modules)
        if (selected.empty() || selected.contains(m.name)) m.build(world);
}

} // namespace polis
