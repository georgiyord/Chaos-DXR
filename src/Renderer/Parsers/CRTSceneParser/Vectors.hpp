#ifndef RENDERENGINE_VECTORS_HPP
#define RENDERENGINE_VECTORS_HPP
namespace CRTSceneParser
{
struct vec2
{
    float x_;
    float y_;

    vec2(float x, float y) noexcept;
    vec2() noexcept;

    [[nodiscard]] static vec2 zero() noexcept;

    [[nodiscard]] bool operator==(const vec2 &rhs) const noexcept;
    [[nodiscard]] bool operator!=(const vec2 &rhs) const noexcept;
    [[nodiscard]] vec2 operator-(const vec2 &rhs) const noexcept;
    [[nodiscard]] vec2 operator+(const vec2 &rhs) const noexcept;

    vec2 &operator-=(const vec2 &rhs) noexcept;
    vec2 &operator+=(const vec2 &rhs) noexcept;

    [[nodiscard]] vec2 operator/(float rhs) const noexcept;

    vec2 &operator*=(float rhs) noexcept;
    vec2 &operator/=(float rhs) noexcept;

    [[nodiscard]] float lengthSquared() const noexcept;
    [[nodiscard]] float length() const noexcept;

    [[nodiscard]] vec2 &normalise();

    void update(float x, float y) noexcept;
};
[[nodiscard]] vec2 operator*(float scalar, const vec2 &vec) noexcept;
[[nodiscard]] vec2 operator*(const vec2 &vec, float scalar) noexcept;

struct vec3
{
    float x_;
    float y_;
    float z_;

    vec3(float x, float y, float z) noexcept;
    vec3() noexcept;

    [[nodiscard]] static vec3 zero() noexcept;
    [[nodiscard]] static vec3 POS_X() noexcept;
    [[nodiscard]] static vec3 POS_Y() noexcept;
    [[nodiscard]] static vec3 POS_Z() noexcept;
    [[nodiscard]] static vec3 NEG_X() noexcept;
    [[nodiscard]] static vec3 NEG_Y() noexcept;
    [[nodiscard]] static vec3 NEG_Z() noexcept;

    [[nodiscard]] bool operator==(const vec3 &rhs) const noexcept;
    [[nodiscard]] bool operator!=(const vec3 &rhs) const noexcept;
    [[nodiscard]] vec3 operator-(const vec3 &rhs) const noexcept;
    [[nodiscard]] vec3 operator+(const vec3 &rhs) const noexcept;

    vec3 &operator-=(const vec3 &rhs) noexcept;
    vec3 &operator+=(const vec3 &rhs) noexcept;

    [[nodiscard]] vec3 operator/(float rhs) const noexcept;

    vec3 &operator*=(float rhs) noexcept;
    vec3 &operator/=(float rhs) noexcept;

    [[nodiscard]] float lengthSquared() const noexcept;
    [[nodiscard]] float length() const noexcept;

    vec3 &normalise();

    void update(float x, float y, float z) noexcept;
};

[[nodiscard]] vec3 crossProduct(const vec3 &a, const vec3 &b) noexcept;
[[nodiscard]] float dotProduct(const vec3 &a, const vec3 &b) noexcept;

[[nodiscard]] vec3 operator*(float scalar, const vec3 &vec) noexcept;
[[nodiscard]] vec3 operator*(const vec3 &vec, float scalar) noexcept;
} // namespace CRTSceneParser
#endif // RENDERENGINE_VECTORS_HPP
