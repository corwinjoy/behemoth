// What a battle is expected to come to, for the masterboard AI: the battle
// is played out a number of times by the one-ply battle AI and the results
// averaged (DESIGN.md 6.3). Results are cached by setup.
#pragma once

#include <array>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

#include "ai/battle_ai.h"
#include "engine/battle.h"

namespace bh {

struct BattleEstimate {
    double attacker_wins = 0, defender_wins = 0;      // probabilities; the rest is mutual or time loss
    double attacker_points = 0, defender_points = 0;  // mean points scored
    double attacker_left = 0, defender_left = 0;      // mean value (power x skill) of the legion afterwards; the
                                                      // attacker's less the Angel it summoned from another legion
    double attacker_titan_dies = 0, defender_titan_dies = 0;
};

// How one playout of a battle ended: its units (those of start_battle(setup),
// then any that arrived - a summoned Angel, a reinforcement) as they were at
// the end, alive or not.
struct BattleSample {
    std::array<Unit, kMaxUnits> units;
    std::uint8_t unit_count = 0;
    bool time_loss = false;
};

// With `samples`, also the end of each of the first samples->capacity() playouts.
// With `may_hold`, the defender also gets to stand back where it came on and wait (the quick player
// always comes out to fight), and what is returned is whichever way leaves the defender better off.
BattleEstimate estimate_battle(const BattleSetup& setup, int playouts, std::uint64_t seed = 1, std::vector<BattleSample>* samples = nullptr, bool may_hold = false,
                               bool* held = nullptr, int threads = 1);  // `held`: whether standing back was the defender's choice
// The same, with both sides played by the given player rather than the quick
// one: slower, and truer where care matters - the quick attacker loses far
// more to a hopeless defence than a careful one does.
// (`defender`: another player for that side.)
BattleEstimate estimate_battle(const BattleSetup& setup, int playouts, std::uint64_t seed, BattleAiConfig player,
                               std::vector<BattleSample>* samples = nullptr, const BattleAiConfig* defender = nullptr, int threads = 1);

// Thread-safe. Two setups that differ only in the order of their creatures
// are the same battle. With playouts = 0 the fitted model answers instead
// (ai/battle_model.h): instant, and nothing is cached.
class BattleEstimator {
public:
    // `threads`: an estimate's playouts are shared among so many (the answer is the same); for a program with cores to spare.
    explicit BattleEstimator(int playouts = 16, bool may_hold = false, int threads = 1) : playouts_(playouts), may_hold_(may_hold), threads_(threads) {}
    BattleEstimate operator()(const BattleSetup& setup);
    std::size_t size() const { return cache_.size(); }
    // Whether the defender of this battle does better standing back than coming out (estimating it if need be).
    bool holds(const BattleSetup& setup);
    // One of the playouts behind a cached estimate, picked by `pick`; false if
    // the setup has not been estimated (nothing is played to answer).
    bool sample(const BattleSetup& setup, std::uint64_t pick, BattleSample& out);
    int model = 0;  // with playouts = 0: which fitted model answers (ai/battle_model.h)
    static constexpr std::size_t kSamples = 8;  // kept per setup

private:
    int playouts_;
    bool may_hold_;  // estimate_battle's: the defender may stand back and wait
    int threads_;
    std::mutex mutex_;
    struct Entry {
        BattleEstimate estimate;
        std::vector<BattleSample> samples;
        bool held = false;
    };
    std::unordered_map<std::string, Entry> cache_;
};

}  // namespace bh
