#pragma once

#include <zvcr_utils/cli/commands/command_base.hpp>
#include <zvcr_utils/cli/arguments/filepath_argument.hpp>
#include <zvcr_utils/cli/arguments/generic_argument.hpp>
#include <zvcr_utils/cli/arguments/dimension_argument.hpp>
#include <zvcr_utils/cli/arguments/region_source_argument.hpp>
#include <zvcr_utils/cli/arguments/range_argument.hpp>
#include <zvcr_utils/cli/arguments/color_argument.hpp>
#include <zvcr_utils/cli/arguments/image_format_argument.hpp>
#include <zvcr_utils/cli/arguments/flag_argument.hpp>
#include <zvcr_utils/cli/arguments/string_argument.hpp>
#include <zvcr_utils/core/render.hpp>

namespace zvcr {

    [[nodiscard]]
    auto createRenderer(bool tilingMode, DimensionType dimensionType,
                        fs::path outPath, std::vector<RenderMode> renderModes,
                        const ImageFormat &imageFormat,
                        const RegionSource &sources) -> ResultMessage<Renderer>;

    class RenderCommand final : public Command {
    public:
        RenderCommand(): Command("render", "Renders 2D views of zvcr files into images") {}

        auto execute(const CommandLine &cli) -> ErrorMessage override;

