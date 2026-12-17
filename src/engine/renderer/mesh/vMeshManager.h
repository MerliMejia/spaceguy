#pragma once

#include "engine/blender/v2/importer.h"
#include "engine/renderer/renderNode/renderNodeUtils.h"
#include "utils/generators.h"
#include "utils/types.h"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>
namespace Renderer {

namespace Mesh {

// "no mesh".
inline constexpr size_t INVALID_MESH_HANDLE = std::numeric_limits<size_t>::max();

using MeshType = std::variant<Renderer::Types::Mesh, Renderer::Types::AnimatedMesh>;

struct MeshEntry {
  MeshType mesh;
  int usedCounter = 0;
  bool isDead = false;
  uint64_t deadFrameNumber = -1;
  std::string label;
};

struct MeshToBeDestroyed {
  size_t handle;
};

struct VMeshManager {

  template <Renderer::RenderNodeUtils::VertexType T>
  size_t acquireMesh(std::string label, const std::vector<T> vertices, const std::vector<uint32_t> indices, vk::raii::CommandPool &commandPool,
                     VDevice &vDevice) {

    AcquireResult result = acquireEntry(label);
    auto &mesh = prepareEntry<Renderer::Types::Mesh>(result, label);

    if (result.created) {
      try {
        Generators::generateMesh(mesh, vertices, indices, commandPool, vDevice);
      } catch (...) {
        discardNewEntry(result.handle);
        throw;
      }
    }

    return result.handle;
  }
  size_t acquireQuadMesh(std::string label, vk::raii::CommandPool &commandPool, VDevice &vDevice);
  size_t acquireAnimatedMesh(std::string label, const Blender::V2::BlenderModel &model, vk::raii::CommandPool &commandPool, VDevice &vDevice);
  void release(size_t handle, uint64_t frameNumber);

  bool isValid(size_t handle) const;

  Renderer::Types::Mesh &getMesh(size_t handle);
  const Renderer::Types::Mesh &getMesh(size_t handle) const;
  Renderer::Types::AnimatedMesh &getAnimatedMesh(size_t handle);
  const Renderer::Types::AnimatedMesh &getAnimatedMesh(size_t handle) const;

  std::vector<std::unique_ptr<MeshEntry>> entries;
  std::vector<MeshToBeDestroyed> toBeDestroyed;

private:
  struct AcquireResult {
    size_t handle;
    bool created;
  };

  AcquireResult acquireEntry(const std::string &label);

  template <typename MeshT> MeshT &prepareEntry(const AcquireResult &result, const std::string &label) {
    MeshEntry &entry = *entries[result.handle];

    if (result.created) {
      return entry.mesh.emplace<MeshT>();
    }

    if (!std::holds_alternative<MeshT>(entry.mesh)) {
      throw std::runtime_error("Mesh label '" + label + "' already exists with a different mesh type");
    }

    return std::get<MeshT>(entry.mesh);
  }

  void discardNewEntry(size_t handle);
};

} // namespace Mesh
} // namespace Renderer
