#pragma once

#include <memory>
#include <vector>
#include <absl/container/btree_map.h>
#include <zvcr/region/paletted_delta_data.hpp>
#include <zvcr/io/file_type.hpp>
#include <zvcr_utils/util/registry_wrapper.hpp>

namespace zvcr {

    template<size_t unpackedSize>
    auto unpackAllSegmentSnapshots(const PackedDeltaData<unpackedSize> &deltaData,
                                   absl::btree_map<time_t, UnpackedData<unpackedSize>> &snapshots,
                                   const UnpackedData<unpackedSize> &emptySnapshot,
                                   const result::Option<time_t> fallbackTimestamp) -> void {
        const auto latestPacked = deltaData.latestSnapshot();
        if (!latestPacked) {
            if (fallbackTimestamp) snapshots.try_emplace(*fallbackTimestamp, emptySnapshot);
            return;
        }
        auto snapshot = latestPacked->get().data.unpack();
        snapshots[latestPacked->get().timestamp] = snapshot;

        bool first = true;
        for (const auto& [sectionData, deltaTimestamp] : deltaData.reverseDeltas) {
            if (first) {
                first = false;
                continue;
            }
            const auto unpacked = sectionData.unpack();
            for (size_t j = 0; j < unpackedSize; ++j) {
                if (const auto state = unpacked[j]; state != STATE_UNCHANGED)
                    snapshot[j] = state;
            }
            snapshots[deltaTimestamp] = snapshot;
        }
    }

    template<size_t unpackedSize>
    auto insertAllSegmentSnapshots(const absl::btree_map<time_t, UnpackedData<unpackedSize>> &unpackedSnapshots,
                                   PackedDeltaData<unpackedSize> &mergedData) -> bool {
        bool success{};
        for (const auto &[timestamp, snapshot] : unpackedSnapshots) {
            const auto blockSnapshotResult = mergedData.insertSnapshot(PackedSnapshot{
                .data = PackedData<unpackedSize>::pack(snapshot),
                .timestamp = timestamp
            });
            if (blockSnapshotResult)
                success = true;
        }
        return success;
}

    auto mergeSegments(const std::vector<std::shared_ptr<Segment>> &sources, const RegistryWrapper &registry,
                       DimensionType dimensionType) -> std::shared_ptr<Segment>;

    auto mergeSegments(const std::vector<Region> &sources, Region &out, const RegistryWrapper &registry,
                       uint8_t x, uint8_t z, DimensionType dimensionType) -> bool;

}
