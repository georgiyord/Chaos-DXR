#ifndef RENDERENGINE_AABB_HPP
#define RENDERENGINE_AABB_HPP

#include "Ray.hpp"
namespace CRTSceneParser
{
struct AABB
{
    vec3 min;
    vec3 max;

    bool intersects(const Ray &ray) const noexcept;
};
} // namespace CRTSceneParser
#endif // RENDERENGINE_AABB_HPP