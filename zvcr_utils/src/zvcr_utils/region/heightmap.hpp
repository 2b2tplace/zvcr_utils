#pragma once

#include <cstdint>
#include <zvcr_utils/util/registry_wrapper.hpp>
#include <zvcr/definitions.hpp>
#include <zvcr/region/paletted_delta_data.hpp>
#include <zvcr_utils/region/segment_view.hpp>

namespace zvcr {

    inline constexpr auto SIDELENGTH = SEGMENT_SIDELENGTH_BLOCKS;
    inline constexpr auto SECTION_SIZE_BLOCKS_2D = SIDELENGTH * SIDELENGTH;

    inline constexpr auto NO_VALUE = INT16_MAX;
    inline constexpr auto TRANSPARENT_VALUE = UINT16_MAX;

    using Heightmap = UnpackedView<SECTION_SIZE_BLOCKS_2D>;

    enum class HeightmapType {
        EXCLUDE_NONE,
        EXCLUDE_SKY,
        EXCLUDE_SURFACE,
        HEIGHTMAP_TYPES_TOTAL_
    };

    inline constexpr auto HEIGHTMAP_COUNT = static_cast<size_t>(HeightmapType::HEIGHTMAP_TYPES_TOTAL_);

    inline constexpr int16_t MINIMUM_ROOF_WORLD_Y = 252;
    inline constexpr int16_t MINIMUM_ROOF_LOCAL_Y = MINIMUM_ROOF_WORLD_Y % SIDELENGTH;

    struct HeightmapState {
        int16_t caveTopYLevel{NO_VALUE};
        int16_t roofYLevel{NO_VALUE};
    };

    enum class FilterState {
        KEPT,
        FILTERED,
        TRANSPARENT
    };

    [[nodiscard]]
    auto transparent(SegmentAtom value) -> bool;

    [[nodiscard]]
    auto heightmapFilter(const RegistryWrapper &registry, HeightmapType type,
                         bool excludeLiquids, bool excludeGlass,
                         uint16_t absStateY,
                         SegmentAtom blockState, uint16_t absY) -> FilterState;

    auto buildHeightmap(HeightmapType type, bool excludeLiquids, bool excludeGlass,
                        const SegmentView &view,
                        const PackedGetter<SECTION_SIZE_BLOCKS> &packedGetter,
                        const UnpackedGetter<SECTION_SIZE_BLOCKS> &unpackedGetter,
                        Heightmap *heightmap) -> void;

    auto buildStatemap(HeightmapType type, const SegmentView &view,
                       const PackedGetter<SECTION_SIZE_BLOCKS> &packedGetter,
                       const UnpackedGetter<SECTION_SIZE_BLOCKS> &unpackedGetter,
                       Heightmap *statemap) -> void;

    template<size_t unpackedSize>
    auto singleValuedSection(const PackedDeltaData<unpackedSize> &packedData, const time_t epoch) -> result::Option<SegmentAtom> {
        const auto timestamp = zvcr::findNearestTimestamp(packedData.reverseDeltas, epoch);
        const auto &latestPackedOpt = packedData.latestSnapshot();
        if (!latestPackedOpt) return result::None;

        const auto &latestPacked = latestPackedOpt->get();
        if (!std::holds_alternative<SegmentAtom>(latestPacked.data.data))
            return result::None;

        auto singleValue = std::get<SegmentAtom>(latestPacked.data.data);
        if (timestamp >= latestPacked.timestamp)
            return singleValue;

        bool first = true;
        for (const auto &[sectionData, deltaTimestamp] : packedData.reverseDeltas) {
            if (first) {
                first = false;
                continue;
            }
            if (!std::holds_alternative<SegmentAtom>(sectionData.data))
                return result::None;

            singleValue = std::get<SegmentAtom>(sectionData.data);
            if (timestamp >= deltaTimestamp) break;
        }
        return singleValue;
    }

}
