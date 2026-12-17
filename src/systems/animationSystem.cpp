#include "animationSystem.h"
#include "../utils/math.h"
#include "../utils/time.h"
#include "glm/common.hpp"
#include "resourceManagementSystem.h"

#include <cstdint>
#include <glm/gtc/quaternion.hpp>
#include <limits>
#include <stdexcept>
#include <vector>

static const Renderer::Types::AnimatedMesh *tryGetSkinnedMesh(const Renderable &renderable, const Renderer::Mesh::VMeshManager &meshManager) {
  if (renderable.renderKind != ObjectRenderKind::Animated || !meshManager.isValid(renderable.animatedMeshV2)) {
    return nullptr;
  }

  return &meshManager.getAnimatedMesh(renderable.animatedMeshV2);
}

static float getCurrentBlenderFrame(const AnimationComponent &animation, float fps, const AnimationClipGpu &clip) {

  return static_cast<float>(clip.startFrame) + animation.animationTimeSeconds * fps;
}

static void updateAnimation(int entity, const Renderer::Mesh::VMeshManager &meshManager) {
  Renderable &renderable = getRenderable(entity);
  AnimationComponent &animation = getAnimation(entity);

  const Renderer::Types::AnimatedMesh *mesh = tryGetSkinnedMesh(renderable, meshManager);

  if (mesh == nullptr || mesh->animations.empty()) {
    return;
  }

  const AnimationClipGpu &clip = mesh->animations[animation.activeAnimation];

  const float durationFrames = static_cast<float>(clip.endFrame - clip.startFrame);

  if (durationFrames <= 0.0f) {
    animation.activeFrame = static_cast<uint32_t>(clip.startFrame);
    return;
  }

  const float durationSeconds = durationFrames / mesh->fps;

  animation.animationTimeSeconds += timeState.deltaTime * animation.animationPlaySpeed;
  animation.clipStepCount++;

  if (clip.loop) {
    while (animation.animationTimeSeconds >= durationSeconds) {
      animation.animationTimeSeconds -= durationSeconds;
    }

    while (animation.animationTimeSeconds < 0.0f) {
      animation.animationTimeSeconds += durationSeconds;
    }
  } else {
    if (animation.animationTimeSeconds >= durationSeconds) {
      animation.animationTimeSeconds = durationSeconds;
    }

    if (animation.animationTimeSeconds < 0.0f) {
      animation.animationTimeSeconds = 0.0f;
    }
  }

  const float currentFrame = getCurrentBlenderFrame(animation, mesh->fps, clip);
  animation.activeFrame = static_cast<uint32_t>(currentFrame);
}

static TransformAnimationDataFromObject getTransformAnimationDataFromEntity(int entity, const Renderable &renderable) {
  const AnimationComponent &animation = getAnimation(entity);

  if (renderable.renderKind != ObjectRenderKind::TransformAnimated || renderable.transformAnimatedMesh == nullptr ||
      renderable.transformAnimatedMesh->animations.empty()) {
    return {};
  }

  const AnimationClipGpu &clip = renderable.transformAnimatedMesh->animations[animation.activeAnimation];

  const uint32_t first = clip.firstKeyPose;
  const uint32_t count = clip.keyPoseCount;

  if (count == 0) {
    return {};
  }

  const float currentFrame = static_cast<float>(clip.startFrame) + animation.animationTimeSeconds * renderable.transformAnimatedMesh->fps;

  uint32_t previousIndex = 0;
  uint32_t nextIndex = count - 1;

  for (uint32_t i = 0; i < count; ++i) {
    const TransformAnimationKeyPoseGPU &pose = renderable.transformAnimatedMesh->keyPoses[first + i];

    if (static_cast<float>(pose.blenderFrame) <= currentFrame) {
      previousIndex = i;
    }

    if (static_cast<float>(pose.blenderFrame) >= currentFrame) {
      nextIndex = i;
      break;
    }
  }

  const TransformAnimationKeyPoseGPU &previous = renderable.transformAnimatedMesh->keyPoses[first + previousIndex];

  const TransformAnimationKeyPoseGPU &next = renderable.transformAnimatedMesh->keyPoses[first + nextIndex];

  float interpolation = 0.0f;

  if (next.blenderFrame != previous.blenderFrame) {
    interpolation = (currentFrame - static_cast<float>(previous.blenderFrame)) / static_cast<float>(next.blenderFrame - previous.blenderFrame);
  }

  return TransformAnimationDataFromObject{
      .location = glm::mix(previous.location, next.location, interpolation),
      .rotation = glm::slerp(previous.rotation, next.rotation, interpolation),
      .scale = glm::mix(previous.scale, next.scale, interpolation),
  };
}

