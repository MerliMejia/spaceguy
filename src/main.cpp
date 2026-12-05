
#include "behaviors/decisionTree.h"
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
#include "systems/particlesSystem.h"
#include "systems/resourceManagementSystem.h"
#include "utils/generators.h"
#include "utils/math.h"
#include "utils/time.h"
#include "utils/types.h"
#include "utils/v2/animations.h"
#include <GLFW/glfw3.h>
#include <cstddef>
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
BasicGameObject guyGameObject2;

// Testing...
int dustParticleEmitter1 = -1;
int dustParticleEmitter2 = -1;

DecisionTreeRunner kamehaRunner{};
DecisionNode shouldStartKameha{};
DecisionNode startKameha{};
DecisionNode shootKameha{};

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

      guyGameObject2 = createAnimatedGameObject(guyModel, guyMesh, guyModel.globalPositionOffset * 2, guy2Transform, uniformsBank,
                                                renderer.renderGraph.commandPool, renderer.vDevice, guyDiffuse->index);

      auto dustBlenderModel = Blender::V2::loadModel("assets/kkh_dust_particle_v2.3d");

      particleMesh =
          Renderer::Generators::generateMesh(dustBlenderModel.vertices, dustBlenderModel.indices, renderer.renderGraph.commandPool, renderer.vDevice);

      particleTexture = renderer.renderGraph.vTextureManager.createTexture(dustBlenderModel.texturePath.string(), renderer.vDevice,
                                                                           renderer.renderGraph.commandPool, renderer.vDevice.graphicsQueue);

      // Dust particle 1
      Transform dustParticleTransform1;
      dustParticleTransform1.position = glm::vec3{0.0f, 0.0f, 0.2f};
      dustParticleTransform1.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
      dustParticleTransform1.scale = glm::vec3(1.0f);

      dustParticleEmitter1 = createEntity();
      ParticleEmitterComponent &particleEmitter = addParticleEmitterComponent(dustParticleEmitter1);
      particleEmitter.particleMesh = &particleMesh;
      particleEmitter.textureIndex = particleTexture->index;
      Gameplay::Configs::setDustParticleEmitter(particleEmitter);

      TransformComponent &peTc = addTransform(dustParticleEmitter1);
      peTc.model = transformToModel(dustParticleTransform1.position, dustParticleTransform1.rotation, dustParticleTransform1.scale);

      Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, peTc.modelIndex, peTc.model);

      // Dust particle 2
      Transform dustParticleTransform2;
      dustParticleTransform2.position = glm::vec3{5.0f, 5.0f, 0.2f};
      dustParticleTransform2.rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
      dustParticleTransform2.scale = glm::vec3(1.0f);

      dustParticleEmitter2 = createEntity();
      ParticleEmitterComponent &particleEmitter2 = addParticleEmitterComponent(dustParticleEmitter2);
      particleEmitter2.particleMesh = &particleMesh;
      particleEmitter2.textureIndex = particleTexture->index;
      Gameplay::Configs::setDustParticleEmitter(particleEmitter2);

      TransformComponent &peTc2 = addTransform(dustParticleEmitter2);
      peTc2.model = transformToModel(dustParticleTransform2.position, dustParticleTransform2.rotation, dustParticleTransform2.scale);

      Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, peTc2.modelIndex, peTc2.model);

      initParticlesSystem();
      initAnimations(renderer.renderGraph.context.vertAnimSSBankData, renderer.renderGraph.context.vertAnimSBBankAllocations, renderer.vDevice,
                     renderer.renderGraph.commandPool);
    };

    bool isKeyPressed = false;
    bool kamehaStarted = false;

    kamehaRunner.reset(&shouldStartKameha);
    shouldStartKameha.conditions = [&]() { return kamehaStarted; };
    shouldStartKameha.yes = &startKameha;

    startKameha.execute = [&]() {
      auto &animation = getAnimation(guyGameObject.entity);
      auto &particleEmitter = getParticleEmitterComponent(dustParticleEmitter1);

      animation.activeAnimation = Animations::Guy::kameha_start;

      if (hasActiveAnimationEnded(guyGameObject.entity)) {
        animation.animationTimeSeconds = 0;
        return DecisionStatus::Done;
      }

      return DecisionStatus::Running;
    };

    startKameha.next = &shootKameha;

    shootKameha.execute = [&]() {
      auto &animation = getAnimation(guyGameObject.entity);

      animation.activeAnimation = Animations::Guy::kameha_shoot;

      if (hasActiveAnimationEnded(guyGameObject.entity)) {
        animation.animationTimeSeconds = 0;
        animation.activeAnimation = Animations::Guy::iddle;
        kamehaStarted = false;
        return DecisionStatus::Done;
      }

      return DecisionStatus::Running;
    };

    shootKameha.next = &shouldStartKameha;

    renderer.onUpdate = [&]() {
      auto &uniformsBank = renderer.renderGraph.context.globalUniformBufferData.data;
      auto &pushConstantsBank = renderer.renderGraph.context.pushConstantBank;
      auto &animation = getAnimation(guyGameObject.entity);

      if (glfwGetKey(renderer.window.handler, GLFW_KEY_RIGHT) == GLFW_PRESS) {
        if (!isKeyPressed) {
          if (!kamehaStarted) {
            kamehaStarted = true;
          }
          isKeyPressed = true;
        }
      } else {
        isKeyPressed = false;
      }

      if (auto *tc = tryGetTransform(dustParticleEmitter1)) {
        Transform t = modelToTransform(tc->model);

        rotateTransform(t, 1.0f, glm::vec3(0.0f, 0.0f, 1.0f), timeState.deltaTime);

        if (t.scale.x < 0.5f) {
          t.scale += 0.05f * timeState.deltaTime;
        }

        tc->model = transformToModel(t.position, t.rotation, t.scale);

        Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, tc->modelIndex, tc->model);
      }

      if (auto *tc2 = tryGetTransform(dustParticleEmitter2)) {
        Transform t = modelToTransform(tc2->model);

        rotateTransform(t, 1.0f, glm::vec3(0.0f, 0.0f, 1.0f), timeState.deltaTime);

        if (t.scale.x < 0.5f) {
          t.scale += 0.05f * timeState.deltaTime;
        }

        tc2->model = transformToModel(t.position, t.rotation, t.scale);

        Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, tc2->modelIndex, tc2->model);
      }

      world.camera.update(renderer.vSwapChain.swapChainExtent.width, renderer.vSwapChain.swapChainExtent.height, uniformsBank, renderer.window.handler);

      kamehaRunner.tick();
      updateParticlesSystem(renderer.renderGraph);
      updateAnimations();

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
