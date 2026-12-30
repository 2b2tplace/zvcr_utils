#pragma once

#include <absl/container/flat_hash_map.h>
#include <mc_cpp/registry/minecraft.hpp>
#include <zvcr_utils/types.hpp>
#include <mc_cpp/anvil/anvil_chunk.hpp>
#include <zvcr/region/paletted_delta_data.hpp>

namespace zvcr {

    struct RegistryWrapper {
        const mc::MinecraftRegistry &mc;

        mc::BlockState air;
        mc::BlockState cave_air;
        mc::BlockState void_air;

        mc::BlockType water;
        mc::BlockType lava;

        mc::BiomeType plains;
        mc::BiomeType the_void;

        absl::flat_hash_set<mc::BlockState> glassTypes;

        void load();

        [[nodiscard]]
        bool isAir(mc::BlockState state) const;

        [[nodiscard]]
        bool isLiquid(mc::BlockState state) const;

        [[nodiscard]]
        bool isGlass(mc::BlockState state) const;

        mc::anvil::UnpackedData<mc::anvil::Blocks> emptyMCABlockSection{};
        mc::anvil::UnpackedData<mc::anvil::Biomes> emptyMCABiomeSection{};

        UnpackedData<SECTION_SIZE_BLOCKS> emptyZVCRBlockSection{};
        UnpackedData<SECTION_SIZE_BIOMES> emptyZVCRBiomeSection{};

        PackedData<SECTION_SIZE_BLOCKS> emptyPackedZVCRBlockSection{};
        PackedData<SECTION_SIZE_BIOMES> emptyPackedZVCRBiomeSection{};
    };

    inline auto REGISTRY_WRAPPERS = absl::flat_hash_map<mc::SupportedMinecraftVersion, RegistryWrapper>{};

    [[nodiscard]]
    auto loadRegistryWrappers(const std::filesystem::path &parentDirectory) -> ErrorMessage;

    [[nodiscard]]
    auto loadRegistryWrappers(const std::filesystem::path &parentDirectory,
                              const std::vector<mc::SupportedMinecraftVersion> &mcVersions) -> ErrorMessage;

    [[nodiscard]]
    auto getRegistryWrapper(mc::SupportedMinecraftVersion mcVersion) -> const RegistryWrapper&;

    [[nodiscard]]
    auto getRegistryWrapper(uint16_t protocolVersion) -> const RegistryWrapper&;
}
