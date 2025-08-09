#pragma once

#include <glm/vec3.hpp>

using namespace glm;

namespace tridi {

struct Transform {
    vec3 position;
    vec3 rotation;
    vec3 scale;
};

} // namespace tridi