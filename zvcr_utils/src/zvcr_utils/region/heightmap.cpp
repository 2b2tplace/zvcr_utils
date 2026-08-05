#include <zvcr_utils/region/heightmap.hpp>

namespace zvcr {
    auto transparent(const SegmentAtom value) -> bool {
        return value == NO_VALUE || value == TRANSPARENT_VALUE;
    }

    auto heightmapFilter(const RegistryWrapper &registry, const HeightmapType type,
                         const bool excludeLiquids, const bool excludeGlass,
                         const uint16_t absStateY,
                         const SegmentAtom blockState, const uint16_t absY) -> FilterState {
        const bool excludeDefault = (excludeLiquids && registry.isLiquid(blockState)) || (excludeGlass && registry.isGlass(blockState));

        switch (type) {
            case HeightmapType::EXCLUDE_NONE:
                return excludeDefault ? FilterState::FILTERED : FilterState::KEPT;
            case HeightmapType::EXCLUDE_SKY:
            case HeightmapType::EXCLUDE_SURFACE: {
                if (absStateY == NO_VALUE) return FilterState::TRANSPARENT;
                return excludeDefault || absY >= absStateY ? FilterState::FILTERED : FilterState::KEPT;
            }
            default: break;
        }
        return FilterState::TRANSPARENT;
    }

    auto buildHeightmap(const HeightmapType type,
                        const bool excludeLiquids, const bool excludeGlass,
                        const SegmentView &view,
                        const PackedGetter<SECTION_SIZE_BLOCKS> &packedGetter,
                        const UnpackedGetter<SECTION_SIZE_BLOCKS> &unpackedGetter,
                        Heightmap *heightmap) -> void {
        const auto &registry = getRegistryWrapper(view.protocolVersion);

        auto statemap = Heightmap{SIDELENGTH, NO_VALUE};
        buildStatemap(type, view, packedGetter, unpackedGetter, &statemap);

        size_t set{};

        for (auto i = static_cast<ssize_t>(view.sectionCount - 1); i >= 0 && set < SECTION_SIZE_BLOCKS_2D; i--) {
            const auto &section = packedGetter(i);
            if (const auto singleValue = singleValuedSection(section, view.epoch);
                singleValue && registry.isAir(*singleValue)) continue;

            const auto &unpacked = unpackedGetter(i);
            for (ssize_t z = SIDELENGTH - 1; z >= 0 && set < SECTION_SIZE_BLOCKS_2D; z--) {
                for (ssize_t x = SIDELENGTH - 1; x >= 0 && set < SECTION_SIZE_BLOCKS_2D; x--) {
                    if (heightmap->pixel(x, z) != NO_VALUE) continue;
                    const auto state = statemap.pixel(x, z);

                    for (ssize_t y = SIDELENGTH - 1; y >= 0; y--) {
                        const auto blockState = unpacked.voxel(x, y, z);
                        if (registry.isAir(blockState)) continue;

                        const auto absY = static_cast<SegmentAtom>(SIDELENGTH * i + y);
                        const auto filter = heightmapFilter(registry, type, excludeLiquids, excludeGlass, state, blockState, absY);
                        if (filter == FilterState::FILTERED) continue;

                        heightmap->pixel(x, z, filter != FilterState::TRANSPARENT ? absY : TRANSPARENT_VALUE);
                        ++set;
                        break;
                    }
                }
            }
        }
    }

    auto buildStatemap(const HeightmapType type, const SegmentView &view,
                       const PackedGetter<SECTION_SIZE_BLOCKS> &packedGetter,
                       const UnpackedGetter<SECTION_SIZE_BLOCKS> &unpackedGetter,
                       Heightmap *statemap) -> void {
        const auto &registry = getRegistryWrapper(view.protocolVersion);
        const auto minY = static_cast<int16_t>(dimensionProperties(view.dimensionType).minY);

        const auto sectionCount = static_cast<ssize_t>(view.sectionCount);

        size_t set{};
        switch (type) {
            case HeightmapType::EXCLUDE_SKY: {
                const auto checkMinSectionY = static_cast<ssize_t>((MINIMUM_ROOF_WORLD_Y - minY) / SIDELENGTH);
                for (ssize_t i = checkMinSectionY; i < sectionCount && set < SECTION_SIZE_BLOCKS_2D; i++) {
                    const auto minLocalY = i == checkMinSectionY ? MINIMUM_ROOF_LOCAL_Y : 0;
                    const auto &section = packedGetter(i);
                    if (const auto singleValue = singleValuedSection(section, view.epoch);
                        singleValue && registry.isAir(*singleValue)) continue;

                    const auto &unpacked = unpackedGetter(i);
                    for (ssize_t z = 0; z < SIDELENGTH && set < SECTION_SIZE_BLOCKS_2D; z++) {
                        for (ssize_t x = 0; x < SIDELENGTH && set < SECTION_SIZE_BLOCKS_2D; x++) {
                            if (statemap->pixel(x, z) != NO_VALUE) continue;

                            for (ssize_t y = minLocalY; y < SIDELENGTH; y++) {
                                const auto blockState = unpacked.voxel(x, y, z);
                                const auto absY = static_cast<SegmentAtom>(SIDELENGTH * i + y);

                                if (!registry.isAir(blockState)) {
                                    statemap->pixel(x, z, absY);
                                    ++set;
                                    break;
                                }
                            }
                        }
                    }
                }
                break;
            }
            case HeightmapType::EXCLUDE_SURFACE: {
                ssize_t checkTopSectionY;
                size_t checkTopLocalY;
                switch (view.dimensionType) {
                    case DimensionType::NETHER:
                        checkTopSectionY = 7;
                        checkTopLocalY = SIDELENGTH - 5;
                        break;
                    case DimensionType::THE_END:
                        checkTopSectionY = 3;
                        checkTopLocalY = SIDELENGTH / 2;
                        break;
                    default:
                        checkTopSectionY = 6;
                        checkTopLocalY = SIDELENGTH - 1;
                        break;
                }
                for (ssize_t i = checkTopSectionY; i >= 0 && set < SECTION_SIZE_BLOCKS_2D; i--) {
                    const auto topLocalY = static_cast<ssize_t>(i == checkTopSectionY ? checkTopLocalY : SIDELENGTH - 1);
                    const auto &section = packedGetter(i);
                    if (const auto singleValue = singleValuedSection(section, view.epoch);
                        singleValue && !registry.isAir(*singleValue)) continue;

                    const auto &unpacked = unpackedGetter(i);
                    for (ssize_t z = SIDELENGTH - 1; z >= 0 && set < SECTION_SIZE_BLOCKS_2D; z--) {
                        for (ssize_t x = SIDELENGTH - 1; x >= 0 && set < SECTION_SIZE_BLOCKS_2D; x--) {
                            if (statemap->pixel(x, z) != NO_VALUE) continue;

                            for (ssize_t y = topLocalY; y >= 0; y--) {
                                const auto blockState = unpacked.voxel(x, y, z);
                                const auto absY = static_cast<SegmentAtom>(SIDELENGTH * i + y);

                                if (registry.isAir(blockState)) {
                                    statemap->pixel(x, z, absY);
                                    ++set;
                                    break;
                                }
                            }
                        }
                    }
                }
                break;
            }
            default: break;
        }
    }

}


