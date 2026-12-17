#pragma once

#include "glm/fwd.hpp"
#include "renderGraph/renderGraph.h"
#include "renderNode/renderNodeUtils.h"
#include "shaders/banksManager.h"
#include "shaders/shaders.h"
#include "utils/types.h"
#include "vDevice.h"
#include "vInstance.h"
#include "vSwapChain.h"
#include "window.h"
#include <GLFW/glfw3.h>
#include <cstdint>
#include <functional>

#include "../../systems/resourceManagementSystem.h"
#include "../../utils/time.h"

namespace Renderer {

struct VRenderer {
  void run() {
    Shaders::bankManager.init();
    window.init("Spaceguy");

    initVulkan();
    mainLoop();
  }

  std::function<void()> onUpdate;
  std::function<void()> onInit;

  Renderer::VInstance vInstance;
  Renderer::Window window;
  Renderer::VDevice vDevice;
  Renderer::VSwapChain vSwapChain;
  Renderer::RenderGraph::RenderGraph renderGraph{};

  void initVulkan() {
    vInstance.create();
    window.createSurface(vInstance.handler);
    vDevice.pickAndCreate(vInstance.handler, window.surface);
    vSwapChain.create(vDevice.physicalDevice, window.surface, vDevice.device, window.handler);

    renderGraph.preInit(vDevice);

    if (onInit) {
      onInit();
    }

    renderGraph.init(vSwapChain, vDevice);

    updateTime();
  }

