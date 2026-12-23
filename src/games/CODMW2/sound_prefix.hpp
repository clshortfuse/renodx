#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <span>
#include <vector>

// Reuse ReShade's existing decoder without exporting zlib compatibility macros.
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include "../../../external/reshade/deps/fpng/src/basisu_miniz.h"
#undef MINIZ_NO_ZLIB_COMPATIBLE_NAMES

namespace mw2_sound_cache {

class DecodedPrefix {
  buminiz::mz_stream decoder_{};
  std::vector<uint8_t> bytes_;
  size_t size_ = 0;
  size_t decoded_ = 0;
  bool initialized_ = false;
  bool ended_ = false;
  bool failed_ = false;

 public:
  DecodedPrefix() = default;
  DecodedPrefix(const DecodedPrefix&) = delete;
  DecodedPrefix& operator=(const DecodedPrefix&) = delete;
  ~DecodedPrefix() { Reset(); }

  void Reset() {
    if (initialized_) {
      buminiz::mz_inflateEnd(&decoder_);
    }
    decoder_ = {};
    std::vector<uint8_t>{}.swap(bytes_);
    size_ = 0;
    decoded_ = 0;
    initialized_ = false;
    ended_ = false;
    failed_ = false;
  }

  bool Initialize(std::span<const uint8_t> compressed, uint32_t size) {
    Reset();
    if (compressed.empty() || compressed.size() > UINT32_MAX || size == 0) return false;
    try {
      // Stable output storage; only the requested prefix is initialized/decoded.
      bytes_.reserve(size);
    } catch (const std::bad_alloc&) {
      return false;
    }
    if (buminiz::mz_inflateInit2(&decoder_, -15) != buminiz::MZ_OK) {
      Reset();
      return false;
    }
    initialized_ = true;
    decoder_.next_in = compressed.data();
    decoder_.avail_in = static_cast<unsigned int>(compressed.size());
    size_ = size;
    return true;
  }

  bool Read(size_t offset, std::span<uint8_t> output, size_t* actual) {
    *actual = 0;
    if (!initialized_ || failed_ || offset > size_) return false;
    const size_t target = offset + std::min(output.size(), size_ - offset);
    if (target > bytes_.size()) {
      bytes_.resize(target);
    }
    while (decoded_ < target) {
      if (ended_) {
        failed_ = true;
        return false;
      }
      decoder_.next_out = bytes_.data() + decoded_;
      decoder_.avail_out = static_cast<unsigned int>(target - decoded_);
      const unsigned int input_before = decoder_.avail_in;
      const unsigned int output_before = decoder_.avail_out;
      const int result = buminiz::mz_inflate(&decoder_, buminiz::MZ_NO_FLUSH);
      decoded_ += output_before - decoder_.avail_out;
      ended_ = result == buminiz::MZ_STREAM_END;
      if ((result != buminiz::MZ_OK && result != buminiz::MZ_STREAM_END)
          || (input_before == decoder_.avail_in && output_before == decoder_.avail_out)) {
        failed_ = true;
        return false;
      }
    }
    *actual = target - offset;
    if (*actual != 0) {
      std::memcpy(output.data(), bytes_.data() + offset, *actual);
    }
    return true;
  }
};

}  // namespace mw2_sound_cache