static float getCurrentTransformBlenderFrame(const AnimationComponent &animation, const Renderable &renderable, const AnimationClipGpu &clip) {
  return static_cast<float>(clip.startFrame) + animation.animationTimeSeconds * renderable.transformAnimatedMesh->fps;
}

static void updateTransformAnimation(int entity) {
  Renderable &renderable = getRenderable(entity);
  AnimationComponent &animation = getAnimation(entity);
  TransformComponent &transformComponent = getTransform(entity);

  if (renderable.renderKind != ObjectRenderKind::TransformAnimated || renderable.transformAnimatedMesh == nullptr ||
      renderable.transformAnimatedMesh->animations.empty()) {
    return;
  }

  if (animation.activeAnimation >= renderable.transformAnimatedMesh->animations.size()) {
    animation.activeAnimation = 0;
    animation.animationTimeSeconds = 0.0f;
    animation.previousAnimationTimeSeconds = 0.0f;
    animation.clipStepCount = 0;
  }

  const AnimationClipGpu &clip = renderable.transformAnimatedMesh->animations[animation.activeAnimation];

  const float durationFrames = static_cast<float>(clip.endFrame - clip.startFrame);

  if (durationFrames <= 0.0f) {
    animation.activeFrame = static_cast<uint32_t>(clip.startFrame);
    return;
  }

  const float durationSeconds = durationFrames / renderable.transformAnimatedMesh->fps;

  animation.animationTimeSeconds += timeState.deltaTime * animation.animationPlaySpeed;
  animation.clipStepCount++;

  if (clip.loop) {
    while (animation.animationTimeSeconds >= durationSeconds) {
      animation.animationTimeSeconds -= durationSeconds;
    }

    while (animation.animationTimeSeconds < 0.0f) {
      animation.animationTimeSeconds += durationSeconds;
    }
  } else {
    if (animation.animationTimeSeconds >= durationSeconds) {
      animation.animationTimeSeconds = durationSeconds;
    }

    if (animation.animationTimeSeconds < 0.0f) {
      animation.animationTimeSeconds = 0.0f;
    }
  }

  const float currentFrame = getCurrentTransformBlenderFrame(animation, renderable, clip);
  animation.activeFrame = static_cast<uint32_t>(currentFrame);

  TransformAnimationDataFromObject animationData = getTransformAnimationDataFromEntity(entity, renderable);

  glm::mat4 transform{1.0f};
  transform = glm::translate(transform, animationData.location);

  transform *= glm::mat4_cast(animationData.rotation);
  transform = glm::scale(transform, animationData.scale);

  transformComponent.model = transformComponent.baseModel * transform;
}

static void updateTransitionAnimation(int entity, const Renderer::Mesh::VMeshManager &meshManager) {
  Renderable &renderable = getRenderable(entity);
  AnimationComponent &animation = getAnimation(entity);

  const Renderer::Types::AnimatedMesh *mesh = tryGetSkinnedMesh(renderable, meshManager);

  if (mesh == nullptr || mesh->animations.empty()) {
    return;
  }

  animation.transition.animationTimeSeconds += timeState.deltaTime * animation.transition.animationPlaySpeed;

  if (animation.transition.animationTimeSeconds >= animation.transition.duration) {
    animation.activeAnimation = animation.transition.nextActiveAnimation;
    animation.animationTimeSeconds = 0.0f;
    animation.previousAnimationTimeSeconds = 0.0f;
    animation.clipStepCount = 0;
    animation.transition.isTransitioning = false;
  }
}

static uint32_t nextFreeBonePaletteIndex = 0;

static uint32_t allocateBonePalette(uint32_t boneCount) {
  if (nextFreeBonePaletteIndex + boneCount > SG_BONE_PALETTE_MAT4_COUNT) {
    throw std::runtime_error("Bone palette is full, raise SG_BONE_PALETTE_MAT4_COUNT");
  }

  const uint32_t base = nextFreeBonePaletteIndex;
  nextFreeBonePaletteIndex += boneCount;
  return base;
}

static BonePose blendBonePose(const BonePose &a, const BonePose &b, float t) {
  return BonePose{
      .location = glm::mix(a.location, b.location, t),
      // glm::slerp takes the short way round when q and -q both show up.
      .rotation = glm::normalize(glm::slerp(a.rotation, b.rotation, t)),
      .scale = glm::mix(a.scale, b.scale, t),
  };
}

