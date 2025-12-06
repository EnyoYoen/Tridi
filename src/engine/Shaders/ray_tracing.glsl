#version 430

layout(std430, binding = 1) readonly buffer Vertices {
    vec3 vertices[];
};

layout(std430, binding = 2) readonly buffer Indices {
    ivec3 indices[];
};

layout(std430, binding = 3) readonly buffer Normals {
    vec4 normals[];
};

layout(std430, binding = 4) readonly buffer NormalMapping {
    ivec4 normalMapping[];
};

struct BVHNode {
    vec4 bboxMinIndex; // bboxMin is vec3, index is uint
    vec4 bboxMaxTrianglesCount; // bboxMax is vec3, trianglesCount is uint
};

layout(std430, binding = 5) readonly buffer BVH {
    BVHNode bvhNodes[];
};

struct Mesh {
    uint vertexOffset;
    uint indexOffset;
    uint normalOffset;
    uint normalMappingOffset;
    uint bvhOffset;
    uint bvhCount;
};

layout(std430, binding = 6) readonly buffer Meshes {
    Mesh meshes[];
};

struct Material {
    vec3 color;
    vec3 specularColor;
    float specularProbability;
    float smoothness;
};

layout(std430, binding = 7) readonly buffer Materials {
    Material materials[];
};

uniform vec3 uCameraPosition;
uniform mat4 uInvProj;
uniform mat4 uInvView;
uniform uint uWidth;
uniform uint uHeight;

uniform uint maxBounce;
uniform uint raysPerPixel;

uniform uint frame;

layout (rgba32f, binding = 0) uniform image2D outputImage;
layout (local_size_x = 16, local_size_y = 16) in;

struct Ray {
    vec3 origin;
    vec3 direction;
    vec3 invDirection; 
};

struct HitInfo {
    vec3 position;
    vec3 normal;
    float distance;
    bool hit;
};

struct MeshHitInfo {
    vec3 position;
    vec3 normal;
    float distance;
    uint materialIndex;
    bool hit;
};

float rand(inout uint state) {
    state = state * 747796405 + 2891336453;
    uint result = ((state >> ((state >> 28) + 4)) ^ state) * 277803737;
    result = (result >> 22) ^ result;
    return result / 4294967296.0;
}

vec3 randVec3(inout uint state) {
    return vec3(rand(state), rand(state), rand(state));
}

HitInfo intersectTriangle(Ray ray, ivec3 tri, ivec3 normalMapping) {
    HitInfo hitInfo;
    hitInfo.hit = false;

    vec3 v0 = vertices[tri.x];
    vec3 v1 = vertices[tri.y];
    vec3 v2 = vertices[tri.z];

    const float EPSILON = 1e-8;
    
    vec3 edge1 = v1 - v0;
    vec3 edge2 = v2 - v0;
    vec3 h = cross(ray.direction, edge2);
    float a = dot(edge1, h);
    
    // Check if ray is parallel to triangle
    if (abs(a) < EPSILON) {
        return hitInfo;
    }
    
    float f = 1.0 / a;
    vec3 s = ray.origin - v0;
    float u = f * dot(s, h);
    
    if (u < 0.0 || u > 1.0) {
        return hitInfo;
    }
    
    vec3 q = cross(s, edge1);
    float v = f * dot(ray.direction, q);
    
    if (v < 0.0 || u + v > 1.0) {
        return hitInfo;
    }
    
    float t = f * dot(edge2, q);
    
    if (t > EPSILON) {
        hitInfo.hit = true;
        hitInfo.distance = t;
        hitInfo.position = ray.origin + ray.direction * t;
        hitInfo.normal = normalize(normals[normalMapping.x].xyz * (1.0 - u - v) +
                                   normals[normalMapping.y].xyz * u +
                                   normals[normalMapping.z].xyz * v);
    }
    
    return hitInfo;
}

