// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"
#include "../iw6-lib/Function_maps.h"

void SmoothAnimWait()
{
    static std::chrono::system_clock::time_point lastupdate;
    static std::chrono::system_clock::time_point lastupdate2;
    static std::chrono::system_clock::time_point lastupdateend;
    auto now = std::chrono::system_clock::now();
    static bool test = true;

    if (PH.SmoothAnimTrigger)
    {
        if (test)
        {
            if (now - lastupdate > std::chrono::milliseconds(100))
            {
                lastupdate = now;
                g_entities[cgArray->clientNum].client->ps.weapState[0].weapAnim = 0x01;
                g_entities[cgArray->clientNum].client->ps.weapState[1].weapAnim = 0x01;
                test = false;
            }

            if (now - lastupdateend > std::chrono::milliseconds(150))
            {
                lastupdateend = now;
                PH.SmoothAnimTrigger = false;
                test = true;
            }
        }
    }
}

void LuaCall_DrawQuad(float const* quad[2], float* color, Material* material)
{
    auto materialName = material->name;
    if(PH.colorful_menus)
    {
        if (!strcmp(materialName, "img_lobby_map_graph_bg") ||
            !strcmp(materialName, "img_lobby_map_graph_line") ||
            !strcmp(materialName, "frontend_mp_alpha_art") ||
            !strcmp(materialName, "frontend_mp_alpha_art_blur") ||
            !strcmp(materialName, "frontend_mp_alpha_shards_mid") ||
            !strcmp(materialName, "frontend_mp_alpha_shards_fore") ||
            !strcmp(materialName, "frontend_mp_add_glints") ||
            !strcmp(materialName, "img_bg_alpha_stencil") ||
            strstr(materialName, "preview_mp_") ||
            !strcmp(materialName, "img_lobby_map_graph_brackets"))
        {
            color[0] = (0.13f);
            color[1] = (0.75f);
            color[2] = (0.40f);
        }
    }

    LUI_LuaCall_DrawQuad(quad, color, material);
}

void pm_player_trace_stub(pmove_t* move, trace_t* trace, const float* f3,
    const float* f4, const Bounds* bounds, int a6, int a7)
{
    PM_playerTrace(move, trace, f3, f4, bounds, a6, a7);

    if (PH.g_climbEverything)
    {
        trace[0].surfaceFlags |= 0x8;
    }
}

void pm_trace_stub(const pmove_t* move, trace_t* trace, const float* f3,
    const float* f4, const Bounds* bounds, int a6, int a7)
{
    PM_trace(move, trace, f3, f4, bounds, a6, a7);
}

void EndFrame()
{
    PH.init();

    if (Dvar_FindVar("cl_ingame")->current.enabled)
    {
        SmoothAnimWait();
    }

    R_EndFrame();
}

bool write_file_binary(std::string const& filename,
    char const* data, size_t const bytes)
{
    std::ofstream b_stream(filename.c_str(),
        std::fstream::out | std::fstream::binary);
    if (b_stream)
    {
        b_stream.write(data, bytes);
        return (b_stream.good());
    }
    return false;
}

