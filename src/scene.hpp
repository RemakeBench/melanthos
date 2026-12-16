#pragma once
#include "core.hpp"

#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace polis {

using MeshId = uint32_t;

// Small reusable meshes in local coordinates keep instancing cheap. Winding
// is CCW from outside. Smooth normals are optional, in the same local space.
struct Mesh {
    std::vector<Tri> tris;
    std::vector<Smooth> normals;
    void tri(V3 a,V3 b,V3 c,Mat mat,Tint color=WHITE);
    void smooth(V3 a,V3 b,V3 c,V3 na,V3 nb,V3 nc,Mat mat,Tint color=WHITE);
    void quad(V3 a,V3 b,V3 c,V3 d,Mat mat,Tint color=WHITE) {
        tri(a,b,c,mat,color);
        tri(a,c,d,mat,color);
    }
};

// Transform relative to a rest pose, sampled at absolute time in seconds.
// Rotate about a mesh-local pivot/axis by angle*sin(2*pi*hz*t+phase),
// then apply the placement matrix, then add (velocity*t + amplitude*sin)
// in WORLD metres. Use matching phases for articulated subassemblies.
// Translation also has first-order motion blur across the centred shutter.
struct Motion {
    V3 velocity{}, amplitude{};
    float hz=1, phase=0;
    V3 pivot{}, axis{0,1,0};
    float angle=0;
};

struct NamedCamera {
    std::string name;
    Camera camera;
};

struct InventoryItem {
    std::string label; // placement label, defaulting to mesh name
    V3 lo,hi;          // world bounds including shutter motion
    uint64_t instances, triangles; // triangles after instancing
};

class Scene {
public:
    // Direct GPU uploads. The first three arrays remain constant across frames.
    std::vector<Tri> tris;
    std::vector<Smooth> smooth;
    std::vector<Node> blas, tlas;
    std::vector<Instance> instances;
    std::vector<Lamp> lamps;
    std::vector<Plume> plumes;
    std::vector<Wake> wakes;
    std::vector<NamedCamera> cameras;
    float time=0, shutter=0;

    // addMesh compiles a BLAS. Reuse the returned id in place(). Pass
    // std::move(mesh) to release its input storage after building.
    MeshId addMesh(std::string_view name,Mesh mesh);
    uint32_t place(MeshId mesh,const Affine& pose={},Mat mat=INHERIT,Tint color=WHITE,
                   const Motion& motion={},std::string_view label={});
    // Attach or replace a copied mesh-local cycle. Supply at least two
    // uniformly spaced samples, omitting the duplicate endpoint. hz > 0,
    // phase in radians. The pose and its Motion carry the sampled object:
    // world translation * pose * pivot rotation * cycle(t). Call build()
    // or update() after edits. Keyframes must share the same handedness.
    void animate(uint32_t placementId,std::span<const Affine> cycle,float hz,float phase=0);
    void addCamera(std::string_view name,const Camera& camera);
    const Camera* findCamera(std::string_view name) const;
    std::vector<InventoryItem> inventory() const;
    size_t meshCount() const { return meshes_.size(); }
    // Stable placement order, also available before the TLAS is built.
    // The transform and velocity follow the current time and shutter.
    uint32_t placementCount() const { return uint32_t(placements_.size()); }
    // Original rest transform for static cutaways without inverse roundoff.
    Affine placementPose(uint32_t id) const { return placements_.at(id).pose; }
    Instance placementInstance(uint32_t id) const {
        if (id>=placementCount()) throw std::out_of_range("placement id");
        V3 lo,hi;
        return evaluate(id,lo,hi);
    }
    std::string_view label(uint32_t placementId) const;

    // Build TLAS after all placements, then update for each new frame. Times
    // are absolute seconds, shutter is full exposure duration in seconds.
    void build(float time=0,float shutter=1.f/30);
    void update(float time,float shutter);

    // Local binary cache of compiled data, animation, inventory and cameras.
    // Save after build(); load returns a renderable scene, still animatable.
    void save(const std::filesystem::path& file) const;
    static Scene load(const std::filesystem::path& file);

private:
    struct Shape {
        uint32_t name, root, count;
    };
    struct Placement {
        Affine pose;
        MeshId mesh;
        Mat mat;
        Tint color;
        uint32_t motion, label;
    };
    std::vector<Shape> meshes_;
    std::vector<Placement> placements_;
    std::vector<Motion> motions_;
    // Each moving placement owns one Motion. Only those indices need a
    // cycle lookup, leaving static placements and their cache layout intact.
    struct Cycle {
        uint32_t motion;
        float hz,phase;
        std::vector<Affine> samples;
    };
    std::vector<Cycle> cycles_;
    std::vector<uint32_t> cycleByMotion_;
    std::vector<std::string> labels_;
    std::unordered_map<std::string,uint32_t> lookup_;
    uint32_t intern(std::string_view label);
    Instance evaluate(uint32_t id,V3& lo,V3& hi) const;
};

} // namespace polis
