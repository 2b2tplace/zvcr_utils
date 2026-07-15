#pragma once

#include <functional>
#include <zvcr/region/paletted_delta_data.hpp>
#include <zvcr/dimension.hpp>

namespace zvcr {

    template<size_t unpackedSize>
    using PackedGetter = std::function<auto(size_t) -> const PackedDeltaData<unpackedSize>&>;

    template<size_t unpackedSize>
    using UnpackedGetter = std::function<auto(size_t) -> UnpackedView<unpackedSize>>;

    struct SegmentView {
        DimensionType dimensionType;
        uint16_t protocolVersion;
        size_t sectionCount;
        time_t epoch;
    };

}
