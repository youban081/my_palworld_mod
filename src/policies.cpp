#include <palworld_optimizer/core.hpp>
namespace po {
Protection BaseProtectionManager::classify(const ActorFacts& a) const noexcept {
    if (!a.world || !a.object || !a.generation) return Protection::unknown;
    const std::array flags{a.base_owned, a.inside_active_base, a.base_dependency, a.working,
        a.transporting, a.combat, a.quest, a.chunk_protected};
    if (std::ranges::find(flags, Knowledge::yes) != flags.end()) return Protection::protected_actor;
    if (std::ranges::find(flags, Knowledge::unknown) != flags.end() || a.wild != Knowledge::yes) return Protection::unknown;
    return Protection::eligible_wild;
}
AITier choose_ai_tier(const ActorFacts& a, double distance, AITier previous, bool experimental) {
    if (!experimental || !std::isfinite(distance) || distance < 0 ||
        BaseProtectionManager{}.classify(a) != Protection::eligible_wild) return AITier::original;
    // 20 m hysteresis around the nominal 100 m and 250 m boundaries.
    if (previous == AITier::distant && distance >= 230) return AITier::distant;
    if (distance > 270) return AITier::distant;
    if (previous != AITier::original && distance >= 80) return AITier::medium;
    if (distance > 120) return AITier::medium;
    return AITier::original;
}
void QueryCache::put(Id key, Id world, Id generation, Id revision, std::int64_t value) {
    if (!capacity_ || !world || !generation) return;
    if (!entries_.contains(key) && entries_.size() >= capacity_) entries_.erase(entries_.begin());
    entries_.insert_or_assign(key, Entry{world, generation, revision, value});
}
std::optional<std::int64_t> QueryCache::get(Id key, Id world, Id generation, std::optional<Id> revision) const {
    if (!revision) return {};
    auto it = entries_.find(key);
    if (it == entries_.end() || it->second.world != world || it->second.generation != generation || it->second.revision != *revision) return {};
    return it->second.value;
}
double AdaptiveOptimizer::budget(double configured, std::optional<double> frame, unsigned memory, bool enabled) {
    if (!std::isfinite(configured) || configured <= 0) return 0;
    if (!enabled) return configured;
    if (frame && std::isfinite(*frame) && *frame > 0) smoothed_frame_ms_ += 0.05 * (*frame - smoothed_frame_ms_);
    double factor = 1.0;
    if (smoothed_frame_ms_ > 25) factor *= 0.5;
    if (memory >= 90) factor *= 0.25;
    else if (memory >= 80) factor *= 0.5;
    return configured * factor;
}
}
