#include "particlesSystem.h"
#include "engine/renderer/renderGraph/renderGraphUtils.h"
#include "glm/fwd.hpp"
#include "glm/geometric.hpp"
#include "resourceManagementSystem.h"
#include "utils/math.h"
#include "utils/time.h"
#include "utils/types.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

int32_t usedParticles = 0;
std::vector<Renderer::RenderGraph::Context::ParticleRange> freeToUseParticles;

static void updateEmitter(ParticleEmitterComponent &emitter, Renderer::RenderGraph::RenderGraph &renderGraph) {

  TransformComponent &tc = getTransform(emitter.entity);
  Transform t = modelToTransform(tc.model);

  // Ring buffer: wrap to the start of the range. maxParticles() is sized so
  // the slots being overwritten belong to particles that are already dead.
  size_t capacity = emitter.range.to - emitter.range.from;
  if (emitter.burst.offset + emitter.burst.count > capacity) {
    emitter.burst.offset = 0;
  }

  size_t first = emitter.range.from + emitter.burst.offset;
  size_t last = std::min<size_t>(first + emitter.burst.count, emitter.range.to);

  auto spawnParticle = [&](size_t i) -> Renderer::Types::Particle & {
    Renderer::Types::Particle &particle = renderGraph.context.particlesData[i];

    // Start from a clean particle so nothing from the slot's previous owner survives.
    particle = Renderer::Types::Particle{};
    particle.age = 0.0f;
    particle.t = 0.0f;
    particle.maxAge = emitter.particleOverTime.maxAge;
    particle.scale = emitter.particleOverTime.minScale;
    particle.opacity = emitter.particleOverTime.minOpacity;

    return particle;
  };

  if (emitter.shape == ParticleEmitterShape::Cone) {

    float radius = 1.0f;
    std::vector<glm::vec2> outCircles = generateCirclePoints(t.position, radius, emitter.burst.count);

    size_t currentCirclePoint = 0;

    for (size_t i = first; i < last; i++) {
      float randomSpeed = 2.0f;

      glm::vec3 outCirclePosition = glm::vec3(outCircles[currentCirclePoint], 0.0);
      Renderer::Types::Particle &particle = spawnParticle(i);

      particle.position = outCirclePosition;

      glm::vec3 radial = outCirclePosition - glm::vec3(0.0f);
      glm::vec3 forward = -glm::normalize(emitter.direction);
      float topCone = 0.2f;
      float bottomCone = 0.5f;

      // At some point convert these magic numbers into configs...
      particle.dir = glm::normalize(forward * topCone + glm::normalize(radial) * bottomCone);
      particle.speed = randomSpeed;

      currentCirclePoint++;
    }
  } else if (emitter.shape == ParticleEmitterShape::Linear) {

    for (size_t i = first; i < last; i++) {
      Renderer::Types::Particle &particle = spawnParticle(i);

      particle.position = glm::vec3(0.0f);
      // At some point convert these magic numbers into configs...
      particle.dir = glm::normalize(glm::vec3(0.0f, 0.0f, 1.0f));
      particle.speed = randomFloatBetween(0.4f, 1.0f);
    }
  } else if (emitter.shape == ParticleEmitterShape::Sphere) {
    std::vector<glm::vec3> points = generatePointsOnSphere(emitter.maxParticles(), 2.0f, glm::vec3(0.0f));
    size_t currentPointIndex = 0;

    for (size_t i = first; i < last; i++) {
      Renderer::Types::Particle &particle = spawnParticle(i);
      glm::vec3 currentPoint = points[currentPointIndex];

      particle.position = currentPoint;
      particle.dir = glm::normalize(glm::vec3(0.0f) - currentPoint);
      particle.speed = randomFloatBetween(0.4f, 1.0f);

      currentPointIndex++;
    }
  }

  // Only upload what was actually written.
  if (last > first) {
    renderGraph.context.particlesDirtyRanges.push_back(Renderer::RenderGraph::Context::ParticleRange{.from = first, .to = last});
  }

  emitter.burst.offset += emitter.burst.count;
}
static void initEmitter(ParticleEmitterComponent &emitter) {
  uint32_t maxParticles = emitter.maxParticles();

  if (usedParticles + maxParticles > MAX_PARTICLES) {
    throw std::runtime_error("TRYING TO ADD MORE THAN SUPPORTED MAX_PARTICLES");
  }

  emitter.range.from = usedParticles;
  emitter.range.to = usedParticles + maxParticles;
  usedParticles += maxParticles;
}

void initParticlesSystem() {

  for (auto &emitter : resources.particleEmitters) {
    initEmitter(emitter);
  }
}

void updateParticlesSystem(Renderer::RenderGraph::RenderGraph &renderGraph) {
  for (auto &emitter : resources.particleEmitters) {
    if (!emitter.visible)
      continue;

    emitter.time += timeState.deltaTime;

    if (emitter.time >= emitter.duration && emitter.burst.lastBurst > 0 && emitter.time - emitter.burst.lastBurst >= emitter.particleOverTime.maxAge &&
        emitter.loop == false) {
      emitter.visible = false;
      continue;
    }

    if (emitter.time >= emitter.duration) {
      if (emitter.loop) {
        emitter.time = 0;
        emitter.burst.time = 0;
        updateEmitter(emitter, renderGraph);
      } else {
        // TODO - At some point when particle emitters are able to be spawned in mid game.
        // freeToUseParticles.push_back(emitter.range);
        // destroyEntity(emitter.entity);
        continue;
      }
    }

    emitter.burst.time += timeState.deltaTime;
    if (emitter.burst.time >= emitter.burst.rate) {
      updateEmitter(emitter, renderGraph);
      emitter.burst.lastBurst = emitter.time;
      emitter.burst.time = 0;
    }
  }
}
