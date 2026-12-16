#pragma once

#include "../core.hpp"

namespace polis {

// Shared solar centre for the six morning views and the stepped lane survey.
HD V3 morningSun() { return normalize(V3(.884f,1,.334f)); }

} // namespace polis
