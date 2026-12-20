// The network that judges a battle in progress (docs/experiments/E100-field-net.md). Read at the
// start of a maneuver, it says of every creature on the field how likely its owner is to keep it
// when the battle is over, and what else the battle will bring (points, creatures still to
// arrive). The battle search values its leaves by that instead of by the creatures standing.
// Every creature is a row of features - what it is, who is striking it, who could reach it,
// who stands beside it; the rows are summed by side, and a creature's fate is read from its own
// row and the two sums. Trained by train/field_net.py on battles recorded by battle_lab --record.
#pragma once

#include <string>

#include "engine/battle.h"

namespace bh {

inline constexpr int kFieldUnit = 20;                   // features of a creature; [0] is 1 if it is still fighting
inline constexpr int kFieldGlobal = 8 + kTerrainCount;  // features of the battle

// A battle as the network reads it, and - when recorded - how it ended. All floats: a file of these is the training set.
struct FieldRow {
    float g[kFieldGlobal];
    float u[kMaxUnits][kFieldUnit];
    float kept[kMaxUnits];  // recorded: 1 if the creature was alive at the end and its side not eliminated
    float extra;            // recorded: (attacker's points - defender's + the worth of creatures that arrived later and were kept, the attacker's counted +) / 100
};
void field_features(const BattleState&, FieldRow& out);

struct FieldNet;
const FieldNet* load_field_net(const std::string& path);  // written by train/field_net.py; throws if it is not one
// Fills kept[i] (0 to 1) for every creature of the row still fighting; returns `extra`.
double field_net(const FieldRow&, float kept[kMaxUnits], const FieldNet&);

}  // namespace bh
