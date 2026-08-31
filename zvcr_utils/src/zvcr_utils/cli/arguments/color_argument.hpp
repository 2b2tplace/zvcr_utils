#pragma once

#include <utility>
#include <zvcr_utils/cli/arguments/argument_base.hpp>
#include <mc_cpp/common/color.hpp>
#include <absl/container/flat_hash_map.h>

namespace zvcr {

    inline const auto NAMED_COLORS_BY_NAME = absl::flat_hash_map<std::string, mc::RGBA> {
            {"red", mc::RGBA{255, 0, 0, 255}},
            {"green", mc::RGBA{0, 255, 0, 255}},
            {"blue", mc::RGBA{0, 0, 255, 255}},
            {"cyan", mc::RGBA{0, 255, 255, 255}},
            {"magenta", mc::RGBA{255, 0, 255, 255}},
            {"yellow", mc::RGBA{255, 255, 0, 255}},
            {"white", mc::RGBA{255, 255, 255, 255}},
            {"black", mc::RGBA{0, 0, 0, 255}},
            {"gray", mc::RGBA{127, 127, 127, 255}},
            {"transparent", mc::RGBA{0, 0, 0, 0}},
    };

    inline const auto NAMED_COLORS_BY_COLOR = absl::flat_hash_map<mc::RGBA, std::string> {
            {mc::RGBA{255, 0, 0, 255}, "red"},
            {mc::RGBA{0, 255, 0, 255}, "green"},
            {mc::RGBA{0, 0, 255, 255}, "blue"},
            {mc::RGBA{0, 255, 255, 255}, "cyan"},
            {mc::RGBA{255, 0, 255, 255}, "magenta"},
            {mc::RGBA{255, 255, 0, 255}, "yellow"},
            {mc::RGBA{255, 255, 255, 255}, "white"},
            {mc::RGBA{0, 0, 0, 255}, "black"},
            {mc::RGBA{127, 127, 127, 255}, "gray"},
            {mc::RGBA{0, 0, 0, 0}, "transparent"},
        };

    struct ColorArgument final : Argument<mc::RGBA> {
        explicit ColorArgument(ArgumentOptions<mc::RGBA> options): Argument(std::move(options)) {}

        explicit ColorArgument(const Argument &other): Argument(other) {}

        [[nodiscard]]
        static auto parseHexDigit(uint8_t c) -> ResultMessage<uint8_t>;

        [[nodiscard]]
        static auto parseHexColorComponent(uint8_t c1, uint8_t c2) -> ResultMessage<uint8_t>;

        [[nodiscard]]
        static auto parseColor(const std::string &val) -> ResultMessage<mc::RGBA>;

        [[nodiscard]]
        auto mock() const -> std::string override;

        [[nodiscard]]
        auto stringify(const mc::RGBA &value) const -> std::string override;

        [[nodiscard]]
        auto parseAll(const ArgumentParser &parser) const -> ResultMessage<std::vector<mc::RGBA>> override;

        [[nodiscard]]
        static auto create(std::string name = "color") -> ColorArgument;
    };

}
