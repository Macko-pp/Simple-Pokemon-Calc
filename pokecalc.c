#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <limits.h>
#include "csvparser.h"

#define CSV_FILE_PATH "pokedex.csv"

typedef struct {
    char name[64];
    int base_hp;
    int base_atk;
    int base_def;
    int base_spa;
    int base_spd;
    int base_spe;
    char type1[20];
    char type2[20];
} PokemonData;

const char *TYPES[18] = {
    "Normal", "Fire", "Water", "Electric", "Grass", "Ice",
    "Fighting", "Poison", "Ground", "Flying", "Psychic", "Bug",
    "Rock", "Ghost", "Dragon", "Dark", "Steel", "Fairy"};

// Type chart: rows = attacking move type, cols = defending Pokémon type
// 1.0 = normal, 2.0 = super effective, 0.5 = not very effective, 0.0 = immune
const float TYPE_CHART[18][18] = {
//   Nor  Fir  Wat  Ele  Gra  Ice  Fig  Poi  Gro  Fly  Psy  Bug  Roc  Gho  Dra  Dar  Ste  Fai
    {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 0.5, 0.0, 1.0, 1.0, 0.5, 1.0}, // Normal
    {1.0, 0.5, 0.5, 1.0, 2.0, 2.0, 1.0, 1.0, 1.0, 1.0, 1.0, 2.0, 0.5, 1.0, 0.5, 1.0, 2.0, 1.0}, // Fire
    {1.0, 2.0, 0.5, 1.0, 0.5, 1.0, 1.0, 1.0, 2.0, 1.0, 1.0, 1.0, 2.0, 1.0, 0.5, 1.0, 1.0, 1.0}, // Water
    {1.0, 1.0, 2.0, 0.5, 0.5, 1.0, 1.0, 1.0, 0.0, 2.0, 1.0, 1.0, 1.0, 1.0, 0.5, 1.0, 1.0, 1.0}, // Electric
    {1.0, 0.5, 2.0, 1.0, 0.5, 1.0, 1.0, 0.5, 2.0, 0.5, 1.0, 0.5, 2.0, 1.0, 0.5, 1.0, 0.5, 1.0}, // Grass
    {1.0, 0.5, 0.5, 1.0, 2.0, 0.5, 1.0, 1.0, 2.0, 2.0, 1.0, 1.0, 1.0, 1.0, 2.0, 1.0, 0.5, 1.0}, // Ice
    {2.0, 1.0, 1.0, 1.0, 1.0, 2.0, 1.0, 0.5, 1.0, 0.5, 0.5, 0.5, 2.0, 0.0, 1.0, 2.0, 2.0, 0.5}, // Fighting
    {1.0, 1.0, 1.0, 1.0, 2.0, 1.0, 1.0, 0.5, 0.5, 1.0, 1.0, 1.0, 0.5, 0.5, 1.0, 1.0, 0.0, 2.0}, // Poison
    {1.0, 2.0, 1.0, 2.0, 0.5, 1.0, 1.0, 2.0, 1.0, 0.0, 1.0, 0.5, 2.0, 1.0, 1.0, 1.0, 2.0, 1.0}, // Ground
    {1.0, 1.0, 1.0, 0.5, 2.0, 1.0, 2.0, 1.0, 1.0, 1.0, 1.0, 2.0, 0.5, 1.0, 1.0, 1.0, 0.5, 1.0}, // Flying
    {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 2.0, 2.0, 1.0, 1.0, 0.5, 1.0, 1.0, 1.0, 1.0, 0.0, 0.5, 1.0}, // Psychic
    {1.0, 0.5, 1.0, 1.0, 2.0, 1.0, 0.5, 0.5, 1.0, 0.5, 2.0, 1.0, 1.0, 0.5, 1.0, 2.0, 0.5, 0.5}, // Bug
    {1.0, 2.0, 1.0, 1.0, 1.0, 2.0, 0.5, 1.0, 0.5, 2.0, 1.0, 2.0, 1.0, 1.0, 1.0, 1.0, 0.5, 1.0}, // Rock
    {0.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 2.0, 1.0, 1.0, 2.0, 1.0, 0.5, 1.0, 1.0}, // Ghost
    {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 2.0, 1.0, 0.5, 0.0}, // Dragon
    {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 0.5, 1.0, 1.0, 1.0, 2.0, 1.0, 1.0, 2.0, 1.0, 0.5, 1.0, 0.5}, // Dark
    {1.0, 0.5, 0.5, 0.5, 1.0, 2.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 2.0, 1.0, 1.0, 1.0, 0.5, 2.0}, // Steel
    {1.0, 0.5, 1.0, 1.0, 1.0, 1.0, 2.0, 0.5, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 2.0, 2.0, 0.5, 1.0}  // Fairy
};

