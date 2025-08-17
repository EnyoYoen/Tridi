#include "BVH.hpp"

#include <algorithm>
#include <iostream>
#include <stack>

namespace tridi {

// Möller-Trumbore ray-triangle intersection algorithm
HitInfo BVH::intersectTriangle(const Ray& ray, const vec3& v0, const vec3& v1, const vec3& v2) const {
    HitInfo hitInfo;
    hitInfo.hit = false;

    const float EPSILON = 1e-8f;
    
    vec3 edge1 = v1 - v0;
    vec3 edge2 = v2 - v0;
    vec3 h = cross(ray.direction, edge2);
    float a = dot(edge1, h);
    
    if (a > -EPSILON && a < EPSILON) {
        return hitInfo;
    }
    
    float f = 1.0f / a;
    vec3 s = ray.origin - v0;
    float u = f * dot(s, h);
    
    if (u < 0.0f || u > 1.0f) {
        return hitInfo;
    }
    
    vec3 q = cross(s, edge1);
    float v = f * dot(ray.direction, q);
    
    if (v < 0.0f || u + v > 1.0f) {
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

HitInfo BVH::intersect(const Ray& ray, const std::vector<vec3>& vertices, const std::vector<ivec3>& indices) const {
    HitInfo closestHit;
    closestHit.hit = false;
    closestHit.distance = std::numeric_limits<float>::max();

    if (nodes.empty()) {
        return closestHit;
    }

    std::stack<const BVHNode*> nodeStack;
    nodeStack.push(nodes[0]);

    while (!nodeStack.empty()) {
        const BVHNode* currentNode = nodeStack.top();
        nodeStack.pop();

        HitInfo boxHit = currentNode->boundingBox.intersects(ray);
        if (!boxHit.hit) {
            if (currentNode->childIndex == 0) {
                for (u32 i = 0; i < currentNode->trianglesCount; ++i) {
                    u32 triangleIdx = triangleIndicesReferences[currentNode->trianglesIndex + i];
                    const ivec3& triangle = indices[triangleIdx];
                    
                    const vec3& v0 = vertices[triangle.x];
                    const vec3& v1 = vertices[triangle.y];
                    const vec3& v2 = vertices[triangle.z];
                    
                    HitInfo triangleHit = intersectTriangle(ray, v0, v1, v2);
                    
                    if (triangleHit.hit && triangleHit.distance < closestHit.distance) {
                        closestHit = triangleHit;
                        //std::cout << "Hit triangle at index: " << triangleIdx << " with distance: " << closestHit.distance << std::endl;
                    }
                }
            }
            continue;
        }

        if (currentNode->childIndex) {
            //std::cout << "Internal node with " << currentNode->trianglesCount << " triangles." << std::endl;
            nodeStack.push(nodes[currentNode->childIndex]);
            nodeStack.push(nodes[currentNode->childIndex + 1]);
        }
    }

    return closestHit;
}

void BVH::build(const std::vector<vec3>& vertices, const std::vector<ivec3>& indices) {
    for (size_t i = 1; i < nodes.size(); i++) {
        delete nodes[i];
    }

    BVHNode* root = new BVHNode();
    root->trianglesIndex = 0;
    root->trianglesCount = static_cast<u32>(indices.size());

    nodes.clear();
    nodes.push_back(root);

    if (vertices.empty() || indices.empty()) {
        nodes[0]->childIndex = 0;
        return;
    }

    triangleIndicesReferences.reserve(indices.size());

    for (size_t i = 0; i < indices.size(); ++i) {
        triangleIndicesReferences.push_back(static_cast<u32>(i));
    }

    buildRecursive(0, vertices, indices, triangleIndicesReferences, 0, static_cast<u32>(indices.size()), 0);
}

void BVH::buildRecursive(u32 nodeIndex, const std::vector<vec3>& vertices, const std::vector<ivec3>& indices, std::vector<u32>& triangleIndicesReferences, u32 startTriangleIndex, u32 triangleCount, size_t depth) {
    //std::cout << "Building BVH node at index: " << nodeIndex << ", depth: " << depth << ", triangles: " << triangleCount << ", " << startTriangleIndex << " to " << startTriangleIndex + triangleCount << std::endl;
    
    BVHNode* node = nodes[nodeIndex];

    if (triangleCount <= 4 || depth > MAX_DEPTH) {
        node->childIndex = 0;
        node->trianglesIndex = startTriangleIndex;
        node->trianglesCount = triangleCount;
        node->boundingBox = AABB::computeEnclosingAABB(vertices, indices, triangleIndicesReferences, startTriangleIndex, triangleCount);
        return;
    }

    node->boundingBox = AABB::computeEnclosingAABB(vertices, indices, triangleIndicesReferences, startTriangleIndex, triangleCount);
    
    int axis = node->boundingBox.getLongestAxis();

    std::sort(triangleIndicesReferences.begin() + startTriangleIndex, triangleIndicesReferences.begin() + startTriangleIndex + triangleCount, [&](const u32& a, const u32& b) {
        const ivec3& ia = indices[a];
        const ivec3& ib = indices[b];

        const vec3& u1 = vertices[ia.x];
        const vec3& u2 = vertices[ia.y];
        const vec3& u3 = vertices[ia.z];
        const vec3& v1 = vertices[ib.x];
        const vec3& v2 = vertices[ib.y];
        const vec3& v3 = vertices[ib.z];

        const vec3& centroidA = centroid(u1, u2, u3);
        const vec3& centroidB = centroid(v1, v2, v3);

        if (axis == 0) {
            return centroidA.x < centroidB.x;
        } else if (axis == 1) {
            return centroidA.y < centroidB.y;
        } else {
            return centroidA.z < centroidB.z;
        }
    });
    //std::cout << "Sorted triangles from " << startTriangleIndex << " to " << startTriangleIndex + triangleCount << std::endl;

    size_t mid = triangleCount / 2;

    node->childIndex = (u32)nodes.size();
    
    BVHNode *left = new BVHNode();
    BVHNode *right = new BVHNode();

    left->trianglesIndex = startTriangleIndex;
    left->trianglesCount = (u32)mid;
    right->trianglesIndex = startTriangleIndex + (u32)mid;
    right->trianglesCount = triangleCount - (u32)mid;

    nodes.push_back(left);
    nodes.push_back(right);

    buildRecursive(node->childIndex, vertices, indices, triangleIndicesReferences, startTriangleIndex, (u32)(mid), depth + 1);
    buildRecursive(node->childIndex + 1, vertices, indices, triangleIndicesReferences, (u32)(startTriangleIndex + mid), (u32)(triangleCount - mid), depth + 1);
}

} // namespace tridi