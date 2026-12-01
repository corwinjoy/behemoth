#include "ai/battle_model.h"

#include <algorithm>
#include <bit>
#include <cmath>

namespace bh {
namespace {

#include "ai/battle_model_generated.inc"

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

}  // namespace

void battle_outcome_distribution(const BattleSetup& setup, double probability[kOutcomeClasses]) {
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

double outcome_share(int outcome_class) { return kModelShare[outcome_class]; }

BattleEstimate model_estimate(const BattleSetup& setup) {
    double p[kOutcomeClasses];
    battle_outcome_distribution(setup, p);
    const double a_value = legion_points(setup.attacker, setup.attacker_score);
    const double d_value = legion_points(setup.defender, setup.defender_score);
    const auto has_titan = [](const std::vector<Creature>& l) { return std::find(l.begin(), l.end(), Creature::Titan) != l.end(); };
    BattleEstimate e;
    for (int k = 0; k < kModelBins; ++k) {
        e.attacker_wins += p[k];
        e.defender_wins += p[kModelBins + k];
        e.attacker_left += p[k] * kModelShare[k] * a_value;
        e.defender_left += p[kModelBins + k] * kModelShare[kModelBins + k] * d_value;
    }
    e.attacker_points = e.attacker_wins * d_value;
    e.defender_points = e.defender_wins * a_value;
    e.attacker_titan_dies = has_titan(setup.attacker) ? 1 - e.attacker_wins : 0;
    e.defender_titan_dies = has_titan(setup.defender) ? e.attacker_wins + p[2 * kModelBins] : 0;
    return e;
}

}  // namespace bh