int get_type_index(const char *type) {
    if (type == NULL || type[0] == '\0' || strcmp(type, "None") == 0)
        return -1;
    for (int i = 0; i < 18; i++) {
        if (strcasecmp(type, TYPES[i]) == 0) {
            return i;
        }
    }
    return -1;
}

float get_effectiveness(const char *move_type, const char *def_type1, const char *def_type2) {
    int m_idx = get_type_index(move_type);
    int d1_idx = get_type_index(def_type1);
    int d2_idx = get_type_index(def_type2);

    if (m_idx == -1)
        return 1.0f;

    float mult = 1.0f;
    if (d1_idx != -1)
        mult *= TYPE_CHART[m_idx][d1_idx];
    if (d2_idx != -1)
        mult *= TYPE_CHART[m_idx][d2_idx];

    return mult;
}

// Effective HP with IV = 0, EV = 0:
// floor(((2 * Base + IV + floor(EV / 4)) * Level) / 100) + Level + 10
int calculate_effective_hp(int base_hp, int level) {
    if (base_hp == 1) {
        return 1;
    }

    int iv = 0;
    int ev = 0;
    int ev_term = ev / 4;
    int inner = ((2 * base_hp + iv + ev_term) * level) / 100;
    return inner + level + 10;
}

// Effective non-HP stat with IV = 0, EV = 0, Nature = 1.0:
// floor((floor(((2 * Base + IV + floor(EV / 4)) * Level) / 100) + 5) * Nature)
int calculate_effective_stat(int base_stat, int level, float nature) {
    int iv = 0;
    int ev = 0;
    int ev_term = ev / 4;
    int inner = ((2 * base_stat + iv + ev_term) * level) / 100;
    return (int)((inner + 5) * nature);
}

int calculate_damage(int level, int power, int attack, int defense, float modifier) {
    if (modifier == 0.0f || power <= 0 || defense <= 0)
        return 0;

    // Max roll (100%) with intermediate floors matching Pokémon Showdown:
    // floor(floor(floor(2 * Level / 5 + 2) * Power * Atk / Def) / 50) + 2,
    // then STAB (1.5x, rounding .5 down) and effectiveness (floored).
    int step1 = (int)(((2.0f * (float)level) / 5.0f) + 2.0f);
    int step2 = (int)(((float)step1 * (float)power * (float)attack) / (float)defense);
    int dmg = (step2 / 50) + 2;

    if (modifier >= 3.0f) {
        // STAB (1.5x, round .5 down) + Super Effective (2.0x, floor)
        float stab_val = (float)dmg * 1.5f;
        int stab_floor = (int)stab_val;
        int after_stab = ((stab_val - (float)stab_floor) > 0.5f) ? (stab_floor + 1) : stab_floor;
        return (int)((float)after_stab * (modifier / 1.5f));
    } else if (modifier == 1.5f) {
        // STAB only (1.5x, round .5 down)
        float stab_val = (float)dmg * 1.5f;
        int stab_floor = (int)stab_val;
        return ((stab_val - (float)stab_floor) > 0.5f) ? (stab_floor + 1) : stab_floor;
    } else {
        // Non-STAB (floor after effectiveness)
        return (int)((float)dmg * modifier);
    }
}

float calculate_hp_percentage(int damage, int effective_hp) {
    if (effective_hp <= 0)
        return 0.0f;
    return ((float)damage / (float)effective_hp) * 100.0f;
}

