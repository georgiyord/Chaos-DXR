#ifndef RENDERENGINE_BITMAP_HPP
#define RENDERENGINE_BITMAP_HPP

#include "Color.hpp"

#include "stb_image.h"
#include <cstddef>
#include <memory>
namespace CRTSceneParser
{
class Bitmap
{
    size_t width_;
    size_t height_;
    std::unique_ptr<unsigned char, decltype([](unsigned char *ptr) { stbi_image_free(ptr); })> data_;

  public:
    Bitmap(std::string_view);
    Bitmap(Bitmap &&) noexcept;
    Bitmap &operator=(Bitmap &&) noexcept;
    Bitmap(const Bitmap &) = delete;
    Bitmap &operator=(const Bitmap &) = delete;
    ~Bitmap() noexcept = default;

    [[nodiscard]] Color getColor(float x, float y) const noexcept;
};
} // namespace CRTSceneParser

#endif // RENDERENGINE_BITMAP_HPP