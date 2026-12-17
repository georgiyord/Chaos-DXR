#ifndef RENDERENGINE_VERTEX_HPP
#define RENDERENGINE_VERTEX_HPP

#include "Vectors.hpp"
namespace CRTSceneParser
{
struct Vertex
{
    vec3 position;
    vec3 normal;
    vec3 uv;
};
} // namespace CRTSceneParser
#endif // RENDERENGINE_VERTEX_HPP