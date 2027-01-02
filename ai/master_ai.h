// A player of the whole game (DESIGN.md 6.4). Version 1 is a one-turn
// planner: every legal move of every legion is scored for what it could
// muster there, what an attack is expected to bring (by the battle
// estimator), and how exposed it leaves the legion to each enemy's next
// roll; the best is taken until nothing improves. Battles are played by the
// battle AI. It sees every legion's contents (labelled cheating in DESIGN).
//
// With rollouts > 0 the planner only proposes: its best few moves are each
// judged by playing the game on for `horizon` player-turns, every player
// following the one-turn planner and battles settled at once by a draw from
// the outcome model, and the move after which this player stands best on
// average is made. Every candidate faces the same dice.
#pragma once

#include <array>
#include <memory>
#include <random>
#include <utility>
#include <vector>

#include "ai/battle_ai.h"
#include "ai/estimator.h"
#include "ai/legion_info.h"
#include "engine/game.h"

namespace bh {

struct NetWeights;  // ai/standing_net.h

// One candidate of a lookahead move decision, in the order examined: how
// much better than the first (the planner's own choice) its rollouts came
// out, in standing, and the standard error of that (game_sim --explain).
struct MoveRecord {
    float gain, error;
};

// What the planner's score of a move is made of (rank_moves): [0] the score
// itself, then the terms it is a weighted sum of, then some it does not use.
// For comparing the planner's judgment of moves with the lookahead's
// (game_sim --record-moves, train/move_fit.py).
inline constexpr int kMoveFeatures = 15;
using MoveFeatures = std::array<float, kMoveFeatures>;
// One candidate of a lookahead move decision: its features (all zero for
// stopping) and its rollouts' gain over the first candidate.
struct MoveSample {
    int decision;
    MoveFeatures f;
    float gain, error;
    std::int8_t legion = -1, land = -1;  // the move; -1 for stopping
};

// The first decisions of a game. -1 leaves a decision to the opening policy
// (opening_policy(), DESIGN.md 6.6); game_sim players marked +o force them,
// drawn at random, to measure them.
struct Opening {
    int split = -1;     // what goes with the Titan: index into kOpeningSplits
    int mulligan = -1;  // bit r-1 set: roll again if the first roll is r
    int six = -1;       // on a first-turn 6: 0 no teleport, 1 Titan's legion to a Tower, 2 Titan's to
                        // another land, 3 Angel's to a Tower, 4 Angel's to another land, each to a land
                        // drawn at random; 5-8 the same four with the AI choosing the land;
                        // 9 Titan's legion to a Tower nobody started in, at random (any Tower if none)
};
// The measured opening (DESIGN.md 6.6) for a game of `players`, drawn with
// `rng`, from the home Tower numbered `tower`: the Titan takes the Centaur
// pair from Towers 100, 300, 500 and 600, either pair at random from 200
// and 400 (E018).
Opening opening_policy(int players, int tower, std::mt19937_64& rng);
// Centaurs, Gargoyles, Ogres that start with the Titan; the Angel has the rest.
inline constexpr int kOpeningSplits[7][3] = {{2, 1, 0}, {2, 0, 1}, {1, 2, 0}, {0, 2, 1}, {1, 0, 2}, {0, 1, 2}, {1, 1, 1}};

// The chance, discounted 0.8 a turn, of reaching a land the centre is entered from (labels 1, 8, 15, 22, 29, 36),
// moving as well as each roll allows on an empty board; 1 on those lands. `land` is an index into kLands.
double entry_near(int land);

struct MasterAiConfig {
    BattleAiConfig battle = [] { auto c = BattleAiConfig::light(); c.weights.reach_threat = 1; c.tree = 4; c.tree_defend = 6; c.tree_risk = 0.5; c.titan_back = 16; return c; }();  // E115: a defending Titan's opening by 16 playouts, Titan dead -4 to -7 points in battles, games +0.8 +- 0.86 (level; on at the user's word) //  // E090: the defender 6 deep, +2.9  // E080: +4.9 in games; E084: the tree search 4 deep, +10.2 over 4 playouts; E086: the kill-risk charge, +3.2
    std::uint64_t seed = 1;
    double points = 0.5;       // worth of a point scored, in creature value
    double line = 28;          // should_flee: worth of a score passing a hundred, on top of its points - an Angel (24) and a point of Titan power (4)
    double titan = 1500;       // cost of losing one's own Titan: the game
    double titan_kill = 400;   // worth of killing another player's
    double decisive = 0;       // > 0 (E011), with two players left: a Titan's death is the game, so an attack is worth this times
                               // titan times (chance it kills theirs x what I have yet to win - chance mine dies x what I hold):
                               // the player behind takes an even battle between the Titans, the player ahead does not
    bool imagined = false;     // set for the rollout policy. Its `decisive` takes a Titan's death at its chance, as the real player's
                               // rollouts in effect do (578); the root's squares it, a long shot being worth less than its chance (g14)
    double policy_decisive = -1;  // >= 0 (E011): `decisive` for the rollout policy, apart from the root's
    // Choosing a muster in a Tower: one that makes up the number for a step of a muster tree (a third Ogre: a
    // Minotaur at the next hills) counts for this share of what the step leads to, on top of its own
    // worth. A quarter, by eye: enough to pass a first Gargoyle, more than its points. 0: off.
    double muster_set = 0.25;
    bool muster_third = true;  // on from 24 December at the person's request (E127: level, +0.8 +- 0.86; the steering by muster_future -1.2 and -0.4, not on): with no enemy legion of 0.8 of its worth within two of that legion's moves, a third Lion, Troll or Cyclops (a Griffon, Wyvern or Behemoth later) before the Ranger or Gorgon on offer
    // On from 16 December (E029: the lone seat 37.1, the lone seat without it 28.0): the split the rule
    // chooses is made only if holding the seven together is not surely better by the lookahead's
    // rollouts (the rule's split is the planner's choice there; the player itself only). 0: off.
    double split_judge = 1;
    // An Angel is not summoned out of the Titan's own legion if that leaves it fewer creatures than
    // this, and from another legion that has one by preference. Level in self-play (E003: 33.0 at 5),
    // where nobody punishes a stripped Titan; a person does (13 December game: Green's Titan left
    // with four, attacked next turn and stripped bare). 0: off.
    int titan_keeps = 5;
    double ground = 0.3;       // on from 14 December (0.6 until E023); > 0 (E006): what standing in a land is worth for next turn's muster from it: this share of
                               // the best recruit each roll would carry the legion to, averaged over the rolls
    int muster_pick = 4;       // on from 27 December at the user's word (E157: level at 4, -0.7 +- 2.1; behind at 8, -3.4 +- 2.1); > 0: the real player's muster by the fitted battle value and the legion's discounted growth this many turns ahead
    int muster_future = 0;     // on trial (E120); > 0: ground looks this many of the legion's own turns ahead, for the legion as this turn's muster leaves it, and sheds a pair at seven (muster_future() in master_ai.cpp)
    double ground_ends = 1;    // on from 15 December (E019, E022, E023); > 0: ground counts the musters where a roll can end, not in every land it passes through
    double mobility = 5;       // on from 15 December (E021 to E023); > 0 (STRATEGY_IDEAS 29): a land is worth this much for each land a legion could go on to from it, averaged over the rolls
    double stake_mix = 0.5;  // on from 17 December at 0.5 (E069 +2.6, E074 +3.2 +- 0.61 over 12,000 games a line-up; 0.25 level with it, 0.75 +1.2): the share of a creature's battle stake that is the judge's, the rest its points (none of it, plain_battle, was behind)
    int split_three = 1;  // on from 17 December (E067 +2.0 +- 0.86, E068 +0.8 +- 0.61: level to slightly ahead; kept because a person splits so): three of a kind may be split off a full legion no enemy can reach, if the lookahead prefers it
    double split_sets = 8;  // on from 17 December at 8 (E063: level at 8 and 15, behind at 30 - kept for the splits a person makes, not for strength); > 0: the split rule's penalty for breaking a set that has not yet mustered what it is for, and its credit for sending away one that has
    double route_entry = 0;  // on trial (E177, from E174: a person's legions with the pair enter the centre 39% of the time, the AI's 19%, for want of standing where it is entered from); > 0: a legion that would muster a Warbear, Minotaur or better in the centre is credited this share of that creature's worth times entry_near() of the land it stands on
    bool cyclops_third = false;  // on trial (E182; the person's play: with two Cyclops and no Gorgon or Behemoth, a third Cyclops 27 times and a Gorgon 16 in 30 saved games, the AI's seats 5 and 90): the real player takes the third Cyclops there, unless another legion of its own already holds two or more Cyclops or a Behemoth (the person: 16 to 15 then, 11 to 3 otherwise). For the Behemoth it leads to, test with jungle_rung
    int centre_rung = 0;    // on trial (E137): see choose_move
    int split_each = 1;        // on from 29 December (E169 +5.7 +- 2.0 over 32 positions, E175 +3.2 +- 1.5 over 48 on other seeds: +4.1 +- 1.2 together; E161's 500-game trial had -4.4 +- 3.0); 1: when the lookahead keeps the best seven whole, each other seven's split is put to it too (before, one declined split ended the splitting)
    double split_doubt = 3;    // on from 29 December with split_each (E169, E175); > 0: keeping a seven whole must beat splitting it by this many standard errors (sevens sat two turns each, 27 December game)
    int muster_rule = 0;       // on trial (E163, the user's rules); 1: two Cyclops take a Gorgon first and a third Cyclops after it; two Lions or two Trolls take the Ranger in Plains and Marsh (the third only where it is all there is)
    int screen_turn = 0;        // on trial (E201): see choose_turn - a two-legion turn that lessens the rolls bringing a strong enemy onto the Titan's legion
    int muster_skip = 0;       // on trial (E161); 1: with muster_pick, a legion of five or more musters no lone creature weaker than all it holds (a Tower creature into a strong five)
    double split_strike = 0.6;  // on for every player from 28 December at the user's word (a clear lesson of the 27 December evening game; tests/positions/cases.txt holds it); > 0: a seven stays whole while an enemy within a roll of it is one the seven would beat with a chance over this and the five would not (or it holds a Titan)
    double split_prize = 20;   // on for every player from 29 December (E169: +3.1 +- 1.7 over 32 positions against no minimum)
    int split_holds = 1;    // on from 17 December (E062: +2.2 alone, +2.4 with split_sure, +- 0.86); > 0: players without lookahead do not split a full legion that has a weaker enemy within a roll
    int stake_sets = 1;        // on from 17 December (E058 +1.9, E061 +1.6 +- 0.61 over 12,000 games a line-up); > 0: a creature's stake in a battle is no less than its share of what all of its kind in the legion are worth together (two Warbears are a Giant waiting)
    double hunt = 0;           // > 0 (E003): credit, in titan_kills, for standing where the legion's next roll may carry it
                               // onto an enemy Titan's legion it would beat
    double enemy_loss = 0.5;   // worth of value destroyed in an enemy legion
    double prey_doubt = 0;     // on trial (E128); > 0, with three or more players in: an attack on a legion holding a Titan must beat the best move that is not an attack by this many standard errors
    double core_shed = 0;      // on trial (E173): with titan_core, the share of the creatures beyond its best five that still counts (0: they die free)
    bool titan_core = false;   // on trial (E130, a person's scoring): damage to a Titan's legion counts only past the creatures beyond its best five (it sheds two at seven anyway) (core_loss() in master_ai.cpp); E130: +0.3 +- 0.86 so, level; kept off as an option at the person's design
    double titan_dent = 2;     // on from 14 December; > 0 (E014): should_flee counts value destroyed in an attacker that holds a Titan this much more - a thinned Titan legion is one to catch later
    double caution = 0.595;    // weight of exposure to enemy attack. 0.7 was tuned by self-play; cut 15% at the user's word, 23 December (E117: level in games, +0.8 +- 0.86)
    double caution_titan = -1; // on trial (E117); >= 0: the same weight for the Titan's own legion (< 0: caution)
    int flee_battle = 1;       // 1 from 16 December (E033, E035, E039: the lone seat +1.2 to +1.5 in every trial, at no cost in time); > 0: whether to flee is the lookahead's to say, each of its rollouts playing the battle at hand
                               // (1: by the estimate's quick players, 2: by flee_player) and going on from what is left; 0: the formula
                               // (should_flee) flees, and only a stand is put to the lookahead. 2 won in self-play and gives up a
                               // sixth of the formula's expected loss (DESIGN 6.7), but stands in the test's hopeless defence, so for
                               // now only strong() (the GUI) has it
    int hopeless_any = 0;      // on trial (E161); 1: the hopeless test below is made whatever the flee formula says (two Gargoyles stood against a Titan's five, 27 December game)
    double hopeless = 0;       // with flee_battle: a flee by the formula stands, unasked of the lookahead, if the defender wins at most
                               // this share of six battles played by flee_player (< 0: the lookahead always decides)
    double hopeless_dent = 0.25;  // on from 16 December (E039: 33.7 / 31.1); > 0: and then only if it also destroys less than this share of the attacker's worth -
                               // a defence that cannot win but takes creatures with it is put to the lookahead
    int flee_rollouts = 0;     // rollouts per choice at a flee choice (0: rollouts)
    BattleAiConfig flee_player = BattleAiConfig::light();  // who fights the battle at hand in those rollouts
    int belief_draws = 8;      // hidden: the planner judges an attack over this many draws of the defender's unseen contents (DESIGN 6.7)
    bool sampled_battles = true;   // a battle in a rollout that the estimator has played is settled as one of its playouts ended,
                                   // not drawn from the outcome model (DESIGN 6.7: +3.5 alone, at no cost)
    bool policy_playouts = false;  // the rollout policy judges attacks by this player's playout estimates, not the model; ~5x the time,
                                   // so only strong() (the GUI) has it (DESIGN 6.4)
    int attack_battle = 1;     // 1 from 16 December (E044: the lone seat 34.0, the lone seat without 30.6); > 0: likewise for a move: the battles its rollouts come to in the turn in hand are played (1, 2 as above)
    double split_recruits = 0.5;  // a split is also scored by what both halves could then muster, over all the terrains, this
                                  // many times its worth (0: only the two least valuable go). Not yet measured in self-play
    int reply = 1;             // 1 from 27 December (E151 to E153: +4.2 to +8.1 on 64 rollouts in three players, +5.9 in two); > 0: in a rollout, the movement of each of the next this-many player-turns that is not the chooser's is decided by a small lookahead (reply_rollouts), not by the planner
    int reply_rollouts = 4;
    // E207: the chance an enemy in reach beats the legion comes from the battle model, not from the ratio of strengths. On in the
    // GUI's planner-only player at the user's word (a Titan's legion would not take a third Centaur for a 40% it does not face).
    // Over the saved games it changes little (the planner plays the person's legion move 65.9%, with it 66.3%).
    bool risk_model = false;
    // An enemy the planner gives under 35% to win is not counted in the risk of attack; with this, it is when the legion holds
    // the Titan (the user, 31 December: a Titan's legion walked from its Tower to a Marsh that a Titan's legion reaches on
    // four rolls, for a Ranger, the attack put at just under 35%). On in the GUI's planner-only player; not measured.
    bool risk_summon = false;  // the risk estimate counts the Angel the attacker can summon (on trial; on in the GUI's Planner AI)
    bool risk_vacate = false;  // the risk where a legion moves to is counted with its old land empty (on trial)
    double pin_titan = 0;  // > 0: a legion corking an enemy Titan's exits stays, and it and a striker the model gives this chance do not split (E218, on trial)
    bool risk_titan = false;
    bool reinforce_best = false;  // see choose(): on in the GUI's player at the user's word, 31 December; not measured
    bool lost_floor = false;      // see titan_attack. On in the GUI's player at the user's word, 31 December; not measured
    bool flee_lookahead = false;  // a player with rollouts = 0 decides a flee as the lookahead does, by flee_rollouts (set them): the formula on one
                                  // 12-playout estimate fled a defence the lookahead stands in by 43 thousandths (the user's snapshot, 31 December)
    bool muster_up = false;   // see choose_muster: no third Centaur, Ogre or Gargoyle with something stronger on offer, no third Cyclops that fills the legion. On in the GUI's players at the user's word, 1 January
    bool tower_base = false;  // see choose_muster: no third Gargoyle in a Tower. On in the GUI's player at the user's word, 31 December; not measured
    int rollouts = 0;          // simulated continuations per candidate; 0: one-turn planner only
    int candidates = 12;       // moves examined by rollout, besides ending the move (DESIGN.md 6.4)
    int joint = 1;             // > 0: the lookahead decides a whole movement phase at once (docs/experiments/E002: one to two
                               // points a seat). Its candidates are whole turns: the planner's, and the planner's with one
                               // legion made to take another of its best moves or to stay. 0: move by move, as before
    int joint_rounds = 3;      // the turn chosen is then the one to beat, with one more legion changed, so many times
    int joint_top = 4;         // > 0: the best three moves of this many legions, the most important first, are candidates
                               // whatever the planner makes of them
    int joint_finalists = 4;   // the turns that did best on half the rollouts are then put to all of them, on fresh
                               // dice, against the planner's turn - the many are only screened, so that the best of
                               // sixty lucky ones is not taken for a good one
    int rank_once = 1;         // on from 16 December (E049: 33.6 / 31.4, and a little quicker); > 0: the rollout policy scores a movement phase's moves once, as the phase begins, and
                               // makes them in that order - not again after every legion that moves (nearly half a game's time)
    int battle_model = 0;      // 1 (E014 F, on trial): the battle model fitted on 14 December answers in the rollouts, not the shipped one
    int horizon = 1;           // player-turns simulated beyond the current one. 1 from 16 December (3 until then): under the judge fitted by
                               // self-play the sooner it is asked the better (E041: the lone seat 38.8, the lone seat with 3 25.9), and quicker
    double muster_shed = 0;  // E214: the multi-turn muster pick charges this share of the worth of the pair a muster sheds at seven (off)
    // Intent (plan of 1 January, E216): a legion that holds a line asset (see role() in master_ai.cpp) has its quiet moves and its
    // muster scored by the board-wide growth plan this many musters deep, in place of the recruit's worth and the ground term.
    int intent = 0;
    double intent_weight = 1;  // the plan's value against the risk term
    int intent_part = 0;       // 1: the move only, 2: the muster only (to tell the two apart, E216)
    double stake_angel = 1, stake_shed = 1;  // on trial (E165): an Angel's battle stake times this; the two cheapest creatures' of a legion of six or more, times this (may be below 0)
    double titan_stake = 50;   // what the Titan is worth in battle beyond its power x skill (measured)
    bool net = true;           // judge positions by the network (ai/standing_net.h); false: the linear estimate
    const NetWeights* net_weights = nullptr;  // which network judges: nullptr, the built-in one
    double race = 2;           // > 0: a candidate's rollouts stop at half or three quarters once its mean
                               // gain plus `race` standard errors is below the best so far
    double doubt = 1;          // standard errors a move must beat the planner's own choice by
    double lost_doubt = 0;     // on trial (E160); > 0: an attack the battle estimate gives under one chance in ten must beat the best move that is not such an attack by this many standard errors
    double hold_doubt = 0;     // on trial (E140); > 0: the same for a whole turn that differs by a legion staying where it is
    double titan_tower = 2;  // on from 17 December at the person's request, untrialled (E077): > 0: standard errors a move of the Titan's legion out of a Tower a strong enemy can reach (not an attack) must beat staying by
    int titan_split = 1;  // on from 17 December at the person's request, untrialled (E077): 1: the Titan's legion splits only if it could then muster something better than what it sheds
                               // least 1 - this and the Titan dying at most this often (a person's play: two Centaurs for 24 points and an Angel)
    bool doubt_alt = false;    // on trial (E194): see the whole-turn search
    double titan_floor = 0;    // on trial (E190): > 0, with three or more players in: the Titan's own legion makes no attack the estimate gives less than this chance of winning
    double titan_doubt = 0;    // > 0, with three or more players in: an attack by the Titan's own legion is never the
                               // planner's choice to be beaten; it must beat the best other move by this many standard
                               // errors (winning still leaves the Titan thin among two others). Not yet measured
    Opening opening;           // forced first decisions; -1: the policy's
    bool hidden = false;       // sees only what the rules show of other legions (observe() must see every action)
    int me = -1;               // the player it plays, when hidden
    bool redraw = true;        // hidden: each rollout on a draw of its own of what cannot be seen (else one a turn; DESIGN.md 6.7)
    bool policy_opening = true;  // false: the opening before the study (Titan with two Centaurs and an Ogre,
                                 // no mulligan, a 6 like any other roll) - for comparison
    bool experiment = false;   // a change under trial (game_sim, players marked +x)

