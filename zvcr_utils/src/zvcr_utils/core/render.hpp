#pragma once

#include <mutex>
#include <zvcr_utils/util/registry_wrapper.hpp>
#include <zvcr_utils/util/math.hpp>
#include <zvcr_utils/region/scanning_context.hpp>
#include <zvcr_utils/util/async_pixel_buffer.hpp>

namespace zvcr {
    class TopDownRenderSettings {
    public:
        TopDownRenderSettings();

        auto enableBiomeBlendingWater(bool value) -> TopDownRenderSettings&;

        auto enableBiomeBlendingWater() const -> bool;

        auto enableBiomeBlendingFoliage(bool value) -> TopDownRenderSettings&;

        auto enableBiomeBlendingFoliage() const -> bool;

        auto biomeBlendRadiusWater(uint8_t value) -> TopDownRenderSettings&;

        auto biomeBlendRadiusWater() const -> uint8_t;

        auto biomeBlendRadiusFoliage(uint8_t value) -> TopDownRenderSettings&;

        auto biomeBlendRadiusFoliage() const -> uint8_t;

        auto lightSourceAngleDegrees(float value) -> TopDownRenderSettings&;

        auto lightSourceAngleDegrees() const -> float;

        auto enableTransparentLiquids(bool value) -> TopDownRenderSettings&;

        auto enableTransparentLiquids() const -> bool;

        auto enableTransparentGlass(bool value) -> TopDownRenderSettings&;

        auto enableTransparentGlass() const -> bool;

        auto opacity(const RegistryWrapper &registry, mc::BlockState blockState) const -> float;

        auto waterOpacity(float value) -> TopDownRenderSettings&;

        auto waterOpacity() const -> float;

        auto lavaOpacity(float value) -> TopDownRenderSettings&;

        auto lavaOpacity() const -> float;

        auto glassOpacity(float value) -> TopDownRenderSettings&;

        auto glassOpacity() const -> float;

        auto enableShading(bool value) -> TopDownRenderSettings&;

        auto enableShading() const -> bool;

        auto shadingContrast(float value) -> TopDownRenderSettings&;

        auto shadingContrast() const -> float;

        auto shadingThresholdLow(float value) -> TopDownRenderSettings&;

        auto shadingThresholdLow() const -> float;

        auto shadingThresholdHigh(float value) -> TopDownRenderSettings&;

        auto shadingThresholdHigh() const -> float;

        auto enableLiquidNoise(bool value) -> TopDownRenderSettings&;

        auto enableLiquidNoise() const -> bool;

        auto liquidNoiseThresholdLow(float value) -> TopDownRenderSettings&;

        auto liquidNoiseThresholdLow() const -> float;

        auto liquidNoiseThresholdHigh(float value) -> TopDownRenderSettings&;

        auto liquidNoiseThresholdHigh() const -> float;

        template<typename... Ts>
        auto noise(Ts... values) const -> size_t {
            noiseSeed = zvcr::hash<int>(noiseSeed, values...);
            return noiseSeed;
        }

        auto lightBlockOffsetX() const -> int;

        auto lightBlockOffsetZ() const -> int;

        auto lightBilinearX() const -> double;

        auto lightBilinearZ() const -> double;

        auto lightBilinearXInv() const -> double;

        auto lightBilinearZInv() const -> double;

    private:
        float lightSourceAngleDegrees_{90.0f};

        bool enableBiomeBlendingWater_{false};
        bool enableBiomeBlendingFoliage_{false};
        uint8_t biomeBlendRadiusWater_{2};
        uint8_t biomeBlendRadiusFoliage_{1};

        bool enableTransparentLiquids_{true};
        bool enableTransparentGlass_{true};
        float waterOpacity_{0.75f};
        float lavaOpacity_{0.9f};
        float glassOpacity_{0.25f};

        bool enableShading_{true};
        float shadingContrast_{0.25f};
        float shadingThresholdLow_{0.6f};
        float shadingThresholdHigh_{1.4f};

        bool enableLiquidNoise_{false};
        float liquidNoiseThresholdLow_{0.94f};
        float liquidNoiseThresholdHigh_{1.06f};

        // internal stuff

        auto initializeBilinearValues() -> void;

