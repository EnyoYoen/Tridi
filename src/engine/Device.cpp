#include "Device.hpp"

#include <functional>
#include <iostream>
#include <chrono>
using namespace std::chrono;

#include "Meshes/Cube.hpp"

namespace tridi {

f32 dotProduct(const vec2& v1, const vec2& v2) {
    return v1.x * v2.y - v1.y * v2.x;
}

f32 dotProduct(const vec3& v1, const vec3& v2) {
    return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
}

vec3 crossProduct(const vec3& v1, const vec3& v2) {
    return vec3(
        v1.y * v2.z - v1.z * v2.y,
        v1.z * v2.x - v1.x * v2.z,
        v1.x * v2.y - v1.y * v2.x
    );
}

Device::Device(const u16 width, const u16 height, const Scene& scene)
    : width(width), height(height), scene(scene) {
    pixelBufferSize = width * height * 4;
    zBufferSize = width * height;

    if (raytracingEnabled) {
        rayTracingShader = new RayTracingShader(width, height);
        rayTracingShader->setMeshes(scene.getMeshes());
    }
}

Device::~Device() {
    if (pixelBuffer) {
        delete[] pixelBuffer;
        pixelBuffer = nullptr;
    }
    if (zBuffer) {
        delete[] zBuffer;
        zBuffer = nullptr;
    }
}

void Device::initialize() {
    createPixelBuffer();
}

void Device::update() {
    auto start = high_resolution_clock::now();
    frame++;
    memset(pixelBuffer, 0xFF, pixelBufferSize);
    memset(zBuffer, 0xFF, zBufferSize * sizeof(f32));
    auto end = high_resolution_clock::now();
    auto duration = duration_cast<microseconds>(end - start).count();
    //std::cout << "0 took " << duration << "micros\n";

    if (raytracingEnabled) {
        raytrace();
        return;
    }

    if (rotate)
        angle += 0.01f;
    else 
        angle = 0.0f;

    Camera& camera = scene.getCamera();
    std::vector<Mesh>& meshes = const_cast<std::vector<Mesh>&>(scene.getMeshes());
    const vec3& cameraDirection = camera.getDirection();
    const vec3& cameraPosition = camera.getPosition();
    const mat4& pvMatrix = camera.getProjectionMatrix() * camera.getViewMatrix();
    for (auto& mesh : meshes) {
        const mat4& modelMatrix = mesh.getModelMatrix();
        const BVH& bvh = mesh.getBVH();
        const BVHNode& root = bvh.getRoot();

        camera.computeFrustumForModel(modelMatrix);
        Camera::IntersectionResult result = camera.AABBIntersectsFrustum(root.boundingBox);

        if (result == Camera::Outside) {
            continue;
        }
        auto startV = high_resolution_clock::now();
        const std::vector<const BVHNode*>& visibleTriangles = mesh.getTrianglesVisibility(camera);
        auto endV = high_resolution_clock::now();
        auto durationV = duration_cast<microseconds>(endV - startV).count();
        //std::cout << "1 took " << duration << "micros\n";

        start = high_resolution_clock::now();
        mesh.setRotation(vec3(radians(180.0f) + angle, radians(180.0f) + angle, angle));
        const mat4 pvmMatrix = pvMatrix * modelMatrix;
        end = high_resolution_clock::now();
        duration = duration_cast<microseconds>(end - start).count();
        //std::cout << "A took " << duration << "micros\n";

        start = high_resolution_clock::now();
        const std::vector<vec3>& vertices = mesh.getVertices();
        const std::vector<vec3>& normals = mesh.getNormals();
        const std::vector<ivec3>& indices = mesh.getIndices();
        const std::vector<vec2>& textureCoords = mesh.getTextureCoords();
        const std::vector<ivec3>& normalMapping = mesh.getNormalMapping();
        const std::vector<vec3>& faceNormals = mesh.getFaceNormals();
        const std::vector<ivec3>& textureMapping = mesh.getTextureMapping();
        const Texture& texture = mesh.getTexture();
        end = high_resolution_clock::now();
        duration = duration_cast<microseconds>(end - start).count();
        //std::cout << "B took " << duration << "micros\n";

        start = high_resolution_clock::now();
        std::vector<vec3> worldVertices;
        std::vector<vec3> worldNormals;
        std::vector<vec3> worldFaceNormals;
        std::vector<vec3> flattenedVertices;
        
        worldVertices.reserve(vertices.size());
        worldNormals.reserve(faceNormals.size());
        worldFaceNormals.reserve(faceNormals.size());
        flattenedVertices.reserve(vertices.size());
        end = high_resolution_clock::now();
        duration = duration_cast<microseconds>(end - start).count();
        //std::cout << "C took " << duration << "micros\n";

        start = high_resolution_clock::now();
        for (const auto& vertex : vertices) {
            vec4 clipSpaceVertex = pvmMatrix * vec4(vertex, 1.0f);
            clipSpaceVertex /= clipSpaceVertex.w;
            
            worldVertices.push_back( modelMatrix * vec4(vertex, 1.0f) );

            flattenedVertices.push_back(vec3((clipSpaceVertex.x + 1.0f) * 0.5f * width, (clipSpaceVertex.y + 1.0f) * 0.5f * height, clipSpaceVertex.z));
        }
        
        end = high_resolution_clock::now();
        duration = duration_cast<microseconds>(end - start).count();
        //std::cout << "D took " << duration << "micros\n";

        start = high_resolution_clock::now();
        for (const auto& normal : normals) {
            vec4 worldNormal = modelMatrix * vec4(normal, 0.0f);
            worldNormals.push_back(vec3(worldNormal.x, worldNormal.y, worldNormal.z));
        }
        for (const auto& faceNormal : faceNormals) {
            vec4 worldFaceNormal = modelMatrix * vec4(faceNormal, 0.0f);
            worldFaceNormals.push_back(vec3(worldFaceNormal.x, worldFaceNormal.y, worldFaceNormal.z));
        }
        
        end = high_resolution_clock::now();
        duration = duration_cast<microseconds>(end - start).count();
        //std::cout << "E took " << duration << "micros\n";

        auto startR = high_resolution_clock::now();
        for (size_t i = 0; i < visibleTriangles.size(); ++i) {
            const BVHNode* node = visibleTriangles[i];
            for (u32 j = node->trianglesIndex; j < node->trianglesIndex + node->trianglesCount; ++j) {
                u32 k = bvh.triangleIndicesReferences[j];
                const ivec3& index = indices[k];

                // Back-face culling
                /*const vec3& faceNormal = worldFaceNormals[k];
                vec3 viewDir0 = normalize(cameraPosition - worldVertices[index.x]);
                vec3 viewDir1 = normalize(cameraPosition - worldVertices[index.y]);
                vec3 viewDir2 = normalize(cameraPosition - worldVertices[index.z]);
                if (dotProduct(faceNormal, viewDir0) < 0.0f && dotProduct(faceNormal, viewDir1) < 0.0f && dotProduct(faceNormal, viewDir2) < 0.0f) {
                    continue;
                } */

                const ivec3& normal = normalMapping[k];
                const ivec3& tex = textureMapping[k];

                if (shading == 0) {
                    // No shading
                    const ivec3 color = ivec3(188, 143, 143);
                    drawTriangle(flattenedVertices[index.x], flattenedVertices[index.y], flattenedVertices[index.z], color.r, color.g, color.b, 255);
                } else if (shading == 1) {
                    // Flat shading
                    drawFlatTriangle(index, worldVertices, flattenedVertices, 188, 143, 143, 255);                    
                } else if (!wireframe && shading == 2) {
                    // Gouraud shading
                    std::tuple<ivec3, ivec3, ivec3> colors = sampleTextureTriangle(tex, textureCoords, texture, ivec3(188, 143, 143));
                    /*std::cout << "Colors sampled: "
                            << std::get<0>(colors).r << ", " << std::get<0>(colors).g << ", " << std::get<0>(colors).b << " | "
                            << std::get<1>(colors).r << ", " << std::get<1>(colors).g << ", " << std::get<1>(colors).b << " | "
                            << std::get<2>(colors).r << ", " << std::get<2>(colors).g << ", " << std::get<2>(colors).b << std::endl;*/

                    /*std::tuple<ivec3, ivec3, ivec3> colors = std::make_tuple(
                        ivec3(188, 143, 143),
                        ivec3(188, 143, 143),
                        ivec3(188, 143, 143)
                    );*/
                    //auto start1 = high_resolution_clock::now();
                    drawGouraudTriangle(index, normal, worldVertices, worldNormals, flattenedVertices, colors, 255);
                } else if (!wireframe && shading == 3) {
                    // Phong shading
                    std::tuple<ivec3, ivec3, ivec3> colors = sampleTextureTriangle(tex, textureCoords, texture, ivec3(188, 143, 143));
                    drawPhongTriangle(index, normal, worldVertices, worldNormals, flattenedVertices, colors, 255);
                }
                
                if (wireframe) {
                    drawLine(flattenedVertices[index.x], flattenedVertices[index.y], 0, 0, 0, 255);
                    drawLine(flattenedVertices[index.y], flattenedVertices[index.z], 0, 0, 0, 255);
                    drawLine(flattenedVertices[index.z], flattenedVertices[index.x], 0, 0, 0, 255);
                }
            }
        }
        auto endR = high_resolution_clock::now();
        auto durationR = duration_cast<microseconds>(endR - startR).count();
        //std::cout << "Visibility calculation took " << durationV << "micros | Rendering took " << durationR << "micros | Total: " << durationV + durationR << "micros\n";
        //std::cout << "F took " << duration << "micros\n";

        if (drawBVH) {
            drawBVHDepth(bvh, pvmMatrix, BVHDepth, 255, 0, 0, 255);
        }
        if (wireframe && false) {
            for (const auto& vertex : flattenedVertices) {
                i32 x = static_cast<i32>(vertex.x);
                i32 y = static_cast<i32>(vertex.y);
                if (x >= 0 && x < width && y >= 0 && y < height) {
                    // draw 9x9 pixel point
                    for (i32 dy = -4; dy <= 4; ++dy) {
                        for (i32 dx = -4; dx <= 4; ++dx) {
                            if (abs(dx) + abs(dy) > 4) continue;
                            drawPixel(x + dx, y + dy, vertex.z, 255, 0, 0, 255);
                        }
                    }
                    //drawPixel(x, y, vertex.z, 255, 0, 0, 255);
                }
            }
        }
    }
}

void Device::shutdown() {
    if (pixelBuffer) {
        delete[] pixelBuffer;
        pixelBuffer = nullptr;
    }
    if (zBuffer) {
        delete[] zBuffer;
        zBuffer = nullptr;
    }
}

void Device::resetAccumulation() {
    if (rayTracingShader) {
        rayTracingShader->resetAccumulation(frame);
    }
}

ivec3 Device::sampleTexture(i32 index, const std::vector<vec2>& textureCoords, const Texture& texture, ivec3 defaultColor) {
    if (textureCoords.empty() || texture.texture.empty() || index < 0 || index >= static_cast<i32>(textureCoords.size())) {
        return defaultColor;
    }
    vec2 texCoord = textureCoords[index];
    i32 texX = static_cast<i32>(texCoord.x * texture.textureWidth);
    i32 texY = static_cast<i32>(texCoord.y * texture.textureHeight);
    if (texX < 0 || texX >= texture.textureWidth || texY < 0 || texY >= texture.textureHeight) {
        return defaultColor;
    }
    vec3 color = texture.texture[texY * texture.textureWidth + texX];
    return ivec3(static_cast<i32>(color.x), static_cast<i32>(color.y), static_cast<i32>(color.z));
}

std::tuple<ivec3, ivec3, ivec3> Device::sampleTextureTriangle(const ivec3& mapping, const std::vector<vec2>& textureCoords, const Texture& texture, ivec3 defaultColor) {
    return std::make_tuple(
        sampleTexture(mapping.x, textureCoords, texture, defaultColor),
        sampleTexture(mapping.y, textureCoords, texture, defaultColor),
        sampleTexture(mapping.z, textureCoords, texture, defaultColor)
    );
}

void Device::createPixelBuffer() {
    pixelBuffer = new u8[pixelBufferSize];
    zBuffer = new f32[zBufferSize];
}

void Device::drawGradient() {
    for (u16 y = 0; y < height; ++y) {
        for (u16 x = 0; x < width; ++x) {
            drawPixel(x, y, 0.0f,
                      static_cast<u8>(x * 255 / width),
                      static_cast<u8>(y * 255 / height),
                      static_cast<u8>((x + y) * 255 / (width + height)),
                      255);
        }
    }
}

void Device::drawPixel(i32 x, i32 y, f32 z, u8 r, u8 g, u8 b, u8 a) {
    if (x < 0 || x >= static_cast<i32>(width) || y < 0 || y >= static_cast<i32>(height))
        return;

    if (zBuffer[y * width + x] < z)
        return;
    zBuffer[y * width + x] = z;

    u32 i = (y * width + x) * 4;
    pixelBuffer[i + 0] = r;
    pixelBuffer[i + 1] = g;
    pixelBuffer[i + 2] = b;
    pixelBuffer[i + 3] = a;
}

void Device::drawLine(const vec3 p0, const vec3 p1, u8 r, u8 g, u8 b, u8 a) {
    i32 xi0 = static_cast<i32>(p0.x);
    i32 yi0 = static_cast<i32>(p0.y);
    i32 xi1 = static_cast<i32>(p1.x);
    i32 yi1 = static_cast<i32>(p1.y);

    i32 dx = abs(xi1 - xi0);
    i32 dy = abs(yi1 - yi0);
    i8 sx = (xi0 < xi1) ? 1 : -1;
    i8 sy = (yi0 < yi1) ? 1 : -1;
    i32 err = dx - dy;
    while (true) {
        f32 t = (dx > dy) ? 
            (xi0 == xi1 ? 0.0f : f32(xi0 - static_cast<i32>(p0.x)) / f32(xi1 - static_cast<i32>(p0.x))) :
            (yi0 == yi1 ? 0.0f : f32(yi0 - static_cast<i32>(p0.y)) / f32(yi1 - static_cast<i32>(p0.y)));
        f32 z = p0.z + t * (p1.z - p0.z);
        drawPixel(xi0, yi0, z, r, g, b, a);

        if (xi0 == xi1 && yi0 == yi1) break;
        
        i32 e2 = err * 2;
        if (e2 > -dy) {
            err -= dy;
            xi0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            yi0 += sy;
        }
    }
}

void Device::drawTriangle(const vec3& v0, const vec3& v1, const vec3& v2, u8 r, u8 g, u8 b, u8 a) {
    // Barycentric rasterization algorithm
    i32 minX = std::max(0, static_cast<i32>(std::min({v0.x, v1.x, v2.x})));
    i32 minY = std::max(0, static_cast<i32>(std::min({v0.y, v1.y, v2.y})));
    i32 maxX = std::min(static_cast<i32>(width) - 1, static_cast<i32>(std::max({v0.x, v1.x, v2.x})));
    i32 maxY = std::min(static_cast<i32>(height) - 1, static_cast<i32>(std::max({v0.y, v1.y, v2.y})));

    ivec2 v0i(static_cast<i32>(v0.x), static_cast<i32>(v0.y));
    ivec2 v1i(static_cast<i32>(v1.x), static_cast<i32>(v1.y));
    ivec2 v2i(static_cast<i32>(v2.x), static_cast<i32>(v2.y));

    vec2 vs1 = v1i - v0i;
    vec2 vs2 = v2i - v0i;

    auto start = high_resolution_clock::now();
    for (i32 x = minX; x <= maxX; x++)
    {
        for (i32 y = minY; y <= maxY; y++)
        {
            vec2 q(x - v0i.x, y - v0i.y);

            f32 s = (f32)dotProduct(q, vs2) / dotProduct(vs1, vs2);
            f32 t = (f32)dotProduct(vs1, q) / dotProduct(vs1, vs2);

            if ( (s >= 0) && (t >= 0) && (s + t <= 1))
                drawPixel(x, y, v0.z + s * (v1.z - v0.z) + t * (v2.z - v0.z), r, g, b, a);
        }
    }
    
    /*auto end = high_resolution_clock::now();
    auto duration = duration_cast<microseconds>(end - start).count();
    std::cout << "AAA took " << duration << " micros "
              << minX << ", " << minY << " to "
              << maxX << ", " << maxY << std::endl;
                /*<< "v0: (" << v0.x << ", " << v0.y << ", " << v0.z << ") "
                << "v1: (" << v1.x << ", " << v1.y << ", " << v1.z << ") "
                << "v2: (" << v2.x << ", " << v2.y << ", " << v2.z << ") "
                << "a: " << static_cast<int>(a) << std::endl;*/
}

void Device::drawFlatTriangle(const ivec3& index, const std::vector<vec3>& vertices, const std::vector<vec3>& flattenedVertices, u8 r, u8 g, u8 b, u8 a) {
    const std::vector<PointLight>& lights = scene.getLights();
    if (lights.empty()) return;

    const PointLight& pointLight = scene.getLights().front();

    vec3 v0 = vertices[index.x];
    vec3 v1 = vertices[index.y];
    vec3 v2 = vertices[index.z];
    vec3 normal = normalize(crossProduct(v1 - v0, v2 - v0));
    vec3 lightDir = normalize(pointLight.position - (v0 + v1 + v2) / 3.0f);
    f32 lightIntensity = std::max(0.0f, dotProduct(normal, lightDir)) * pointLight.intensity;
            
    f32 rIntensity = r * lightIntensity;
    f32 gIntensity = g * lightIntensity;
    f32 bIntensity = b * lightIntensity;

    drawTriangle(flattenedVertices[index.x], flattenedVertices[index.y], flattenedVertices[index.z], (u8)(rIntensity > 255 ? 255 : rIntensity), (u8)(gIntensity > 255 ? 255 : gIntensity), (u8)(bIntensity > 255 ? 255 : bIntensity), 255);
}

void Device::drawGouraudTriangle(const ivec3& index, const ivec3& mapping, const std::vector<vec3>& vertices,  const std::vector<vec3>& normals, const std::vector<vec3>& flattenedVertices, const std::tuple<ivec3, ivec3, ivec3>& colors, u8 a) {
    const vec3& v0 = vertices[index.x];
    const vec3& v1 = vertices[index.y];
    const vec3& v2 = vertices[index.z];

    if (mapping.x < 0 || mapping.y < 0 || mapping.z < 0) {
        const ivec3 color = std::get<0>(colors) + std::get<1>(colors) + std::get<2>(colors) / 3;
        drawFlatTriangle(index, vertices, flattenedVertices, color.r, color.g, color.b, a);
        return;
    }

    const std::vector<PointLight>& lights = scene.getLights();
    if (lights.empty()) return;
    
    const PointLight& pointLight = scene.getLights().front();

    const vec3& n0 = normals[mapping.x];
    const vec3& n1 = normals[mapping.y];
    const vec3& n2 = normals[mapping.z];

    const vec3 lightDir0 = normalize(pointLight.position - v0);
    const vec3 lightDir1 = normalize(pointLight.position - v1);
    const vec3 lightDir2 = normalize(pointLight.position - v2);

    f32 lightIntensity0 = std::max(0.0f, dotProduct(n0, lightDir0)) * pointLight.intensity;
    f32 lightIntensity1 = std::max(0.0f, dotProduct(n1, lightDir1)) * pointLight.intensity;
    f32 lightIntensity2 = std::max(0.0f, dotProduct(n2, lightDir2)) * pointLight.intensity;

    const vec3 color0 = vec3(std::get<0>(colors)) * lightIntensity0;
    const vec3 color1 = vec3(std::get<1>(colors)) * lightIntensity1;
    const vec3 color2 = vec3(std::get<2>(colors)) * lightIntensity2;

    const vec3 vf0 = flattenedVertices[index.x];
    const vec3 vf1 = flattenedVertices[index.y];
    const vec3 vf2 = flattenedVertices[index.z];

    const i32 minX = static_cast<i32>(std::min({vf0.x, vf1.x, vf2.x}));
    const i32 minY = static_cast<i32>(std::min({vf0.y, vf1.y, vf2.y}));
    const i32 maxX = static_cast<i32>(std::max({vf0.x, vf1.x, vf2.x}));
    const i32 maxY = static_cast<i32>(std::max({vf0.y, vf1.y, vf2.y}));

    const ivec2 v0i(static_cast<i32>(vf0.x), static_cast<i32>(vf0.y));
    const ivec2 v1i(static_cast<i32>(vf1.x), static_cast<i32>(vf1.y));
    const ivec2 v2i(static_cast<i32>(vf2.x), static_cast<i32>(vf2.y));

    const vec2 vs1 = v1i - v0i;
    const vec2 vs2 = v2i - v0i;

    for (i32 x = minX; x <= maxX; x++)
    {
        for (i32 y = minY; y <= maxY; y++)
        {
            const vec2 q(x - v0i.x, y - v0i.y);

            const f32 s = (f32)dotProduct(q, vs2) / dotProduct(vs1, vs2);
            const f32 t = (f32)dotProduct(vs1, q) / dotProduct(vs1, vs2);

            if ( (s >= 0) && (t >= 0) && (s + t <= 1))
            {  
                const vec3 color = color0 * (1 - s - t) + color1 * s + color2 * t;
                drawPixel(x, y, vf0.z + s * (vf1.z - vf0.z) + t * (vf2.z - vf0.z), 
                          static_cast<u8>(color.x > 255 ? 255 : color.x), 
                          static_cast<u8>(color.y > 255 ? 255 : color.y), 
                          static_cast<u8>(color.z > 255 ? 255 : color.z), 
                          255);
            }
        }
    }
}

void Device::drawPhongTriangle(const ivec3& index, const ivec3& mapping, const std::vector<vec3>& vertices,  const std::vector<vec3>& normals, const std::vector<vec3>& flattenedVertices, const std::tuple<ivec3, ivec3, ivec3>& colors, u8 a) {
    const std::vector<PointLight>& lights = scene.getLights();
    if (lights.empty()) return;

    const PointLight& pointLight = lights.front();
    const vec3& camPos = scene.getCamera().getPosition();

    const vec3& v0 = vertices[index.x];
    const vec3& v1 = vertices[index.y];
    const vec3& v2 = vertices[index.z];

    // If no normal mapping, fall back to flat
    if (mapping.x < 0 || mapping.y < 0 || mapping.z < 0) {
        drawFlatTriangle(index, vertices, flattenedVertices, 188, 143, 143, a);
        return;
    }

    const vec3& n0 = normals[mapping.x];
    const vec3& n1 = normals[mapping.y];
    const vec3& n2 = normals[mapping.z];

    const vec3 c0 = vec3(std::get<0>(colors));
    const vec3 c1 = vec3(std::get<1>(colors));
    const vec3 c2 = vec3(std::get<2>(colors));

    const vec3 vf0 = flattenedVertices[index.x];
    const vec3 vf1 = flattenedVertices[index.y];
    const vec3 vf2 = flattenedVertices[index.z];

    const i32 minX = static_cast<i32>(std::max(0.0f, std::min({vf0.x, vf1.x, vf2.x})));
    const i32 minY = static_cast<i32>(std::max(0.0f, std::min({vf0.y, vf1.y, vf2.y})));
    const i32 maxX = static_cast<i32>(std::min<float>(width - 1, std::max({vf0.x, vf1.x, vf2.x})));
    const i32 maxY = static_cast<i32>(std::min<float>(height - 1, std::max({vf0.y, vf1.y, vf2.y})));

    const vec2 p0(vf0.x, vf0.y);
    const vec2 p1(vf1.x, vf1.y);
    const vec2 p2(vf2.x, vf2.y);

    auto edge = [](const vec2& a, const vec2& b, const vec2& p) {
        return (p.x - a.x) * (b.y - a.y) - (p.y - a.y) * (b.x - a.x);
    };

    const f32 area = edge(p0, p1, p2);
    if (std::abs(area) < 1e-8f) return;

    for (i32 y = minY; y <= maxY; ++y) {
        for (i32 x = minX; x <= maxX; ++x) {
            const vec2 p(x + 0.5f, y + 0.5f);
            const f32 w0 = edge(p1, p2, p) / area;
            const f32 w1 = edge(p2, p0, p) / area;
            const f32 w2 = edge(p0, p1, p) / area;

            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;

            vec3 interpPos = v0 * w0 + v1 * w1 + v2 * w2;
            vec3 interpNormal = normalize(n0 * w0 + n1 * w1 + n2 * w2);

            vec3 lightDir = normalize(pointLight.position - interpPos);
            vec3 viewDir  = normalize(camPos - interpPos);
            vec3 halfDir  = normalize(lightDir + viewDir);

            const float ambient = 0.1f;
            float diffuse = std::max(0.0f, dotProduct(interpNormal, lightDir));
            float spec = std::pow(std::max(0.0f, dotProduct(interpNormal, halfDir)), 32.0f);

            vec3 baseColor = (c0 * w0 + c1 * w1 + c2 * w2);
            vec3 lit = baseColor * (ambient + pointLight.intensity * diffuse) + vec3(255.0f) * (pointLight.intensity * 0.5f * spec);

            f32 depth = vf0.z * w0 + vf1.z * w1 + vf2.z * w2;
            drawPixel(x, y, depth,
                      static_cast<u8>(lit.x > 255.0f ? 255.0f : lit.x),
                      static_cast<u8>(lit.y > 255.0f ? 255.0f : lit.y),
                      static_cast<u8>(lit.z > 255.0f ? 255.0f : lit.z),
                      a);
        }
    }
}

void Device::drawAABB(const AABB& aabb, const mat4& pvmMatrix, u8 r, u8 g, u8 b, u8 a) {
    vec3 min = aabb.min;
    vec3 max = aabb.max;

    const vec3 corners[8] = {
        {min.x, min.y, min.z},
        {max.x, min.y, min.z},
        {max.x, max.y, min.z},
        {min.x, max.y, min.z},
        {min.x, min.y, max.z},
        {max.x, min.y, max.z},
        {max.x, max.y, max.z},
        {min.x, max.y, max.z}
    };

    std::vector<vec3> screenCorners;
    screenCorners.reserve(8);
    for (int i = 0; i < 8; ++i) {
        vec4 clip = pvmMatrix * vec4(corners[i], 1.0f);
        clip /= clip.w;
        screenCorners.push_back(vec3(
            (clip.x + 1.0f) * 0.5f * width,
            (clip.y + 1.0f) * 0.5f * height,
            clip.z
        ));
    }

    const int edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0}, // bottom face
        {4,5},{5,6},{6,7},{7,4}, // top face
        {0,4},{1,5},{2,6},{3,7}  // vertical edges
    };

    for (int i = 0; i < 12; ++i) {
        drawLine(screenCorners[edges[i][0]], screenCorners[edges[i][1]], r, g, b, a);
    }
}