// Axis-aligned bounding box intersection
HitInfo intersectAABB(Ray ray, vec3 minB, vec3 maxB) {
    HitInfo hitInfo;
    hitInfo.hit = true;

    vec3 t1 = (minB - ray.origin) * ray.invDirection;
    vec3 t2 = (maxB - ray.origin) * ray.invDirection;

    vec3 tmin = min(t1, t2);
    vec3 tmax = max(t1, t2);

    float tNear = max(max(tmin.x, tmin.y), tmin.z);
    float tFar = min(min(tmax.x, tmax.y), tmax.z);

    if (tNear > tFar || tFar < 0.0) hitInfo.hit = false;
    hitInfo.distance = tNear < 0.0 ? 0.0 : tNear;

    return hitInfo;
}

HitInfo intersectBVH(Ray ray, Mesh mesh) {
    HitInfo closestHit;
    closestHit.hit = false;
    closestHit.distance = 1e30; // Initialize to large value

    uint stack[32];
    int stackPtr = 0;
    stack[stackPtr++] = mesh.bvhOffset;

    while (stackPtr > 0) {
        uint idx = stack[--stackPtr];
        if (idx >= bvhNodes.length()) continue;
        
        BVHNode node = bvhNodes[idx];

        const vec3 bboxMin = node.bboxMinIndex.xyz;
        const uint index = floatBitsToUint(node.bboxMinIndex.w);
        const vec3 bboxMax = node.bboxMaxTrianglesCount.xyz;
        const uint triangleCount = floatBitsToUint(node.bboxMaxTrianglesCount.w); 

        // Check bounding box intersection first
        HitInfo bboxHit = intersectAABB(ray, bboxMin, bboxMax);
        if (!bboxHit.hit) {
            continue;
        }

        if (triangleCount > 0) {
            // Leaf node - test triangles
            for (uint i = 0; i < triangleCount; i++) {
                uint triIdx = index + i;
                ivec3 tri = indices[mesh.indexOffset + triIdx].xyz + ivec3(mesh.vertexOffset, mesh.vertexOffset, mesh.vertexOffset);
                ivec3 normalMapIdx = normalMapping[mesh.normalMappingOffset + triIdx].xyz + ivec3(mesh.normalOffset);

                HitInfo triHit = intersectTriangle(ray, tri, normalMapIdx);
                if (triHit.hit && triHit.distance < closestHit.distance) {
                    closestHit = triHit;
                }
            }
        } else {
            // Internal node - add children to stack
            uint childIndex1 = mesh.bvhOffset + index;
            uint childIndex2 = mesh.bvhOffset + index + 1;
            
            BVHNode child1 = bvhNodes[childIndex1];
            BVHNode child2 = bvhNodes[childIndex2];
            
            HitInfo childHit1 = intersectAABB(ray, child1.bboxMinIndex.xyz, child1.bboxMaxTrianglesCount.xyz);
            HitInfo childHit2 = intersectAABB(ray, child2.bboxMinIndex.xyz, child2.bboxMaxTrianglesCount.xyz);

            // Add children to stack in order of distance (closer first)
            if (childHit1.hit && childHit2.hit) {
                if (childHit1.distance < childHit2.distance) {
                    stack[stackPtr++] = childIndex2;
                    stack[stackPtr++] = childIndex1;
                } else {
                    stack[stackPtr++] = childIndex1;
                    stack[stackPtr++] = childIndex2;
                }
            } else if (childHit1.hit) {
                stack[stackPtr++] = childIndex1;
            } else if (childHit2.hit) {
                stack[stackPtr++] = childIndex2;
            }
        }
    }

    return closestHit;
}

MeshHitInfo collision(Ray ray) {
    MeshHitInfo closestHit;
    closestHit.hit = false;
    closestHit.distance = 1e30;

    for (uint m = 0; m < meshes.length(); ++m) {
        const Mesh mesh = meshes[m];

        HitInfo hitInfo = intersectBVH(ray, mesh);
        if (hitInfo.hit && (!closestHit.hit || hitInfo.distance < closestHit.distance)) {
            closestHit.hit = true;
            closestHit.distance = hitInfo.distance;
            closestHit.position = hitInfo.position;
            closestHit.normal = hitInfo.normal;
            closestHit.materialIndex = m;
        }
    }

    return closestHit;
}

