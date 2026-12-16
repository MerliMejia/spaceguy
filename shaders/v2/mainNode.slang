import banks;
import disney;
#include "banks_shared.h"

struct VSInput {
  float3 inPosition;
  float2 uv;
  float3 normal;
};

struct SkinnedVSInput {
  float3 inPosition;
  float2 uv;
  float3 normal;
  uint4 joints;
  float4 weights;
};

struct VSOutput {
  float4 pos : SV_Position;
  float4 sunClipPos;
  float2 uv;
  float3 worldPosition;
  float3 worldNormal;
};

float3x3 inverseTranspose3x3(float3x3 m) {
  float3 a = m[0];
  float3 b = m[1];
  float3 c = m[2];

  float3 r0 = cross(b, c);
  float3 r1 = cross(c, a);
  float3 r2 = cross(a, b);

  return float3x3(r0, r1, r2) / dot(a, r0);
}

[shader("vertex")]
VSOutput vertMain(VSInput input) {
  uint modelIndex = PushConstantsBank::getInt(SG_PUSH_MODEL_INDEX);

  float4x4 model = UniformBank::getFloat4x4(modelIndex);
  float4x4 view = UniformBank::getFloat4x4(SG_VIEW_INDEX);
  float4x4 proj = UniformBank::getFloat4x4(SG_PROJ_INDEX);
  float4x4 sunView = UniformBank::getFloat4x4(SG_SUN_VIEW_INDEX);
  float4x4 sunProj = UniformBank::getFloat4x4(SG_SUN_PROJ_INDEX);

  float4 worldPosition = mul(model, float4(input.inPosition, 1.0f));

  float3x3 normalMatrix = inverseTranspose3x3((float3x3)model);

  VSOutput output;
  float4 clip = mul(proj, mul(view, worldPosition));
  float4 sunClip = mul(sunProj, mul(sunView, worldPosition));
  output.pos = clip;
  output.sunClipPos = sunClip;
  output.uv = input.uv;
  output.worldPosition = worldPosition.xyz;
  output.worldNormal = normalize(mul(normalMatrix, input.normal));
  return output;
}

[shader("vertex")]
VSOutput vertAnimated(SkinnedVSInput input) {
  uint modelIndex = PushConstantsBank::getInt(SG_PUSH_MODEL_INDEX);

  float4x4 model = UniformBank::getFloat4x4(modelIndex);
  float4x4 view = UniformBank::getFloat4x4(SG_VIEW_INDEX);
  float4x4 proj = UniformBank::getFloat4x4(SG_PROJ_INDEX);
  float4x4 sunView = UniformBank::getFloat4x4(SG_SUN_VIEW_INDEX);
  float4x4 sunProj = UniformBank::getFloat4x4(SG_SUN_PROJ_INDEX);

  uint boneBase = PushConstantsBank::getUInt(SG_PUSH_BONE_BASE_INDEX);
  float4x4 skin = BonePaletteBank::getSkinMatrix(boneBase, input.joints, input.weights);

  float4 skinnedPosition = mul(skin, float4(input.inPosition, 1.0f));
  float3 skinnedNormal = mul((float3x3)skin, input.normal);

  float4 worldPosition = mul(model, skinnedPosition);

  VSOutput output;
  float4 clip = mul(proj, mul(view, worldPosition));
  float4 sunClip = mul(sunProj, mul(sunView, worldPosition));
  output.pos = clip;
  output.sunClipPos = sunClip;
  output.uv = input.uv;
  output.worldPosition = worldPosition.xyz;
  float3x3 normalMatrix = inverseTranspose3x3((float3x3)model);
  output.worldNormal = normalize(mul(normalMatrix, skinnedNormal));
  return output;
}

