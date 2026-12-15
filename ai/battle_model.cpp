#include "ai/battle_model.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <vector>

namespace bh {
namespace {

constexpr int kBins = 3;  // classes per winner: keeping little, some, most

namespace shipped {
#include "ai/battle_net_generated.inc"
}
namespace refit {  // on trial (E014 F): MasterAiConfig::battle_model = 1
#include "ai/battle_net_refit.inc"
}
using namespace shipped;

constexpr int kProperties = 14;
constexpr int kSideInputs = kProperties + 3;

// What train/battle_model.py calls FEATURES: a creature by what it can do.
void properties(Creature c, double out[kProperties]) {
    const CreatureInfo& i = info(c);
    const double power = c == Creature::Titan ? 6 : i.power;
    const auto native = [&](HexTerrain t) { return (i.native & native_bit(t)) ? 1.0 : 0.0; };
    const double values[kProperties] = {
        power / 10, i.skill / 4.0, power * i.skill / 40, double(i.flies), double(i.rangestrikes), double(i.magic_missile),
        double(i.lord), double(i.demilord), native(HexTerrain::Brambles), native(HexTerrain::Drift), native(HexTerrain::Bog),
        native(HexTerrain::Sand), native(HexTerrain::Volcano), double(i.native_slope)};
    std::copy(values, values + kProperties, out);
}

// Whether the creature's native ability pays off on this land's battle map.
bool at_home(Creature c, Terrain t) {
    const CreatureInfo& i = info(c);
    const auto native = [&](HexTerrain h) { return (i.native & native_bit(h)) != 0; };
    switch (t) {
    case Terrain::Brush:
    case Terrain::Jungle: return native(HexTerrain::Brambles);
    case Terrain::Desert: return native(HexTerrain::Sand);
    case Terrain::Hills: return i.native_slope;
    case Terrain::Marsh:
    case Terrain::Swamp: return native(HexTerrain::Bog);
    case Terrain::Mountains: return i.native_slope || native(HexTerrain::Volcano);
    case Terrain::Tundra: return native(HexTerrain::Drift);
    default: return false;
    }
}

void project(const std::vector<Creature>& legion, int score, Terrain terrain, double out[kSideInputs]) {
    std::fill(out, out + kSideInputs, 0.0);
    for (Creature c : legion) {
        double p[kProperties];
        properties(c, p);
        for (int k = 0; k < kProperties; ++k) out[k] += p[k];
        out[kProperties] += 1;                                           // height
        if (c == Creature::Titan) out[kProperties + 1] += score / 100.0 * 0.4;  // the Titan's extra power
        if (at_home(c, terrain)) out[kProperties + 2] += p[2];           // points native to this land
    }
}

double legion_points(const std::vector<Creature>& legion, int score) {
    double total = 0;
    for (Creature c : legion) total += (c == Creature::Titan ? titan_power(score) : info(c).power) * info(c).skill;
    return total;
}

// The network's inputs: both legions projected, the land, the entry side,
// summon and reinforcements, then each side's creature counts.
static_assert(kOutcomeClasses == 2 * kBins + 2);
static_assert(kBnetInputs == 2 * kSideInputs + kTerrainCount + 3 + 2 + 2 * kCreatureCount, "retrain: train/battle_net.py");
static_assert(kBnetLayers == 2, "network_distribution runs two hidden layers");
static_assert(refit::kBnetInputs == kBnetInputs && refit::kBnetHidden == kBnetHidden && refit::kBnetLayers == kBnetLayers);

struct Net {
    int hidden;
    const float *w1, *b1, *w2, *b2, *out, *out_bias;
    const double* share;
};
constexpr Net kNets[] = {{kBnetHidden, kBnetW1, kBnetB1, kBnetW2, kBnetB2, kBnetOut, kBnetOutBias, kBnetShare},
                         {refit::kBnetHidden, refit::kBnetW1, refit::kBnetB1, refit::kBnetW2, refit::kBnetB2, refit::kBnetOut, refit::kBnetOutBias, refit::kBnetShare}};

struct TransposedNet {
    std::vector<float> w1, w2, out;
};

TransposedNet transpose(const Net& net) {
    const int h = net.hidden;
    TransposedNet t{std::vector<float>(static_cast<std::size_t>(kBnetInputs * h)), std::vector<float>(static_cast<std::size_t>(h * h)),
                    std::vector<float>(static_cast<std::size_t>(h * kOutcomeClasses))};
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < kBnetInputs; ++i) t.w1[static_cast<std::size_t>(i * h + j)] = net.w1[j * kBnetInputs + i];
        for (int i = 0; i < h; ++i) t.w2[static_cast<std::size_t>(i * h + j)] = net.w2[j * h + i];
    }
    for (int c = 0; c < kOutcomeClasses; ++c)
        for (int i = 0; i < h; ++i) t.out[static_cast<std::size_t>(i * kOutcomeClasses + c)] = net.out[c * h + i];
    return t;
}

