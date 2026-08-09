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

    auto yLevel(RenderLayer layer, const AdjacentSegments &adj, int x, int z,
                bool excludeLiquids, bool excludeGlass,
                uint16_t defaultHeight) -> uint16_t;

    auto sampleNeighborHeightBilinear(const AdjacentSegments &adj, const TopDownRenderSettings &settings,
                                      RenderLayer layer, bool excludeLiquids, bool excludeGlass,
                                      int x, int z,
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
                           int x, int z,
                           RGBA &out) -> void;

    class Renderer {
        template<RenderModeType Mode>
        using ContextMap = absl::flat_hash_map<RegionID, std::vector<RenderContext<Mode>>>;

    public:
        static constexpr auto regionSidelength = REGION_SIDELENGTH_SEGMENTS * SEGMENT_SIDELENGTH_BLOCKS;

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
        auto renderSegment(ScannedOrder order, int sx, int sz,
                           int rx, int rz,
                           const SharedSegment &segment, const AdjacentSegments &adj) -> ErrorMessage;

        [[nodiscard]]
        auto save() -> ErrorMessage;

        template<RenderModeType Mode>
        [[nodiscard]]
        auto saveTileImage(const RenderContext<Mode> &context, const int32_t rx, const int32_t rz) -> ErrorMessage {
            const auto mode = zvcr::renderModeName(context.mode);
            const auto dimension = dimensionName(dimensionType);
            const auto sectorX = std::to_string(floorDivSector(rx));
            const auto sectorZ = std::to_string(floorDivSector(rz));

            const auto tilesDirectory = outputDirectory / mode / dimension / "0" / sectorX / sectorZ;
            const auto filename = fmt::format("t.{}.{}.x", rx, rz);
            fs::create_directories(tilesDirectory);

            return context.image.save(imageFormat, tilesDirectory / filename);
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
}
