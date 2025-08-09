#pragma once 

#include <vector>
#include <chrono>
#include <iostream>

#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Texture.hpp"
#include "BVH.hpp"
#include "Camera.hpp"

using namespace glm;

namespace tridi {

class Mesh {
public:
    Mesh(const vec3& position, const vec3& rotation, 
         const std::vector<vec3>& vertices, const std::vector<ivec3>& indices,
         const std::vector<vec3>& normals, const std::vector<ivec3>& normalMapping, const std::vector<vec3>& faceNormals,
         const std::vector<vec2>& textureCoords = {}, const std::vector<ivec3>& textureMapping = {})
        : vertices(vertices), indices(indices), 
          normals(normals), normalMapping(normalMapping), faceNormals(faceNormals),
          textureCoords(textureCoords), textureMapping(textureMapping) {
            modelMatrix = mat4(1.0f);
            modelMatrix = rotate(modelMatrix, rotation.x, vec3(1.0f, 0.0f, 0.0f));
            modelMatrix = rotate(modelMatrix, rotation.y, vec3(0.0f, 1.0f, 0.0f));
            modelMatrix = rotate(modelMatrix, rotation.z, vec3(0.0f, 0.0f, 1.0f));
            modelMatrix = translate(modelMatrix, position);
            auto start = std::chrono::high_resolution_clock::now();
            bvh.build(vertices, indices, modelMatrix);
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
            std::cout << "BVH build took " << duration << " micros\n";
        }
    Mesh() = default;
    virtual ~Mesh() = default;

    void transform(const mat4& transformation) {
        modelMatrix = transformation * modelMatrix;
    }
    void setPosition(const vec3& position) {
        vec3 rotation = getRotation();
        modelMatrix = mat4(1.0f);
        modelMatrix = rotate(modelMatrix, rotation.x, vec3(1.0f, 0.0f, 0.0f));
        modelMatrix = rotate(modelMatrix, rotation.y, vec3(0.0f, 1.0f, 0.0f));
        modelMatrix = rotate(modelMatrix, rotation.z, vec3(0.0f, 0.0f, 1.0f));
        modelMatrix = translate(modelMatrix, position);
        auto start = std::chrono::high_resolution_clock::now();
        bvh.build(vertices, indices, modelMatrix);
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
        std::cout << "BVH build took " << duration << " micros\n";
    }
    void setRotation(const vec3& rotation) {
        vec3 position = getPosition();
        modelMatrix = mat4(1.0f);
        modelMatrix = rotate(modelMatrix, rotation.x, vec3(1.0f, 0.0f, 0.0f));
        modelMatrix = rotate(modelMatrix, rotation.y, vec3(0.0f, 1.0f, 0.0f));
        modelMatrix = rotate(modelMatrix, rotation.z, vec3(0.0f, 0.0f, 1.0f));
        modelMatrix = translate(modelMatrix, position);
        auto start = std::chrono::high_resolution_clock::now();
        bvh.build(vertices, indices, modelMatrix);
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
        std::cout << "BVH build took " << duration << " micros\n";
    }
    void setTexture(const Texture& textureData) {
        texture = textureData;
    }
    void setScale(const vec3& scale) {
        this->scale = scale;
    }

    vec3 getPosition() const {
        return vec3(modelMatrix[3][0], modelMatrix[3][1], modelMatrix[3][2]);
    }
    vec3 getRotation() const {
        float pitch = atan2(modelMatrix[2][1], modelMatrix[2][2]);
        float yaw = atan2(-modelMatrix[2][0], sqrt(modelMatrix[2][1] * modelMatrix[2][1] + modelMatrix[2][2] * modelMatrix[2][2]));
        float roll = atan2(modelMatrix[1][0], modelMatrix[0][0]);
        return vec3(pitch, yaw, roll);
    }

    const mat4 getModelMatrix() const { return glm::scale(modelMatrix, scale); };
    const std::vector<vec3>& getVertices() const { return vertices; }
    const std::vector<ivec3>& getIndices() const { return indices; }
    const std::vector<vec3>& getNormals() const { return normals; }
    const std::vector<ivec3>& getNormalMapping() const { return normalMapping; }
    const std::vector<vec3>& getFaceNormals() const { return faceNormals; }
    const std::vector<vec2>& getTextureCoords() const { return textureCoords; }
    const std::vector<ivec3>& getTextureMapping() const { return textureMapping; }
    const Texture& getTexture() const { return texture; }
    const BVH& getBVH() const { return bvh; }

    bool hasTexture() const { return !texture.texture.empty(); }
    bool valid() const { return !vertices.empty(); }

    const std::vector<const BVHNode *>& getTrianglesVisibility(const Camera& camera);

    std::vector<vec3> vertices;
    std::vector<vec3> normals;
    std::vector<ivec3> indices;
    std::vector<ivec3> normalMapping;
    std::vector<vec3> faceNormals;
    std::vector<vec2> textureCoords;
    std::vector<ivec3> textureMapping;
    Texture texture;
    BVH bvh;
    std::vector<const BVHNode *> visibilityCache;

private:
    mat4 modelMatrix;
    vec3 scale = vec3(1.0f, 1.0f, 1.0f);
};

} // namespace tridi