#include <zvcr_utils/region/scanning_context.hpp>
#include <zvcr_utils/util/math.hpp>

namespace zvcr {
    auto getAdjacentIndex(const int32_t adjX, const int32_t adjZ) -> size_t {
        const auto adjIndexX = static_cast<size_t>(adjX < 0 ? 0 : adjX > 0 ? 2 : 1);
        const auto adjIndexZ = static_cast<size_t>(adjZ < 0 ? 0 : adjZ > 0 ? 2 : 1);

        return 3 * adjIndexZ + adjIndexX;
    }

    auto getAdjacentIndex(int32_t *localBlockX, int32_t *localBlockZ, const uint8_t sidelength) -> size_t {
        const auto adjIndexX = static_cast<size_t>(*localBlockX < 0 ? 0 : *localBlockX > sidelength - 1 ? 2 : 1);
        const auto adjIndexZ = static_cast<size_t>(*localBlockZ < 0 ? 0 : *localBlockZ > sidelength - 1 ? 2 : 1);

        *localBlockX = mod(*localBlockX, sidelength);
        *localBlockZ = mod(*localBlockZ, sidelength);

        return 3 * adjIndexZ + adjIndexX;
    }

    auto getAdjacentSegment(const AdjacentSegments &adj, int32_t *localBx, int32_t *localBz, const uint8_t sidelength) -> SharedSegment {
        return adj[getAdjacentIndex(localBx, localBz, sidelength)].get();
    }

    auto getAdjacentSegmentOpt(const AdjacentSegments &adj, int32_t *localX, int32_t *localZ, const uint8_t sidelength) -> SharedSegment {
        if (*localX < -sidelength || *localX >= 2 * sidelength
            || *localZ < -sidelength || *localZ >= 2 * sidelength)
            return nullptr;

        return getAdjacentSegment(adj, localX, localZ, sidelength);
    }

    auto getBlock(const AdjacentSegments &adj, int32_t localX, const uint16_t y, int32_t localZ) -> result::Option<SegmentAtom> {
        const auto &segment = getAdjacentSegmentOpt(adj, &localX, &localZ, SEGMENT_SIDELENGTH_BLOCKS);
        if (!segment || y / SEGMENT_SIDELENGTH_BLOCKS > segment->packed->sectionCount) return result::None;

        return segment->blockSection(y / SEGMENT_SIDELENGTH_BLOCKS)
                .voxel(localX, y % SEGMENT_SIDELENGTH_BLOCKS, localZ);
    }

    auto getBiome(const AdjacentSegments &adj, int32_t localX, uint16_t y, int32_t localZ) -> result::Option<SegmentAtom> {
        localX /= SEGMENT_SIDELENGTH_BIOMES;
        localZ /= SEGMENT_SIDELENGTH_BIOMES;
        y /= SEGMENT_SIDELENGTH_BIOMES;

        const auto &segment = getAdjacentSegmentOpt(adj, &localX, &localZ, SEGMENT_SIDELENGTH_BIOMES);
        if (!segment || y / SEGMENT_SIDELENGTH_BIOMES > segment->packed->sectionCount) return result::None;

        return segment->biomeSection(y / SEGMENT_SIDELENGTH_BIOMES)
                .voxel(localX, y % SEGMENT_SIDELENGTH_BIOMES, localZ);
    }

    auto ScanningContext::applyScanFunction(const ScannedOrder order, const int32_t sx, const int32_t sz,
                                            const int32_t rx, const int32_t rz,
                                            const SegmentScanFunction &scanFunction) -> void {
        const auto segment = cache.get(sx, sz, rx, rz);
        if (!segment) return;

        scanFunction(order, sx, sz, rx, rz, segment);
    }

    auto ScanningContext::applyScanFunction(const ScannedOrder order, const int32_t sx, const int32_t sz,
                                            const int32_t rx, const int32_t rz,
                                            const AdjScanFunction &scanFunction) -> void {
        auto segment = cache.get(sx, sz, rx, rz);
        if (!segment) return;

        const AdjacentSegments adj = {
            cache.supply(sx - 1, sz - 1, rx, rz),
            cache.supply(sx,     sz - 1, rx, rz),
            cache.supply(sx + 1, sz - 1, rx, rz),
            cache.supply(sx - 1, sz,     rx, rz),
            SegmentSupplier{[segment] { return segment; }},
            cache.supply(sx + 1, sz,     rx, rz),
            cache.supply(sx - 1, sz + 1, rx, rz),
            cache.supply(sx,     sz + 1, rx, rz),
            cache.supply(sx + 1, sz + 1, rx, rz),
        };
        scanFunction(order, sx, sz, rx, rz, segment, adj);
    }
}