void* _XAssetHeader(XAssetType type, const char* name, int allowCreateDefault)
{
    auto ret = DB_FindXAssetHeader(type, name, allowCreateDefault);
    if (type == ASSET_TYPE_SCRIPTFILE)
    {
        if (!strcmp(name, "1363")) // _empgrenade.gsc
        {
            if ((void*)_ReturnAddress() == (void*)0x1404378DC)
            {
                //std::ifstream stream("data\\compiled\\iw6\\compiled.gscbin", std::ios::binary | std::ios::ate);
                //if (!stream.is_open())
                //    return ret.data;

                //const std::streamsize size = stream.tellg();
                //stream.seekg(std::ios::beg);

                //auto PMem_AllocFromSource_NoDebug = reinterpret_cast<void* (*)(uint64_t, uint64_t, int, int)>(0x1404F46C0);

                //ScriptFile* custom_script = (ScriptFile*)PMem_AllocFromSource_NoDebug(sizeof(ScriptFile) + 1, 4, 1, 5);

                //char* allocMemAddress = (char*)PMem_AllocFromSource_NoDebug(size + 1, 4, 1, 5);

                //stream.read(allocMemAddress, size);
                //stream.seekg(std::ios::beg);

                //while (stream.get() != '\0') //read past the name
                //{
                //}

                //int vars[3] = { 0 };
                //stream.read((char*)vars, sizeof(int) * 3);

                //custom_script->compressedLen = vars[0];
                //custom_script->len = vars[1];
                //custom_script->bytecodeLen = vars[2];
                //custom_script->buffer = allocMemAddress + (int)stream.tellg();
                //custom_script->bytecode = (unsigned char*)(allocMemAddress + vars[0] + (int)stream.tellg());

                //return custom_script;

                int size = rawData.size();

                auto PMem_AllocFromSource_NoDebug = reinterpret_cast<void* (*)(uint64_t, uint64_t, int, int)>(0x1404F46C0);

                ScriptFile* custom_script = (ScriptFile*)PMem_AllocFromSource_NoDebug(sizeof(ScriptFile) + 1, 4, 1, 5);

                char* allocMemAddress = (char*)PMem_AllocFromSource_NoDebug(size + 1, 4, 1, 5);
                std::memcpy(allocMemAddress, (char*)rawData.data(), size);

                int vars[3] = { 0 };
                std::memcpy(vars, allocMemAddress + 0x04, sizeof(int) * 3);

                custom_script->compressedLen = vars[0];
                custom_script->len = vars[1];
                custom_script->bytecodeLen = vars[2];
                custom_script->buffer = allocMemAddress + 0x10; // 0x10 is the first byte past the header
                custom_script->bytecode = (unsigned char*)(allocMemAddress + vars[0] + 0x10);

                return custom_script;
            }
        }
    }

    return ret.data;
}

void SetText(scr_entref_t entref)
{
    game_hudelem_s* v1 = nullptr;

    auto str = Scr_GetString(0);

    v1 = (game_hudelem_s*)(0x14424C0B0 + (0xB8 * entref.entnum));
    v1->elem.text = G_FindConfigstringIndex(str, 0x21D, 0x1FF + 100, 1, "error");
}

void ClearAllTextAfterHudElem(scr_entref_t entref)
{
    game_hudelem_s* v1 = nullptr;
    int16_t* configstrings = *(int16_t**)0x14749FC24;

    v1 = (game_hudelem_s*)(0x14424C0B0 + (0xB8 * entref.entnum));

    if (!v1->elem.text)
        return;

    if (v1->elem.text + 1 < 0x1FF)
    {
        auto v5 = v1->elem.text + 1 + 0x21D;
        do
        {
            SV_SetConfigstring(v5++, "");
            *configstrings = *(int16_t*)0x14749FC20;
        }
        while (v5 < 500);
    }
}

void Destroy(scr_entref_t entref)
{
    constexpr auto offset = 0x21D;
    game_hudelem_s* hudelem = (game_hudelem_s*)(0x14424C0B0 + (0xB8 * entref.entnum));
    if (hudelem->elem.text)
        SV_SetConfigstring(hudelem->elem.text + offset, nullptr);

    HECmd_Destroy(entref);
}

bool issprinting(panela::playerState_s* ps)
{
    int sprintstart = ps->sprintState.lastSprintStart;
    if (sprintstart)
    {
        return sprintstart > ps->sprintState.lastSprintEnd;
    }
    else
        return false;
}

