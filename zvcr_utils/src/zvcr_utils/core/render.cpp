#include <png.h>
#include <webp/encode.h>
#include <zvcr_utils/core/render.hpp>

namespace zvcr {
    TopDownRenderSettings::TopDownRenderSettings() {
        initializeBilinearValues();
    }

    auto TopDownRenderSettings::enableBiomeBlendingWater(const bool value) -> TopDownRenderSettings & {
        enableBiomeBlendingWater_ = value;
        return *this;
    }

    auto TopDownRenderSettings::enableBiomeBlendingWater() const -> bool {
        return enableBiomeBlendingWater_;
    }

    auto TopDownRenderSettings::enableBiomeBlendingFoliage(const bool value) -> TopDownRenderSettings & {
        enableBiomeBlendingFoliage_ = value;
        return *this;
    }

    auto TopDownRenderSettings::enableBiomeBlendingFoliage() const -> bool {
        return enableBiomeBlendingFoliage_;
    }

    auto TopDownRenderSettings::biomeBlendRadiusWater(const uint8_t value) -> TopDownRenderSettings & {
        if (value > 16) throw std::invalid_argument("Water biome blend radius must be in the range 0..=16");

        biomeBlendRadiusWater_ = value;
        return *this;
    }

    auto TopDownRenderSettings::biomeBlendRadiusWater() const -> uint8_t {
        return biomeBlendRadiusWater_;
    }

    auto TopDownRenderSettings::biomeBlendRadiusFoliage(const uint8_t value) -> TopDownRenderSettings & {
        if (value > 16) throw std::invalid_argument("Foliage biome blend radius must be in the range 0..=16");

        biomeBlendRadiusFoliage_ = value;
        return *this;
    }

    auto TopDownRenderSettings::biomeBlendRadiusFoliage() const -> uint8_t {
        return biomeBlendRadiusFoliage_;
    }

    auto TopDownRenderSettings::lightSourceAngleDegrees(const float value) -> TopDownRenderSettings & {
        lightSourceAngleDegrees_ = value;
        initializeBilinearValues();
        return *this;
    }

    auto TopDownRenderSettings::lightSourceAngleDegrees() const -> float {
        return lightSourceAngleDegrees_;
    }

    auto TopDownRenderSettings::enableTransparentLiquids(const bool value) -> TopDownRenderSettings & {
        enableTransparentLiquids_ = value;
        return *this;
    }

    auto TopDownRenderSettings::enableTransparentLiquids() const -> bool {
        return enableTransparentLiquids_;
    }

    auto TopDownRenderSettings::enableTransparentGlass(const bool value) -> TopDownRenderSettings & {
        enableTransparentGlass_ = value;
        return *this;
    }

    auto TopDownRenderSettings::enableTransparentGlass() const -> bool {
        return enableTransparentGlass_;
    }

    auto TopDownRenderSettings::opacity(const RegistryWrapper &registry,
        const mc::BlockState blockState) const -> float {
        if (registry.isGlass(blockState))
            return enableTransparentGlass_ ? glassOpacity_ : 1.0f;

        const auto liquidOpacity = blockState == registry.lava ? lavaOpacity_ : waterOpacity_;
        return enableTransparentLiquids_ ? liquidOpacity : 1.0f;
    }

    auto TopDownRenderSettings::waterOpacity(const float value) -> TopDownRenderSettings & {
        if (value < 0.0f || value > 1.0f) throw std::invalid_argument("Water opacity must be in the range 0..=1");

        waterOpacity_ = value;
        return *this;
    }

    auto TopDownRenderSettings::waterOpacity() const -> float {
        return waterOpacity_;
    }

    auto TopDownRenderSettings::lavaOpacity(const float value) -> TopDownRenderSettings & {
        if (value < 0.0f || value > 1.0f) throw std::invalid_argument("Lava opacity must be in the range 0..=1");

        lavaOpacity_ = value;
        return *this;
    }

    auto TopDownRenderSettings::lavaOpacity() const -> float {
        return lavaOpacity_;
    }

