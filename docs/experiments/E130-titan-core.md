# E130 — damage to a Titan's legion scored by its best five (`titan_core`)

Second machine, build `b943407` (ctest passed), 24 December 2026, from 09:51 UTC.
`tools/trial.sh NAME "x=..." 6000 ai+r+h`: three players, 6,000 games a line-up in parts of 1,500, the
same seeds in both line-ups and in every trial. No verdict.

The three queued trials ended at 12:54 UTC. An extra case asked for by the user (below, a local patch)
ran from 13:03 to 14:15 UTC; it is the table's last row.

Share of wins, per cent, each +- 0.61 at 6,000 games; even is 32.5; the margin is the lone `+x` seat's
share less the lone plain seat's, +- 0.86.

| `+x` setting | Games a line-up | Lone `+x` seat | The two plain seats | Lone plain seat (two `+x`) | Margin | Mean length, player-turns | Seconds a part of 1,500 |
|---|---|---|---|---|---|---|---|
| `titan_core=1` | 6,000 / 6,000 | 30.9 | 32.6 / 32.9 | 33.3 | -2.4 +- 0.86 | 66 to 68 | 524 to 558 |
| `titan_core=1,titan_dent=0` | 6,000 / 0 | 30.4 | 32.2 / 33.9 | not played | none | 66 to 67 | 532 to 577 |
| `titan_core=1,prey_doubt=1` | 6,000 / 6,000 | 31.1 | 32.5 / 33.0 | 33.4 | -2.3 +- 0.86 | 67 to 69 | 526 to 561 |
| `titan_core=1,titan_core_angel=0` (local patch) | 6,000 / 6,000 | 32.2 | 32.2 / 31.9 | 31.9 | +0.3 +- 0.86 | 67 to 68 | 533 to 556 |

`E130-core-dent0` was stopped by `tools/trial.sh` as behind after its first line-up (30.4, 3.4 standard
errors below even); its second line-up was not played.

## Extra case, at the user's word: without the Angel a fighting attacker summons

`titan_core=1` changes three things at once where the enemy legion holds a Titan: the best-five count
in the flee formula and its hopeless test, the Angel taken off there (`core_loss(..., true)`), and the
best-five count in the planner's attack value (no Angel there). The trials above do not tell these
apart. With `titan_dent=2` the Angel is 24 x 1.5 = 36 against standing, wherever the attacker's owner
has an Angel or Archangel in another legion and the attacker is under seven high or loses a creature.

To separate it, a local switch `titan_core_angel` (default true; false passes `summons = false` in
`should_flee` and in the hopeless test) was added on this machine only, in a scratch worktree at
`b943407`, **not committed**, and removed after the run. Queued after `E130-core-prey1`:

    tools/trial.sh E130-core-noangel "titan_core=1,titan_core_angel=0" 6000 ai+r+h

### Result

Build `b943407` plus the patch below (`b943407+dirty` in the log), ctest passed (1/1).

The switch acts. 200 games on one seed, shares by seat:

| Setting | Seat 1 (`+x`) | Seat 2 | Seat 3 |
|---|---|---|---|
| `titan_core=1` | 29.0 | 37.5 | 29.0 |
| `titan_core=1,titan_core_angel=1` | 29.0 | 37.5 | 29.0 |
| `titan_core=1,titan_core_angel=0` | 26.5 | 37.0 | 30.5 |

The trial, beside `titan_core=1` on the same seeds (shares +- 0.61, margins +- 0.86):

| `+x` setting | Lone `+x` seat | Lone plain seat (two `+x`) | Margin |
|---|---|---|---|
| `titan_core=1` | 30.9 | 33.3 | -2.4 |
| `titan_core=1,titan_core_angel=0` | 32.2 | 31.9 | +0.3 |
| difference | +1.3 | -1.4 | +2.7 (+- 1.2 were the two trials independent; they share seeds) |

Wins by seat, per cent, for the extra case: `+x,plain,plain` 32.2 / 32.2 / 31.9; `+x,+x,plain`
33.0 / 31.7 / 31.9. The two line-ups differ by seat, so the margin is not the sample's seat skew alone.

