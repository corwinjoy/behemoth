#include "ai/estimator.h"

#include <algorithm>
#include <thread>

#include "ai/battle_ai.h"
#include "ai/battle_model.h"

namespace bh {

BattleEstimate estimate_battle(const BattleSetup& setup, int playouts, std::uint64_t seed, std::vector<BattleSample>* samples, bool may_hold, bool* held_out,
                               int threads) {
    if (held_out) *held_out = false;
    BattleAiConfig quick;
    quick.strike_depth = 0;
    quick.maneuver_orderings = 2;
    BattleEstimate e = estimate_battle(setup, playouts, seed, quick, samples, nullptr, threads);
    // No other way to try where the defender wins as it is, or has nothing to stand with.
    if (!may_hold || e.attacker_wins <= 0.1 || e.attacker_wins >= 0.95) return e;
    // The quick defender comes out to fight. A defender may also stand back where it came on and
    // let the attacker come or run out of time (a time loss costs the attacker its legion): the
    // battle is played that way too, and the defender takes whichever leaves it better off.
    BattleAiConfig held = quick;
    held.hold = true;
    std::vector<BattleSample> held_samples;
    if (samples) held_samples.reserve(samples->capacity());
    const BattleEstimate h = estimate_battle(setup, playouts, seed, quick, samples ? &held_samples : nullptr, &held, threads);
    const auto defender_gain = [](const BattleEstimate& b) {
        return b.defender_left + b.defender_points - b.attacker_left - b.attacker_points + 200 * (b.attacker_titan_dies - b.defender_titan_dies);
    };
    if (defender_gain(h) <= defender_gain(e)) return e;
    if (samples) *samples = std::move(held_samples);
    if (held_out) *held_out = true;
    return h;
}

BattleEstimate estimate_battle(const BattleSetup& setup, int playouts, std::uint64_t seed, BattleAiConfig config, std::vector<BattleSample>* samples,
                               const BattleAiConfig* defender_config, int threads) {
    const bool titan[2] = {std::find(setup.attacker.begin(), setup.attacker.end(), Creature::Titan) != setup.attacker.end(),
                           std::find(setup.defender.begin(), setup.defender.end(), Creature::Titan) != setup.defender.end()};
    // Each playout on its own, so that they can be shared among threads: what it adds to the estimate, and how it ended.
    std::vector<BattleEstimate> parts(static_cast<std::size_t>(playouts));
    std::vector<BattleSample> ends(samples ? std::min(static_cast<std::size_t>(playouts), samples->capacity() - samples->size()) : 0);
    const auto play = [&](int k) {
        BattleAiConfig mine = config;
        mine.seed = seed + static_cast<std::uint64_t>(k);
        BattleAiConfig other = defender_config ? *defender_config : mine;
        other.seed = mine.seed;
        BattleAi attacker(mine), defender(other);
        std::mt19937_64 dice(mine.seed ^ 0x9e3779b97f4a7c15ull);
        BattleState s = start_battle(setup);
        while (s.phase != Phase::Over) {
            const Actor actor = to_act(s);
            if (actor == Actor::Chance) apply(s, chance_outcome(s, uniform01(dice)));
            else apply(s, (actor == Actor::Attacker ? attacker : defender).choose(s));
        }
        const BattleResult r = result(s);
        if (static_cast<std::size_t>(k) < ends.size()) {
            BattleSample& out = ends[static_cast<std::size_t>(k)];
            std::copy(s.units, s.units + s.unit_count, out.units.begin());
            out.unit_count = static_cast<std::uint8_t>(s.unit_count);
            out.time_loss = s.time_loss;
        }
        BattleEstimate& e = parts[static_cast<std::size_t>(k)];
        e.attacker_wins += r.defender_eliminated && !r.attacker_eliminated;
        e.defender_wins += r.attacker_eliminated && !r.defender_eliminated;
        e.attacker_points += r.attacker_points;
        e.defender_points += r.defender_points;
        e.attacker_titan_dies += titan[0] && r.attacker_eliminated;
        e.defender_titan_dies += titan[1] && r.defender_eliminated;
        const int began = static_cast<int>(setup.attacker.size() + setup.defender.size());
        for (int i = 0; i < s.unit_count; ++i) {
            const Unit& u = s.units[i];
            // A summoned Angel came out of another of the attacker's legions: alive it is no gain,
            // and dead it is a loss, to be set against what the attacking legion has left.
            if (i >= began && u.side == Side::Attacker) e.attacker_left -= u.value();
            if (!u.alive) continue;
            if (u.side == Side::Attacker && !r.attacker_eliminated) e.attacker_left += u.value();
            if (u.side == Side::Defender && !r.defender_eliminated) e.defender_left += u.value();
        }
    };
    threads = std::min(threads, playouts);
    if (threads > 1) {
        std::vector<std::thread> workers;
        for (int t = 0; t < threads; ++t)
            workers.emplace_back([&, t] {
                for (int k = t; k < playouts; k += threads) play(k);
            });
        for (std::thread& w : workers) w.join();
    } else {
        for (int k = 0; k < playouts; ++k) play(k);
    }
    if (samples) samples->insert(samples->end(), ends.begin(), ends.end());
    BattleEstimate e;
    double BattleEstimate::* const fields[] = {&BattleEstimate::attacker_wins, &BattleEstimate::defender_wins, &BattleEstimate::attacker_points,
                                               &BattleEstimate::defender_points, &BattleEstimate::attacker_left, &BattleEstimate::defender_left,
                                               &BattleEstimate::attacker_titan_dies, &BattleEstimate::defender_titan_dies};
    for (auto f : fields) {
        for (const BattleEstimate& part : parts) e.*f += part.*f;
        e.*f /= playouts;
    }
    return e;
}

namespace {

// Two setups that differ only in the order of their creatures are one key.
std::string setup_key(const BattleSetup& setup) {
    std::string key;
    const auto list = [&](std::vector<Creature> legion, int score) {
        std::sort(legion.begin(), legion.end());
        for (Creature c : legion) key += static_cast<char>('A' + static_cast<int>(c));
        key += static_cast<char>('0' + titan_power(score));  // Titan power is all the score changes
        key += '|';
    };
    key += static_cast<char>('a' + static_cast<int>(setup.terrain));
    key += static_cast<char>('0' + static_cast<int>(setup.attacker_side));
    key += static_cast<char>('0' + setup.summon_angel + 2 * setup.summon_archangel);
    const bool a_titan = std::find(setup.attacker.begin(), setup.attacker.end(), Creature::Titan) != setup.attacker.end();
    const bool d_titan = std::find(setup.defender.begin(), setup.defender.end(), Creature::Titan) != setup.defender.end();
    list(setup.attacker, a_titan ? setup.attacker_score : 0);
    list(setup.defender, d_titan ? setup.defender_score : 0);
    key += std::to_string(setup.reinforcements);
    return key;
}

}  // namespace

BattleEstimate BattleEstimator::operator()(const BattleSetup& setup) {
    if (playouts_ == 0) return model_estimate(setup);
    const std::string key = setup_key(setup);
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        const auto it = cache_.find(key);
        if (it != cache_.end()) return it->second.estimate;
    }
    Entry entry;
    entry.samples.reserve(kSamples);
    entry.estimate = estimate_battle(setup, playouts_, std::hash<std::string>{}(key), &entry.samples, may_hold_, &entry.held, threads_);
    const std::lock_guard<std::mutex> lock(mutex_);
    return cache_.emplace(key, std::move(entry)).first->second.estimate;
}

bool BattleEstimator::holds(const BattleSetup& setup) {
    if (!may_hold_ || playouts_ == 0) return false;
    (*this)(setup);
    const std::lock_guard<std::mutex> lock(mutex_);
    return cache_.find(setup_key(setup))->second.held;
}

bool BattleEstimator::sample(const BattleSetup& setup, std::uint64_t pick, BattleSample& out) {
    if (playouts_ == 0) return false;
    const std::string key = setup_key(setup);
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto it = cache_.find(key);
    if (it == cache_.end() || it->second.samples.empty()) return false;
    out = it->second.samples[pick % it->second.samples.size()];
    return true;
}

}  // namespace bh