void PM_BeginWeaponChange_stub(pmove_t* pm, const Weapon newweapon, bool isNewAlternate, bool quick, unsigned int* holdrand)
{
    int anim = pm->ps->weapState[0x0].weapAnim;
    int anim2 = pm->ps->weapState[0x1].weapAnim;
    bool keepanim;
    if (issprinting(pm->ps))
        keepanim = true;
    else
        keepanim = false;

    if (Dvar_FindVar("alwaysalt")->current.enabled)
        PM_BeginWeaponChange(pm, newweapon, isNewAlternate, true, holdrand);
    else if (Dvar_FindVar("neveralt")->current.enabled)
        PM_BeginWeaponChange(pm, newweapon, isNewAlternate, false, holdrand);
    else
        PM_BeginWeaponChange(pm, newweapon, isNewAlternate, quick, holdrand);

    if (keepanim && Dvar_FindVar("mw2mechanics")->current.enabled)
    {
        pm->ps->weapState[0x0].weapAnim = anim;
        pm->ps->weapState[0x1].weapAnim = anim2;
    }
}


void  PM_Weapon_CheckForChangeWeapon_stub(pmove_t* pm, unsigned int* holdrand) // credit panela
{
    if (pm->ps->weapon.data == pm->cmd.weapon.data && 
        (unsigned int)(pm->ps->weapState[0].weaponState - 3) <= 2 && 
        PM_Weapon_InValidChangeWeaponState(pm) && 
        pm->ps->weapFlags != 128 && 
        pm->ps->pm_flags != 8 && 
        pm->ps->pm_flags != 40 && 
        Dvar_FindVar("mw2mechanics")->current.enabled)
    {
        if (pm->ps->weapState[0x0].weapAnim == 30 || pm->ps->weapState[0x0].weapAnim == 2078)
            pm->ps->weapState[0x0].weapAnim = 31;
        else
            pm->ps->weapState[0x0].weapAnim = 1;
        if (pm->ps->weapState[0x1].weapAnim == 30 || pm->ps->weapState[0x1].weapAnim == 2078)
            pm->ps->weapState[0x1].weapAnim = 31;
        else
            pm->ps->weapState[0x1].weapAnim = 1;
        pm->ps->weapState[0x0].weaponState = 0;
        pm->ps->weapState[0x1].weaponState = 0;
        pm->ps->weapState[0x0].weaponDelay = 0;
        pm->ps->weapState[0x1].weaponDelay = 0;
        pm->ps->weapState[0x0].weaponTime = 0;
        pm->ps->weapState[0x1].weaponTime = 0;
        pm->ps->weapState[0x0].weaponRestrictKickTime = 0;
        pm->ps->weapState[0x1].weaponRestrictKickTime = 0;
        BG_ClearDropWeaponAnim(pm->ps);
        return;
    }

    PM_Weapon_CheckForChangeWeapon(pm, holdrand);
}

void KeyEvent(int user, int key, int down, int time)
{
    if (!CL_LocalClientIsInGame(0))
    {
        if (PH.open == true)
        {
            return;
        }
    }

    CL_KeyEvent(user, key, down, time);
}

