#ifndef RENDERENGINE_TEXTURE_HPP
#define RENDERENGINE_TEXTURE_HPP

#include "Color.hpp"
#include "utils.hpp"

#include <cstddef>
#include <variant>
namespace CRTSceneParser
{
enum class TextureType
{
    ALBEDO,
    EDGES,
    CHECKER,
    BITMAP
};

struct AlbedoTexture
{
    Color albedo;
};

struct EdgesTexture
{
    Color edge_color;
    Color inner_color;
    float edge_width = floatNaN;
};

struct CheckerTexture
{
    Color color_A;
    Color color_B;
    float square_size = floatNaN;
};

struct BitmapTexture
{
    size_t id_bitmap = std::numeric_limits<size_t>::max();
};

using Texture = std::variant<AlbedoTexture, EdgesTexture, CheckerTexture, BitmapTexture>;

Texture createAlbedoTexture(const Color &) noexcept;
Texture createEdgesTexture(const Color &, const Color &, const float) noexcept;
Texture createCheckerTexture(const Color &, const Color &, const float) noexcept;
Texture createBitmapTexture(const size_t);
[[nodiscard]] TextureType getTextureTypeFromString(std::string_view);
} // namespace CRTSceneParser
#endif // RENDERENGINE_TEXTURE_HPP