    auto TopDownRenderSettings::glassOpacity(const float value) -> TopDownRenderSettings & {
        if (value < 0.0f || value > 1.0f) throw std::invalid_argument("Glass opacity must be in the range 0..=1");

        glassOpacity_ = value;
        return *this;
    }

    auto TopDownRenderSettings::glassOpacity() const -> float {
        return glassOpacity_;
    }

    auto TopDownRenderSettings::enableShading(const bool value) -> TopDownRenderSettings & {
        enableShading_ = value;
        return *this;
    }

    auto TopDownRenderSettings::enableShading() const -> bool {
        return enableShading_;
    }

    auto TopDownRenderSettings::shadingContrast(const float value) -> TopDownRenderSettings & {
        shadingContrast_ = value;
        return *this;
    }

    auto TopDownRenderSettings::shadingContrast() const -> float {
        return shadingContrast_;
    }

    auto TopDownRenderSettings::shadingThresholdLow(const float value) -> TopDownRenderSettings & {
        shadingThresholdLow_ = value;
        return *this;
    }

    auto TopDownRenderSettings::shadingThresholdLow() const -> float {
        return shadingThresholdLow_;
    }

    auto TopDownRenderSettings::shadingThresholdHigh(const float value) -> TopDownRenderSettings & {
        shadingThresholdHigh_ = value;
        return *this;
    }

    auto TopDownRenderSettings::shadingThresholdHigh() const -> float {
        return shadingThresholdHigh_;
    }

    auto TopDownRenderSettings::enableLiquidNoise(const bool value) -> TopDownRenderSettings & {
        enableLiquidNoise_ = value;
        return *this;
    }

    auto TopDownRenderSettings::enableLiquidNoise() const -> bool {
        return enableLiquidNoise_;
    }

    auto TopDownRenderSettings::liquidNoiseThresholdLow(const float value) -> TopDownRenderSettings & {
        liquidNoiseThresholdLow_ = value;
        return *this;
    }

    auto TopDownRenderSettings::liquidNoiseThresholdLow() const -> float {
        return liquidNoiseThresholdLow_;
    }

    auto TopDownRenderSettings::liquidNoiseThresholdHigh(const float value) -> TopDownRenderSettings & {
        liquidNoiseThresholdHigh_ = value;
        return *this;
    }

    auto TopDownRenderSettings::liquidNoiseThresholdHigh() const -> float {
        return liquidNoiseThresholdHigh_;
    }

    auto TopDownRenderSettings::lightBlockOffsetX() const -> int {
        return lightBlockOffsetX_;
    }

    auto TopDownRenderSettings::lightBlockOffsetZ() const -> int {
        return lightBlockOffsetZ_;
    }

    auto TopDownRenderSettings::lightBilinearX() const -> double {
        return lightBilinearX_;
    }

    auto TopDownRenderSettings::lightBilinearZ() const -> double {
        return lightBilinearZ_;
    }

    auto TopDownRenderSettings::lightBilinearXInv() const -> double {
        return lightBilinearXInv_;
    }

    auto TopDownRenderSettings::lightBilinearZInv() const -> double {
        return lightBilinearZInv_;
    }

    auto TopDownRenderSettings::initializeBilinearValues() -> void {
        const auto lightSourceAngleRadians = lightSourceAngleDegrees_ * std::numbers::pi / 180.0;
        const auto lightAngleSine = -sin(lightSourceAngleRadians);
        const auto lightAngleCosine = cos(lightSourceAngleRadians);

        lightBlockOffsetX_ = static_cast<int>(floor(lightAngleCosine));
        lightBlockOffsetZ_ = static_cast<int>(floor(lightAngleSine));

        lightBilinearX_ = lightAngleCosine - lightBlockOffsetX_;
        lightBilinearZ_ = lightAngleSine - lightBlockOffsetZ_;

        lightBilinearXInv_ = 1 - lightBilinearX_;
        lightBilinearZInv_ = 1 - lightBilinearZ_;
    }

