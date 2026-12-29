#pragma once

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#include <array>
#include <bit>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <limits>
#include <ranges>
#include <type_traits>
#include <utility>

// NOLINTBEGIN(readability-identifier-naming)
namespace renodx::utils {

template <std::size_t Count, typename Word = std::size_t>
class FlaggedBits {
  static_assert(std::is_unsigned_v<Word> && !std::is_same_v<Word, bool>);

 public:
  static constexpr std::size_t WORD_BITS = std::numeric_limits<Word>::digits;
  static constexpr std::size_t LEVEL_COUNT = [] {
    std::size_t levels = 1;
    for (std::size_t bits = Count; bits > WORD_BITS; ++levels) {
      bits = (bits / WORD_BITS) + (bits % WORD_BITS != 0u ? 1u : 0u);
    }
    return levels;
  }();
  static constexpr auto LEVEL_OFFSETS = [] {
    std::array<std::size_t, LEVEL_COUNT + 1u> offsets{};
    std::size_t bits = Count;
    for (std::size_t level = 0; level < LEVEL_COUNT; ++level) {
      bits = (bits / WORD_BITS) + (bits % WORD_BITS != 0u ? 1u : 0u);
      offsets[level + 1u] = offsets[level] + bits;
    }
    return offsets;
  }();

  void set(std::size_t index) {
    assert(index < Count);
    for (std::size_t level = 0; level < LEVEL_COUNT; ++level) {
      const auto word = index / WORD_BITS;
      const auto previous = words_[LEVEL_OFFSETS[level] + word];
      words_[LEVEL_OFFSETS[level] + word] |= Word{1} << (index % WORD_BITS);
      if (previous != 0u) return;
      index = word;
    }
  }
  void setRange(std::size_t first, std::size_t length) {
    assert(first <= Count && length <= Count - first);
    while (length != 0u) {
      const auto offset = first % WORD_BITS;
      const auto take = length < WORD_BITS - offset ? length : WORD_BITS - offset;
      set(first);  // Establish summaries before marking the rest of this word.
      words_[first / WORD_BITS] |= static_cast<Word>(((std::numeric_limits<Word>::max)() >> (WORD_BITS - take)) << offset);
      first += take;
      length -= take;
    }
  }
  // Source and destination ranges must not overlap when copying within this object.
  void copyRange(std::size_t first, const FlaggedBits& source, std::size_t source_first, std::size_t length) {
    assert(first <= Count && length <= Count - first);
    assert(source_first <= Count && length <= Count - source_first);
    assert(this != &source || first + length <= source_first || source_first + length <= first || length == 0u);
    while (length != 0u) {
      const auto offset = first % WORD_BITS;
      const auto source_offset = source_first % WORD_BITS;
      auto take = (length < WORD_BITS - offset ? length : WORD_BITS - offset);
      take = (take < WORD_BITS - source_offset ? take : WORD_BITS - source_offset);
      const auto bits = static_cast<Word>((source.words_[source_first / WORD_BITS] >> source_offset)
                                          & ((std::numeric_limits<Word>::max)() >> (WORD_BITS - take)));
      const auto mask = static_cast<Word>(((std::numeric_limits<Word>::max)() >> (WORD_BITS - take)) << offset);
      auto& destination = words_[first / WORD_BITS];
      const auto previous = destination;
      destination = static_cast<Word>((previous & ~mask) | (bits << offset));
      if (previous == 0u && destination != 0u) {
        auto index = first / WORD_BITS;
        for (std::size_t level = 1u; level < LEVEL_COUNT; ++level) {
          auto& parent = words_[LEVEL_OFFSETS[level] + index / WORD_BITS];
          const auto previous_parent = parent;
          parent |= Word{1} << (index % WORD_BITS);
          if (previous_parent != 0u) break;
          index /= WORD_BITS;
        }
      } else if (previous != 0u && destination == 0u) {
        auto index = first / WORD_BITS;
        for (std::size_t level = 1u; level < LEVEL_COUNT; ++level) {
          auto& parent = words_[LEVEL_OFFSETS[level] + index / WORD_BITS];
          parent &= static_cast<Word>(~(Word{1} << (index % WORD_BITS)));
          if (parent != 0u) break;
          index /= WORD_BITS;
        }
      }
      first += take;
      source_first += take;
      length -= take;
    }
  }
  struct BitRange {
    std::size_t first;
    std::size_t count;
  };
  class RangeIterator {
   public:
    using value_type = BitRange;
    using difference_type = std::ptrdiff_t;
    using iterator_concept = std::input_iterator_tag;
    RangeIterator() = default;
    explicit RangeIterator(const FlaggedBits* owner) : owner_(owner), end_(0u) { ++*this; }
    value_type operator*() const { return {.first = first_, .count = end_ - first_}; }
    RangeIterator& operator++() {
      first_ = owner_->FindNext(0u, end_);
      end_ = first_;
      while (end_ < Count) {
        const auto offset = end_ % WORD_BITS;
        const auto run = static_cast<std::size_t>(std::countr_one(static_cast<Word>(owner_->words_[end_ / WORD_BITS] >> offset)));
        end_ += run;
        if (run != WORD_BITS - offset) break;
      }
      return *this;
    }
    RangeIterator operator++(int) {
      auto previous = *this;
      ++*this;
      return previous;
    }
    bool operator==([[maybe_unused]] std::default_sentinel_t sentinel) const { return first_ == Count; }

