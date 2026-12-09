#pragma once

#include "engine/blender/v2/importer.h"
#include "engine/input/orbitCamera.h"
#include "engine/renderer/images/vTexture.h"
#include "engine/renderer/vRenderer.h"
#include "utils/math.h"
#include "utils/types.h"

#include <GLFW/glfw3.h>

namespace Gameplay {
struct World {
  Input::Camera::OrbitCamera camera;
  Blender::V2::WorldData worldData;
  ViewProjMatrices sun;
  Renderer::Types::Mesh floorMesh;
  Renderer::Images::VTexture *floorDiffuse;
  glm::vec3 sunColorIntensity = glm::vec3{1.0f, 1.0f, 1.0f};
  glm::vec3 sunPosition = glm::vec3(10.7f, -24.6f, 17.0f);
};

void initWorld(World &world, GLFWwindow *windowHandler, Renderer::VRenderer &renderer, Renderer::Shaders::UniformBank::Data &uniformsBank);
} // namespace Gameplay
