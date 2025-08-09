#include "Camera.hpp"

#include <iostream> 

namespace tridi {

inline Plane normalizePlane(const Plane& p) {
    float len = length(p.normal);
    return { p.normal / len, p.d / len };
}

void Camera::computeFrustumPlanes() {
    mat4 VP = projectionMatrix * viewMatrix;

    frustum[0].normal = vec3(VP[0][3] + VP[0][0],
                             VP[1][3] + VP[1][0],
                             VP[2][3] + VP[2][0]);
    frustum[0].d      = VP[3][3] + VP[3][0];

    // Right
    frustum[1].normal = vec3(VP[0][3] - VP[0][0],
                             VP[1][3] - VP[1][0],
                             VP[2][3] - VP[2][0]);
    frustum[1].d      = VP[3][3] - VP[3][0];

    // Bottom
    frustum[2].normal = vec3(VP[0][3] + VP[0][1],
                             VP[1][3] + VP[1][1],
                             VP[2][3] + VP[2][1]);
    frustum[2].d      = VP[3][3] + VP[3][1];

    // Top
    frustum[3].normal = vec3(VP[0][3] - VP[0][1],
                             VP[1][3] - VP[1][1],
                             VP[2][3] - VP[2][1]);
    frustum[3].d      = VP[3][3] - VP[3][1];

    // Near
    frustum[4].normal = vec3(VP[0][3] + VP[0][2],
                             VP[1][3] + VP[1][2],
                             VP[2][3] + VP[2][2]);
    frustum[4].d      = VP[3][3] + VP[3][2];

    // Far
    frustum[5].normal = vec3(VP[0][3] - VP[0][2],
                             VP[1][3] - VP[1][2],
                             VP[2][3] - VP[2][2]);
    frustum[5].d      = VP[3][3] - VP[3][2];

    for (auto& p : frustum) {
        p = normalizePlane(p);
    }
}

void Camera::computeFrustumForModel(const mat4& invModelMatrix) {
    mat4 invTransM = transpose(invModelMatrix);

    for (int i = 0; i < 6; i++) {
        const Plane& p = frustum[i];
        vec4 planeVec(p.normal, p.d);
        vec4 newPlane = invTransM * planeVec;
        vec3 newNormal = vec3(newPlane);
        float len = length(newNormal);
        newNormal /= len;
        float newD = newPlane.w / len;
        modelFrustum[i] = { newNormal, newD };
    }
}

Camera::IntersectionResult Camera::AABBIntersectsFrustum(const AABB& aabb) const {
    const vec3& min = aabb.min;
    const vec3& max = aabb.max;

    const vec3 corners[8] = {
        {min.x, min.y, min.z},
        {max.x, min.y, min.z},
        {min.x, max.y, min.z},
        {max.x, max.y, min.z},
        {min.x, min.y, max.z},
        {max.x, min.y, max.z},
        {min.x, max.y, max.z},
        {max.x, max.y, max.z}
    };

    bool fullyInside = true;

    for (int i = 0; i < 6; ++i) {
        const Plane& plane = modelFrustum[i];
        int outsideCount = 0;

        for (int j = 0; j < 8; ++j) {
            float distance = dot(plane.normal, corners[j]) + plane.d;
            if (distance < 0)
                ++outsideCount;
        }

        if (outsideCount == 8) {
            return Outside;
        }

        if (outsideCount > 0) {
            fullyInside = false;
        }
    }

    return fullyInside ? Inside : Intersecting;
}
    
} // namespace tridi