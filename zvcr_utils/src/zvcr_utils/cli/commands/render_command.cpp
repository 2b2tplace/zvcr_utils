#include <zvcr_utils/cli/commands/render_command.hpp>
#include <zvcr_utils/cli/command_line.hpp>
#include <zvcr_utils/util/registry_wrapper.hpp>
#include <zvcr_utils/core/render.hpp>
#include <zvcr/io/file_type.hpp>

#include "../../../../../cmake-build-debug/_deps/fmt-src/include/fmt/ranges.h"

namespace zvcr {

    auto createRenderer(const bool tilingMode, const DimensionType dimensionType,
                        fs::path outPath, std::vector<RenderMode> renderModes,
                        const ImageFormat &imageFormat,
                        const RegionSource &sources) -> ResultMessage<Renderer> {
        if (tilingMode) return Renderer::tiling(dimensionType, std::move(outPath), std::move(renderModes), imageFormat);

        Rect rect{
            .minX = INT_MAX,
            .minZ = INT_MAX,
            .maxX = INT_MIN,
            .maxZ = INT_MIN
        };
        for (const auto [rx, rz] : sources) {
            if (rx < rect.minX) rect.minX = rx;
            if (rz < rect.minZ) rect.minZ = rz;
            if (rx > rect.maxX) rect.maxX = rx;
            if (rz > rect.maxZ) rect.maxZ = rz;
        }
        ++rect.maxX;
        ++rect.maxZ;

        auto rendererResult = Renderer::single(rect, dimensionType, std::move(outPath), std::move(renderModes), imageFormat);
        if (!rendererResult)
            return ERR(fmt::format("Unable to create single rendered image: {}", rendererResult.error()));

        return *rendererResult;
    }

