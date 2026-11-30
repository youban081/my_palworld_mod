#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <expected>
#include <filesystem>
#include <functional>
#include <list>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace po {
using Clock = std::chrono::steady_clock;
using Milliseconds = std::chrono::duration<double, std::milli>;
using Id = std::uint64_t;

struct Configuration {
    bool enabled = true;
    bool safe_mode = true;
    std::string preset = "safe";
    bool profiler = true;
    bool export_metrics = true;
    bool frame_optimizer = true;
    bool adaptive_optimizer = true;
    bool memory_optimizer = true;
    bool base_optimizer = true;
    bool fast_travel = false;
    bool streaming_optimizer = false;
    bool ai_optimizer = false;
    bool rendering_optimizer = false;
    bool network_optimizer = false;
    bool save_optimizer = false;
    double task_budget_ms = 0.25;
    std::size_t max_tasks = 256;
    std::size_t sample_capacity = 60000;
    std::size_t cache_entries = 512;
    unsigned sample_interval_ms = 1000;
    std::uintmax_t max_log_bytes = 4 * 1024 * 1024;
    unsigned log_retention = 3;
    std::vector<std::string> warnings;
};
Configuration load_configuration(const std::filesystem::path& path);

struct FrameSummary {
    std::size_t samples{};
    std::optional<double> mean_ms, average_fps, p95_ms, p99_ms, low_1_fps, low_01_fps;
};
class PerformanceProfiler {
    std::vector<double> samples_;
    std::size_t capacity_, next_{};
public:
    explicit PerformanceProfiler(std::size_t capacity = 60000);
    bool frame(double milliseconds);
    [[nodiscard]] FrameSummary summary() const;
    void clear() noexcept;
};
struct ProcessMetrics {
    std::optional<double> cpu_percent;
    std::optional<std::uint64_t> working_set_bytes, private_bytes;
    std::optional<unsigned> system_memory_load_percent;
};
class ProcessSampler {
    std::optional<std::uint64_t> previous_cpu_;
    Clock::time_point previous_time_{};
public:
    ProcessMetrics sample();
};

// Only bounded, cooperative, nonessential MOD work may enter this queue.
// The scheduler never accepts engine simulation callbacks.
class TaskScheduler {
    struct Task { Id key; unsigned priority; std::uint64_t sequence; std::function<void()> callback; };
    std::vector<Task> tasks_;
    std::unordered_set<Id> keys_;
    std::unordered_set<Id> quarantined_;
    std::size_t capacity_;
    std::uint64_t sequence_{};
    std::thread::id owner_;
public:
    std::size_t failed{};
    explicit TaskScheduler(std::size_t capacity = 256);
    bool enqueue(Id key, unsigned priority, std::function<void()> callback);
    std::size_t run(Milliseconds budget, std::size_t max_per_update = 32);
    void clear();
    [[nodiscard]] std::size_t pending() const noexcept { return tasks_.size(); }
};

enum class Knowledge { unknown, no, yes };
struct ActorFacts {
    Id world{}, object{}, generation{};
    Knowledge base_owned = Knowledge::unknown;
    Knowledge inside_active_base = Knowledge::unknown;
    Knowledge base_dependency = Knowledge::unknown;
    Knowledge working = Knowledge::unknown;
    Knowledge transporting = Knowledge::unknown;
    Knowledge combat = Knowledge::unknown;
    Knowledge quest = Knowledge::unknown;
    Knowledge chunk_protected = Knowledge::no; // No loader installed.
    Knowledge wild = Knowledge::unknown;
};
enum class Protection { unknown, protected_actor, eligible_wild };
class BaseProtectionManager {
public:
    [[nodiscard]] Protection classify(const ActorFacts& actor) const noexcept;
};
enum class AITier { original, medium, distant };
AITier choose_ai_tier(const ActorFacts&, double distance_metres, AITier previous, bool experimental);

