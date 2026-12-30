#pragma once

#include <zvcr_utils/types.hpp>
#include <zvcr/region/segment.hpp>
#include <mc_cpp/nbt/nbt.hpp>
#include <zvcr_utils/util/registry_wrapper.hpp>
#include <mc_cpp/anvil/anvil_region.hpp>

namespace zvcr {

    auto createZVCRSegment(const RegistryWrapper &registry, DimensionType dimensionType,
                           const mc::NbtFile &chunkNBT, time_t timestamp) -> ResultMessage<std::shared_ptr<Segment>>;

    auto createZVCRRegion(const RegistryWrapper &registry, DimensionType dimensionType,
                          const mc::anvil::Region &mcRegion, Region &region,
                          const result::Option<time_t> &epochOverride) -> ErrorMessage;
}
