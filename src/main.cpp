
#include "engine/blender/v2/importer.h"
#include "engine/input/orbitCamera.h"
#include "engine/renderer/images/vTexture.h"
#include "engine/renderer/shaders/shaders.h"
#include "engine/renderer/vRenderer.h"
#include "gameplay/configs.h"
#include "gameplay/world.h"
#include "glm/ext/vector_float3.hpp"
#include "glm/fwd.hpp"
#include "systems/animationSystem.h"
#include "systems/finiteStateMachine.h"
#include "systems/particlesSystem.h"
#include "systems/resourceManagementSystem.h"
#include "utils/generators.h"
#include "utils/math.h"
#include "utils/time.h"
#include "utils/types.h"
#include "utils/v2/animations.h"
#include <GLFW/glfw3.h>
#include <cstdlib>
#include <glm/ext/matrix_clip_space.hpp> // orthoRH_ZO
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp> // lookAt
#include <iostream>

Renderer::VRenderer renderer;

Gameplay::World world;

Renderer::Types::Mesh particleMesh;
Renderer::Images::VTexture *particleTexture;

Renderer::Types::AnimatedMesh guyMesh;
Renderer::Images::VTexture *guyDiffuse;
BasicGameObject guyGameObject;

// Testing...
int dustParticleEmitter = -1;

FSM::State startKameha{};
FSM::Transition toShootKameha{};
FSM::State shootKameha{};
FSM::Transition endKameha{};

FSM::Machine kamehaMachine{};

int main() {
  try {
    renderer.onInit = [&]() {
      auto &uniformsBank = renderer.renderGraph.context.globalUniformBufferData.data;
      auto &pushConstantsBank = renderer.renderGraph.context.pushConstantBank;

      Gameplay::initWorld(world, renderer.window.handler, renderer, uniformsBank);

      world.camera.update(renderer.vSwapChain.swapChainExtent.width, renderer.vSwapChain.swapChainExtent.height, uniformsBank, renderer.window.handler);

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

      guyGameObject = createAnimatedGameObject(guyModel, guyMesh, guyModel.globalPositionOffset, guyTransform, uniformsBank, renderer.renderGraph.commandPool,
                                               renderer.vDevice, guyDiffuse->index);

      auto dustBlenderModel = Blender::V2::loadModel("assets/kkh_dust_particle_v2.3d");

      particleMesh =
          Renderer::Generators::generateMesh(dustBlenderModel.vertices, dustBlenderModel.indices, renderer.renderGraph.commandPool, renderer.vDevice);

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

      initParticlesSystem();
      initAnimations(renderer.renderGraph.context.vertAnimSSBankData, renderer.renderGraph.context.vertAnimSBBankAllocations, renderer.vDevice,
                     renderer.renderGraph.commandPool);
    };

    bool isKeyPressed = false;

    renderer.onUpdate = [&]() {
      auto &uniformsBank = renderer.renderGraph.context.globalUniformBufferData.data;
      auto &pushConstantsBank = renderer.renderGraph.context.pushConstantBank;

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
      }

      world.camera.update(renderer.vSwapChain.swapChainExtent.width, renderer.vSwapChain.swapChainExtent.height, uniformsBank, renderer.window.handler);

      updateParticlesSystem(renderer.renderGraph);
      updateAnimations();

      kamehaMachine.run();

      renderer.vDevice.device.waitIdle();
      processDestroyQueue();
    };

    renderer.run();
  } catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
