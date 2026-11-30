#include <palworld_optimizer/core.hpp>
#include <stdexcept>
namespace po {
TaskScheduler::TaskScheduler(std::size_t capacity) : capacity_(std::min(capacity, std::size_t{4096})), owner_(std::this_thread::get_id()) {
    tasks_.reserve(capacity_);
    keys_.reserve(capacity_);
}
bool TaskScheduler::enqueue(Id key, unsigned priority, std::function<void()> callback) {
    if (std::this_thread::get_id() != owner_) throw std::logic_error("Scheduler thread violation");
    if (!callback || tasks_.size() >= capacity_ || keys_.contains(key) || quarantined_.contains(key)) return false;
    keys_.insert(key);
    try { tasks_.push_back({key, priority, sequence_++, std::move(callback)}); }
    catch (...) { keys_.erase(key); throw; }
    return true;
}
std::size_t TaskScheduler::run(Milliseconds budget, std::size_t max_per_update) {
    if (std::this_thread::get_id() != owner_) throw std::logic_error("Scheduler thread violation");
    if (!std::isfinite(budget.count()) || budget.count() <= 0) return 0;
    const auto start = Clock::now();
    std::size_t count{};
    while (!tasks_.empty() && count < max_per_update && Milliseconds(Clock::now() - start) < budget) {
        const auto it = std::min_element(tasks_.begin(), tasks_.end(), [](const auto& a, const auto& b) {
            return a.priority < b.priority || (a.priority == b.priority && a.sequence < b.sequence);
        });
        auto task = std::move(*it);
        tasks_.erase(it);
        // Keep key reserved while running to prevent reentrant duplication.
        try { task.callback(); }
        catch (...) {
            ++failed;
            // Bounded circuit breaker; clear all tasks if quarantine fills.
            if (quarantined_.size() < capacity_) quarantined_.insert(task.key);
            else { tasks_.clear(); keys_.clear(); capacity_ = 0; }
        }
        keys_.erase(task.key);
        ++count;
    }
    return count;
}
void TaskScheduler::clear() {
    if (std::this_thread::get_id() != owner_) throw std::logic_error("Scheduler thread violation");
    tasks_.clear(); keys_.clear(); quarantined_.clear();
}
}