So with the Angel left out of the flee side, the best-five count (flee formula, hopeless test and the
planner's attack value together) is within one standard error of the plain player; with the Angel in,
it is 2.8 standard errors behind. What this does not show: the best-five count on the flee side apart
from the attack side, and a smaller Angel term (the switch is all or nothing).

The scratch worktree with the patch was removed after the run; nothing of it is in the repository
but this diff.

The patch:

```diff
diff --git a/ai/master_ai.cpp b/ai/master_ai.cpp
index 79b9b6d..7cbfd4c 100644
--- a/ai/master_ai.cpp
+++ b/ai/master_ai.cpp
@@ -641,7 +641,7 @@ bool MasterAi::should_flee(const GameState& s) {
     const int mine = legion_value(s, s.defender), theirs = legion_value(s, s.attacker);
     const double dent = config_.enemy_loss * (1 + config_.titan_dent * (s.legions[s.attacker].count(C::Titan) > 0));
     const bool core = config_.titan_core && s.legions[s.attacker].count(C::Titan) > 0;
-    const double fight = e.defender_left + config_.points * (e.defender_points - e.attacker_points) + dent * (core ? core_loss(s, s.attacker, theirs - e.attacker_left, true) : theirs - e.attacker_left) +
+    const double fight = e.defender_left + config_.points * (e.defender_points - e.attacker_points) + dent * (core ? core_loss(s, s.attacker, theirs - e.attacker_left, config_.titan_core_angel) : theirs - e.attacker_left) +
                          e.defender_wins * lines(s.defender, theirs) - e.attacker_wins * lines(s.attacker, mine);
     const double flee = -config_.points * mine / 2.0 - lines(s.attacker, mine / 2);
     return flee > fight;
@@ -1331,7 +1331,7 @@ GameAction MasterAi::choose(const GameState& actual) {
                 const BattleSetup setup = battle_setup(s, s.attacker, s.defender, static_cast<EntrySide>(s.legions[s.attacker].entry_side));
                 const BattleEstimate e = estimate_battle(setup, 6, config_.seed, config_.flee_player);
                 const double whole = legion_value(s, s.attacker);
-                if (e.defender_wins <= config_.hopeless && (config_.hopeless_dent <= 0 || (config_.titan_core && s.legions[s.attacker].count(C::Titan) ? core_loss(s, s.attacker, whole - e.attacker_left, true) : whole - e.attacker_left) < config_.hopeless_dent * whole)) return *find(GameAction::Flee);
+                if (e.defender_wins <= config_.hopeless && (config_.hopeless_dent <= 0 || (config_.titan_core && s.legions[s.attacker].count(C::Titan) ? core_loss(s, s.attacker, whole - e.attacker_left, config_.titan_core_angel) : whole - e.attacker_left) < config_.hopeless_dent * whole)) return *find(GameAction::Flee);
             }
             played_turn_ = s.turn, played_land_ = s.legions[s.attacker].land, played_by_ = config_.flee_battle;
             const int rollouts = config_.rollouts;
diff --git a/ai/master_ai.h b/ai/master_ai.h
index 8a8263b..d8974ef 100644
--- a/ai/master_ai.h
+++ b/ai/master_ai.h
@@ -111,6 +111,7 @@ struct MasterAiConfig {
     double enemy_loss = 0.5;   // worth of value destroyed in an enemy legion
     double prey_doubt = 0;     // on trial (E128); > 0, with three or more players in: an attack on a legion holding a Titan must beat the best move that is not an attack by this many standard errors
     bool titan_core = false;   // on trial (E130, a person's scoring): damage to a Titan's legion counts only past the creatures beyond its best five (it sheds two at seven anyway), less the Angel a fighting attacker summons in (core_loss() in master_ai.cpp)
+    bool titan_core_angel = true;   // E130 extra case (second machine, not committed): false leaves the Angel a fighting attacker summons out of the flee formula and its hopeless test
     double titan_dent = 2;     // on from 14 December; > 0 (E014): should_flee counts value destroyed in an attacker that holds a Titan this much more - a thinned Titan legion is one to catch later
     double caution = 0.595;    // weight of exposure to enemy attack. 0.7 was tuned by self-play; cut 15% at the user's word, 23 December (E117: level in games, +0.8 +- 0.86)
     double caution_titan = -1; // on trial (E117); >= 0: the same weight for the Titan's own legion (< 0: caution)
diff --git a/tools/game_sim.cpp b/tools/game_sim.cpp
index 88b0cd0..7263758 100644
--- a/tools/game_sim.cpp
+++ b/tools/game_sim.cpp
@@ -117,7 +117,7 @@ bool set_trial(MasterAiConfig& c, const std::string& key, double v) {
         {"joint", &M::joint}, {"titan_keeps", &M::titan_keeps}, {"joint_rounds", &M::joint_rounds}, {"joint_top", &M::joint_top}, {"joint_finalists", &M::joint_finalists},
     };
     static const std::pair<const char*, bool M::*> bools[] = {
-        {"sampled_battles", &M::sampled_battles}, {"policy_playouts", &M::policy_playouts}, {"redraw", &M::redraw}, {"net", &M::net}, {"muster_third", &M::muster_third}, {"titan_core", &M::titan_core},
+        {"sampled_battles", &M::sampled_battles}, {"policy_playouts", &M::policy_playouts}, {"redraw", &M::redraw}, {"net", &M::net}, {"muster_third", &M::muster_third}, {"titan_core", &M::titan_core}, {"titan_core_angel", &M::titan_core_angel},
     };
     for (const auto& [name, field] : doubles)
         if (key == name) return c.*field = v, true;
```

## Verdict (24 December, laptop)

- The Angel deduction is **removed**: `titan_core=1` was -2.4 +- 0.86 with it and +0.3 without, on
  the same seeds. It took a whole Angel (36 at the Titan weights) off what standing does to the
  attacker, more than a 100-point legion gives up by fleeing, so legions fled that should have
  fought. `core_loss` no longer has it.
- The best-five rule alone is level (+0.3). It stays an option, **off by default and on for the
  GUI's player** (`MasterAiConfig::strong()`): it is the person's scoring, it costs nothing in
  play, and with it the two Gargoyles of the 23 December snapshot flee a Titan's six on 3 of 3
  seeds where they stood on 3 of 3.
- `titan_dent=0` and `prey_doubt=1` beside it were behind (30.4; -2.3), but both ran with the Angel
  deduction, so neither says anything about those settings alone.