    auto renderLayerName(const RenderLayer layer) -> std::string {
        switch (layer) {
            case RenderLayer::NORMAL: return "normal";
            case RenderLayer::SKY: return "sky";
            case RenderLayer::SURFACE: return "surface";
            case RenderLayer::CAVES: return "caves";
        }
        std::unreachable();
    }

    auto renderModeName(const RenderMode &mode, const result::Option<DimensionType> &dimensionType) -> std::string {
        const std::string prefix = dimensionType ? std::string(dimensionName(*dimensionType)) + "_" : "";
        if (std::holds_alternative<TopDownRenderMode>(mode)) {
            const auto &topDownRenderMode = std::get<TopDownRenderMode>(mode);
            return topDownRenderMode.overrideName.value_or(prefix + renderLayerName(topDownRenderMode.renderLayer) + "_top_down");
        }
        if (std::holds_alternative<HeightmapRenderMode>(mode)) {
            const auto &heightmapRenderMode = std::get<HeightmapRenderMode>(mode);
            return heightmapRenderMode.overrideName.value_or(prefix + renderLayerName(heightmapRenderMode.renderLayer) + "_heightmap");
        }
        if (std::holds_alternative<NewChunksRenderMode>(mode))
            return std::get<NewChunksRenderMode>(mode).overrideName.value_or(prefix + "newchunks");

        std::unreachable();
    }

    auto normalY(const SegmentCache &segment, const uint8_t x, const uint8_t z, const bool excludeLiquids,
                 const bool excludeGlass) -> uint16_t {
        return segment.heightmap(HeightmapType::EXCLUDE_NONE, excludeLiquids, excludeGlass).pixel(x, z);
    }

    auto skyY(const SegmentCache &segment, const uint8_t x, const uint8_t z, const bool excludeLiquids,
              const bool excludeGlass) -> uint16_t {
        const auto yExcludeSky = segment.heightmap(HeightmapType::EXCLUDE_SKY, excludeLiquids, excludeGlass).pixel(x, z);
        const auto hasOverlay = !transparent(yExcludeSky);

        return hasOverlay ? normalY(segment, x, z, excludeLiquids, excludeGlass) : TRANSPARENT_VALUE;
    }

    auto surfaceY(const SegmentCache &segment, const uint8_t x, const uint8_t z, const bool excludeLiquids,
                  const bool excludeGlass) -> uint16_t {
        const auto yExcludeSky = segment.heightmap(HeightmapType::EXCLUDE_SKY, excludeLiquids, excludeGlass).pixel(x, z);
        const auto hasOverlay = !transparent(yExcludeSky);

        return hasOverlay ? yExcludeSky : normalY(segment, x, z, excludeLiquids, excludeGlass);
    }

    auto caveY(const SegmentCache &segment, const uint8_t x, const uint8_t z, const bool excludeLiquids,
               const bool excludeGlass) -> uint16_t {
        return segment.heightmap(HeightmapType::EXCLUDE_SURFACE, excludeLiquids, excludeGlass).pixel(x, z);
    }

    auto yLevel(const RenderLayer layer, const SegmentCache &segment, const uint8_t x, const uint8_t z,
                const bool excludeLiquids, const bool excludeGlass) -> uint16_t {
        switch (layer) {
            case RenderLayer::NORMAL: return normalY(segment, x, z, excludeLiquids, excludeGlass);
            case RenderLayer::SKY: return skyY(segment, x, z, excludeLiquids, excludeGlass);
            case RenderLayer::SURFACE: return surfaceY(segment, x, z, excludeLiquids, excludeGlass);
            case RenderLayer::CAVES: return caveY(segment, x, z, excludeLiquids, excludeGlass);
        }
        std::unreachable();
    }

    auto yLevel(const RenderLayer layer, const AdjacentSegments &adj, int32_t x, int32_t z, const bool excludeLiquids,
                const bool excludeGlass, const uint16_t defaultHeight) -> uint16_t {
        const auto segment = getAdjacentSegmentOpt(adj, &x, &z, SIDELENGTH);
        if (!segment) return defaultHeight;

        return yLevel(layer, *segment, static_cast<uint8_t>(x), static_cast<uint8_t>(z), excludeLiquids, excludeGlass);
    }

