#pragma once

#include "../engine/blender/v2/importer.h"
#include "../engine/renderer/bufferUtils.h"
#include "../engine/renderer/shaders/shaders.h"
#include "glm/ext/quaternion_float.hpp"
#include "glm/ext/vector_float3.hpp"
#include "systems/resourceManagementSystem.h"
#include <cstdint>
#include <string>

struct TransformAnimationDataFromObject {
  glm::vec3 location{};
  glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
  glm::vec3 scale{1.0f};
};

Blender::V2::BlenderModel loadAnimatedModel(std::string path);

// Advances clips/transitions and writes every skinned entity's bone matrices
// into the palette that gets copied to the GPU at the start of the frame.
void updateAnimations(Renderer::Shaders::BonePaletteBank::Data &bonePalette, const Renderer::Mesh::VMeshManager &meshManager);

bool hasActiveAnimationEnded(int entity, const Renderer::Mesh::VMeshManager &meshManager);
bool hasTransitionAnimationEnded(int entity);
bool hasActiveAnimationReachedFrame(int entity, float frame, const Renderer::Mesh::VMeshManager &meshManager);
bool didActiveAnimationCrossFrame(int entity, uint32_t animationIndex, float frame, const Renderer::Mesh::VMeshManager &meshManager);
void transitionToAnimation(AnimationComponent &animation, Renderable &renderable, uint32_t nextAnimation);
