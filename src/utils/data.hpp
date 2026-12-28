/*
 * Copyright (C) 2023 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <memory>
#include <shared_mutex>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include <gtl/phmap.hpp>

#include <include/reshade.hpp>

#include "./platform.hpp"

namespace gtl {

template <>
class LockableImpl<renodx::utils::platform::SharedMutex> : public renodx::utils::platform::SharedMutex {
 public:
  using mutex_type = renodx::utils::platform::SharedMutex;
  using Base = LockableBaseImpl<mutex_type>;
  using SharedLock = typename Base::ReadLock;
  using ReadWriteLock = typename Base::ReadWriteLock;
  using UniqueLock = typename Base::WriteLock;
  using SharedLocks = typename Base::ReadLocks;
  using UniqueLocks = typename Base::WriteLocks;
};

static_assert(std::is_same_v<
              LockableImpl<renodx::utils::platform::SharedMutex>::SharedLock,
              LockableBaseImpl<renodx::utils::platform::SharedMutex>::ReadLock>);
static_assert(sizeof(LockableImpl<renodx::utils::platform::SharedMutex>)
              == sizeof(renodx::utils::platform::SharedMutex));

}  // namespace gtl

namespace renodx::utils::data {

static const uint32_t THREAD_COUNT = 4;

template <typename Key, typename Value, typename Mutex = gtl::NullMutex>
using ParallelNodeHashMap = gtl::parallel_node_hash_map<
    Key,
    Value,
    gtl::Hash<Key>,
    gtl::EqualTo<Key>,
    std::allocator<std::pair<const Key, Value>>,
    THREAD_COUNT,
    Mutex>;

template <typename Key, typename Value, typename Mutex = gtl::NullMutex>
using ParallelFlatHashMap = gtl::parallel_flat_hash_map<
    Key,
    Value,
    gtl::Hash<Key>,
    gtl::EqualTo<Key>,
    std::allocator<std::pair<const Key, Value>>,
    THREAD_COUNT,
    Mutex>;

template <typename T>
inline T* Get(const reshade::api::api_object* api_object) {
  uint64_t res;
  api_object->get_private_data(reinterpret_cast<const uint8_t*>(&__uuidof(T)), &res);
  return reinterpret_cast<T*>(static_cast<uintptr_t>(res));
}

template <typename T, typename... Args>
inline T* Create(reshade::api::api_object* api_object, Args&&... args) {
  uint64_t res;
  res = reinterpret_cast<uintptr_t>(new T(std::forward<Args>(args)...));
  api_object->set_private_data(reinterpret_cast<const uint8_t*>(&__uuidof(T)), res);
  return reinterpret_cast<T*>(static_cast<uintptr_t>(res));
}

template <typename T, typename... Args>
inline bool CreateOrGet(reshade::api::api_object* api_object, T*& private_data, Args&&... args) {
  uint64_t res;
  api_object->get_private_data(reinterpret_cast<const uint8_t*>(&__uuidof(T)), &res);
  if (res == 0) {
    res = reinterpret_cast<uintptr_t>(new T(std::forward<Args>(args)...));
    api_object->set_private_data(reinterpret_cast<const uint8_t*>(&__uuidof(T)), res);
    private_data = reinterpret_cast<T*>(static_cast<uintptr_t>(res));
    // modelled after insert_or_assign()
    return true;
  }
  private_data = reinterpret_cast<T*>(static_cast<uintptr_t>(res));
  return false;
}

template <typename T>
inline void Delete(reshade::api::api_object* api_object, T* const private_data) {
  delete private_data;
  api_object->set_private_data(reinterpret_cast<const uint8_t*>(&__uuidof(T)), 0);
}

template <typename T>
inline void Delete(reshade::api::api_object* api_object) {
  auto* private_data = Get<T>(api_object);
  if (private_data == nullptr) return;
  Delete(api_object, private_data);
}

template <typename T, typename... Args>
inline T* CreateSharedObject(Args&&... args) {
  return platform::CreateSharedObject<T>(std::forward<Args>(args)...);
}

}  // namespace renodx::utils::data