    // For play against people, where time is plentiful: 128 rollouts against the default's 16
    // (E035, E039: every doubling up to 128 is ahead). Its battles are fought by the deep battle player: one seat
    // with it beat one with the one-ply player 64.6% to 28.6% (9,000 games),
    // for 2.25 times the time per game. The defaults stay cheap for self-play.
    static MasterAiConfig strong() {
        MasterAiConfig c;
        c.rollouts = 64;  // 28 December: 128 (DESIGN 6.4: +5 over 64) was too slow to play against once the reply search came in
        c.battle = BattleAiConfig::deep();
        c.battle.weights.reach_threat = 1;  // E080: +4.9 in games, +2% in battles
        c.battle.weights.clock_titan = 1;  // 30 December, at the user's word ("should at least try to win"; E193: on 480 fresh Titan-legion attacks, wins 49% to 62% and time losses 26% to 14%)
        // snipe = 6 (30 December, E188) taken out, 1 January, at the user's word: E208, an attacking Titan dead 18.8% -> 22.9% against a flier-hunter and its
        // wins 78.5 -> 74.5; in the 31 December game's own defence on land 13, the Titan dead 15% -> 26% of 500 battles.
        c.titan_floor = 0.6;  // 30 December, at the user's word. Level: -0.28 +- 1.93 over 48 positions, 0.75 -0.41 +- 1.93 (E190)
        c.route_entry = 0.5;  // 30 December, at the user's word, to try. Level: +4.2 +- 2.1 usual seeds, -0.7 +- 2.1 seed 9, +1.75 +- 1.5 over both (E177b)
        c.pin_titan = 0.25;  // 1 January, at the user's word (E218: the trap on the Titan in 2000); position test queued
        c.muster_shed = 0.5;  // 1 January (E214): level from positions (+0.84 +- 1.73 over 48); takes the second Warbear over a Centaur and no throwaway Lion over a second Minotaur in the two musters flagged in play
        c.battle.titan_kill = 1000;  // 1 January: fewer Titans dead in the Titan suites (E208), no cost in mirror games (E211)
        c.battle.tree = 4, c.battle.tree_defend = 6, c.battle.tree_risk = 0.5, c.battle.titan_back = 16;  // E088: level with the 16 playouts in games, at a fraction of the time; the playouts still serve the estimates
        // A flee choice is decided by the lookahead, every rollout fighting the battle out
        // (DESIGN 6.7), as the default does it (flee_battle 1, 16 rollouts): the form the trials measured.
        // (flee_battle 2 here fled a defence the default stands in: Woods, 16 December game, move 1092.)
        c.flee_rollouts = 16;
        // The rollout policy judges attacks by this player's playouts, not the model: +2.8 one
        // against two, the lone plain seat -2.6, at about five times the time (DESIGN 6.4).
        c.policy_playouts = true;
        // The Titan's legion attacks only when the lookahead is sure of it (not yet measured in self-play).
        c.titan_doubt = 2;
        c.doubt_alt = true;  // E194: +3.69 +- 1.71 over 47 positions against the three margins without it (the margins made to act)
        // (muster_future = 5 was on here from 23 December; off from 28 December: behind in its trial (E127), and it sent a
        // legion in front of a seven for a muster five turns off. The muster itself is picked ahead by muster_pick.)
        c.titan_core = true, c.core_shed = 0.5;  // the shed pair at half value: at the user's word, 29 December (E173: +1.4 +- 1.4 against free over 48 positions, level)
        c.points = c.enemy_loss = 0.35;  // E135: +1.7 +- 0.86 at 0.35 and at 0.25; the GUI's player first, the rest after E139's other seeds  // 24 December: level in play (E130, +0.3 +- 0.86), and two Gargoyles no longer stand against a Titan's six
        // split_stand off, 29 December: E169 -5.9 +- 1.9 alone, -7.4 +- 2.2 with split_rolls=2
        c.muster_up = true, c.tower_base = true, c.lost_floor = true, c.reinforce_best = true;
        c.cyclops_third = true;  // 29 December, at the user's word, ahead of E182: the third Cyclops before the Gorgon, as in their own games (27 to 16)
        c.muster_rule = 1;  // the user's muster rules: E167's game trial level (lone +x 33.0, lone plain 30.7, each +- 1.5)  // 28 December, at the user's word after the 27 December evening game: with split_doubt a seven split beside the enemy Titan it then attacked, and a Titan's seven split in reach of the seven that killed it
        // muster_skip off, 31 December, at the user's word: -2.70 +- 1.72 over 48 positions (E196)
        c.hopeless_any = 1, c.split_each = 1, c.split_doubt = 3;  // 28 December, at the user's word after the 27 December game, ahead of their trials (E161)
        c.lost_doubt = 3;  // 27 December, at the user's word (E160: +2.3 +- 2.1 on the usual seeds, a repeat on seed 9 running)
        c.centre_rung = 2, c.prey_doubt = 1, c.hold_doubt = 3;  // 25 December, at the user's word, to try in play; in trials all level (E137, E139, E140: hold_doubt 100 was 3 points behind, so 3)
        return c;
    }
};

// What a player's standing is judged from (train/standing_model.py fits the
// weights): its legions' worth, how many it has and how many can still grow,
// its score, how well its Titan is kept, and how far up the muster trees
// its legions are.
inline constexpr int kStandingInputs = 11;
void standing_inputs(const GameState&, int player, double out[kStandingInputs]);
// How `player` stands, 0 to 1: an estimate of its chance of winning.
double standing(const GameState&, int player);

class MasterAi {
public:
    // The estimator may be shared between players and threads.
    MasterAi(const MasterAiConfig& config, std::shared_ptr<BattleEstimator> estimator)
        : config_(config), battle_(config.battle), estimator_(std::move(estimator)), rng_(config.seed), tracker_(config.me) {}