    auto RenderCommand::execute(const CommandLine &cli) -> ErrorMessage {
        const auto &args = cli.parser;

        const auto &registriesPath = TRY(registriesArg.get(args));
        TRY(loadRegistryWrappers(registriesPath));

        const auto dimensionType = TRY(dimensionArg.get(args));
        const auto &sourcePaths = TRY(inArg.parseAll(args));
        auto sourcesResult = inputsArg.parseAsSource(args, sourcePaths, dimensionType, extension);
        if (!sourcesResult) return ERR(sourcesResult.error());

        const auto &sources = **sourcesResult;
        if (sources.size() == 0) return ERR("No sources were found in the provided area / source directory.");

        auto outPath = TRY(outArg.get(args));
        const auto threads = TRY(threadsArg.get(args));
        const auto epoch = TRY(epochArg.get(args));
        const auto tilingMode = TRY(tilingModeArg.get(args));
        const auto zoomLevels = TRY(zoomLevelsArg.parseValues(args));
        const auto lossyWebP = TRY(lossyWebpArg.get(args));
        const auto webp = lossyWebP
                        ? ImageFormat{formats::LossyWebP{TRY(webpQualityArg.get(args))}}
                        : ImageFormat{formats::LosslessWebP{}};

        ImageFormat imageFormat;
        if (const auto imageFormatType = TRY(imageFormatArg.parse(args)); imageFormatType) {
            imageFormat = *imageFormatType == ImageFormatType::PNG ? formats::PNG{} : webp;
        } else {
            imageFormat = tilingMode ? webp : formats::PNG{};
        }
        const auto imageFormatType = std::holds_alternative<formats::PNG>(imageFormat) ? ImageFormatType::PNG : ImageFormatType::WEBP;

        cli.log<mc::INFO>("Rendering regions in dimension {} from {} sources at epoch {}", dimensionName(dimensionType), sourcePaths.size(), epoch);
        cli.log<mc::INFO>("Sources (zvcr):");
        for (const auto &path : sourcePaths) {
            cli.log<mc::INFO>("- {}", path.string());
        }
        cli.log<mc::INFO>("Destination ({}, {}): {}", imageFormatArg.stringify(imageFormatType),
            tilingMode ? "tiled images" : "single render", outPath.string());

        cli.log<mc::INFO>("Using {} threads to render {} region files", threads, sources.size());
        if (tilingMode) {
            if (zoomLevels.empty()) return ERR("No zoom levels selected for tiling mode.");

            cli.log<mc::INFO>("Rendering {} zoom levels: {}", zoomLevels.size(), fmt::join(zoomLevels, ", "));
        }

        TopDownRenderSettings settings{};
        settings.enableBiomeBlendingFoliage(TRY(biomeBlendingFoliageArg.get(args)))
                .enableBiomeBlendingWater(TRY(biomeBlendingWaterArg.get(args)))
                .enableLiquidNoise(TRY(liquidNoiseArg.get(args)))
                .enableShading(TRY(shadeArg.get(args)))
                .enableTransparentGlass(TRY(transparentGlassArg.get(args)))
                .enableTransparentLiquids(TRY(transparentLiquidsArg.get(args)))
                .biomeBlendRadiusFoliage(static_cast<uint8_t>(TRY(biomeBlendRadiusFoliageArg.get(args))))
                .biomeBlendRadiusWater(static_cast<uint8_t>(TRY(biomeBlendRadiusWaterArg.get(args))))
                .glassOpacity(TRY(glassOpacityArg.get(args)))
                .lavaOpacity(TRY(lavaOpacityArg.get(args)))
                .waterOpacity(TRY(waterOpacityArg.get(args)))
                .lightSourceAngleDegrees(TRY(lightSourceAngleDegreesArg.get(args)))
                .liquidNoiseThresholdLow(TRY(liquidNoiseThresholdLowArg.get(args)))
                .liquidNoiseThresholdHigh(TRY(liquidNoiseThresholdHighArg.get(args)))
                .shadingContrast(TRY(shadingContrastArg.get(args)))
                .shadingThresholdLow(TRY(shadingThresholdLowArg.get(args)))
                .shadingThresholdHigh(TRY(shadingThresholdHighArg.get(args)));

        std::vector<RenderMode> renderModes;
        const auto defaults = TRY(defaultLayers.get(args));
        const auto webFilenames = TRY(webFilenamesArg.get(args));

        auto surfaceFilename = TRY(surfaceFilenameArg.parse(args));
        if (dimensionType != DimensionType::NETHER && !surfaceFilename && webFilenames)
            surfaceFilename = "base";

        auto skyFilename = TRY(skyFilenameArg.parse(args));
        if (dimensionType != DimensionType::NETHER && !skyFilename && webFilenames)
            skyFilename = "overlay";

        auto cavesFilename = TRY(cavesFilenameArg.parse(args));
        if (dimensionType == DimensionType::NETHER && !cavesFilename && webFilenames)
            cavesFilename = "base";

        if (TRY(normalArg.parse(args)).value_or(defaults && !tilingMode && dimensionType != DimensionType::NETHER)) {
            renderModes.emplace_back(TopDownRenderMode{
                .settings = settings,
                .renderLayer = RenderLayer::NORMAL,
                .defaultColor = TRY(normalDefaultColorArg.get(args)),
                .overrideName = TRY(normalFilenameArg.parse(args))
            });
        }
        if (TRY(skyArg.parse(args)).value_or(defaults && tilingMode && dimensionType != DimensionType::NETHER)) {
            renderModes.emplace_back(TopDownRenderMode{
                .settings = settings,
                .renderLayer = RenderLayer::SKY,
                .defaultColor = TRY(skyDefaultColorArg.get(args)),
                .overrideName = skyFilename
            });
        }
        if (TRY(surfaceArg.parse(args)).value_or(defaults && tilingMode && dimensionType != DimensionType::NETHER)) {
            renderModes.emplace_back(TopDownRenderMode{
                .settings = settings,
                .renderLayer = RenderLayer::SURFACE,
                .defaultColor = TRY(surfaceDefaultColorArg.get(args)),
                .overrideName = surfaceFilename
            });
        }
        if (TRY(cavesArg.parse(args)).value_or(defaults && dimensionType == DimensionType::NETHER)) {
            const auto &netherrackColor = getRegistryWrapper(mc::RELEASE_1_21_4).mc.blocks.blockStateRenderProperties("netherrack").color;
            renderModes.emplace_back(TopDownRenderMode{
                .settings = settings,
                .renderLayer = RenderLayer::CAVES,
                .defaultColor = TRY(cavesDefaultColorArg.parse(args))
                    .value_or(dimensionType == DimensionType::NETHER ? netherrackColor : RGBA{0, 0, 0, 255}),
                .overrideName = cavesFilename
            });
        }
        if (TRY(normalHeightmapArg.get(args))) {
            renderModes.emplace_back(HeightmapRenderMode{
                .renderLayer = RenderLayer::NORMAL,
                .defaultColor = TRY(normalHeightmapDefaultColorArg.get(args)),
                .overrideName = TRY(normalHeightmapFilenameArg.parse(args))
            });
        }
        if (TRY(skyHeightmapArg.get(args))) {
            renderModes.emplace_back(HeightmapRenderMode{
                .renderLayer = RenderLayer::SKY,
                .defaultColor = TRY(skyHeightmapDefaultColorArg.get(args)),
                .overrideName = TRY(skyHeightmapFilenameArg.parse(args))
            });
        }
        if (TRY(surfaceHeightmapArg.get(args))) {
            renderModes.emplace_back(HeightmapRenderMode{
                .renderLayer = RenderLayer::SURFACE,
                .defaultColor = TRY(surfaceHeightmapDefaultColorArg.get(args)),
                .overrideName = TRY(surfaceHeightmapFilenameArg.parse(args))
            });
        }
        if (TRY(cavesHeightmapArg.get(args))) {
            renderModes.emplace_back(HeightmapRenderMode{
                .renderLayer = RenderLayer::CAVES,
                .defaultColor = TRY(cavesHeightmapDefaultColorArg.get(args)),
                .overrideName = TRY(cavesHeightmapFilenameArg.parse(args))
            });
        }
        if (TRY(newChunksArg.parse(args)).value_or(defaults && tilingMode)) {
            renderModes.emplace_back(NewChunksRenderMode{
                .newChunkColor = TRY(newChunkColorArg.get(args)),
                .defaultColor = TRY(oldChunkColorArg.get(args)),
                .overrideName = TRY(newChunksFilenameArg.parse(args))
            });
        }
        if (renderModes.empty())
            return ERR("No render layers were selected. At least one render layer is required.");

        cli.log<mc::INFO>("Selected render layers ({}):", renderModes.size());
        for (const auto &renderMode : renderModes) {
            const auto directory = std::visit([&](const auto &mode) {
                return tilingMode ? modeDirectory(mode, outPath, dimensionType, 0) : outPath;
            }, renderMode);
            const auto directoryStr = directory.string();

            if (std::holds_alternative<TopDownRenderMode>(renderMode)) {
                cli.log<mc::INFO>("- top-down ({}) => {}", renderLayerName(std::get<TopDownRenderMode>(renderMode).renderLayer), directoryStr);
                continue;
            }
            if (std::holds_alternative<HeightmapRenderMode>(renderMode)) {
                cli.log<mc::INFO>("- heightmap ({}) => {}", renderLayerName(std::get<HeightmapRenderMode>(renderMode).renderLayer), directoryStr);
                continue;
            }
            if (std::holds_alternative<NewChunksRenderMode>(renderMode))
                cli.log<mc::INFO>("- new-chunks => {}", directoryStr);
        }
        auto renderer = TRY(createRenderer(tilingMode, dimensionType, std::move(outPath), std::move(renderModes), imageFormat, sources));
        const auto parameters = ScanningParameters {
            .sourcePaths = sourcePaths,
            .dimensionType = dimensionType,
            .epoch = epoch,
            .threads = threads,
        };
        auto ctx = ScanningContext{parameters};
        auto progress = Progress{};
        if (!tilingMode || zoomLevels.contains(0)) {
            auto progressWatch = watchProgress(cli.logger, progress);
            ctx.scan(sources, [&](const ScannedOrder order, const int32_t sx, const int32_t sz, const int32_t rx, const int32_t rz,
                              const SharedSegment &segment, const AdjacentSegments &adj) {
                if (const auto result = renderer.renderSegment(order, sx, sz, rx, rz, segment, adj); !result)
                    cli.log<mc::ERROR>("Failed to save some tile images: {}", result.error());
            }, &progress);
            progressWatch.join();
        }
        if (!tilingMode) {
            cli.log<mc::INFO>("Finished rendering; Saving rendered images at '{}'", fs::absolute(renderer.outputDirectory).string());

            if (const auto result = renderer.save(); !result)
                cli.log<mc::ERROR>("Failed to save images: {}", result.error());

            return {};
        }
        if (zoomLevels.empty()) return {};

        for (const auto zoomLevel : zoomLevels) {
            if (zoomLevel == 0) continue;
            cli.log<mc::INFO>("Creating overview tiles for zoom level {}", zoomLevel);

            const auto previousZoomLevel = zoomLevel - 1;
            for (const auto &renderMode : renderer.modes()) {
                const auto previousDirectory = std::visit([&](const auto &mode) {
                    return modeDirectory(mode, renderer.outputDirectory, dimensionType, previousZoomLevel);
                }, renderMode);
                if (!fs::exists(previousDirectory) || !fs::is_directory(previousDirectory)) {
                    cli.log<mc::WARN>("Unable to find tiles directory for zoom level {} at {}. "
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
            progress.total = renderer.modes().size() * tiles.size();

            ThreadPool pool{threads};
            auto progressWatch = watchProgress(cli.logger, progress);
            for (const auto [tileX, tileZ] : tiles) {
                pool.enqueue([&, tileX, tileZ] {
                    for (const auto &renderMode : renderer.modes()) {
                        const auto result = std::visit([&](const auto &mode) {
                            return mergeTilesDownscale(mode, tileX, tileZ, dimensionType, zoomLevel,
                                                       renderer.outputDirectory, imageFormat, progress);
                        }, renderMode);

                        if (!result) {
                            cli.log<mc::ERROR>("Failed to merge & downscale tile images: {}", result.error());
                        }
                    }
                });
            }
            progressWatch.join();
        }
        return {};
    }
}
