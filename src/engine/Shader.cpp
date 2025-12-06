#include "Shader.hpp"

#include <fstream>
#include <sstream>
#include <iostream>

#include <glm/gtc/type_ptr.hpp>

namespace tridi {

bool Shader::init = false;

Shader::Shader() {
    if (!init) {
        if (glfwInit() && glewInit() == GLEW_OK) {
            init = true;
        }
    }
}

Shader::~Shader() {
    if (shaderProgram != 0) {
        glDeleteProgram(shaderProgram);
        shaderProgram = 0;
    }
}

void Shader::loadFromFile(const std::string& shaderPath) {
    if (!init) return;

    std::ifstream shaderFile(shaderPath);
    if (!shaderFile.is_open()) {
        throw std::runtime_error("Failed to open shader file: " + shaderPath);
    }

    std::stringstream shaderStream;
    shaderStream << shaderFile.rdbuf();
    shaderFile.close();

    loadFromString(shaderStream.str());
}

void Shader::loadFromString(const std::string& shader) {
    if (!init) return;

    if (shaderProgram != 0) {
        glDeleteProgram(shaderProgram);
        shaderProgram = 0;
    }
    shaderProgram = createShaderProgram(shader.c_str());
    if (shaderProgram == 0) {
        throw std::runtime_error("Failed to create shader program from string.");
    }
}

void Shader::use() const {
    if (!init) return;

    if (shaderProgram != 0) {
        glUseProgram(shaderProgram);
    }
}

void Shader::waitFinished() const {
    if (!init) return;

    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

GLuint Shader::createShaderProgram(const char* src) {
    if (!init) return 0;

    GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(shader, 512, nullptr, log);
        glDeleteShader(shader);
        return 0; 
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, shader);
    glLinkProgram(program);

    glDeleteShader(shader);
    return program;
}


RayTracingShader::RayTracingShader(u32 width, u32 height) : Shader(), width(width), height(height) {
    if (!init) return;

    try {
        loadFromFile("../src/engine/Shaders/ray_tracing.glsl");
    } catch (const std::exception& e) {
        std::cerr << "Error loading ray tracing shader: " << e.what() << std::endl;
        return;
    }
    
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA32F, width, height);
    glBindImageTexture(0, tex, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA32F);
    
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
}

RayTracingShader::~RayTracingShader() {
    if (tex) {
        glDeleteTextures(1, &tex);
        tex = 0;
    }
    if (fbo) {
        glDeleteFramebuffers(1, &fbo);
        fbo = 0;
    }
}

struct GpuBVHNode {
    vec3 bboxMin;
    u32 index;
    vec3 bboxMax;
    u32 trianglesCount;
};

struct GpuMesh {
    uint32_t vertexOffset;
    uint32_t indexOffset;
    uint32_t normalOffset;
    uint32_t normalMappingOffset;
    uint32_t bvhOffset;
    uint32_t bvhCount;
};

struct GpuMaterial {
    vec4 color;
    vec4 specularColor;
    f32 specularProbability;
    f32 smoothness;
};

