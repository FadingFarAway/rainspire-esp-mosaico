#include "workshop.h"

namespace rain {
namespace {

constexpr Recipe recipes[Recipes] = {
    //                         thread, cogs, dust    atk def hp
    {"霁雨剑",                    {1,2,0},           1, 0,  0},
    {"星轨剑",                    {8,12,4},          2, 0,  0},
    {"苔风披肩",                  {2,1,0},           0, 1,  0},
    {"星斗披肩",                  {12,8,4},          0, 2,  0},
    {"蓝宝石金扣",                {6,8,3},           1, 0,  0},
    {"金星胸针",                  {8,12,4},          1, 1,  0},
    {"麦芽糖",                    {5,2,0},           0, 0, 18},
    {"星露瓶",                    {6,5,1},           0, 0, 45},
};
constexpr Job jobs[Jobs] = {
    {"补好摆锤", 5, {0,5,1}},
    {"沿途拾遗", 8, {5,0,1}},
};

int wearing(const Workshop& w, int slot) {
    return w.worn[slot] ? 2*slot+w.worn[slot]-1 : -1;
}

// This is shared by live steps and import of a pre-workshop save. Both
// milestones are based on cumulative counts, independent of NPC visits.
void award(Workshop& w, char c) {
    if (isEnemy(c)) {
        ++w.mat[1];
        if (++w.kills % 6 == 0) ++w.mat[2];
    } else if (c != 'Y' && c != 'B' && c != 'R') {
        ++w.mat[0];
        if (++w.finds % 9 == 0) ++w.mat[2];
    }
}

} // namespace

const char* material(int id) {
    static constexpr const char* names[Materials] = {"线轴","齿片","星砂"};
    return id >= 0 && id < Materials ? names[id] : "";
}

const Recipe& recipe(int id) {
    static constexpr Recipe empty{"",{},0,0,0};
    return id >= 0 && id < Recipes ? recipes[id] : empty;
}

const Job& commission(int npc) {
    static constexpr Job empty{"",0,{}};
    return npc >= 0 && npc < Jobs ? jobs[npc] : empty;
}

int progress(const Workshop& w, int npc) {
    return npc == 0 ? w.kills : npc == 1 ? w.finds : 0;
}

bool owned(const Workshop& w, int id) {
    if (id < 0 || id >= Recipes) return false;
    return id < Gear ? (w.made & (1 << id)) != 0 : w.stock[id-Gear] > 0;
}

bool equipped(const Workshop& w, int id) {
    return id >= 0 && id < Gear && wearing(w,id/2) == id;
}

bool canCraft(const Workshop& w, int id) {
    if (id < 0 || id >= Recipes || (id < Gear && owned(w,id))) return false;
    for (int i = 0; i < Materials; ++i)
        if (w.mat[i] < recipes[id].cost[i]) return false;
    return true;
}

Workshop init(const State& s) {
    Workshop w{};
    w.mat[0] = w.mat[1] = 2;
    w.lastStep = s.steps;
    // A fresh map reveals the original tile under each cleared bit.
    State map{};
    for (map.floor = 0; map.floor < Floors && map.floor <= s.highest; ++map.floor)
        for (int y = 0; y < Size; ++y)
            if (s.cleared[map.floor][y])
                for (int x = 0; x < Size; ++x)
                    if (s.cleared[map.floor][y] & (1u << x))
                        award(w,tile(map,x,y));
    return w;
}

void record(Workshop& w, const State& before, Event e, const State& after) {
    if (e.kind != Kind::Pickup && e.kind != Kind::Battle) return;
    if (before.floor != after.floor || after.steps <= w.lastStep ||
        after.steps-1 != before.steps || tile(before,after.x,after.y) != e.tile ||
        tile(after,after.x,after.y) != '.' || e.tile == '.' ||
        isEnemy(e.tile) != (e.kind == Kind::Battle)) return;
    award(w,e.tile);
    w.lastStep = after.steps;
}

bool job(Workshop& w, int npc) {
    if (npc < 0 || npc >= Jobs) return false;
    if (w.jobs[npc] == 0) {
        w.jobs[npc] = 1;
        return true;
    }
    if (w.jobs[npc] != 1 || progress(w,npc) < jobs[npc].goal) return false;
    for (int i = 0; i < Materials; ++i) w.mat[i] += jobs[npc].reward[i];
    w.jobs[npc] = 2;
    return true;
}

bool craft(Workshop& w, int id) {
    if (!canCraft(w,id)) return false;
    for (int i = 0; i < Materials; ++i) w.mat[i] -= recipes[id].cost[i];
    if (id < Gear) w.made |= 1 << id;
    else ++w.stock[id-Gear];
    return true;
}

bool wear(Workshop& w, State& s, int id) {
    if (s.ending || id < 0 || id >= Gear || !owned(w,id)) return false;
    const int slot = id/2, old = wearing(w,slot);
    const int next = old == id ? -1 : id;
    const int atk = s.atk + recipe(next).atk - recipe(old).atk;
    const int def = s.def + recipe(next).def - recipe(old).def;
    if (atk < 1 || atk > 999 || def < 0 || def > 999) return false;
    s.atk = atk;
    s.def = def;
    w.worn[slot] = next < 0 ? 0 : 1+next%2;
    return true;
}

bool use(Workshop& w, State& s, int id) {
    if (s.ending || id < Gear || !owned(w,id) || s.hp > 9999-recipes[id].hp) return false;
    s.hp += recipes[id].hp;
    --w.stock[id-Gear];
    return true;
}

bool valid(const Workshop& w, const State& s) {
    if (!valid(s) || w.lastStep < 0 || w.lastStep > s.steps ||
        w.made < 0 || w.made >= (1 << Gear)) return false;
    Workshop earned = init(s);
    // The optional floor-two lesson can grant this bundle once. The UI
    // issues it and tracks the conversation. Import and validation never do.
    if (s.highest >= 1) {
        earned.mat[0] += 2;
        earned.mat[1] += 2;
    }
    if (earned.kills != w.kills || earned.finds != w.finds) return false;
    for (int npc = 0; npc < Jobs; ++npc) {
        if (w.jobs[npc] < 0 || w.jobs[npc] > 2) return false;
        if (w.jobs[npc] == 2) {
            if (progress(w,npc) < jobs[npc].goal) return false;
            for (int i = 0; i < Materials; ++i) earned.mat[i] += jobs[npc].reward[i];
        }
    }
    int atk = s.atk, def = s.def;
    for (int slot = 0; slot < Slots; ++slot) {
        if (w.worn[slot] < 0 || w.worn[slot] > 2) return false;
        const int id = wearing(w,slot);
        if (id != -1 && !owned(w,id)) return false;
        atk -= recipe(id).atk;
        def -= recipe(id).def;
    }
    if (atk < 1 || def < 0) return false;
    // Stock excludes used consumables. The bag can contain at most what
    // remains after crafting the gear and items still held.
    for (int id = 0; id < Recipes; ++id) {
        const int count = id < Gear ? int(owned(w,id)) : w.stock[id-Gear];
        if (count < 0 || count > Floors*Size*Size) return false;
        for (int i = 0; i < Materials; ++i) earned.mat[i] -= recipes[id].cost[i]*count;
    }
    for (int i = 0; i < Materials; ++i)
        if (w.mat[i] < 0 || w.mat[i] > earned.mat[i]) return false;
    return true;
}

} // namespace rain
