#include <zvcr_utils/util/async_pixel_buffer.hpp>
#include <atomic>
#include <cstring>
#include <fstream>
#include <webp/decode.h>
#include <webp/encode.h>
#include <png.h>

namespace zvcr {
    AsyncImageBuffer::AsyncImageBuffer(const uint32_t width, const uint32_t height, const RGBA fill):
        width_(width), height_(height), pixels(static_cast<size_t>(width) * height * 4, 0), defaultFill(fill) {
        for (uint32_t y = 0; y < height; y++) {
            for (uint32_t x = 0; x < width; x++) {
                setPixel(x, y, fill);
            }
        }
    }

    auto AsyncImageBuffer::clear() -> void {
        fill(defaultFill);
        markedDirty.store(false, std::memory_order_relaxed);
    }

    auto AsyncImageBuffer::fill(const RGBA &fill) -> void {
        for (uint32_t y = 0; y < height_; y++) {
            for (uint32_t x = 0; x < width_; x++) {
                setPixel(x, y, fill);
            }
        }
    }


    auto AsyncImageBuffer::width() const -> uint32_t {
        return width_;
    }

    auto AsyncImageBuffer::height() const -> uint32_t {
        return height_;
    }

    auto AsyncImageBuffer::dirty() const -> bool {
        return markedDirty;
    }

    auto AsyncImageBuffer::bilinearSample(const uint32_t x0, const uint32_t y0) const -> RGBA {
        const auto x1 = std::min(x0 + 1, width_ - 1);
        const auto y1 = std::min(y0 + 1, height_ - 1);

        RGBA c00{}, c10{}, c01{}, c11{};
        getPixel(x0, y0, c00);
        getPixel(x1, y0, c10);
        getPixel(x0, y1, c01);
        getPixel(x1, y1, c11);

        return RGBA {
            static_cast<uint8_t>((static_cast<int>(c00[0]) + static_cast<int>(c10[0]) + static_cast<int>(c01[0]) + static_cast<int>(c11[0])) / 4),
            static_cast<uint8_t>((static_cast<int>(c00[1]) + static_cast<int>(c10[1]) + static_cast<int>(c01[1]) + static_cast<int>(c11[1])) / 4),
            static_cast<uint8_t>((static_cast<int>(c00[2]) + static_cast<int>(c10[2]) + static_cast<int>(c01[2]) + static_cast<int>(c11[2])) / 4),
            static_cast<uint8_t>((static_cast<int>(c00[3]) + static_cast<int>(c10[3]) + static_cast<int>(c01[3]) + static_cast<int>(c11[3])) / 4)
        };
    }

    static std::atomic_ref<uint32_t> pixelReference(std::vector<uint8_t> &pixels, const size_t i) {
        return std::atomic_ref(*reinterpret_cast<uint32_t*>(&pixels[i]));
    }

    auto AsyncImageBuffer::getPixel(const uint32_t x, const uint32_t y, RGBA &out) const -> bool {
        if (!inBounds(x, y)) return false;

        const auto packed = pixelReference(const_cast<std::vector<uint8_t>&>(pixels), index(x, y)).load(std::memory_order_relaxed);
        std::memcpy(&out, &packed, sizeof(packed));
        return true;
    }

    auto AsyncImageBuffer::getPixel(const uint32_t x, const uint32_t y) const -> RGBA {
        RGBA c{};
        if (!getPixel(x, y, c))
            throw std::out_of_range("getPixel out of bounds");

        return c;
    }
    auto AsyncImageBuffer::setPixel(const uint32_t x, const uint32_t y, const RGBA &c) -> bool {
        if (!inBounds(x, y)) return false;

        uint32_t packed;
        std::memcpy(&packed, &c, sizeof(packed));

        pixelReference(pixels, index(x, y)).store(packed, std::memory_order_relaxed);
        markedDirty.store(true, std::memory_order_relaxed);
        return true;
    }

