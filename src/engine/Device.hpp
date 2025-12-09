#pragma once

#include <vector>
#include <string>

#include "define.hpp"
#include "Scene.hpp"
#include "Shader.hpp"

namespace tridi {

class Device {
public:
    Device(const u16 width, const u16 height, const Scene& scene);
    ~Device();

    void initialize();
    void update();
    void shutdown();

    void addModel(const Mesh& mesh);
    void resetAccumulation();

    void setScene(Scene& scene) { this->scene = scene; }

    const u8* getPixelBuffer() const { return pixelBuffer; }
    u16 getWidth() const { return width; }
    u16 getHeight() const { return height; }
    Scene& getScene() { return scene; }

    u8 BVHDepth = 5;
    bool wireframe = false;
    bool drawBVH = false;
    bool rotate = false;
    int shading = 3;

private:
    u16 width;
    u16 height;
    u32 pixelBufferSize;
    u8* pixelBuffer = nullptr;
    u32 zBufferSize; 
    f32* zBuffer = nullptr;

    Scene scene;

    bool raytracingEnabled = false;
    float angle = 0.0f;
    RayTracingShader *rayTracingShader = nullptr;
    u32 frame = 0;

    ivec3 sampleTexture(i32 index, const std::vector<vec2>& textureCoords, const Texture& texture, ivec3 defaultColor);
    std::tuple<ivec3, ivec3, ivec3> sampleTextureTriangle(const ivec3& mapping, const std::vector<vec2>& textureCoords, const Texture& texture, ivec3 defaultColor);

    void createPixelBuffer();
    void drawGradient();
    void drawPixel(i32 x, i32 y, f32 z, u8 r, u8 g, u8 b, u8 a);
    void drawLine(const vec3 p0, const vec3 p1, u8 r, u8 g, u8 b, u8 a);
    void drawScanline(int x0, int x1, int y, u8 r, u8 g, u8 b, u8 a);
    void fillFlatBottomTriangle(ivec2 v0, ivec2 v1, ivec2 v2, u8 r, u8 g, u8 b, u8 a);
    void fillFlatTopTriangle(ivec2 v0, ivec2 v1, ivec2 v2, u8 r, u8 g, u8 b, u8 a);
    void drawTriangle(const vec3& v0, const vec3& v1, const vec3& v2, u8 r, u8 g, u8 b, u8 a);
    void drawTriangleBarycentric(const vec3& v0, const vec3& v1, const vec3& v2, u8 r, u8 g, u8 b, u8 a);
    void drawFlatTriangle(const ivec3& index, const std::vector<vec3>& vertices, const std::vector<vec3>& flattenedVertices, u8 r, u8 g, u8 b, u8 a);
    void drawGouraudTriangle(const ivec3& index, const ivec3& mapping, const std::vector<vec3>& vertices,  const std::vector<vec3>& normals, const std::vector<vec3>& flattenedVertices, const std::tuple<ivec3, ivec3, ivec3>& colors, u8 a);
    void drawPhongTriangle(const ivec3& index, const ivec3& mapping, const std::vector<vec3>& vertices,  const std::vector<vec3>& normals, const std::vector<vec3>& flattenedVertices, const std::tuple<ivec3, ivec3, ivec3>& colors, u8 a);
    void drawAABB(const AABB& aabb, const mat4& pvmMatrix, u8 r, u8 g, u8 b, u8 a);
    void drawBVHDepth(const BVH& bvh, const mat4& pvmMatrix, u32 depth, u8 r, u8 g, u8 b, u8 a);
    void raytrace();
};

} // namespace tridi