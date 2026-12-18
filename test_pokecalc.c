#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Rename pokecalc.c's main() so we can call its functions directly in tests. */
#include "pokecalc.c"

static int approx_eq(float a, float b, float eps)
{
    return fabsf(a - b) <= eps;
}

static void write_temp_pokedex_csv(const char *path)
{
    FILE *fp = fopen(path, "w");
    assert(fp != NULL);

    /* Columns: Dex, Name, HP, Atk, Def, SpA, SpD, Spe, Type1, Type2 */
    fputs("Dex,Name,HP,Atk,Def,SpA,SpD,Spe,Type1,Type2\n", fp);
    fputs("6,Charizard,78,84,78,109,85,100,Fire,Flying\n", fp);
    fputs("25,Pikachu,35,55,40,50,50,90,Electric,\n", fp);
    fputs("292,Shedinja,1,90,45,30,30,40,Bug,Ghost\n", fp);

    fclose(fp);
}

static void test_get_type_index(void)
{
    assert(get_type_index("Normal") == 0);
    assert(get_type_index("fire") == 1);
    assert(get_type_index("FAIRY") == 17);

    assert(get_type_index(NULL) == -1);
    assert(get_type_index("") == -1);
    assert(get_type_index("None") == -1);
    assert(get_type_index("Shadow") == -1);
}

static void test_get_effectiveness(void)
{
    /* Single-type matchups */
    assert(approx_eq(get_effectiveness("Fire", "Grass", "None"), 2.0f, 1e-6f));
    assert(approx_eq(get_effectiveness("Electric", "Ground", "None"), 0.0f, 1e-6f));

    /* Dual-type matchups (4x, 0.25x, immunity override) */
    assert(approx_eq(get_effectiveness("Electric", "Water", "Flying"), 4.0f, 1e-6f));
    assert(approx_eq(get_effectiveness("Bug", "Fire", "Flying"), 0.25f, 1e-6f));
    assert(approx_eq(get_effectiveness("Ground", "Flying", "Electric"), 0.0f, 1e-6f));

    /* Missing / unknown defender & move types */
    assert(approx_eq(get_effectiveness("Fire", "Grass", ""), 2.0f, 1e-6f));
    assert(approx_eq(get_effectiveness("UnknownType", "Grass", "Water"), 1.0f, 1e-6f));
}

static void test_effective_stats(void)
{
    /* Shedinja special case */
    assert(calculate_effective_hp(1, 100) == 1);

    /* Standard HP formula (0 IV, 0 EV) */
    assert(calculate_effective_hp(78, 100) == 266);
    assert(calculate_effective_hp(78, 50) == 138);

    /* Non-HP stat (0 IV, 0 EV, neutral nature = 1.0f) */
    assert(calculate_effective_stat(109, 100, 1.0f) == 223);
    assert(calculate_effective_stat(109, 50, 1.0f) == 114);
    assert(calculate_effective_stat(1, 100, 1.0f) == 7);
}

static void test_calculate_damage(void)
{
    /* Zero / invalid guards */
    assert(calculate_damage(100, 80, 100, 100, 0.0f) == 0);
    assert(calculate_damage(100, 0, 100, 100, 1.0f) == 0);
    assert(calculate_damage(100, 80, 100, 0, 1.0f) == 0);

    /* Non-STAB, STAB, and STAB + Super Effective ordering */
    int base_dmg = calculate_damage(100, 80, 200, 200, 1.0f);
    int stab_dmg = calculate_damage(100, 80, 200, 200, 1.5f);
    int quad_dmg = calculate_damage(100, 80, 200, 200, 6.0f);

    assert(base_dmg > 0);
    assert(stab_dmg >= base_dmg);
    assert(quad_dmg > stab_dmg);
}

static void test_calculate_hp_percentage(void)
{
    assert(approx_eq(calculate_hp_percentage(0, 200), 0.0f, 1e-6f));
    assert(approx_eq(calculate_hp_percentage(100, 200), 50.0f, 1e-6f));
    assert(approx_eq(calculate_hp_percentage(100, 0), 0.0f, 1e-6f));
    assert(approx_eq(calculate_hp_percentage(100, -10), 0.0f, 1e-6f));
}

static void test_lookup_pokemon(void)
{
    const char *tmp_csv = "test_pokedex_tmp.csv";
    write_temp_pokedex_csv(tmp_csv);

    PokemonData p;
    memset(&p, 0, sizeof(p));

    /* Dual-type + case-insensitive lookup */
    assert(lookup_pokemon(tmp_csv, "charizard", &p) == 1);
    assert(strcmp(p.name, "Charizard") == 0);
    assert(p.base_hp == 78);
    assert(p.base_spa == 109);
    assert(strcmp(p.type1, "Fire") == 0);
    assert(strcmp(p.type2, "Flying") == 0);

    /* Empty second type defaults to "None" */
    memset(&p, 0, sizeof(p));
    assert(lookup_pokemon(tmp_csv, "Pikachu", &p) == 1);
    assert(strcmp(p.type1, "Electric") == 0);
    assert(strcmp(p.type2, "None") == 0);

    /* Missing Pokémon and missing file */
    assert(lookup_pokemon(tmp_csv, "MissingMon", &p) == 0);
    assert(lookup_pokemon("nonexistent_file_check.csv", "Pikachu", &p) == 0);

    remove(tmp_csv);
}

static void test_cli_main_validation(void)
{
    char *bad_argc[] = {"pokecalc", "Charizard"};
    assert(pokecalc_main(2, bad_argc) == 1);

    char *bad_bp[] = {"pokecalc", "Charizard", "Pikachu", "-5", "Fire", "Special"};
    assert(pokecalc_main(6, bad_bp) == 1);

    char *bad_type[] = {"pokecalc", "Charizard", "Pikachu", "80", "None", "Special"};
    assert(pokecalc_main(6, bad_type) == 1);

    char *bad_cat[] = {"pokecalc", "Charizard", "Pikachu", "80", "Fire", "InvalidCat"};
    assert(pokecalc_main(6, bad_cat) == 1);
}

#undef main

int main(void)
{
    test_get_type_index();
    test_get_effectiveness();
    test_effective_stats();
    test_calculate_damage();
    test_calculate_hp_percentage();
    test_lookup_pokemon();
    test_cli_main_validation();

    printf("All pokecalc unit tests passed.\n");
    return 0;
}