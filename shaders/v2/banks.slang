import types;
#include "banks_shared.h"

namespace UniformBank {
float getFloat(uint index) {
  uint slot = SG_UNIFORM_FLOAT_FROM + index / 4;
  uint component = index % 4;

  return globalUniforms.data[slot][component];
}

float2 getFloat2(uint index) {
  uint slot = SG_UNIFORM_VEC2_FROM + index / 2;
  uint pair = index % 2;

  return pair == 0 ? globalUniforms.data[slot].xy : globalUniforms.data[slot].zw;
}

float3 getFloat3(uint index) {
  uint slot = SG_UNIFORM_VEC3_FROM + index;
  return globalUniforms.data[slot].xyz;
}

float4 getFloat4(uint index) {
  uint slot = SG_UNIFORM_VEC4_FROM + index;
  return globalUniforms.data[slot];
}

float4x4 getFloat4x4(uint index) {
  uint start = SG_UNIFORM_MAT4_FROM + index * 4;

  return float4x4(globalUniforms.data[start + 0], globalUniforms.data[start + 1], globalUniforms.data[start + 2], globalUniforms.data[start + 3]);
}

float4 getMaterialSlot(uint materialIndex, uint field) { return getFloat4(SG_UNIFORM_MATERIAL_VEC4_FROM + materialIndex * SG_MATERIAL_VEC4_SLOTS + field); }
};

namespace PushConstantsBank {
float getFloat(uint index) {
  uint slot = SG_PUSH_FLOAT_FROM + index / 4;
  uint component = index % 4;

  return pushConstants.floatData[slot][component];
}

float2 getFloat2(uint index) {
  uint slot = SG_PUSH_VEC2_FROM + index / 2;
  uint pair = index % 2;

  return pair == 0 ? pushConstants.floatData[slot].xy : pushConstants.floatData[slot].zw;
}

float4 getFloat4(uint index) {
  uint slot = SG_PUSH_VEC4_FROM + index;
  return pushConstants.floatData[slot];
}

uint getUInt(uint index) {
  uint slot = index / 4;
  uint component = index % 4;

  return pushConstants.integerData[slot][component];
}

int getInt(uint index) { return asint(getUInt(index)); }

};

namespace BonePaletteBank {
float4x4 getFloat4x4(uint index) {
  uint start = index * 4;

  return float4x4(bonePalette[start + 0], bonePalette[start + 1], bonePalette[start + 2], bonePalette[start + 3]);
}

// Linear blend skinning: weighted sum of up to four skin matrices.
float4x4 getSkinMatrix(uint baseIndex, uint4 joints, float4 weights) {
  return getFloat4x4(baseIndex + joints.x) * weights.x + getFloat4x4(baseIndex + joints.y) * weights.y + getFloat4x4(baseIndex + joints.z) * weights.z +
         getFloat4x4(baseIndex + joints.w) * weights.w;
}
};

struct GlobalUniforms {
  float4 data[SG_UNIFORM_TOTAL_SLOTS];
};

[[vk::binding(0, 0)]]
ConstantBuffer<GlobalUniforms> globalUniforms;

[[vk::binding(1, 0)]]
SamplerState textureSampler;
[[vk::binding(2, 0)]]
Texture2D<float4> textures[SG_MAX_TEXTURES];

[[vk::binding(3, 0)]]
StructuredBuffer<float4> bonePalette;

[[vk::binding(4, 0)]]
StructuredBuffer<Particle> particles;

struct PushConstantData {
  // Slots 0–3: floats, float2s, and float4s
  float4 floatData[SG_PUSH_INT_FROM];

  // Slots 4–7: 16 integer values
  uint4 integerData[SG_PUSH_INT_SLOTS];
};

[[vk::push_constant]]
PushConstantData pushConstants;