        int lightBlockOffsetX_{};
        int lightBlockOffsetZ_{};
        double lightBilinearX_{};
        double lightBilinearZ_{};
        double lightBilinearXInv_{};
        double lightBilinearZInv_{};

        mutable size_t noiseSeed{};
    };

    enum class RenderLayer {
        NORMAL,
        SKY,
        SURFACE,
        CAVES
    };

    struct TopDownRenderMode {
        TopDownRenderSettings settings{};
        RenderLayer renderLayer{RenderLayer::NORMAL};
        RGBA defaultColor{0, 0, 0, 255};
        result::Option<std::string> overrideName;
    };

    struct HeightmapRenderMode {
        RenderLayer renderLayer{RenderLayer::NORMAL};
        RGBA defaultColor{0, 0, 0, 255};
        result::Option<std::string> overrideName;
    };

    struct NewChunksRenderMode {
        RGBA newChunkColor{255, 0, 0, 255};
        RGBA defaultColor{0, 0, 0, 0};
        result::Option<std::string> overrideName;
    };

    using RenderMode = std::variant<TopDownRenderMode, HeightmapRenderMode, NewChunksRenderMode>;

    template<typename T>
    concept RenderModeType = std::same_as<T, TopDownRenderMode>
                          || std::same_as<T, HeightmapRenderMode>
                          || std::same_as<T, NewChunksRenderMode>;

    template<RenderModeType Mode>
    struct RenderContext {
        Mode mode;
        AsyncImageBuffer image;
    };

    [[nodiscard]]
    auto renderLayerName(RenderLayer layer) -> std::string;

    [[nodiscard]]
    auto renderModeName(const RenderMode &mode, const result::Option<DimensionType> &dimensionType = {}) -> std::string;

    template<RenderModeType Mode>
    [[nodiscard]]
    auto filteredRenderContexts(const std::vector<RenderMode> &renderModes,
                                const uint32_t width, const uint32_t height) -> std::vector<RenderContext<Mode>> {
        std::vector<RenderContext<Mode>> contexts;

        for (const auto &renderMode : renderModes) {
            if (std::holds_alternative<Mode>(renderMode)) {
                const auto &mode = std::get<Mode>(renderMode);
                contexts.emplace_back(
                    mode,
                    AsyncImageBuffer{width, height, mode.defaultColor}
                );
            }
        }
        return contexts;
    }

    [[nodiscard]]
    auto normalY(const SegmentCache &segment, uint8_t x, uint8_t z,
                 bool excludeLiquids, bool excludeGlass) -> uint16_t;

    [[nodiscard]]
    auto skyY(const SegmentCache &segment, uint8_t x, uint8_t z,
              bool excludeLiquids, bool excludeGlass) -> uint16_t;

    [[nodiscard]]
    auto surfaceY(const SegmentCache &segment, uint8_t x, uint8_t z,
                  bool excludeLiquids, bool excludeGlass) -> uint16_t;

    auto caveY(const SegmentCache &segment, uint8_t x, uint8_t z,
               bool excludeLiquids, bool excludeGlass) -> uint16_t;

    auto yLevel(RenderLayer layer, const SegmentCache &segment, uint8_t x, uint8_t z,
                bool excludeLiquids, bool excludeGlass) -> uint16_t;

    auto yLevel(RenderLayer layer, const AdjacentSegments &adj, int32_t x, int32_t z,
                bool excludeLiquids, bool excludeGlass,
                uint16_t defaultHeight) -> uint16_t;

    auto sampleNeighborHeightBilinear(const AdjacentSegments &adj, const TopDownRenderSettings &settings,
                                      RenderLayer layer, bool excludeLiquids, bool excludeGlass,
                                      int32_t x, int32_t z,
                                      SegmentAtom defaultHeight) -> float;

    enum class BiomeBlockCategory {
        WATER,
        FOLIAGE,
        GRASS,
        NONE
    };

    auto biomeBlockCategory(const mc::MinecraftRegistry &registry, mc::BlockState blockState) -> BiomeBlockCategory;

    auto blendedBiomeColor(const RegistryWrapper &registry, const AdjacentSegments &adj,
                           BiomeBlockCategory category, uint8_t blendRadius,
                           RenderLayer layer, bool excludeLiquids, bool excludeGlass,
                           int16_t minY, uint16_t currentHeight,
                           int32_t x, int32_t z,
                           RGBA &out) -> void;

