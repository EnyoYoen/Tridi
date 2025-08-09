#include "Mesh.hpp"

#include <chrono>
#include <stack>

#include <glm/gtc/matrix_transform.hpp>

namespace tridi {

const std::vector<const BVHNode *>& Mesh::getTrianglesVisibility(const Camera& camera) {
    visibilityCache.clear();

    if (bvh.nodes.empty())
        return visibilityCache;

    const BVHNode& root = bvh.getRoot();

    size_t stackSize = 1;
    BVHNode** stack = (BVHNode**)malloc(BVH::MAX_DEPTH * sizeof(BVHNode*));
    if (!stack)
        return visibilityCache;

    stack[0] = bvh.nodes[0];
    u64 count = 0;

    while (stackSize > 0) {
        const BVHNode* node = stack[--stackSize];
        count++;

        const Camera::IntersectionResult& result = camera.AABBIntersectsFrustum(node->boundingBox);

        if (result != Camera::Outside) {
            if (result == Camera::Inside || !node->childIndex) {
                visibilityCache.push_back(node);
            } else {
                u32 left = node->childIndex;
                if (left) {
                    stack[stackSize++] = bvh.nodes[left];
                    stack[stackSize++] = bvh.nodes[left + 1];
                }
            }
        }
    }

    free(stack);

    return visibilityCache;
}

} // namespace tridi