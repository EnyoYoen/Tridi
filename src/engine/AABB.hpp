#pragma once

#include <vector>

#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>

#include "define.hpp"
#include "Ray.hpp"

using namespace glm;

namespace tridi {

struct AABB {
    vec3 min;
    vec3 max;

    AABB() : min(vec3(0.0f)), max(vec3(0.0f)) {}
    AABB(const vec3& min, const vec3& max) : min(min), max(max) {}
    AABB(const vec3& v1, const vec3& v2, const vec3& v3);

    bool intersects(const AABB& other) const;
    HitInfo intersects(const Ray& ray) const;
    int getLongestAxis() const;

    static AABB computeEnclosingAABB(const std::vector<vec3>& vertices, const std::vector<ivec3>& indices, const std::vector<u32>& triangleIndicesReferences, u32 startTriangleIndex, u32 triangleCount); 
};

} // namespace tridi