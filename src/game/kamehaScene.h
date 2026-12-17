#pragma once

#include "engine/blender/v2/importer.h"
#include "engine/renderer/images/vTexture.h"
#include "engine/renderer/shaders/shaders.h"
#include "engine/renderer/vRenderer.h"
#include "gameplay/configs.h"
#include "glm/ext/quaternion_trigonometric.hpp"
#include "glm/fwd.hpp"
#include "systems/animationSystem.h"
#include "systems/finiteStateMachine.h"
#include "systems/resourceManagementSystem.h"
#include "utils/generators.h"
#include "utils/math.h"
#include "utils/time.h"
#include "utils/types.h"
#include "utils/v2/animations.h"
#include "utils/v2/materials.h"
#include <cstdint>
#include <stdexcept>

namespace Game {

inline Renderer::Images::VTexture *particleTexture;

inline Renderer::Images::VTexture *guyDiffuse;
inline BasicGameObject guyGameObject;

inline BasicGameObject kamehaBallGameObject;
inline Renderer::Materials::VMaterial *kamehaBallMaterial = nullptr;

inline int dustParticleEmitter = -1;

inline FSM::State startKameha{};
inline FSM::Transition toShootKameha{};
inline FSM::State shootKameha{};
inline FSM::Transition endKameha{};
inline FSM::State endShootKameha{};
inline FSM::Transition endKamehaSequence{};

inline FSM::Machine kamehaMachine{};

inline bool isKeyPressed = false;

inline size_t hand_lIndex = SIZE_MAX;
inline size_t hand_rIndex = SIZE_MAX;
inline glm::mat4 kamehaBallMatrix = glm::mat4(1.0f);

inline float kamehaPalmDistance = 0.08f;
inline glm::vec3 kamehaBallOffset = glm::vec3(0.0f);
inline float kamehaBallScale = 2.0f;
inline float kamehaBallVisibleDelay = 0.0f;

inline int ballFormingParticleEntity = -1;

inline BasicGameObject cylinderGO;
inline BasicGameObject outerCylinderGO;
inline Renderer::Images::VTexture *cylinderTex = nullptr;
inline Renderer::Images::VTexture *outerCylinderTex = nullptr;
inline Renderer::Materials::VMaterial *cylinderMaterial = nullptr;
inline Renderer::Materials::VMaterial *outerCylinderMaterial = nullptr;

inline constexpr float kInnerConeMouthRadius = 1.0;
inline constexpr float kOuterConeMouthRadius = 1.0;

inline float kamehaInnerConeRatio = 1.0f;
inline float kamehaOuterConeRatio = 1.1f;

inline glm::mat4 computeBoneModelMatrix(const AnimationComponent &animation, size_t boneIndex, Renderer::VRenderer &renderer) {
  const BonePose &pose = animation.localPose[boneIndex];
  glm::mat4 boneModel = transformToModel(pose.location, pose.rotation, pose.scale);

  auto &guyRenderable = getRenderable(guyGameObject.entity);
  auto &guyMesh = renderer.renderGraph.vMeshManager.getAnimatedMesh(guyRenderable.animatedMeshV2);

  int parent = guyMesh.boneParents[boneIndex];

  while (parent >= 0) {
    const BonePose &parentPose = animation.localPose[parent];
    boneModel = transformToModel(parentPose.location, parentPose.rotation, parentPose.scale) * boneModel;
    parent = guyMesh.boneParents[parent];
  }

  return boneModel;
}

inline void trackHandBoneTransform(Renderer::VRenderer &renderer) {
  const AnimationComponent &animation = getAnimation(guyGameObject.entity);
  const size_t poseCount = animation.localPose.size();

  if (hand_lIndex >= poseCount || hand_rIndex >= poseCount) {
    return;
  }

  const glm::mat4 leftHand = computeBoneModelMatrix(animation, hand_lIndex, renderer);
  const glm::mat4 rightHand = computeBoneModelMatrix(animation, hand_rIndex, renderer);

  const glm::vec4 palmPointInBone(0.0f, kamehaPalmDistance, 0.0f, 1.0f);

  const glm::vec3 leftPalm = glm::vec3(leftHand * palmPointInBone);
  const glm::vec3 rightPalm = glm::vec3(rightHand * palmPointInBone);

  const glm::vec3 midpoint = glm::mix(leftPalm, rightPalm, 0.5f) + kamehaBallOffset;

  glm::mat4 ballInGuySpace = glm::translate(glm::mat4(1.0f), midpoint);
  ballInGuySpace = glm::scale(ballInGuySpace, glm::vec3(kamehaBallScale));

  kamehaBallMatrix = getTransform(guyGameObject.entity).model * ballInGuySpace;
}

inline void init(Renderer::VRenderer &renderer, Renderer::Shaders::UniformBank::Data &uniformsBank) {
  Blender::V2::BlenderModel guyModel = loadAnimatedModel("assets/guy_v2.3d");

  for (size_t i = 0; i < guyModel.bones.size(); i++) {
    if (guyModel.bones[i].name == "hand_l") {
      hand_lIndex = i;
    } else if (guyModel.bones[i].name == "hand_r") {
      hand_rIndex = i;
    }
  }

  if (hand_lIndex == SIZE_MAX || hand_rIndex == SIZE_MAX) {
    throw std::runtime_error("guy_v2.3d: hand_l or hand_r bone not found");
  }

  guyDiffuse = renderer.renderGraph.vTextureManager.createTexture(guyModel.texturePath.string(), renderer.vDevice, renderer.renderGraph.commandPool,
                                                                  renderer.vDevice.graphicsQueue);

  Transform guyTransform;
  guyTransform.position = glm::vec3{0.0f, 0.0f, 3.0f};
  guyTransform.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
  guyTransform.scale = glm::vec3(1.0f);

  guyGameObject = createAnimatedGameObject("guyGameObject", guyModel, guyTransform, uniformsBank, renderer.renderGraph.vMeshManager,
                                           renderer.renderGraph.commandPool, renderer.vDevice, guyDiffuse->index);

  auto dustBlenderModel = Blender::V2::loadModel("assets/kkh_dust_particle_v2.3d");

  size_t particleMesh = renderer.renderGraph.vMeshManager.acquireMesh("particleMesh", dustBlenderModel.vertices, dustBlenderModel.indices,
                                                                      renderer.renderGraph.commandPool, renderer.vDevice);

  particleTexture = renderer.renderGraph.vTextureManager.createTexture(dustBlenderModel.texturePath.string(), renderer.vDevice,
                                                                       renderer.renderGraph.commandPool, renderer.vDevice.graphicsQueue);

  Transform dustParticleTransform;
  dustParticleTransform.position = glm::vec3{0.0f, 0.0f, 0.2f};
  dustParticleTransform.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
  dustParticleTransform.scale = glm::vec3(1.0f);

  dustParticleEmitter = createEntity();
  ParticleEmitterComponent &particleEmitter = addParticleEmitterComponent(dustParticleEmitter);
  particleEmitter.particleMesh = particleMesh;
  particleEmitter.textureIndex = particleTexture->index;
  Gameplay::Configs::setDustParticleEmitter(particleEmitter);
  particleEmitter.visible = false;
  particleEmitter.particleOverTime.colorFrom = glm::vec4{0.5f, 0.0f, 1.0f, 1.0f};
  particleEmitter.particleOverTime.colorTo = glm::vec4{0.0f, 0.0f, 0.8f, 1.0f};

  TransformComponent &peTc = addTransform(dustParticleEmitter);
  peTc.model = transformToModel(dustParticleTransform.position, dustParticleTransform.rotation, dustParticleTransform.scale);

  Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, peTc.modelIndex, peTc.model);

