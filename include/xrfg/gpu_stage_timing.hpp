#pragma once
#include <atomic>
#include <cstdint>

// Process-local GPU time of OFXR's own stages, for the in-headset meter and the provider API.
// Writers publish a smoothed value in milliseconds and the GetTickCount64 time of the sample;
// readers treat values older than a second as unavailable. Nothing here crosses processes.
namespace xrfg::gpu_stage_timing {
inline std::atomic<float> nr_ms{};
inline std::atomic<std::uint64_t> nr_tick{};
inline std::atomic<float> fg_ms{};
inline std::atomic<std::uint64_t> fg_tick{};

inline bool fresh(std::uint64_t tick, std::uint64_t now_ms) noexcept {
    return tick != 0 && now_ms >= tick && now_ms - tick < 1000;
}
} // namespace xrfg::gpu_stage_timing
