#pragma once 

#include <glm/vec3.hpp>

using namespace glm;

namespace tridi {

struct Material {
public:
    Material() = default;
    Material(const vec3& color, const vec3& specularColor, float specularProbability, float smoothness)
        : color(color), specularColor(specularColor), specularProbability(specularProbability), smoothness(smoothness) {}
        
    vec3 color = vec3(0.0f, 0.5f, 0.5f);
    vec3 specularColor = vec3(0.5f, 0.5f, 0.0f);
    float specularProbability = 0.1f; 
    float smoothness = 0.5f; 
};

} // namespace tridi