  auto &animation = getAnimation(guyGameObject.entity);
  auto &renderable = getRenderable(guyGameObject.entity);

  startKameha.onEnter = [&]() {
    auto &pe = getParticleEmitterComponent(dustParticleEmitter);
    transitionToAnimation(animation, renderable, Animations::Guy::kameha_start);
    pe.visible = true;
    pe.time = 0;
    kamehaBallScale = 0.2f;
    kamehaBallVisibleDelay = 0.0f;

    auto &kamehaBallRenderable = getRenderable(kamehaBallGameObject.entity);
    kamehaBallMaterial->data.baseColor.w = 0.0f;
    kamehaBallRenderable.visible = false;

    auto &ballFormingPe = getParticleEmitterComponent(ballFormingParticleEntity);
    ballFormingPe.visible = true;
    ballFormingPe.time = 0.0f;

    auto &cylinderRenderable = getRenderable(cylinderGO.entity);
    cylinderRenderable.visible = false;
    cylinderRenderable.uvScroll.time = 0;

    auto &outerCylinderRenderable = getRenderable(outerCylinderGO.entity);
    outerCylinderRenderable.visible = false;
    outerCylinderRenderable.uvScroll.time = 0;
  };

  startKameha.onUpdate = [&]() {
    kamehaBallScale += 0.1f * timeState.deltaTime;
    kamehaBallVisibleDelay += timeState.deltaTime;

    if (kamehaBallVisibleDelay >= 0.2f) {
      constexpr float kFadeInPerSecond = 1.0f;

      auto &kamehaBallRenderable = getRenderable(kamehaBallGameObject.entity);
      float &alpha = kamehaBallMaterial->data.baseColor.w;

      alpha += kFadeInPerSecond * timeState.deltaTime;

      if (alpha >= 0.05) {
        kamehaBallRenderable.visible = true;
      }

      if (alpha > 0.7f) {
        auto &ballFormingPe = getParticleEmitterComponent(ballFormingParticleEntity);
        ballFormingPe.loop = false;
        alpha = 0.7f;
      }
    }
  };

