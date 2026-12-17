#ifndef RENDERENGINE_MATRIX4x4_HPP
#define RENDERENGINE_MATRIX4x4_HPP

#include "Vectors.hpp"

#include <array>
#include <cstddef>
namespace CRTSceneParser
{
class Matrix4x4
{
    using Matrix = Matrix4x4;
    std::array<float, 16> data_;

  public:
    Matrix4x4() noexcept;
    Matrix4x4(std::array<float, 16> data) noexcept;

    [[nodiscard]] const float &operator[](size_t row, size_t col) const noexcept;

    [[nodiscard]] static Matrix4x4 zero() noexcept;
    [[nodiscard]] static Matrix4x4 one() noexcept;

    [[nodiscard]] Matrix operator*(const Matrix &rhs) const noexcept;
};

[[nodiscard]] vec4 operator*(const vec4 &vec, const Matrix4x4 &matrix) noexcept;
vec4 &operator*=(vec4 &vec, const Matrix4x4 &matrix) noexcept;
} // namespace CRTSceneParser
#endif // RENDERENGINE_MATRIX4x4_HPP