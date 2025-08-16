#pragma once

#include <vector>
#include <iostream>

#include <glm/vec3.hpp>

#include "define.hpp"
#include "AABB.hpp"
#include "Ray.hpp"

using namespace glm;

namespace tridi {

class BVHNode {
public:
    BVHNode() = default;
    ~BVHNode() = default;

    AABB boundingBox;
    u32 trianglesIndex = 0;
    u32 trianglesCount = 0;
    u32 childIndex = 0;
};

class BVH {
public:
    BVH() = default;
    ~BVH() = default;

    void build(const std::vector<vec3>& vertices, const std::vector<ivec3>& indices);

    HitInfo intersect(const Ray& ray, const std::vector<vec3>& vertices, const std::vector<ivec3>& indices) const;
    HitInfo intersectTriangle(const Ray& ray, const vec3& v0, const vec3& v1, const vec3& v2) const;

    const BVHNode& getRoot() const { return *nodes[0]; }

    const static size_t MAX_DEPTH = 16;
    
    std::vector<BVHNode*> nodes;
    std::vector<u32> triangleIndicesReferences;

private:
    static vec3 centroid(const vec3& v1, const vec3& v2, const vec3& v3) {
        return (v1 + v2 + v3) / 3.0f;
    }

    void buildRecursive(u32 nodeIndex, const std::vector<vec3>& vertices, const std::vector<ivec3>& indices, std::vector<u32>& triangleIndicesReferences, u32 startTriangleIndex, u32 triangleCount, size_t depth = 0);
};

} // namespace tridi