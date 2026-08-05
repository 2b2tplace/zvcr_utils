#include <zvcr_utils/cli/arguments/image_format_argument.hpp>

namespace zvcr {
    auto ImageFormatArgument::mock() const -> std::string {
        return fmt::format("={}", options.valueMock.value_or("{png/webp}"));
    }

    auto ImageFormatArgument::stringify(const ImageFormat &value) const -> std::string {
        switch (value) {
            case ImageFormat::PNG: return "png";
            case ImageFormat::WEBP: return "webp";
            default: std::unreachable();
        }
    }

    auto ImageFormatArgument::parseAll(const ArgumentParser &parser) const -> ResultMessage<std::vector<ImageFormat>> {
        std::vector<ImageFormat> result;
        const auto [begin, end] = parser.parameterRange(options.name);
        for (auto it = begin; it != end; ++it) {
            const auto &val = it->second;

            if (val == "png") {
                result.push_back(ImageFormat::PNG);
            } else if (val == "webp") {
                result.push_back(ImageFormat::WEBP);
            } else {
                return ERR(fmt::format("Invalid image format '{}'. Valid options are: 'png' or 'webp'", val));
            }
        }
        return result;
    }

    auto ImageFormatArgument::create() -> ImageFormatArgument {
        return ImageFormatArgument {{.name = "image-format"}};
    }
}
