#include "addon.cpp"

extern "C" __declspec(dllexport) uint64_t GetTestClone(uint64_t resource) {
  return renodx::utils::resource::upgrade::GetResourceClone({resource}).handle;
}