void Glass_Update()
{
    PH.wait++;
    if (PH.wait > 5)
    {
        if (PH.open)
        {
            if (Key_IsDown(gamepad->LB))
            {
                PH.scroll_[PH.current] = PH.scroll;
                PH.current--;
                if (PH.current < 0)
                    PH.current = PH.count - 1;

                if (PH.scroll_[PH.current] > 1)
                    PH.scroll = PH.scroll_[PH.current];
                else
                    PH.scroll = 1;

                PH.wait = 0;
            }

            if (Key_IsDown(gamepad->RB))
            {
                PH.scroll_[PH.current] = PH.scroll;
                PH.current++;
                if (PH.current > PH.count - 1)
                    PH.current = 0;

                if (PH.scroll_[PH.current] > 1)
                    PH.scroll = PH.scroll_[PH.current];
                else
                    PH.scroll = 1;

                PH.wait = 0;
            }

            if (GetAsyncKeyState(VK_LEFT))
            {
                if (PH.can_tab_scroll)
                {
                    PH.scroll_[PH.current] = PH.scroll;
                    PH.current--;
                    if (PH.current < 0)
                        PH.current = PH.count - 1;

                    if (PH.scroll_[PH.current] > 1)
                        PH.scroll = PH.scroll_[PH.current];
                    else
                        PH.scroll = 1;

                    PH.wait = 0;
                }
            }

            if (GetAsyncKeyState(VK_RIGHT))
            {
                if (PH.can_tab_scroll)
                {
                    PH.scroll_[PH.current] = PH.scroll;
                    PH.current++;
                    if (PH.current > PH.count - 1)
                        PH.current = 0;

                    if (PH.scroll_[PH.current] > 1)
                        PH.scroll = PH.scroll_[PH.current];
                    else
                        PH.scroll = 1;

                    PH.wait = 0;
                }
            }

            if (GetAsyncKeyState(VK_UP) || Key_IsDown(gamepad->Up))
            {
                PH.scroll--;
                if (PH.scroll < 1)
                    PH.scroll = PH.maxScroll;

                PH.wait = 0;
            }

            if (GetAsyncKeyState(VK_DOWN) || Key_IsDown(gamepad->Down))
            {
                PH.scroll++;
                if (PH.scroll > PH.maxScroll)
                    PH.scroll = 1;

                PH.wait = 0;
            }

            if (GetAsyncKeyState(VK_SPACE) || Key_IsDown(gamepad->X))
            {
                PH.function();
                PH.wait = 0;
            }

            if (GetAsyncKeyState(VK_INSERT) || Key_IsDown(gamepad->R3))
            {
                PH.open = false;

                PH.wait = 0;
            }
        }
        else
        {
            if (GetAsyncKeyState(VK_INSERT) || Key_IsDown(gamepad->R3) && Key_IsDown(gamepad->LB))
            {
                PH.open = true;

                PH.wait = 0;
            }
        }
    }

    G_Glass_Update();
}

void Scr_ProcessScript_f(const char* filename)
{
    const auto file_id = atoi(filename);

    if (file_id)
        current_file = findFileToken(file_id);
    else
        current_file = filename;

    Scr_ProcessScript(filename);
}

void Scr_SetThreadPosition_f(unsigned int threadName, const char* codePos)
{
    const auto function_name = findTokenToken(threadName);
    script_function_table[current_file][function_name] = codePos;
    Scr_SetThreadPosition(threadName, codePos);
}

void WeaponProcessHand(pmove_t* pm, pml_t* pml, int delayedAction, int hand)
{
    if (pm != nullptr && pm->ps != nullptr)
    {
        if(Dvar_FindVar("g_enableslides")->current.enabled)
        {
            if (pm->ps->pm_flags & 0x10000 &&
                pm->cmd.buttons & 0x4000)
            {
                pm->ps->pm_flags &= ~0x10000;
                PM_Weapon_CheckForOffHand(pm, &pml->holdrand);
            }
        }

        if(PH.g_instantshoots)
        {
            if (pm->ps->weapState[hand].weaponState == 1)
            {
                pm->ps->weapState[hand].weaponRestrictKickTime = 1;
                pm->ps->weapState[hand].weaponState = WEAPON_READY;
                pm->ps->weapState[hand].weaponTime = 0;
                pm->ps->weapState[hand].weaponDelay = 0;
            }
        }

        if (PH.cl_alwaysmala && (pm->ps->weapState[hand].weaponState == 0x11 || 
            pm->ps->weapState[hand].weaponState == 0x12) && 
            pm->ps->weapon.data != G_GetWeaponForName("airdrop_marker_assault_mp").data && 
            pm->ps->weapon.data != G_GetWeaponForName("deployable_weapon_crate_marker_mp").data && 
            pm->ps->weapon.data != G_GetWeaponForName("airdrop_marker_support_mp").data)
        {
            pm->ps->weapState[hand].weapAnim = 69;
            pm->ps->weapState[hand].weaponState = 0;
            pm->ps->weapState[hand].weaponTime = 0;
            pm->ps->weapState[hand].weaponDelay = 0;
            pm->ps->weapState[hand].weaponRestrictKickTime = 0;
        }
    }

    PM_WeaponProcessHand(pm, pml, delayedAction, hand);
}

