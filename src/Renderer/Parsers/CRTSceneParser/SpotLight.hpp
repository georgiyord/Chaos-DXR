#ifndef RENDERENGINE_SPOTLIGHT_HPP
#define RENDERENGINE_SPOTLIGHT_HPP

#include "Vectors.hpp"
namespace CRTSceneParser
{
struct SpotLight
{
    float intensity_;
    vec3 position_;

    SpotLight(float intensity = 10, const vec3 &position = vec3::zero()) noexcept;
};
} // namespace CRTSceneParser
#endif // RENDERENGINE_SPOTLIGHT_HPP