    auto sampleNeighborHeightBilinear(const AdjacentSegments &adj, const TopDownRenderSettings &settings,
                                      const RenderLayer layer, const bool excludeLiquids, const bool excludeGlass, const int32_t x, const int32_t z,
                                      const SegmentAtom defaultHeight) -> float {
        const auto x0 = settings.lightBlockOffsetX() + x;
        const auto z0 = settings.lightBlockOffsetZ() + z;
        const auto x1 = x0 + 1;
        const auto z1 = z0 + 1;

        const auto bxInv = settings.lightBilinearXInv();
        const auto bx = settings.lightBilinearX();

        const auto bzInv = settings.lightBilinearZInv();
        const auto bz = settings.lightBilinearZ();

        float h00{}, h01{}, h10{}, h11{};

        if (nonzero(bzInv)) {
            if (nonzero(bxInv)) {
                h00 = static_cast<float>(yLevel(layer, adj, x0, z0, excludeLiquids, excludeGlass, defaultHeight));
            }
            if (nonzero(bx)) {
                h10 = static_cast<float>(yLevel(layer, adj, x1, z0, excludeLiquids, excludeGlass, defaultHeight));
            }
        }
        if (nonzero(bz)) {
            if (nonzero(bxInv)) {
                h01 = static_cast<float>(yLevel(layer, adj, x0, z1, excludeLiquids, excludeGlass, defaultHeight));
            }
            if (nonzero(bx)) {
                h11 = static_cast<float>(yLevel(layer, adj, x1, z1, excludeLiquids, excludeGlass, defaultHeight));
            }
        }
        const auto h0 = h00 * bxInv + h10 * bx;
        const auto h1 = h01 * bxInv + h11 * bx;
        return static_cast<float>(h0 * bzInv + h1 * bz);
    }

    auto biomeBlockCategory(const mc::MinecraftRegistry &registry,
                            const mc::BlockState blockState) -> BiomeBlockCategory {
        if (registry.isGrassBlock(blockState))
            return BiomeBlockCategory::GRASS;

        if (registry.isFoliageBlock(blockState))
            return BiomeBlockCategory::FOLIAGE;

        if (registry.isWaterBlock(blockState))
            return BiomeBlockCategory::WATER;

        return BiomeBlockCategory::NONE;
    }

    auto blendedBiomeColor(const RegistryWrapper &registry, const AdjacentSegments &adj,
                           const BiomeBlockCategory category, const uint8_t blendRadius, const RenderLayer layer,
                           const bool excludeLiquids, const bool excludeGlass, const int16_t minY, const uint16_t currentHeight,
                           const int32_t x, const int32_t z, RGBA &out) -> void {
        uint rsum{}, gsum{}, bsum{}, total{};
        const auto &mc = registry.mc;

        const auto startRadius = static_cast<int8_t>(-blendRadius);
        const auto endRadius = static_cast<int8_t>(blendRadius);

        for (int8_t offX = startRadius; offX <= endRadius; offX++) {
            for (int8_t offZ = startRadius; offZ <= endRadius; offZ++) {
                const auto localX = x + offX;
                const auto localZ = z + offZ;

                const auto adjY = yLevel(layer, adj, localX, localZ, excludeLiquids, excludeGlass, currentHeight);
                const auto adjState = getBlock(adj, localX, adjY, localZ);
                if (!adjState) continue;

                const auto adjCategory = biomeBlockCategory(mc, *adjState);
                if (category != adjCategory) continue;

                const auto adjBiome = getBiome(adj, localX, currentHeight, localZ);
                if (!adjBiome) continue;

                const auto adjWorldY = static_cast<int16_t>(adjY + minY);
                const auto [r, g, b, _] = mc.biomeColorMultiplier(*adjBiome, adjWorldY, *adjState);

                rsum += r;
                gsum += g;
                bsum += b;
                ++total;
            }
        }
        if (total == 0) return;

        out = RGBA {
            static_cast<uint8_t>(rsum / total),
            static_cast<uint8_t>(gsum / total),
            static_cast<uint8_t>(bsum / total),
            0xFF
        };
    }

