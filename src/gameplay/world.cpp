#include "world.h"
#include "engine/blender/v2/importer.h"
#include "glm/fwd.hpp"
#include "glm/trigonometric.hpp"
#include "systems/resourceManagementSystem.h"

namespace Gameplay {

inline Renderer::Types::Mesh sphereMesh;

void initWorld(World &world, GLFWwindow *windowHandler, Renderer::VRenderer &renderer, Renderer::Shaders::UniformBank::Data &uniformsBank) {
  world.worldData = Blender::V2::loadWorldData();

  // Camera
  world.camera.position = world.worldData.camera.transform.position;
  world.camera.direction = world.worldData.camera.direction;
  world.camera.fovY = world.worldData.camera.fovY;
  world.camera.clipStart = world.worldData.camera.clipStart;
  world.camera.clipEnd = world.worldData.camera.clipEnd;

  world.camera.init(windowHandler);

  // Sun
  world.sun = computeSunMatrices(world.sunPosition, glm::vec3{0.0f, 0.0f, 3.5f}, // sphere center
                                 29.0f,                                          // R
                                 5.0f);                                          // margin

  Renderer::Shaders::UniformBank::setFloat3(uniformsBank, SG_SUN_POS_INDEX, world.sunPosition);
  Renderer::Shaders::UniformBank::setFloat3(uniformsBank, SG_SUN_INTENSITY_INDEX, world.sunColorIntensity);
  Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, SG_SUN_VIEW_INDEX, world.sun.view);
  Renderer::Shaders::UniformBank::setFloat4x4(uniformsBank, SG_SUN_PROJ_INDEX, world.sun.proj);

  // Floor
  Blender::V2::BlenderModel floorModel = Blender::V2::loadModel("assets/floor_v2.3d");

  world.floorDiffuse = renderer.renderGraph.vTextureManager.createTexture(floorModel.texturePath.string(), renderer.vDevice, renderer.renderGraph.commandPool,
                                                                          renderer.vDevice.graphicsQueue);

  glm::quat floorOrientation{glm::radians(world.worldData.floor.rotation)};
  glm::mat4 floorModelMatrix = transformToModel(world.worldData.floor.position, floorOrientation, world.worldData.floor.scale);

  Transform tc = modelToTransform(floorModelMatrix);

  createBasicGameObject("floor", floorModel, tc, uniformsBank, renderer.renderGraph.vMeshManager, renderer.renderGraph.commandPool, renderer.vDevice,
                        world.floorDiffuse->index);
}
} // namespace Gameplay
