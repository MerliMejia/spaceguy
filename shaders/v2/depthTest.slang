import banks;
#include "banks_shared.h"

struct VSInput {
  float3 inPosition;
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
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
  uint modelIndex = PushConstantsBank::getInt(SG_PUSH_MODEL_INDEX);

  float4x4 model = UniformBank::getFloat4x4(modelIndex);
  float4x4 view = UniformBank::getFloat4x4(SG_SUN_VIEW_INDEX);
  float4x4 proj = UniformBank::getFloat4x4(SG_SUN_PROJ_INDEX);

  float4 worldPosition = mul(model, float4(input.inPosition, 1.0f));

  VSOutput output;
  output.pos = mul(proj, mul(view, worldPosition));
  return output;
}

[shader("vertex")]
VSOutput vertAnimated(SkinnedVSInput input) {
  uint modelIndex = PushConstantsBank::getInt(SG_PUSH_MODEL_INDEX);

  float4x4 model = UniformBank::getFloat4x4(modelIndex);
  float4x4 view = UniformBank::getFloat4x4(SG_SUN_VIEW_INDEX);
  float4x4 proj = UniformBank::getFloat4x4(SG_SUN_PROJ_INDEX);

  uint boneBase = PushConstantsBank::getUInt(SG_PUSH_BONE_BASE_INDEX);
  float4x4 skin = BonePaletteBank::getSkinMatrix(boneBase, input.joints, input.weights);

  float4 worldPosition = mul(model, mul(skin, float4(input.inPosition, 1.0f)));

  VSOutput output;
  output.pos = mul(proj, mul(view, worldPosition));
  return output;
}