    auto tileFileName(const int32_t rx, const int32_t rz) -> std::string {
        return fmt::format("t.{}.{}.x", rx, rz);
    }

    auto tilesDirectory(const fs::path &modeDirectory, const int32_t rx, const int32_t rz) -> fs::path {
        const auto sectorX = std::to_string(floorDivSector(rx));
        const auto sectorZ = std::to_string(floorDivSector(rz));

        return modeDirectory / sectorX / sectorZ;
    }

    auto tileFilepath(const fs::path &modeDirectory, const int32_t rx, const int32_t rz) -> fs::path {
        return tilesDirectory(modeDirectory, rx, rz) / tileFileName(rx, rz);
    }

    auto emptyTileImage() -> AsyncImageBuffer {
        return AsyncImageBuffer{REGION_SIDELENGTH_BLOCKS, REGION_SIDELENGTH_BLOCKS};
    }

    auto readTileImage(fs::path path, bool *exists) -> AsyncImageBuffer {
        if (const auto result = AsyncImageBuffer::loadPNG(path.replace_extension("png"))) {
            if (exists) *exists = true;
            return *result;
        }
        const auto result = AsyncImageBuffer::loadWebP(path.replace_extension("webp"));
        if (exists) *exists = result.has_value();
        return result.value_or(emptyTileImage());
    }

    Renderer::Renderer(const Rect &rect, const bool tilingMode, const DimensionType dimensionType,
                       fs::path outputDirectory, std::vector<RenderMode> renderModes,
                       const ImageFormat imageFormat):
        rect(rect), renderModes(std::move(renderModes)), tilingMode(tilingMode),
        imageFormat(imageFormat), dimensionType(dimensionType), outputDirectory(std::move(outputDirectory)) {
        if (tilingMode) return;

        const auto width = REGION_SIDELENGTH_BLOCKS * (rect.maxX - rect.minX);
        const auto height = REGION_SIDELENGTH_BLOCKS * (rect.maxZ - rect.minZ);

        topDownCtx[0] = filteredRenderContexts<TopDownRenderMode>(this->renderModes, width, height);
        newChunksCtx[0] = filteredRenderContexts<NewChunksRenderMode>(this->renderModes, width, height);
        heightmapCtx[0] = filteredRenderContexts<HeightmapRenderMode>(this->renderModes, width, height);
    }

    auto Renderer::tiling(const DimensionType dimensionType, fs::path outputDirectory,
                          std::vector<RenderMode> renderModes, const ImageFormat imageFormat) -> Renderer {
        return Renderer{{}, true, dimensionType, std::move(outputDirectory), std::move(renderModes), imageFormat};
    }

    auto Renderer::single(const Rect &rect, const DimensionType dimensionType,
                          fs::path outputDirectory, std::vector<RenderMode> renderModes,
                          const ImageFormat imageFormat) -> ResultMessage<Renderer> {
        if (!std::holds_alternative<formats::PNG>(imageFormat)) {
            if (const auto width = rect.width() * REGION_SIDELENGTH_BLOCKS; width > WEBP_MAX_DIMENSION)
                return ERR(fmt::format("WebP format does not support images larger than {} pixels wide. Width was {}",
                    WEBP_MAX_DIMENSION, width));

            if (const auto height = rect.height() * REGION_SIDELENGTH_BLOCKS; height > WEBP_MAX_DIMENSION)
                return ERR(fmt::format("WebP format does not support images larger than {} pixels wide. Height was {}",
                    WEBP_MAX_DIMENSION, height));
        }
        try {
            return Renderer{rect, false, dimensionType, std::move(outputDirectory), std::move(renderModes), imageFormat};
        } catch (const std::bad_alloc&) {
            const auto width = rect.width() * REGION_SIDELENGTH_BLOCKS;
            const auto height = rect.height() * REGION_SIDELENGTH_BLOCKS;
            const auto bytes = static_cast<size_t>(width) * height * 4;
            return ERR(fmt::format("Failed to allocate memory for a {}x{} image ({} bytes)", width, height, bytes));
        }
    }

