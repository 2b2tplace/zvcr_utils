#pragma once

#include <utility>
#include <zvcr_utils/util/lru_cache.hpp>
#include <zvcr_utils/util/registry_wrapper.hpp>
#include <zvcr_utils/region/heightmap.hpp>
#include <zvcr/definitions.hpp>
#include <zvcr/io/file_location.hpp>
#include <zvcr/region/segment.hpp>
#include <zvcr/io/serialize/deserialize.hpp>
#include <absl/container/flat_hash_map.h>

namespace zvcr {

    namespace fs = std::filesystem;

    using SegmentID = uint64_t;

    [[nodiscard]]
    auto getSegmentID(int32_t absX, int32_t absZ) -> SegmentID;

    [[nodiscard]]
    auto getAbsoluteSegmentCoordinate(int32_t sc, int32_t rc) -> int;

    [[nodiscard]]
    auto getSegmentID(int32_t sx, int32_t sz, int32_t rx, int32_t rz) -> SegmentID;

    struct SegmentCache {
        DimensionType dimensionType;
        uint16_t protocolVersion;
        time_t epoch;
        std::shared_ptr<Segment> packed;

        auto view() const -> SegmentView;

        auto packedGetterBlocks() const -> PackedGetter<SECTION_SIZE_BLOCKS>;

        auto packedGetterBiomes() const -> PackedGetter<SECTION_SIZE_BIOMES>;

        auto unpackedGetterBlocks() const -> UnpackedGetter<SECTION_SIZE_BLOCKS>;

        auto unpackedGetterBiomes() const -> UnpackedGetter<SECTION_SIZE_BIOMES>;

        auto blockSection(size_t index) const -> const UnpackedView<SECTION_SIZE_BLOCKS>&;

        auto biomeSection(size_t index) const -> const UnpackedView<SECTION_SIZE_BIOMES>&;

        auto heightmap(HeightmapType type, bool excludeLiquids, bool excludeGlass) const -> const Heightmap&;

        mutable std::array<std::once_flag, 4 * HEIGHTMAP_COUNT> flagsHeightmaps;
        mutable std::array<std::once_flag, MAX_SECTION_COUNT> flagsBlocks;
        mutable std::array<std::once_flag, MAX_SECTION_COUNT> flagsBiomes;

        mutable std::array<std::shared_ptr<Heightmap>, 4 * HEIGHTMAP_COUNT> unpackedHeightmaps;
        mutable std::array<std::shared_ptr<UnpackedView<SECTION_SIZE_BLOCKS>>, MAX_SECTION_COUNT> unpackedBlocks;
        mutable std::array<std::shared_ptr<UnpackedView<SECTION_SIZE_BIOMES>>, MAX_SECTION_COUNT> unpackedBiomes;
    };

    using SharedSegment = std::shared_ptr<SegmentCache>;

    struct ScanningParameters {
        std::vector<fs::path> sourcePaths;
        DimensionType dimensionType;
        time_t epoch{time(nullptr)};
        size_t threads{std::thread::hardware_concurrency() / 2};
        size_t regionCacheCapacity{32};

        [[nodiscard]]
        auto getLocation(int32_t rx, int32_t rz) const -> RegionLocation;
    };

    class SegmentSupplier {
        using Supplier = std::function<auto() -> SharedSegment>;

        mutable std::once_flag flag;
        mutable result::Option<SharedSegment> segment;
        Supplier supplier;

    public:
        explicit SegmentSupplier(Supplier supplier): supplier(std::move(supplier)) {}

        auto get() const -> SharedSegment;
    };

    class ScanningCache {
    public:
        struct CachedRegion {
            DimensionType dimensionType;
            Region region;
            absl::flat_hash_map<SegmentID, SharedSegment> segmentCache;

            auto put(int32_t rx, int32_t rz, time_t epoch) -> void;
        };

        LRUCache<RegionID, CachedRegion> regionCache;
        ScanningParameters parameters;

        explicit ScanningCache(ScanningParameters parameters):
            regionCache(parameters.regionCacheCapacity),
            parameters(std::move(parameters)) {}

        auto load(int32_t rx, int32_t rz) -> std::shared_ptr<CachedRegion>;

        [[nodiscard]]
        auto get(RegionID regionID, SegmentID segmentID) -> SharedSegment;

        [[nodiscard]]
        auto get(SegmentID segmentID) -> SharedSegment;

        [[nodiscard]]
        auto get(int32_t sx, int32_t sz, int32_t rx, int32_t rz) -> SharedSegment;

        [[nodiscard]]
        auto supply(int32_t sx, int32_t sz, int32_t rx, int32_t rz) -> SegmentSupplier;
    };

}
