#pragma once

#include <utility>
#include <zvcr_utils/cli/arguments/argument_base.hpp>
#include <zvcr_utils/util/async_pixel_buffer.hpp>
#include <zvcr/dimension.hpp>

namespace zvcr {

    struct ImageFormatArgument final : Argument<ImageFormatType> {
        explicit ImageFormatArgument(ArgumentOptions<ImageFormatType> options): Argument(std::move(options)) {}

        explicit ImageFormatArgument(const Argument &other): Argument(other) {}

        [[nodiscard]]
        auto mock() const -> std::string override;

        [[nodiscard]]
        auto stringify(const ImageFormatType &value) const -> std::string override;

        [[nodiscard]]
        auto parseAll(const ArgumentParser &parser) const -> ResultMessage<std::vector<ImageFormatType>> override;

        [[nodiscard]]
        static auto create() -> ImageFormatArgument;
    };

}