    auto Renderer::renderSegment(const ScannedOrder order, const int32_t sx, const int32_t sz,
                                 const int32_t rx, const int32_t rz,
                                 const SharedSegment &segment, const AdjacentSegments &adj) -> ErrorMessage {
        const auto key = tilingMode ? RegionLocation{rx, rz, dimensionType}.toRegionID() : 0UL;
        const auto baseOffsetX = tilingMode ? 0 : REGION_SIDELENGTH_BLOCKS * (rx - rect.minX);
        const auto baseOffsetY = tilingMode ? 0 : REGION_SIDELENGTH_BLOCKS * (rz - rect.minZ);

        const auto &registry = getRegistryWrapper(segment->protocolVersion);
        const auto minY = static_cast<int16_t>(dimensionMinSectionY(segment->dimensionType) * static_cast<int>(SIDELENGTH));

        const auto defaultBlockState = registry.air;
        const auto defaultBiomeType = registry.plains;

        std::vector<RenderContext<TopDownRenderMode>> *topDown;
        std::vector<RenderContext<HeightmapRenderMode>> *heightmap;
        std::vector<RenderContext<NewChunksRenderMode>> *newChunks;
        {
            std::lock_guard lock(*contextMutex);
            if (tilingMode && isFirst(order)) {
                topDownCtx[key] = filteredRenderContexts<TopDownRenderMode>(renderModes, REGION_SIDELENGTH_BLOCKS, REGION_SIDELENGTH_BLOCKS);
                newChunksCtx[key] = filteredRenderContexts<NewChunksRenderMode>(renderModes, REGION_SIDELENGTH_BLOCKS, REGION_SIDELENGTH_BLOCKS);
                heightmapCtx[key] = filteredRenderContexts<HeightmapRenderMode>(renderModes, REGION_SIDELENGTH_BLOCKS, REGION_SIDELENGTH_BLOCKS);
            }
            topDown = &topDownCtx.at(key);
            heightmap = &heightmapCtx.at(key);
            newChunks = &newChunksCtx.at(key);
        }
        for (auto &[mode, image] : *newChunks) {
            const auto &newChunksColor = mode.newChunkColor;
            if (const auto &infoOpt = segment->packed->info.snapshotFrom(segment->epoch)) {
                if (infoOpt->type == SegmentStateType::NEW) {
                    for (uint8_t z = 0; z < SIDELENGTH; z++) {
                        for (uint8_t x = 0; x < SIDELENGTH; x++) {
                            const auto imageX = baseOffsetX + SIDELENGTH * sx + x;
                            const auto imageY = baseOffsetY + SIDELENGTH * sz + z;

                            image.setPixel(imageX, imageY, newChunksColor);
                        }
                    }
                }
            }
        }
        const auto blockHeight = segment->packed->sectionCount * SIDELENGTH;
        for (auto &[mode, image] : *heightmap) {
            for (uint8_t z = 0; z < SIDELENGTH; z++) {
                for (uint8_t x = 0; x < SIDELENGTH; x++) {
                    const auto imageX = baseOffsetX + SIDELENGTH * sx + x;
                    const auto imageY = baseOffsetY + SIDELENGTH * sz + z;

                    if (const auto currentHeight = yLevel(mode.renderLayer, *segment, x, z, false, false); !transparent(currentHeight)) {
                        const auto value = static_cast<uint8_t>(255 * currentHeight / blockHeight);
                        image.setPixel(imageX, imageY, RGBA{value, value, value, 255});
                    }
                }
            }
        }
        for (auto &[mode, image] : *topDown) {
            const auto layer = mode.renderLayer;
            const auto &settings = mode.settings;
            for (uint8_t z = 0; z < SIDELENGTH; z++) {
                for (uint8_t x = 0; x < SIDELENGTH; x++) {
                    const auto imageX = baseOffsetX + SIDELENGTH * sx + x;
                    const auto imageY = baseOffsetY + SIDELENGTH * sz + z;

                    if (auto currentHeight = yLevel(layer, *segment, x, z, false, false); !transparent(currentHeight)) {
                        const auto blockState = getBlock(adj, x, currentHeight, z).value_or(defaultBlockState);
                        const auto biomeType = getBiome(adj, x, currentHeight, z).value_or(defaultBiomeType);
                        const auto worldY = static_cast<int16_t>(currentHeight + minY);

                        const auto liquid = registry.isLiquid(blockState);
                        const auto transparentGlass = settings.enableTransparentGlass() && registry.isGlass(blockState);
                        const auto transparentLiquid = settings.enableTransparentLiquids() && liquid;
                        auto transparent = transparentGlass || transparentLiquid;

                        const auto category = biomeBlockCategory(registry.mc, blockState);
                        const auto blendBiomesWater = settings.enableBiomeBlendingWater() && category == BiomeBlockCategory::WATER;
                        const auto blendBiomesFoliage = settings.enableBiomeBlendingFoliage() && (category == BiomeBlockCategory::FOLIAGE || category == BiomeBlockCategory::GRASS);
                        const auto blendBiomes = blendBiomesWater || blendBiomesFoliage;
                        const auto blendRadius = blendBiomesWater ? settings.biomeBlendRadiusWater() : settings.biomeBlendRadiusFoliage();

                        auto biomeMultiplier = registry.mc.biomeColorMultiplier(biomeType, worldY, blockState);
                        if (blendBiomes) blendedBiomeColor(registry, adj, category, blendRadius, layer, false, false, minY, currentHeight, x, z, biomeMultiplier);

                        auto color = registry.mc.blockStateColor(biomeMultiplier, blockState);
                        const auto opaqueColor = color;

                        if (transparent) {
                            const auto opaqueHeight = yLevel(layer, *segment, x, z, transparentLiquid, transparentGlass);
                            const auto renderOpaqueSurface = layer != RenderLayer::SKY || opaqueHeight != yLevel(RenderLayer::SURFACE, *segment, x, z, transparentLiquid, transparentGlass);
                            if (!zvcr::transparent(opaqueHeight) && renderOpaqueSurface) {
                                const auto opaqueBlockState = getBlock(adj, x, opaqueHeight, z).value_or(defaultBlockState);
                                const auto opaqueWorldY = static_cast<int16_t>(opaqueHeight + minY);

                                biomeMultiplier = registry.mc.biomeColorMultiplier(biomeType, opaqueWorldY, opaqueBlockState);
                                if (blendBiomes) blendedBiomeColor(registry, adj, category, blendRadius, layer, transparentLiquid, transparentGlass, minY, opaqueHeight, x, z, biomeMultiplier);

                                color = registry.mc.blockStateColor(biomeMultiplier, opaqueBlockState);
                                currentHeight = opaqueHeight;
                            } else {
                                color[3] = static_cast<uint8_t>(static_cast<float>(color[3]) * settings.opacity(registry, blockState));
                                transparent = false;
                            }
                        }
                        if (settings.enableShading()) {
                            const auto neighborHeight = sampleNeighborHeightBilinear(adj, settings, layer, transparentLiquid, transparentGlass, x, z, currentHeight);
                            if (const auto slope = static_cast<float>(currentHeight) - neighborHeight; slope != 0.0f) {
                                const auto slopeLuminanceMultiplier = std::clamp(
                                    1.0f + slope * settings.shadingContrast(),
                                    settings.shadingThresholdLow(),
                                    settings.shadingThresholdHigh()
                                );
                                color = mc::multiplyColor(color, slopeLuminanceMultiplier);
                            }
                        }
                        if (transparent)
                            color = mc::interpolate(color, opaqueColor, settings.opacity(registry, blockState));

                        if (liquid && settings.enableLiquidNoise()) {
                            const auto noiseValue = static_cast<float>(settings.noise(x, z) % 1000) / 1000.0f;
                            const auto noiseA = settings.liquidNoiseThresholdLow();
                            const auto noiseB = settings.liquidNoiseThresholdHigh();
                            const auto noiseMultiplier = noiseA + noiseValue * (noiseB - noiseA);

                            color = mc::multiplyColor(color, noiseMultiplier);
                        }
                        image.setPixel(imageX, imageY, color);
                    }
                }
            }
        }
        if (tilingMode && isLast(order))
            return save(rx, rz);

        return {};
    }

