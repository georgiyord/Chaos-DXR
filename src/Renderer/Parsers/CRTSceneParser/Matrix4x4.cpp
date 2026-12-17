#include "Matrix4x4.hpp"

#include <cassert>
#include <cmath>
#include <iomanip>

namespace CRTSceneParser
{
Matrix4x4::Matrix4x4() noexcept : data_{}
{
}
Matrix4x4::Matrix4x4(std::array<float, 16> data) noexcept : data_{data}
{
}

[[nodiscard]] const float &Matrix4x4::operator[](size_t row, size_t col) const noexcept
{
    assert(row >= 0 && col >= 0 && row < 4 && col < 4);
    return data_[row * 4 + col];
}

[[nodiscard]] Matrix4x4 Matrix4x4::zero() noexcept
{
    return {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
}
[[nodiscard]] Matrix4x4 Matrix4x4::one() noexcept
{
    return {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}};
}

[[nodiscard]] Matrix4x4 Matrix4x4::operator*(const Matrix4x4 &rhs) const noexcept
{
    return {{
        data_[0] * rhs[0, 0] + data_[1] * rhs[1, 0] + data_[2] * rhs[2, 0],
        data_[0] * rhs[0, 1] + data_[1] * rhs[1, 1] + data_[2] * rhs[2, 1],
        data_[0] * rhs[0, 2] + data_[1] * rhs[1, 2] + data_[2] * rhs[2, 2],
        data_[3] * rhs[0, 0] + data_[4] * rhs[1, 0] + data_[5] * rhs[2, 0],
        data_[3] * rhs[0, 1] + data_[4] * rhs[1, 1] + data_[5] * rhs[2, 1],
        data_[3] * rhs[0, 2] + data_[4] * rhs[1, 2] + data_[5] * rhs[2, 2],
        data_[6] * rhs[0, 0] + data_[7] * rhs[1, 0] + data_[8] * rhs[2, 0],
        data_[6] * rhs[0, 1] + data_[7] * rhs[1, 1] + data_[8] * rhs[2, 1],
        data_[6] * rhs[0, 2] + data_[7] * rhs[1, 2] + data_[8] * rhs[2, 2],
    }};
}

[[nodiscard]] vec3 operator*(const vec3 &vec, const Matrix4x4 &matrix) noexcept
{
    return {vec.x_ * matrix[0, 0] + vec.y_ * matrix[1, 0] + vec.z_ * matrix[2, 0],
            vec.x_ * matrix[0, 1] + vec.y_ * matrix[1, 1] + vec.z_ * matrix[2, 1],
            vec.x_ * matrix[0, 2] + vec.y_ * matrix[1, 2] + vec.z_ * matrix[2, 2]};
}

vec3 &operator*=(vec3 &vec, const Matrix4x4 &matrix) noexcept
{
    float newX = vec.x_ * matrix[0, 0] + vec.y_ * matrix[1, 0] + vec.z_ * matrix[2, 0];
    float newY = vec.x_ * matrix[0, 1] + vec.y_ * matrix[1, 1] + vec.z_ * matrix[2, 1];
    float newZ = vec.x_ * matrix[0, 2] + vec.y_ * matrix[1, 2] + vec.z_ * matrix[2, 2];
    vec.x_ = newX;
    vec.y_ = newY;
    vec.z_ = newZ;
    return vec;
}

std::ostream &operator<<(std::ostream &os, const Matrix4x4 &mat)
{
    os << std::fixed << std::setprecision(6) << std::right;
    os << std::setw(4) << mat[0, 0] << ", " << std::setw(4) << mat[0, 1] << ", " << std::setw(4) << mat[0, 2] << '\n'
       << std::setw(4) << mat[1, 0] << ", " << std::setw(4) << mat[1, 1] << ", " << std::setw(4) << mat[1, 2] << '\n'
       << std::setw(4) << mat[2, 0] << ", " << std::setw(4) << mat[2, 1] << ", " << std::setw(4) << mat[2, 2];
    return os;
}

} // namespace CRTSceneParser