// Looks up a Pokémon by name in the CSV file using CsvParser.
// CSV columns:
// 0: National Dex | 1: Pokemon Name | 2: HP | 3: Attack | 4: Defense |
// 5: Special Attack | 6: Special Defense | 7: Speed | 8: Type I | 9: Type II
int lookup_pokemon(const char *csv_path, const char *target_name, PokemonData *out_poke) {
    CsvParser *csvparser = CsvParser_new(csv_path, ",", 1);
    if (csvparser == NULL) {
        fprintf(stderr, "Error: Failed to initialize CSV parser for '%s'.\n", csv_path);
        return 0;
    }

    const CsvRow *header = CsvParser_getHeader(csvparser);
    if (header == NULL) {
        fprintf(stderr, "CSV error: %s\n", CsvParser_getErrorMessage(csvparser));
        CsvParser_destroy(csvparser);
        return 0;
    }

    int found = 0;
    CsvRow *row;
    while ((row = CsvParser_getRow(csvparser)) != NULL) {
        int num_fields = CsvParser_getNumFields(row);
        const char **fields = CsvParser_getFields(row);

        if (num_fields >= 9 && fields[1] != NULL && strcasecmp(fields[1], target_name) == 0) {
            snprintf(out_poke->name, sizeof(out_poke->name), "%s", fields[1]);
            out_poke->base_hp  = atoi(fields[2]);
            out_poke->base_atk = atoi(fields[3]);
            out_poke->base_def = atoi(fields[4]);
            out_poke->base_spa = atoi(fields[5]);
            out_poke->base_spd = atoi(fields[6]);
            out_poke->base_spe = atoi(fields[7]);

            snprintf(out_poke->type1, sizeof(out_poke->type1), "%s",
                     (fields[8] && fields[8][0] != '\0') ? fields[8] : "None");

            if (num_fields >= 10 && fields[9] != NULL && fields[9][0] != '\0') {
                snprintf(out_poke->type2, sizeof(out_poke->type2), "%s", fields[9]);
            } else {
                snprintf(out_poke->type2, sizeof(out_poke->type2), "None");
            }

            found = 1;
            CsvParser_destroy_row(row);
            break;
        }

        CsvParser_destroy_row(row);
    }

    CsvParser_destroy(csvparser);
    return found;
}

static int parse_positive_int(const char *str, int *out_val)
{
    if (str == NULL || *str == '\0')
        return 0;

    char *endptr = NULL;
    errno = 0;
    long val = strtol(str, &endptr, 10);

    if (errno != 0 || endptr == str || *endptr != '\0')
        return 0;
    if (val <= 0 || val > INT_MAX)
        return 0;

    *out_val = (int)val;
    return 1;
}

static int is_valid_category(const char *category)
{
    return strcasecmp(category, "Physical") == 0 ||
           strcasecmp(category, "Special") == 0 ||
           strcasecmp(category, "Status") == 0;
}

