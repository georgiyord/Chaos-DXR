#include "Texture.hpp"

#include <stdexcept>
namespace CRTSceneParser
{
[[nodiscard]] TextureType getTextureTypeFromString(std::string_view str)
{
    if (str == "albedo")
    {
        return TextureType::ALBEDO;
    }
    else if (str == "edges")
    {
        return TextureType::EDGES;
    }
    else if (str == "checker")
    {
        return TextureType::CHECKER;
    }
    else if (str == "bitmap")
    {
        return TextureType::BITMAP;
    }
    else [[unlikely]]
    {
        throw std::runtime_error(std::string{"Invalid Texture Type enum string: "} + std::string{str} +
                                 "! This should have been caught by the validator "
                                 "but failed during the enum parser?");
    }
}

Texture createAlbedoTexture(const Color &albedo) noexcept
{
    return AlbedoTexture{albedo};
}
Texture createEdgesTexture(const Color &inner_color, const Color &edge_color, const float edge_width) noexcept
{
    return EdgesTexture{edge_color, inner_color, edge_width};
}
Texture createCheckerTexture(const Color &color_A, const Color &color_B, const float square_size) noexcept
{
    return CheckerTexture{color_A, color_B, square_size};
}
Texture createBitmapTexture(const size_t id_bitmap)
{
    return BitmapTexture{id_bitmap};
}
} // namespace CRTSceneParser