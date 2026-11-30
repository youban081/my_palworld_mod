#include <palworld_optimizer/core.hpp>
#include <windows.h>
#include <psapi.h>
#include <numeric>

namespace po {
PerformanceProfiler::PerformanceProfiler(std::size_t capacity) : capacity_(std::clamp(capacity, std::size_t{1}, std::size_t{120000})) {
    samples_.reserve(capacity_);
}
bool PerformanceProfiler::frame(double ms) {
    if (!std::isfinite(ms) || ms <= 0 || ms > 60000) return false;
    if (samples_.size() < capacity_) samples_.push_back(ms);
    else { samples_[next_] = ms; next_ = (next_ + 1) % capacity_; }
    return true;
}
void PerformanceProfiler::clear() noexcept { samples_.clear(); next_ = 0; }
FrameSummary PerformanceProfiler::summary() const {
    FrameSummary s;
    s.samples = samples_.size();
    if (samples_.empty()) return s;
    // Off the per-frame path. Definition: reciprocal of mean slowest N% times.
    auto sorted = samples_;
    std::ranges::sort(sorted);
    s.mean_ms = std::accumulate(sorted.begin(), sorted.end(), 0.0) / sorted.size();
    s.average_fps = 1000.0 / *s.mean_ms;
    auto percentile = [&](double p) { return sorted[static_cast<std::size_t>(std::ceil(sorted.size() * p)) - 1]; };
    s.p95_ms = percentile(0.95);
    s.p99_ms = percentile(0.99);
    auto low = [&](double p) {
        const auto count = std::max(std::size_t{1}, static_cast<std::size_t>(std::ceil(sorted.size() * p)));
        return 1000.0 * count / std::accumulate(sorted.end() - count, sorted.end(), 0.0);
    };
    // Short samples give misleading low-percentile figures; leave unavailable.
    if (s.samples >= 100) s.low_1_fps = low(0.01);
    if (s.samples >= 1000) s.low_01_fps = low(0.001);
    return s;
}
ProcessMetrics ProcessSampler::sample() {
    ProcessMetrics m;
    PROCESS_MEMORY_COUNTERS_EX memory{};
    memory.cb = sizeof(memory);
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory))) {
        m.working_set_bytes = memory.WorkingSetSize;
        m.private_bytes = memory.PrivateUsage;
    }
    MEMORYSTATUSEX system{};
    system.dwLength = sizeof(system);
    if (GlobalMemoryStatusEx(&system)) m.system_memory_load_percent = system.dwMemoryLoad;
    FILETIME created{}, exited{}, kernel{}, user{};
    if (GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) {
        auto ticks = [](FILETIME t) { return (std::uint64_t{t.dwHighDateTime} << 32) | t.dwLowDateTime; };
        const auto cpu = ticks(kernel) + ticks(user);
        const auto now = Clock::now();
        const auto elapsed = std::chrono::duration<double>(now - previous_time_).count();
        if (previous_cpu_ && elapsed > 0 && cpu >= *previous_cpu_)
            m.cpu_percent = std::clamp(100.0 * static_cast<double>(cpu - *previous_cpu_) / 10000000.0 / elapsed /
                std::max(DWORD{1}, GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)), 0.0, 100.0);
        previous_cpu_ = cpu;
        previous_time_ = now;
    }
    return m;
}
}
