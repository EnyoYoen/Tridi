#pragma once

#include <glm/vec3.hpp>

using namespace glm;

namespace tridi {

struct Ray {
    vec3 origin;
    vec3 direction;
    vec3 invDirection; 
};

struct HitInfo {
    vec3 position;
    vec3 normal;
    float distance;
    bool hit;
};

}