static void sampleClipPose(const Renderer::Types::AnimatedMesh &mesh, const AnimationClipGpu &clip, float frame, std::vector<BonePose> &out) {
  out.resize(mesh.boneCount());

  if (clip.keyPoseCount == 0) {
    return;
  }

  uint32_t previousIndex = 0;
  uint32_t nextIndex = clip.keyPoseCount - 1;

  for (uint32_t i = 0; i < clip.keyPoseCount; ++i) {
    const AnimationKeyPoseGpu &pose = mesh.keyPoses[clip.firstKeyPose + i];

    if (static_cast<float>(pose.blenderFrame) <= frame) {
      previousIndex = i;
    }

    if (static_cast<float>(pose.blenderFrame) >= frame) {
      nextIndex = i;
      break;
    }
  }

  const AnimationKeyPoseGpu &previous = mesh.keyPoses[clip.firstKeyPose + previousIndex];
  const AnimationKeyPoseGpu &next = mesh.keyPoses[clip.firstKeyPose + nextIndex];

  float t = 0.0f;

  if (next.blenderFrame != previous.blenderFrame) {
    t = (frame - static_cast<float>(previous.blenderFrame)) / static_cast<float>(next.blenderFrame - previous.blenderFrame);
    t = glm::clamp(t, 0.0f, 1.0f);
  }

  for (uint32_t bone = 0; bone < mesh.boneCount(); ++bone) {
    out[bone] = blendBonePose(mesh.bonePoses[previous.firstBonePose + bone], mesh.bonePoses[next.firstBonePose + bone], t);
  }
}

static void evaluateLocalPose(int entity, const Renderer::Types::AnimatedMesh &mesh) {
  AnimationComponent &animation = getAnimation(entity);

  if (!animation.transition.isTransitioning) {
    const AnimationClipGpu &clip = mesh.animations[animation.activeAnimation];
    sampleClipPose(mesh, clip, getCurrentBlenderFrame(animation, mesh.fps, clip), animation.localPose);
    return;
  }

  const AnimationClipGpu &nextClip = mesh.animations[animation.transition.nextActiveAnimation];

  std::vector<BonePose> target = animation.localPose;
  sampleClipPose(mesh, nextClip, static_cast<float>(nextClip.startFrame), target);

  if (animation.transitionFromPose.size() != target.size()) {
    animation.transitionFromPose = target;
  }

  const float t = glm::clamp(animation.transition.animationTimeSeconds / animation.transition.duration, 0.0f, 1.0f);

  animation.localPose.resize(target.size());

  for (size_t bone = 0; bone < target.size(); ++bone) {
    animation.localPose[bone] = blendBonePose(animation.transitionFromPose[bone], target[bone], t);
  }
}

static void updateSkeleton(int entity, Renderer::Shaders::BonePaletteBank::Data &bonePalette, const Renderer::Mesh::VMeshManager &meshManager) {
  const Renderable &renderable = getRenderable(entity);
  AnimationComponent &animation = getAnimation(entity);

  const Renderer::Types::AnimatedMesh *skinnedMesh = tryGetSkinnedMesh(renderable, meshManager);

  if (skinnedMesh == nullptr || skinnedMesh->animations.empty()) {
    return;
  }

  const Renderer::Types::AnimatedMesh &mesh = *skinnedMesh;
  const uint32_t boneCount = mesh.boneCount();

  if (boneCount == 0) {
    return;
  }

  if (animation.bonePaletteBase == UINT32_MAX) {
    animation.bonePaletteBase = allocateBonePalette(boneCount);
  }

  evaluateLocalPose(entity, mesh);

  std::vector<glm::mat4> model(boneCount);

  for (uint32_t bone = 0; bone < boneCount; ++bone) {
    const BonePose &pose = animation.localPose[bone];
    const glm::mat4 local = transformToModel(pose.location, pose.rotation, pose.scale);
    const int parent = mesh.boneParents[bone];

    model[bone] = parent < 0 ? local : model[parent] * local;

    Renderer::Shaders::BonePaletteBank::setFloat4x4(bonePalette, animation.bonePaletteBase + bone, model[bone] * mesh.inverseBinds[bone]);
  }
}

