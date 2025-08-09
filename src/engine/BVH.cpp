#include "BVH.hpp"

#include <algorithm>
#include <iostream>

namespace tridi {

void BVH::build(const std::vector<vec3>& vertices, const std::vector<ivec3>& indices, const mat4& model) {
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

    std::vector<vec3> transformedVertices(vertices.size());
    for (size_t i = 0 ; i < vertices.size() ; i++) {
        transformedVertices[i] = vec3(model * vec4(vertices[i], 1.0f));
    }

    buildRecursive(0, transformedVertices, indices, triangleIndicesReferences, 0, static_cast<u32>(indices.size()), 0);
}

void BVH::buildRecursive(u32 nodeIndex, const std::vector<vec3>& vertices, const std::vector<ivec3>& indices, std::vector<u32>& triangleIndicesReferences, u32 startTriangleIndex, u32 triangleCount, size_t depth) {
    //std::cout << "Building BVH node at index: " << nodeIndex << ", depth: " << depth << ", triangles: " << triangleCount << ", " << startTriangleIndex << " to " << startTriangleIndex + triangleCount << std::endl;
    
    BVHNode* node = nodes[nodeIndex];

    if (triangleCount <= 4 || depth > MAX_DEPTH) {
        node->childIndex = 0;
        node->trianglesIndex = startTriangleIndex;
        node->trianglesCount = triangleCount;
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