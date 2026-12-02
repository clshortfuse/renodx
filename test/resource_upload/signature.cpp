#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

#include "src/utils/resource_replace.hpp"

int main() {
  using namespace renodx::utils::resource;
  using namespace reshade::api;

  struct Layout {
    format texture_format;
    uint32_t width, height;
    uint16_t depth;
    uint32_t row_pitch, slice_pitch, source_size;
  };
  constexpr Layout layouts[] = {
      {format::r8_unorm, 4, 2, 1, 7, 20, 11},
      {format::r8_unorm, 4, 2, 3, 5, 13, 35},
      {format::bc1_unorm, 7, 5, 1, 20, 40, 36},
      {format::r1_unorm, 9, 2, 1, 5, 10, 7},
      {format::g8r8_g8b8_unorm, 5, 2, 1, 18, 36, 30},
  };
  std::array<uint8_t, 128> bytes{};
  for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = static_cast<uint8_t>(i);
  for (const auto& layout : layouts) {
    resource_desc desc{};
    desc.type = layout.depth == 1 ? resource_type::texture_2d : resource_type::texture_3d;
    desc.texture = {layout.width, layout.height, layout.depth, 1, layout.texture_format, 1};
    const subresource_data data{bytes.data(), layout.row_pitch, layout.slice_pitch};
    const auto expected_crc = renodx::utils::hash::ComputeCRC32(bytes.data(), layout.source_size);
    const auto signature = BuildUploadSignature(desc, data, 0, ResourceUploadSource::INITIAL_DATA);
    if (!signature || signature->source_size != layout.source_size || signature->crc32 != expected_crc) {
      std::fprintf(stderr, "Incorrect upload signature for %ux%ux%u (expected %u bytes)\n",
                   layout.width, layout.height, static_cast<unsigned>(layout.depth), layout.source_size);
      return 1;
    }
    if (layout.depth != 1) continue;
    replace::DeviceData observations;
    const replace::MatchContext context{.upload_path = replace::UploadPath::CREATE_RESOURCE};
    if (replace::RecordObservation(&observations, context, desc, data, false) == 0
        || observations.observations.size() != 1
        || observations.observations.front().crc32 != expected_crc
        || observations.observations.front().sample_bytes != std::vector<uint8_t>(bytes.begin(), bytes.begin() + layout.source_size)) {
      std::fprintf(stderr, "Incorrect replacement observation for %ux%u (expected %u bytes)\n",
                   layout.width, layout.height, layout.source_size);
      return 1;
    }
  }
}
