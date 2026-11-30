#include <palworld_optimizer/core.hpp>
#include <charconv>
#include <fstream>
#include <set>

namespace po {
namespace {
std::string trim(std::string_view s) {
    const auto a = s.find_first_not_of(" \t\r\n");
    if (a == s.npos) return {};
    return std::string(s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1));
}
template<class T> bool number(std::string_view s, T& out, T lo, T hi) {
    T value{};
    auto [end, error] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (error != std::errc{} || end != s.data() + s.size() || value < lo || value > hi) return false;
    if constexpr (std::is_floating_point_v<T>) if (!std::isfinite(value)) return false;
    out = value;
    return true;
}
}
Configuration load_configuration(const std::filesystem::path& path) {
    Configuration c;
    std::ifstream file(path, std::ios::binary);
    if (!file) { c.warnings.emplace_back("Configuration missing; safe defaults loaded"); return c; }
    std::error_code ec;
    if (std::filesystem::file_size(path, ec) > 65536 || ec) {
        c.warnings.emplace_back("Configuration exceeds 64 KiB or is unreadable"); return c;
    }
    std::string section, line;
    std::set<std::string> seen;
    std::size_t line_number{};
    bool corrupt = false;
    while (std::getline(file, line)) {
        ++line_number;
        if (line_number == 1 && line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);
        bool quoted = false;
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '"') quoted = !quoted;
            if (line[i] == '#' && !quoted) { line.resize(i); break; }
        }
        line = trim(line);
        if (line.empty()) continue;
        auto warn = [&](std::string text) {
            c.warnings.push_back("Line " + std::to_string(line_number) + ": " + text);
            corrupt = true;
        };
        if (line.front() == '[') {
            if (line.back() != ']' || line.size() < 3 || line[1] == '[') { warn("invalid section"); continue; }
            section = trim(std::string_view(line).substr(1, line.size() - 2));
            continue;
        }
        const auto equal = line.find('=');
        if (equal == line.npos || section.empty() || quoted) { warn("invalid assignment"); continue; }
        const auto key = section + "." + trim(std::string_view(line).substr(0, equal));
        const auto value = trim(std::string_view(line).substr(equal + 1));
        if (!seen.insert(key).second) { warn("duplicate key " + key); continue; }
        auto boolean = [&](bool& target) {
            if (value == "true") target = true;
            else if (value == "false") target = false;
            else warn("expected boolean for " + key);
        };
        if (key == "general.enabled") boolean(c.enabled);
        else if (key == "general.safe_mode") boolean(c.safe_mode);
        else if (key == "general.preset") {
            if (value == "\"safe\"" || value == "\"balanced\"" || value == "\"performance\"" || value == "\"custom\"")
                c.preset = value.substr(1, value.size() - 2);
            else warn("invalid preset");
        }
        else if (key == "profiler.enabled") boolean(c.profiler);
        else if (key == "profiler.export_metrics") boolean(c.export_metrics);
        else if (key == "frame_optimizer.enabled") boolean(c.frame_optimizer);
        else if (key == "adaptive_optimizer.enabled") boolean(c.adaptive_optimizer);
        else if (key == "memory_optimizer.enabled") boolean(c.memory_optimizer);
        else if (key == "base_optimizer.enabled") boolean(c.base_optimizer);
        else if (key == "fast_travel.enabled") boolean(c.fast_travel);
        else if (key == "streaming_optimizer.enabled") boolean(c.streaming_optimizer);
        else if (key == "ai_optimizer.enabled") boolean(c.ai_optimizer);
        else if (key == "rendering_optimizer.enabled") boolean(c.rendering_optimizer);
        else if (key == "network_optimizer.enabled") boolean(c.network_optimizer);
        else if (key == "save_optimizer.enabled") boolean(c.save_optimizer);
        else if (key == "frame_optimizer.task_budget_ms") {
            if (!number(value, c.task_budget_ms, 0.01, 2.0)) warn("task budget outside [0.01,2]");
        }
        else if (key == "frame_optimizer.max_tasks") {
            if (!number(value, c.max_tasks, std::size_t{1}, std::size_t{4096})) warn("max_tasks outside [1,4096]");
        }
        else if (key == "profiler.sample_interval_ms") {
            if (!number(value, c.sample_interval_ms, 250U, 60000U)) warn("sample interval outside [250,60000]");
        }
        else if (key == "profiler.sample_capacity") {
            if (!number(value, c.sample_capacity, std::size_t{100}, std::size_t{120000})) warn("sample capacity outside [100,120000]");
        }
        else if (key == "memory_optimizer.cache_entries") {
            if (!number(value, c.cache_entries, std::size_t{0}, std::size_t{8192})) warn("cache entries outside [0,8192]");
        }
        else if (key == "profiler.max_log_bytes") {
            if (!number(value, c.max_log_bytes, std::uintmax_t{4096}, std::uintmax_t{67108864})) warn("invalid log size");
        }
        else if (key == "profiler.log_retention") {
            if (!number(value, c.log_retention, 1U, 10U)) warn("invalid retention");
        }
        else warn("unsupported key " + key);
    }
    // Parse transaction: never partly enable risky behavior from damaged input.
    if (corrupt) {
        auto warnings = std::move(c.warnings);
        c = Configuration{};
        c.warnings = std::move(warnings);
        c.warnings.emplace_back("Invalid configuration: entire file reverted to safe defaults");
    }
    if (c.preset == "balanced") c.task_budget_ms = std::min(c.task_budget_ms, 0.5);
    if (c.preset == "performance") c.task_budget_ms = std::min(c.task_budget_ms, 1.0);
    if (c.safe_mode || c.preset == "safe") c.task_budget_ms = std::min(c.task_budget_ms, 0.25);
    if (c.fast_travel || c.streaming_optimizer || c.ai_optimizer || c.rendering_optimizer || c.network_optimizer || c.save_optimizer)
        c.warnings.emplace_back("Engine mutation modules unavailable: disabled until verified game adapters exist");
    c.fast_travel = c.streaming_optimizer = c.ai_optimizer = c.rendering_optimizer = c.network_optimizer = c.save_optimizer = false;
    return c;
}
}
