#include "pch.h"
#include "resource.h"
#include "killcam.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <string_view>
#include <vector>

extern "C" IMAGE_DOS_HEADER __ImageBase;

// Menus compiled into the DLL. LoadScriptFile serves them from memory under a virtual path, and
// the engine's own raw .menu parser turns them into menuDefs, so nothing is read from disk.
namespace menus
{
    constexpr std::uintptr_t load_script_file_addr = 0x472050;
    constexpr std::uintptr_t cg_load_hud_menus_addr = 0x88EFD0;
    constexpr std::uintptr_t script_alloc_addr = 0x4B2FC0;
    constexpr std::uintptr_t ps_set_punctuations_addr = 0x48F410;
    constexpr std::uintptr_t script_strip_addr = 0x5F6B10;
    constexpr std::uintptr_t ui_add_menu_list_addr = 0x555BF0;
    constexpr std::uintptr_t com_begin_parse_session_addr = 0x509BE0;
    constexpr std::uintptr_t com_end_parse_session_addr = 0x5C11C0;
    constexpr std::uintptr_t default_punctuations_addr = 0xB71090;
    constexpr std::uintptr_t cg_hud_ui_contexts_ptr_addr = 0x2F67B3C;
    constexpr std::size_t ui_context_size = 0x21B8;
    constexpr std::uintptr_t menu_paint_all_addr = 0x552D80;
    constexpr std::uintptr_t cg_draw_hud_elems_addr = 0x656880;

    // UiContext: the menus it holds ({ name hash, menuDef* } pairs, sorted by hash) and its
    // open-menu stack.
    constexpr std::size_t ui_context_menus_offset = 0x23C;
    constexpr std::size_t ui_context_menu_count_offset = 0x14FC;
    constexpr std::size_t ui_context_open_count_offset = 0x1580;

    // The static state UI_LoadMenus (0x84CAD0) parses a menu list into; the MenuList it returns
    // ({ name, menuCount, menus }) is at menu_list_addr.
    constexpr std::uintptr_t menu_load_state_addr = 0x25F3320;
    constexpr std::size_t menu_load_state_size = 0x141C;
    constexpr std::uintptr_t menu_list_addr = 0x25F3330;
    constexpr std::size_t menu_list_count_offset = 0x4;
    constexpr std::size_t menu_list_menus_offset = 0x8;
    constexpr std::uintptr_t menu_list_storage_addr = 0x25F3F3C;
    constexpr int menu_image_track = 7;

    // script_t, as LoadScriptFile (0x472050) builds it: header, then the text.
    constexpr std::size_t script_name_size = 0x40;
    constexpr std::size_t script_buffer_offset = 0x40;
    constexpr std::size_t script_script_p_offset = 0x44;
    constexpr std::size_t script_end_p_offset = 0x48;
    constexpr std::size_t script_last_script_p_offset = 0x4C;
    constexpr std::size_t script_length_offset = 0x58;
    constexpr std::size_t script_line_offset = 0x5C;
    constexpr std::size_t script_last_line_offset = 0x60;
    constexpr std::size_t script_token_available_offset = 0x64;
    constexpr std::size_t script_punctuations_offset = 0x6C;
    constexpr std::size_t script_header_size = 0x4B0;

    using load_script_file_fn = void*(__cdecl*)(const char* filename);
    using script_alloc_fn = std::uint8_t*(__cdecl*)(std::size_t size);
    using ps_set_punctuations_fn = void(__cdecl*)(void* script, void* punctuations);
    using script_strip_fn = int(__cdecl*)(char* buffer);
    using ui_add_menu_list_fn = void(__cdecl*)(int localClientNum, std::uintptr_t uiContext, void* menuList, int close);
    using com_begin_parse_session_fn = void(__cdecl*)(const char* filename);
    using com_end_parse_session_fn = void(__cdecl*)();

    struct embedded_file
    {
        const char* path;
        int resource;
        bool hud;
        // The only HUD menu drawn while a killcam replay is on screen.
        bool killcam;
    };

    static const embedded_file s_files[] = {
        { "ui/redux/killcam.menu", IDR_MENU_KILLCAM, true, true },
    };

    using menu_entry = std::array<std::uint32_t, 2>;

    static utils::detour s_loadScriptFileDetour;
    static utils::detour s_loadHudMenusDetour;
    static void* s_loadHudMenusOriginal = nullptr;
    static utils::detour s_menuPaintAllDetour;
    static utils::detour s_drawHudElemsDetour;
    // Main thread: menuDefs from killcam files, rebuilt with the HUD on every level load.
    static std::vector<std::uint32_t> s_killcamMenus;

