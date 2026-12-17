#include "Material.hpp"

#include <stdexcept>
namespace CRTSceneParser
{
[[nodiscard]] MaterialType getMaterialTypeFromString(std::string_view str)
{
    if (str == "diffuse")
    {
        return MaterialType::DIFFUSE;
    }
    else if (str == "reflective")
    {
        return MaterialType::REFLECTIVE;
    }
    else if (str == "refractive")
    {
        return MaterialType::REFRACTIVE;
    }
    else if (str == "constant")
    {
        return MaterialType::CONSTANT;
    }
    else [[unlikely]]
    {
        throw std::runtime_error(std::string{"Invalid Material Type enum string: "} + std::string{str} +
                                 "! This should have been caught by the validator "
                                 "but failed during the enum parser?");
    }
}
} // namespace CRTSceneParser