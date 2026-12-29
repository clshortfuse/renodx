#pragma once

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#include <bitset>
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

#include "./flagged_bits.hpp"

// NOLINTBEGIN(readability-identifier-naming)

namespace renodx::utils {

namespace flagged_tuple {

template <typename... Ts>
struct AreUnique : std::true_type {};

template <typename T, typename... Ts>
struct AreUnique<T, Ts...>
    : std::bool_constant<
          (!std::is_same_v<T, Ts> && ...) && AreUnique<Ts...>::value> {};

template <typename T, typename First, typename... Ts>
consteval std::size_t index_of() {
  if constexpr (std::is_same_v<T, First>) {
    return 0u;
  } else {
    static_assert(sizeof...(Ts) != 0u, "T is not in FlaggedTuple");
    return 1u + index_of<T, Ts...>();
  }
}

}  // namespace flagged_tuple

template <typename... Ts>
class FlaggedTuple {
  static_assert(
      flagged_tuple::AreUnique<Ts...>::value,
      "FlaggedTuple element types must be unique");

  template <typename T>
  static constexpr bool HAS_TYPE = (std::is_same_v<T, Ts> || ...);

  template <typename T>
  static consteval std::size_t IndexOf() {
    static_assert(HAS_TYPE<T>, "T is not in FlaggedTuple");
    return flagged_tuple::index_of<T, Ts...>();
  }

 public:
  template <typename T, typename U>
  void set(U&& value) {
    static_assert(HAS_TYPE<T>, "T is not in FlaggedTuple");

    std::get<T>(values_) = std::forward<U>(value);
    flags_.set(IndexOf<T>());
    traversal_flags_.set(IndexOf<T>());
  }

  template <typename T>
  [[nodiscard]] const T& get() const {
    static_assert(HAS_TYPE<T>, "T is not in FlaggedTuple");
    return std::get<T>(values_);
  }

  template <typename... Us>
  [[nodiscard]] bool has() const {
    static_assert(sizeof...(Us) != 0u, "has() requires at least one type");
    static_assert(
        (HAS_TYPE<Us> && ...),
        "Type is not in FlaggedTuple");

    return (flags_.test(IndexOf<Us>()) && ...);
  }

  template <typename... Us>
  [[nodiscard]] bool hasAny() const {
    static_assert(sizeof...(Us) != 0u, "hasAny() requires at least one type");
    static_assert(
        (HAS_TYPE<Us> && ...),
        "Type is not in FlaggedTuple");

    return (flags_.test(IndexOf<Us>()) || ...);
  }

  template <typename... Us>
  void reset() {
    static_assert(sizeof...(Us) != 0u, "reset() requires at least one type");
    static_assert(
        (HAS_TYPE<Us> && ...),
        "Type is not in FlaggedTuple");

    (flags_.reset(IndexOf<Us>()), ...);
    (traversal_flags_.reset(IndexOf<Us>()), ...);
  }

  void clear() {
    flags_.reset();
    traversal_flags_.reset();
  }

  [[nodiscard]] bool isEmpty() const {
    return flags_.none();
  }

  [[nodiscard]] bool isComplete() const {
    return flags_.all();
  }

  [[nodiscard]] const std::bitset<sizeof...(Ts)>& flags() const {
    return flags_;
  }

  [[nodiscard]] auto indexes() const& {
    return traversal_flags_.indexes();
  }
  auto indexes() const&& = delete;

 private:
  std::tuple<Ts...> values_{};
  std::bitset<sizeof...(Ts)> flags_{};
  // Append rather than reinterpret the existing bitset/API representation.
  FlaggedBits<sizeof...(Ts)> traversal_flags_{};
};

}  // namespace renodx::utils

// NOLINTEND(readability-identifier-naming)
