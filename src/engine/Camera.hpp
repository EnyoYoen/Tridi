#pragma once

#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Plane.hpp"
#include "AABB.hpp"

using namespace glm;

namespace tridi {

class Camera {
public:
    enum IntersectionResult {
        Outside,
        Inside,
        Intersecting
    };

    Camera(const vec3& position = vec3(0.0f, 0.0f, 0.0f),
           const vec3& direction = vec3(1.0f, 0.0f, 0.0f),
           float fovY = 45.0f, float aspectRatio = 16.0f / 9.0f,
           float nearPlane = 0.1f, float farPlane = 100.0f)
        : position(position), direction(direction) {
        viewMatrix = lookAt(position, position + normalize(direction), vec3(0.0f, 1.0f, 0.0f));
        projectionMatrix = perspective(radians(fovY), aspectRatio, nearPlane, farPlane);
        computeFrustumPlanes();
    }
    virtual ~Camera() = default;

    void setPosition(const vec3& newPosition) {
        position = newPosition;
        viewMatrix = lookAt(position, position + normalize(direction), vec3(0.0f, 1.0f, 0.0f));
        computeFrustumPlanes();
    }
    void setDirection(const vec3& newDirection) {
        direction = normalize(newDirection);
        viewMatrix = lookAt(position, position + normalize(direction), vec3(0.0f, 1.0f, 0.0f));
        computeFrustumPlanes();
    }

    const mat4& getViewMatrix() const {
        return viewMatrix;
    }
    const mat4& getProjectionMatrix() const {
        return projectionMatrix;
    }
    const vec3& getDirection() const {
        return direction;
    }
    const vec3& getPosition() const {
        return position;
    }
    const Plane* getFrustumPlanes() const {
        return frustum;
    }

    void computeFrustumForModel(const mat4& invModelMatrix);
    
    IntersectionResult AABBIntersectsFrustum(const AABB& aabb) const;

private:
    vec3 position{0.0f, 0.0f, 0.0f};
    vec3 direction{1.0f, 0.0f, 0.0f};

    mat4 viewMatrix;
    mat4 projectionMatrix;

    Plane frustum[6];
    Plane modelFrustum[6];

    void computeFrustumPlanes();
};

} // namespace tridi