    auto AsyncImageBuffer::setPixelOrThrow(const uint32_t x, const uint32_t y, const RGBA &c) -> void {
        if (!setPixel(x, y, c))
            throw std::out_of_range("setPixel out of bounds");
    }

    auto AsyncImageBuffer::inBounds(const uint32_t x, const uint32_t y) const -> bool {
        return x < width_ && y < height_;
    }

    auto AsyncImageBuffer::data() const -> const std::vector<uint8_t>& {
        return pixels;
    }

    auto AsyncImageBuffer::data() -> std::vector<uint8_t>& {
        return pixels;
    }

    auto AsyncImageBuffer::load(const bool webp, fs::path path) -> ResultMessage<AsyncImageBuffer> {
        if (webp)
            return loadWebP(path.replace_extension(".webp"));

        return loadPNG(path.replace_extension(".png"));
    }

    auto AsyncImageBuffer::save(const ImageFormat &format, fs::path path) const -> ErrorMessage {
        if (std::holds_alternative<formats::PNG>(format))
            return savePNG(path.replace_extension(".png"));
        if (std::holds_alternative<formats::LosslessWebP>(format))
            return saveWebPLossless(path.replace_extension(".webp"));
        if (std::holds_alternative<formats::LossyWebP>(format))
            return saveWebP(path.replace_extension(".webp"), std::get<formats::LossyWebP>(format).quality * 100.0f);

        return ERR("Unsupported file format");
    }

    auto AsyncImageBuffer::loadPNG(const fs::path &path) -> ResultMessage<AsyncImageBuffer> {
        auto* fp = std::fopen(path.string().c_str(), "rb");
        if (!fp) return ERR("Failed to open PNG file: " + path.string());

        auto png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
        if (!png) {
            std::fclose(fp);
            return ERR("png_create_read_struct failed");
        }
        auto info = png_create_info_struct(png);
        if (!info) {
            png_destroy_read_struct(&png, nullptr, nullptr);
            std::fclose(fp);
            return ERR("png_create_info_struct failed");
        }
        if (_setjmp(*png_set_longjmp_fn(png, longjmp, sizeof(jmp_buf)))) {
            png_destroy_read_struct(&png, &info, nullptr);
            std::fclose(fp);
            return ERR("Error reading PNG file");
        }
        png_init_io(png, fp);
        png_read_info(png, info);

        png_uint_32 w, h;
        int bit_depth, color_type, interlace, comp, filter;
        png_get_IHDR(png, info, &w, &h, &bit_depth, &color_type, &interlace, &comp, &filter);

        if (bit_depth == 16)
            png_set_strip_16(png);

        if (color_type == PNG_COLOR_TYPE_PALETTE)
            png_set_palette_to_rgb(png);

        if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8)
            png_set_expand_gray_1_2_4_to_8(png);

        if (!(color_type & PNG_COLOR_MASK_ALPHA))
            png_set_add_alpha(png, 0xFF, PNG_FILLER_AFTER);

        if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
            png_set_gray_to_rgb(png);

