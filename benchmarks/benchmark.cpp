#include <palworld_optimizer/core.hpp>
#include <iostream>
#include <fstream>
int main(int argc, char** argv) {
    po::PerformanceProfiler profiler(60000);
    constexpr std::size_t iterations = 1000000;
    auto start = po::Clock::now();
    for (std::size_t i = 0; i < iterations; ++i) profiler.frame(16.0 + (i % 7));
    auto elapsed = po::Milliseconds(po::Clock::now() - start).count();
    auto summary_start = po::Clock::now();
    const auto summary = profiler.summary();
    const auto summary_ms = po::Milliseconds(po::Clock::now() - summary_start).count();
    std::ofstream file;
    if (argc > 1) file.open(argv[1]);
    auto& out = file.is_open() ? file : std::cout;
    out << "benchmark,iterations,total_ms,ns_per_sample,retained_samples\nframe_ingest," << iterations << ',' << elapsed << ','
        << elapsed * 1000000 / iterations << ',' << summary.samples << "\nsummary,1," << summary_ms << ",," << summary.samples << '\n';
    return 0;
}
