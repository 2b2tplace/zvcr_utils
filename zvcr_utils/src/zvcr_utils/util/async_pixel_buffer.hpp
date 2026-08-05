#pragma once

#include <atomic>
#include <vector>
#include <filesystem>
#include <mc_cpp/common/color.hpp>
#include <zvcr_utils/types.hpp>

namespace zvcr {

    namespace fs = std::filesystem;
    using mc::RGBA;

    enum class ImageFormat {
        PNG,
        WEBP
    };

    class AsyncImageBuffer {
    public:
        AsyncImageBuffer() = default;

        explicit AsyncImageBuffer(uint32_t width, uint32_t height, RGBA fill = {0, 0, 0, 0});

        AsyncImageBuffer(const AsyncImageBuffer &img): width_(img.width_), height_(img.height_), pixels(img.pixels), defaultFill(img.defaultFill) {}

        auto clear() -> void;

        auto fill(const RGBA &fill) -> void;

        [[nodiscard]]
        auto width() const -> uint32_t;

        [[nodiscard]]
        auto height() const -> uint32_t;

        [[nodiscard]]
        auto dirty() const -> bool;

        [[nodiscard]]
        auto bilinearSample(uint32_t x0, uint32_t y0) const -> RGBA;

        auto getPixel(uint32_t x, uint32_t y, RGBA &out) const -> bool;

        [[nodiscard]]
        auto getPixel(uint32_t x, uint32_t y) const -> RGBA;

        auto setPixel(uint32_t x, uint32_t y, const RGBA &c) -> bool;

        auto setPixelOrThrow(uint32_t x, uint32_t y, const RGBA &c) -> void;

        [[nodiscard]]
        auto inBounds(uint32_t x, uint32_t y) const -> bool;

        [[nodiscard]]
        auto data() const -> const std::vector<uint8_t>&;

        [[nodiscard]]
        auto data() -> std::vector<uint8_t>&;

        template<ImageFormat F>
        [[nodiscard]]
        static auto load(fs::path path) -> ResultMessage<AsyncImageBuffer> {
            if constexpr (F == ImageFormat::WEBP)
                return loadWebP(path.replace_extension(".webp"));

            return loadPNG(path.replace_extension(".png"));
        }

        template<ImageFormat F>
        [[nodiscard]]
        auto save(const fs::path &path) const -> ErrorMessage {
            return save(F, path);
        }

        [[nodiscard]]
        auto save(const ImageFormat format, fs::path path) const -> ErrorMessage {
            if (format == ImageFormat::WEBP)
                return saveWebPLossless(path.replace_extension(".webp"));

            return savePNG(path.replace_extension(".png"));
        }

        [[nodiscard]]
        static auto loadPNG(const fs::path &path) -> ResultMessage<AsyncImageBuffer>;

        [[nodiscard]]
        auto savePNG(const fs::path &path) const -> ErrorMessage;

        [[nodiscard]]
        static auto loadWebP(const fs::path &path) -> ResultMessage<AsyncImageBuffer>;

        [[nodiscard]]
        auto saveWebP(const fs::path &path, float quality = 90.0f) const -> ErrorMessage;

        [[nodiscard]]
        auto saveWebPLossless(const fs::path &path) const -> ErrorMessage;

    private:
        [[nodiscard]]
        auto index(uint32_t x, uint32_t y) const -> size_t;

        [[nodiscard]]
        static auto writeWebPFile(const fs::path &path, uint8_t *outData, size_t outSize) -> ErrorMessage;

        std::atomic_bool markedDirty{};
        uint32_t width_ = 0, height_ = 0;
        std::vector<uint8_t> pixels;
        RGBA defaultFill{};
    };
}