#include "pch.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace cac
{
    constexpr std::uintptr_t known_string_tables_addr = 0x296AC80;
    constexpr std::uintptr_t unlockables_initialized_addr = 0xE624BC;
    constexpr std::uintptr_t string_table_find_row_addr = 0x741310;
    constexpr std::uintptr_t string_table_hash_addr = 0x742070;
    constexpr std::uintptr_t unlockables_init_addr = 0x4B4700;
    constexpr std::uintptr_t string_table_get_asset_addr = 0x741B80;
    constexpr std::uintptr_t cg_init_weapon_options_addr = 0x545750;

    constexpr int sp_stats_table_index = 8;
    constexpr int stats_table_index_column = 0;
    constexpr int stats_table_column_count = 17;

    constexpr const char* attachment_table_name = "sp/attachmenttable.csv";
    constexpr const char* weapon_options_table_name = "weaponoptions.csv";
    constexpr int attachment_table_column_count = 18;
    constexpr int weapon_options_column_count = 10;
    constexpr int attachment_group_column = 1;
    constexpr int attachment_type_column = 2;
    constexpr int attachment_ref_column = 4;
    constexpr int max_weapon_options = 100;
    constexpr int max_camo_options = 128;

    struct StringTableCell
    {
        const char* string;
        int hash;
    };

    struct StringTable
    {
        const char* name;
        int columnCount;
        int rowCount;
        StringTableCell* values;
        std::int16_t* cellIndex;
    };

    using string_table_find_row_fn = int(__cdecl*)(StringTable* table, int column, const char* value);
    using string_table_hash_fn = int(__cdecl*)(const char* string);
    using unlockables_init_fn = int(__cdecl*)();
    using string_table_get_asset_fn = void(__cdecl*)(const char* name, StringTable** table);
    using cg_init_weapon_options_fn = void(__cdecl*)();

    struct custom_camo
    {
        const char* attachmentIndex;
        const char* optionIndex;
        const char* name;
        const char* isMaterial;
        const char* camoSet;
        const char* label;
        const char* image;
    };

    static const custom_camo s_customCamos[] = {
        { "72", "17", "camo_siberia", "0", "4", "T6SP_CAMO_SIBERIA", "menu_camo_siberia_pattern" },
        { "73", "18", "camo_blossom", "0", "10", "T6SP_CAMO_BLOSSOM", "menu_camo_blossom_pattern" },
        { "74", "19", "camo_artofwar", "0", "11", "T6SP_CAMO_ARTOFWAR", "menu_camo_artofwar_pattern" },
        { "75", "20", "camo_ronin", "0", "12", "T6SP_CAMO_RONIN", "menu_camo_ronin_pattern" },
        { "76", "21", "camo_skulls", "0", "13", "T6SP_CAMO_SKULLS", "menu_camo_skulls_pattern" },
        { "77", "22", "camo_diamond", "1", "3", "T6SP_CAMO_DIAMOND", "menu_camo_diamond_pattern" },
        { "78", "23", "camo_elite1", "0", "15", "T6SP_CAMO_ELITE1", "menu_camo_bo2_elite_pattern" },
        { "79", "24", "camo_collectors", "0", "14", "T6SP_CAMO_COLLECTORS", "menu_camo_bo2_collectors_pattern" },
        { "80", "25", "camo_mango", "0", "17", "T6SP_CAMO_MANGO", "menu_camo_mtx_mil" },
        { "81", "26", "camo_ukpunk", "0", "18", "T6SP_CAMO_UKPUNK", "menu_camo_mtx_punk" },
        { "82", "27", "camo_benjamins", "0", "19", "T6SP_CAMO_BENJAMINS", "menu_camo_mtx_ben" },
        { "83", "28", "camo_muertos", "1", "8", "T6SP_CAMO_MUERTOS", "menu_camo_mtx_dayofdead" },
        { "84", "29", "camo_graffiti", "0", "21", "T6SP_CAMO_GRAFFITI", "menu_camo_mtx_graf" },
        { "85", "30", "camo_kawaii", "0", "22", "T6SP_CAMO_KAWAII", "menu_camo_mtx_kawaii" },
        { "86", "31", "camo_partyrock", "0", "23", "T6SP_CAMO_PARTYROCK", "menu_camo_mtx_partyrock" },
        { "87", "32", "camo_zombies", "0", "24", "T6SP_CAMO_ZOMBIES", "menu_camo_mtx_zombies" },
        { "88", "33", "camo_viper", "0", "16", "T6SP_CAMO_VIPER", "menu_camo_mtx_snake" },
        { "89", "34", "camo_bacon", "1", "6", "T6SP_CAMO_BACON", "menu_camo_mtx_bacon" },
        { "90", "35", "camo_ghost", "1", "5", "T6SP_CAMO_GHOST", "menu_camo_mtx_ghost_128" },
        { "91", "36", "camo_paladin", "1", "7", "T6SP_CAMO_PALADIN", "menu_camo_mtx_armor" },
        { "92", "37", "camo_cybertron", "1", "10", "T6SP_CAMO_CYBERTRON", "menu_camo_mtx_cybertron" },
        { "93", "38", "camo_dragon", "1", "12", "T6SP_CAMO_DRAGON", "menu_camo_mtx_dragon" },
        { "94", "39", "camo_comics", "0", "31", "T6SP_CAMO_COMICS", "menu_camo_mtx_comics" },
        { "95", "40", "camo_aqua", "0", "32", "T6SP_CAMO_AQUA", "menu_camo_mtx_aqua" },
        { "96", "41", "camo_breach", "0", "33", "T6SP_CAMO_BREACH", "menu_camo_mtx_breach" },
        { "97", "42", "camo_coyote", "0", "34", "T6SP_CAMO_COYOTE", "menu_camo_mtx_dcoyote" },
        { "98", "43", "camo_zulu", "0", "35", "T6SP_CAMO_ZULU", "menu_camo_mtx_zulu" },
        { "99", "44", "camo_massacre2", "0", "36", "T6SP_CAMO_MASSACRE2", "menu_camo_mtx_massacre" },
        { "100", "45", "camo_etching", "1", "11", "T6SP_CAMO_ETCHING", "menu_camo_mtx_pap" },
        { "101", "46", "camo_wanted", "0", "39", "T6SP_CAMO_WANTED", "menu_camo_mtx_dmh" },
        { "102", "47", "camo_jungletiger", "0", "38", "T6SP_CAMO_JUNGLETIGER", "menu_camo_mtx_beast" },
        { "103", "48", "camo_octane", "0", "37", "T6SP_CAMO_OCTANE", "menu_camo_mtx_octane" },
        { "104", "49", "camo_toxic", "1", "14", "T6SP_CAMO_TOXIC", "menu_camo_mtx_w115" },
        { "105", "50", "camo_mystic", "1", "15", "T6SP_CAMO_MYSTIC", "menu_camo_mtx_afterlife" },
        { "106", "51", "camo_roxann", "0", "40", "T6SP_CAMO_ROXANN", "menu_camo_mtx_roxann_128" },
    };

    static const char* const s_removedReticles[] = {
        "reticle_star01", "reticle_threedots01", "reticle_treyarch", "reticle_triangle01",
        "reticle_triangle02", "reticle_x01", "reticle_x02",
    };

    struct patched_table
    {
        std::vector<StringTableCell> values;
        std::vector<std::int16_t> cellIndex;
    };

    static patched_table s_attachmentTable;
    static patched_table s_weaponOptionsTable;

    struct custom_item
    {
        int index;
        const char* columns[stats_table_column_count];
    };

    static const custom_item s_customItems[] = {
        { 100, { "100", "", "weapon_special", "WEAPON_RAY_GUN", "raygun", "", "menu_zm_weapons_raygun", "WEAPON_RAY_GUN_DESC",
            "", "12", "0", "0", "", "0", "primary", "all", "0" } },
    };

    static bool item_applied(const StringTable* table, int row, const custom_item& item)
    {
        const StringTableCell* const cells = table->values + row * table->columnCount;
        for (int column = 1; column < table->columnCount; ++column)
        {
            if (cells[column].string != item.columns[column])
                return false;
        }
        return true;
    }

    static void apply_item(StringTable* table, int row, const custom_item& item)
    {
        const auto hash = reinterpret_cast<string_table_hash_fn>(string_table_hash_addr);
        StringTableCell* const cells = table->values + row * table->columnCount;
        for (int column = 1; column < table->columnCount; ++column)
        {
            cells[column].string = item.columns[column];
            cells[column].hash = hash(item.columns[column]);
        }
    }

    static StringTable* find_string_table(const char* name, int columnCount)
    {
        StringTable* table = nullptr;
        reinterpret_cast<string_table_get_asset_fn>(string_table_get_asset_addr)(name, &table);
        if (!table || !table->values || !table->cellIndex || table->columnCount != columnCount || table->rowCount <= 0)
            return nullptr;
        return table;
    }

    static bool cell_equals(const StringTable* table, int row, int column, const char* value)
    {
        const char* const cell = table->values[row * table->columnCount + column].string;
        return cell && _stricmp(cell, value) == 0;
    }

    static void add_source_row(patched_table& patch, const StringTable* table, int row)
    {
        const StringTableCell* const cells = table->values + row * table->columnCount;
        patch.values.insert(patch.values.end(), cells, cells + table->columnCount);
    }

    static void add_custom_row(patched_table& patch, const char* const* columns, int columnCount)
    {
        const auto hash = reinterpret_cast<string_table_hash_fn>(string_table_hash_addr);
        for (int column = 0; column < columnCount; ++column)
            patch.values.push_back(StringTableCell{ columns[column], hash(columns[column]) });
    }

    static bool install_patched_table(StringTable* table, patched_table& patch)
    {
        const std::size_t cellCount = patch.values.size();
        if (cellCount == 0 || cellCount % static_cast<std::size_t>(table->columnCount) != 0 || cellCount > INT16_MAX)
            return false;

        patch.cellIndex.resize(cellCount);
        for (std::size_t i = 0; i < cellCount; ++i)
            patch.cellIndex[i] = static_cast<std::int16_t>(i);
        std::stable_sort(patch.cellIndex.begin(), patch.cellIndex.end(), [&patch](std::int16_t left, std::int16_t right)
        {
            return patch.values[left].hash < patch.values[right].hash;
        });

        table->values = patch.values.data();
        table->cellIndex = patch.cellIndex.data();
        table->rowCount = static_cast<int>(cellCount / static_cast<std::size_t>(table->columnCount));
        return true;
    }

    static bool is_removed_reticle(const StringTable* table, int row)
    {
        if (!cell_equals(table, row, attachment_group_column, "reticle"))
            return false;
        for (const char* reticle : s_removedReticles)
        {
            if (cell_equals(table, row, attachment_ref_column, reticle))
                return true;
        }
        return false;
    }

    static bool patch_attachment_table()
    {
        StringTable* const table = find_string_table(attachment_table_name, attachment_table_column_count);
        if (!table || table->values == s_attachmentTable.values.data())
            return false;

        int lastCamoRow = -1;
        for (int row = 0; row < table->rowCount; ++row)
        {
            if (cell_equals(table, row, attachment_group_column, "camo") && cell_equals(table, row, attachment_type_column, "weaponoption"))
                lastCamoRow = row;
        }
        if (lastCamoRow < 0)
        {
            diag_log(__FUNCTION__ " no camo rows in %s\n", attachment_table_name);
            return false;
        }

        patched_table patch;
        patch.values.reserve((static_cast<std::size_t>(table->rowCount) + std::size(s_customCamos)) * attachment_table_column_count);
        int weaponOptionCount = 0;
        for (int row = 0; row < table->rowCount; ++row)
        {
            if (is_removed_reticle(table, row))
                continue;

            add_source_row(patch, table, row);
            if (cell_equals(table, row, attachment_type_column, "weaponoption"))
                ++weaponOptionCount;

            if (row != lastCamoRow)
                continue;
            for (const custom_camo& camo : s_customCamos)
            {
                const char* const columns[attachment_table_column_count] = { camo.attachmentIndex, "camo", "weaponoption", camo.label, camo.name, "",
                    camo.image, camo.label, "", "", "", "", "", "", "", "", "", "" };
                add_custom_row(patch, columns, attachment_table_column_count);
                ++weaponOptionCount;
            }
        }

        if (weaponOptionCount > max_weapon_options)
        {
            diag_log(__FUNCTION__ " %d weapon options exceed the engine limit of %d\n", weaponOptionCount, max_weapon_options);
            return false;
        }

        s_attachmentTable = std::move(patch);
        if (!install_patched_table(table, s_attachmentTable))
        {
            diag_log(__FUNCTION__ " failed to install %s\n", attachment_table_name);
            return false;
        }
        diag_log(__FUNCTION__ " added %u camos to %s (%d weapon options)\n", static_cast<unsigned>(std::size(s_customCamos)), attachment_table_name, weaponOptionCount);
        return true;
    }

    static bool patch_weapon_options_table()
    {
        StringTable* const table = find_string_table(weapon_options_table_name, weapon_options_column_count);
        if (!table || table->values == s_weaponOptionsTable.values.data())
            return false;

        patched_table patch;
        patch.values.reserve((static_cast<std::size_t>(table->rowCount) + std::size(s_customCamos)) * weapon_options_column_count);
        for (int row = 0; row < table->rowCount; ++row)
            add_source_row(patch, table, row);
        for (const custom_camo& camo : s_customCamos)
        {
            if (std::atoi(camo.optionIndex) >= max_camo_options)
                continue;
            const char* const columns[weapon_options_column_count] = { camo.optionIndex, "camo", camo.name, camo.isMaterial, camo.camoSet, "", "", "", "", "" };
            add_custom_row(patch, columns, weapon_options_column_count);
        }

        s_weaponOptionsTable = std::move(patch);
        if (!install_patched_table(table, s_weaponOptionsTable))
        {
            diag_log(__FUNCTION__ " failed to install %s\n", weapon_options_table_name);
            return false;
        }
        diag_log(__FUNCTION__ " added %u camos to %s\n", static_cast<unsigned>(std::size(s_customCamos)), weapon_options_table_name);
        return true;
    }

    static bool update_stats_table()
    {
        StringTable* const table = reinterpret_cast<StringTable* const volatile*>(known_string_tables_addr)[sp_stats_table_index];
        if (!table || !table->values || table->columnCount != stats_table_column_count)
            return false;

        const auto findRow = reinterpret_cast<string_table_find_row_fn>(string_table_find_row_addr);
        bool changed = false;
        for (const custom_item& item : s_customItems)
        {
            const int row = findRow(table, stats_table_index_column, item.columns[stats_table_index_column]);
            if (row < 0 || row >= table->rowCount)
            {
                diag_log(__FUNCTION__ " stats table row %d not found\n", item.index);
                continue;
            }
            if (item_applied(table, row, item))
                continue;

            apply_item(table, row, item);
            changed = true;
            diag_log(__FUNCTION__ " added '%s' as item %d\n", item.columns[4], item.index);
        }

        return changed;
    }

    static void update_tables()
    {
        if (!*reinterpret_cast<const volatile std::uint8_t*>(unlockables_initialized_addr))
            return;

        bool unlockablesChanged = update_stats_table();
        unlockablesChanged |= patch_attachment_table();
        const bool weaponOptionsChanged = patch_weapon_options_table();

        if (unlockablesChanged)
            reinterpret_cast<unlockables_init_fn>(unlockables_init_addr)();
        if (weaponOptionsChanged)
            reinterpret_cast<cg_init_weapon_options_fn>(cg_init_weapon_options_addr)();
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            scheduler::loop([]()
            {
                update_tables();
            }, scheduler::pipeline::main, 1000ms);
        }
    };
}

REGISTER_COMPONENT(cac::component)
