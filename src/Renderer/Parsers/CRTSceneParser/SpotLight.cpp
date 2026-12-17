#include "SpotLight.hpp"
namespace CRTSceneParser
{
SpotLight::SpotLight(float intensity, const vec3 &position) noexcept : intensity_(intensity), position_(position)
{
}
} // namespace CRTSceneParser