  toShootKameha.conditions = [&]() {
    auto &pe = getParticleEmitterComponent(dustParticleEmitter);
    auto &ballFormingPe = getParticleEmitterComponent(ballFormingParticleEntity);
    return (hasTransitionAnimationEnded(guyGameObject.entity) && pe.visible == false && ballFormingPe.visible == false);
  };
  toShootKameha.to = &shootKameha;

  startKameha.transitions.push_back(toShootKameha);

  shootKameha.onEnter = [&]() { transitionToAnimation(animation, renderable, Animations::Guy::kameha_shoot); };

  endKameha.conditions = [&]() { return hasTransitionAnimationEnded(guyGameObject.entity); };
  endKameha.to = &endShootKameha;

  shootKameha.transitions.push_back(endKameha);

  endShootKameha.onUpdate = [&, meshManager = &renderer.renderGraph.vMeshManager]() {
    if (didActiveAnimationCrossFrame(guyGameObject.entity, Animations::Guy::kameha_shoot, 4.0f, *meshManager)) {
      auto &cylinderRenderable = getRenderable(cylinderGO.entity);
      cylinderRenderable.visible = true;

      auto &outerCylinderRenderable = getRenderable(outerCylinderGO.entity);
      outerCylinderRenderable.visible = true;
    }
  };

  endKamehaSequence.conditions = [&]() {
    auto &ballRenderable = getRenderable(kamehaBallGameObject.entity);
    auto &cylinderRenderable = getRenderable(cylinderGO.entity);

    return ballRenderable.visible == false && cylinderRenderable.visible == true;
  };

  endShootKameha.transitions.push_back(endKamehaSequence);

  Blender::V2::BlenderModel kamehaBallModel = Blender::V2::loadModel("assets/Sphere_v2.3d");

  Transform kamehaBallTransform = modelToTransform(kamehaBallMatrix);

  kamehaBallGameObject = createBasicGameObject("kamehaBallGameObject", kamehaBallModel, kamehaBallTransform, uniformsBank, renderer.renderGraph.vMeshManager,
                                               renderer.renderGraph.commandPool, renderer.vDevice);

  kamehaBallMaterial = renderer.renderGraph.vMaterialManager.createMaterial(Renderer::Materials::Metals::Titanium);
  kamehaBallMaterial->data.baseColor = glm::vec4{0.0f, 0.0f, 1.0f, 0.0f};

  auto &kamehaBallRenderable = getRenderable(kamehaBallGameObject.entity);
  kamehaBallRenderable.materialIndex = kamehaBallMaterial->index;
  kamehaBallRenderable.visible = false;
  kamehaBallRenderable.unlit = true;

  ballFormingParticleEntity = createEntity();

