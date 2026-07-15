#pragma once

#include <functional>
#include <zvcr_utils/util/thread_pool.hpp>
#include <zvcr_utils/util/progress.hpp>
#include <zvcr_utils/region/scanning_cache.hpp>
#include <zvcr_utils/region/region_iterator.hpp>
#include <zvcr/definitions.hpp>

namespace zvcr {

    enum Adjacency {
        NORTHWEST = 0,
        NORTH,
        NORTHEAST,
        WEST,
        THIS,
        EAST,
        SOUTHWEST,
        SOUTH,
        SOUTHEAST
    };

    enum class Direction {
        ABOVE,
        BELOW,
        NORTH,
        SOUTH,
        WEST,
        EAST,
        THIS
    };

    enum ScannedOrder : uint8_t {
        ANY = 0b00,
        FIRST = 0b01,
        LAST = 0b10,
        FIRST_AND_LAST = 0b11
    };

    constexpr auto isFirst(const ScannedOrder order) -> bool {
        return (order & FIRST) != 0;
    }

    constexpr auto isLast(const ScannedOrder order) -> bool {
        return (order & LAST) != 0;
    }

    static const auto FACING_FROM_STRING = std::unordered_map<std::string, Direction> {
        {"up", Direction::ABOVE},
        {"down", Direction::BELOW},
        {"north", Direction::NORTH},
        {"south", Direction::SOUTH},
        {"west", Direction::WEST},
        {"east", Direction::EAST}
    };

    using AdjacentSegments = std::array<SegmentSupplier, 9>;

    [[nodiscard]]
    auto getAdjacentIndex(int32_t adjX, int32_t adjZ) -> size_t;

    [[nodiscard]]
    auto getAdjacentIndex(int32_t *localBlockX, int32_t *localBlockZ, uint8_t sidelength) -> size_t;

    [[nodiscard]]
    auto getAdjacentSegment(const AdjacentSegments &adj, int32_t *localBx, int32_t *localBz, uint8_t sidelength) -> SharedSegment;

    [[nodiscard]]
    auto getAdjacentSegmentOpt(const AdjacentSegments &adj, int32_t *localX, int32_t *localZ, uint8_t sidelength) -> SharedSegment;

    auto getBlock(const AdjacentSegments &adj, int32_t localX, uint16_t y, int32_t localZ) -> result::Option<SegmentAtom>;

    auto getBiome(const AdjacentSegments &adj, int32_t localX, uint16_t y, int32_t localZ) -> result::Option<SegmentAtom>;

    constexpr auto offsetX(const Direction direction) -> int32_t {
        switch (direction) {
            case Direction::WEST: return -1;
            case Direction::EAST: return 1;
            default: return 0;
        }
    }

    constexpr auto offsetZ(const Direction direction) -> int32_t {
        switch (direction) {
            case Direction::NORTH: return -1;
            case Direction::SOUTH: return 1;
            default: return 0;
        }
    }

    constexpr auto offsetY(const Direction direction) -> int32_t {
        switch (direction) {
            case Direction::BELOW: return -1;
            case Direction::ABOVE: return 1;
            default: return 0;
        }
    }

    class ScanningContext {
        template<typename... ScanParams>
        using ScanFunction = std::function<void(ScannedOrder order, int32_t sx, int32_t sz, int32_t rx, int32_t rz, ScanParams...)>;

    public:
        using AdjScanFunction = ScanFunction<SharedSegment, const AdjacentSegments&>;
        using SegmentScanFunction = ScanFunction<SharedSegment>;

        ScanningCache cache;

        explicit ScanningContext(const ScanningParameters &parameters):
            cache(parameters) {}

        static auto initializeProgress(const RegionSource &source, Progress &progress) -> void {
            progress.current = 0;
            progress.total = source.size() * SEGMENTS_PER_REGION;
        }

        template<typename ScanFn>
        auto scan(const RegionSource &source, const ScanFn &function, Progress *progress = nullptr, const bool async = true) -> void {
            if (async) scanAsync(source, function, progress);
            else scanSync(source, function, progress);
        }

        template<typename ScanFn>
        auto scanAsync(const RegionSource &source, const ScanFn &function, Progress *progress = nullptr) -> void {
            ThreadPool pool{cache.parameters.threads};
            if (progress)
                initializeProgress(source, *progress);

            for (const auto [rx, rz] : source) {
                pool.enqueue([this, rx, rz, function, progress] {
                    scanRegion(rx, rz, function);
                    if (progress)
                        progress->current += SEGMENTS_PER_REGION;
                });
            }
        }

        template<typename ScanFn>
        auto scanSync(const RegionSource &source, const ScanFn &function, Progress *progress = nullptr) -> void {
            if (progress)
                initializeProgress(source, *progress);

            for (const auto [rx, rz] : source) {
                scanRegion(rx, rz, function);
                if (progress)
                    progress->current += SEGMENTS_PER_REGION;
            }
        }

        template<typename ScanFn>
        auto scanRegion(const int32_t rx, const int32_t rz, const ScanFn &function) -> void {
            const auto cachedRegion = cache.load(rx, rz);

            auto lastSegmentCoords = RegionCoordinates{};
            auto firstSegmentCoords = RegionCoordinates{};
            bool hasFirst{};
            for (int32_t sx = 0; sx < REGION_SIDELENGTH_SEGMENTS; sx++) {
                for (int32_t sz = 0; sz < REGION_SIDELENGTH_SEGMENTS; sz++) {
                    if (!cache.get(sx, sz, rx, rz)) continue;

                    if (!hasFirst) {
                        firstSegmentCoords = RegionCoordinates{sx, sz};
                        hasFirst = true;
                    }
                    lastSegmentCoords = RegionCoordinates{sx, sz};
                }
            }
            for (int32_t sx = 0; sx < REGION_SIDELENGTH_SEGMENTS; sx++) {
                for (int32_t sz = 0; sz < REGION_SIDELENGTH_SEGMENTS; sz++) {
                    const auto last = sx == lastSegmentCoords.rx && sz == lastSegmentCoords.rz;
                    const auto first = sx == firstSegmentCoords.rx && sz == firstSegmentCoords.rz;
                    const auto order = static_cast<ScannedOrder>(last << 1 | first);

                    applyScanFunction(order, sx, sz, rx, rz, function);
                }
            }
        }

    private:
        auto applyScanFunction(ScannedOrder order, int32_t sx, int32_t sz, int32_t rx, int32_t rz, const SegmentScanFunction &scanFunction) -> void;
        auto applyScanFunction(ScannedOrder order, int32_t sx, int32_t sz, int32_t rx, int32_t rz, const AdjScanFunction &scanFunction) -> void;
    };

}