int main(int argc, char *argv[]) {
    if (argc != 6)
    {
        fprintf(stderr, "Usage: %s <pokemon1_name> <pokemon2_name> <move_bp> <move_type> <move_category>\n", argv[0]);
        fprintf(stderr, "Example: %s Charizard Blastoise 80 Fire Special\n", argv[0]);
        return 1;
    }

    const char *p1_name = argv[1];
    const char *p2_name = argv[2];
    int move_power = 0;
    const char *move_type = argv[4];
    const char *move_category = argv[5];

    if (p1_name[0] == '\0' || p2_name[0] == '\0')
    {
        fprintf(stderr, "Error: Pokémon names cannot be empty.\n");
        return 1;
    }
    if (!parse_positive_int(argv[3], &move_power))
    {
        fprintf(stderr, "Error: Invalid move BP '%s'. Must be a positive integer.\n", argv[3]);
        return 1;
    }
    if (get_type_index(move_type) == -1 || strcmp(move_type, "None") == 0)
    {
        fprintf(stderr, "Error: Invalid move type '%s'.\n", move_type);
        return 1;
    }
    if (!is_valid_category(move_category))
    {
        fprintf(stderr, "Error: Invalid move category '%s'. Use Physical, Special, or Status.\n", move_category);
        return 1;
    }

    PokemonData p1, p2;
    if (!lookup_pokemon(CSV_FILE_PATH, p1_name, &p1)) {
        fprintf(stderr, "Error: Pokémon '%s' not found in '%s'.\n", p1_name, CSV_FILE_PATH);
        return 1;
    }
    if (!lookup_pokemon(CSV_FILE_PATH, p2_name, &p2)) {
        fprintf(stderr, "Error: Pokémon '%s' not found in '%s'.\n", p2_name, CSV_FILE_PATH);
        return 1;
    }

    const int level = 100;
    const float neutral_nature = 1.0f;

    // Compute effective stats for Pokémon 1 and Pokémon 2 (IV = 0, EV = 0, Nature = 1.0)
    int p1_eff_hp  = calculate_effective_hp(p1.base_hp, level);
    int p1_eff_atk = calculate_effective_stat(p1.base_atk, level, neutral_nature);
    int p1_eff_def = calculate_effective_stat(p1.base_def, level, neutral_nature);
    int p1_eff_spa = calculate_effective_stat(p1.base_spa, level, neutral_nature);
    int p1_eff_spd = calculate_effective_stat(p1.base_spd, level, neutral_nature);
    int p1_eff_spe = calculate_effective_stat(p1.base_spe, level, neutral_nature);

    int p2_eff_hp  = calculate_effective_hp(p2.base_hp, level);
    int p2_eff_atk = calculate_effective_stat(p2.base_atk, level, neutral_nature);
    int p2_eff_def = calculate_effective_stat(p2.base_def, level, neutral_nature);
    int p2_eff_spa = calculate_effective_stat(p2.base_spa, level, neutral_nature);
    int p2_eff_spd = calculate_effective_stat(p2.base_spd, level, neutral_nature);
    int p2_eff_spe = calculate_effective_stat(p2.base_spe, level, neutral_nature);

    int damage = 0;
    float stab = (strcasecmp(move_type, p1.type1) == 0 || strcasecmp(move_type, p1.type2) == 0) ? 1.5f : 1.0f;
    float effectiveness = get_effectiveness(move_type, p2.type1, p2.type2);

    if (strcasecmp(move_category, "Status") != 0) {
        int attack_stat  = (strcasecmp(move_category, "Physical") == 0) ? p1_eff_atk : p1_eff_spa;
        int defense_stat = (strcasecmp(move_category, "Physical") == 0) ? p2_eff_def : p2_eff_spd;
        float modifier = stab * effectiveness;
        damage = calculate_damage(level, move_power, attack_stat, defense_stat, modifier);
    }

    float hp_percent = calculate_hp_percentage(damage, p2_eff_hp);

    // printf("--- Battle Setup (Level %d, 0 IV/EV, Neutral Nature) ---\n", level);
    // printf("Attacker: %s (%s / %s)\n", p1.name, p1.type1, p1.type2);
    // printf("Defender: %s (%s / %s)\n", p2.name, p2.type1, p2.type2);
    
    // printf("\n--- Effective Stats ---\n");
    // printf("%s: HP %d | Atk %d | Def %d | SpA %d | SpD %d | Spe %d\n",
    //     p1.name, p1_eff_hp, p1_eff_atk, p1_eff_def, p1_eff_spa, p1_eff_spd, p1_eff_spe);
    // printf("%s: HP %d | Atk %d | Def %d | SpA %d | SpD %d | Spe %d\n",
    //     p2.name, p2_eff_hp, p2_eff_atk, p2_eff_def, p2_eff_spa, p2_eff_spd, p2_eff_spe);
            
    // printf("\n--- Result ---\n");
    // printf("Move: %d BP | %s | %s\n", move_power, move_type, move_category);
    // printf("Type Effectiveness: %.2fx\n", effectiveness);
    // printf("STAB: %.2fx\n", stab);

    printf("%s Dealt %.1f%% (%d) of %s's Effective HP (%d)\n",
           p1.name, hp_percent, damage, p2.name, p2_eff_hp);

    return 0;
}
