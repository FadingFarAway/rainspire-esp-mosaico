#pragma once
#include "quest.h"

namespace rain {

constexpr int Materials = 3, Slots = 3, Gear = 6, Recipes = 8, Jobs = 2;
struct Workshop {
    int mat[Materials];   // 线轴、齿片、星砂
    int kills, finds;     // all victories and all map pickups, including pre-quest
    int jobs[Jobs];       // 0 available, 1 accepted, 2 rewarded
    int made;             // bit mask for gear recipes 0..5
    int worn[Slots];      // sword, scarf, brooch: 0 empty, 1 or 2 equipped
    int stock[2];         // recipe 6, 7
    int lastStep;
};

struct Recipe {
    const char* name;
    int cost[Materials];
    int atk, def, hp;
};
struct Job {
    const char* name;
    int goal;
    int reward[Materials];
};

const char* material(int id);           // 0..2
const Recipe& recipe(int id);           // 0..7, 2 IDs per slot, then consumables
const Job& commission(int npc);         // 0 钟匠(击败5名), 1 渡船商人(拾取8件)
int progress(const Workshop& w, int npc);
bool owned(const Workshop& w, int id);
bool equipped(const Workshop& w, int id);
bool canCraft(const Workshop& w, int id);

// Both fresh runs and migration of pre-workshop saves. Never mutates State.
Workshop init(const State& s);
void record(Workshop& w, const State& before, Event e, const State& after);
bool valid(const Workshop& w, const State& s);

// False means no change. Caller controls menus, NPC interaction and undo.
bool job(Workshop& w, int npc);            // first accept, then claim if complete
bool craft(Workshop& w, int id);           // no auto-equip, no prerequisites
bool wear(Workshop& w, State& s, int id);  // 0..5, repeat current to unequip
bool use(Workshop& w, State& s, int id);   // 6..7, single charge

} // namespace rain
