#include <zvcr_utils/cli/arguments/image_format_argument.hpp>

namespace zvcr {
    auto ImageFormatArgument::mock() const -> std::string {
        return fmt::format("={}", options.valueMock.value_or("{png/webp}"));
    }

    auto ImageFormatArgument::stringify(const ImageFormatType &value) const -> std::string {
        switch (value) {
            case ImageFormatType::PNG: return "png";
            case ImageFormatType::WEBP: return "webp";
            default: std::unreachable();
        }
    }

    auto ImageFormatArgument::parseAll(const ArgumentParser &parser) const -> ResultMessage<std::vector<ImageFormatType>> {
        std::vector<ImageFormatType> result;
        const auto [begin, end] = parser.parameterRange(options.name);
        for (auto it = begin; it != end; ++it) {
            const auto &val = it->second;

            if (val == "png") {
                result.push_back(ImageFormatType::PNG);
            } else if (val == "webp") {
                result.push_back(ImageFormatType::WEBP);
            } else {
                return ERR(fmt::format("Invalid image format '{}'. Valid options are: 'png' or 'webp'", val));
            }
        }
        return result;
    }

    auto ImageFormatArgument::parseFormat(const ArgumentParser &parser, const bool webpByDefault,
                                          const FlagArgument &lossyWebpArg,
                                          const GenericArgument<float> &webpQualityArg) const -> ResultMessage<ImageFormat> {
        const auto lossyWebP = TRY(lossyWebpArg.get(parser));
        const auto webp = lossyWebP
                        ? ImageFormat{formats::LossyWebP{TRY(webpQualityArg.get(parser))}}
                        : ImageFormat{formats::LosslessWebP{}};

        if (const auto imageFormatType = TRY(parse(parser)); imageFormatType) {
            return *imageFormatType == ImageFormatType::PNG ? formats::PNG{} : webp;
        }
        return webpByDefault ? webp : formats::PNG{};
    }

    auto ImageFormatArgument::create() -> ImageFormatArgument {
        return ImageFormatArgument {{.name = "image-format"}};
    }
}
