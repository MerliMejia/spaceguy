#include "vMeshManager.h"
#include <algorithm>
#include <cassert>
#include <memory>
#include <utility>

Renderer::Mesh::VMeshManager::AcquireResult Renderer::Mesh::VMeshManager::acquireEntry(const std::string &label) {

  auto it = std::ranges::find_if(entries, [&](const std::unique_ptr<Renderer::Mesh::MeshEntry> &ptr) { return ptr && ptr->label == label; });

  bool found = it != entries.end();

  // Doesn't exists
  if (!found) {
    auto entryPtr = std::make_unique<Renderer::Mesh::MeshEntry>();
    entryPtr->usedCounter = 1;
    entryPtr->label = label;
    entries.push_back(std::move(entryPtr));

    return AcquireResult{.handle = entries.size() - 1, .created = true};
  }

  size_t handle = it - entries.begin();

  // Exists and is alive
  if (!(*it)->isDead) {
    (*it)->usedCounter++;

    return AcquireResult{.handle = handle, .created = false};
  }

  // Exists but is dead
  auto itDead = std::ranges::find_if(toBeDestroyed, [&](const Renderer::Mesh::MeshToBeDestroyed &reff) { return reff.handle == handle; });

  assert(itDead != toBeDestroyed.end() && "dead mesh entry missing from toBeDestroyed");

  std::iter_swap(itDead, toBeDestroyed.end() - 1);
  toBeDestroyed.pop_back();

  (*it)->isDead = false;
  (*it)->usedCounter = 1;

  return AcquireResult{.handle = handle, .created = false};
}

void Renderer::Mesh::VMeshManager::discardNewEntry(size_t handle) {
  assert(handle == entries.size() - 1 && "only the last entry can be discarded");
  entries.pop_back();
}

size_t Renderer::Mesh::VMeshManager::acquireQuadMesh(std::string label, vk::raii::CommandPool &commandPool, VDevice &vDevice) {

  AcquireResult result = acquireEntry(label);
  auto &mesh = prepareEntry<Renderer::Types::Mesh>(result, label);

  if (!result.created) {
    return result.handle;
  }

  // Unit quad centered on the origin in local XY, facing +Z.
  std::vector<Blender::V2::Vertex> vertices{Blender::V2::Vertex{
                                                .pos = glm::vec3(-0.5f, -0.5f, 0.0f),
                                                .uv = glm::vec2(0.0f, 0.0f),
                                                .normal = glm::vec3(0.0f, 0.0f, 1.0f),
                                            },
                                            Blender::V2::Vertex{
                                                .pos = glm::vec3(-0.5f, 0.5f, 0.0f),
                                                .uv = glm::vec2(0.0f, 1.0f),
                                                .normal = glm::vec3(0.0f, 0.0f, 1.0f),
                                            },
                                            Blender::V2::Vertex{
                                                .pos = glm::vec3(0.5f, 0.5f, 0.0f),
                                                .uv = glm::vec2(1.0f, 1.0f),
                                                .normal = glm::vec3(0.0f, 0.0f, 1.0f),
                                            },
                                            Blender::V2::Vertex{
                                                .pos = glm::vec3(0.5f, -0.5f, 0.0f),
                                                .uv = glm::vec2(1.0f, 0.0f),
                                                .normal = glm::vec3(0.0f, 0.0f, 1.0f),
                                            }};

  // Counter-clockwise when seen from +Z (toward the camera in view space).
  std::vector<uint32_t> indices{0, 2, 1, 0, 3, 2};

  try {
    Generators::generateMesh(mesh, vertices, indices, commandPool, vDevice);
  } catch (...) {
    discardNewEntry(result.handle);
    throw;
  }

  return result.handle;
}

size_t Renderer::Mesh::VMeshManager::acquireAnimatedMesh(std::string label, const Blender::V2::BlenderModel &model, vk::raii::CommandPool &commandPool,
                                                         VDevice &vDevice) {

  AcquireResult result = acquireEntry(label);
  auto &animatedMesh = prepareEntry<Renderer::Types::AnimatedMesh>(result, label);

  if (result.created) {
    try {
      Generators::generateAnimatedMesh(animatedMesh, model, commandPool, vDevice);
    } catch (...) {
      discardNewEntry(result.handle);
      throw;
    }
  }

  return result.handle;
}

void Renderer::Mesh::VMeshManager::release(size_t handle, uint64_t frameNumber) {
  assert(isValid(handle) && "release() on an invalid mesh handle");

  auto &entry = entries[handle];

  assert(!entry->isDead && entry->usedCounter > 0 && "release() called more times than acquire()");

  entry->usedCounter--;

  if (entry->usedCounter == 0) {
    entry->deadFrameNumber = frameNumber;
    entry->isDead = true;

    toBeDestroyed.push_back(Renderer::Mesh::MeshToBeDestroyed{.handle = handle});
  }
}

bool Renderer::Mesh::VMeshManager::isValid(size_t handle) const { return handle < entries.size() && entries[handle] != nullptr; }

Renderer::Types::Mesh &Renderer::Mesh::VMeshManager::getMesh(size_t handle) {
  assert(isValid(handle) && "getMesh() on an invalid mesh handle");
  return std::get<Renderer::Types::Mesh>(entries[handle]->mesh);
}

const Renderer::Types::Mesh &Renderer::Mesh::VMeshManager::getMesh(size_t handle) const {
  assert(isValid(handle) && "getMesh() on an invalid mesh handle");
  return std::get<Renderer::Types::Mesh>(entries[handle]->mesh);
}

Renderer::Types::AnimatedMesh &Renderer::Mesh::VMeshManager::getAnimatedMesh(size_t handle) {
  assert(isValid(handle) && "getAnimatedMesh() on an invalid mesh handle");
  return std::get<Renderer::Types::AnimatedMesh>(entries[handle]->mesh);
}

const Renderer::Types::AnimatedMesh &Renderer::Mesh::VMeshManager::getAnimatedMesh(size_t handle) const {
  assert(isValid(handle) && "getAnimatedMesh() on an invalid mesh handle");
  return std::get<Renderer::Types::AnimatedMesh>(entries[handle]->mesh);
}
