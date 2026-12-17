#pragma once

#include "../engine/blender/v2/importer.h"
#include "../engine/renderer/shaders/shaders.h"
#include "../utils/math.h"
#include "../utils/types.h"
#include "engine/renderer/mesh/vMeshManager.h"
#include "engine/renderer/renderGraph/renderGraphUtils.h"
#include "engine/renderer/vDevice.h"
#include "glm/fwd.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

enum class ObjectRenderKind { Static, Animated, TransformAnimated };

enum class BehaviorKind { None, Wizard };

struct UVScroll {
  glm::vec2 dir = glm::vec2(1.0f, 0.0f);
  float speed = 1.0f;
  float time = 0.0f;
  bool enabled = false;
};

struct Renderable {
  int entity = -1;
  ObjectRenderKind renderKind = ObjectRenderKind::Static;
  const Mesh *mesh = nullptr;
  size_t meshV2 = Renderer::Mesh::INVALID_MESH_HANDLE;
  size_t animatedMeshV2 = Renderer::Mesh::INVALID_MESH_HANDLE;
  const AnimatedMesh *animatedMesh = nullptr;
  const TransformAnimatedMesh *transformAnimatedMesh = nullptr;
  bool visible = true;
  bool unlit = false;
  uint32_t textureIndex = -1;
  uint32_t materialIndex = SG_DEFAULT_MATERIAL_INDEX;
  UVScroll uvScroll{};
  bool alphaTested = false; // cutout holes (discard), both faces drawn
};

struct TransformComponent {
  int entity = -1;
  glm::mat4 model{1.0f};
  glm::mat4 baseModel{1.0f};
  int modelIndex = -1;
};

struct AnimationTransition {
  bool isTransitioning = false;
  uint32_t activeFrame = 0;
  float animationTimeSeconds = 0.0f;
  float animationPlaySpeed = 1.0f;
  float duration = 0.2f;
  uint32_t nextActiveAnimation = -1;
};

struct AnimationComponent {
  int entity = -1;
  AnimationTransition transition{};
  uint32_t activeAnimation = 0;
  uint32_t activeFrame = 0;
  float animationTimeSeconds = 0.0f;
  float animationPlaySpeed = 1.0f;

  float previousAnimationTimeSeconds = 0.0f;
  uint32_t clipStepCount = 0;

  // Skinning
  uint32_t bonePaletteBase = UINT32_MAX;
  std::vector<BonePose> localPose;
  std::vector<BonePose> transitionFromPose;
};

struct ProjectileComponent {
  int entity = -1;
  int ownerEntity = -1;
  int travelEffectEmitter = -1;
  glm::vec3 direction{0.0f, -1.0f, 0.0f};
  float speed = 20.0f;
  float timeAlive = 0.0f;
};

enum class WizzardState { None, ChoosingNewPosition, MovingToPosition, Attacking, Waiting, Evading, Recovering, Flying, OnTheFloor };

struct WizardBehaviorComponent {
  int entity = -1;
  WizzardState state = WizzardState::None;
  glm::vec2 nextPos{0.0f};
  glm::vec4 debugColor{1.0f};
  float speed = 8.0f;

  float stamina = 1.0f;
  float maxStamina = 1.0f;
  float staminaRecoverPerSecond = 0.35f;
  float moveStaminaPerSecond = 0.18f;
  float evadeStaminaCost = 0.28f;
  float attackStaminaCost = 0.32f;
  glm::vec3 initialPos = glm::vec3{0.0f};

  glm::vec2 evadeDir{0.0f};
  glm::vec2 previousPosition{0.0f};
  glm::vec2 velocity{0.0f};

  int nextAttackEntity = -1;
  float attackTime = 0;
  float toBeDestroyedTime = 0;

  int attackCounter = 0;
  int shootEffecEntity = -1;
  int attackLightEntity = -1;

  bool gotHitHard = false;
  int attackerEntity = -1;
};

enum class OgreState { InitiatingAttackMode, InAttackMode, Iddle, MovingToAttack, Attacking };

struct OgreBehaviorComponent {
  int entity = -1;
  OgreState state = OgreState::Iddle;
  int bladeEntity = -1;
  int attackingEntity = -1;

  float initAttackTime = 0;
};

struct AttachmentAnimationComponent {
  int entity = -1;
  int parentEntity = -1;
  // Normally attachments will be on all the animations
  bool allAnimations = true;
  // If at some point I decide to have an attachment be on only selected
  // animations. I will need to implement that logic anyway...
  std::vector<int> animationIndices;
  // -1 to force myself to change it when adding the component.
  int attachmentIndex = -1;
};

struct SunLightComponent {
  int entity = -1;
  glm::vec3 direction{-0.4f, 0.5f, -1.0f};
  glm::vec3 color{1.0f, 0.95f, 0.85f};
  float intensity = 1.0f;
};

struct PointLightComponent {
  int entity = -1;
  glm::vec3 position{0.0f};
  glm::vec3 color{1.0f};
  glm::vec3 attenuation{1.0f, 0.09f, 0.032f};
  float intensity = 1.0f;
};

struct GravityComponent {
  int entity = -1;
  glm::vec3 velocity{0.0f};
};

// V2
struct ParticleBurst {
  float rate = 1.0f;
  float time = 0.0f;
  float lastBurst = 0.0f;
  uint32_t offset = 0;
  uint32_t count = 1;
};

