#include "ai/standing_net.h"

#include <algorithm>
#include <cmath>

namespace bh {
namespace {

#include "ai/standing_net_generated.inc"

static_assert(2 * kCreatureCount + kTerrainCount + 2 == kNetLegionInputs, "retrain: train/standing_net.py and LegionRow disagree");
constexpr int D = kNetWidth;

// out[r] = bias[r] + sum over c of w[r * cols + c] * in[c]
void affine(const float* w, const float* bias, int rows, int cols, const float* in, float* out) {
    for (int r = 0; r < rows; ++r) {
        float total = bias ? bias[r] : 0;
        const float* row = w + r * cols;
        for (int c = 0; c < cols; ++c) total += row[c] * in[c];
        out[r] = total;
    }
}

}  // namespace

void read_position(const GameState& s, NetPosition& out) {
    PositionRow& p = out.row;
    p = {};
    p.turn = s.turn;
    p.players = s.player_count;
    p.mover = static_cast<std::uint8_t>(s.mover);
    for (int i = 0; i < s.player_count; ++i) {
        if (s.players[i].alive) p.alive = static_cast<std::uint8_t>(p.alive | (1u << i));
        p.score[i] = static_cast<std::uint16_t>(std::min(s.players[i].score, 65535));
    }
    int land[kMaxLegions];
    LandMask held[kMaxPlayers];
    for (const Legion& l : s.legions) {
        if (l.owner < 0) continue;
        LegionRow& r = out.legions[p.legions] = {};
        land[p.legions++] = l.land;
        held[l.owner].set(l.land);
        r.owner = static_cast<std::uint8_t>(l.owner);
        r.terrain = static_cast<std::uint8_t>(kLands[l.land].terrain);
        if (l.count(Creature::Titan)) r.titan_power = static_cast<std::uint8_t>(titan_power_of(s, l.owner));
        const std::uint32_t options = l.height() < kMaxLegion ? muster_options(l.creatures, kLands[l.land].terrain, s.stock) : 0;
        for (int c = 0; c < kCreatureCount; ++c) {
            r.counts[c] = l.creatures[static_cast<std::size_t>(c)];
            r.musters[c] = (options >> c) & 1;
        }
    }
    const int n = p.legions;
    std::fill(out.reach, out.reach + n * n, std::uint8_t{0});
    for (int i = 0; i < n; ++i) {
        LandMask foes;
        for (int q = 0; q < s.player_count; ++q)
            if (q != out.legions[i].owner) foes |= held[q];
        for (int roll = 1; roll <= 6; ++roll) {
            const LandMask hits = legion_moves(land[i], roll, foes, {}).engagements;
            if (hits.none()) continue;
            for (int j = 0; j < n; ++j)
                if (out.legions[j].owner != out.legions[i].owner && hits[static_cast<std::size_t>(land[j])]) ++out.reach[i * n + j];
        }
    }
}

void net_standing(const PositionRow& pos, const LegionRow* rows, const std::uint8_t* reach, double out[kMaxPlayers]) {
    const int n = pos.legions;
    static thread_local float h[kMaxLegions][D], q[kMaxLegions][D], k[kMaxLegions][D], v[kMaxLegions][D];

    // Each legion on its own. The inputs are mostly zero, so the first layer
    // adds up the columns of those that are not.
    for (int i = 0; i < n; ++i) {
        const LegionRow& r = rows[i];
        float a[kNetHidden];
        std::copy(std::begin(kNetB1), std::end(kNetB1), a);
        int height = 0;
        const auto add = [&](int input, float x) {
            if (x == 0) return;
            const float* w = kNetW1 + input * kNetHidden;
            for (int j = 0; j < kNetHidden; ++j) a[j] += w[j] * x;
        };
        for (int c = 0; c < kCreatureCount; ++c) {
            add(c, r.counts[c]);
            add(kCreatureCount + c, r.musters[c]);
            height += r.counts[c];
        }
        add(2 * kCreatureCount + r.terrain, 1);
        add(2 * kCreatureCount + kTerrainCount, r.titan_power);
        add(2 * kCreatureCount + kTerrainCount + 1, static_cast<float>(height));
        for (float& x : a) x = std::max(x, 0.0f);
        affine(kNetW2, kNetB2, D, kNetHidden, a, h[i]);
        for (float& x : h[i]) x = std::max(x, 0.0f);
    }

    // The legions look at one another.
    const int dh = D / kNetHeads;
    const float scale = 1 / std::sqrt(static_cast<float>(dh));
    for (int layer = 0; layer < kNetLayers; ++layer) {
        for (int i = 0; i < n; ++i) {
            affine(kNetWq + layer * D * D, nullptr, D, D, h[i], q[i]);
            affine(kNetWk + layer * D * D, nullptr, D, D, h[i], k[i]);
            affine(kNetWv + layer * D * D, nullptr, D, D, h[i], v[i]);
        }
        for (int i = 0; i < n; ++i) {
            float mixed[D] = {};
            for (int head = 0; head < kNetHeads; ++head) {
                const float* u = kNetEdge + (layer * kNetHeads + head) * 4;
                float weight[kMaxLegions], top = -1e30f, total = 0;
                for (int j = 0; j < n; ++j) {
                    float z = 0;
                    for (int c = head * dh; c < (head + 1) * dh; ++c) z += q[i][c] * k[j][c];
                    z = z * scale + u[0] * static_cast<float>(reach[i * n + j]) / 6 + u[1] * static_cast<float>(reach[j * n + i]) / 6 +
                        (i == j ? u[3] : rows[i].owner == rows[j].owner ? u[2] : 0);
                    weight[j] = z;
                    top = std::max(top, z);
                }
                for (int j = 0; j < n; ++j) total += weight[j] = std::exp(weight[j] - top);
                for (int j = 0; j < n; ++j) {
                    const float w = weight[j] / total;
                    for (int c = head * dh; c < (head + 1) * dh; ++c) mixed[c] += w * v[j][c];
                }
            }
            float o[D], wide[kNetFeed], back[D];
            affine(kNetWo + layer * D * D, kNetBo + layer * D, D, D, mixed, o);
            for (int c = 0; c < D; ++c) q[i][c] = h[i][c] + o[c];  // q is free again: the new h, until all are done
            affine(kNetWa + layer * kNetFeed * D, kNetBa + layer * kNetFeed, kNetFeed, D, q[i], wide);
            for (float& x : wide) x = std::max(x, 0.0f);
            affine(kNetWb + layer * D * kNetFeed, kNetBb + layer * D, D, kNetFeed, wide, back);
            for (int c = 0; c < D; ++c) q[i][c] += back[c];
        }
        for (int i = 0; i < n; ++i) std::copy(q[i], q[i] + D, h[i]);
    }

    float pooled[kMaxPlayers][D] = {}, all[D] = {};
    int legions[kMaxPlayers] = {};
    for (int i = 0; i < n; ++i) {
        for (int c = 0; c < D; ++c) pooled[rows[i].owner][c] += h[i][c], all[c] += h[i][c];
        ++legions[rows[i].owner];
    }
    const int width = 2 * D + kNetPlayerInputs;
    double total = 0, top = -1e30;
    for (int p = 0; p < kMaxPlayers; ++p) {
        out[p] = 0;
        if (!(pos.alive & (1u << p))) continue;
        float in[2 * D + kNetPlayerInputs], a[kNetHidden];
        for (int c = 0; c < D; ++c) in[c] = pooled[p][c], in[D + c] = all[c] - pooled[p][c];
        float* g = in + 2 * D;
        g[0] = static_cast<float>(pos.score[p]) / 100;
        g[1] = static_cast<float>(legions[p]);
        g[2] = static_cast<float>((p - pos.mover + pos.players) % pos.players);  // turns until it moves
        affine(kNetW3, kNetB3, kNetHidden, width, in, a);
        double z = kNetB4;
        for (int j = 0; j < kNetHidden; ++j) z += kNetW4[j] * std::max(a[j], 0.0f);
        out[p] = z;
        top = std::max(top, z);
    }
    for (int p = 0; p < kMaxPlayers; ++p)
        if (pos.alive & (1u << p)) total += out[p] = std::exp(out[p] - top);
    for (int p = 0; p < kMaxPlayers; ++p) out[p] /= total;
}

double net_standing(const GameState& s, int me) {
    if (s.stage == Stage::Over) return s.winner == me ? 1 : 0;
    if (!s.players[me].alive) return 0;
    static thread_local NetPosition pos;
    read_position(s, pos);
    double out[kMaxPlayers];
    net_standing(pos.row, pos.legions, pos.reach, out);
    return out[me];
}

}  // namespace bh
