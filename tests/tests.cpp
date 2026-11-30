#include <palworld_optimizer/core.hpp>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <limits>

namespace {
int checks = 0;
void check(bool condition, std::string_view message) {
    ++checks;
    if (!condition) throw std::runtime_error(std::string(message));
}
bool near(double a, double b) { return std::abs(a - b) < 0.0001; }
po::ActorFacts wild() {
    return {1, 2, 3, po::Knowledge::no, po::Knowledge::no, po::Knowledge::no,
        po::Knowledge::no, po::Knowledge::no, po::Knowledge::no, po::Knowledge::no,
        po::Knowledge::no, po::Knowledge::yes};
}
void protection() {
    po::BaseProtectionManager manager;
    check(manager.classify({}) == po::Protection::unknown, "unknown actor must not be optimized");
    auto a = wild();
    check(manager.classify(a) == po::Protection::eligible_wild, "known wild actor");
    for (auto field : {&po::ActorFacts::base_owned, &po::ActorFacts::inside_active_base,
            &po::ActorFacts::base_dependency, &po::ActorFacts::working, &po::ActorFacts::transporting,
            &po::ActorFacts::combat, &po::ActorFacts::quest, &po::ActorFacts::chunk_protected}) {
        a = wild(); a.*field = po::Knowledge::yes;
        check(manager.classify(a) == po::Protection::protected_actor, "all dependencies protected");
        check(po::choose_ai_tier(a, 10000, po::AITier::distant, true) == po::AITier::original, "protection overrides distance");
        a.*field = po::Knowledge::unknown;
        check(manager.classify(a) == po::Protection::unknown, "incomplete evidence must bypass");
    }
    a = wild();
    check(po::choose_ai_tier(a, 10000, po::AITier::original, false) == po::AITier::original, "experimental disabled");
    check(po::choose_ai_tier(a, 121, po::AITier::original, true) == po::AITier::medium, "medium entry");
    check(po::choose_ai_tier(a, 100, po::AITier::medium, true) == po::AITier::medium, "hysteresis");
    check(po::choose_ai_tier(a, 79, po::AITier::medium, true) == po::AITier::original, "restore nearby");
    check(po::choose_ai_tier(a, 271, po::AITier::medium, true) == po::AITier::distant, "far entry");
    check(po::choose_ai_tier(a, 240, po::AITier::distant, true) == po::AITier::distant, "far hysteresis");
    check(po::choose_ai_tier(a, std::numeric_limits<double>::quiet_NaN(), po::AITier::distant, true) == po::AITier::original, "invalid distance");
}
void profiler() {
    po::PerformanceProfiler p(1000);
    check(!p.summary().average_fps, "empty means unavailable");
    check(!p.frame(0) && !p.frame(-1) && !p.frame(std::numeric_limits<double>::infinity()), "reject invalid samples");
    for (int i = 0; i < 990; ++i) p.frame(10);
    for (int i = 0; i < 10; ++i) p.frame(100);
    auto s = p.summary();
    check(s.samples == 1000 && near(*s.mean_ms, 10.9), "frame mean");
    check(near(*s.p95_ms, 10) && near(*s.p99_ms, 10), "nearest rank percentiles");
    check(near(*s.low_1_fps, 10) && near(*s.low_01_fps, 10), "slowest sample lows");
    for (int i = 0; i < 1000; ++i) p.frame(20);
    check(p.summary().samples == 1000 && near(*p.summary().average_fps, 50), "ring overwrites old values");
    p.clear(); check(!p.summary().average_fps, "world reset");
    p.frame(10); check(!p.summary().low_1_fps && !p.summary().low_01_fps, "insufficient low samples unavailable");
}
void scheduler() {
    po::TaskScheduler s(3);
    std::vector<int> order;
    check(s.enqueue(1, 5, [&] { order.push_back(1); }), "enqueue");
    check(!s.enqueue(1, 0, [] {}), "deduplicate");
    s.enqueue(2, 0, [&] { order.push_back(2); });
    s.enqueue(3, 0, [&] { order.push_back(3); });
    check(!s.enqueue(4, 0, [] {}), "bounded queue");
    check(s.run(po::Milliseconds{0}) == 0 && s.pending() == 3, "zero budget");
    check(s.run(po::Milliseconds{100}, 2) == 2 && order == std::vector<int>{2, 3}, "priority and FIFO");
    s.run(po::Milliseconds{100});
    check(order == std::vector<int>{2, 3, 1}, "remaining task");
    s.enqueue(7, 0, [] { throw std::runtime_error("failure"); });
    s.enqueue(8, 1, [&] { order.push_back(8); });
    s.run(po::Milliseconds{100});
    check(s.failed == 1 && order.back() == 8 && !s.enqueue(7, 0, [] {}), "isolate and quarantine failure");
    bool rejected = false;
    std::jthread thread([&] { try { s.enqueue(9, 0, [] {}); } catch (const std::logic_error&) { rejected = true; } });
    thread.join(); check(rejected, "thread confinement");
    s.clear();
    bool reentrant_rejected = false;
    s.enqueue(10, 0, [&] { reentrant_rejected = !s.enqueue(10, 0, [] {}); });
    s.run(po::Milliseconds{100});
    check(reentrant_rejected, "reentrant deduplication");
}
void cache() {
    po::QueryCache cache(2);
    cache.put(1, 10, 3, 5, 42);
    check(cache.get(1, 10, 3, 5) == 42, "revision hit");
    check(!cache.get(1, 10, 3, std::nullopt), "no event revision bypass");
    check(!cache.get(1, 10, 3, 6), "inventory mutation invalidates");
    check(!cache.get(1, 11, 3, 5), "world ID mismatch");
    check(!cache.get(1, 10, 4, 5), "reused object generation mismatch");
    cache.invalidate(1); check(!cache.get(1, 10, 3, 5), "explicit invalidation");
    cache.put(1, 10, 3, 5, 42); cache.clear(); check(!cache.get(1, 10, 3, 5), "cache reset");
    po::QueryCache disabled(0); disabled.put(1, 1, 1, 1, 1); check(!disabled.get(1, 1, 1, 1), "zero cache budget");
}
void streaming() {
    int requests = 0, cancels = 0;
    po::LoadState state = po::LoadState::pending;
    po::StreamingOptimizer absent;
    check(!absent.select(1, false), "absent backend cannot load");
    po::StreamingOptimizer s({[&](po::Id) -> std::optional<po::Id> { return ++requests; },
        [&](po::Id) { return state; }, [&](po::Id) { ++cancels; }});
    const auto now = po::Clock::now();
    check(s.select(10, false, now) && s.select(10, false, now) && requests == 1, "preload deduplication");
    check(s.select(11, false, now) && cancels == 1, "destination change cancels only our request");
    s.update(now + std::chrono::seconds(16));
    check(s.state() == po::LoadState::failed && cancels == 2, "timeout cancellation");
    s.cancel();
    check(cancels == 2, "timed out request not cancelled twice");
    state = po::LoadState::ready;
    s.select(12, false, now); s.update(now);
    check(s.state() == po::LoadState::ready, "readiness originates in backend");
    check(!s.select(13, true, now) && !s.state(), "pressure cancels speculative work");
    po::StreamingOptimizer throwing({[](po::Id) -> std::optional<po::Id> { throw 1; },
        [](po::Id) { return po::LoadState::pending; }, [](po::Id) {}});
    check(!throwing.select(1, false) && !throwing.available(), "backend failure disables module");
}
void configuration(const std::filesystem::path& root) {
    auto path = root / "config.toml";
    { std::ofstream f(path); f << "[general]\nenabled = false\npreset = \"custom\"\n[frame_optimizer]\ntask_budget_ms = 0.8\n"; }
    auto c = po::load_configuration(path);
    check(!c.enabled && near(c.task_budget_ms, 0.25), "safe clamp");
    { std::ofstream f(path); f << "[general]\nenabled = false\n[frame_optimizer]\nmax_tasks = -1\n"; }
    c = po::load_configuration(path);
    check(c.enabled && c.max_tasks == 256 && !c.warnings.empty(), "corrupt config transactional fallback");
    { std::ofstream f(path); f << "[general]\nenabled = false\nenabled = true\n"; }
    check(!po::load_configuration(path).warnings.empty(), "reject duplicate keys");
    { std::ofstream f(path); f << "[general]\nsafe_mode = false\npreset = \"custom\"\n[frame_optimizer]\ntask_budget_ms = nan\n"; }
    check(near(po::load_configuration(path).task_budget_ms, 0.25), "reject NaN budget");
    { std::ofstream f(path); f << "[fast_travel]\nenabled = true\n"; }
    check(!po::load_configuration(path).fast_travel, "unsupported mutation stays disabled");
}
void writer(const std::filesystem::path& root) {
    const auto path = root / "logs" / "metrics.csv";
    {
        po::AsyncCsvWriter writer(path, 4096, 2);
        for (int i = 0; i < 50; ++i) writer.enqueue(std::string(300, '1'));
    }
    check(std::filesystem::exists(path) && std::filesystem::exists(path.string() + ".1"), "worker drained and rotated");
    check(!std::filesystem::exists(path.string() + ".3"), "bounded retention");
    check(std::filesystem::file_size(path) <= 4096, "bounded log size");
    std::ifstream f(path); std::string first; std::getline(f, first);
    check(first.starts_with("elapsed_s,process_cpu_percent"), "header after rotation");
    const auto blocked = root / "file_not_directory";
    { std::ofstream b(blocked); b << "x"; }
    { po::AsyncCsvWriter w(blocked / "out.csv", 4096, 2); check(w.enqueue("1"), "I/O failures do not block enqueue"); }
    po::Configuration disabled; disabled.enabled = false;
    po::OptimizerCore core(disabled, root / "disabled"); core.update();
    check(!std::filesystem::exists(root / "disabled"), "disabled runtime does no I/O");
    po::Configuration no_cache; no_cache.memory_optimizer = false; no_cache.export_metrics = false;
    po::OptimizerCore cache_disabled(no_cache, root / "no_cache");
    cache_disabled.queries.put(1, 1, 1, 1, 99);
    check(!cache_disabled.queries.get(1, 1, 1, 1), "memory module switch disables internal cache");
}
void runtime_pipeline(const std::filesystem::path& root) {
    {
        po::OptimizerCore core(po::Configuration{}, root / "runtime");
        core.update(); // real process metrics, no engine and no fabricated frames
    }
    std::ifstream file(root / "runtime" / "metrics.csv");
    std::string header, row;
    std::getline(file, header); std::getline(file, row);
    check(!row.empty(), "runtime exported real process sample");
    std::vector<std::string> fields;
    std::size_t start = 0;
    for (;;) {
        const auto comma = row.find(',', start);
        fields.push_back(row.substr(start, comma == row.npos ? comma : comma - start));
        if (comma == row.npos) break;
        start = comma + 1;
    }
    check(fields.size() == 15, "CSV schema matches runtime");
    check(fields[1].empty(), "first CPU delta unavailable");
    check(std::stoull(fields[2]) > 0, "actual working set measured");
    check(fields[6] == "0" && fields[7].empty() && fields[10].empty(), "no invented frame metrics");
}
void writer_boundaries(const std::filesystem::path& root) {
    const auto path = root / "boundary" / "metrics.csv";
    bool oversized_rejected = false;
    bool largest_accepted = false;
    {
        po::AsyncCsvWriter writer(path, 4096, 1);
        oversized_rejected = !writer.enqueue(std::string(4096, '1'));
        largest_accepted = writer.enqueue(std::string(4096 - po::AsyncCsvWriter::header.size() - 1, '1'));
    }
    check(oversized_rejected, "CSV row plus header must fit configured file limit");
    check(largest_accepted && std::filesystem::file_size(path) == 4096, "largest fitting CSV row accepted");
}
}
int main() {
    // Unique test-owned directory; keep results for inspection, no recursive deletion.
    const auto root = std::filesystem::temp_directory_path() / ("palworld_optimizer_test_" + std::to_string(po::Clock::now().time_since_epoch().count()));
    try {
        std::filesystem::create_directories(root);
        protection(); profiler(); scheduler(); cache(); streaming(); configuration(root); writer(root); runtime_pipeline(root); writer_boundaries(root);
        po::AdaptiveOptimizer a;
        check(a.budget(1.0, {}, 95, true) == 0.25, "memory pressure reduces own work");
        check(a.budget(1.0, 100, 95, false) == 1.0, "adaptive module switch");
        std::cout << checks << " checks passed\nArtifacts: " << root.string() << '\n'; return 0;
    } catch (const std::exception& e) { std::cerr << "FAILED: " << e.what() << '\n'; return 1; }
}
