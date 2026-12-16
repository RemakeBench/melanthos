#pragma once

#include "scene.hpp"
#include <memory>

namespace polis {

struct RenderOptions {
    int w=1280, h=720;
    int spp=8, bounces=2; // Number of indirect bounces beyond primary lighting
    uint32_t seed=42;
    bool clay=false, denoise=true;
    float exposure=0; // Additional exposure in EV
};

class Renderer {
public:
    explicit Renderer(const Scene& scene); // After Scene::build or Scene::load
    ~Renderer();
    void update(const Scene& scene); // Call after Scene::update
    // Interleaved sRGB8 in scanline order from top left. Prints device timings.
    std::vector<uint8_t> render(const Camera& camera, const RenderOptions& options);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace polis