vec4 getBackgroundColor(Ray ray) {
    float t = 0.5 * (ray.direction.y + 1.0);
    return vec4(1.0);//mix(vec4(0.0, 0.4, 1.0, 1.0), vec4(1.0, 1.0, 1.0, 1.0), t);
}

vec4 raytrace(Ray ray, inout uint state) {
    vec4 incomingLight = vec4(0.0);
    vec4 rayColor = vec4(1.0);

    for (uint bounce = 0; bounce < 20; ++bounce) {
        MeshHitInfo closestHit = collision(ray);

        if (closestHit.hit) {
            Material material = materials[closestHit.materialIndex];

            material.color = vec3(0.5, 0.5, 0); 
            material.specularColor = vec3(1.0);
            material.specularProbability = 0.1;
            material.smoothness = 0.5;

            uint specular = uint(rand(state) < material.specularProbability);

            ray.origin = closestHit.position;
            vec3 diffuseDir = normalize(closestHit.normal/* + randVec3(state)*/);
            vec3 specularDir = reflect(ray.direction, closestHit.normal);
            ray.direction = normalize(mix(diffuseDir, specularDir, material.smoothness * specular));

            rayColor *= mix(vec4(material.color, 1.0), vec4(material.specularColor, 1.0), float(specular));
            //rayColor = vec4(closestHit.normal * 0.5 + 0.5, 1.0);

            float p = max(rayColor.r, max(rayColor.g, rayColor.b));
            /*if (p < rand(state)) {
                break;
            }*/   
            //rayColor /= p;

            /*float intensity = max(dot(closestHit.normal, -currentRay.direction), 0.0);
            incomingLight = vec4(188.0 * intensity / 255.0,
                        143.0 * intensity / 255.0,
                        143.0 * intensity / 255.0,
                        1.0);*/
        } else {
            incomingLight += getBackgroundColor(ray) * rayColor;
            break;
        }
    }

    return incomingLight;
}

vec4 raytraceAll(Ray ray, uint state) {
    vec4 totalLight = vec4(0.0);
    for (uint i = 0; i < raysPerPixel; ++i) {
        totalLight += raytrace(ray, state);
    }
    vec4 averageColor = totalLight / float(raysPerPixel);
    return averageColor;
}

void main() {
    ivec2 pixelCoords = ivec2(gl_GlobalInvocationID.xy);

    float ndcX = (2.0 * float(pixelCoords.x)) / float(uWidth) - 1.0;
    float ndcY = 1.0 - (2.0 * float(pixelCoords.y)) / float(uHeight);

    uint state = uint(gl_GlobalInvocationID.x + gl_GlobalInvocationID.y * uWidth + frame * uWidth * uHeight);

    vec4 clipSpace = vec4(ndcX, ndcY, -1.0, 1.0);
    vec4 viewSpace = uInvProj * clipSpace;
    viewSpace /= viewSpace.w;
    viewSpace.z = -1.0;
    viewSpace.w = 0.0;

    vec4 worldSpace = uInvView * viewSpace;
    vec3 rayOrigin = uCameraPosition;
    vec3 rayDirection = normalize(worldSpace.xyz);
    Ray ray;
    ray.origin = rayOrigin;
    ray.direction = rayDirection;
    ray.invDirection = 1.0 / rayDirection;

    vec4 color = raytraceAll(ray, state);
    
    // Temporal accumulation for smoother results
    if (frame > 0) {
        vec4 previousColor = imageLoad(outputImage, pixelCoords);
        float weight = 2.0 / float(frame + 1);
        color = mix(previousColor, color, weight);
    }
    
    imageStore(outputImage, pixelCoords, color);
}