#include "ai/standing_net.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <stdexcept>
#include <vector>

namespace bh {
namespace {

#include "ai/standing_net_generated.inc"

// A legion's inputs; a network may also read the caretaker's stacks, each as the share of it left, after them.
constexpr int kNetBaseInputs = 2 * kCreatureCount + kTerrainCount + 2;
static_assert(kNetLegionInputs == kNetBaseInputs || kNetLegionInputs == kNetBaseInputs + kCreatureCount,
              "retrain: train/standing_net.py and LegionRow disagree");
constexpr int D = kNetWidth;
static_assert(kNetWidth % 16 == 0 && kNetHidden % 16 == 0 && kNetFeed % 16 == 0, "affine_t works in blocks of 16 answers");

// out[r] = bias[r] + sum over c of w[r * cols + c] * in[c], with w given
// transposed (wt[c * rows + r]): each input adds its column to all the
// outputs at once, which the compiler turns into vector instructions;
// inputs that are zero (after a ReLU, often) are skipped.
// Answers r0 .. r0 + R, kept in registers while every input adds its share.
template <int R>
void affine_block(const float* wt, const float* bias, int rows, int cols, const float* in, float* out, int r0) {
    float acc[R];
    for (int r = 0; r < R; ++r) acc[r] = bias ? bias[r0 + r] : 0.0f;
    for (int c = 0; c < cols; ++c) {
        const float x = in[c];
        if (x == 0) continue;
        const float* col = wt + c * rows + r0;
        for (int r = 0; r < R; ++r) acc[r] += col[r] * x;
    }
    std::copy(acc, acc + R, out + r0);
}

// rows: a multiple of 16.
void affine_t(const float* wt, const float* bias, int rows, int cols, const float* in, float* out) {
    int r0 = 0;
    for (; r0 + 48 <= rows; r0 += 48) affine_block<48>(wt, bias, rows, cols, in, out, r0);
    for (; r0 < rows; r0 += 16) affine_block<16>(wt, bias, rows, cols, in, out, r0);
}

}  // namespace

// The tables in the order train/standing_net.py --save writes them, and the
// matrices that are run transposed.
struct NetWeights {
    int layers = kNetLayers;
    int inputs = kNetLegionInputs;  // kNetBaseInputs, or with the stacks
    const float *w1 = kNetW1, *b1 = kNetB1, *w2 = kNetW2, *b2 = kNetB2, *wq = kNetWq, *wk = kNetWk, *wv = kNetWv,
                *wo = kNetWo, *bo = kNetBo, *edge = kNetEdge, *wa = kNetWa, *ba = kNetBa, *wb = kNetWb, *bb = kNetBb,
                *w3 = kNetW3, *b3 = kNetB3, *w4 = kNetW4;
    float b4 = kNetB4;
    std::vector<float> owned;
    std::vector<float> t2, tq, tk, tv, to, ta, tb, t3;  // transposed, per layer one after another

    void transpose() {
        const auto t = [](const float* w, int rows, int cols, int count, std::vector<float>& out) {
            out.resize(static_cast<std::size_t>(rows * cols * count));
            for (int m = 0; m < count; ++m)
                for (int r = 0; r < rows; ++r)
                    for (int c = 0; c < cols; ++c)
                        out[static_cast<std::size_t>(m * rows * cols + c * rows + r)] = w[m * rows * cols + r * cols + c];
        };
        t(w2, D, kNetHidden, 1, t2);
        t(wq, D, D, layers, tq), t(wk, D, D, layers, tk), t(wv, D, D, layers, tv), t(wo, D, D, layers, to);
        t(wa, kNetFeed, D, layers, ta), t(wb, D, kNetFeed, layers, tb);
        t(w3, kNetHidden, 2 * D + kNetPlayerInputs, 1, t3);
    }
};

namespace {
const NetWeights kBuiltIn = [] {
    NetWeights w;
    w.transpose();
    return w;
}();
}

const NetWeights* load_net_weights(const std::string& path) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) throw std::runtime_error("cannot open " + path);
    std::int32_t head[8];
    const bool ok = std::fread(head, sizeof head, 1, f) == 1 && head[0] == 0x4e455431 &&
                    (head[2] == kNetBaseInputs || head[2] == kNetBaseInputs + kCreatureCount) &&
                    head[3] == kNetHidden && head[4] == D && head[5] == kNetHeads && head[6] == kNetFeed && head[7] == kNetPlayerInputs;
    static std::deque<NetWeights> kept;  // for the life of the program; a deque never moves its elements
    NetWeights* w = &kept.emplace_back();
    w->layers = head[1];
    w->inputs = head[2];
    const std::size_t L = static_cast<std::size_t>(w->layers), sizes[] = {
        static_cast<std::size_t>(w->inputs) * kNetHidden, kNetHidden, std::size_t{D} * kNetHidden, D,
        L * D * D, L * D * D, L * D * D, L * D * D, L * D, L * kNetHeads * 4, L * kNetFeed * D, L * kNetFeed,
        L * D * kNetFeed, L * D, std::size_t{kNetHidden} * (2 * D + kNetPlayerInputs), kNetHidden, kNetHidden, 1};
    std::size_t total = 0;
    for (std::size_t n : sizes) total += n;
    w->owned.resize(total);
    const bool read = ok && std::fread(w->owned.data(), sizeof(float), total, f) == total && std::fgetc(f) == EOF;
    std::fclose(f);
    if (!read) throw std::runtime_error(path + " is not a set of weights for this network");
    const float* at = w->owned.data();
    const float** to[] = {&w->w1, &w->b1, &w->w2, &w->b2, &w->wq, &w->wk, &w->wv, &w->wo, &w->bo, &w->edge,
                          &w->wa, &w->ba, &w->wb, &w->bb, &w->w3, &w->b3, &w->w4};
    for (std::size_t i = 0; i < 17; ++i) *to[i] = at, at += sizes[i];
    w->b4 = *at;
    w->transpose();
    return w;
}