// flipNormal = true when shading the back side of a triangle so N faces the camera.
float4 shadeSurface(VSOutput input, bool flipNormal) {
  // Hemisphere ambient colors
  static const float3 kAmbientUp = float3(0.175, 0.2, 0.25);
  static const float3 kAmbientDown = float3(0.075, 0.065, 0.06);

  static const float kShadowBias = 0.001;

  // Textures
  int diffTexIndex = PushConstantsBank::getInt(SG_PUSH_DIFF_TEX_INDEX);
  Texture2D<float4> diffuseTexture = textures[diffTexIndex];

  float4 scroll = PushConstantsBank::getFloat4(SG_PUSH_UV_SCROLL);

  float2 dir = scroll.xy;
  float speed = scroll.z;
  float time = scroll.w;

  float2 flippedUv = float2(input.uv.x, 1.0f - input.uv.y);

  float2 scrollUv = flippedUv + dir * speed * time;

  bool scrollEnabled = speed != 0.0f;

  float2 sampledUv = flippedUv;

  float4 sampledColor = diffuseTexture.Sample(textureSampler, scrollEnabled ? scrollUv : sampledUv); // sRGB image -> linear

  uint materialIndex = PushConstantsBank::getUInt(SG_PUSH_MATERIAL_INDEX);
  float4 baseColorFactor = UniformBank::getMaterialSlot(materialIndex, SG_MATERIAL_SLOT_BASE_COLOR); // rgb = tint, a = opacity

  int isUnlit = PushConstantsBank::getInt(SG_PUSH_UNLIT);

  if (isUnlit != 0) {
    return float4(sampledColor.rgb * baseColorFactor.rgb, sampledColor.a * baseColorFactor.a);
  }

  // Shading vectors (world space)
  float3 sunPos = UniformBank::getFloat3(SG_SUN_POS_INDEX);
  float3 viewPos = UniformBank::getFloat3(SG_VIEW_POS_INDEX);
  float3 sunIntensity = UniformBank::getFloat3(SG_SUN_INTENSITY_INDEX);

  float3 N = normalize(input.worldNormal);
  if (flipNormal) {
    N = -N;
  }
  float3 L = normalize(sunPos - input.worldPosition);
  float3 V = normalize(viewPos - input.worldPosition);

  // Tangent frame without a tangent attribute: "latitude" tangent around world Z.
  // Smooth everywhere except exactly at the poles (N = +-Z), where it falls back to world X.
  float3 tangentAxis = (abs(N.z) < 0.999) ? float3(0.0, 0.0, 1.0) : float3(1.0, 0.0, 0.0);
  float3 X = normalize(cross(tangentAxis, N));
  float3 Y = cross(N, X);

  float NdotL = dot(N, L);

  // Shadow visibility (1 = lit, 0 = shadowed)
  // Clip space -> NDC. w is 1 for ortho
  float3 ndc = input.sunClipPos.xyz / input.sunClipPos.w;
  // NDC -> texture UV. Vulkan's +y down matches texture v, so no flip.
  float2 shadowUv = ndc.xy * 0.5 + 0.5;

  int depthTexIndex = PushConstantsBank::getInt(SG_PUSH_SAMPLED_DEPTH_PASS_IMAGE_INDEX);
  Texture2D<float4> depthTestTex = textures[depthTexIndex];
  float depth = depthTestTex.Sample(textureSampler, shadowUv).r; // depth lives in .r

  bool outsideShadowMap = any(shadowUv < 0.0) || any(shadowUv > 1.0) || ndc.z > 1.0;
  bool inShadow = !outsideShadowMap && (ndc.z - kShadowBias > depth);
  float visibility = inShadow ? 0.0 : 1.0;

  float4 paramsA = UniformBank::getMaterialSlot(materialIndex, SG_MATERIAL_SLOT_PARAMS_A);
  float4 paramsB = UniformBank::getMaterialSlot(materialIndex, SG_MATERIAL_SLOT_PARAMS_B);
  float4 coat = UniformBank::getMaterialSlot(materialIndex, SG_MATERIAL_SLOT_CLEARCOAT);

  DisneyMaterial mat;
  mat.baseColor = float4(sampledColor.rgb * baseColorFactor.rgb, baseColorFactor.a);
  mat.metallic = paramsA.x;
  mat.subsurface = paramsA.y;
  mat.specular = paramsA.z;
  mat.roughness = paramsA.w;
  mat.specularTint = paramsB.x;
  mat.anisotropic = paramsB.y;
  mat.sheen = paramsB.z;
  mat.sheenTint = paramsB.w;
  mat.clearcoat = coat.x;
  mat.clearcoatGloss = coat.y;

  float alpha = sampledColor.a * mat.baseColor.w;

  // Direct light from the sun (shadowed)
  float3 f = disneyBRDF(L, V, N, X, Y, mat);
  float3 direct = f * sunIntensity * saturate(NdotL) * visibility;

  // Ambient: hemisphere sky (never shadowed)
  // Diffuse part: sky color in the normal's direction
  float3 skyDiffuse = lerp(kAmbientDown, kAmbientUp, N.z * 0.5 + 0.5);
  float3 ambientDiffuse = skyDiffuse * mat.baseColor.rgb * (1.0 - mat.metallic);

  // Specular part: sky color in the reflection direction (toy IBL, keeps metals from going black)
  float3 R = reflect(-V, N);
  float3 skySpecular = lerp(kAmbientDown, kAmbientUp, R.z * 0.5 + 0.5);
  float3 specColor = lerp(float3(0.04, 0.04, 0.04), mat.baseColor.rgb, mat.metallic);
  float3 ambientSpecular = skySpecular * specColor;

  // Environment light arrives from every direction, so the grazing (Fresnel) terms use the
  // view angle instead of LdotH. Without these, sheen and clearcoat vanish under a front light.
  float FV = schlickWeight(saturate(dot(N, V)));
  float3 Ctint = (luminance(mat.baseColor.rgb) > 0.0) ? mat.baseColor.rgb / luminance(mat.baseColor.rgb) : kOne;

  // Sheen part: soft rim on the diffuse (cloth). Metals have no diffuse, so no sheen.
  float3 Csheen = lerp(kOne, Ctint, mat.sheenTint);
  float3 ambientSheen = skyDiffuse * mat.sheen * Csheen * FV * (1.0 - mat.metallic);

  // Clearcoat part: colorless IOR 1.5 layer reflecting the sky, same 0.25 scale as the BRDF.
  float coatFresnel = lerp(0.04, 1.0, FV);
  float3 ambientCoat = skySpecular * 0.25 * mat.clearcoat * coatFresnel;

  float3 ambient = ambientDiffuse + ambientSpecular + ambientSheen + ambientCoat;

  // Combine, tonemap (Reinhard), output linear (swapchain encodes sRGB)
  float3 color = direct + ambient;
  color = color / (1.0 + color);

  return float4(color, alpha);
}

[shader("fragment")]
float4 fragMain(VSOutput input) : SV_Target { return shadeSurface(input, false); }

[shader("fragment")]
float4 fragAlphaTested(VSOutput input, bool isFrontFace: SV_IsFrontFace) : SV_Target { return shadeSurface(input, !isFrontFace); }