    private:
        DimensionArgument dimensionArg = argument(DimensionArgument::create());
        FilepathArgument inArg = argument(FilepathArgument{{
            .name = "in",
            .valueMock = "zvcr-directories",
            .variadic = true
        }});
        RegionSourceArgument inputsArg = argument(RegionSourceArgument::create());
        RangeArgument zoomLevelsArg = argument(RangeArgument{{
            .name = "zoom-levels",
            .defaultValue = Range{0, 10},
            .description = "zoom levels to use for tiling mode; ignored when not using tiling mode",
            .variadic = true
        }});
        FilepathArgument outArg = argument(FilepathArgument{{
            .name = "out",
            .valueMock = "output-directory"
        }});
        FlagArgument tilingModeArg = argument(FlagArgument{{
            .name = "tiles",
            .defaultValue = false,
            .description = "output tiled mosaic images per zoom level instead of single rendered images",
        }});
        ImageFormatArgument imageFormatArg = argument(ImageFormatArgument{{
            .name = "image-format",
            .description = "file format of the output images; defaults to png for single images, webp for tile images",
            .displayAsOptional = true
        }});
        FlagArgument lossyWebpArg = argument(FlagArgument{{
            .name = "lossy-webp",
            .defaultValue = false
        }});
        GenericArgument<float> webpQualityArg = argument(GenericArgument<float>{{
            .name = "webp-quality",
            .defaultValue = 0.9f,
            .description = "quality of webp output; only applies when using -lossy-webp"
        }, 0.0f, 1.0f});
        TimestampArgument epochArg = argument(epochArgument());
        GenericArgument<size_t> threadsArg = argument(threadsArgument());
        FilepathArgument registriesArg = argument(FilepathArgument::registries());
        FlagArgument biomeBlendingFoliageArg = argument(FlagArgument{{
            .name = "biome-blending-foliage",
            .defaultValue = false
        }});
        GenericArgument<int> biomeBlendRadiusFoliageArg = argument(GenericArgument<int>{{
            .name = "biome-blend-radius-foliage",
            .defaultValue = 1
        }, 1, 16});
        FlagArgument biomeBlendingWaterArg = argument(FlagArgument{{
            .name = "biome-blending-water",
            .defaultValue = false
        }});
        GenericArgument<int> biomeBlendRadiusWaterArg = argument(GenericArgument<int>{{
            .name = "biome-blend-radius-water",
            .defaultValue = 2
        }, 1, 16});
        FlagArgument transparentLiquidsArg = argument(FlagArgument{{
            .name = "transparent-liquids",
            .defaultValue = true
        }});
        GenericArgument<float> waterOpacityArg = argument(GenericArgument<float>{{
            .name = "water-opacity",
            .defaultValue = 0.75f,
        }, 0.0f, 1.0f});
        GenericArgument<float> lavaOpacityArg = argument(GenericArgument<float>{{
            .name = "water-opacity",
            .defaultValue = 0.9f,
        }, 0.0f, 1.0f});
        FlagArgument transparentGlassArg = argument(FlagArgument{{
            .name = "transparent-glass",
            .defaultValue = true
        }});
        GenericArgument<float> glassOpacityArg = argument(GenericArgument<float>{{
            .name = "water-opacity",
            .defaultValue = 0.25f,
        }, 0.0f, 1.0f});
        FlagArgument shadeArg = argument(FlagArgument{{
            .name = "shade",
            .defaultValue = true
        }});
        GenericArgument<float> lightSourceAngleDegreesArg = argument(GenericArgument<float>{{
            .name = "light-source-angle",
            .defaultValue = 90.0f,
            .description = "measured in degrees; controls the shading/lighting direction",
        }, 0.0f, 360.0f});
        GenericArgument<float> shadingContrastArg = argument(GenericArgument<float>{{
            .name = "shading-contrast",
            .defaultValue = 0.25f,
        }, 0.0f, 1.0f});
        GenericArgument<float> shadingThresholdLowArg = argument(GenericArgument<float>{{
            .name = "shading-threshold-low",
            .defaultValue = 0.6f,
            .description = "lighting multiplier for shadows"
        }});
        GenericArgument<float> shadingThresholdHighArg = argument(GenericArgument<float>{{
            .name = "shading-threshold-high",
            .defaultValue = 1.4f,
            .description = "lighting multiplier for highlights"
        }});
        FlagArgument liquidNoiseArg = argument(FlagArgument{{
            .name = "liquid-noise",
            .defaultValue = false
        }});
        GenericArgument<float> liquidNoiseThresholdLowArg = argument(GenericArgument<float>{{
            .name = "liquid-noise-threshold-low",
            .defaultValue = 0.94f,
            .description = "lighting multiplier for liquid noise (low)"
        }});
        GenericArgument<float> liquidNoiseThresholdHighArg = argument(GenericArgument<float>{{
            .name = "liquid-noise-threshold-high",
            .defaultValue = 1.06f,
            .description = "lighting multiplier for liquid noise (high)"
        }});
        FlagArgument defaultLayers = argument(FlagArgument{{
            .name = "default-layers",
            .defaultValue = true,
            .description = "include default layers (see below)"
        }});
        FlagArgument normalArg = argument(FlagArgument{{
            .name = "normal",
            .description = "renders the world from above into a single layer. defaults to true for single renders (overworld & end)",
            .displayAsOptional = true
        }});
        ColorArgument normalDefaultColorArg = argument(ColorArgument{{
            .name = "normal-default-color",
            .defaultValue = RGBA{0, 0, 0, 255}
        }});
        StringArgument normalFilenameArg = argument(StringArgument{{
            .name = "normal-filename",
            .displayAsOptional = true
        }});
        FlagArgument skyArg = argument(FlagArgument{{
            .name = "sky",
            .description = "selectively renders the sky layer as an overlay with transparency. defaults to true for tiled images (overworld & end)",
            .displayAsOptional = true
        }});
        ColorArgument skyDefaultColorArg = argument(ColorArgument{{
            .name = "sky-default-color",
            .defaultValue = RGBA{0, 0, 0, 0},
            .alwaysDisplayDefault = true
        }});
        StringArgument skyFilenameArg = argument(StringArgument{{
            .name = "sky-filename",
            .displayAsOptional = true
        }});
        FlagArgument surfaceArg = argument(FlagArgument{{
            .name = "surface",
            .description = "selectively renders the surface layer as a base image to overlay the sky on top of. defaults to true for tiled images (overworld & end)",
            .displayAsOptional = true
        }});
        ColorArgument surfaceDefaultColorArg = argument(ColorArgument{{
            .name = "surface-default-color",
            .defaultValue = RGBA{0, 0, 0, 255}
        }});
        StringArgument surfaceFilenameArg = argument(StringArgument{{
            .name = "surface-filename",
            .displayAsOptional = true
        }});
        FlagArgument cavesArg = argument(FlagArgument{{
            .name = "caves",
            .description = "selectively renders the caves layer of the world underground. defaults to true for single renders and tiled images (nether)",
            .displayAsOptional = true
        }});
        ColorArgument cavesDefaultColorArg = argument(ColorArgument{{
            .name = "caves-default-color",
            .description = "defaults to black in overworld & end, the color of netherrack in nether",
            .displayAsOptional = true
        }});
        StringArgument cavesFilenameArg = argument(StringArgument{{
            .name = "caves-filename",
            .displayAsOptional = true
        }});
        FlagArgument normalHeightmapArg = argument(FlagArgument{{
            .name = "normal-heightmap",
            .defaultValue = false,
            .description = "renders a heightmap of the normal layer"
        }});
        ColorArgument normalHeightmapDefaultColorArg = argument(ColorArgument{{
            .name = "normal-heightmap-default-color",
            .defaultValue = RGBA{0, 0, 0, 255}
        }});
        StringArgument normalHeightmapFilenameArg = argument(StringArgument{{
            .name = "normal-heightmap-filename",
            .displayAsOptional = true
        }});
        FlagArgument skyHeightmapArg = argument(FlagArgument{{
            .name = "sky-heightmap",
            .defaultValue = false,
            .description = "renders a heightmap of the sky layer"
        }});
        ColorArgument skyHeightmapDefaultColorArg = argument(ColorArgument{{
            .name = "sky-heightmap-default-color",
            .defaultValue = RGBA{0, 0, 0, 255}
        }});
        StringArgument skyHeightmapFilenameArg = argument(StringArgument{{
            .name = "sky-heightmap-filename",
            .displayAsOptional = true
        }});
        FlagArgument surfaceHeightmapArg = argument(FlagArgument{{
            .name = "surface-heightmap",
            .defaultValue = false,
            .description = "renders a heightmap of the surface layer"
        }});
        ColorArgument surfaceHeightmapDefaultColorArg = argument(ColorArgument{{
            .name = "surface-heightmap-default-color",
            .defaultValue = RGBA{0, 0, 0, 255}
        }});
        StringArgument surfaceHeightmapFilenameArg = argument(StringArgument{{
            .name = "surface-heightmap-filename",
            .displayAsOptional = true
        }});
        FlagArgument cavesHeightmapArg = argument(FlagArgument{{
            .name = "caves-heightmap",
            .defaultValue = false,
            .description = "renders a heightmap of the caves layer"
        }});
        ColorArgument cavesHeightmapDefaultColorArg = argument(ColorArgument{{
            .name = "caves-heightmap-default-color",
            .defaultValue = RGBA{0, 0, 0, 255}
        }});
        StringArgument cavesHeightmapFilenameArg = argument(StringArgument{{
            .name = "caves-heightmap-filename",
            .displayAsOptional = true
        }});
        FlagArgument newChunksArg = argument(FlagArgument{{
            .name = "new-chunks",
            .description = "selectively renders a new chunks overlay layer. defaults to true for tiled images",
            .displayAsOptional = true
        }});
        ColorArgument newChunkColorArg = argument(ColorArgument{{
            .name = "new-chunk-color",
            .defaultValue = RGBA{255, 0, 0, 255}
        }});
        ColorArgument oldChunkColorArg = argument(ColorArgument{{
            .name = "old-chunk-color",
            .defaultValue = RGBA{0, 0, 0, 0},
            .alwaysDisplayDefault = true
        }});
        StringArgument newChunksFilenameArg = argument(StringArgument{{
            .name = "new-chunks-filename",
            .displayAsOptional = true
        }});
        FlagArgument webFilenamesArg = argument(FlagArgument{{
            .name = "web-filenames",
            .defaultValue = true,
            .description = "use filenames compatible with the 2b2t.place website. only applies when using tiled images"
        }});
    };
}
