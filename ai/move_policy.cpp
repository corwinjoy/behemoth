#include "ai/move_policy.h"

#include <algorithm>

namespace bh {
namespace {
#include "ai/move_policy_generated.inc"
}

double move_score(const MoveFeatures& f) {
    float h1[kMoveHidden], h2[kMoveHidden];
    for (int j = 0; j < kMoveHidden; ++j) {
        float z = kMoveB1[j];
        for (int i = 0; i < kMoveFeatures; ++i) z += kMoveW1[j * kMoveFeatures + i] * f[static_cast<std::size_t>(i)];
        h1[j] = std::max(z, 0.0f);
    }
    for (int j = 0; j < kMoveHidden; ++j) {
        float z = kMoveB2[j];
        for (int i = 0; i < kMoveHidden; ++i) z += kMoveW2[j * kMoveHidden + i] * h1[i];
        h2[j] = std::max(z, 0.0f);
    }
    float z = kMoveB3;
    for (int i = 0; i < kMoveHidden; ++i) z += kMoveW3[i] * h2[i];
    return z;
}

}  // namespace bh