void RayTracingShader::setMeshes(const std::vector<Mesh>& meshes) {
    if (!init) return;

    u64 verticesCount = 0;
    u64 indicesCount = 0;
    u64 normalsCount = 0;
    u64 normalMappingCount = 0;
    u64 bvhNodesCount = 0;
    for (const auto& mesh : meshes) {
        verticesCount += mesh.getVertices().size();
        indicesCount += mesh.getIndices().size();
        normalsCount += mesh.getNormals().size();
        normalMappingCount += mesh.getNormalMapping().size();
        bvhNodesCount += mesh.getBVH().nodes.size();
    }

    std::vector<vec4> vertices(verticesCount);
    std::vector<vec4> normals(normalsCount);
    std::vector<ivec4> indices(indicesCount);
    std::vector<ivec4> normalMapping(normalMappingCount);
    std::vector<GpuBVHNode> bvhNodes(bvhNodesCount);
    std::vector<GpuMesh> gpuMeshes(meshes.size());
    std::vector<GpuMaterial> gpuMaterials(meshes.size());

    u64 vertexOffset = 0;
    u64 indexOffset = 0;
    u64 normalOffset = 0;
    u64 normalMappingOffset = 0;
    u64 bvhOffset = 0;
    for (size_t i = 0; i < meshes.size(); ++i) {
        const auto& mesh = meshes[i];
        const auto& meshVertices = mesh.getVertices();
        const auto& meshNormals = mesh.getNormals();
        const auto& meshNormalMapping = mesh.getNormalMapping();
        const auto& meshIndices = mesh.getIndices();
        const auto& bvhNodesVec = mesh.getBVH().nodes;
        const auto& triangleReferences = mesh.getBVH().triangleIndicesReferences;

        gpuMeshes[i].vertexOffset = static_cast<uint32_t>(vertexOffset);
        gpuMeshes[i].indexOffset = static_cast<uint32_t>(indexOffset);
        gpuMeshes[i].normalOffset = static_cast<uint32_t>(normalOffset);
        gpuMeshes[i].normalMappingOffset = static_cast<uint32_t>(normalMappingOffset);
        gpuMeshes[i].bvhOffset = static_cast<uint32_t>(bvhOffset);
        gpuMeshes[i].bvhCount = static_cast<uint32_t>(bvhNodesVec.size());
        
        Material material = mesh.getMaterial();
        gpuMaterials[i].color = vec4(material.color, 1.0f);
        gpuMaterials[i].specularColor = vec4(material.specularColor, 1.0f);
        gpuMaterials[i].specularProbability = material.specularProbability;
        gpuMaterials[i].smoothness = material.smoothness;

        std::cout << "Mesh " << i << ": "
                  << "Vertices: " << meshVertices.size() << ", "
                  << "Indices: " << meshIndices.size() << ", "
                  << "Normals: " << meshNormals.size() << ", "
                  << "Normal Mapping: " << meshNormalMapping.size() << ", "
                  << "BVH Nodes: " << bvhNodesVec.size() << std::endl;

        // Copy vertices
        for (size_t j = 0; j < meshVertices.size(); ++j) {
            vertices[vertexOffset + j] = vec4(meshVertices[j], 1.0f);
        }

        for (size_t j = 0; j < meshNormals.size(); ++j) {
            normals[normalOffset + j] = vec4(meshNormals[j], 0.0f);
        }
        
        // Copy triangle indices in BVH order using the indirection array
        for (size_t j = 0; j < triangleReferences.size(); ++j) {
            u32 originalIndex = triangleReferences[j];
            indices[indexOffset + j] = ivec4(meshIndices[originalIndex], 0);
        }

        for (size_t j = 0; j < triangleReferences.size(); ++j) {
            u32 originalIndex = triangleReferences[j];
            normalMapping[normalMappingOffset + j] = ivec4(meshNormalMapping[originalIndex], 0);
        }

        for (size_t j = 0; j < bvhNodesVec.size(); ++j) {
            const auto& node = bvhNodesVec[j];
            bvhNodes[bvhOffset + j].bboxMin = node->boundingBox.min;
            bvhNodes[bvhOffset + j].bboxMax = node->boundingBox.max;
            if (node->childIndex) {
                // Internal node - store child indices relative to the mesh's BVH offset
                bvhNodes[bvhOffset + j].index = node->childIndex;
                bvhNodes[bvhOffset + j].trianglesCount = 0;
            } else {
                // Leaf node - store triangle index and count  
                bvhNodes[bvhOffset + j].index = node->trianglesIndex;
                bvhNodes[bvhOffset + j].trianglesCount = node->trianglesCount;
            }
        }

        vertexOffset += meshVertices.size();
        indexOffset += meshIndices.size();
        normalOffset += meshNormals.size();
        normalMappingOffset += meshNormalMapping.size();
        bvhOffset += bvhNodesVec.size();
    }


    GLuint ssboVertices, ssboIndices, ssboNormals, ssboNormalMapping, ssboBVH, ssboMeshes, ssboMaterials;

    glGenBuffers(1, &ssboVertices);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboVertices);
    glBufferData(GL_SHADER_STORAGE_BUFFER, vertices.size() * sizeof(vec4),
                vertices.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, ssboVertices);

    glGenBuffers(1, &ssboIndices);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboIndices);
    glBufferData(GL_SHADER_STORAGE_BUFFER, indices.size() * sizeof(ivec4),
                indices.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, ssboIndices);

    glGenBuffers(1, &ssboNormals);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboNormals);
    glBufferData(GL_SHADER_STORAGE_BUFFER, normals.size() * sizeof(vec4),
                normals.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, ssboNormals);

    glGenBuffers(1, &ssboNormalMapping);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboNormalMapping);
    glBufferData(GL_SHADER_STORAGE_BUFFER, normalMapping.size() * sizeof(ivec4),
                normalMapping.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, ssboNormalMapping);

    glGenBuffers(1, &ssboBVH);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboBVH);
    glBufferData(GL_SHADER_STORAGE_BUFFER, bvhNodes.size() * sizeof(GpuBVHNode),
                bvhNodes.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, ssboBVH);

    glGenBuffers(1, &ssboMeshes);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboMeshes);
    glBufferData(GL_SHADER_STORAGE_BUFFER, gpuMeshes.size() * sizeof(GpuMesh),
                gpuMeshes.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, ssboMeshes);

    glGenBuffers(1, &ssboMaterials);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboMaterials);
    glBufferData(GL_SHADER_STORAGE_BUFFER, gpuMaterials.size() * sizeof(GpuMaterial),
                gpuMaterials.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 7, ssboMaterials);
}

