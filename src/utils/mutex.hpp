#pragma once

#include "./platform.hpp"

namespace renodx::utils::mutex {

static platform::SharedMutex global_mutex;

}  // namespace renodx::utils::mutex
