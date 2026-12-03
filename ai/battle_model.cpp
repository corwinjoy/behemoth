#include "ai/battle_model.h"

#include <algorithm>
#include <bit>
#include <cmath>

namespace bh {
namespace {

#include "ai/battle_model_generated.inc"
#include "ai/battle_net_generated.inc"

static_assert(kModelClasses == kOutcomeClasses);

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
static_assert(kBnetInputs == 2 * kSideInputs + kTerrainCount + 3 + 2 + 2 * kCreatureCount, "retrain: train/battle_net.py");
static_assert(kBnetLayers == 2, "network_distribution runs two hidden layers");

void network_distribution(const BattleSetup& setup, double probability[kOutcomeClasses]) {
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
    float h1[kBnetHidden], h2[kBnetHidden];
    for (int j = 0; j < kBnetHidden; ++j) {
        float z = kBnetB1[j];
        for (int i = 0; i < kBnetInputs; ++i) z += kBnetW1[j * kBnetInputs + i] * x[i];
        h1[j] = std::max(z, 0.0f);
    }
    for (int j = 0; j < kBnetHidden; ++j) {
        float z = kBnetB2[j];
        for (int i = 0; i < kBnetHidden; ++i) z += kBnetW2[j * kBnetHidden + i] * h1[i];
        h2[j] = std::max(z, 0.0f);
    }
    double top = -1e300;
    for (int c = 0; c < kOutcomeClasses; ++c) {
        float z = kBnetOutBias[c];
        for (int i = 0; i < kBnetHidden; ++i) z += kBnetOut[c * kBnetHidden + i] * h2[i];
        probability[c] = z;
        top = std::max(top, probability[c]);
    }
    double sum = 0;
    for (int c = 0; c < kOutcomeClasses; ++c) sum += probability[c] = std::exp(probability[c] - top);
    for (int c = 0; c < kOutcomeClasses; ++c) probability[c] /= sum;
}

}  // namespace

void battle_outcome_distribution(const BattleSetup& setup, double probability[kOutcomeClasses], BattleModel model) {
    if (model == BattleModel::Network) return network_distribution(setup, probability);
    double x[kModelInputs] = {};
    double* za = x;
    double* zd = x + kSideInputs;
    project(setup.attacker, setup.attacker_score, setup.terrain, za);
    project(setup.defender, setup.defender_score, setup.terrain, zd);
    int at = 2 * kSideInputs;
    x[at + static_cast<int>(setup.terrain)] = 1;
    at += kTerrainCount;
    x[at + static_cast<int>(setup.attacker_side) / 2] = 1;
    at += 3;
    x[at++] = setup.summon_angel || setup.summon_archangel;
    x[at++] = std::popcount(setup.reinforcements);
    for (int i = 0; i < kSideInputs; ++i)
        for (int j = 0; j < kSideInputs; ++j) x[at++] = za[i] * zd[j];
    const double tower = setup.terrain == Terrain::Tower;
    for (int i = 0; i < kSideInputs; ++i) x[at++] = za[i] * tower;
    for (int i = 0; i < kSideInputs; ++i) x[at++] = zd[i] * tower;

    double top = -1e300;
    for (int c = 0; c < kModelClasses; ++c) {
        double logit = kModelBias[c];
        for (int k = 0; k < kModelInputs; ++k) logit += kModelWeights[c * kModelInputs + k] * x[k];
        probability[c] = logit;
        top = std::max(top, logit);
    }
    double sum = 0;
    for (int c = 0; c < kModelClasses; ++c) sum += probability[c] = std::exp(probability[c] - top);
    for (int c = 0; c < kModelClasses; ++c) probability[c] /= sum;
}

double outcome_share(int outcome_class, BattleModel model) {
    return model == BattleModel::Network ? kBnetShare[outcome_class] : kModelShare[outcome_class];
}

BattleEstimate model_estimate(const BattleSetup& setup, BattleModel model) {
    double p[kOutcomeClasses];
    battle_outcome_distribution(setup, p, model);
    const double a_value = legion_points(setup.attacker, setup.attacker_score);
    const double d_value = legion_points(setup.defender, setup.defender_score);
    const auto has_titan = [](const std::vector<Creature>& l) { return std::find(l.begin(), l.end(), Creature::Titan) != l.end(); };
    BattleEstimate e;
    for (int k = 0; k < kModelBins; ++k) {
        e.attacker_wins += p[k];
        e.defender_wins += p[kModelBins + k];
        e.attacker_left += p[k] * outcome_share(k, model) * a_value;
        e.defender_left += p[kModelBins + k] * outcome_share(kModelBins + k, model) * d_value;
    }
    e.attacker_points = e.attacker_wins * d_value;
    e.defender_points = e.defender_wins * a_value;
    e.attacker_titan_dies = has_titan(setup.attacker) ? 1 - e.attacker_wins : 0;
    e.defender_titan_dies = has_titan(setup.defender) ? e.attacker_wins + p[2 * kModelBins] : 0;
    return e;
}

}  // namespace bh