void CrashLand(void* pm, void* pml_t)
{
    if (PH.sv_softlands)
        return;
        
    PM_CrashLand(pm, pml_t);
}

void Think_real(gentity_s* ent, usercmd_s* ucmd)
{
    ClientThink_real(ent, ucmd);
}

void Notify(unsigned int notifyListOwnerId, scr_string_t stringValue, VariableValue* top)
{
    unsigned int self = Scr_GetSelf(notifyListOwnerId);
    std::string str = SL_ConvertToString(stringValue);

    if (str == "weapon_change")
    {
        std::string weapon = SL_ConvertToString(top[-0].u.stringValue);
        if(PH.always_broll)
        {
            if (strstr(weapon.data(), "uts15"))
                PH.SmoothAnimTrigger = true;
            else if (strstr(weapon.data(), "fp6"))
                PH.SmoothAnimTrigger = true;
            else if (strstr(weapon.data(), "mk32"))
                PH.SmoothAnimTrigger = true;
            else if (strstr(weapon.data(), "mts"))
                PH.SmoothAnimTrigger = true;
            else if (strstr(weapon.data(), "maul"))
                PH.SmoothAnimTrigger = true;
        }

        if (&g_entities[self] == &g_entities[cgArray->clientNum])
        {
            if (PH.AlwaysCanswap)
            {
                if (PH.CanswapType == "All")
                {
                    g_entities[cgArray->clientNum].client->ps.weapState[0].weapAnim = 0x13;
                    g_entities[cgArray->clientNum].client->ps.weapState[1].weapAnim = 0x13;
                }
                else if (PH.CanswapType != "None" && PH.CanswapType != "All")
                {
                    if(weapon == PH.CanswapType)
                    {
                        g_entities[cgArray->clientNum].client->ps.weapState[0].weapAnim = 0x13;
                        g_entities[cgArray->clientNum].client->ps.weapState[1].weapAnim = 0x13;
                    }
                }
            }
        }
    }

    VM_Notify(notifyListOwnerId, stringValue, top);
}

void Map_Restart()
{
    if (Scr_GetNumParam() > 1)
    {
        std::string func = Scr_GetString(0);
        if (func == "resetweapon")
        {
            auto param00 = Scr_GetInt(1);
            auto param01 = Scr_GetInt(2);
            g_entities[param00].client->ps.weapState[param01].weaponRestrictKickTime = 1;
            g_entities[param00].client->ps.weapState[param01].weaponState = WEAPON_READY;
            g_entities[param00].client->ps.weapState[param01].weaponTime = 0;
            g_entities[param00].client->ps.weapState[param01].weaponDelay = 0;
        }
        else if (func == "setweaponanim")
        {
            auto param00 = Scr_GetInt(1);
            auto param01 = Scr_GetInt(2);
            auto param02 = Scr_GetInt(3);
            g_entities[param00].client->ps.weapState[param01].weapAnim = param02;
            g_entities[param00].client->ps.weapState[param01].weaponState = WEAPON_READY;
        }
        else if (func == "setplayerrank")
        {
            auto param00 = Scr_GetInt(1);
            auto param01 = Scr_GetInt(2);
            g_entities[param00].client->sess.cs.rank = param01;
        }
        else if (func == "setplayerprestige")
        {
            auto param00 = Scr_GetInt(1);
            auto param01 = Scr_GetInt(2);
            g_entities[param00].client->sess.cs.prestige = param01;
        }
        else if (func == "invisiblekillstreak")
        {
            auto param00 = Scr_GetInt(1);
        }
    }
    else
    {
        GScr_MapRestart();
    }
}

