#pragma once

#include "../engine/blender/v2/importer.h"
#include "../engine/renderer/renderNode/renderNodeUtils.h"
#include "glm/fwd.hpp"
#include "types.h"
#include <stdexcept>
#include <vector>

namespace Renderer {
namespace Generators {

template <RenderNodeUtils::VertexType T>
inline void generateMesh(Renderer::Types::Mesh &mesh, const std::vector<T> vertices, const std::vector<uint32_t> indices, vk::raii::CommandPool &commandPool,
                         VDevice &vDevice) {

  BufferAllocation vertexAllocation = createDeviceLocalBuffer(vDevice, commandPool, std::span<const T>{vertices}, vk::BufferUsageFlagBits::eVertexBuffer);

  BufferAllocation indexAllocation = createDeviceLocalBuffer(vDevice, commandPool, std::span<const uint32_t>{indices}, vk::BufferUsageFlagBits::eIndexBuffer);

  mesh.vertexAllocations = std::move(vertexAllocation);
  mesh.indexAllocations = std::move(indexAllocation);
  mesh.vertexCount = vertices.size();
  mesh.indexCount = indices.size();
}

inline void generateAnimatedMesh(Renderer::Types::AnimatedMesh &animated, const Blender::V2::BlenderModel &model, vk::raii::CommandPool &commandPool,
                                 VDevice &vDevice) {

  if (model.bones.empty()) {
    throw std::runtime_error("'" + model.name + "' has no skeleton");
  }

  animated.fps = model.fps;

  const std::vector<Blender::V2::SkinnedVertex> skinnedVertices = Blender::V2::makeSkinnedVertices(model);

  BufferAllocation vertexAllocation =
      createDeviceLocalBuffer(vDevice, commandPool, std::span<const Blender::V2::SkinnedVertex>{skinnedVertices}, vk::BufferUsageFlagBits::eVertexBuffer);

  BufferAllocation indexAllocation =
      createDeviceLocalBuffer(vDevice, commandPool, std::span<const uint32_t>{model.indices}, vk::BufferUsageFlagBits::eIndexBuffer);

  animated.mesh.vertexAllocations = std::move(vertexAllocation);
  animated.mesh.indexAllocations = std::move(indexAllocation);
  animated.mesh.vertexCount = model.vertices.size();
  animated.mesh.indexCount = model.indices.size();

  for (const Blender::V2::Bone &bone : model.bones) {
    animated.boneParents.push_back(bone.parent);
    animated.inverseBinds.push_back(bone.inverseBind);
  }

  for (const auto &clip : model.animations) {

    std::vector<AnimationClipGpuAttachment> attachments;
    attachments.reserve(clip.attachments.size());

    for (const auto &clipAttachment : clip.attachments) {
      std::vector<AttachmentAnimationClipGpuAttachmentKeyPose> attachmentKeyPoses;
      attachmentKeyPoses.reserve(clipAttachment.keyPoses.size());

      for (const auto &attachmentKeyPose : clipAttachment.keyPoses) {
        attachmentKeyPoses.push_back(AttachmentAnimationClipGpuAttachmentKeyPose{.blenderFrame = attachmentKeyPose.blenderFrame,
                                                                                 .location = attachmentKeyPose.location,
                                                                                 .rotation = attachmentKeyPose.rotation,
                                                                                 .scale = attachmentKeyPose.scale});
      }

      attachments.push_back(AnimationClipGpuAttachment{.keyPoses = attachmentKeyPoses});
    }

    AnimationClipGpu gpuClip{.name = clip.name,
                             .startFrame = clip.startFrame,
                             .endFrame = clip.endFrame,
                             .firstKeyPose = static_cast<uint32_t>(animated.keyPoses.size()),
                             .keyPoseCount = static_cast<uint32_t>(clip.skeletalKeyPoses.size()),
                             .loop = clip.loop,
                             .attachments = attachments};

    animated.animations.push_back(gpuClip);

    for (const Blender::V2::SkeletalKeyPose &keyPose : clip.skeletalKeyPoses) {
      animated.keyPoses.push_back(AnimationKeyPoseGpu{
          .firstBonePose = static_cast<uint32_t>(animated.bonePoses.size()),
          .blenderFrame = keyPose.blenderFrame,
      });

      for (const Blender::V2::BoneTransform &bone : keyPose.bones) {
        animated.bonePoses.push_back(BonePose{.location = bone.location, .rotation = bone.rotation, .scale = bone.scale});
      }
    }
  }
}

} // namespace Generators
} // namespace Renderer