void Device::drawBVHDepth(const BVH& bvh, const mat4& pvmMatrix, u32 depth, u8 r, u8 g, u8 b, u8 a) {
    std::vector<AABB> aabbs;
    
    const BVHNode& node = bvh.getRoot();
    if (depth == 0) {
        aabbs.push_back(node.boundingBox);
    } else {
        std::function<void(const BVHNode&, u32)> collectAABBs;
        collectAABBs = [&](const BVHNode& n, u32 d) {
            if (d == 0) {
                aabbs.push_back(n.boundingBox);
                return;
            }
            if (n.childIndex) {
                collectAABBs(*bvh.nodes[n.childIndex], d - 1);
                collectAABBs(*bvh.nodes[n.childIndex + 1], d - 1);
            }
        };
        collectAABBs(node, depth);
    }
    for (const auto& aabb : aabbs) {
        drawAABB(aabb, pvmMatrix, r, g, b, a);
    }
}

void Device::raytrace() {
    const std::vector<Mesh>& meshes = scene.getMeshes();
    const Camera& camera = scene.getCamera();
    const vec3& cameraPosition = camera.getPosition();
    const mat4& invProj = inverse(camera.getProjectionMatrix());
    const mat4& invView = inverse(camera.getViewMatrix());

    if (rayTracingShader) {
        rayTracingShader->dispatch(cameraPosition, invProj, invView, frame);
        rayTracingShader->blit();
        rayTracingShader->dumpFramebuffer(pixelBuffer);
        return;
    }

    for (u16 y = 0; y < height; ++y) {
        for (u16 x = 0; x < width; ++x) {
            float ndcX = (2.0f * x) / width - 1.0f;
            float ndcY = 1.0f - (2.0f * y) / height;

            vec4 clipSpace(ndcX, ndcY, -1.0f, 1.0f);
            vec4 viewSpace = invProj * clipSpace;
            viewSpace /= viewSpace.w;
            viewSpace.z = -1.0f;
            viewSpace.w = 0.0f;

            vec4 worldSpace = invView * viewSpace;
            vec3 rayOrigin = cameraPosition;
            vec3 rayDirection = normalize(vec3(worldSpace.x, worldSpace.y, worldSpace.z));

            Ray ray{rayOrigin, rayDirection, 1.0f / rayDirection};

            /*u8 r = static_cast<u8>(std::abs(rayDirection.x) * 255);
            u8 g = static_cast<u8>(std::abs(rayDirection.y) * 255);
            u8 b = static_cast<u8>(std::abs(rayDirection.z) * 255);
            drawPixel(x, y, 0.0f, r, g, b, 255);
            continue;*/

            HitInfo closestHit;
            closestHit.hit = false;

            for (const auto& mesh : meshes) {
                const BVH& bvh = mesh.getBVH();
                const AABB& aabb = bvh.getRoot().boundingBox;
                HitInfo hitInfo = bvh.intersect(ray, mesh.getVertices(), mesh.getIndices());
                if (hitInfo.hit && (hitInfo.distance < closestHit.distance || !closestHit.hit)) {
                    closestHit = hitInfo;
                }
            }
            if (closestHit.hit) {
                const vec3& hitNormal = closestHit.normal;
                f32 intensity = std::max(0.0f, dotProduct(hitNormal, -rayDirection));
                drawPixel(x, y, closestHit.distance, 188 * intensity, 143 * intensity, 143 * intensity, 255);
            }
        }
    }
}

} // namespace tridi