        png_read_update_info(png, info);
        AsyncImageBuffer image(w, h);
        {
            image.pixels.assign(static_cast<size_t>(w) * h * 4, 0);
            std::vector<png_bytep> rows(h);
            for (png_uint_32 y = 0; y < h; ++y) {
                rows[y] = &image.pixels[static_cast<size_t>(y) * w * 4];
            }
            png_read_image(png, rows.data());
        }
        png_destroy_read_struct(&png, &info, nullptr);
        std::fclose(fp);
        return image;
    }

    auto AsyncImageBuffer::savePNG(const fs::path &path) const -> ErrorMessage {
        auto png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
        if (!png) return ERR("png_create_write_struct failed");

        auto info = png_create_info_struct(png);
        if (!info) {
            png_destroy_write_struct(&png, nullptr);
            return ERR("png_create_info_struct failed");
        }
        auto* fp = std::fopen(path.string().c_str(), "wb");
        if (!fp) {
            png_destroy_write_struct(&png, &info);
            return ERR("Failed to open for write: " + path.string());
        }
        if (_setjmp(*png_set_longjmp_fn(png, longjmp, sizeof(jmp_buf)))) {
            png_destroy_write_struct(&png, &info);
            std::fclose(fp);
            return ERR("Error writing PNG file");
        }
        png_init_io(png, fp);
        png_set_IHDR(png, info, width_, height_, 8,
                     PNG_COLOR_TYPE_RGBA,
                     PNG_INTERLACE_NONE,
                     PNG_COMPRESSION_TYPE_DEFAULT,
                     PNG_FILTER_TYPE_DEFAULT
        );
        png_write_info(png, info);

        std::vector<png_bytep> rows(height_);

        for (uint32_t y = 0; y < height_; y++) {
            rows[y] = const_cast<png_bytep>(&pixels[static_cast<size_t>(y) * width_ * 4]);
        }
        png_write_image(png, rows.data());
        png_write_end(png, nullptr);
        png_destroy_write_struct(&png, &info);
        std::fclose(fp);
        return {};
    }

    auto AsyncImageBuffer::loadWebP(const fs::path &path) -> ResultMessage<AsyncImageBuffer> {
        std::ifstream ifs(path, std::ios::binary | std::ios::ate);
        if (!ifs) return ERR("Failed to open WebP file: " + path.string());

        std::streamsize size = ifs.tellg();
        ifs.seekg(0, std::ios::beg);
        std::vector<uint8_t> buffer(static_cast<size_t>(size));
        if (!ifs.read(reinterpret_cast<char*>(buffer.data()), size))
            return ERR("Failed to read WebP: " + path.string());

        auto w = 0, h = 0;
        if (!WebPGetInfo(buffer.data(), buffer.size(), &w, &h))
            return ERR("Invalid WebP: " + path.string());

        AsyncImageBuffer img(static_cast<uint32_t>(w), static_cast<uint32_t>(h));
        {
            img.pixels.assign(static_cast<size_t>(w) * h * 4, 0);
            if (uint8_t* out = WebPDecodeRGBAInto(buffer.data(), buffer.size(),
                                                  img.pixels.data(), img.pixels.size(), w * 4); !out)
                return ERR("WebP decoding failed");
        }
        return img;
    }

    auto AsyncImageBuffer::saveWebP(const fs::path &path, const float quality) const -> ErrorMessage {
        uint8_t* outData = nullptr;

        const auto outSize = WebPEncodeRGBA(
            pixels.data(),
            static_cast<int>(width_),
            static_cast<int>(height_),
            static_cast<int>(width_) * 4,
            quality,
            &outData
        );
        return writeWebPFile(path, outData, outSize);
    }

    auto AsyncImageBuffer::saveWebPLossless(const fs::path &path) const -> ErrorMessage {
        uint8_t* outData = nullptr;

        const auto outSize = WebPEncodeLosslessRGBA(
            pixels.data(),
            static_cast<int>(width_),
            static_cast<int>(height_),
            static_cast<int>(width_) * 4,
            &outData
        );
        return writeWebPFile(path, outData, outSize);
    }

    auto AsyncImageBuffer::index(const uint32_t x, const uint32_t y) const -> size_t {
        return (static_cast<size_t>(y) * width_ + x) * 4;
    }

    auto AsyncImageBuffer::writeWebPFile(const fs::path &path, uint8_t *outData, const size_t outSize) -> ErrorMessage {
        if (!outSize || !outData) return ERR("WebP encoding failed");
        std::unique_ptr<uint8_t, void(*)(void*)> freeWebP(outData, WebPFree);

        std::ofstream ofs(path, std::ios::binary);
        if (!ofs) return ERR("Failed to open for write: " + path.string());

        ofs.write(reinterpret_cast<const char*>(outData), static_cast<std::streamsize>(outSize));
        if (!ofs) return ERR("Failed to write WebP file: " + path.string());

        return {};
    }
}