  TransformComponent &ballFormingTransformComponent = addTransform(ballFormingParticleEntity);
  ballFormingTransformComponent.model = kamehaBallMatrix;

  ParticleEmitterComponent &ballFormingParticleEmitter = addParticleEmitterComponent(ballFormingParticleEntity);
  ballFormingParticleEmitter.shape = ParticleEmitterShape::Sphere;
  ballFormingParticleEmitter.visible = false;
  ballFormingParticleEmitter.loop = true;
  ballFormingParticleEmitter.duration = 2.0f;
  ballFormingParticleEmitter.burst = ParticleBurst{
      .rate = 0.2f,
      .count = 2,
  };
  ballFormingParticleEmitter.particleOverTime.maxAge = 2.0f;
  ballFormingParticleEmitter.particleOverTime.maxScale = 0.2f;
  ballFormingParticleEmitter.particleOverTime.minScale = 0.01f;
  ballFormingParticleEmitter.clip = true;
  ballFormingParticleEmitter.particleOverTime.colorFrom = glm::vec4{0.5f, 0.0f, 1.0f, 1.0f};
  ballFormingParticleEmitter.particleOverTime.colorTo = glm::vec4{0.0f, 0.0f, 0.8f, 1.0f};

  ballFormingParticleEmitter.particleMesh =
      renderer.renderGraph.vMeshManager.acquireQuadMesh("ballFormingMesh", renderer.renderGraph.commandPool, renderer.vDevice);

  auto cylinderModel = Blender::V2::loadModel("assets/cylinder_v2.3d");
  cylinderTex = renderer.renderGraph.vTextureManager.createTexture(cylinderModel.texturePath.string(), renderer.vDevice, renderer.renderGraph.commandPool,
                                                                   renderer.vDevice.graphicsQueue);

  outerCylinderTex = renderer.renderGraph.vTextureManager.createTexture("assets/OUTER_CYLINDER_TEX.png", renderer.vDevice, renderer.renderGraph.commandPool,
                                                                        renderer.vDevice.graphicsQueue);

  cylinderGO = createBasicGameObject("cylinderGO", cylinderModel, Transform{}, uniformsBank, renderer.renderGraph.vMeshManager,
                                     renderer.renderGraph.commandPool, renderer.vDevice, cylinderTex->index);

  outerCylinderGO = createBasicGameObject("outerCylinderGO", cylinderModel, Transform{}, uniformsBank, renderer.renderGraph.vMeshManager,
                                          renderer.renderGraph.commandPool, renderer.vDevice, outerCylinderTex->index);

  cylinderMaterial = renderer.renderGraph.vMaterialManager.createMaterial(Renderer::Materials::Metals::Titanium);
  cylinderMaterial->data.baseColor = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f};

  outerCylinderMaterial = renderer.renderGraph.vMaterialManager.createMaterial(Renderer::Materials::Metals::Titanium);
  outerCylinderMaterial->data.baseColor = glm::vec4{0.0f, 0.0f, 0.8f, 0.8f};

  auto &cylinderRenderable = getRenderable(cylinderGO.entity);
  cylinderRenderable.materialIndex = cylinderMaterial->index;
  cylinderRenderable.visible = false;
  cylinderRenderable.alphaTested = true;
  cylinderRenderable.unlit = true;

  cylinderRenderable.uvScroll.enabled = true;
  cylinderRenderable.uvScroll.dir = glm::vec2(0.0f, -1.0f);
  cylinderRenderable.uvScroll.speed = 3.0f;

  auto &outerCylinderRenderable = getRenderable(outerCylinderGO.entity);
  outerCylinderRenderable.materialIndex = outerCylinderMaterial->index;
  outerCylinderRenderable.visible = false;
  outerCylinderRenderable.alphaTested = true;
  outerCylinderRenderable.unlit = true;

  outerCylinderRenderable.uvScroll.enabled = true;
  outerCylinderRenderable.uvScroll.dir = glm::vec2(0.0f, -1.0f);
  outerCylinderRenderable.uvScroll.speed = 1.0f;

  auto &outerCylinderTC = getTransform(outerCylinderGO.entity);
  Transform outerCylinderT = modelToTransform(outerCylinderTC.model);
  outerCylinderT.scale = glm::vec3(1.5f);
  outerCylinderTC.model = transformToModel(outerCylinderT.position, outerCylinderT.rotation, outerCylinderT.scale);
}

