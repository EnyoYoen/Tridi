#pragma once

#include <glm/vec3.hpp>

#include "../Mesh.hpp"

using namespace glm;

namespace tridi {

class Cube : public Mesh {
public:
    Cube(const vec3& position = { 0.0f, 0.0f, 0.0f },
         const vec3& rotation = { 0.0f, 0.0f, 0.0f },
         const float size = 1.0f)
        : Mesh(position, rotation, {
            { -size, -size,  size },
            {  size, -size,  size },
            {  size,  size,  size },
            { -size,  size,  size },
            { -size, -size, -size },
            {  size, -size, -size },
            {  size,  size, -size },
            { -size,  size, -size }
        },
        {
            // Front face
            { 0, 1, 2 }, { 2, 3, 0 },
            // Right face
            { 1, 5, 6 }, { 6, 2, 1 },
            // Back face
            { 5, 4, 7 }, { 7, 6, 5 },
            // Left face
            { 4, 0, 3 }, { 3, 7, 4 },
            // Top face
            { 3, 2, 6 }, { 6, 7, 3 },
            // Bottom face
            { 4, 5, 1 }, { 1, 0, 4 }
        }, 
        { },
        {
            {  0,  0,  1 }, {  0,  0,  1 }, // Front
            {  1,  0,  0 }, {  1,  0,  0 }, // Right
            {  0,  0, -1 }, {  0,  0, -1 }, // Back
            { -1,  0,  0 }, { -1,  0,  0 }, // Left
            {  0,  1,  0 }, {  0,  1,  0 }, // Top
            {  0, -1,  0 }, {  0, -1,  0 }  // Bottom
        },
        { }
    ) {}
};

} // namespace tridi