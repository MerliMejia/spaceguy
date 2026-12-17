
#include "engine/input/orbitCamera.h"
#include "engine/renderer/vRenderer.h"
#include "game/kamehaScene.h"
#include "gameplay/world.h"
#include "systems/animationSystem.h"
#include "systems/particlesSystem.h"
#include "systems/resourceManagementSystem.h"
#include <GLFW/glfw3.h>
#include <cstdlib>
#include <glm/ext/matrix_clip_space.hpp> // orthoRH_ZO
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp> // lookAt
#include <iostream>

Renderer::VRenderer renderer;

Gameplay::World world;

int main() {
  try {
    renderer.onInit = [&]() {
      auto &uniformsBank = renderer.renderGraph.context.globalUniformBufferData.data;
      auto &pushConstantsBank = renderer.renderGraph.context.pushConstantBank;

      Gameplay::initWorld(world, renderer.window.handler, renderer, uniformsBank);
      Game::init(renderer, uniformsBank);

      world.camera.update(renderer.vSwapChain.swapChainExtent.width, renderer.vSwapChain.swapChainExtent.height, uniformsBank, renderer.window.handler);

      initParticlesSystem();
    };

    renderer.onUpdate = [&]() {
      auto &uniformsBank = renderer.renderGraph.context.globalUniformBufferData.data;
      auto &pushConstantsBank = renderer.renderGraph.context.pushConstantBank;

      world.camera.update(renderer.vSwapChain.swapChainExtent.width, renderer.vSwapChain.swapChainExtent.height, uniformsBank, renderer.window.handler);

      updateParticlesSystem(renderer.renderGraph);
      updateAnimations(renderer.renderGraph.context.bonePaletteData, renderer.renderGraph.vMeshManager);

      Game::update(renderer, uniformsBank);

      processDestroyQueue(renderer.renderGraph.vMeshManager, renderer.renderGraph.frameNumber);
    };

    renderer.run();
  } catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
