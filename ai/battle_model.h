// The fitted battle-outcome model (DESIGN.md 6.3): an instant estimate of a
// battle from its setup, with no playouts. A logistic regression on a
// projection of the two legions - each reduced to the sums of its creatures'
// properties - fitted by train/export_battle_model.py to battles played by
// the one-ply battle AI. Its tables are generated; nothing here needs a
// machine-learning library.
#pragma once

#include "ai/estimator.h"

namespace bh {

// Outcome classes, in order: attacker wins keeping little / some / most of
// its legion's value; the same three for the defender; mutual elimination;
// time loss.
inline constexpr int kOutcomeClasses = 8;

void battle_outcome_distribution(const BattleSetup& setup, double probability[kOutcomeClasses], BattleModel model = BattleModel::Regression);

// The share of its legion's value the winner keeps in classes 0..5, on average.
double outcome_share(int outcome_class, BattleModel model = BattleModel::Regression);

// The same folded into the numbers the masterboard AI uses.
BattleEstimate model_estimate(const BattleSetup& setup, BattleModel model = BattleModel::Regression);

}  // namespace bh
