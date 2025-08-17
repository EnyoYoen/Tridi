#pragma once

#include <string>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "define.hpp"
#include "Mesh.hpp"

namespace tridi {

class Shader {
public:
    Shader();
    ~Shader();

    void loadFromFile(const std::string& shaderPath);
    void loadFromString(const std::string& shader);
    void use() const;
    void waitFinished() const;

protected:
    static bool init;

    GLuint shaderProgram = 0;

private:
    GLuint createShaderProgram(const char* shader);
};

class RayTracingShader : public Shader {
public:
    RayTracingShader(u32 width, u32 height);
    ~RayTracingShader();

    void setMeshes(const std::vector<Mesh>& meshes);
    void dispatch(const vec3& cameraPosition, const mat4& invProj, const mat4& invView, u32 frame) const;
    void resetAccumulation(u32 frame);
    void blit() const;
    void dumpFramebuffer(u8 *pixelBuffer) const;

private:
    u32 width;
    u32 height;
    u32 resetFrame = 0;
    GLuint fbo;
    GLuint tex;
};

} // namespace tridi