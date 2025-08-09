#pragma once

#include <glm/vec3.hpp>

using namespace glm;

namespace tridi {

struct Plane {
    vec3 normal;
    float d;
};

} // namespace tridi