inline void update(Renderer::VRenderer &renderer, Renderer::Shaders::UniformBank::Data &uniformsBank) {
  if (glfwGetKey(renderer.window.handler, GLFW_KEY_RIGHT) == GLFW_PRESS) {
    if (!isKeyPressed) {
      isKeyPressed = true;
      kamehaMachine.currentState = &startKameha;
    }
  } else {
    isKeyPressed = false;
  }

  if (auto *tc = tryGetTransform(dustParticleEmitter)) {
    Transform t = modelToTransform(tc->model);

    rotateTransform(t, 1.0f, glm::vec3(0.0f, 0.0f, 1.0f), timeState.deltaTime);

    if (t.scale.x < 0.5f) {
      t.scale += 0.05f * timeState.deltaTime;
    }

    tc->model = transformToModel(t.position, t.rotation, t.scale);

    Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, tc->modelIndex, tc->model);

    kamehaMachine.run();
  }

  trackHandBoneTransform(renderer);

  TransformComponent &kamehaBallTc = getTransform(kamehaBallGameObject.entity);
  kamehaBallTc.model = kamehaBallMatrix;

  Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, kamehaBallTc.modelIndex, kamehaBallTc.model);

  TransformComponent &ballFormingTransformComponent = getTransform(ballFormingParticleEntity);
  Transform kamehaBallT = modelToTransform(kamehaBallMatrix);
  Transform ballFormingT{};
  ballFormingT.position = kamehaBallT.position;
  ballFormingT.rotation = kamehaBallT.rotation;
  ballFormingT.scale = glm::vec3(1.0f);
  ballFormingTransformComponent.model = transformToModel(ballFormingT.position, ballFormingT.rotation, ballFormingT.scale);

  Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, ballFormingTransformComponent.modelIndex, ballFormingTransformComponent.model);

  const float ballRadius = kamehaBallT.scale.x;

  auto coneScale = [&](float mouthRadius, float ratio) {
    const float radial = (ballRadius * ratio) / mouthRadius;
    return glm::vec3(radial);
  };

  TransformComponent &cylinderTC = getTransform(cylinderGO.entity);
  Transform cylinderT = modelToTransform(cylinderTC.model);
  cylinderT.position = kamehaBallT.position;
  cylinderT.scale = coneScale(kInnerConeMouthRadius, kamehaInnerConeRatio);

  TransformComponent &outerCylinderTC = getTransform(outerCylinderGO.entity);
  Transform outerCylinderT = modelToTransform(outerCylinderTC.model);
  outerCylinderT.position = kamehaBallT.position;
  outerCylinderT.scale = coneScale(kOuterConeMouthRadius, kamehaOuterConeRatio);

  auto &cylinderRenderable = getRenderable(cylinderGO.entity);
  auto &outerCylinderRenderable = getRenderable(outerCylinderGO.entity);

  if (cylinderRenderable.visible == true) {
    float angle = glm::radians(45.0f * timeState.deltaTime);
    glm::quat delta = glm::angleAxis(angle, glm::vec3(0.0f, 1.0f, 0.0f));

    cylinderT.rotation = glm::normalize(cylinderT.rotation * delta);
  }

  if (outerCylinderRenderable.visible == true) {
    float angle = glm::radians(30.0f * timeState.deltaTime);
    glm::quat delta = glm::angleAxis(angle, glm::vec3(0.0f, 1.0f, 0.0f));

    outerCylinderT.rotation = glm::normalize(outerCylinderT.rotation * delta);
  }

  cylinderTC.model = transformToModel(cylinderT.position, cylinderT.rotation, cylinderT.scale);

  outerCylinderTC.model = transformToModel(outerCylinderT.position, outerCylinderT.rotation, outerCylinderT.scale);

  Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, cylinderTC.modelIndex, cylinderTC.model);
  Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, outerCylinderTC.modelIndex, outerCylinderTC.model);

  cylinderRenderable.uvScroll.time += timeState.deltaTime;
  outerCylinderRenderable.uvScroll.time += timeState.deltaTime;
}
} // namespace Game