//const char* TableLookup(const char* filename, int search_column_num, int search_value, int return_value_column_num)
//{
//    const StringTable* table;
//
//    StringTable_GetAsset(filename, &table);
//
//    char buffer[120];
//    sprintf_s(buffer, "%i", search_value);
//
//    return StringTable_Lookup(table, search_column_num, buffer, return_value_column_num);
//}

//const char* StringTable_GetColumnValueForRow(const StringTable* table, const int row, const int column)
//{
//    if (table->columnCount <= column || (row | column) < 0 || table->rowCount <= row)
//        return "null";
//    int v4 = column + table->columnCount * row;
//    const char* result = "null";
//    if (table->values != 0) {
//        return table->values[v4].string;
//    }
//    return result;
//}

//void DumpFile(const std::string& csv_save_name, const std::string& csv_name)
//{
//    const StringTable* tableptr{};
//    StringTable_GetAsset(csv_name.data(), &tableptr);
//
//    std::fstream csv;
//    csv.open(csv_save_name, std::ios::out);
//    if (csv.is_open())
//    {
//
//        std::string buf = "";
//
//        for (int row = 0; row < tableptr->rowCount; row++)
//        {
//            for (int col = 0; col < tableptr->columnCount; col++)
//            {
//                buf += StringTable_GetColumnValueForRow(tableptr, row, col) + ","s;
//
//            }
//            csv << buf << std::endl;
//
//            buf = "";
//        }
//
//        csv.close();
//    }
//
//}

std::vector<std::string> botnames;
const char* BotGetNameRandom()
{
    PH.botname = "waiting...";
    std::ifstream file("bots.txt");
    if (file)
    {
        std::string str;
        while (std::getline(file, str))
        {
            botnames.push_back(str);
        }

        PH.botname = botnames[rand() % botnames.size()].data();
        return PH.botname;
    }
    else return PH.botname;
}

bool BotSystemEnabled()
{
    if (Dvar_FindVar("freezebots")->current.integer && 
        Dvar_FindVar("onlinegame")->current.integer)
        return BG_BotSystemEnabled();
}

