#include "world.hpp"

#include <array>
#include <stdexcept>

namespace polis {

void buildWorld(Scene& scene, std::string_view only) {
    // Replace the temporary calibration entry with city modules in dependency
    // order. The order of names in --only must never affect placement IDs.
    struct Module { std::string_view name; void (*build)(Scene&); };
    constexpr Module modules[]={{"calibration",buildCalibration}};
    std::array<bool,std::size(modules)> selected{};
    if (only.empty()) selected.fill(true);
    else for (;;) {
        auto comma=only.find(',');
        auto name=only.substr(0,comma);
        size_t i=0;
        while (i<selected.size() && modules[i].name!=name) i++;
        if (i==selected.size()) throw std::invalid_argument("unknown module: "+std::string(name));
        selected[i]=true;
        if (comma==only.npos) break;
        only.remove_prefix(comma+1);
    }
    for (size_t i=0;i<selected.size();i++) if (selected[i]) modules[i].build(scene);
}

} // namespace polis
