#include <palworld_optimizer/core.hpp>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace po {
AsyncCsvWriter::AsyncCsvWriter(std::filesystem::path path, std::uintmax_t max_bytes, unsigned retention)
    : path_(std::move(path)), max_bytes_(std::clamp(max_bytes, std::uintmax_t{4096}, std::uintmax_t{67108864})),
      retention_(std::clamp(retention, 1U, 10U)), worker_([this](std::stop_token stop) { work(stop); }) {}
AsyncCsvWriter::~AsyncCsvWriter() {
    { std::lock_guard lock(mutex_); stopping_ = true; }
    worker_.request_stop(); ready_.notify_all();
    // Explicit join is vital: worker accesses all members of this object.
    if (worker_.joinable()) worker_.join();
}
bool AsyncCsvWriter::enqueue(std::string row) {
    std::lock_guard lock(mutex_);
    if (stopping_ || queue_.size() >= 64 || row.size() > 4096 ||
        row.size() + header.size() + 1 > max_bytes_) { ++dropped; return false; }
    queue_.push_back(std::move(row));
    ready_.notify_one(); return true;
}
void AsyncCsvWriter::work(std::stop_token stop) {
    for (;;) {
        std::string row;
        {
            std::unique_lock lock(mutex_);
            ready_.wait(lock, stop, [this] { return stopping_ || !queue_.empty(); });
            if (queue_.empty() && (stopping_ || stop.stop_requested())) return;
            if (queue_.empty()) continue;
            row = std::move(queue_.front()); queue_.pop_front();
        }
        try {
            std::filesystem::create_directories(path_.parent_path());
            const auto size = std::filesystem::exists(path_) ? std::filesystem::file_size(path_) : 0;
            const auto header_bytes = size == 0 ? header.size() : 0;
            if (size + header_bytes + row.size() + 1 > max_bytes_) {
                for (unsigned i = retention_; i > 0; --i) {
                    const auto to = std::filesystem::path(path_.string() + "." + std::to_string(i));
                    const auto from = i == 1 ? path_ : std::filesystem::path(path_.string() + "." + std::to_string(i - 1));
                    if (std::filesystem::exists(to)) std::filesystem::remove(to);
                    if (std::filesystem::exists(from)) std::filesystem::rename(from, to);
                }
            }
            const bool empty = !std::filesystem::exists(path_) || std::filesystem::file_size(path_) == 0;
            std::ofstream file(path_, std::ios::app | std::ios::binary);
            if (!file) throw std::runtime_error("CSV open failed");
            if (empty) file << header;
            file << row << '\n';
            file.flush();
            if (!file) throw std::runtime_error("CSV write failed");
        } catch (...) { ++errors; } // Disable this sample, never the engine.
    }
}
OptimizerCore::OptimizerCore(Configuration config, const std::filesystem::path& output)
    : config_(std::move(config)), profiler(config_.sample_capacity), scheduler(config_.max_tasks),
      queries(config_.memory_optimizer && config_.base_optimizer ? config_.cache_entries : 0) {
    if (config_.enabled && config_.profiler && config_.export_metrics)
        writer_ = std::make_unique<AsyncCsvWriter>(output / "metrics.csv", config_.max_log_bytes, config_.log_retention);
}
void OptimizerCore::update() {
    if (owner_ != std::this_thread::get_id()) throw std::logic_error("Core thread violation");
    if (!config_.enabled) return;
    const auto begin = Clock::now();
    if (config_.profiler && begin >= next_sample_) {
        last_update_ms_ = interval_updates_ ? interval_update_ms_ / interval_updates_ : 0;
        interval_update_ms_ = 0;
        interval_updates_ = 0;
        next_sample_ = begin + std::chrono::milliseconds(config_.sample_interval_ms);
        const auto metrics = process_.sample();
        // Statistics and CSV formatting are bounded work, sampled once a second.
        const auto stats = profiler.summary();
        memory_load_ = metrics.system_memory_load_percent.value_or(0);
        last_mean_frame_ms_ = stats.mean_ms;
        if (writer_) {
            std::ostringstream row;
            row.imbue(std::locale::classic());
            row << std::fixed << std::setprecision(4) << std::chrono::duration<double>(begin - started_).count() << ',';
            if (metrics.cpu_percent) row << *metrics.cpu_percent;
            row << ',';
            if (metrics.working_set_bytes) row << *metrics.working_set_bytes;
            row << ',';
            if (metrics.private_bytes) row << *metrics.private_bytes;
            row << ',';
            if (metrics.system_memory_load_percent) row << *metrics.system_memory_load_percent;
            row << ',' << last_update_ms_ << ',' << stats.samples;
            for (const auto field : {stats.mean_ms, stats.p95_ms, stats.p99_ms, stats.average_fps, stats.low_1_fps, stats.low_01_fps}) {
                row << ','; if (field) row << *field;
            }
            row << ',' << writer_->dropped.load() << ',' << writer_->errors.load();
            writer_->enqueue(row.str());
        }
    }
    if (config_.frame_optimizer) {
        const auto budget_ms = adaptive.budget(config_.task_budget_ms, last_mean_frame_ms_,
            memory_load_, config_.adaptive_optimizer);
        scheduler.run(Milliseconds{budget_ms});
    }
    interval_update_ms_ += Milliseconds(Clock::now() - begin).count();
    ++interval_updates_;
}
void OptimizerCore::world_changed() {
    if (owner_ != std::this_thread::get_id()) throw std::logic_error("Core thread violation");
    streaming.cancel(); queries.clear(); scheduler.clear(); profiler.clear();
}
}
