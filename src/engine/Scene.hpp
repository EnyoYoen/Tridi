#pragma once

#include <vector>

#include "Camera.hpp"
#include "Mesh.hpp"
#include "Light.hpp"

namespace tridi {

class Scene {
public:
    Scene() = default;
    Scene(const Camera& camera, const std::vector<Mesh>& meshes, const std::vector<PointLight>& lights)
        : camera(camera), meshes(meshes), lights(lights) {}
    virtual ~Scene() = default;

    void addMesh(const Mesh& mesh) {
        meshes.push_back(mesh);
    }
    void addLight(const PointLight& light) {
        lights.push_back(light);
    }
    void setCamera(const Camera& camera) {
        this->camera = camera;
    }

    Camera& getCamera() { return camera; }
    const std::vector<Mesh>& getMeshes() const { return meshes; }
    const std::vector<PointLight>& getLights() const { return lights; }

private:
    Camera camera;
    std::vector<Mesh> meshes;
    std::vector<PointLight> lights;
};

} // namespace tridi