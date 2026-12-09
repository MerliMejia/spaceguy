#pragma once

#include "engine/renderer/images/vTexture.h"
#include "engine/renderer/vRenderer.h"
#include "gameplay/configs.h"
#include "systems/animationSystem.h"
#include "systems/finiteStateMachine.h"
#include "systems/resourceManagementSystem.h"
#include "utils/generators.h"
#include "utils/types.h"
#include "utils/v2/animations.h"
namespace Game {

inline Renderer::Types::Mesh particleMesh;
inline Renderer::Images::VTexture *particleTexture;

inline Renderer::Types::AnimatedMesh guyMesh;
inline Renderer::Images::VTexture *guyDiffuse;
inline BasicGameObject guyGameObject;

// Testing...
inline int dustParticleEmitter = -1;

inline FSM::State startKameha{};
inline FSM::Transition toShootKameha{};
inline FSM::State shootKameha{};
inline FSM::Transition endKameha{};

inline FSM::Machine kamehaMachine{};

inline bool isKeyPressed = false;

inline void init(Renderer::VRenderer &renderer, Renderer::Shaders::UniformBank::Data &uniformsBank) {
  Blender::V2::BlenderModel guyModel = loadAnimatedModel("assets/guy_v2.3d");

  guyDiffuse = renderer.renderGraph.vTextureManager.createTexture(guyModel.texturePath.string(), renderer.vDevice, renderer.renderGraph.commandPool,
                                                                  renderer.vDevice.graphicsQueue);

  Transform guyTransform;
  guyTransform.position = glm::vec3{0.0f, 0.0f, 3.0f};
  guyTransform.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
  guyTransform.scale = glm::vec3(1.0f);

  Transform guy2Transform;
  guy2Transform.position = glm::vec3{5.0f, 5.0f, 3.0f};
  guy2Transform.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
  guy2Transform.scale = glm::vec3(1.0f);

  guyGameObject =
      createAnimatedGameObject(guyModel, guyMesh, guyTransform, uniformsBank, renderer.renderGraph.commandPool, renderer.vDevice, guyDiffuse->index);

  auto dustBlenderModel = Blender::V2::loadModel("assets/kkh_dust_particle_v2.3d");

  particleMesh = Renderer::Generators::generateMesh(dustBlenderModel.vertices, dustBlenderModel.indices, renderer.renderGraph.commandPool, renderer.vDevice);

  particleTexture = renderer.renderGraph.vTextureManager.createTexture(dustBlenderModel.texturePath.string(), renderer.vDevice,
                                                                       renderer.renderGraph.commandPool, renderer.vDevice.graphicsQueue);

  Transform dustParticleTransform;
  dustParticleTransform.position = glm::vec3{0.0f, 0.0f, 0.2f};
  dustParticleTransform.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
  dustParticleTransform.scale = glm::vec3(1.0f);

  dustParticleEmitter = createEntity();
  ParticleEmitterComponent &particleEmitter = addParticleEmitterComponent(dustParticleEmitter);
  particleEmitter.particleMesh = &particleMesh;
  particleEmitter.textureIndex = particleTexture->index;
  Gameplay::Configs::setDustParticleEmitter(particleEmitter);
  particleEmitter.visible = false;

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
  };

  toShootKameha.conditions = [&]() {
    auto &pe = getParticleEmitterComponent(dustParticleEmitter);
    return (hasTransitionAnimationEnded(guyGameObject.entity) && pe.visible == false);
  };
  toShootKameha.to = &shootKameha;

  startKameha.transitions.push_back(toShootKameha);

  shootKameha.onEnter = [&]() { transitionToAnimation(animation, renderable, Animations::Guy::kameha_shoot); };

  endKameha.conditions = [&]() { return hasTransitionAnimationEnded(guyGameObject.entity); };

  shootKameha.transitions.push_back(endKameha);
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
}
} // namespace Game
