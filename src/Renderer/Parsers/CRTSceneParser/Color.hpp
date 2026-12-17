#ifndef RenderEngine_Color_HPP
#define RenderEngine_Color_HPP

// #include "utils.hpp"

#include "utils.hpp"
#include <concepts>
#include <stdexcept>

namespace CRTSceneParser
{
template <typename T>
    requires std::same_as<T, u16> || std::same_as<T, u8>
class ColorView;

class Color
{
    float r, g, b;

  public:
    constexpr Color(float red = 0.f, float green = 0.f, float blue = 0.f) : r(red), g(green), b(blue)
    {
        if (red < 0.f || green < 0.f || blue < 0.f)
            throw std::runtime_error("Color values cannot be negative");
    }
    constexpr Color(float grayValue) : r(grayValue), g(grayValue), b(grayValue)
    {
        if (grayValue < 0.f)
            throw std::runtime_error("Color values cannot be negative");
    }

    [[nodiscard]] ColorView<u8> getU8View() const noexcept;
    [[nodiscard]] ColorView<u16> getU16View() const noexcept;

    Color &operator*=(float val);
    [[nodiscard]] bool operator==(Color rhs) const noexcept;
    [[nodiscard]] bool operator!=(Color rhs) const noexcept;
    [[nodiscard]] float red() const noexcept;
    [[nodiscard]] float green() const noexcept;
    [[nodiscard]] float blue() const noexcept;

    [[nodiscard]] float &red() noexcept;
    [[nodiscard]] float &green() noexcept;
    [[nodiscard]] float &blue() noexcept;

    [[nodiscard]] static Color elementWiseMultiplication(const Color &lhs, const Color &rhs);
    [[nodiscard]] static Color elementWiseAddition(const Color &lhs, const Color &rhs);

    [[nodiscard]] static float clampChannel(float channel) noexcept;
};

[[nodiscard]] Color operator*(const Color &c, float val);
[[nodiscard]] Color operator*(float val, const Color &c);

namespace Colors
{
constexpr Color Black = Color(0.f, 0.f, 0.f);
constexpr Color Red = Color(1.f, 0.f, 0.f);
constexpr Color Green = Color(0.f, 1.f, 0.f);
constexpr Color Blue = Color(0.f, 0.f, 1.f);
constexpr Color Yellow = Color(1.f, 1.f, 0.f);
constexpr Color Cyan = Color(0.f, 1.f, 1.f);
constexpr Color Purple = Color(1.f, 0.f, 1.f);
constexpr Color White = Color(1.f, 1.f, 1.f);
}; // namespace Colors
} // namespace CRTSceneParser
#endif // RenderEngine_Color_HPP