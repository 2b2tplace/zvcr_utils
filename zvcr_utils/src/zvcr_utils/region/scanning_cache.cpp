#include <zvcr_utils/region/scanning_cache.hpp>
#include <zvcr_utils/util/registry_wrapper.hpp>
#include <zvcr_utils/util/math.hpp>

namespace zvcr {
    auto getSegmentID(const int32_t absX, const int32_t absZ) -> SegmentID {
        return static_cast<int64_t>(absZ) << 32 | static_cast<int64_t>(absX) & 0xFFFFFFFF;
    }

    auto getAbsoluteSegmentCoordinate(const int32_t sc, const int32_t rc) -> int32_t {
        return rc * static_cast<int32_t>(REGION_SIDELENGTH_SEGMENTS) + sc;
    }

    auto getSegmentID(const int32_t sx, const int32_t sz, const int32_t rx, const int32_t rz) -> SegmentID {
        return getSegmentID(getAbsoluteSegmentCoordinate(sx, rx), getAbsoluteSegmentCoordinate(sz, rz));
    }

    auto SegmentCache::blockSection(const size_t index) const -> const UnpackedView<SECTION_SIZE_BLOCKS>& {
        std::call_once(flagsBlocks.at(index), [&] {
            const auto snapshot = packed->blockSections.sections.at(index).snapshotFrom(epoch);
            if (!snapshot) {
                unpackedBlocks.at(index) = std::make_shared<UnpackedView<SECTION_SIZE_BLOCKS>>(static_cast<uint8_t>(SEGMENT_SIDELENGTH_BLOCKS));
                return;
            }
            unpackedBlocks.at(index) = std::make_shared<UnpackedView<SECTION_SIZE_BLOCKS>>(static_cast<uint8_t>(SEGMENT_SIDELENGTH_BLOCKS), *snapshot);
        });
        return *unpackedBlocks.at(index);
    }

    auto SegmentCache::biomeSection(const size_t index) const -> const UnpackedView<SECTION_SIZE_BIOMES>& {
        std::call_once(flagsBiomes.at(index), [&] {
            const auto snapshot = packed->biomeSections.sections.at(index).snapshotFrom(epoch);
            if (!snapshot) {
                unpackedBiomes.at(index) = std::make_shared<UnpackedView<SECTION_SIZE_BIOMES>>(static_cast<uint8_t>(SEGMENT_SIDELENGTH_BIOMES));
                return;
            }
            unpackedBiomes.at(index) = std::make_shared<UnpackedView<SECTION_SIZE_BIOMES>>(static_cast<uint8_t>(SEGMENT_SIDELENGTH_BIOMES), *snapshot);
        });
        return *unpackedBiomes.at(index);
    }

    auto SegmentCache::view() const -> SegmentView {
        return SegmentView {
            .dimensionType = dimensionType,
            .protocolVersion = protocolVersion,
            .sectionCount = packed->sectionCount,
            .epoch = epoch
        };
    }

    auto SegmentCache::packedGetterBlocks() const -> PackedGetter<SECTION_SIZE_BLOCKS> {
        return [this](const size_t i) -> const PackedDeltaData<SECTION_SIZE_BLOCKS>& {
            return packed->blockSections.sections.at(i);
        };
    }

    auto SegmentCache::packedGetterBiomes() const -> PackedGetter<SECTION_SIZE_BIOMES> {
        return [this](const size_t i) -> const PackedDeltaData<SECTION_SIZE_BIOMES>& {
            return packed->biomeSections.sections.at(i);
        };
    }

    auto SegmentCache::unpackedGetterBlocks() const -> UnpackedGetter<SECTION_SIZE_BLOCKS> {
        return [this](const size_t i) -> const UnpackedView<SECTION_SIZE_BLOCKS>& {
            return blockSection(i);
        };
    }

    auto SegmentCache::unpackedGetterBiomes() const -> UnpackedGetter<SECTION_SIZE_BIOMES> {
        return [this](const size_t i) -> const UnpackedView<SECTION_SIZE_BIOMES>& {
            return biomeSection(i);
        };
    }

