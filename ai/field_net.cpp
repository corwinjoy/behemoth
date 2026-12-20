#include "ai/field_net.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace bh {

void field_features(const BattleState& s, FieldRow& row) {
    std::memset(&row, 0, sizeof row);
    const auto F = [](double v) { return static_cast<float>(v); };
    const auto fighting = [](const Unit& u) { return u.alive && !u.slain(); };
    // Where each creature not in contact could get to, were it its turn.
    std::uint32_t reach[kMaxUnits] = {}, occupied[2] = {};
    BattleState t = s;
    for (int i = 0; i < s.unit_count; ++i) {
        const Unit& u = s.units[i];
        if (!fighting(u)) continue;
        if (u.hex >= 0) occupied[static_cast<int>(u.side)] |= 1u << u.hex;
        t.units[i].moved = false;
        reach[i] = reachable(t, i);
    }
    int count[2] = {};
    for (int i = 0; i < s.unit_count; ++i) {
        const Unit& u = s.units[i];
        if (!fighting(u)) continue;
        ++count[static_cast<int>(u.side)];
        const CreatureInfo& c = info(u.type);
        const int left = u.power - u.hits;
        float* f = row.u[i];
        f[0] = F(1);
        f[1] = F(u.side == s.active);
        f[2] = F(u.side == Side::Attacker);
        f[3] = F(u.power / 10.0);
        f[4] = F(c.skill / 4.0);
        f[5] = F(left / 10.0);
        f[6] = F(static_cast<double>(u.hits) / u.power);
        f[7] = F(c.flies);
        f[8] = F(c.rangestrikes);
        f[9] = F(u.type == Creature::Titan);
        f[19] = F(u.value() / 100.0);
        if (u.hex < 0) continue;
        f[10] = F(1);
        const std::uint32_t beside = contact_hexes(s, u.hex);
        double in = 0, out = 0;
        int foes = 0, could = 0;
        std::uint32_t holes = 0;
        for (int e = 0; e < s.unit_count; ++e) {
            const Unit& v = s.units[e];
            if (!fighting(v) || v.side == u.side) continue;
            if (v.hex >= 0 && can_melee(s, e, i)) {
                ++foes;
                in += strike_dice(s, e, i) * (7 - strike_number(s, e, i)) / 6.0;
            } else if (reach[e] & beside) {
                ++could;
                holes |= reach[e] & beside;
            }
            if (v.hex >= 0 && (can_melee(s, i, e) || can_rangestrike(s, i, e)))
                out = std::max(out, std::min<double>(strike_dice(s, i, e) * (7 - strike_number(s, i, e)) / 6.0, v.power - v.hits) / (v.power - v.hits));
        }
        f[11] = F(foes / 3.0);                                                  // striking it now
        f[12] = F(std::min(in / left, 3.0));                 // their expected hits, in lives of this creature
        f[13] = F(out);                                      // its best blow, as a share of the target's hits left
        f[14] = F(std::popcount(beside & occupied[static_cast<int>(u.side)]) / 3.0);  // friends beside it
        f[15] = F(could / 3.0);                                                 // enemies not on it that could come beside it
        f[16] = F(std::popcount(holes) / 6.0);                                  // the hexes beside it they could come to
        f[17] = F(s.map().elevation[u.hex] / 2.0);
        int depth = 9;
        for (int h : kEntryHexes[static_cast<std::size_t>(s.entry_side(u.side))])
            if (h >= 0) depth = std::min(depth, hex_range(u.hex, h) - 1);
        f[18] = F(depth / 5.0);
    }
    row.g[0] = F(s.round / 7.0);
    row.g[1] = F(s.active == Side::Attacker);
    row.g[2] = F((s.summon_angel || s.summon_archangel) && !s.summoned);
    row.g[3] = F(reinforcements_now(s) != 0 && !s.reinforced && s.round <= 4);
    row.g[4] = F(s.defender_lost_unit);
    row.g[5] = F(count[0] / 7.0);
    row.g[6] = F(count[1] / 7.0);
    row.g[7] = F(1);
    row.g[8 + static_cast<int>(s.terrain)] = F(1);
}

