#pragma once

#include "systems/resourceManagementSystem.h"
namespace Gameplay {
namespace Configs {
inline void setDustParticleEmitter(ParticleEmitterComponent &particleEmitter) {
  particleEmitter.direction = glm::vec3(0.0f, 0.0f, -1.0f);
  particleEmitter.shape = ParticleEmitterShape::Linear;
  particleEmitter.duration = 2.0f;
  particleEmitter.burst.count = 2;
  particleEmitter.burst.rate = 0.5f;
  particleEmitter.loop = false;
  particleEmitter.particleOverTime.maxAge = 2.0f;
  particleEmitter.particleOverTime.fadeIn = 1.0f;
  particleEmitter.particleOverTime.maxScale = 4.0f;
  particleEmitter.particleOverTime.minScale = 0.5f;
}
} // namespace Configs
} // namespace Gameplay
