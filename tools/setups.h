// Battle setups as game_sim --record-battles writes them, for battle_gen
// --setups and battle_lab --setups.
#pragma once

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "engine/battle.h"
#include "engine/names.h"

namespace bh {

inline std::vector<Creature> legion_of(const std::string& text) {
    std::vector<Creature> out;
    std::stringstream names(text);
    for (std::string name; names >> name;)
        if (name != "-") out.push_back(static_cast<Creature>(find_creature(name)));
    return out;
}

// One setup as load_setups reads it, newline included.
inline std::string setup_row(const BattleSetup& b) {
    const auto list = [](const std::vector<Creature>& l) {
        std::string text;
        for (Creature c : l) text += (text.empty() ? "" : " ") + std::string(info(c).name);
        return text.empty() ? std::string("-") : text;
    };
    std::vector<Creature> reinforce;
    for (int c = 0; c < kCreatureCount; ++c)
        if (b.reinforcements & (1u << c)) reinforce.push_back(static_cast<Creature>(c));
    return std::string(kTerrainName[static_cast<std::size_t>(b.terrain)]) + '\t' + std::to_string(static_cast<int>(b.attacker_side)) + '\t' + std::to_string(b.attacker_score) +
           '\t' + std::to_string(b.defender_score) + '\t' + (b.summon_archangel ? "2" : b.summon_angel ? "1" : "0") + '\t' + list(reinforce) + '\t' + list(b.attacker) + '\t' +
           list(b.defender) + '\n';
}

// Setups written by game_sim --record-battles: terrain, entry side, the two
// scores, summon (0, 1 an Angel, 2 an Archangel), reinforcements, attacker,
// defender - tab separated, creature names space separated, "-" for none.
inline std::vector<BattleSetup> load_setups(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        std::fprintf(stderr, "cannot read %s\n", path.c_str());
        std::exit(2);
    }
    std::vector<BattleSetup> out;
    for (std::string line; std::getline(in, line);) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f;
        std::stringstream row(line);
        for (std::string field; std::getline(row, field, '\t');) f.push_back(field);
        if (f.size() != 8) continue;
        BattleSetup setup;
        setup.terrain = static_cast<Terrain>(find_terrain(f[0]));
        setup.attacker_side = static_cast<EntrySide>(std::atoi(f[1].c_str()));
        setup.attacker_score = std::atoi(f[2].c_str());
        setup.defender_score = std::atoi(f[3].c_str());
        setup.summon_angel = f[4] == "1";
        setup.summon_archangel = f[4] == "2";
        for (Creature c : legion_of(f[5])) setup.reinforcements |= creature_bit(c);
        setup.attacker = legion_of(f[6]);
        setup.defender = legion_of(f[7]);
        out.push_back(setup);
    }
    return out;
}

}  // namespace bh
