#version 430

layout(std430, binding = 1) readonly buffer Vertices {
    vec3 vertices[];
};

layout(std430, binding = 2) readonly buffer Indices {
    ivec3 indices[];
};

struct BVHNode {
    vec4 bboxMinIndex; // bboxMin is vec3, index is uint
    vec4 bboxMaxTrianglesCount; // bboxMax is vec3, trianglesCount is uint
};

layout(std430, binding = 3) readonly buffer BVH {
    BVHNode bvhNodes[];
};

struct Mesh {
    uint vertexOffset;
    uint indexOffset;
    uint bvhOffset;
    uint bvhCount;
};

layout(std430, binding = 4) readonly buffer Meshes {
    Mesh meshes[];
};

uniform vec3 uCameraPosition;
uniform mat4 uInvProj;
uniform mat4 uInvView;
uniform uint uWidth;
uniform uint uHeight;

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

HitInfo intersectTriangle(Ray ray, vec3 v0, vec3 v1, vec3 v2) {
    HitInfo hitInfo;
    hitInfo.hit = false;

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
        hitInfo.normal = normalize(cross(edge1, edge2));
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
                ivec3 tri = indices[mesh.indexOffset + triIdx].xyz;
                vec3 v0 = vertices[mesh.vertexOffset + tri.x].xyz;
                vec3 v1 = vertices[mesh.vertexOffset + tri.y].xyz;
                vec3 v2 = vertices[mesh.vertexOffset + tri.z].xyz;

                HitInfo triHit = intersectTriangle(ray, v0, v1, v2);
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

void main() {
    ivec2 pixelCoords = ivec2(gl_GlobalInvocationID.xy);

    float ndcX = (2.0 * float(pixelCoords.x)) / float(uWidth) - 1.0;
    float ndcY = 1.0 - (2.0 * float(pixelCoords.y)) / float(uHeight);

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
    
    HitInfo closestHit;
    closestHit.hit = false;
    closestHit.distance = 1e30;

    vec4 color = vec4(1.0, 1.0, 1.0, 1.0);
    
    for (uint m = 0; m < meshes.length(); ++m) {
        const Mesh mesh = meshes[m];

        HitInfo hitInfo = intersectBVH(ray, mesh);
        if (hitInfo.hit && (!closestHit.hit || hitInfo.distance < closestHit.distance)) {
            closestHit = hitInfo;
        }
    }

    if (closestHit.hit) {
        float intensity = max(dot(closestHit.normal, -ray.direction), 0.0);
        color = vec4(188.0 * intensity / 255.0,
                     143.0 * intensity / 255.0,
                     143.0 * intensity / 255.0,
                     1.0);
    }
    
    imageStore(outputImage, pixelCoords, color);
}