// Three small networks, each one hidden layer but the first, which has two:
//   phi   a creature's features and the battle's           -> its token (H)
//   rho   its token, its side's sum, the other's, battle   -> logit of being kept
//   tau   the attacker's sum, the defender's, battle       -> extra
struct FieldNet {
    int h = 0;
    std::vector<float> w;  // in the order train/field_net.py writes them
};

const FieldNet* load_field_net(const std::string& path) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    char magic[4] = {};
    int dims[3] = {};
    if (!f || std::fread(magic, 1, 4, f) != 4 || std::memcmp(magic, "BHF1", 4) != 0 || std::fread(dims, sizeof(int), 3, f) != 3 || dims[0] != kFieldUnit ||
        dims[1] != kFieldGlobal || dims[2] <= 0 || dims[2] > 512) {
        if (f) std::fclose(f);
        throw std::runtime_error(path + " is not a field network for this build");
    }
    auto* net = new FieldNet;  // lives as long as the program
    const int h = net->h = dims[2], in = kFieldUnit + kFieldGlobal;
    net->w.resize(static_cast<std::size_t>(h * in + h + h * h + h + h * (3 * h + kFieldGlobal) + h + h + 1 + h * (2 * h + kFieldGlobal) + h + h + 1));
    const bool ok = std::fread(net->w.data(), sizeof(float), net->w.size(), f) == net->w.size();
    std::fclose(f);
    if (!ok) throw std::runtime_error(path + " is cut short");
    return net;
}

namespace {
// out = relu(W x + b), W row-major [n][m]; returns the end of what it read.
const float* layer(const float* w, const float* x, int m, float* out, int n) {
    const float* b = w + n * m;
    for (int r = 0; r < n; ++r) {
        float a = b[r];
        for (int c = 0; c < m; ++c) a += w[r * m + c] * x[c];
        out[r] = std::max(a, 0.0f);
    }
    return b + n;
}
float head(const float* w, const float* x, int n) {  // w.x + b
    float a = w[n];
    for (int c = 0; c < n; ++c) a += w[c] * x[c];
    return a;
}
}  // namespace

double field_net(const FieldRow& row, float kept[kMaxUnits], const FieldNet& net) {
    const int h = net.h, in = kFieldUnit + kFieldGlobal, G = kFieldGlobal;
    std::vector<float> buf(static_cast<std::size_t>(kMaxUnits * h + 2 * h + in + 4 * h + G));
    float* token = buf.data();            // [unit][h]
    float* sum = token + kMaxUnits * h;   // attacker's, defender's
    float* x = sum + 2 * h;               // an input being assembled
    float* mid = x + 3 * h + G;           // a hidden layer
    const float* rho = nullptr;
    for (int i = 0; i < kMaxUnits; ++i) {
        if (row.u[i][0] == 0) continue;
        std::memcpy(x, row.u[i], sizeof row.u[i]);
        std::memcpy(x + kFieldUnit, row.g, sizeof row.g);
        const float* w2 = layer(net.w.data(), x, in, mid, h);
        rho = layer(w2, mid, h, token + i * h, h);
        float* side = sum + (row.u[i][2] != 0 ? 0 : h);
        for (int c = 0; c < h; ++c) side[c] += token[i * h + c];
    }
    if (!rho) rho = net.w.data() + h * in + h + h * h + h;
    const float* tau = rho + h * (3 * h + G) + h + h + 1;
    for (int i = 0; i < kMaxUnits; ++i) {
        kept[i] = 0;
        if (row.u[i][0] == 0) continue;
        const bool attacker = row.u[i][2] != 0;
        std::memcpy(x, token + i * h, sizeof(float) * static_cast<std::size_t>(h));
        std::memcpy(x + h, sum + (attacker ? 0 : h), sizeof(float) * static_cast<std::size_t>(h));
        std::memcpy(x + 2 * h, sum + (attacker ? h : 0), sizeof(float) * static_cast<std::size_t>(h));
        std::memcpy(x + 3 * h, row.g, sizeof row.g);
        kept[i] = 1 / (1 + std::exp(-head(layer(rho, x, 3 * h + G, mid, h), mid, h)));
    }
    std::memcpy(x, sum, sizeof(float) * static_cast<std::size_t>(2 * h));
    std::memcpy(x + 2 * h, row.g, sizeof row.g);
    return head(layer(tau, x, 2 * h + G, mid, h), mid, h);
}

}  // namespace bh
