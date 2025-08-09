#pragma once

#include <glm/vec3.hpp>

using namespace glm;

namespace tridi {

class PointLight {
public:
    PointLight(const vec3& position, const vec3& color, float intensity)
        : position(position), color(color), intensity(intensity) {}

    vec3 position;
    vec3 color;
    float intensity;
};

} // namespace tridi