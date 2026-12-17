#ifndef RENDERENGINE_ACCELERATIONTREE_HPP
#define RENDERENGINE_ACCELERATIONTREE_HPP

#include "AABB.hpp"
#include "Triangle.hpp"
#include "Vertex.hpp"

#include <cstddef>
#include <limits>
#include <vector>
namespace CRTSceneParser
{
enum class Axis
{
    X,
    Y,
    Z
};
struct AccelerationTreeNode
{
    static constexpr auto undefinedChildId = std::numeric_limits<size_t>::max();
    AABB box;
    std::vector<size_t> triangleIds_;
    size_t nodeChild1_ = undefinedChildId;
    size_t nodeChild2_ = undefinedChildId;
};
class AccelerationTree
{
    static constexpr auto undefinedChildId = std::numeric_limits<size_t>::max();
    std::vector<AccelerationTreeNode> nodes_;
    size_t max_depth_;
    size_t min_triangles_per_leaf_;

    size_t initialise(const std::vector<Vertex> &,
                      const std::vector<Triangle> &,
                      std::vector<size_t> &&,
                      const AABB &,
                      size_t,
                      size_t,
                      Axis) noexcept;

    void intersects(const Ray &ray, size_t nodeId, std::vector<size_t> &out_triangleIds) const noexcept;

  public:
    AccelerationTree(
        const std::vector<Vertex> &, const std::vector<Triangle> &, const AABB &, const size_t, const size_t) noexcept;

    void intersects(const Ray &, std::vector<size_t> &) const noexcept;
};
} // namespace CRTSceneParser
#endif // RENDERENGINE_ACCELERATIONTREE_HPP