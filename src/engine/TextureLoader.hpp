#pragma once

#include <string>
#include <iostream>
#include <fstream>

#include "Texture.hpp"

namespace tridi {

class TextureLoader {
public:
    TextureLoader() = delete;
    static Texture loadTexture(const std::string& textureFilename) {
        size_t dotPos = textureFilename.find_last_of('.');
        if (dotPos == std::string::npos) {
            std::cerr << "Invalid filename: " << textureFilename << std::endl;
            return Texture();
        }
        std::string extension = textureFilename.substr(dotPos + 1);
        
        if (extension == "bmp") {
            try {
                return parseBMP(textureFilename);
            } catch (const std::exception& e) {
                std::cerr << "Error loading texture file: " << e.what() << std::endl;
                return Texture();
            }
        } else if (extension == "bytes") {
            try {
                return parseBytes(textureFilename);
            } catch (const std::exception& e) {
                std::cerr << "Error loading texture file: " << e.what() << std::endl;
                return Texture();
            }
        } else {
            std::cerr << "Unsupported texture format: " << extension << std::endl;
            return Texture();
        }
    }

private:
    static Texture parseBMP(const std::string& filename) {
        std::ifstream file(filename, std::ios::binary);
        if (!file) {
            std::cerr << "Failed to open texture file: " << filename << std::endl;
        } else {
            unsigned char header[54];
            file.read(reinterpret_cast<char*>(header), 54);
            if (file.gcount() != 54) {
                std::cerr << "Invalid BMP file: " << filename << std::endl;
            } else {
                i32 width = *reinterpret_cast<i32*>(&header[18]);
                i32 height = *reinterpret_cast<i32*>(&header[22]);
                i32 dataOffset = *reinterpret_cast<i32*>(&header[10]);
                i32 imageSize = *reinterpret_cast<i32*>(&header[34]);
                if (imageSize == 0) imageSize = width * height * 4;
                std::vector<u8> data(imageSize);
                file.seekg(dataOffset, std::ios::beg);
                file.read(reinterpret_cast<char*>(data.data()), imageSize);

                std::vector<vec3> textureData;
                textureData.resize(width * height);
                for (size_t y = 0; y < height; ++y) {
                    for (size_t x = 0; x < width; ++x) {
                        size_t i = (x + (height - 1 - y) * width) * 4;
                        size_t idx = x + y * width;
                        textureData[idx] = ivec3(data[i + 2], data[i + 1], data[i]);
                    }
                }
                return Texture(textureData, width, height);
            }
        }
        return Texture();
    }

    static Texture parseBytes(const std::string& filename) {
        std::ifstream file(filename, std::ios::binary);
        if (!file) {
            std::cerr << "Failed to open texture file: " << filename << std::endl;
        } else {
            u8 header[16];
            file.read(reinterpret_cast<char*>(header), 16);
            if (file.gcount() != 16) {
                std::cerr << "Invalid BYTES file: " << filename << std::endl;
            } else {
                i64 width = *reinterpret_cast<i64*>(&header[0]);
                i64 height = *reinterpret_cast<i64*>(&header[8]);
                std::cout << "Loading texture: " << filename << " with size: " << width << "x" << height << std::endl;
                i64 imageSize = width * height * 4;
                std::vector<u8> data(imageSize);
                file.seekg(16, std::ios::beg);
                file.read(reinterpret_cast<char*>(data.data()), imageSize);

                std::vector<vec3> textureData;
                textureData.resize(width * height);
                for (size_t y = 0; y < (u64)height; ++y) {
                    for (size_t x = 0; x < (u64)width; ++x) {
                        size_t i = (x + (height - 1 - y) * width) * 4;
                        size_t idx = x + y * width;
                        textureData[idx] = ivec3(data[i], data[i + 1], data[i + 2]);
                    }
                }
                return Texture(textureData, width, height);
            }
        }
        return Texture();
    }

};

} // namespace tridi