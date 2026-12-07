#pragma once
#include "glm/fwd.hpp"
#include <cstdint>
#include <filesystem>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <string>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

namespace Blender::V2 {

struct Vertex {
  glm::vec3 pos{};
  glm::vec2 uv{};
  glm::vec3 normal{};

  static vk::VertexInputBindingDescription getBindingDescription() {
    return {.binding = 0, .stride = sizeof(Vertex), .inputRate = vk::VertexInputRate::eVertex};
  }
  static std::array<vk::VertexInputAttributeDescription, 3> getAttributeDescriptions() {
    return {{
        {.location = 0, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, pos)},
        {.location = 1, .binding = 0, .format = vk::Format::eR32G32Sfloat, .offset = offsetof(Vertex, uv)},
        {.location = 2, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, normal)},
    }};
  }
};

struct VertexSkin {
  glm::uvec4 joints{0u};
  glm::vec4 weights{0.0f};
};

struct SkinnedVertex {
  glm::vec3 pos{};
  glm::vec2 uv{};
  glm::vec3 normal{};
  glm::uvec4 joints{0u};
  glm::vec4 weights{0.0f};

  static vk::VertexInputBindingDescription getBindingDescription() {
    return {.binding = 0, .stride = sizeof(SkinnedVertex), .inputRate = vk::VertexInputRate::eVertex};
  }
  static std::array<vk::VertexInputAttributeDescription, 5> getAttributeDescriptions() {
    return {{
        {.location = 0, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(SkinnedVertex, pos)},
        {.location = 1, .binding = 0, .format = vk::Format::eR32G32Sfloat, .offset = offsetof(SkinnedVertex, uv)},
        {.location = 2, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(SkinnedVertex, normal)},
        {.location = 3, .binding = 0, .format = vk::Format::eR32G32B32A32Uint, .offset = offsetof(SkinnedVertex, joints)},
        {.location = 4, .binding = 0, .format = vk::Format::eR32G32B32A32Sfloat, .offset = offsetof(SkinnedVertex, weights)},
    }};
  }
};

struct Bone {
  std::string name;
  int parent = -1;
  glm::mat4 inverseBind{1.0f};
};

struct BoneTransform {
  glm::vec3 location{};
  glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
  glm::vec3 scale{1.0f};
};

struct SkeletalKeyPose {
  int blenderFrame = 0;
  std::vector<BoneTransform> bones;
};

struct TransformAnimationKeyPose {
  int blenderFrame = 0;
  glm::vec3 location{};
  glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
  glm::vec3 scale{1.0f};
};

struct AttachmentAnimationKeyPose {
  int blenderFrame = 0;
  glm::vec3 location{};
  glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
  glm::vec3 scale{1.0f};
};

struct AnimationAttachment {
  std::string objectName;
  std::string boneName;
  std::vector<AttachmentAnimationKeyPose> keyPoses;
};

enum class AnimationKind { Skeletal, Transform };

struct AnimationClip {
  std::string name;
  AnimationKind kind = AnimationKind::Skeletal;
  int startFrame = 0;
  int endFrame = 0;
  std::vector<SkeletalKeyPose> skeletalKeyPoses;
  std::vector<TransformAnimationKeyPose> transformKeyPoses;
  std::vector<AnimationAttachment> attachments;
  bool loop = false;
};

struct BlenderModel {
  std::string name;
  std::filesystem::path texturePath;
  float fps = 24.0f;
  std::vector<Vertex> vertices;
  std::vector<std::uint32_t> indices;
  std::vector<VertexSkin> skin;
  std::vector<Bone> bones;
  std::vector<AnimationClip> animations;
};

inline std::vector<SkinnedVertex> makeSkinnedVertices(const BlenderModel &model) {
  std::vector<SkinnedVertex> result;
  result.reserve(model.vertices.size());

  for (std::size_t i = 0; i < model.vertices.size(); ++i) {
    const Vertex &vertex = model.vertices[i];
    const VertexSkin skin = model.skin.empty() ? VertexSkin{.joints = glm::uvec4{0u}, .weights = glm::vec4{1, 0, 0, 0}} : model.skin[i];

    result.push_back({.pos = vertex.pos, .uv = vertex.uv, .normal = vertex.normal, .joints = skin.joints, .weights = skin.weights});
  }

  return result;
}

struct ImporterTransform {
  glm::vec3 position;
  glm::vec3 rotation;
  glm::vec3 scale;
};

struct Camera {
  ImporterTransform transform;
  glm::vec3 direction;
  float fovY = glm::radians(45.0f);
  float clipStart = 0.1f;
  float clipEnd = 100.0f;
};

struct Wizards {
  int count;
  std::vector<glm::vec3> positions;
};

struct Ogres {
  int count;
  std::vector<glm::vec3> positions;
};

struct TransformAnimationClip {
  std::string name;
  int startFrame = 0;
  int endFrame = 0;
  std::vector<TransformAnimationKeyPose> keyPoses;
  bool loop = false;
};

struct BlenderTransformModel {
  std::string name;
  std::filesystem::path texturePath;
  float fps = 24.0f;
  std::vector<Vertex> vertices;
  std::vector<std::uint32_t> indices;
  std::vector<TransformAnimationClip> animations;
};

struct WorldData {
  ImporterTransform floor;
  Camera camera;
  Wizards wizards;
  Ogres ogres;
};

BlenderModel loadModel(const std::string &path);
BlenderTransformModel loadTransformModel(const std::string &path);
WorldData loadWorldData();
}; // namespace Blender::V2