    auto Renderer::renderOverviewTiles(const RegionSource &sources, const size_t zoomLevel,
                                       const uint threads, Progress &progress, mc::Logger *logger) -> void {
        const auto previousZoomLevel = zoomLevel - 1;
        for (const auto &renderMode : renderModes) {
            const auto previousDirectory = std::visit([&](const auto &mode) {
                return modeDirectory(mode, outputDirectory, dimensionType, previousZoomLevel);
            }, renderMode);

            if ((!fs::exists(previousDirectory) || !fs::is_directory(previousDirectory)) && logger) {
                logger->log<mc::WARN>("Unable to find tiles directory for zoom level {} at {}. "
                         "Skipping {} overview tiles for this zoom level.",
                         previousZoomLevel, previousDirectory.string(), renderModeName(renderMode, dimensionType));
            }
        }
        const auto divisor = 1 << previousZoomLevel;

        absl::flat_hash_set<RegionCoordinates, RegionCoordinatesHash> tiles;
        for (const auto [rx, rz] : sources) {
            const auto tileX = roundToEven(static_cast<double>(rx) / divisor);
            const auto tileZ = roundToEven(static_cast<double>(rz) / divisor);

            tiles.emplace(tileX, tileZ);
        }
        progress.current = 0;
        progress.total = renderModes.size() * tiles.size();
        ThreadPool pool{threads};
        for (const auto [tileX, tileZ] : tiles) {
            pool.enqueue([&, tileX, tileZ] {
                for (const auto &renderMode : renderModes) {
                    const auto result = std::visit([&](const auto &mode) {
                        return mergeTilesDownscale(mode, tileX, tileZ, dimensionType, zoomLevel,
                                                   outputDirectory, imageFormat, progress);
                    }, renderMode);

                    if (!result && logger) {
                        logger->log<mc::ERROR>("Failed to merge & downscale tile images: {}", result.error());
                    }
                }
            });
        }
    }

