#pragma once

#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "engine/render/mesh.h"

namespace pt {
class Vfs;
}

namespace pt::game {

struct VertexAnimCache;

void LoadConceptNatives(Vfs& vfs);
void SetConceptNative(std::string name, std::vector<Vertex> vertices);

bool RestoreConceptModel(std::vector<uint8_t>& glb, const std::filesystem::path& folder, std::string* error);

// On successful streamed loads, the cache takes ownership of the open file.
bool ReadConceptFrames(std::ifstream& stream, uint64_t available, VertexAnimCache& out, bool stream_blocks);

}