    auto SegmentCache::heightmap(const HeightmapType type, const bool excludeLiquids, const bool excludeGlass) const -> const Heightmap& {
        const auto index = static_cast<size_t>(type) + static_cast<size_t>(excludeLiquids) * (static_cast<size_t>(excludeGlass) + 1) * static_cast<size_t>(HEIGHTMAP_COUNT);
        std::call_once(flagsHeightmaps.at(index), [&] {
            unpackedHeightmaps.at(index) = std::make_shared<Heightmap>(SIDELENGTH, NO_VALUE);
            buildHeightmap(type, excludeLiquids, excludeGlass, view(), packedGetterBlocks(), unpackedGetterBlocks(), unpackedHeightmaps.at(index).get());
        });
        return *unpackedHeightmaps.at(index);
    }

    auto ScanningParameters::getLocation(const int32_t rx, const int32_t rz) const -> RegionLocation {
        return RegionLocation { rx, rz, dimensionType };
    }

    auto SegmentSupplier::get() const -> SharedSegment {
        std::call_once(flag, [&] {
            segment.emplace(supplier());
        });
        return *segment;
    }

    auto ScanningCache::CachedRegion::put(const int32_t rx, const int32_t rz, const time_t epoch) -> void {
        segmentCache.reserve(SEGMENTS_PER_REGION);
        for (uint8_t sz = 0; sz < REGION_SIDELENGTH_SEGMENTS; sz++) {
            for (uint8_t sx = 0; sx < REGION_SIDELENGTH_SEGMENTS; sx++) {
                const auto segmentID = getSegmentID(sx, sz, rx, rz);
                if (segmentCache.contains(segmentID)) continue;

                const auto &segment = region.get(sx, sz);
                if (!segment) continue;

                segmentCache[segmentID] = std::make_shared<SegmentCache>(
                    dimensionType,
                    region.protocolVersion,
                    epoch,
                    segment
                );
            }
        }
    }

    auto ScanningCache::load(const int32_t rx, const int32_t rz) -> std::shared_ptr<CachedRegion> {
        const auto location = parameters.getLocation(rx, rz);
        const auto regionID = location.toRegionID();

        if (auto cached = regionCache.get(regionID); cached != nullptr) return cached;

        for (const auto &parentDirectoryIn : parameters.sourcePaths) {
            auto readResult = readFileAt(parentDirectoryIn, location);
            if (!readResult.has_value()) continue;

            auto region = std::make_shared<CachedRegion>(parameters.dimensionType, std::move(readResult->region));
            region->put(rx, rz, parameters.epoch);

            regionCache.put(regionID, region);
            return region;
        }
        return nullptr;
    }

    auto ScanningCache::get(const RegionID regionID, const SegmentID segmentID) -> SharedSegment {
        const auto cachedRegion = regionCache.get(regionID);
        if (cachedRegion == nullptr) return nullptr;
        if (cachedRegion->segmentCache.contains(segmentID)) return cachedRegion->segmentCache.at(segmentID);

        return nullptr;
    }

    auto ScanningCache::get(const SegmentID segmentID) -> SharedSegment {
        const auto rx = floorDiv(static_cast<int>(segmentID & 0xFFFFFFFF), REGION_SIDELENGTH_SEGMENTS);
        const auto rz = floorDiv(static_cast<int>(segmentID >> 32), REGION_SIDELENGTH_SEGMENTS);
        const auto regionID = parameters.getLocation(rx, rz).toRegionID();

        if (const auto segment = get(regionID, segmentID); segment != nullptr)
            return segment;

        if (!load(rx, rz)) return nullptr;

        return get(regionID, segmentID);
    }

    auto ScanningCache::get(const int32_t sx, const int32_t sz, const int32_t rx, const int32_t rz) -> SharedSegment {
        return get(getSegmentID(sx, sz, rx, rz));
    }

    auto ScanningCache::supply(const int32_t sx, const int32_t sz, const int32_t rx, const int32_t rz) -> SegmentSupplier {
        return SegmentSupplier{[=, this] {
            return get(sx, sz, rx, rz);
        }};
    }
}
