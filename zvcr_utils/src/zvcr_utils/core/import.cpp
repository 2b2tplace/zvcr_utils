#include <zvcr_utils/core/import.hpp>
#include <zvcr/region/paletted_delta_data.hpp>
#include <mc_cpp/anvil/anvil_chunk.hpp>

namespace zvcr {
    auto createZVCRSegment(const RegistryWrapper &registry, DimensionType dimensionType,
                           const mc::NbtFile &chunkNBT, const time_t timestamp) -> ResultMessage<std::shared_ptr<Segment>> {
        auto status = chunkNBT.read<std::string>("Status");
        mc::stripMinecraftNamespace(&status);
        if (status != "full" && status != "spawn" && status != "light") return nullptr;

        const auto chunk = mc::anvil::Chunk::readSections(chunkNBT, registry.mc);
        if (!chunk) return nullptr;

        const auto &properties = dimensionProperties(dimensionType);
        const auto minSectionY = properties.minY / static_cast<int32_t>(SEGMENT_SIDELENGTH_BLOCKS);

        auto segment = std::make_shared<Segment>(dimensionType);
        for (const auto &section : chunk->sections) {
            const auto i = static_cast<size_t>(section.yLevel - minSectionY);
            if (i >= segment->blockSections.sections.size() || i >= segment->biomeSections.sections.size()) continue;

            IGNORE(segment->blockSections.sections[i].insertSnapshot(PackedSnapshot{
                PackedData<SECTION_SIZE_BLOCKS>::pack(section.unpackedBlockData), timestamp
            }));
            IGNORE(segment->biomeSections.sections[i].insertSnapshot(PackedSnapshot{
                PackedData<SECTION_SIZE_BIOMES>::pack(section.unpackedBiomeData), timestamp
            }));
        }
        for (size_t i = 0; i < segment->sectionCount; i++) {
            if (i >= segment->blockSections.sections.size() || i >= segment->biomeSections.sections.size()) continue;

            if (auto &blockSection = segment->blockSections.sections[i]; blockSection.reverseDeltas.empty()) {
                IGNORE(blockSection.insertSnapshot(PackedSnapshot{registry.emptyPackedZVCRBlockSection, timestamp}));
            }
            if (auto &biomeSection = segment->biomeSections.sections[i]; biomeSection.reverseDeltas.empty()) {
                IGNORE(biomeSection.insertSnapshot(PackedSnapshot{registry.emptyPackedZVCRBiomeSection, timestamp}));
            }
        }
        std::vector<TileEntity> tileEntities;
        for (auto &tileEntityNBT : chunk->tileEntities.values) {
            if (!tileEntityNBT || tileEntityNBT->getType() != mc::NbtType::COMPOUND) continue;

            auto &compound = dynamic_cast<mc::NbtCompound&>(*tileEntityNBT);
            if (!compound.contains<std::string>("id"))
                return ERR(fmt::format("Invalid tile entity: Field 'id' is missing ({})", mc::stringifyNbt(compound)));

            for (const auto &field : {"x", "y", "z"}) {
                if (!compound.contains<int32_t>(field))
                    return ERR(fmt::format("Invalid tile entity: Field '{}' is missing ({})", field, mc::stringifyNbt(compound)));
            }
            auto *id = &compound.get<std::string>("id")->value;
            mc::stripMinecraftNamespace(id);

            const auto type = registry.mc.tileEntityId(*id);
            if (type == mc::MISSING_TILE_ENTITY_TYPE)
                return ERR(fmt::format("Invalid tile entity: Unresolved ID '{}'", *id));

            const auto x = compound.read<int32_t>("x");
            const auto y = compound.read<int32_t>("y") - static_cast<int32_t>(SEGMENT_SIDELENGTH_BLOCKS * minSectionY);
            const auto z = compound.read<int32_t>("z");

            compound.entries.erase("id");
            compound.entries.erase("keepPacked");
            compound.entries.erase("x");
            compound.entries.erase("y");
            compound.entries.erase("z");

            std::ostringstream oss;
            compound.writeWithType(oss);
            const auto &nbtStr = oss.str();
            std::vector<uint8_t> nbtBytes{nbtStr.begin(), nbtStr.end()};

            tileEntities.emplace_back(
                static_cast<uint32_t>(type),
                TileEntityPosition{
                    .x = static_cast<uint8_t>(x),
                    .z = static_cast<uint8_t>(z),
                    .y = static_cast<uint16_t>(y)
                },
                nbtBytes
            );
        }
        IGNORE(segment->tileEntities.insertSnapshot(timestamp, tileEntities));
        return segment;
    }

    auto createZVCRRegion(const RegistryWrapper &registry, const DimensionType dimensionType,
                          const mc::anvil::Region &mcRegion, Region &region,
                          const result::Option<time_t> &epochOverride) -> ErrorMessage {
        for (uint8_t x = 0; x < mc::anvil::REGION_SIDELENGTH_CHUNKS; x++) {
            for (uint8_t z = 0; z < mc::anvil::REGION_SIDELENGTH_CHUNKS; z++) {
                if (!mcRegion.hasChunkViewAt(x, z)) continue;

                const auto &chunkView = mcRegion.chunkViewAt(x, z);
                const auto timestamp = epochOverride.value_or(static_cast<time_t>(chunkView.timestamp));
                const auto chunkNBT = mcRegion.readChunkNbtAt(x, z);
                const auto segment = TRY(createZVCRSegment(registry, dimensionType, chunkNBT, timestamp));
                region.set(x, z, segment);
            }
        }
        return {};
    }
}
