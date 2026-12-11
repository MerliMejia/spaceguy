#pragma once

#include <glm/glm.hpp>

// Disney principled BRDF sliders (defaults from wdas/brdf disney.brdf).
struct DisneyMaterial {
  glm::vec4 baseColor{1.0f, 1.0f, 1.0f, 1.0f};
  float metallic = 0.0f;
  float subsurface = 0.0f;
  float specular = 0.5f;
  float roughness = 0.5f;
  float specularTint = 0.0f;
  float anisotropic = 0.0f;
  float sheen = 0.0f;
  float sheenTint = 0.5f;
  float clearcoat = 0.0f;
  float clearcoatGloss = 1.0f;
};

// Real-world material presets
// https://physicallybased.info/
// https://dev.epicgames.com/documentation/unreal-engine/physically-based-materials-in-unreal-engine

namespace Renderer {
namespace Materials {

namespace Metals {
inline const DisneyMaterial Gold{.baseColor = {1.059f, 0.773f, 0.307f, 1.0f}, .metallic = 1.0f, .roughness = 0.2f};
inline const DisneyMaterial Silver{.baseColor = {0.991f, 0.985f, 0.974f, 1.0f}, .metallic = 1.0f, .roughness = 0.2f};
inline const DisneyMaterial Copper{.baseColor = {0.932f, 0.623f, 0.522f, 1.0f}, .metallic = 1.0f, .roughness = 0.3f};
inline const DisneyMaterial Brass{.baseColor = {0.910f, 0.778f, 0.423f, 1.0f}, .metallic = 1.0f, .roughness = 0.3f};
inline const DisneyMaterial Aluminum{.baseColor = {0.913f, 0.921f, 0.925f, 1.0f}, .metallic = 1.0f, .roughness = 0.4f}; // Unreal
inline const DisneyMaterial Iron{.baseColor = {0.530f, 0.513f, 0.494f, 1.0f}, .metallic = 1.0f, .roughness = 0.5f};
inline const DisneyMaterial StainlessSteel{.baseColor = {0.669f, 0.639f, 0.598f, 1.0f}, .metallic = 1.0f, .roughness = 0.3f};
inline const DisneyMaterial BrushedSteel{.baseColor = {0.669f, 0.639f, 0.598f, 1.0f}, .metallic = 1.0f, .roughness = 0.35f, .anisotropic = 0.8f};
inline const DisneyMaterial Chromium{.baseColor = {0.654f, 0.685f, 0.701f, 1.0f}, .metallic = 1.0f, .roughness = 0.05f};
inline const DisneyMaterial Nickel{.baseColor = {0.697f, 0.641f, 0.563f, 1.0f}, .metallic = 1.0f, .roughness = 0.3f};
inline const DisneyMaterial Platinum{.baseColor = {0.765f, 0.730f, 0.676f, 1.0f}, .metallic = 1.0f, .roughness = 0.2f};
inline const DisneyMaterial Titanium{.baseColor = {0.542f, 0.497f, 0.449f, 1.0f}, .metallic = 1.0f, .roughness = 0.4f}; // Unreal
inline const DisneyMaterial Zinc{.baseColor = {0.808f, 0.844f, 0.865f, 1.0f}, .metallic = 1.0f, .roughness = 0.4f};
inline const DisneyMaterial Cobalt{.baseColor = {0.699f, 0.704f, 0.671f, 1.0f}, .metallic = 1.0f, .roughness = 0.3f};
inline const DisneyMaterial Lead{.baseColor = {0.626f, 0.640f, 0.693f, 1.0f}, .metallic = 1.0f, .roughness = 0.5f};
inline const DisneyMaterial Tungsten{.baseColor = {0.537f, 0.536f, 0.519f, 1.0f}, .metallic = 1.0f, .roughness = 0.3f};
inline const DisneyMaterial Mercury{.baseColor = {0.781f, 0.780f, 0.778f, 1.0f}, .metallic = 1.0f, .roughness = 0.02f};
} // namespace Metals

namespace NonMetals {
inline const DisneyMaterial Charcoal{.baseColor = {0.020f, 0.020f, 0.020f, 1.0f}, .roughness = 0.9f};
inline const DisneyMaterial AsphaltFresh{.baseColor = {0.043f, 0.041f, 0.040f, 1.0f}, .specular = 0.67f, .roughness = 0.9f}; // IOR 1.6
inline const DisneyMaterial Tire{.baseColor = {0.023f, 0.023f, 0.023f, 1.0f}, .roughness = 0.85f};
inline const DisneyMaterial Grass{.baseColor = {0.105f, 0.133f, 0.041f, 1.0f}, .subsurface = 0.3f, .roughness = 0.6f};
inline const DisneyMaterial Sand{.baseColor = {0.440f, 0.386f, 0.231f, 1.0f}, .roughness = 0.9f};
inline const DisneyMaterial Concrete{.baseColor = {0.510f, 0.510f, 0.510f, 1.0f}, .roughness = 0.9f};
inline const DisneyMaterial Brick{.baseColor = {0.262f, 0.095f, 0.061f, 1.0f}, .roughness = 0.85f};
inline const DisneyMaterial Terracotta{.baseColor = {0.555f, 0.212f, 0.110f, 1.0f}, .roughness = 0.8f};
inline const DisneyMaterial Clay{.baseColor = {0.256f, 0.118f, 0.091f, 1.0f}, .roughness = 0.8f};
inline const DisneyMaterial Rust{.baseColor = {0.181f, 0.057f, 0.017f, 1.0f}, .roughness = 0.9f}; // rust is not a conductor
inline const DisneyMaterial Snow{.baseColor = {0.850f, 0.850f, 0.850f, 1.0f}, .subsurface = 0.5f, .specular = 0.225f, .roughness = 0.8f}; // IOR 1.31

inline const DisneyMaterial Marble{.baseColor = {0.830f, 0.791f, 0.753f, 1.0f}, .subsurface = 0.5f, .roughness = 0.2f};
inline const DisneyMaterial Porcelain{.baseColor = {0.745f, 0.745f, 0.723f, 1.0f}, .roughness = 0.3f, .clearcoat = 1.0f, .clearcoatGloss = 0.95f};
inline const DisneyMaterial Bone{.baseColor = {0.793f, 0.793f, 0.664f, 1.0f}, .roughness = 0.6f};
inline const DisneyMaterial Pearl{.baseColor = {0.800f, 0.750f, 0.700f, 1.0f}, .specular = 0.81f, .roughness = 0.2f}; // IOR 1.68

inline const DisneyMaterial Cardboard{.baseColor = {0.351f, 0.208f, 0.110f, 1.0f}, .roughness = 0.85f};
inline const DisneyMaterial OfficePaper{.baseColor = {0.794f, 0.834f, 0.884f, 1.0f}, .roughness = 0.8f};
inline const DisneyMaterial Blackboard{.baseColor = {0.039f, 0.039f, 0.039f, 1.0f}, .roughness = 0.8f};
inline const DisneyMaterial Whiteboard{.baseColor = {0.869f, 0.867f, 0.771f, 1.0f}, .roughness = 0.15f};
inline const DisneyMaterial GrayCard{.baseColor = {0.180f, 0.180f, 0.180f, 1.0f}, .roughness = 0.9f}; // 18% photographic gray

inline const DisneyMaterial CarPaint{.baseColor = {0.100f, 0.100f, 0.100f, 1.0f}, .roughness = 0.4f, .clearcoat = 1.0f, .clearcoatGloss = 0.9f};
inline const DisneyMaterial PlasticGlossy{.baseColor = {1.0f, 1.0f, 1.0f, 1.0f}, .roughness = 0.2f};
inline const DisneyMaterial PlasticMatte{.baseColor = {1.0f, 1.0f, 1.0f, 1.0f}, .roughness = 0.6f};

inline const DisneyMaterial Chocolate{.baseColor = {0.162f, 0.091f, 0.060f, 1.0f}, .roughness = 0.4f};
inline const DisneyMaterial Banana{.baseColor = {0.634f, 0.532f, 0.111f, 1.0f}, .roughness = 0.5f};
inline const DisneyMaterial Orange{.baseColor = {0.615f, 0.205f, 0.010f, 1.0f}, .roughness = 0.5f};
inline const DisneyMaterial Lemon{.baseColor = {0.617f, 0.366f, 0.045f, 1.0f}, .roughness = 0.4f};
inline const DisneyMaterial Carrot{.baseColor = {0.713f, 0.170f, 0.026f, 1.0f}, .roughness = 0.5f};
inline const DisneyMaterial Milk{.baseColor = {0.815f, 0.813f, 0.682f, 1.0f}, .subsurface = 1.0f, .specular = 0.277f, .roughness = 0.1f}; // Unreal specular
} // namespace NonMetals

} // namespace Materials
} // namespace Renderer