struct ParticleOverTime {
  float minScale = 0.0f;
  float maxScale = 1.0f;
  float minOpacity = 0.0f;
  float maxOpacity = 1.0f;
  float fadeIn = 0.2f;
  float fadeOut = 0.2f;
  float maxAge = 1.0f;
  glm::vec4 colorFrom = glm::vec4(1.0f);
  glm::vec4 colorTo = glm::vec4(1.0f);
};

struct ParticleEmitterComponent {
  int entity = -1;
  bool visible = true;
  size_t particleMesh = Renderer::Mesh::INVALID_MESH_HANDLE;
  glm::vec3 direction = glm::vec3(0.0f);
  ParticleEmitterShape shape = ParticleEmitterShape::Cone;
  float duration = 1.0f;
  float time = 0.0f;
  Renderer::RenderGraph::Context::ParticleRange range{};
  ParticleBurst burst{};
  // Slots needed so a slot is never reused while its particle is alive.
  // +1 burst absorbs emission jitter from the accumulated deltaTime.
  uint32_t maxParticles() const {
    uint32_t aliveBursts = static_cast<uint32_t>(std::ceil(particleOverTime.maxAge / burst.rate)) + 1;

    if (!loop) {
      uint32_t totalBursts = static_cast<uint32_t>(std::floor(duration / burst.rate)) + 1;
      aliveBursts = (std::min)(aliveBursts, totalBursts);
    }

    return aliveBursts * burst.count;
  };
  bool loop = false;
  uint32_t textureIndex = -1;
  ParticleOverTime particleOverTime{};
  bool clip = false;
};

struct Resources {
  std::vector<Renderable> renderables;
  std::vector<TransformComponent> transforms;
  std::vector<AnimationComponent> animations;
  std::vector<ProjectileComponent> projectiles;
  std::vector<WizardBehaviorComponent> wizardBehaviors;
  std::vector<OgreBehaviorComponent> ogreBehaviors;
  std::vector<AttachmentAnimationComponent> attachmentAnimationComponents;
  std::vector<SunLightComponent> sunLights;
  std::vector<PointLightComponent> pointLights;
  std::vector<GravityComponent> gravities;
  std::vector<ParticleEmitterComponent> particleEmitters;
};

extern Resources resources;

int createEntity();
bool isEntityAlive(int entity);

template <typename T> T &addComponent(int entity);

Renderable &addRenderable(int entity);
Renderable &getRenderable(int entity);
Renderable *tryGetRenderable(int entity);

TransformComponent &addTransform(int entity);
TransformComponent &getTransform(int entity);
TransformComponent *tryGetTransform(int entity);

AnimationComponent &addAnimation(int entity);
AnimationComponent &getAnimation(int entity);
AnimationComponent *tryGetAnimation(int entity);

ProjectileComponent &addProjectile(int entity);
ProjectileComponent &getProjectile(int entity);
ProjectileComponent *tryGetProjectile(int entity);

WizardBehaviorComponent &addWizardBehavior(int entity);
WizardBehaviorComponent &getWizardBehavior(int entity);
WizardBehaviorComponent *tryGetWizardBehavior(int entity);

AttachmentAnimationComponent &addAttachmentAnimationComponent(int entity);
AttachmentAnimationComponent &getAttachmentAnimationComponent(int entity);
AttachmentAnimationComponent *tryGetAttachmentAnimationComponent(int entity);

SunLightComponent &addSunLight(int entity);
SunLightComponent &getSunLight(int entity);
SunLightComponent *tryGetSunLight(int entity);

PointLightComponent &addPointLight(int entity);
PointLightComponent &getPointLight(int entity);
PointLightComponent *tryGetPointLight(int entity);

OgreBehaviorComponent &addOgreBehaviorComponent(int entity);
OgreBehaviorComponent &getOgreBehaviorComponent(int entity);
OgreBehaviorComponent *tryGetOgreBehaviorComponent(int entity);

GravityComponent &addGravityComponent(int entity);
GravityComponent &getGravityComponent(int entity);
GravityComponent *tryGetGravityComponent(int entity);

ParticleEmitterComponent &addParticleEmitterComponent(int entity);
ParticleEmitterComponent &getParticleEmitterComponent(int entity);
ParticleEmitterComponent *tryGetParticleEmitterComponent(int entity);

void destroyEntity(int entity);
void processDestroyQueue(Renderer::Mesh::VMeshManager &vMeshManager, uint64_t frameNumber);

struct BasicGameObject {
  int entity = -1;
};

BasicGameObject createBasicGameObject(std::string label, const Blender::V2::BlenderModel &model, Transform transform,
                                      Renderer::Shaders::UniformBank::Data &uniformsBank, Renderer::Mesh::VMeshManager &vMeshManager,
                                      vk::raii::CommandPool &commandPool, Renderer::VDevice &vDevice, uint32_t textureIndex = -1);

BasicGameObject createAnimatedGameObject(std::string label, const Blender::V2::BlenderModel &model, Transform transform,
                                         Renderer::Shaders::UniformBank::Data &uniformsBank, Renderer::Mesh::VMeshManager &vMeshManager,
                                         vk::raii::CommandPool &commandPool, Renderer::VDevice &vDevice, uint32_t textureIndex = -1);