    inline constexpr auto REGION_SIDELENGTH_BLOCKS = REGION_SIDELENGTH_SEGMENTS * SEGMENT_SIDELENGTH_BLOCKS;

    [[nodiscard]]
    auto tileFileName(int32_t rx, int32_t rz) -> std::string;

    template<RenderModeType Mode>
    auto modeDirectory(const Mode &mode, const fs::path &parentDirectory,
                       const DimensionType dimensionType,
                       const size_t zoomLevel) -> fs::path {
        const auto modeName = zvcr::renderModeName(mode);
        const auto dimension = dimensionName(dimensionType);

        return parentDirectory / modeName / dimension / std::to_string(zoomLevel);
    }

    [[nodiscard]]
    auto tilesDirectory(const fs::path &modeDirectory, int32_t rx, int32_t rz) -> fs::path;

    template<RenderModeType Mode>
    auto tilesDirectory(const Mode &mode, const fs::path &parentDirectory,
                        const int32_t rx, const int32_t rz,
                        const DimensionType dimensionType,
                        const size_t zoomLevel) -> fs::path {
        return tilesDirectory(modeDirectory(mode, parentDirectory, dimensionType, zoomLevel), rx, rz);
    }

    template<RenderModeType Mode>
    auto tilesDirectory(const Mode &mode, const fs::path &parentDirectory,
                        const RegionLocation &location,
                        const size_t zoomLevel) -> fs::path {
        return tilesDirectory(mode, parentDirectory, location.rx, location.rz, location.dimensionType, zoomLevel);
    }

    [[nodiscard]]
    auto tileFilepath(const fs::path &modeDirectory, int32_t rx, int32_t rz) -> fs::path;

    template<RenderModeType Mode>
    [[nodiscard]]
    auto saveTileImage(const RenderContext<Mode> &context, const fs::path &parentDirectory,
                       const int32_t rx, const int32_t rz, const DimensionType dimensionType,
                       const size_t zoomLevel, const ImageFormat &imageFormat) -> ErrorMessage {
        const auto directory = tilesDirectory(context.mode, parentDirectory, rx, rz, dimensionType, zoomLevel);
        const auto filename = tileFileName(rx, rz);
        try {
            fs::create_directories(directory);
            return context.image.save(imageFormat, directory / filename);
        } catch (const std::exception &e) {
            return ERR(e.what());
        }
    }

    template<RenderModeType Mode>
    [[nodiscard]]
    auto saveTileImage(const RenderContext<Mode> &context, const fs::path &parentDirectory,
                       const RegionLocation &location, const ImageFormat &imageFormat) -> ErrorMessage {
        return saveTileImage(context, parentDirectory, location.rx, location.rz, location.dimensionType, imageFormat);
    }

    [[nodiscard]]
    auto emptyTileImage() -> AsyncImageBuffer;

    [[nodiscard]]
    auto readTileImage(fs::path path, bool *exists) -> AsyncImageBuffer;

    template<RenderModeType Mode>
    [[nodiscard]]
    auto readTileImage(const Mode &mode, const fs::path &parentDirectory,
                       const RegionLocation &location, const size_t zoomLevel,
                       bool *exists) -> AsyncImageBuffer {
        return readTileImage(tilesDirectory(mode, parentDirectory, location, zoomLevel) / tileFileName(location.rx, location.rz), exists);
    }

    class Renderer {
        template<RenderModeType Mode>
        using ContextMap = absl::flat_hash_map<RegionID, std::vector<RenderContext<Mode>>>;

    public:

        explicit Renderer(const Rect &rect, bool tilingMode, DimensionType dimensionType,
                          fs::path outputDirectory, std::vector<RenderMode> renderModes,
                          ImageFormat imageFormat);

        [[nodiscard]]
        static auto tiling(DimensionType dimensionType, fs::path outputDirectory, std::vector<RenderMode> renderModes,
                           ImageFormat imageFormat = formats::LosslessWebP{}) -> Renderer;

        [[nodiscard]]
        static auto single(const Rect &rect, DimensionType dimensionType,
                           fs::path outputDirectory, std::vector<RenderMode> renderModes,
                           ImageFormat imageFormat = formats::PNG{}) -> ResultMessage<Renderer>;

