#include "ObjParser.hpp"

#include <fstream>
#include <sstream>

#include "../define.hpp"

namespace tridi {

std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    size_t start = 0;
    size_t end = str.find(delimiter);
    while (end != std::string::npos) {
        tokens.push_back(str.substr(start, end - start));
        start = end + 1;
        end = str.find(delimiter, start);
    }
    tokens.push_back(str.substr(start));
    return tokens;
}

Mesh ObjParser::parse(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open OBJ file: " + filename);
    }

    std::vector<vec3> vertices;
    std::vector<ivec3> indices;
    std::vector<vec3> normals; 
    std::vector<ivec3> normalMapping;
    std::vector<vec2> textureCoords;
    std::vector<ivec3> textureMapping;

    for (std::string line; std::getline(file, line);) {
        if (line.empty() || line[0] == '#') {
            continue;
        }

        auto& tokens = split(line, ' ');
        if (tokens.empty()) {
            continue;
        }

        if (tokens[0] == "v") {
            if (tokens.size() < 4) {
                throw std::runtime_error("Invalid vertex definition in OBJ file: " + line);
            }
            vec3 vertex(std::stof(tokens[1]), std::stof(tokens[2]), std::stof(tokens[3]));
            vertices.push_back(vertex);
        } else if (tokens[0] == "f") {
            if (tokens.size() < 4) {
                throw std::runtime_error("Invalid face definition in OBJ file: " + line);
            }
            std::vector<i32> faceIndices;
            std::vector<i32> normalIndices;
            std::vector<i32> textureIndices;
            for (size_t i = 1; i < tokens.size(); ++i) {
                auto subTokens = split(tokens[i], '/');
                if (subTokens.size() < 1) {
                    throw std::runtime_error("Invalid face vertex in OBJ file: " + tokens[i]);
                }
                int vertexIndex = std::stoi(subTokens[0]) - 1;
                if (vertexIndex < 0 || vertexIndex >= static_cast<int>(vertices.size())) {
                    throw std::runtime_error("Vertex index out of range in OBJ file: " + tokens[i]);
                }
                faceIndices.push_back(vertexIndex);
                if (subTokens.size() == 3 && !subTokens[2].empty()) {
                    int normalIndex = std::stoi(subTokens[2]) - 1;
                    if (normalIndex < 0 || normalIndex >= static_cast<int>(normals.size())) {
                        throw std::runtime_error("Normal index out of range in OBJ file: " + tokens[i]);
                    }
                    normalIndices.push_back(normalIndex);
                }
                if (subTokens.size() >= 2 && !subTokens[1].empty()) {
                    int textureIndex = std::stoi(subTokens[1]) - 1;
                    if (textureIndex < 0 || textureIndex >= static_cast<int>(textureCoords.size())) {
                        throw std::runtime_error("Texture index out of range in OBJ file: " + tokens[i]);
                    }
                    textureIndices.push_back(textureIndex);
                }
            }
            
            if (faceIndices.size() > 3) {
                // Triangulate the polygon (fan triangulation)
                for (size_t i = 1; i + 1 < faceIndices.size(); ++i) {
                    ivec3 tri(faceIndices[0], faceIndices[i], faceIndices[i + 1]);
                    indices.push_back(tri);

                    if (normalIndices.empty()) {
                        normalMapping.push_back(ivec3(-1, -1, -1)); 
                    } else {
                        if (normalIndices.size() < faceIndices.size()) {
                            throw std::runtime_error("Normal indices do not match face vertices in OBJ file: " + line);
                        }
                        ivec3 normalTri(normalIndices[0], normalIndices[i], normalIndices[i + 1]);
                        normalMapping.push_back(normalTri);
                    }
                    if (textureIndices.empty()) {
                        textureMapping.push_back(ivec3(-1, -1, -1));
                    } else {
                        if (textureIndices.size() < faceIndices.size()) {
                            throw std::runtime_error("Texture indices do not match face vertices in OBJ file: " + line);
                        }
                        ivec3 textureTri(textureIndices[0], textureIndices[i], textureIndices[i + 1]);
                        textureMapping.push_back(textureTri);
                    }
                }
            } else if (faceIndices.size() == 3) {
                ivec3 tri(faceIndices[0], faceIndices[1], faceIndices[2]);
                indices.push_back(tri);

                if (normalIndices.empty()) {
                    normalMapping.push_back(ivec3(-1, -1, -1)); 
                } else {
                    if (normalIndices.size() < 3) {
                        throw std::runtime_error("Normal indices do not match face vertices in OBJ file: " + line);
                    }
                    ivec3 normalTri(normalIndices[0], normalIndices[1], normalIndices[2]);
                    normalMapping.push_back(normalTri);
                } 
                if (textureIndices.empty()) {
                    textureMapping.push_back(ivec3(-1, -1, -1));
                } else {
                    if (textureIndices.size() < faceIndices.size()) {
                        throw std::runtime_error("Texture indices do not match face vertices in OBJ file: " + line);
                    }
                    ivec3 textureTri(textureIndices[0], textureIndices[1], textureIndices[2]);
                    textureMapping.push_back(textureTri);
                }
            }
        } else if (tokens[0] == "vn") {
            if (tokens.size() < 4) {
                throw std::runtime_error("Invalid normal definition in OBJ file: " + line);
            }
            vec3 normal(std::stof(tokens[1]), std::stof(tokens[2]), std::stof(tokens[3]));
            normals.push_back(normal);
        } else if (tokens[0] == "vt") {
            if (tokens.size() < 2) {
                throw std::runtime_error("Invalid texture coordinate definition in OBJ file: " + line);
            }
            vec2 texCoord(std::stof(tokens[1]), tokens.size() > 2 ? std::stof(tokens[2]) : 0.0f);
            textureCoords.push_back(texCoord);
        }
    }

    file.close();

    if (vertices.empty() || indices.empty()) {
        throw std::runtime_error("No valid vertices or faces found in OBJ file: " + filename);
    }

    std::vector<vec3> faceNormals;
    faceNormals.reserve(indices.size());
    for (const auto& index : indices) {
        faceNormals.push_back(glm::normalize(
            glm::cross(vertices[index.x] - vertices[index.y], vertices[index.x] - vertices[index.z])
        ));
    }

    Mesh mesh(vec3(0.0f), vec3(0.0f), vertices, indices, normals, normalMapping, faceNormals, textureCoords, textureMapping);
    return mesh;
}

}