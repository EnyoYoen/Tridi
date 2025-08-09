#pragma once

#include <string>
#include <iostream>
#include <fstream>

#include "Mesh.hpp"
#include "TextureLoader.hpp"
#include "Formats/ObjParser.hpp"

namespace tridi {

class ModelLoader {
public:
    ModelLoader() = delete;

    static Mesh loadModel(const std::string& meshFilename, const std::string& textureFilename = "") {
        size_t dotPos = meshFilename.find_last_of('.');
        if (dotPos == std::string::npos) {
            std::cerr << "Invalid filename: " << meshFilename << std::endl;
            return Mesh();
        }
        std::string extension = meshFilename.substr(dotPos + 1);
        
        if (extension != "obj") {
            std::cerr << "Unsupported file format: " << extension << std::endl;
            return Mesh();
        }

        try {
            ObjParser parser;
            Mesh mesh = parser.parse(meshFilename);

            if (!textureFilename.empty()) {
                Texture texture = TextureLoader::loadTexture(textureFilename);
                if (texture.texture.empty()) {
                    std::cerr << "Failed to load texture: " << textureFilename << std::endl;
                } else {
                    mesh.setTexture(texture);
                }
            }

            return mesh;
        } catch (const std::exception& e) {
            std::cerr << "Error parsing OBJ file: " << e.what() << std::endl;
            return Mesh();
        }
    }
};

} // namespace tridi