    // `state` must have a player (not chance) to act. A hidden AI decides on
    // a position drawn from what it knows (LegionTracker::sample), the same
    // draw throughout a turn.
    GameAction choose(const GameState& state);
    // A hidden AI learns from every action taken in the game, by anyone.
    void observe(const GameState& before, const GameAction& a, const GameState& after) {
        if (config_.hidden) tracker_.observe(before, a, after);
    }
    // What a hidden AI knows, to keep and put back when moves are taken back.
    const LegionTracker& known() const { return tracker_; }
    void set_known(const LegionTracker& known) { tracker_ = known; }

    // The planner's view of the moves on offer, best first, with what each
    // gains over the legion staying put (for hints; choose() may look further).
    void rank_moves(const GameState& s, const std::vector<GameAction>& actions, std::vector<std::pair<double, GameAction>>& out,
                    std::vector<MoveFeatures>* features = nullptr);
    const BattleAi& battle_ai() const { return battle_; }
    // For hints, in the movement phase: the best move for one legion, by the
    // same lookahead as choose(). False if it is best left where it is.
    bool best_move_for(const GameState& s, int legion, GameAction& out);
    // For hints, in the movement phase: the legions the planner would move, the most to gain first.
    // Each with the planner's move for it (the lookahead may prefer another: best_move_for).
    std::vector<GameAction> move_order(const GameState& s);
    // If set, every move decision made by rollout appends its candidates here.
    std::vector<MoveRecord>* move_log = nullptr;
    // If set, every move decision made by rollout appends each candidate's features and gain here.
    std::vector<MoveSample>* move_samples = nullptr;
    std::vector<GameState>* move_states = nullptr;  // with move_samples: the position of each decision, as decided on
    // At a flee choice (seen whole, not hidden): what standing fighting gains over
    // fleeing by the lookahead, each rollout playing the battle out (by the battle
    // AI, or by the quick players if flee_battle == 1) and going on from what it
    // leaves; with the standard error of the paired mean. For measuring flee rules.
    MoveRecord fight_gain(const GameState& s);
    // For reviewing a game (game_sim --review): how `me` stands after each of these positions by this
    // player's rollouts, as the gain over the first and the standard error of the paired mean. Every
    // position gets every rollout. With attack_battle, the battles of the turn in hand are fought.
    std::vector<MoveRecord> compare(const std::vector<GameState>& afters, int me);
    // The planner's formula: flee if half the legion's points given up costs less
    // than the estimated fight.
    bool should_flee(const GameState& s);
    // With joint: whole-turn decisions made, and how many chose a turn that differs from the planner's
    // in one legion's move, in a legion left standing, in two legions' moves.
    long joint_counts[4] = {};
    long screen_counts[3] = {};  // screen_turn: turns with a threat to the Titan's legion, with a screening pair offered, with it chosen

private:
    // A whole movement phase: the moves in order, DoneMoving last, and the position after it.
    struct Turn {
        std::vector<GameAction> actions;
        GameState end;
        int kind = 0;       // 0 the planner's, 1 one legion's move forced, 2 a legion held, 3 two moves forced
        double charge = 0;  // costly
        char wary = 0;  // 1: the Titan's own legion attacks in it (titan_doubt); 2: it leaves a threatened Tower (titan_tower)
    };
    bool complete_turn(const GameState& s, const std::vector<GameAction>& forced, std::uint32_t held, Turn& out);
    GameAction choose_turn(const GameState& s, const std::vector<GameAction>& actions);
    std::vector<GameAction> turn_plan_;  // the rest of the turn decided on, and the turn it is for
public:
    const std::vector<GameAction>& turn_plan() const { return turn_plan_; }  // for the GUI's hint for one legion
private:
    int plan_turn_ = -1;

