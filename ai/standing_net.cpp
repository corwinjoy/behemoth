#include "ai/standing_net.h"

#include <algorithm>
#include <cmath>

namespace bh {
namespace {

#include "ai/standing_net_generated.inc"

constexpr int kRowInputs = 2 * kCreatureCount + kTerrainCount + 2;
static_assert(kRowInputs == kNetLegionInputs, "retrain: train/standing_net.py and LegionRow disagree");

}  // namespace

LegionRow legion_row(const GameState& s, const Legion& l) {
    LegionRow r{};
    r.owner = static_cast<std::uint8_t>(l.owner);
    r.terrain = static_cast<std::uint8_t>(kLands[l.land].terrain);
    if (l.count(Creature::Titan)) r.titan_power = static_cast<std::uint8_t>(titan_power_of(s, l.owner));
    const std::uint32_t options = l.height() < kMaxLegion ? muster_options(l.creatures, kLands[l.land].terrain, s.stock) : 0;
    for (int c = 0; c < kCreatureCount; ++c) {
        r.counts[c] = l.creatures[static_cast<std::size_t>(c)];
        r.musters[c] = (options >> c) & 1;
    }
    return r;
}

PositionRow position_row(const GameState& s) {
    PositionRow p{};
    p.turn = s.turn;
    p.players = s.player_count;
    p.mover = static_cast<std::uint8_t>(s.mover);
    for (int i = 0; i < s.player_count; ++i) {
        if (s.players[i].alive) p.alive = static_cast<std::uint8_t>(p.alive | (1u << i));
        p.score[i] = static_cast<std::uint16_t>(std::min(s.players[i].score, 65535));
    }
    return p;
}

void net_standing(const PositionRow& pos, const LegionRow* rows, double out[kMaxPlayers]) {
    float pooled[kMaxPlayers][kNetEmbed] = {}, all[kNetEmbed] = {};
    int legions[kMaxPlayers] = {};
    for (int i = 0; i < pos.legions; ++i) {
        const LegionRow& r = rows[i];
        // First layer: the inputs are mostly zero, so add up the columns of those that are not.
        float h[kNetHidden];
        std::copy(std::begin(kNetB1), std::end(kNetB1), h);
        int height = 0;
        const auto add = [&](int input, float x) {
            if (x == 0) return;
            const float* w = kNetW1 + input * kNetHidden;
            for (int j = 0; j < kNetHidden; ++j) h[j] += w[j] * x;
        };
        for (int c = 0; c < kCreatureCount; ++c) {
            add(c, r.counts[c]);
            add(kCreatureCount + c, r.musters[c]);
            height += r.counts[c];
        }
        add(2 * kCreatureCount + r.terrain, 1);
        add(2 * kCreatureCount + kTerrainCount, r.titan_power);
        add(2 * kCreatureCount + kTerrainCount + 1, static_cast<float>(height));
        for (float& x : h) x = std::max(x, 0.0f);
        for (int k = 0; k < kNetEmbed; ++k) {
            float e = kNetB2[k];
            const float* w = kNetW2 + k * kNetHidden;
            for (int j = 0; j < kNetHidden; ++j) e += w[j] * h[j];
            e = std::max(e, 0.0f);
            pooled[r.owner][k] += e;
            all[k] += e;
        }
        ++legions[r.owner];
    }

    const int width = 2 * kNetEmbed + kNetPlayerInputs;
    double total = 0, top = -1e30;
    for (int p = 0; p < kMaxPlayers; ++p) {
        out[p] = 0;
        if (!(pos.alive & (1u << p))) continue;
        float in[2 * kNetEmbed + kNetPlayerInputs];
        for (int k = 0; k < kNetEmbed; ++k) in[k] = pooled[p][k], in[kNetEmbed + k] = all[k] - pooled[p][k];
        float* g = in + 2 * kNetEmbed;
        g[0] = static_cast<float>(pos.score[p]) / 100;
        g[1] = static_cast<float>(legions[p]);
        g[2] = static_cast<float>((p - pos.mover + pos.players) % pos.players);  // turns until it moves
        double z = kNetB4;
        for (int j = 0; j < kNetHidden; ++j) {
            float a = kNetB3[j];
            const float* w = kNetW3 + j * width;
            for (int k = 0; k < width; ++k) a += w[k] * in[k];
            z += kNetW4[j] * std::max(a, 0.0f);
        }
        out[p] = z;
        top = std::max(top, z);
    }
    // A network trained on worth three rounds on gives that worth (in
    // hundreds); standing is then a share of it, sharpened as fitted.
    if (kNetLogScale > 0) {
        top = -1e30;
        for (int p = 0; p < kMaxPlayers; ++p)
            if (pos.alive & (1u << p)) top = std::max(top, out[p] = kNetLogScale * std::log(std::max(out[p], 0.05)));
    }
    for (int p = 0; p < kMaxPlayers; ++p)
        if (pos.alive & (1u << p)) total += out[p] = std::exp(out[p] - top);
    for (int p = 0; p < kMaxPlayers; ++p) out[p] /= total;
}

double net_standing(const GameState& s, int me) {
    if (s.stage == Stage::Over) return s.winner == me ? 1 : 0;
    if (!s.players[me].alive) return 0;
    PositionRow pos = position_row(s);
    LegionRow rows[kMaxLegions];
    for (const Legion& l : s.legions)
        if (l.owner >= 0) rows[pos.legions++] = legion_row(s, l);
    double out[kMaxPlayers];
    net_standing(pos, rows, out);
    return out[me];
}

}  // namespace bh
