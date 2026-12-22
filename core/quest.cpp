#include "quest.h"

namespace rain {
namespace {

constexpr char maps[Floors][Size][Size + 1] = {
    { // 1. Learn the two side paths before opening the first yellow gate.
        " ###]### ",
        " p1...0$ ",
        " ###Y### ",
        " y.0...d ",
        " #.#.#0# ",
        " a.0...p ",
        " #.#.#.# ",
        "  !...   ",
        "   ###   ",
    },
    { // 2. The first letter is visible just behind the landing.
        "#### ####",
        "#?p# #.]#",
        "##B# #Y##",
        "#..# #1p#",
        "#[.0...##",
        "#..#.### ",
        "#@#a.1.y#",
        "  ##0##.#",
        "   #d# $ ",
    },
    { // 3. Two footbridges around the cistern. A beetle guards a red key.
        "  #p.d#  ",
        "  #1#.#  ",
        "]Y..#1..#",
        "# #0#. #a",
        "r2..#..1.",
        "# #.#1 #.",
        "$0..1...#",
        " ##y###.#",
        "  ### #[#",
    },
    { // 4. Choose one piece of gear. A second key is on the next floor.
        "### t ###",
        "#s# R #b#",
        "#R# . #2#",
        "#1....1.#",
        "#.#.# #1#",
        "#[#y#@#p#",
        " ##.#.###",
        "  #.1.Y.]",
        "  #p#.###",
    },
    { // 5. Twin flues with a choice of guards.
        "#r# ] #P#",
        "#3##Y##3#",
        "#..1.2..#",
        "##.#.#.##",
        " $2#.#2d ",
        "##.#1#.##",
        "#y..#..p#",
        "#.#.2.#.#",
        " a#.[.#@ ",
    },
    { // 6. A folded corridor around the pendulum's mounting.
        "  #?##]# ",
        "  #B##.# ",
        "##...#8# ",
        "#P1#.#Y# ",
        "##.#[#2# ",
        "#a2###.# ",
        "##....3.#",
        " y.3##.p#",
        " ##d##@##",
    },
    { // 7. Either arc leads to the central stair.
        "##a###p##",
        "#.3..2..#",
        "#.###.#4#",
        "#2# ]Y#r#",
        "[.###.###",
        "#3..4...#",
        "#.###2#.#",
        "#y#@..#3#",
        "###$.##d#",
    },
    { // 8. The armories are on opposite sides of the mechanism.
        "###[#### ",
        "#p..2..# ",
        "#.##.#.3b",
        "#4#a3#.# ",
        "#.#.#.5$#",
        "#.#.##.# ",
        "#y#4..3# ",
        "#R#Y##R# ",
        "#s#] #t# ",
    },
    {
        "   #]#   ",
        "#p##Y##r#",
        "#.5...6.#",
        "#.# # #.#",
        "#4..!..4#",
        "#.# . #.#",
        "#...3...#",
        "a.5#.#5.d",
        " #y#[#@# ",
    },
    {
        "#?B..#@##",
        "####4#.p#",
        " #5..5..#",
        " #.#.#6##",
        " #[#y#..#",
        " ###.#.5#",
        " P6.4#..#",
        " #5###Y##",
        " #$# #]# ",
    },
    {
        "##.7b####",
        "#..###py#",
        "#5#d##6.#",
        "#..5...4#",
        "##6##.###",
        "#..#...#[",
        "#.#.#5...",
        "#a.6..#..",
        " ####Y]##",
    },
    {
        "   #*#   ",
        "   #.#   ",
        " ###9### ",
        " #p...P# ",
        " #.#6#.# ",
        " #7#.#7# ",
        " #.5.5.# ",
        " #a...d# ",
        "  !.[.@  ",
    },
};

constexpr bool checkRows() {
    for (const auto& floor : maps)
        for (const auto& row : floor)
            if (!row[Size - 1]) return false;
    return true;
}
static_assert(checkRows(), "Each floor must be exactly 9x9");

constexpr const char* names[Floors] = {
    "雨巷门廊", "换邮所", "蓄水庭", "苔桥",
    "炉心廊", "摆锤间", "逆转车间", "齿轮井",
    "霜露台", "星盘室", "云上驿", "吞昼钟"
};

constexpr Enemy creatures[] = {
    //              HP  ATK DEF  gold
    {"雨滴灵",      17,  9,  2,  3},
    {"发条鼠",      30, 14,  4,  5},
    {"苔甲虫",      34, 17,  8,  6},
    {"铜翼鸦",      56, 25, 10,  8},
    {"伞菇精",      72, 33, 17, 10},
    {"灯盏蜂",      95, 39, 21, 12},
    {"齿轮卫",     110, 42, 25, 15},
    {"霜角鹿",     134, 49, 27, 18},
    {"摆锤骑士",   165, 34, 17, 21},
    {"食昼龙",     380, 59, 29, 36},
};

bool inside(int x, int y) { return x >= 0 && x < Size && y >= 0 && y < Size; }

bool adjacent(const State& s, char c) {
    return tile(s,s.x-1,s.y) == c || tile(s,s.x+1,s.y) == c ||
           tile(s,s.x,s.y-1) == c || tile(s,s.x,s.y+1) == c;
}

int letterId(int floor) {
    for (int i = 0; i < Letters; ++i)
        if (LetterFloors[i] == floor) return i + 1;
    return 0;
}

void arrive(State& s, char c) {
    for (int y = 0; y < Size; ++y)
        for (int x = 0; x < Size; ++x)
            if (maps[s.floor][y][x] == c) {
                s.x = x;
                s.y = y;
                return;
            }
}

bool fixed(char c) {
    return c == '#' || c == ' ' || c == '.' || c == '[' || c == ']' ||
           c == '!' || c == '@' || c == '*';
}

} // namespace

const Enemy& enemy(char c) {
    static constexpr Enemy none = {"", 0, 0, 0, 0};
    return isEnemy(c) ? creatures[c-'0'] : none;
}

const char* name(char c) {
    switch (c) {
        case '#': return "砖墙";
        case '.': return "石板";
        case ' ': return "深渊";
        case '[': return "下楼";
        case ']': return "上楼";
        case 'y': return "黄钥匙";
        case 'b': return "蓝钥匙";
        case 'r': return "红钥匙";
        case 'Y': return "黄门";
        case 'B': return "蓝门";
        case 'R': return "红门";
        case 'p': return "热茶";
        case 'P': return "暖汤";
        case 'a': return "磨刀石";
        case 'd': return "铜扣";
        case 's': return "分针剑";
        case 't': return "表盘盾";
        case '$': return "金币";
        case '?': return "残信";
        case '@': return "流浪商贩";
        case '!': return "老钟匠";
        case '*': return "吞昼钟";
        default: return enemy(c).name;
    }
}

const char* floorName(int floor) {
    return floor >= 0 && floor < Floors ? names[floor] : "";
}

State start() {
    State s{};
    s.x = 4;
    s.y = 7;
    s.hp = 330;
    s.atk = 9;
    s.def = 5;
    return s;
}

char tile(const State& s, int x, int y) {
    if (!inside(x,y) || s.floor < 0 || s.floor >= Floors) return ' ';
    return (s.cleared[s.floor][y] & (1u << x)) ? '.' : maps[s.floor][y][x];
}

bool hasLetter(const State& s, int id) {
    if (id < 1 || id > Letters) return false;
    const int f = LetterFloors[id - 1];
    for (int y = 0; y < Size; ++y)
        for (int x = 0; x < Size; ++x)
            if (maps[f][y][x] == '?') return (s.cleared[f][y] & (1u << x)) != 0;
    return false;
}

bool valid(const State& s) {
    if (s.floor < 0 || s.floor > s.highest || s.highest >= Floors ||
        !inside(s.x,s.y) || s.hp <= 0 || s.hp > 9999 ||
        s.atk < 1 || s.atk > 999 || s.def < 0 || s.def > 999 ||
        s.gold < 0 || s.gold > 9999 || s.buys < 0 || s.buys > 99 ||
        s.steps < 0 || s.ending < 0 || s.ending > 3) return false;
    for (int key : s.keys)
        if (key < 0 || key > 99) return false;
    int letters = 0;
    for (int f = 0; f < Floors; ++f) {
        for (int y = 0; y < Size; ++y) {
            uint16_t row = s.cleared[f][y];
            if (!row) continue;
            if (f > s.highest || row >= (1u << Size)) return false;
            for (int x = 0; x < Size; ++x) {
                if (!(row & (1u << x))) continue;
                char c = maps[f][y][x];
                if (fixed(c)) return false;
                if (c == '?') ++letters;
            }
        }
    }
    if (s.letters != letters || (s.ending == 3 && s.letters != Letters) ||
        (s.ending && !adjacent(s,'*'))) return false;
    const char c = tile(s,s.x,s.y);
    return c == '.' || c == '[' || c == ']';
}

Fight preview(const State& s, char c) {
    const Enemy& e = enemy(c);
    if (!isEnemy(c) || s.atk <= e.def) return {0,-1,false};
    const int rounds = 1 + (e.hp - 1) / (s.atk - e.def);
    const int cost = e.atk > s.def ? (e.atk - s.def) * (rounds - 1) : 0;
    return {rounds, cost, cost < s.hp};
}

Event step(State& s, int dx, int dy, bool confirm) {
    if (s.ending || !((dx == 0 && (dy == 1 || dy == -1)) ||
                      (dy == 0 && (dx == 1 || dx == -1))))
        return {Kind::Blocked, ' ', 0};
    const int x = s.x + dx, y = s.y + dy;
    const char c = tile(s, x, y);
    if (c == ' ' || c == '#') return {Kind::Blocked, c, 0};
    if (c == '@') return {Kind::Shop, c, 0};
    if (c == '!') return {Kind::Talk, c, 0};
    if (c == '*') return {Kind::Choice, c, 0};

    Event result{Kind::Move, c, 0};
    if (isEnemy(c)) {
        const Fight f = preview(s, c);
        if (!f.win) return {Kind::Unsafe, c, f.damage};
        if (!confirm) return {Kind::Preview, c, f.damage};
        result = {Kind::Battle, c, f.damage};
        s.hp -= f.damage;
        s.gold += enemy(c).gold;
    } else if (c == 'Y' || c == 'B' || c == 'R') {
        const int k = keyIndex(c);
        if (!s.keys[k]) return {Kind::Locked, c, k};
        --s.keys[k];
        result = {Kind::Door, c, k};
    } else if (c == '[' || c == ']') {
        const int delta = c == ']' ? 1 : -1;
        s.floor += delta;
        if (s.highest < s.floor) s.highest = s.floor;
        arrive(s, delta > 0 ? '[' : ']');
        if (s.steps < INT32_MAX) ++s.steps;
        return {Kind::Stairs, c, delta};
    } else if (c != '.') {
        int v;
        switch (c) {
            case 'p': case 'P': v = c == 'p' ? 50 : 135; s.hp += v; break;
            case 'a': case 's': v = c == 'a' ? 2 : 5; s.atk += v; break;
            case 'd': case 't': v = c == 'd' ? 2 : 5; s.def += v; break;
            case '$': v = 10; s.gold += v; break;
            case '?': v = letterId(s.floor); ++s.letters; break;
            case 'y': case 'b': case 'r': v = 1; ++s.keys[keyIndex(c)]; break;
            default: return {Kind::Blocked, c, 0};
        }
        result = {Kind::Pickup, c, v};
    }
    if (c != '.') s.cleared[s.floor][y] |= uint16_t(1u << x);
    s.x = x;
    s.y = y;
    if (s.steps < INT32_MAX) ++s.steps;
    return result;
}

int price(const State& s) { return 18 + s.buys * 5; }
int gain(int choice) { return choice == 0 ? 125 : (choice == 1 || choice == 2) ? 2 : 0; }

Event buy(State& s, int choice) {
    if (s.ending || !adjacent(s,'@') || !gain(choice)) return {Kind::Blocked,'@',0};
    if (s.gold < price(s)) return {Kind::Poor, '@', price(s)-s.gold};
    s.gold -= price(s);
    ++s.buys;
    const int value = gain(choice);
    if (choice == 0) s.hp += value;
    if (choice == 1) s.atk += value;
    if (choice == 2) s.def += value;
    return {Kind::Bought, '@', value};
}

Event decide(State& s, int choice) {
    if (s.ending || !adjacent(s,'*') || choice < 1 || choice > 3)
        return {Kind::Blocked, '*', 0};
    if (choice == 3 && s.letters < Letters) return {Kind::Missing, '*', Letters-s.letters};
    s.ending = choice;
    return {Kind::End, '*', choice};
}

} // namespace rain