void read_position(const GameState& s, NetPosition& out) {
    PositionRow& p = out.row;
    p = {};
    p.turn = s.turn;
    for (int c = 0; c < kCreatureCount; ++c) out.stock[c] = s.stock[static_cast<std::size_t>(c)];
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

void net_standing(const PositionRow& pos, const LegionRow* rows, const std::uint8_t* reach, double out[kMaxPlayers],
                  const NetWeights* weights, const std::uint8_t* stock) {
    const NetWeights& W = weights ? *weights : kBuiltIn;
    const int n = pos.legions;
    static thread_local float h[kMaxLegions][D], q[kMaxLegions][D], k[kMaxLegions][D], v[kMaxLegions][D];

    // Each legion on its own. The inputs are mostly zero, so the first layer
    // adds up the columns of those that are not.
    for (int i = 0; i < n; ++i) {
        const LegionRow& r = rows[i];
        float a[kNetHidden];
        std::copy(W.b1, W.b1 + kNetHidden, a);
        int height = 0;
        const auto add = [&](int input, float x) {
            if (x == 0) return;
            const float* w = W.w1 + input * kNetHidden;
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
        if (W.inputs > kNetBaseInputs)
            for (int c = 0; c < kCreatureCount; ++c) add(kNetBaseInputs + c, stock ? static_cast<float>(stock[c]) / static_cast<float>(kCreatures[static_cast<std::size_t>(c)].count) : 1.0f);
        for (float& x : a) x = std::max(x, 0.0f);
        affine_t(W.t2.data(), W.b2, D, kNetHidden, a, h[i]);
        for (float& x : h[i]) x = std::max(x, 0.0f);
    }

    // The legions look at one another.
    const int dh = D / kNetHeads;
    const float scale = 1 / std::sqrt(static_cast<float>(dh));
    for (int layer = 0; layer < W.layers; ++layer) {
        for (int i = 0; i < n; ++i) {
            affine_t(W.tq.data() + layer * D * D, nullptr, D, D, h[i], q[i]);
            affine_t(W.tk.data() + layer * D * D, nullptr, D, D, h[i], k[i]);
            affine_t(W.tv.data() + layer * D * D, nullptr, D, D, h[i], v[i]);
        }
        for (int i = 0; i < n; ++i) {
            float mixed[D] = {};
            for (int head = 0; head < kNetHeads; ++head) {
                const float* u = W.edge + (layer * kNetHeads + head) * 4;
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
            affine_t(W.to.data() + layer * D * D, W.bo + layer * D, D, D, mixed, o);
            for (int c = 0; c < D; ++c) q[i][c] = h[i][c] + o[c];  // q is free again: the new h, until all are done
            affine_t(W.ta.data() + layer * kNetFeed * D, W.ba + layer * kNetFeed, kNetFeed, D, q[i], wide);
            for (float& x : wide) x = std::max(x, 0.0f);
            affine_t(W.tb.data() + layer * D * kNetFeed, W.bb + layer * D, D, kNetFeed, wide, back);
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
        affine_t(W.t3.data(), W.b3, kNetHidden, width, in, a);
        double z = W.b4;
        for (int j = 0; j < kNetHidden; ++j) z += W.w4[j] * std::max(a[j], 0.0f);
        out[p] = z;
        top = std::max(top, z);
    }
    for (int p = 0; p < kMaxPlayers; ++p)
        if (pos.alive & (1u << p)) total += out[p] = std::exp(out[p] - top);
    for (int p = 0; p < kMaxPlayers; ++p) out[p] /= total;
}

double net_standing(const GameState& s, int me, const NetWeights* weights) {
    if (s.stage == Stage::Over) return s.winner == me ? 1 : 0;
    if (!s.players[me].alive) return 0;
    static thread_local NetPosition pos;
    read_position(s, pos);
    double out[kMaxPlayers];
    net_standing(pos.row, pos.legions, pos.reach, out, weights, pos.stock);
    return out[me];
}

}  // namespace bh
