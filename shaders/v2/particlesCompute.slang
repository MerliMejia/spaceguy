import banks;
import types;
#include "banks_shared.h"

[[vk::binding(0, 1)]]
RWStructuredBuffer<Particle> particlesPositions;

enum Easing : uint {
  Linear,
  EaseIn,
  EaseOut,
  Smooth,
}

float birthShape(float x, Easing easing) {
  x = saturate(x); // guarantee the 0..1 input contract

  switch (easing) {
  case Easing.EaseIn:
    return x * x;
  case Easing.EaseOut:
    return 1.0 - (1.0 - x) * (1.0 - x);
  case Easing.Smooth:
    return x * x * (3.0 - 2.0 * x);
  default:
    return x; // Linear
  }
}

[shader("compute")]
[numthreads(64, 1, 1)]
void main(uint3 id: SV_DispatchThreadID) {

  uint rangeFrom = PushConstantsBank::getUInt(SG_PUSH_PARTICLE_EMITTER_RANGE_FROM_INDEX);
  uint emitterRangeCount = PushConstantsBank::getUInt(SG_PUSH_PARTICLE_EMITTER_RANGE_COUNT_INDEX);
  float minScale = PushConstantsBank::getFloat(SG_PUSH_EMITTER_MIN_SCALE);
  float maxScale = PushConstantsBank::getFloat(SG_PUSH_EMITTER_MAX_SCALE);
  float minOpacity = PushConstantsBank::getFloat(SG_PUSH_EMITTER_MIN_OPACITY);
  float maxOpacity = PushConstantsBank::getFloat(SG_PUSH_EMITTER_MAX_OPACITY);
  float fadeIn = PushConstantsBank::getFloat(SG_PUSH_EMITTER_FADE_IN);
  float fadeOut = PushConstantsBank::getFloat(SG_PUSH_EMITTER_FADE_OUT);

  float deltaTime = UniformBank::getFloat(SG_DELTA_TIME_INDEX);

  uint i = rangeFrom + id.x;

  if (id.x >= emitterRangeCount)
    return;

  Particle p = particlesPositions[i];

  // Dead or never spawned: collapse it to zero size so the draw produces
  // zero-area triangles (culled before the fragment shader), and stop simulating it.
  if (p.maxAge <= 0.0f || p.age >= p.maxAge) {
    p.scale = 0.0f;
    p.opacity = 0.0f;
    particlesPositions[i] = p;
    return;
  }

  p.position += p.dir * p.speed * deltaTime;
  p.age += deltaTime;

  // maxAge > 0 is guaranteed above, so this can't be NaN/inf.
  p.t = saturate(p.age / p.maxAge);

  // Configs may set these to 0; keep the divisions finite.
  float safeFadeIn = max(fadeIn, 1e-4f);
  float safeFadeOut = max(fadeOut, 1e-4f);

  float whereInFadeScale = saturate(p.t / safeFadeIn);
  float whereInFadeOpacity = min(saturate(p.t / safeFadeIn), saturate((1.0f - p.t) / safeFadeOut));
  float scaleWeight = birthShape(whereInFadeScale, Easing::EaseOut);
  float opacityWeight = birthShape(whereInFadeOpacity, Easing::Smooth);

  p.scale = lerp(minScale, maxScale, scaleWeight);
  p.opacity = lerp(minOpacity, maxOpacity, opacityWeight);

  particlesPositions[i] = p;
}