  void mainLoop() {

    auto &depthTestingGroups = renderGraph.depthTestNode.pipelineGroups;
    auto &mainNodeGroups = renderGraph.mainNode.pipelineGroups;

    window.update([&]() {
      updateTime();

      auto &uniformsBank = renderGraph.context.globalUniformBufferData.data;
      Renderer::Shaders::UniformBank::setFloat(uniformsBank, SG_DELTA_TIME_INDEX, timeState.deltaTime);

      if (onUpdate) {
        onUpdate();
      }

      renderGraph.depthTestNode.clearRenderCalls();
      renderGraph.mainNode.clearRenderCalls();
      renderGraph.particlesDrawNode.clearRenderCalls();
      renderGraph.particlesComputeNode.computeCalls.clear();

      for (Renderable &renderable : resources.renderables) {
        if (!renderable.visible) {
          continue;
        }

        if (renderable.renderKind == ObjectRenderKind::Static) {

          auto &mesh = renderGraph.vMeshManager.getMesh(renderable.meshV2);

          auto staticRenderCall = RenderNodeUtils::RenderCall{
              .vertexBuffer = mesh.vertexAllocations.buffer,
              .indexBuffer = mesh.indexAllocations.buffer,
              .indexCount = mesh.indexCount,
              .updatePushConstants = [this, &renderable]() {
                auto &pushConstantsBank = renderGraph.context.pushConstantBank;

                TransformComponent &tc = getTransform(renderable.entity);

                glm::vec4 scrollData;

                if (renderable.uvScroll.enabled) {
                  scrollData = glm::vec4(renderable.uvScroll.dir, renderable.uvScroll.speed, renderable.uvScroll.time);
                } else {
                  scrollData = glm::vec4(0.0f);
                }

                Renderer::Shaders::PushConstantsBank::setInt(pushConstantsBank, SG_PUSH_UNLIT, renderable.unlit ? 1 : 0);

                Renderer::Shaders::PushConstantsBank::setFloat4(pushConstantsBank, SG_PUSH_UV_SCROLL, scrollData);

                Renderer::Shaders::PushConstantsBank::setInt(pushConstantsBank, SG_PUSH_MODEL_INDEX, tc.modelIndex);

                Renderer::Shaders::PushConstantsBank::setUInt(pushConstantsBank, SG_PUSH_DIFF_TEX_INDEX,
                                                              renderable.textureIndex != -1 ? renderable.textureIndex : SG_MAX_TEXTURES - 1);

                Renderer::Shaders::PushConstantsBank::setInt(pushConstantsBank, SG_PUSH_SAMPLED_DEPTH_PASS_IMAGE_INDEX, renderGraph.sampledDepthTexture->index);

                Renderer::Shaders::PushConstantsBank::setUInt(pushConstantsBank, SG_PUSH_MATERIAL_INDEX, renderable.materialIndex);
              }};

          size_t mainGroup = renderable.alphaTested ? renderGraph.mainPipelines.alphaTestedPipeline : renderGraph.mainPipelines.staticPipeline;
          mainNodeGroups[mainGroup].renderCalls.emplace_back(staticRenderCall);
        }

        if (renderable.renderKind == ObjectRenderKind::Animated) {

          auto &animatedMesh = renderGraph.vMeshManager.getAnimatedMesh(renderable.animatedMeshV2);

          auto animatedRenderCall = RenderNodeUtils::RenderCall{
              .vertexBuffer = animatedMesh.mesh.vertexAllocations.buffer,
              .indexBuffer = animatedMesh.mesh.indexAllocations.buffer,
              .indexCount = animatedMesh.mesh.indexCount,
              .updatePushConstants = [&]() {
                auto &pushConstantsBank = renderGraph.context.pushConstantBank;

                auto &animation = getAnimation(renderable.entity);

                glm::vec4 scrollData;

                if (renderable.uvScroll.enabled) {
                  scrollData = glm::vec4(renderable.uvScroll.dir, renderable.uvScroll.speed, renderable.uvScroll.time);
                } else {
                  scrollData = glm::vec4(0.0f);
                }

                Renderer::Shaders::PushConstantsBank::setInt(pushConstantsBank, SG_PUSH_UNLIT, renderable.unlit ? 1 : 0);

                Renderer::Shaders::PushConstantsBank::setFloat4(pushConstantsBank, SG_PUSH_UV_SCROLL, scrollData);

                Renderer::Shaders::PushConstantsBank::setUInt(pushConstantsBank, SG_PUSH_BONE_BASE_INDEX, animation.bonePaletteBase);

                TransformComponent &tc = getTransform(renderable.entity);

                Renderer::Shaders::PushConstantsBank::setInt(pushConstantsBank, SG_PUSH_MODEL_INDEX, tc.modelIndex);

                Renderer::Shaders::PushConstantsBank::setUInt(pushConstantsBank, SG_PUSH_DIFF_TEX_INDEX,
                                                              renderable.textureIndex != -1 ? renderable.textureIndex : SG_MAX_TEXTURES - 1);

                Renderer::Shaders::PushConstantsBank::setInt(pushConstantsBank, SG_PUSH_SAMPLED_DEPTH_PASS_IMAGE_INDEX, renderGraph.sampledDepthTexture->index);

                Renderer::Shaders::PushConstantsBank::setUInt(pushConstantsBank, SG_PUSH_MATERIAL_INDEX, renderable.materialIndex);
              }};

          depthTestingGroups[renderGraph.depthTestPipelines.animatedPipeline].renderCalls.emplace_back(animatedRenderCall);
          mainNodeGroups[renderGraph.mainPipelines.animatedPipeline].renderCalls.emplace_back(animatedRenderCall);
        }
      }

      for (auto &emitter : resources.particleEmitters) {
        if (emitter.visible) {

          auto &mesh = renderGraph.vMeshManager.getMesh(emitter.particleMesh);

          renderGraph.particlesComputeNode.computeCalls.push_back(Renderer::RenderNodeUtils::ComputeCall{
              .updatePushConstants =
                  [&] {
                    auto &pushConstantsBank = renderGraph.context.pushConstantBank;
                    Renderer::Shaders::PushConstantsBank::setUInt(pushConstantsBank, SG_PUSH_PARTICLE_EMITTER_RANGE_FROM_INDEX, emitter.range.from);
                    Renderer::Shaders::PushConstantsBank::setUInt(pushConstantsBank, SG_PUSH_PARTICLE_EMITTER_RANGE_COUNT_INDEX,
                                                                  static_cast<uint32_t>(emitter.range.to - emitter.range.from));

                    Renderer::Shaders::PushConstantsBank::setFloat(pushConstantsBank, SG_PUSH_EMITTER_MIN_SCALE, emitter.particleOverTime.minScale);
                    Renderer::Shaders::PushConstantsBank::setFloat(pushConstantsBank, SG_PUSH_EMITTER_MAX_SCALE, emitter.particleOverTime.maxScale);
                    Renderer::Shaders::PushConstantsBank::setFloat(pushConstantsBank, SG_PUSH_EMITTER_MIN_OPACITY, emitter.particleOverTime.minOpacity);
                    Renderer::Shaders::PushConstantsBank::setFloat(pushConstantsBank, SG_PUSH_EMITTER_MAX_OPACITY, emitter.particleOverTime.maxOpacity);
                    Renderer::Shaders::PushConstantsBank::setFloat(pushConstantsBank, SG_PUSH_EMITTER_FADE_IN, emitter.particleOverTime.fadeIn);
                    Renderer::Shaders::PushConstantsBank::setFloat(pushConstantsBank, SG_PUSH_EMITTER_FADE_OUT, emitter.particleOverTime.fadeOut);
                  },
              .count = static_cast<uint32_t>(emitter.range.to - emitter.range.from)});

          renderGraph.particlesDrawNode.pipelineGroups[0].renderCalls.push_back(Renderer::RenderNodeUtils::RenderCall{
              .vertexBuffer = mesh.vertexAllocations.buffer,
              .indexBuffer = mesh.indexAllocations.buffer,
              .indexCount = mesh.indexCount,
              .instanceCount = emitter.maxParticles(),
              .updatePushConstants = [&]() {
                auto &pushConstantsBank = renderGraph.context.pushConstantBank;

                TransformComponent &tc = getTransform(emitter.entity);
                Transform t = modelToTransform(tc.model);

                Renderer::Shaders::PushConstantsBank::setInt(pushConstantsBank, SG_PUSH_MODEL_INDEX, tc.modelIndex);
                Renderer::Shaders::PushConstantsBank::setInt(pushConstantsBank, SG_PUSH_PARTICLE_EMITTER_CLIP, emitter.clip ? 1 : 0);
                Shaders::PushConstantsBank::setInt(pushConstantsBank, SG_PUSH_PARTICLE_EMITTER_RANGE_FROM_INDEX, emitter.range.from);
                Renderer::Shaders::PushConstantsBank::setFloat4(pushConstantsBank, SG_PUSH_EMITTER_COLOR_FROM, emitter.particleOverTime.colorFrom);
                Renderer::Shaders::PushConstantsBank::setFloat4(pushConstantsBank, SG_PUSH_EMITTER_COLOR_TO, emitter.particleOverTime.colorTo);

                Renderer::Shaders::PushConstantsBank::setUInt(pushConstantsBank, SG_PUSH_DIFF_TEX_INDEX,
                                                              emitter.textureIndex != -1 ? emitter.textureIndex : SG_MAX_TEXTURES - 1);
              }});
        }
      }

      if (!renderGraph.prepareNodes(vDevice.device, vSwapChain)) {
        recreateSwapChain();
        return;
      }

      if (renderGraph.submit(vDevice.graphicsQueue, vSwapChain)) {
        recreateSwapChain();
      }
    });

    vDevice.device.waitIdle();
  }

  void recreateSwapChain() {
    int width = 0, height = 0;
    glfwGetFramebufferSize(window.handler, &width, &height);

    // Wait for the window to not be minimized
    while ((width == 0 || height == 0) && !glfwWindowShouldClose(window.handler)) {
      glfwWaitEvents();
      glfwGetFramebufferSize(window.handler, &width, &height);
    }

    if (glfwWindowShouldClose(window.handler)) {
      return;
    }

    vDevice.device.waitIdle();

    vSwapChain.recreate(vDevice.physicalDevice, window.surface, vDevice.device, window.handler);
    renderGraph.recreateSizeDependentResources(vSwapChain, vDevice);
  }
};
} // namespace Renderer