void RayTracingShader::dispatch(const vec3& cameraPosition, const mat4& invProj, const mat4& invView, u32 frame) const {
    if (!init) return;
    
    Shader::use();

    GLint locCamPos       = glGetUniformLocation(shaderProgram, "uCameraPosition");
    GLint locInvProj      = glGetUniformLocation(shaderProgram, "uInvProj");
    GLint locInvView      = glGetUniformLocation(shaderProgram, "uInvView");
    GLint locWidth        = glGetUniformLocation(shaderProgram, "uWidth");
    GLint locHeight       = glGetUniformLocation(shaderProgram, "uHeight");
    GLint locMaxBounce    = glGetUniformLocation(shaderProgram, "maxBounce");
    GLint locRaysPerPixel = glGetUniformLocation(shaderProgram, "raysPerPixel");
    GLint locFrame        = glGetUniformLocation(shaderProgram, "frame");

    glUniform3fv(locCamPos, 1, value_ptr(cameraPosition));
    glUniformMatrix4fv(locInvProj, 1, GL_FALSE, value_ptr(invProj));
    glUniformMatrix4fv(locInvView, 1, GL_FALSE, value_ptr(invView));
    glUniform1ui(locWidth, width);
    glUniform1ui(locHeight, height);
    glUniform1ui(locMaxBounce, 5); 
    glUniform1ui(locRaysPerPixel, 1);
    glUniform1ui(locFrame, frame - resetFrame);
    
    glDispatchCompute((width + 15) / 16, (height + 15) / 16, 1);    
}

void RayTracingShader::resetAccumulation(u32 frame) {
    if (!init) return;

    resetFrame = frame;
    
    // Clear the texture to black to restart accumulation
    glBindTexture(GL_TEXTURE_2D, tex);
    std::vector<float> clearData(width * height * 4, 0.0f);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_FLOAT, clearData.data());
}

void RayTracingShader::blit() const {
    if (!init) return;

    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 4);
    glBlitFramebuffer(
        0, 0, width, height,
        0, 0, width, height,
        GL_COLOR_BUFFER_BIT, GL_NEAREST
    );
}

void RayTracingShader::dumpFramebuffer(u8 *pixelBuffer) const {
    if (!init) return;

    glReadPixels(
        0, 0, width, height,
        GL_RGBA, GL_UNSIGNED_BYTE,
        pixelBuffer
    );
}

} // namespace tridi