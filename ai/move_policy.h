// The learned move scorer (DESIGN.md 6.4): a small network over the
// planner's own view of a move (MoveFeatures), trained by
// train/move_policy.py to pick what the lookahead picks. Higher is better;
// only differences between moves of the same decision mean anything.
#pragma once

#include "ai/master_ai.h"

namespace bh {

double move_score(const MoveFeatures& f);

}  // namespace bh
