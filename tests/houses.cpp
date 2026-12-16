// Snapshot published housing interfaces in registration order. Full
// precision lets a builder check coordinates against a prior assembly.
#include "world.hpp"
#include <cstdio>

namespace {
using namespace polis;
void coordinate(V3 p) {
    std::printf(" %a %a %a",p.x,p.y,p.z);
}
const WorldModule probe{"houseprobe",72,[](World& w) {
    for(const auto& a:w.anchors) {
        std::printf("anchor %s %a",a.tag.c_str(),a.yaw);
        coordinate(a.p);
        std::putchar('\n');
    }
    for(const auto& path:w.paths) {
        std::printf("path %s %a",path.tag.c_str(),path.width);
        for(auto p:path.points) coordinate(p);
        std::putchar('\n');
    }
}};
}
int main() {
    polis::Scene scene;
    polis::buildWorld(scene,"houses,houseprobe");
}
