#include "Bitmap.hpp"

#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <stdio.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
namespace CRTSceneParser
{
Bitmap::Bitmap(std::string_view bitmapPath)
{
    int tmpWidth, tmpHeight;
    data_.reset(stbi_load(bitmapPath.data(), &tmpWidth, &tmpHeight, nullptr, 3));
    if (data_.get() == nullptr)
    {
        std::string err = stbi_failure_reason();
        // if (err == "can't fopen")
        // {
        //     err += '\n';
        //     err += std::strerror_s(errno);
        // }
        err += "\n";
        err += bitmapPath;
        throw std::runtime_error(err);
    }
    width_ = static_cast<size_t>(tmpWidth);
    height_ = static_cast<size_t>(tmpHeight);
}
Bitmap::Bitmap(Bitmap &&rhs) noexcept : width_(rhs.width_), height_(rhs.height_), data_(std::move(rhs.data_))
{
}

Bitmap &Bitmap::operator=(Bitmap &&rhs) noexcept
{
    if (&rhs != this)
    {
        width_ = rhs.width_;
        height_ = rhs.height_;
        data_ = std::move(rhs.data_);
    }
    return *this;
}

[[nodiscard]] Color Bitmap::getColor(float x, float y) const noexcept
{
    assert(x >= 0.f && y >= 0.f && x < 1.f && y < 1.f && !std::isnan(x) && !std::isnan(y) && !std::isinf(x) &&
           !std::isinf(y));
    size_t x_ = static_cast<size_t>(std::floor(x * static_cast<float>(width_)));
    size_t y_ = static_cast<size_t>(std::floor(y * static_cast<float>(height_)));
    size_t pixelOffset = 3 * (x_ + y_ * static_cast<size_t>(width_));
    constexpr float reciprocate = 1.f / 255.f;
    float r = static_cast<float>(data_.get()[pixelOffset + 0]) * reciprocate;
    float g = static_cast<float>(data_.get()[pixelOffset + 1]) * reciprocate;
    float b = static_cast<float>(data_.get()[pixelOffset + 2]) * reciprocate;
    return {r, g, b};
}
} // namespace CRTSceneParser