void network_distribution(const BattleSetup& setup, double probability[kOutcomeClasses], const Net& net) {
    float x[kBnetInputs] = {};
    double za[kSideInputs], zd[kSideInputs];
    project(setup.attacker, setup.attacker_score, setup.terrain, za);
    project(setup.defender, setup.defender_score, setup.terrain, zd);
    int at = 0;
    for (int i = 0; i < kSideInputs; ++i) x[at++] = static_cast<float>(za[i]);
    for (int i = 0; i < kSideInputs; ++i) x[at++] = static_cast<float>(zd[i]);
    x[at + static_cast<int>(setup.terrain)] = 1;
    at += kTerrainCount;
    x[at + static_cast<int>(setup.attacker_side) / 2] = 1;
    at += 3;
    x[at++] = setup.summon_angel || setup.summon_archangel;
    x[at++] = static_cast<float>(std::popcount(setup.reinforcements));
    for (Creature c : setup.attacker) x[at + static_cast<int>(c)] += 1;
    at += kCreatureCount;
    for (Creature c : setup.defender) x[at + static_cast<int>(c)] += 1;
    // Weights transposed once, input-major, so each layer is a run of
    // vector additions - and the inputs that are zero (most of the land,
    // side and creature-count ones) are skipped.
    static const TransposedNet both[] = {transpose(kNets[0]), transpose(kNets[1])};
    const TransposedNet& t = both[&net - kNets];
    const int hidden = net.hidden;
    static_assert(kBnetHidden <= 256);
    alignas(32) float h1[256], h2[256];
    std::copy(net.b1, net.b1 + hidden, h1);
    for (int i = 0; i < kBnetInputs; ++i) {
        if (x[i] == 0) continue;
        const float xi = x[i];
        const float* w = t.w1.data() + i * hidden;
        for (int j = 0; j < hidden; ++j) h1[j] += w[j] * xi;
    }
    std::copy(net.b2, net.b2 + hidden, h2);
    for (int i = 0; i < hidden; ++i) {
        const float xi = std::max(h1[i], 0.0f);
        if (xi == 0) continue;
        const float* w = t.w2.data() + i * hidden;
        for (int j = 0; j < hidden; ++j) h2[j] += w[j] * xi;
    }
    float logit[kOutcomeClasses];
    std::copy(net.out_bias, net.out_bias + kOutcomeClasses, logit);
    for (int i = 0; i < hidden; ++i) {
        const float xi = std::max(h2[i], 0.0f);
        if (xi == 0) continue;
        const float* w = t.out.data() + i * kOutcomeClasses;
        for (int c = 0; c < kOutcomeClasses; ++c) logit[c] += w[c] * xi;
    }
    double top = -1e300;
    for (int c = 0; c < kOutcomeClasses; ++c) top = std::max(top, probability[c] = logit[c]);
    double sum = 0;
    for (int c = 0; c < kOutcomeClasses; ++c) sum += probability[c] = std::exp(probability[c] - top);
    for (int c = 0; c < kOutcomeClasses; ++c) probability[c] /= sum;
}

}  // namespace

void battle_outcome_distribution(const BattleSetup& setup, double probability[kOutcomeClasses], int model) {
    network_distribution(setup, probability, kNets[model]);
}

double outcome_share(int outcome_class, int model) { return kNets[model].share[outcome_class]; }

BattleEstimate model_estimate(const BattleSetup& setup, int model) {
    double p[kOutcomeClasses];
    battle_outcome_distribution(setup, p, model);
    const double a_value = legion_points(setup.attacker, setup.attacker_score);
    const double d_value = legion_points(setup.defender, setup.defender_score);
    const auto has_titan = [](const std::vector<Creature>& l) { return std::find(l.begin(), l.end(), Creature::Titan) != l.end(); };
    BattleEstimate e;
    for (int k = 0; k < kBins; ++k) {
        e.attacker_wins += p[k];
        e.defender_wins += p[kBins + k];
        e.attacker_left += p[k] * outcome_share(k, model) * a_value;
        e.defender_left += p[kBins + k] * outcome_share(kBins + k, model) * d_value;
    }
    e.attacker_points = e.attacker_wins * d_value;
    e.defender_points = e.defender_wins * a_value;
    e.attacker_titan_dies = has_titan(setup.attacker) ? 1 - e.attacker_wins : 0;
    e.defender_titan_dies = has_titan(setup.defender) ? e.attacker_wins + p[2 * kBins] : 0;
    return e;
}

}  // namespace bh