void updateAttachmentAnimations(const Renderer::Mesh::VMeshManager &meshManager) {
  for (AttachmentAnimationComponent &attachment : resources.attachmentAnimationComponents) {
    if (!isEntityAlive(attachment.entity) || !isEntityAlive(attachment.parentEntity)) {
      continue;
    }

    Renderable &parentRenderable = getRenderable(attachment.parentEntity);
    AnimationComponent &parentAnimation = getAnimation(attachment.parentEntity);

    const Renderer::Types::AnimatedMesh *parentMesh = tryGetSkinnedMesh(parentRenderable, meshManager);

    if (parentMesh == nullptr) {
      continue;
    }

    const Renderer::Types::AnimatedMesh &mesh = *parentMesh;

    if (parentAnimation.activeAnimation >= mesh.animations.size()) {
      continue;
    }

    const AnimationClipGpu &clip = mesh.animations[parentAnimation.activeAnimation];

    if (attachment.attachmentIndex < 0 || static_cast<size_t>(attachment.attachmentIndex) >= clip.attachments.size()) {
      continue;
    }

    const auto &keyPoses = clip.attachments[attachment.attachmentIndex].keyPoses;

    if (keyPoses.empty()) {
      continue;
    }

    const float currentFrame = static_cast<float>(clip.startFrame) + parentAnimation.animationTimeSeconds * mesh.fps;

    size_t previousIndex = 0;
    size_t nextIndex = keyPoses.size() - 1;

    for (size_t i = 0; i < keyPoses.size(); ++i) {
      if (static_cast<float>(keyPoses[i].blenderFrame) <= currentFrame) {
        previousIndex = i;
      }

      if (static_cast<float>(keyPoses[i].blenderFrame) >= currentFrame) {
        nextIndex = i;
        break;
      }
    }

    const auto &previous = keyPoses[previousIndex];
    const auto &next = keyPoses[nextIndex];

    float interpolation = 0.0f;

    if (next.blenderFrame != previous.blenderFrame) {
      interpolation = (currentFrame - static_cast<float>(previous.blenderFrame)) / static_cast<float>(next.blenderFrame - previous.blenderFrame);

      interpolation = glm::clamp(interpolation, 0.0f, 1.0f);
    }

    const glm::vec3 location = glm::mix(previous.location, next.location, interpolation);

    const glm::quat rotation = glm::normalize(glm::slerp(previous.rotation, next.rotation, interpolation));

    const glm::vec3 scale = glm::mix(previous.scale, next.scale, interpolation);

    TransformComponent &attachmentTransform = getTransform(attachment.entity);

    const TransformComponent &parentTransform = getTransform(attachment.parentEntity);

    const glm::mat4 localTransform = transformToModel(location, rotation, scale);

    attachmentTransform.model = parentTransform.model * localTransform;
  }
}

Blender::V2::BlenderModel loadAnimatedModel(std::string path) {
  Blender::V2::BlenderModel model = Blender::V2::loadModel(path);

  if (model.bones.empty()) {
    throw std::runtime_error(path + ": expected a skinned model (bone_count > 0)");
  }

  return model;
}

void updateAnimations(Renderer::Shaders::BonePaletteBank::Data &bonePalette, const Renderer::Mesh::VMeshManager &meshManager) {
  for (AnimationComponent &animation : resources.animations) {
    if (!isEntityAlive(animation.entity))
      continue;

    animation.previousAnimationTimeSeconds = animation.animationTimeSeconds;

    if (!animation.transition.isTransitioning) {
      updateAnimation(animation.entity, meshManager);
    } else {
      updateTransitionAnimation(animation.entity, meshManager);
    }
    updateSkeleton(animation.entity, bonePalette, meshManager);
    updateAttachmentAnimations(meshManager);
    updateTransformAnimation(animation.entity);
  }
}

bool hasTransitionAnimationEnded(int entity) {
  const AnimationComponent &animation = getAnimation(entity);

  if (!animation.transition.isTransitioning) {
    return true;
  }

  return animation.transition.animationTimeSeconds >= animation.transition.duration;
}