// Cache stores detached VALUES, never UObject pointers. Caller must supply an
// authoritative revision or bypass. This is mandatory for shared inventories.
class QueryCache {
    struct Entry { Id world, generation, revision; std::int64_t value; };
    std::unordered_map<Id, Entry> entries_;
    std::size_t capacity_;
public:
    explicit QueryCache(std::size_t capacity = 512) : capacity_(capacity) {}
    void put(Id key, Id world, Id generation, Id revision, std::int64_t value);
    std::optional<std::int64_t> get(Id key, Id world, Id generation, std::optional<Id> revision) const;
    void invalidate(Id key) { entries_.erase(key); }
    void clear() { entries_.clear(); }
};

enum class LoadState { pending, ready, failed };
struct StreamingBackend {
    // Implement only with verified async engine APIs. Opaque request IDs, no STL
    // across DLL boundaries; these callbacks are internal C++ adapter callbacks.
    std::function<std::optional<Id>(Id destination)> request;
    std::function<LoadState(Id request)> poll;
    std::function<void(Id request)> cancel;
};
class StreamingOptimizer {
    struct Request { Id destination, handle; Clock::time_point started; LoadState state; };
    StreamingBackend backend_;
    std::optional<Request> current_;
    std::chrono::seconds timeout_{15};
    bool enabled_{};
public:
    explicit StreamingOptimizer(StreamingBackend backend = {});
    ~StreamingOptimizer() { cancel(); }
    StreamingOptimizer(const StreamingOptimizer&) = delete;
    StreamingOptimizer& operator=(const StreamingOptimizer&) = delete;
    bool select(Id destination, bool memory_pressure, Clock::time_point now = Clock::now());
    void update(Clock::time_point now = Clock::now());
    void cancel();
    [[nodiscard]] std::optional<LoadState> state() const;
    [[nodiscard]] bool available() const noexcept { return enabled_; }
};

class AdaptiveOptimizer {
    double smoothed_frame_ms_ = 16.667;
public:
    double budget(double configured_ms, std::optional<double> frame_ms, unsigned memory_load, bool enabled);
};

// Single I/O worker; bounded queue, no engine objects and no synchronous disk
// writes on the update path. Destructor drains and joins before DLL unload.
class AsyncCsvWriter {
    std::filesystem::path path_;
    std::uintmax_t max_bytes_;
    unsigned retention_;
    std::mutex mutex_;
    std::condition_variable_any ready_;
    std::deque<std::string> queue_;
    bool stopping_{};
    std::jthread worker_;
    void work(std::stop_token);
public:
    static constexpr std::string_view header = "elapsed_s,process_cpu_percent,working_set_bytes,private_bytes,system_memory_load_percent,mod_update_ms,frame_samples,mean_frame_ms,p95_frame_ms,p99_frame_ms,average_fps,low_1_fps,low_01_fps,csv_dropped_rows,csv_io_errors\n";
    std::atomic<std::size_t> dropped{}, errors{};
    AsyncCsvWriter(std::filesystem::path path, std::uintmax_t max_bytes, unsigned retention);
    ~AsyncCsvWriter();
    bool enqueue(std::string row);
};

class OptimizerCore {
    Configuration config_;
    ProcessSampler process_;
    std::unique_ptr<AsyncCsvWriter> writer_;
    Clock::time_point started_ = Clock::now(), next_sample_ = started_;
    std::thread::id owner_ = std::this_thread::get_id();
    double last_update_ms_{};
    double interval_update_ms_{};
    std::size_t interval_updates_{};
    unsigned memory_load_{};
    std::optional<double> last_mean_frame_ms_;
public:
    PerformanceProfiler profiler;
    TaskScheduler scheduler;
    QueryCache queries;
    BaseProtectionManager protection;
    StreamingOptimizer streaming;
    AdaptiveOptimizer adaptive;
    OptimizerCore(Configuration config, const std::filesystem::path& output);
    void update(); // UE4SS event-loop interval IS NOT a game frame.
    void world_changed();
    [[nodiscard]] const Configuration& config() const noexcept { return config_; }
};
} // namespace po