    GameAction choose_move(const GameState& s, const std::vector<GameAction>& actions);
    GameAction choose_first_move(const GameState& s, std::vector<GameAction> actions);
    Opening opening_for(const GameState& s, int player) const;
    GameAction choose_split(const GameState& s, const std::vector<GameAction>& actions);
    GameAction choose_muster(const GameState& s, const std::vector<GameAction>& actions, bool may_pass);
    double judge(const GameState& s, int player) const;
    GameAction best_by_rollout(const GameState& s, const std::vector<GameAction>& candidates);
    // `gains`, if given, gets each position's mean gain over the first and its standard error.
    std::size_t best_position(const std::vector<GameState>& afters, int me, std::vector<MoveRecord>* gains = nullptr, const std::vector<char>* wary = nullptr, const std::vector<double>* charge = nullptr);
    char titan_attack(const GameState& s, const GameAction& a) const;
    double costly(const GameState& s, const GameAction& a) const;
    // Plays on until after player-turn `last`; the mover's standing then.
    double rollout(GameState s, int me, std::uint64_t seed, int last);
    Stakes stakes(const GameState& s) const;

    MasterAiConfig config_;
    BattleAi battle_;
    std::shared_ptr<BattleEstimator> estimator_;
    std::mt19937_64 rng_;
    int staked_turn_ = -1, staked_land_ = -1;  // the battle that battle_ has its stakes for
    // The battles that rollouts play out instead of drawing their outcome: those of this turn, in
    // this land (-1: any), by these players (flee_battle's 1 or 2).
    int played_turn_ = -1, played_land_ = -1, played_by_ = 0;
    std::unique_ptr<MasterAi> policy_;
    std::unique_ptr<MasterAi> reply_;  // E149: the lookahead that moves for the others in a rollout
    std::unordered_map<std::string, std::vector<GameAction>> reply_memo_;  // its movement phases, by position, for one decision
    std::vector<std::pair<double, GameAction>> phase_ranked_;  // rank_once: the phase in hand as first scored
    int phase_turn_ = -1, phase_mover_ = -1;
    int decisions_ = 0;  // move decisions recorded in move_samples
    const GameState* actual_ = nullptr;  // during choose(), when hidden: the position as it is
    LegionTracker tracker_;  // what every player is taken to do in a rollout
};

// For tools (game_sim --muster-study): the worth of mustering `muster` now (-1: nothing) plus what the legion, alone
// on the board, can expect to add by mustering in `depth - 1` more turns (muster_future in master_ai.cpp).
extern thread_local double g_study_line;  // the study's scale on the centre line's creatures (--review-centre)
double muster_ahead(Counts legion, int land, int depth, int muster, bool fitted = false, double discount = 1, const Counts* stock = nullptr, double enemy = 0, double shed = 0);

// growth_plan (E186): what a legion alone on the board can expect to add by mustering, `musters` musters ahead, from
// `land`: having just moved there (and mustering the best on offer) or standing there. See master_ai.cpp.
double planned_growth(const Counts& legion, int land, bool moved, int musters, const Counts& stock, double enemy, int* took = nullptr);  // took: the creature mustered on arriving, -1 none

}  // namespace bh