    auto Renderer::save() -> ErrorMessage {
        return save(0, 0);
    }

    auto Renderer::save(const int32_t rx, const int32_t rz) -> ErrorMessage {
        TRY(save(topDownCtx, rx, rz));
        TRY(save(heightmapCtx, rx, rz));
        TRY(save(newChunksCtx, rx, rz));
        return {};
    }

    auto Renderer::modes() const -> const std::vector<RenderMode>& {
        return renderModes;
    }


    auto mergeTilesDownscale(AsyncImageBuffer &into,
                             const AsyncImageBuffer &tileTL, const AsyncImageBuffer &tileTR,
                             const AsyncImageBuffer &tileBL, const AsyncImageBuffer &tileBR) -> void {
        const auto w = into.width();
        const auto h = into.height();
        const auto hw = w / 2;
        const auto hh = h / 2;

        for (size_t y = 0; y < hh; ++y) {
            for (size_t x = 0; x < hw; ++x) {
                const auto c = tileTL.bilinearSample(2 * x, 2 * y);
                into.setPixel(x, y, c);
            }
        }
        for (size_t y = hh; y < h; ++y) {
            for (size_t x = 0; x < hw; ++x) {
                const auto c = tileBL.bilinearSample(2 * x, 2 * (y - hh));
                into.setPixel(x, y, c);
            }
        }
        for (size_t y = 0; y < hh; ++y) {
            for (size_t x = hw; x < w; ++x) {
                const auto c = tileTR.bilinearSample(2 * (x - hw), 2 * y);
                into.setPixel(x, y, c);
            }
        }
        for (size_t y = hh; y < h; ++y) {
            for (size_t x = hw; x < w; ++x) {
                const auto c = tileBR.bilinearSample(2 * (x - hw), 2 * (y - hh));
                into.setPixel(x, y, c);
            }
        }
    }

}
