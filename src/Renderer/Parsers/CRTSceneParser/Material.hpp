#ifndef RRENDERENGINE_MATERIAL_HPP
#define RRENDERENGINE_MATERIAL_HPP

#include <limits>
#include <string_view>
namespace CRTSceneParser
{
enum class MaterialType
{
    DIFFUSE,
    REFLECTIVE,
    REFRACTIVE,
    CONSTANT
};
[[nodiscard]] MaterialType getMaterialTypeFromString(std::string_view str);

struct Material
{
    MaterialType materialType = MaterialType::CONSTANT;
    size_t textureId = std::numeric_limits<size_t>::max();
    bool smoothShading = false;
    float ior = 1;
};
} // namespace CRTSceneParser
#endif // RRENDERENGINE_MATERIAL_HPP