        [[nodiscard]]
        auto renderSegment(ScannedOrder order, int32_t sx, int32_t sz,
                           int32_t rx, int32_t rz,
                           const SharedSegment &segment, const AdjacentSegments &adj) -> ErrorMessage;

        auto renderOverviewTiles(const RegionSource &sources, size_t zoomLevel, uint threads, Progress &progress, mc::Logger *logger = nullptr) -> void;

        [[nodiscard]]
        auto save() -> ErrorMessage;

        template<RenderModeType Mode>
        [[nodiscard]]
        auto saveTileImage(const RenderContext<Mode> &context, const int32_t rx, const int32_t rz) -> ErrorMessage {
            return zvcr::saveTileImage(context, outputDirectory, rx, rz, dimensionType, 0, imageFormat);
        }

        template<RenderModeType Mode>
        auto saveImage(const RenderContext<Mode> &context, const int32_t rx, const int32_t rz) -> ErrorMessage {
            if (!context.image.dirty()) return {};
            if (tilingMode) return saveTileImage(context, rx, rz);

            fs::create_directories(outputDirectory);
            return context.image.save(imageFormat, outputDirectory / renderModeName(context.mode, dimensionType));
        }

        template<RenderModeType Mode>
        [[nodiscard]]
        auto save(ContextMap<Mode> &contextMap, const int32_t rx, const int32_t rz) -> ErrorMessage {
            const auto key = tilingMode ? RegionLocation{rx, rz, dimensionType}.toRegionID() : 0UL;
            std::vector<RenderContext<Mode>> *contexts;
            {
                std::lock_guard lock(*contextMutex);
                if (!contextMap.contains(key)) return {};
                contexts = &contextMap.at(key);
            }
            for (auto &context : *contexts) {
                TRY(saveImage(context, rx, rz));
            }
            std::lock_guard lock(*contextMutex);
            contextMap.erase(key);
            return {};
        }

        [[nodiscard]]
        auto save(int32_t rx, int32_t rz) -> ErrorMessage;

        [[nodiscard]]
        auto modes() const -> const std::vector<RenderMode>&;

    private:
        Rect rect;
        std::vector<RenderMode> renderModes;
        bool tilingMode;
        ImageFormat imageFormat;
        DimensionType dimensionType;

        std::shared_ptr<std::mutex> contextMutex = std::make_shared<std::mutex>();
        ContextMap<TopDownRenderMode> topDownCtx;
        ContextMap<NewChunksRenderMode> newChunksCtx;
        ContextMap<HeightmapRenderMode> heightmapCtx;

    public:
        fs::path outputDirectory;
    };

    template<RenderModeType Mode>
    [[nodiscard]]
    auto mergeTilesDownscale(const Mode &mode, const int32_t rx, const int32_t rz,
                             const DimensionType dimensionType, const size_t zoomLevel,
                             const fs::path &parentDirectory, const ImageFormat &imageFormat,
                             Progress &progress) -> ErrorMessage {
        if (zoomLevel <= 0) return ERR("Zoom level must be strictly greater than zero");
        bool existsTL{}, existsTR{}, existsBL{}, existsBR{};

        const auto previousDirectory = modeDirectory(mode, parentDirectory, dimensionType, zoomLevel - 1);

        const auto tileTL = readTileImage(tileFilepath(previousDirectory, rx, rz), &existsTL);
        const auto tileTR = readTileImage(tileFilepath(previousDirectory, rx + 1, rz), &existsTR);
        const auto tileBL = readTileImage(tileFilepath(previousDirectory, rx, rz + 1), &existsBL);
        const auto tileBR = readTileImage(tileFilepath(previousDirectory, rx + 1, rz + 1), &existsBR);

        if (!existsTL && !existsTR && !existsBL && !existsBR) {
            progress.increment();
            return {};
        }
        auto into = RenderContext<Mode>{mode, emptyTileImage()};
        mergeTilesDownscale(into.image, tileTL, tileTR, tileBL, tileBR);
        TRY(saveTileImage(into, parentDirectory, rx / 2, rz / 2, dimensionType, zoomLevel, imageFormat));
        progress.increment();
        return {};
    }

    auto mergeTilesDownscale(AsyncImageBuffer &into,
                             const AsyncImageBuffer &tileTL, const AsyncImageBuffer &tileTR,
                             const AsyncImageBuffer &tileBL, const AsyncImageBuffer &tileBR) -> void;

}