   private:
    const FlaggedBits* owner_ = nullptr;
    std::size_t first_ = Count;
    std::size_t end_ = Count;
  };
  auto ranges() const& { return std::ranges::subrange{RangeIterator{this}, std::default_sentinel}; }
  auto ranges() const&& = delete;
  template <typename Callback>
  void forEachRange(Callback&& callback) const {
    for (const auto [first, count] : ranges()) callback(first, count);
  }
  void reset(std::size_t index) {
    assert(index < Count);
    for (std::size_t level = 0; level < LEVEL_COUNT; ++level) {
      const auto word = index / WORD_BITS;
      words_[LEVEL_OFFSETS[level] + word] &= static_cast<Word>(~(Word{1} << (index % WORD_BITS)));
      if (words_[LEVEL_OFFSETS[level] + word] != 0u) return;
      index = word;
    }
  }
  void reset() {
    if constexpr (Count != 0u) {
      ClearWord(LEVEL_COUNT - 1u, 0u);
    }
  }
  void reset(std::size_t first, std::size_t length) {
    assert(first <= Count && length <= Count - first);
    while (length != 0u) {
      const auto offset = first % WORD_BITS;
      const auto take = length < WORD_BITS - offset ? length : WORD_BITS - offset;
      auto& word = words_[first / WORD_BITS];
      const auto previous = word;
      word &= static_cast<Word>(~(((std::numeric_limits<Word>::max)() >> (WORD_BITS - take)) << offset));
      if (previous != 0u && word == 0u) {
        reset(first);
      }
      first += take;
      length -= take;
    }
  }
  bool test(std::size_t index) const {
    return index < Count && (words_[index / WORD_BITS] & (Word{1} << (index % WORD_BITS))) != 0u;
  }
  bool operator[](std::size_t index) const { return test(index); }
  template <bool ReadOnly>
  class BitSpan {
    using Owner = std::conditional_t<ReadOnly, const FlaggedBits, FlaggedBits>;

   public:
    class Reference {
     public:
      Reference(FlaggedBits* owner, std::size_t index) : owner_(owner), index_(index) {}
      // Bit proxies must implicitly read as bool and be writable through const
      // proxy temporaries to satisfy indirectly_readable/indirectly_writable.
      // NOLINTNEXTLINE(google-explicit-constructor,hicpp-explicit-conversions)
      operator bool() const { return owner_->test(index_); }
      // NOLINTNEXTLINE(misc-unconventional-assign-operator)
      const Reference& operator=(bool value) const {
        if (value) {
          owner_->set(index_);
        } else {
          owner_->reset(index_);
        }
        return *this;
      }
      // NOLINTNEXTLINE(misc-unconventional-assign-operator)
      const Reference& operator=(const Reference& other) const {
        return *this = static_cast<bool>(other);
      }

     private:
      FlaggedBits* owner_;
      std::size_t index_;
    };
    class BitIterator {
     public:
      using value_type = bool;
      using difference_type = std::ptrdiff_t;
      using iterator_concept = std::forward_iterator_tag;
      using iterator_category = std::input_iterator_tag;

      BitIterator() = default;
      BitIterator(Owner* owner, std::size_t index) : owner_(owner), index_(index) {}
      auto operator*() const {
        if constexpr (ReadOnly) {
          return owner_->test(index_);
        } else {
          return Reference{owner_, index_};
        }
      }
      BitIterator& operator++() {
        ++index_;
        return *this;
      }
      BitIterator operator++(int) {
        auto previous = *this;
        ++*this;
        return previous;
      }
      bool operator==(const BitIterator&) const = default;

     private:
      Owner* owner_ = nullptr;
      std::size_t index_ = 0u;
    };

    BitSpan(Owner* owner, std::size_t first, std::size_t length)
        : owner_(owner), first_(first), length_(length) {
      assert(first <= Count && length <= Count - first);
    }
    BitIterator begin() const { return {owner_, first_}; }
    BitIterator end() const { return {owner_, first_ + length_}; }
    std::size_t size() const { return length_; }
    bool empty() const { return length_ == 0u; }
    void fill(bool value) const requires(!ReadOnly) {
      if (value) {
        owner_->setRange(first_, length_);
      } else {
        owner_->reset(first_, length_);
      }
    }
    // Packed copy; ranges on the same owner must not overlap.
    template <bool SourceReadOnly>
    void copy_from(BitSpan<SourceReadOnly> source) const requires(!ReadOnly) {
      assert(length_ == source.size());
      owner_->copyRange(first_, *source.owner_, source.first_, length_);
    }