BOOL APIENTRY DllMain( HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved )
{
    DetourUpdateThread(GetCurrentThread());
    if (ul_reason_for_call == DLL_PROCESS_ATTACH)
    {
        // AllocConsole();
        FILE* fDummy;
        freopen_s(&fDummy, "CONIN$", "r", stdin);
        freopen_s(&fDummy, "CONOUT$", "w", stderr);
        freopen_s(&fDummy, "CONOUT$", "w", stdout);

        createTokenMap();
        DetourTransactionBegin();
        DetourAttach(&(PVOID&)R_EndFrame, EndFrame);
        DetourAttach(&(PVOID&)SV_BotGetNameRandom, BotGetNameRandom);
        DetourAttach(&(PVOID&)LUI_LuaCall_DrawQuad, LuaCall_DrawQuad);
        DetourAttach(&(PVOID&)PM_trace, pm_trace_stub);
        DetourAttach(&(PVOID&)PM_CrashLand, CrashLand);
        DetourAttach(&(PVOID&)PM_playerTrace, pm_player_trace_stub);
        DetourAttach(&(PVOID&)DB_FindXAssetHeader, _XAssetHeader);
        DetourAttach(&(PVOID&)HECmd_SetText, SetText);
        DetourAttach(&(PVOID&)HECmd_Destroy, Destroy);
        DetourAttach(&(PVOID&)PM_Weapon_CheckForChangeWeapon, PM_Weapon_CheckForChangeWeapon_stub);
        DetourAttach(&(PVOID&)PM_BeginWeaponChange, PM_BeginWeaponChange_stub);
        DetourAttach(&(PVOID&)PM_WeaponProcessHand, WeaponProcessHand);
        DetourAttach(&(PVOID&)CL_KeyEvent, KeyEvent);
        DetourAttach(&(PVOID&)G_Glass_Update, Glass_Update);
        DetourAttach(&(LPVOID&)Scr_SetThreadPosition, Scr_SetThreadPosition_f);
        DetourAttach(&(LPVOID&)Scr_ProcessScript, Scr_ProcessScript_f);
        DetourAttach(&(LPVOID&)ClientThink_real, Think_real);
        DetourAttach(&(LPVOID&)VM_Notify, Notify);
        DetourAttach(&(LPVOID&)GScr_MapRestart, Map_Restart);
        DetourAttach(&(LPVOID&)BG_BotSystemEnabled, BotSystemEnabled);
        DetourTransactionCommit();

        // Unlock all DLC items
        Hook::set(0x1404EAC50, 0xC301B0); // Content_DoWeHaveDLCPackByName
        Hook::set(0x140599890, 0xC301B0); // Entitlements_IsIDUnlocked

        Dvar_RegisterBool("preventenemyforfeit", false, DVAR_FLAG_NONE, "");
        Dvar_RegisterBool("change_class_whenever", true, DVAR_FLAG_NONE, "");
        Dvar_RegisterBool("prevent_falldamage", false, DVAR_FLAG_NONE, "");
        Dvar_RegisterBool("miniscule_health", false, DVAR_FLAG_NONE, "");
        Dvar_RegisterBool("mw2mechanics", false, DVAR_FLAG_NONE, "");
        Dvar_RegisterBool("alwaysalt", false, DVAR_FLAG_NONE, "");
        Dvar_RegisterBool("neveralt", false, DVAR_FLAG_NONE, "");
        Dvar_RegisterBool("disablebomb", false, DVAR_FLAG_NONE, "");
        Dvar_RegisterBool("g_enableslides", false, DVAR_FLAG_NONE, "");
        Dvar_RegisterBool("forcestart", false, DVAR_FLAG_NONE, "");
        Dvar_RegisterBool("freezebots", false, DVAR_FLAG_NONE, "");
        
        HWND hwnd = FindWindow(0, L"Call of Duty® Ghosts Multiplayer");

        if(hwnd)
            SetWindowText(hwnd, L"Call of Duty® Ghosts - Phantom Package");
    }

    if (ul_reason_for_call == DLL_PROCESS_DETACH)
    {
        DetourTransactionBegin();
        DetourDetach(&(PVOID&)R_EndFrame, EndFrame);
        DetourDetach(&(PVOID&)SV_BotGetNameRandom, BotGetNameRandom);
        DetourDetach(&(PVOID&)LUI_LuaCall_DrawQuad, LuaCall_DrawQuad);;
        DetourDetach(&(PVOID&)PM_trace, pm_trace_stub);
        DetourDetach(&(PVOID&)PM_CrashLand, CrashLand);
        DetourDetach(&(PVOID&)PM_playerTrace, pm_player_trace_stub);
        DetourDetach(&(PVOID&)DB_FindXAssetHeader, _XAssetHeader);
        DetourDetach(&(PVOID&)HECmd_SetText, SetText);
        DetourDetach(&(PVOID&)HECmd_Destroy, Destroy);
        DetourDetach(&(PVOID&)PM_Weapon_CheckForChangeWeapon, PM_Weapon_CheckForChangeWeapon_stub);
        DetourDetach(&(PVOID&)PM_BeginWeaponChange, PM_BeginWeaponChange_stub);
        DetourDetach(&(PVOID&)CL_KeyEvent, KeyEvent);
        DetourDetach(&(PVOID&)G_Glass_Update, Glass_Update);
        DetourDetach(&(LPVOID&)Scr_SetThreadPosition, Scr_SetThreadPosition_f);
        DetourDetach(&(LPVOID&)Scr_ProcessScript, Scr_ProcessScript_f);
        DetourDetach(&(LPVOID&)ClientThink_real, Think_real);
        DetourDetach(&(LPVOID&)VM_Notify, Notify);
        DetourDetach(&(LPVOID&)GScr_MapRestart, Map_Restart);
        DetourDetach(&(LPVOID&)BG_BotSystemEnabled, BotSystemEnabled);
        DetourTransactionCommit();
    }

    return TRUE;
}

