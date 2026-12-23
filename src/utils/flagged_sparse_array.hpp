#pragma once

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#include <array>
#include <cassert>
#include <cstddef>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

#include "./flagged_bits.hpp"

// NOLINTBEGIN(readability-identifier-naming)
namespace renodx::utils {

// Only value pages are sparse. The native-word hierarchy remains inline.
// Supply the process allocator when this object is shared across addons.
template <typename T, std::size_t Count, typename Allocator,
          std::size_t PageSize = FlaggedBits<Count>::WORD_BITS>
class FlaggedSparseArray {
  static_assert(PageSize > 0u);
  static_assert(std::is_same_v<typename std::allocator_traits<Allocator>::value_type, T>);
  struct Page {
    std::array<std::optional<T>, PageSize> slots{};
    std::size_t constructed_count = 0;
  };
  using PageAllocator = typename std::allocator_traits<Allocator>::template rebind_alloc<Page>;
  using PageTraits = std::allocator_traits<PageAllocator>;
  using PagePointer = typename PageTraits::pointer;
  static constexpr std::size_t PAGE_COUNT = (Count / PageSize) + (Count % PageSize != 0u ? 1u : 0u);

 public:
  explicit FlaggedSparseArray(const Allocator& allocator) : allocator_(allocator) {}
  FlaggedSparseArray(const FlaggedSparseArray& other)
      : allocator_(std::allocator_traits<Allocator>::select_on_container_copy_construction(other.get_allocator())) {
    try {
      for (auto [index, value] : other.entries()) {
        set(index, value);
      }
    } catch (...) {
      release();
      throw;
    }
  }
  FlaggedSparseArray(FlaggedSparseArray&& other) noexcept(std::is_nothrow_move_constructible_v<PageAllocator>)
      : allocator_(std::move(other.allocator_)) {
    TakePages(&other);
  }
  ~FlaggedSparseArray() { release(); }
  FlaggedSparseArray& operator=(const FlaggedSparseArray& other) {
    if (this == &other) return *this;
    // Basic exception guarantee: failed assignment leaves an empty, consistent container.
    release();
    try {
      if constexpr (std::allocator_traits<Allocator>::propagate_on_container_copy_assignment::value) {
        allocator_ = other.allocator_;
      }
      for (auto [index, value] : other.entries()) {
        set(index, value);
      }
    } catch (...) {
      release();
      throw;
    }
    return *this;
  }
  // Unequal nonpropagating allocators may allocate and throw during a move.
  // NOLINTNEXTLINE(performance-noexcept-move-constructor)
  FlaggedSparseArray& operator=(FlaggedSparseArray&& other) {
    if (this == &other) return *this;
    release();
    try {
      if constexpr (std::allocator_traits<Allocator>::propagate_on_container_move_assignment::value) {
        allocator_ = std::move(other.allocator_);
        TakePages(&other);
      } else if (allocator_ == other.allocator_) {
        TakePages(&other);
      } else {
        for (auto [index, value] : other.entries()) {
          set(index, std::move(value));
        }
        other.release();
      }
    } catch (...) {
      release();
      other.release();
      throw;
    }
    return *this;
  }

  template <typename U>
  void set(std::size_t index, U&& value) {
    assert(index < Count);
    const auto page_index = index / PageSize;
    const bool inserted = pages_[page_index] == PagePointer{};
    if (inserted) {
      auto allocation = PageTraits::allocate(allocator_, 1u);
      try {
        PageTraits::construct(allocator_, std::to_address(allocation));
      } catch (...) {
        PageTraits::deallocate(allocator_, allocation, 1u);
        throw;
      }
      pages_[page_index] = allocation;
      ++allocated_pages_;
      page_flags_.set(page_index);
    }
    auto* page = std::to_address(pages_[page_index]);
    try {
      if (page->slots[index % PageSize].has_value()) {
        *page->slots[index % PageSize] = std::forward<U>(value);
      } else {
        page->slots[index % PageSize].emplace(std::forward<U>(value));
        ++page->constructed_count;
      }
      flags_.set(index);
    } catch (...) {
      if (inserted) {
        ReleasePage(page_index);
        page_flags_.reset(page_index);
      }
      throw;
    }
  }
  bool has(std::size_t index) const { return flags_.test(index); }
  T& get(std::size_t index) {
    assert(has(index));
    return *std::to_address(pages_[index / PageSize])->slots[index % PageSize];
  }
  const T& get(std::size_t index) const {
    assert(has(index));
    return *std::to_address(pages_[index / PageSize])->slots[index % PageSize];
  }
  void reset(std::size_t index) {
    assert(index < Count);
    // Explicit per-slot reset also destroys retained, logically dead values.
    if (pages_[index / PageSize] != PagePointer{}
        && std::to_address(pages_[index / PageSize])->slots[index % PageSize].has_value()) {
      auto* page = std::to_address(pages_[index / PageSize]);
      page->slots[index % PageSize].reset();
      flags_.reset(index);
      if (--page->constructed_count == 0u) {
        ReleasePage(index / PageSize);
        page_flags_.reset(index / PageSize);
      }
    }
  }
  // Logical clear retains constructed values and any resources they own.
  void clear() { flags_.reset(); }
  void clear(std::size_t first, std::size_t count = 1u) { flags_.reset(first, count); }
  void release() {
    // ReleasePage deliberately leaves page_flags_ intact during this traversal.
    for (auto page : page_flags_.indexes()) {
      ReleasePage(page);
    }
    page_flags_.reset();
    flags_.reset();
  }
  bool isEmpty() const { return flags_.none(); }
  bool isComplete() const { return flags_.all(); }
  std::size_t allocatedPages() const { return allocated_pages_; }
  Allocator get_allocator() const { return Allocator{allocator_}; }
  const FlaggedBits<Count>& flags() const { return flags_; }
  auto indexes() const& { return flags_.indexes(); }
  auto indexes() const&& = delete;
  auto values() & { return flagged_array::Range<FlaggedSparseArray, false>{this}; }
  auto values() const& { return flagged_array::Range<const FlaggedSparseArray, false>{this}; }
  auto entries() & { return flagged_array::Range<FlaggedSparseArray, true>{this}; }
  auto entries() const& { return flagged_array::Range<const FlaggedSparseArray, true>{this}; }
  auto values() && = delete;
  auto values() const&& = delete;
  auto entries() && = delete;
  auto entries() const&& = delete;

 private:
  void ReleasePage(std::size_t index) {
    PageTraits::destroy(allocator_, std::to_address(pages_[index]));
    PageTraits::deallocate(allocator_, pages_[index], 1u);
    pages_[index] = PagePointer{};
    --allocated_pages_;
  }
  void TakePages(FlaggedSparseArray* other) {
    pages_ = other->pages_;
    flags_ = other->flags_;
    page_flags_ = other->page_flags_;
    allocated_pages_ = other->allocated_pages_;
    other->pages_.fill(PagePointer{});
    other->flags_.reset();
    other->page_flags_.reset();
    other->allocated_pages_ = 0u;
  }
  PageAllocator allocator_;
  std::array<PagePointer, PAGE_COUNT> pages_{};
  std::size_t allocated_pages_ = 0;
  FlaggedBits<Count> flags_{};
  FlaggedBits<PAGE_COUNT> page_flags_{};
};

}  // namespace renodx::utils
// NOLINTEND(readability-identifier-naming)
