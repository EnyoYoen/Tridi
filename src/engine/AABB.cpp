#include "AABB.hpp"

namespace tridi {

AABB::AABB(const vec3& v1, const vec3& v2, const vec3& v3) {
    min = vec3(fmin(v1.x, fmin(v2.x, v3.x)),
                fmin(v1.y, fmin(v2.y, v3.y)),
                fmin(v1.z, fmin(v2.z, v3.z)));
    max = vec3(fmax(v1.x, fmax(v2.x, v3.x)),
                fmax(v1.y, fmax(v2.y, v3.y)),
                fmax(v1.z, fmax(v2.z, v3.z)));
}

bool AABB::intersects(const AABB& other) const {
    return (min.x <= other.max.x && max.x >= other.min.x &&
            min.y <= other.max.y && max.y >= other.min.y &&
            min.z <= other.max.z && max.z >= other.min.z);
}

HitInfo AABB::intersects(const Ray& ray) const {
    HitInfo hitInfo;
    hitInfo.hit = false;

    const vec3& p = ray.origin;
    const vec3& d = ray.direction;

    float tmin = 0.0f;       // Start with the minimum distance (can be -FLT_MAX for entire ray)
    float tmax = FLT_MAX;    // Maximum allowable distance for the ray (segment length or ∞)

    // Iterate over each axis (x, y, z)
    for (int i = 0; i < 3; i++)
    {
        // If the ray is parallel to the slab (AABB plane pair)
        if (abs(d[i]) < 2e-8)
        {
            // If the origin is outside the slab, there's no intersection
            if (p[i] < min[i] || p[i] > max[i])
                return hitInfo;
        }
        else
        {
            // Compute the intersection t-values for the near and far planes of the slab
            float ood = ray.invDirection[i];
            float t1 = (min[i] - p[i]) * ood;
            float t2 = (max[i] - p[i]) * ood;

            // Ensure t1 is the intersection with the near plane, and t2 with the far plane
            if (t1 > t2)
            {
                float temp = t1; // Swap t1 and t2
                t1 = t2;
                t2 = temp;
            }

            // Update tmin and tmax to compute the intersection interval
            tmin = std::max(tmin, t1);
            tmax = std::min(tmax, t2);

            // If the interval becomes invalid, there is no intersection
            if (tmin > tmax)
                return hitInfo;
        }
    }

    // If we reach here, the ray intersects the AABB on all 3 axes
    vec3 q = p + d * tmin; // Compute the intersection point
    hitInfo.position = q;
    hitInfo.normal = vec3(0.0f); 
    hitInfo.distance = tmin;
    hitInfo.hit = true;
    
    return hitInfo;
}

int AABB::getLongestAxis() const {
    float dx = max.x - min.x;
    float dy = max.y - min.y;
    float dz = max.z - min.z;

    if (dx >= dy && dx >= dz) {
        return 0; // X-axis
    } else if (dy >= dx && dy >= dz) {
        return 1; // Y-axis
    } else {
        return 2; // Z-axis
    }
}

AABB AABB::computeEnclosingAABB(const std::vector<vec3>& vertices, const std::vector<ivec3>& indices, const std::vector<u32>& triangleIndicesReferences, u32 startTriangleIndex, u32 triangleCount) {
    if (vertices.empty() || indices.empty()) {
        return AABB();
    }

    vec3 min = vec3(std::numeric_limits<float>::max());
    vec3 max = vec3(std::numeric_limits<float>::lowest());

    for (u32 i = startTriangleIndex; i < startTriangleIndex + triangleCount; ++i) {
        const ivec3& index = indices[triangleIndicesReferences[i]];
        const vec3& v1 = vertices[index.x];
        const vec3& v2 = vertices[index.y];
        const vec3& v3 = vertices[index.z];

        min = vec3(fmin(min.x, fmin(v1.x, fmin(v2.x, v3.x))),
                   fmin(min.y, fmin(v1.y, fmin(v2.y, v3.y))),
                   fmin(min.z, fmin(v1.z, fmin(v2.z, v3.z))));

        max = vec3(fmax(max.x, fmax(v1.x, fmax(v2.x, v3.x))),
                   fmax(max.y, fmax(v1.y, fmax(v2.y, v3.y))),
                   fmax(max.z, fmax(v1.z, fmax(v2.z, v3.z))));
    }

    return AABB(min, max);
}

} // namespace tridi