bool hasActiveAnimationEnded(int entity, const Renderer::Mesh::VMeshManager &meshManager) {
  const Renderable &renderable = getRenderable(entity);
  const AnimationComponent &animation = getAnimation(entity);

  if (renderable.renderKind == ObjectRenderKind::Animated) {
    const Renderer::Types::AnimatedMesh *mesh = tryGetSkinnedMesh(renderable, meshManager);

    if (mesh == nullptr || mesh->animations.empty() || animation.activeAnimation >= mesh->animations.size()) {
      return false;
    }

    const AnimationClipGpu &clip = mesh->animations[animation.activeAnimation];

    if (clip.loop) {
      return false;
    }

    const float durationSeconds = static_cast<float>(clip.endFrame - clip.startFrame) / mesh->fps;

    return animation.animationTimeSeconds >= durationSeconds;
  }

  if (renderable.renderKind == ObjectRenderKind::TransformAnimated) {
    if (renderable.transformAnimatedMesh == nullptr || renderable.transformAnimatedMesh->animations.empty() ||
        animation.activeAnimation >= renderable.transformAnimatedMesh->animations.size()) {
      return false;
    }

    const AnimationClipGpu &clip = renderable.transformAnimatedMesh->animations[animation.activeAnimation];

    if (clip.loop) {
      return false;
    }

    const float durationSeconds = static_cast<float>(clip.endFrame - clip.startFrame) / renderable.transformAnimatedMesh->fps;

    return animation.animationTimeSeconds >= durationSeconds;
  }

  return false;
}

bool hasActiveAnimationReachedFrame(int entity, float frame, const Renderer::Mesh::VMeshManager &meshManager) {
  const Renderable &renderable = getRenderable(entity);
  const AnimationComponent &animation = getAnimation(entity);

  if (renderable.renderKind == ObjectRenderKind::Animated) {
    const Renderer::Types::AnimatedMesh *mesh = tryGetSkinnedMesh(renderable, meshManager);

    if (mesh == nullptr || mesh->animations.empty() || animation.activeAnimation >= mesh->animations.size()) {
      return false;
    }

    const AnimationClipGpu &clip = mesh->animations[animation.activeAnimation];

    float currentFrame = getCurrentBlenderFrame(animation, mesh->fps, clip);
    return currentFrame >= frame;
  }

  if (renderable.renderKind == ObjectRenderKind::TransformAnimated) {
    if (renderable.transformAnimatedMesh == nullptr || renderable.transformAnimatedMesh->animations.empty() ||
        animation.activeAnimation >= renderable.transformAnimatedMesh->animations.size()) {
      return false;
    }

    const AnimationClipGpu &clip = renderable.transformAnimatedMesh->animations[animation.activeAnimation];

    float currentFrame = getCurrentTransformBlenderFrame(animation, renderable, clip);
    return currentFrame >= frame;
  }

  return false;
}

bool didActiveAnimationCrossFrame(int entity, uint32_t animationIndex, float frame, const Renderer::Mesh::VMeshManager &meshManager) {
  const Renderable &renderable = getRenderable(entity);
  const AnimationComponent &animation = getAnimation(entity);

  const std::vector<AnimationClipGpu> *clips = nullptr;
  float fps = 0.0f;

  if (const Renderer::Types::AnimatedMesh *mesh = tryGetSkinnedMesh(renderable, meshManager)) {
    clips = &mesh->animations;
    fps = mesh->fps;
  } else if (renderable.renderKind == ObjectRenderKind::TransformAnimated && renderable.transformAnimatedMesh != nullptr) {
    clips = &renderable.transformAnimatedMesh->animations;
    fps = renderable.transformAnimatedMesh->fps;
  }

  if (clips == nullptr || fps <= 0.0f || animation.activeAnimation != animationIndex || animationIndex >= clips->size()) {
    return false;
  }

  if (animation.clipStepCount == 0) {
    return false;
  }

  const AnimationClipGpu &clip = (*clips)[animationIndex];

  if (frame < static_cast<float>(clip.startFrame) || frame > static_cast<float>(clip.endFrame)) {
    return false;
  }

  const float target = (frame - static_cast<float>(clip.startFrame)) / fps;
  const float current = animation.animationTimeSeconds;
  const bool forward = animation.animationPlaySpeed >= 0.0f;

  float previous = animation.previousAnimationTimeSeconds;
  if (animation.clipStepCount == 1) {
    previous = forward ? std::numeric_limits<float>::lowest() : std::numeric_limits<float>::max();
  }

  if (forward) {
    if (clip.loop && current < previous) {
      return target > previous || target <= current;
    }
    return previous < target && target <= current;
  }

  if (clip.loop && current > previous) {
    return target < previous || target >= current;
  }
  return current <= target && target < previous;
}

void transitionToAnimation(AnimationComponent &animation, [[maybe_unused]] Renderable &renderable, uint32_t nextAnimation) {
  animation.transition.isTransitioning = true;
  animation.transition.nextActiveAnimation = nextAnimation;
  animation.transition.animationTimeSeconds = 0.0f;

  animation.transitionFromPose = animation.localPose;
}