    static std::string_view resource_data(int id)
    {
        const HMODULE module = reinterpret_cast<HMODULE>(&__ImageBase);
        const HRSRC info = FindResourceA(module, MAKEINTRESOURCEA(id), MAKEINTRESOURCEA(10)); // RT_RCDATA
        if (!info)
            return {};
        const HGLOBAL handle = LoadResource(module, info);
        const void* const data = handle ? LockResource(handle) : nullptr;
        return data ? std::string_view(static_cast<const char*>(data), SizeofResource(module, info)) : std::string_view();
    }

    static bool same_path(const char* a, const char* b)
    {
        for (; *a && *b; ++a, ++b)
        {
            const char ca = *a == '\\' ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(*a)));
            const char cb = *b == '\\' ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(*b)));
            if (ca != cb)
                return false;
        }
        return *a == *b;
    }

    static const embedded_file* find_file(const char* path)
    {
        for (const embedded_file& file : s_files)
        {
            if (same_path(path, file.path))
                return &file;
        }
        return nullptr;
    }

    // LoadScriptFile's body with the text taken from memory instead of FS_FOpenFileRead.
    static void* create_script(const char* filename, std::string_view text)
    {
        std::uint8_t* const script = reinterpret_cast<script_alloc_fn>(script_alloc_addr)(script_header_size + text.size() + 1);
        std::memset(script, 0, script_name_size);
        std::memcpy(script, filename, std::min(std::strlen(filename), script_name_size - 1));

        char* const buffer = reinterpret_cast<char*>(script + script_header_size);
        std::memcpy(buffer, text.data(), text.size());
        buffer[text.size()] = '\0';
        const auto write_ptr = [script](std::size_t offset, const void* value)
        {
            std::memcpy(script + offset, &value, sizeof(value));
        };
        const auto write_int = [script](std::size_t offset, int value)
        {
            std::memcpy(script + offset, &value, sizeof(value));
        };
        write_ptr(script_buffer_offset, buffer);
        write_ptr(script_script_p_offset, buffer);
        write_ptr(script_last_script_p_offset, buffer);
        write_ptr(script_end_p_offset, buffer + text.size());
        write_int(script_length_offset, static_cast<int>(text.size()));
        write_int(script_token_available_offset, 0);
        write_int(script_line_offset, 1);
        write_int(script_last_line_offset, 1);
        void* const punctuations = reinterpret_cast<void*>(default_punctuations_addr);
        reinterpret_cast<ps_set_punctuations_fn>(ps_set_punctuations_addr)(script, punctuations);
        write_ptr(script_punctuations_offset, punctuations);
        write_int(script_length_offset, reinterpret_cast<script_strip_fn>(script_strip_addr)(buffer));
        return script;
    }

    static void* __cdecl load_script_file_hook(const char* filename)
    {
        if (filename)
        {
            if (const embedded_file* const file = find_file(filename))
            {
                const std::string_view text = resource_data(file->resource);
                if (!text.empty())
                    return create_script(filename, text);
                diag_log(__FUNCTION__ " embedded '%s' has no resource data\n", filename);
            }
        }
        return s_loadScriptFileDetour.invoke<void*>(filename);
    }

    // UI_ParseMenu(filename@esi, imageTrack): parses every menuDef in the file into the menu
    // list being loaded.
    static bool ui_parse_menu(const char* filename, int imageTrack)
    {
        bool ok = false;
        __asm
        {
            push imageTrack
            mov esi, filename
            mov eax, 0x84C8C0 // UI_ParseMenu
            call eax
            add esp, 4
            mov ok, al
        }
        return ok;
    }

    // UI_LoadMenus (0x84CAD0) for a single menu file, without the menu list text file.
    static void* load_menu_list(const char* path)
    {
        std::memset(reinterpret_cast<void*>(menu_load_state_addr), 0, menu_load_state_size);
        *reinterpret_cast<std::uintptr_t*>(menu_list_addr + menu_list_menus_offset) = menu_list_storage_addr;
        reinterpret_cast<com_begin_parse_session_fn>(com_begin_parse_session_addr)(path);
        const bool ok = ui_parse_menu(path, menu_image_track);
        reinterpret_cast<com_end_parse_session_fn>(com_end_parse_session_addr)();
        const int count = *reinterpret_cast<const int*>(menu_list_addr + menu_list_count_offset);
        diag_log("menus: parsed '%s' -> %s, %d menu(s)\n", path, ok ? "ok" : "failed", count);
        return ok && count > 0 ? reinterpret_cast<void*>(menu_list_addr) : nullptr;
    }

    static std::uintptr_t hud_context(int localClientNum)
    {
        const std::uintptr_t contexts = *reinterpret_cast<const std::uintptr_t*>(cg_hud_ui_contexts_ptr_addr);
        return contexts ? contexts + localClientNum * ui_context_size : 0;
    }

    static void __cdecl add_hud_menus(int localClientNum)
    {
        const std::uintptr_t context = hud_context(localClientNum);
        if (!context)
            return;
        s_killcamMenus.clear();
        for (const embedded_file& file : s_files)
        {
            if (!file.hud)
                continue;
            void* const list = load_menu_list(file.path);
            if (!list)
                continue;
            if (file.killcam)
            {
                const std::uint8_t* const listBytes = static_cast<const std::uint8_t*>(list);
                const int count = *reinterpret_cast<const int*>(listBytes + menu_list_count_offset);
                const std::uint32_t* const menus = *reinterpret_cast<std::uint32_t* const*>(listBytes + menu_list_menus_offset);
                s_killcamMenus.insert(s_killcamMenus.end(), menus, menus + count);
            }
            reinterpret_cast<ui_add_menu_list_fn>(ui_add_menu_list_addr)(localClientNum, context, list, 0);
        }
    }

    // Menu_PaintAll(localClientNum, uiContext). While a replay is on screen the HUD context paints
    // only the killcam menus: the context's menu list is cut down to them for the one call.
    static int __cdecl menu_paint_all_hook(int localClientNum, std::uint8_t* context)
    {
        if (s_killcamMenus.empty() || reinterpret_cast<std::uintptr_t>(context) != hud_context(localClientNum) || !killcam::on_screen())
            return s_menuPaintAllDetour.invoke<int>(localClientNum, context);

        menu_entry* const entries = reinterpret_cast<menu_entry*>(context + ui_context_menus_offset);
        int& count = *reinterpret_cast<int*>(context + ui_context_menu_count_offset);
        int& openCount = *reinterpret_cast<int*>(context + ui_context_open_count_offset);

        std::vector<menu_entry> killcamEntries;
        for (int i = 0; i < count; ++i)
        {
            if (std::find(s_killcamMenus.begin(), s_killcamMenus.end(), entries[i][1]) != s_killcamMenus.end())
                killcamEntries.push_back(entries[i]);
        }

        const std::vector<menu_entry> saved(entries, entries + killcamEntries.size());
        const int savedCount = count;
        const int savedOpenCount = openCount;
        std::copy(killcamEntries.begin(), killcamEntries.end(), entries);
        count = static_cast<int>(killcamEntries.size());
        openCount = 0;
        const int result = s_menuPaintAllDetour.invoke<int>(localClientNum, context);
        std::copy(saved.begin(), saved.end(), entries);
        count = savedCount;
        openCount = savedOpenCount;
        return result;
    }

    // CG_DrawHudElems(localClientNum, layer): script HUD elements come from the snapshot's
    // playerState, so a replay would show the recorded ones (point popups and all). None are
    // drawn while it's on screen.
    static char __cdecl draw_hud_elems_hook(int localClientNum, int layer)
    {
        if (killcam::on_screen())
            return 1;
        return s_drawHudElemsDetour.invoke<char>(localClientNum, layer);
    }

    // CG_LoadHudMenus(localClientNum@edi): the stock HUD menu lists, then ours.
    static __declspec(naked) void cg_load_hud_menus_stub()
    {
        __asm
        {
            call s_loadHudMenusOriginal
            push eax
            push edi
            call add_hud_menus
            add esp, 4
            pop eax
            ret
        }
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            const bool scriptOk = s_loadScriptFileDetour.attach(reinterpret_cast<void*>(load_script_file_addr), reinterpret_cast<void*>(&load_script_file_hook));
            const bool hudOk = s_loadHudMenusDetour.attach(reinterpret_cast<void*>(cg_load_hud_menus_addr), reinterpret_cast<void*>(&cg_load_hud_menus_stub));
            s_loadHudMenusOriginal = s_loadHudMenusDetour.original();
            const bool paintOk = s_menuPaintAllDetour.attach(reinterpret_cast<void*>(menu_paint_all_addr), reinterpret_cast<void*>(&menu_paint_all_hook));
            const bool hudElemsOk = s_drawHudElemsDetour.attach(reinterpret_cast<void*>(cg_draw_hud_elems_addr), reinterpret_cast<void*>(&draw_hud_elems_hook));
            diag_log(__FUNCTION__ " Menu_PaintAll hook %s, CG_DrawHudElems hook %s\n", paintOk ? "true" : "false", hudElemsOk ? "true" : "false");
            diag_log(__FUNCTION__ " LoadScriptFile hook %s, CG_LoadHudMenus hook %s, killcam.menu %u bytes embedded\n",
                scriptOk ? "true" : "false", hudOk ? "true" : "false", static_cast<unsigned>(resource_data(IDR_MENU_KILLCAM).size()));
        }

        void pre_shutdown() override
        {
            s_drawHudElemsDetour.detach();
            s_menuPaintAllDetour.detach();
            s_loadHudMenusDetour.detach();
            s_loadScriptFileDetour.detach();
        }
    };
}

REGISTER_COMPONENT(menus::component)
