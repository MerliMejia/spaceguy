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

  uint i = id.x;
  uint particlesCount = PushConstantsBank::getUInt(SG_PUSH_PARTICLES_COUNT_INDEX);
  float minScale = PushConstantsBank::getFloat(SG_PUSH_EMITTER_MIN_SCALE);
  float maxScale = PushConstantsBank::getFloat(SG_PUSH_EMITTER_MAX_SCALE);
  float minOpacity = PushConstantsBank::getFloat(SG_PUSH_EMITTER_MIN_OPACITY);
  float maxOpacity = PushConstantsBank::getFloat(SG_PUSH_EMITTER_MAX_OPACITY);
  float fadeIn = PushConstantsBank::getFloat(SG_PUSH_EMITTER_FADE_IN);
  float fadeOut = PushConstantsBank::getFloat(SG_PUSH_EMITTER_FADE_OUT);

  float deltaTime = UniformBank::getFloat(SG_DELTA_TIME_INDEX);

  if (i >= particlesCount)
    return;

  Particle p = particlesPositions[i];

  p.position += p.dir * p.speed * deltaTime;
  p.age += deltaTime;

  p.t = p.age / p.maxAge;

  float whereInFadeScale = min(saturate(p.t / fadeIn), 1.0f);
  float whereInFadeOpacity = min(saturate(p.t / fadeIn), saturate((1 - p.t) / fadeOut));
  float scaleWeight = birthShape(whereInFadeScale, Easing::EaseOut);
  float opacityWeight = birthShape(whereInFadeOpacity, Easing::Smooth);

  p.scale = lerp(minScale, maxScale, scaleWeight);
  p.opacity = lerp(minOpacity, maxOpacity, opacityWeight);

  particlesPositions[i] = p;
}
