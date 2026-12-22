#pragma once
#include <stdint.h>

namespace rain {

constexpr int Floors = 12, Size = 9, Letters = 3;
constexpr int LetterFloors[Letters] = {1, 5, 9};  // zero-based
constexpr int ShopChoices = 3;                 // 0 heal, 1 attack, 2 defense

// ' ' void, # wall, . path, [ down, ] up. Keys and gates in Y/B/R order.
// p/P heal, a/d stat, s/t gear, $ gold, ? letter, @ trader, ! clockmaker,
// * ending, 0..7 creatures, 8 midboss, 9 final boss. Player drawn separately.
struct State {
    int floor, x, y, hp, atk, def, gold, keys[3];
    int letters, ending, highest, steps, buys;
    uint16_t cleared[Floors][Size]; // per-row bits for consumed cells
};

struct Enemy {
    const char* name;
    int hp, atk, def, gold;
};
struct Fight {
    int rounds;    // 0 if the enemy's armor cannot be pierced
    int damage;    // total HP cost; -1 if unpierceable
    bool win;      // hero strikes first, must retain at least one HP
};

enum class Kind {
    Blocked, Move, Pickup, Door, Locked, Preview, Unsafe, Battle,
    Stairs, Talk, Shop, Bought, Poor, Choice, End, Missing
};
struct Event {
    Kind kind;
    char tile;  // target tile before interaction
    int value;  // Pickup: amount (letter: ID 1..3). Door/Locked: key index.
                // Stairs: +/-1. Battle/Preview/Unsafe: damage. End: 1..3.
                // Bought: gain. Poor: missing gold. Missing: missing letters.
};

inline constexpr bool isEnemy(char c) { return c >= '0' && c <= '9'; }
inline constexpr int keyIndex(char c) {
    return (c == 'Y' || c == 'y') ? 0 : (c == 'B' || c == 'b') ? 1 :
           (c == 'R' || c == 'r') ? 2 : -1;
}
const Enemy& enemy(char c);               // tile '0'..'9'
const char* name(char c);                 // UTF-8 for any tile, including enemies
const char* floorName(int floor);
State start();
bool valid(const State& s);                // structural save validation
char tile(const State& s, int x, int y);   // out of bounds returns space
bool hasLetter(const State& s, int id);    // IDs 1..3, independent of find order
Fight preview(const State& s, char c);

// One orthogonal step. Monsters require reissuing the same direction with
// confirm=true after Preview. Unsafe, Locked, Shop, Talk and Choice do not move.
// Stair arrival stands on the opposite stair. Steps count successful moves.
Event step(State& s, int dx, int dy, bool confirm = false);
int price(const State& s);
int gain(int choice);                       // shop 0..2
Event buy(State& s, int choice);            // while adjacent to @
Event decide(State& s, int choice);         // next to *, 1..3; 3 needs all letters

} // namespace rain
