#include <palworld_optimizer/core.hpp>
namespace po {
StreamingOptimizer::StreamingOptimizer(StreamingBackend backend) : backend_(std::move(backend)) {
    enabled_ = backend_.request && backend_.poll && backend_.cancel;
}
bool StreamingOptimizer::select(Id destination, bool pressure, Clock::time_point now) {
    if (!enabled_ || !destination) return false;
    if (pressure) { cancel(); return false; }
    if (current_ && current_->destination == destination && current_->state != LoadState::failed) return true;
    cancel();
    if (!enabled_) return false;
    try {
        auto handle = backend_.request(destination);
        if (!handle || !*handle) return false;
        current_ = Request{destination, *handle, now, LoadState::pending};
        return true;
    } catch (...) { enabled_ = false; return false; }
}
void StreamingOptimizer::update(Clock::time_point now) {
    if (!enabled_ || !current_ || current_->state != LoadState::pending) return;
    try {
        current_->state = backend_.poll(current_->handle);
        if (current_->state == LoadState::failed || (current_->state == LoadState::pending && now - current_->started >= timeout_)) {
            const auto handle = std::exchange(current_->handle, 0);
            current_->state = LoadState::failed;
            backend_.cancel(handle);
        }
    } catch (...) { cancel(); enabled_ = false; }
}
void StreamingOptimizer::cancel() {
    if (!current_) return;
    const auto handle = current_->handle;
    current_.reset();
    if (!handle) return;
    try { backend_.cancel(handle); } catch (...) { enabled_ = false; }
}
std::optional<LoadState> StreamingOptimizer::state() const {
    return current_ ? std::optional{current_->state} : std::nullopt;
}
}
