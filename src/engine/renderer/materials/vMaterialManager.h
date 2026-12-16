#pragma once

#include "../../../../shaders/v2/banks_shared.h"
#include "../../../utils/v2/materials.h"
#include "../shaders/shaders.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>

namespace Renderer {
namespace Materials {

struct VMaterial {
  uint32_t index = SG_DEFAULT_MATERIAL_INDEX;
  DisneyMaterial data{};
};

struct VMaterialManager {
  std::array<std::unique_ptr<VMaterial>, SG_MAX_MATERIALS> ownedMaterials{};
  std::array<VMaterial *, SG_MAX_MATERIALS> materials{};

  std::size_t nextFreeIndex = 0;

  void init() { createMaterial(DisneyMaterial{}); }

  VMaterial *createMaterial(const DisneyMaterial &data) {
    if (nextFreeIndex >= materials.size()) {
      throw std::runtime_error("material bank is full");
    }

    const std::size_t index = nextFreeIndex;

    auto newMaterial = std::make_unique<VMaterial>();
    newMaterial->index = static_cast<uint32_t>(index);
    newMaterial->data = data;

    VMaterial *result = newMaterial.get();

    ownedMaterials[index] = std::move(newMaterial);
    materials[index] = result;

    ++nextFreeIndex;

    return result;
  }

  void writeToBank(Shaders::UniformBank::Data &bank) const {
    namespace UB = Shaders::UniformBank;

    for (std::size_t i = 0; i < nextFreeIndex; ++i) {
      const uint32_t index = static_cast<uint32_t>(i);
      const DisneyMaterial &m = materials[i]->data;

      UB::setMaterialSlot(bank, index, SG_MATERIAL_SLOT_BASE_COLOR, m.baseColor);
      UB::setMaterialSlot(bank, index, SG_MATERIAL_SLOT_PARAMS_A, glm::vec4(m.metallic, m.subsurface, m.specular, m.roughness));
      UB::setMaterialSlot(bank, index, SG_MATERIAL_SLOT_PARAMS_B, glm::vec4(m.specularTint, m.anisotropic, m.sheen, m.sheenTint));
      UB::setMaterialSlot(bank, index, SG_MATERIAL_SLOT_CLEARCOAT, glm::vec4(m.clearcoat, m.clearcoatGloss, 0.0f, 0.0f));
    }
  }
};

} // namespace Materials
} // namespace Renderer
