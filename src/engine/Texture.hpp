#pragma once

#include <vector>
#include <iostream>

#include <glm/vec3.hpp>

#include "define.hpp"

using namespace glm;

namespace tridi {
    
struct Texture {
    Texture() = default;
    Texture(const std::vector<vec3>& textureData, i64 width, i64 height)
        : texture(textureData), textureWidth(width), textureHeight(height) { }

    std::vector<vec3> texture;
    i64 textureWidth = 0;
    i64 textureHeight = 0;

};

} // namespace tridi