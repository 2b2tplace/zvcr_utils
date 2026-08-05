#include <zvcr_utils/cli/arguments/color_argument.hpp>

namespace zvcr {
    auto ColorArgument::mock() const -> std::string {
        return fmt::format("={}", options.valueMock.value_or("{#RRGGBB/#RRGGBBAA/R,G,B/R,G,B,A/named_color}"));
    }

    auto ColorArgument::stringify(const mc::RGBA &value) const -> std::string {
        if (NAMED_COLORS_BY_COLOR.contains(value))
            return NAMED_COLORS_BY_COLOR.at(value);

        if (value[3] == 255)
            return fmt::format("({}, {}, {})", value[0], value[1], value[2]);

        return fmt::format("({}, {}, {}, {})", value[0], value[1], value[2], value[3]);
    }

    auto ColorArgument::parseHexDigit(const uint8_t c) -> ResultMessage<uint8_t> {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;

        return ERR(fmt::format("Invalid hex digit: {}. Expected in the range 0-F", static_cast<char>(c)));
    }

    auto ColorArgument::parseHexColorComponent(const uint8_t c1, const uint8_t c2) -> ResultMessage<uint8_t> {
        return TRY(parseHexDigit(c1)) << 4 | TRY(parseHexDigit(c2));
    }

    auto ColorArgument::parseAll(const ArgumentParser &parser) const -> ResultMessage<std::vector<mc::RGBA>> {
        std::vector<mc::RGBA> result;
        const auto [begin, end] = parser.parameterRange(options.name);
        for (auto it = begin; it != end; ++it) {
            const auto &val = it->second;

            if (val.starts_with("#")) {
                if (val.length() != 7 && val.length() != 9)
                    return ERR(fmt::format("Invalid hex color code: {}. Expected format: #RRGGBB or #RRGGBBAA", val));

                const auto r = TRY(parseHexColorComponent(val[1], val[2]));
                const auto g = TRY(parseHexColorComponent(val[3], val[4]));
                const auto b = TRY(parseHexColorComponent(val[5], val[6]));
                const auto a = val.length() == 9 ? TRY(parseHexColorComponent(val[7], val[8])) : static_cast<uint8_t>(0xFF);
                result.push_back({r, g, b, a});
                continue;
            }
            if (NAMED_COLORS_BY_NAME.contains(val)) {
                result.push_back(NAMED_COLORS_BY_NAME.at(val));
                continue;
            }
            if (!val.contains(','))
                return ERR(fmt::format("Unrecognized color: {}", val));

            std::vector<uint8_t> colorVector;
            colorVector.reserve(4);

            std::stringstream ss(val);
            std::string token;

            while (std::getline(ss, token, ',')) {
                try {
                    colorVector.push_back(static_cast<uint8_t>(std::clamp(std::stoi(token), 0, 255)));
                } catch (const std::runtime_error &e) {
                    return ERR(fmt::format("Invalid coordinates in position: {}", e.what()));
                }
            }
            if (colorVector.size() != 3 && colorVector.size() != 4)
                return ERR("Invalid RGB/RGBA color provided, expected 3 or 4 color component values.");

            if (colorVector.size() == 3)
                colorVector.push_back(0xFF);

            result.push_back({colorVector[0], colorVector[1], colorVector[2], colorVector[3]});
        }
        return result;
    }

    auto ColorArgument::create(std::string name) -> ColorArgument {
        return ColorArgument {{.name = std::move(name)}};
    }
}
