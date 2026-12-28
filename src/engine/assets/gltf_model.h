#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "engine/assets/fmdl.h"

namespace pt {

class Vfs;

// For an immutable GLB, backing_file lets embedded images be reread after data is released.
bool LoadGltfModel(std::span<const uint8_t> data, const std::string& asset_path, const FmdlModel* original, FmdlModel& out,
                   std::string* error, std::string_view only_node = {}, const std::filesystem::path& backing_file = {});

bool LoadModelFile(const Vfs& vfs, const std::string& path, FmdlModel& out);
bool LoadModelFile(const Vfs& vfs, const std::string& path, const std::vector<uint8_t>* game_bytes, FmdlModel& out);

}
