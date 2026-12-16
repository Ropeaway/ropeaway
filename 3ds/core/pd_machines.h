// The BAG's TM / HM pocket (the app's Machines.kt): which move each machine teaches in the running game, that move's
// facts (type, category, power, accuracy, PP) and whether a Pokémon can learn it. Each game family keeps its own list,
// so a TM's number stays right per game: Gen 3 retail's 58, Unbound's own 128, and the DS games' (their lists live in
// the DS host, which asks for the move facts here).
#ifndef PD_MACHINES_H
#define PD_MACHINES_H

#include <stdbool.h>
#include <stdint.h>

struct pd_game;

// The tables (pd_machines_gen.c, scripts/gen_machine_tables.py). Facts are packed: accuracy | PP << 8 | category << 16
// (0 physical, 1 special, 2 status, 3 not known); accuracy 0 never misses.
extern const uint16_t pd_gen3_machine_moves[];  // TM01..TM50, HM01..HM08 (items 289..346)
extern const int pd_gen3_machine_moves_count;
extern const uint32_t pd_gen4_move_facts[];     // by move id, Diamond to SoulSilver
extern const int pd_gen4_move_facts_count;
extern const uint32_t pd_gen5_move_facts[];     // by move id, Black to White 2
extern const int pd_gen5_move_facts_count;
extern const uint16_t pd_unbound_machine_moves[];  // TM01..TM120, HM01..HM08
extern const int pd_unbound_machine_moves_count;
extern const uint16_t pd_unbound_machine_items[];  // each machine's item id, in that order
extern const int pd_unbound_machine_items_count;
extern const uint8_t pd_unbound_machine_learnsets[];  // 16 bytes a species, bit n the machine at index n
extern const int pd_unbound_machine_learnsets_count;
extern const uint16_t pd_radical_red_machine_moves[];  // Radical Red's, the same way
extern const int pd_radical_red_machine_moves_count;
extern const uint16_t pd_radical_red_machine_items[];
extern const int pd_radical_red_machine_items_count;
extern const uint8_t pd_radical_red_machine_learnsets[];
extern const int pd_radical_red_machine_learnsets_count;

struct pd_machine {
    char label[8];  // "TM24", "HM01", "TM120"
    int move;
    bool hm;
};

// What the bag shows beside a machine's move; -1 where the running game's own isn't known (it is left out then).
struct pd_move_facts {
    int type, power;
    int kind;      // PD_MOVE_PHYSICAL / SPECIAL / STATUS (pd_tables.h), -1
    int accuracy;  // percent, 0 never misses, -1
    int pp;        // -1
};

// The machine GBA item `item` is in g; false = not one, or not known for g (a hack's own moves without a table here).
bool pd_machine(const struct pd_game* g, int item, struct pd_machine* out);
// The GBA move's facts in g.
void pd_machine_facts(const struct pd_game* g, int move, struct pd_move_facts* out);
// Whether `species` can learn the machine `item` (move `move`) in g: 1 yes, 0 no, -1 not known.
int pd_machine_fits(const struct pd_game* g, int species, int item, int move);
// A DS retail move's accuracy, PP and category (Gen 5's when gen5): false when not known.
bool pd_ds_move_facts(bool gen5, int move, int* accuracy, int* pp, int* kind);
// "ELECTRIC  SPECIAL  PWR 95  ACC 100  PP 15": the facts on one line, in the bag's words; a fact not known is left
// out. typeName may be NULL (no type then).
void pd_machine_facts_line(const struct pd_move_facts* f, const char* typeName, char* out, int len);

#endif