   private:
    template <bool>
    friend class BitSpan;
    Owner* owner_;
    std::size_t first_;
    std::size_t length_;
  };
  // Borrowed bit ranges include both zero and one bits; indexes()/ranges()
  // remain the sparse set-bit projections. Do not outlive the owning bitset.
  BitSpan<false> bits(std::size_t first, std::size_t length) & { return {this, first, length}; }
  BitSpan<true> bits(std::size_t first, std::size_t length) const& { return {this, first, length}; }
  auto bits(std::size_t, std::size_t) && = delete;
  auto bits(std::size_t, std::size_t) const&& = delete;
  bool none() const {
    if constexpr (Count == 0u) {
      return true;
    } else {
      return words_.back() == 0u;
    }
  }
  std::size_t count() const {
    std::size_t result = 0;
    for (std::size_t word = 0; word < LEVEL_OFFSETS[1]; ++word) result += std::popcount(words_[word]);
    return result;
  }
  bool all() const { return count() == Count; }

  class Iterator {
   public:
    using value_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using iterator_concept = std::input_iterator_tag;
    Iterator() = default;
    explicit Iterator(const FlaggedBits* owner) : owner_(owner) { LoadWord(0); }
    std::size_t operator*() const { return (word_ * WORD_BITS) + std::countr_zero(remaining_); }
    Iterator& operator++() {
      remaining_ &= remaining_ - 1u;
      if (remaining_ == 0u) {
        LoadWord(word_ + 1u);
      }
      return *this;
    }
    void operator++(int) { ++*this; }
    bool operator==([[maybe_unused]] std::default_sentinel_t sentinel) const { return remaining_ == 0u; }

   private:
    void LoadWord(std::size_t first) {
      if constexpr (LEVEL_COUNT == 1u) {
        word_ = first;
      } else {
        word_ = owner_->FindNext(1u, first);
      }
      remaining_ = word_ < LEVEL_OFFSETS[1] ? owner_->words_[word_] : Word{0};
    }
    const FlaggedBits* owner_ = nullptr;
    std::size_t word_ = 0;
    Word remaining_ = 0;
  };

  struct IndexRange {
    const FlaggedBits* owner;
    Iterator begin() const { return Iterator{owner}; }
    std::default_sentinel_t end() const { return {}; }
  };
  // Borrowed range: changing presence invalidates iterators; no capacity-sized copy.
  IndexRange indexes() const& { return {.owner = this}; }
  IndexRange indexes() const&& = delete;

 private:
  // Snapshot each parent before clearing children; no live iterator is mutated.
  void ClearWord(std::size_t level, std::size_t word) {
    Word remaining = words_[LEVEL_OFFSETS[level] + word];
    words_[LEVEL_OFFSETS[level] + word] = 0u;
    if (level == 0u) return;
    while (remaining != 0u) {
      ClearWord(level - 1u, (word * WORD_BITS) + std::countr_zero(remaining));
      remaining &= remaining - 1u;
    }
  }
  std::size_t FindNext(std::size_t level, std::size_t first) const {
    auto word = first / WORD_BITS;
    const auto word_count = LEVEL_OFFSETS[level + 1u] - LEVEL_OFFSETS[level];
    if (word >= word_count) return Count;
    Word remaining = words_[LEVEL_OFFSETS[level] + word]
                     & static_cast<Word>((std::numeric_limits<Word>::max)() << (first % WORD_BITS));
    if (remaining == 0u) {
      if (level + 1u == LEVEL_COUNT) return Count;
      word = FindNext(level + 1u, word + 1u);
      if (word >= word_count) return Count;
      remaining = words_[LEVEL_OFFSETS[level] + word];
    }
    return (word * WORD_BITS) + std::countr_zero(remaining);
  }
  std::array<Word, LEVEL_OFFSETS.back()> words_{};
};

namespace flagged_array {

// Shared projection for dense and sparse containers; all values are borrowed.
template <typename Container, bool Entries>
class Range {
  using IndexIterator = decltype(std::declval<const Container&>().indexes().begin());

 public:
  explicit Range(Container* owner) : owner_(owner) {}
  class Iterator {
   public:
    Iterator(Container* owner, IndexIterator index) : owner_(owner), index_(index) {}
    decltype(auto) operator*() const {
      if constexpr (Entries) {
        return std::pair<std::size_t, decltype(owner_->get(*index_))>{*index_, owner_->get(*index_)};
      } else {
        return owner_->get(*index_);
      }
    }
    Iterator& operator++() {
      ++index_;
      return *this;
    }
    bool operator==(std::default_sentinel_t sentinel) const { return index_ == sentinel; }

   private:
    Container* owner_;
    IndexIterator index_;
  };
  Iterator begin() const { return Iterator{owner_, owner_->indexes().begin()}; }
  std::default_sentinel_t end() const { return {}; }

 private:
  Container* owner_;
};

}  // namespace flagged_array
}  // namespace renodx::utils
// NOLINTEND(readability-identifier-naming)
