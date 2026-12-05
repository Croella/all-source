#pragma once
static symbol<void()> R_EndFrame { 0x140601AA0 };
static symbol<void(int localclientnumber, int, int, int, int)> IN_Frame { 0x1402BDD20 };

static symbol<int(const char* text, int maxChars, Font_s* font)> R_GetTextWidth { 0x1405DFDB0 };
static symbol<Font_s*(const char* font)> R_RegisterFont { 0x1405DFAC0 };
static symbol<Material*(const char* material)> Material_RegisterHandle { 0x1405F0E20 };
static symbol<void(float x, float y, float width, float height, float s0, float t0, float s1, float t1, float* color, Material* material)> R_AddCmdDrawStretchPic { 0x140600BE0 };
static symbol<void(const char* text, int maxChars, Font_s* font, float x, float y , float scaleX, float scaleY, float rotation, float* color, int style)> R_AddCmdDrawText { 0x140601070 };
static symbol<void*(int localClientNumber)> Scr_GetActivePlacement { 0x1402F6D00 };
static symbol<void(void* activeplacement, float x, float y, float w, float h, float rotation, float* color, Material* material)> CG_DrawRotatedPic { 0x140261270 };

static symbol<StructuredDataDef* (const char* filename, unsigned int maxSize)>StructuredDataDef_GetAsset{ 0x1404E6560 };
static symbol<const char* (unsigned int stringValue)> SL_ConvertToString{ 0x1404317F0 };
static symbol<unsigned int(const char* str)> SL_FindString{ 0x140431A90 };
static symbol<StringTable* (const char* fileName, const StringTable** tablePtr)>StringTable_GetAsset{ 0x1404E6170 };
static symbol<const char* (const StringTable* table, const int row, const int column)> StringTable_GetColumnValueForRow{ 0x1404E61A0 };
static symbol<const char* (const StringTable* table, const int comparisonColumn, const char* value, const int valueColumn)> StringTable_Lookup{ 0x1404E6200 };
static symbol<unsigned int(int)> SL_GetStringForInt{ 0x140431CF0 };
static symbol<bool(int controllerIndex, unsigned int name, int value, StatsGroup statsGroup)> LiveStorage_PlayerDataSetIntByName{ 0x140404730 };
static symbol<bool(std::uint8_t* persistentData, const char* lookupString, int value, std::uint8_t* modifiedFlags, StatsGroup statsGroup)> LiveStorage_PlayerDataSetReservedInt{ 0x140404820 };
static symbol<std::int64_t(std::uint8_t* persistentData, const char* lookupString, const StatsGroup statsGroup)> LiveStorage_PlayerDataGetReservedInt{ 0x140403CF0 };
static symbol<bool(int controllerIndex, const unsigned int* navStrings, int navStringCount, int value, StatsGroup statsGroup)> LiveStorage_PlayerDataSetIntByNameArray{ 0x140404640 };
static symbol<int(int controllerIndex, const unsigned int* navStrings, int navStringCount, StatsGroup statsGroup)> LiveStorage_PlayerDataGetIntByNameArray{ 0x140403B80 };
static symbol<int(int controllerIndex, unsigned int name, StatsGroup statsGroup)> LiveStorage_PlayerDataGetIntByName{ 0x140403C40 };
static symbol<std::uint8_t* (int controllerIndex)>LiveStorage_GetPersistentDataBuffer{ 0x140400170 };
static symbol<void(int controllerIndex)> LiveStorage_StatsWriteNeeded{ 0x1404090E0 };

static symbol<void(float const* quad[2], float* color, Material* material)> LUI_LuaCall_DrawQuad {0x140600A60};

static symbol<void(pmove_t* move, trace_t*, const float*, const float*, const Bounds*, int, int)> PM_playerTrace{0x140225C20};
static symbol<void(const pmove_t* move, trace_t* trace, const float*, const float*, const Bounds*, int, int)> PM_trace{0x140225DB0};

static symbol<XAssetHeader(XAssetType type, const char* name, int allowCreateDefault)> DB_FindXAssetHeader { 0x14031F3A0 };
static symbol<char(int index, const char* val)> SV_SetConfigstring{ 0x140477450 };
static symbol<__int64(const char* name, int start, const unsigned int max, const int create, const char* errormsg)> G_FindConfigstringIndex{ 0x140161F90 };
static symbol<dvar_t* (const char* name)> Dvar_FindVar{ 0x1404ECB60 };
static symbol<void(scr_entref_t entref)> HECmd_SetText{ 0x140397D00 };
static symbol<void(scr_entref_t entref)> HECmd_Destroy{ 0x140398A50 };
static symbol<void(game_hudelem_s* hudelem)> HudElem_Free{ 0x1403D3510 };

static symbol<void(scr_entref_t entref)> HECmd_ClearAllTextAfterHudElem{ 0x140397DC0 };

static symbol<const char* (unsigned int index)> Scr_GetString{ 0x140439160 };

static symbol<void(int localClientNum, const char* text)> Cbuf_AddText{ 0x1403F6B50 };

static symbol<dvar_t* (const char* dvarName, bool value, unsigned int flags, const char* description)> Dvar_RegisterBool{ 0x1404EDD60 };

static symbol<gentity_s* (const char*, unsigned int, unsigned int, unsigned int)> SV_AddBot{ 0x140470920 };
static symbol<void(gentity_s*)> SV_SpawnTestClient{ 0x1404740A0 };
static symbol<bool(int clientNum)> SV_BotIsBot{ 0x140461340 };
static symbol<const char*()> SV_BotGetNameRandom{ 0x140460B80 };
static symbol<void(int clientNum, const char* reason)> SV_KickClientNum{ 0x14046F730 };
static symbol<void(client_t*, const char*, int)> SV_ExecuteClientCommand{ 0x140472430 };

static symbol<void(gentity_s* ent, vec3_t origin)> G_SetOrigin { 0x1403D8860 };

static symbol<void(pmove_t* pm, unsigned int* holdrand)> PM_Weapon_CheckForChangeWeapon { 0x140231830 };
static symbol<bool (const pmove_t* pm)> PM_Weapon_InValidChangeWeaponState { 0x140233E20 };
static symbol<void(panela::playerState_s* ps)> BG_ClearDropWeaponAnim { 0x14020B500 };

static symbol<void(trace_t* results, const float* start, const float* end, int passEntityNum, int contentmask, char* priorityMap)> G_LocationalTrace { 0x14039F810 };

static symbol<void()> G_Glass_Update { 0x140397450 };
static symbol<bool(int localClientNum)> CL_LocalClientIsInGame { 0x1402CFE50 };
static symbol<void(const int clientNum, const char* commandString, const char* notifyString)> Cmd_RegisterNotification { 0x1403F7A90 };
static symbol<void(const char* fileName)> Scr_ProcessScript { 0x1404378C0 };
static symbol<int(int localClientNum)> UI_GetActiveMenu { 0x1404B8D20 };
static symbol<void(unsigned int threadName, const char* codePos)> Scr_SetThreadPosition { 0x14042E360 };



static symbol<void(pmove_t* pm, const Weapon newweapon, bool isNewAlternate, bool quick, unsigned int* holdrand)> PM_BeginWeaponChange { 0x14022E9D0 };
static symbol<void(int entnum, unsigned int classnum, scr_string_t stringValue, unsigned int paramcount)> Scr_NotifyNum { 0x1404397E0 };
static symbol<scr_string_t(const char* str, int user)> SL_GetString { 0x140431C70 };
static symbol<void(int user, int key, int down, int time)> CL_KeyEvent { 0x1402C2CE0 };
static symbol<void()> Scr_ClearOutParams { 0x140438600 };
static symbol<unsigned int(unsigned int threadId)> Scr_GetSelf { 0x140436F10 };
static symbol<void(unsigned int notifyListOwnerId, scr_string_t stringValue, VariableValue* top)> VM_Notify { 0x14043D9B0 };
static symbol<ChildVariableValue* (unsigned int parentId, unsigned int id)> GetVariableValueAddress { 0x140433E90 };
static symbol<unsigned int(unsigned int parentId, unsigned int id)> GetVariable { 0x140433DB0 };
static symbol<unsigned int (unsigned int localId, const char* pos, unsigned int paramcount)> VM_Execute { 0x14043A280 };
static symbol<void(const float* value)> Scr_AddVector { 0x1404383A0 };
static symbol<void()> GScr_MapRestart { 0x1403CBAF0 };
static symbol<unsigned int(unsigned int index)> Scr_GetInt { 0x140438E10 };
static symbol<int()> Scr_GetNumParam { 0x140438EC0 };
static symbol<bool(const playerState_s* ps, PlayerHandIndex hand, const unsigned __int8 pmoveHandler)> PM_Weapon_IsInInterruptibleState { 0x140234040 };
static symbol<void(pmove_t* pm, pml_t* pml)> PM_MeleeChargeCatchupVelocity { 0x140222B40 };
static symbol<void(pmove_t* pm, pml_t* pml, int delayedAction)> PM_Weapon_OffHandStart { 0x140235E80 };
static symbol<void(pmove_t* pm, pml_t* pml, panela::playerState_s* ps)> PM_Weapon_OffHandHold { 0x140235510 };
static symbol<void(pmove_t* pm, unsigned int* holdrand)> PM_Weapon_CheckForOffHand { 0x140231F80 };
static symbol<void(pmove_t* pm, pml_t* pml)> PM_MeleeChargeStart { 0x140222F60 };
static symbol<void(pmove_t* pm)> PM_MeleeApplyInitialVelocity { 0x140222990 };

static symbol<void(int localClientNum, int controllerIndex, const char* text)> Cmd_ExecuteSingleCommand{ 0x1403F7680 };
static symbol<bool()> BG_BotSystemEnabled{ 0x140217020 };
static symbol<void(PartyData* party, PartyActiveClient* mainActiveClient)> PartyHost_Frame{ 0x1402E71C0 };
static symbol<void(PartyData* party)> PartyMigrate_StopMigration{ 0x1402F3D20 };
static symbol<void(PartyActiveClient* mainActiveClient, const char* map, const char* gametype)> PartyHost_HostPreloadMap{ 0x1402E7E90 };
static symbol<void(int localClientNum, const char* map, bool mapIsPreloaded, bool migrate)> SV_StartMapForParty{ 0x1404702F0 };


// cba to convert
typedef void(*Scr_AddObject_t)(int value);
typedef void(*Scr_AddEntity_t)(gentity_s* value);
typedef void(*Scr_AddHudElem_t)(game_hudelem_s* value);
typedef void(*Scr_AddEntityNum_t)(int entnum, ClassNum classnum);
typedef void(*Scr_AddUndefined_t)();
typedef void(*Scr_AddVector_t)(const float* value);
typedef __int64(*Scr_GetEntityId_t)(int entnum, unsigned int classnum);
typedef void(*AddRefToObject_t)(unsigned int id);
typedef void(*RemoveRefToObject_t)(unsigned int id);
typedef unsigned int(*AllocThread_t)(unsigned int id);
typedef void(*Scr_NotifyLevel_t)(scr_string_t stringvalue, int param);
typedef void(*Scr_AddString_t)(const char* string);
typedef void(*Scr_AddInt_t)(int integer);
typedef void(*Scr_AddFloat_t)(float f);
typedef void(*PM_WeaponProcessHand_t)(void* pm, pml_t* pml, int delayedAction, int hand);
typedef void(*PM_CrashLand_t)(void*, void*);
typedef Weapon(*G_GetWeaponForName_t)(const char* weapon);
typedef void(*ClientThink_real_t)(gentity_s* ent, usercmd_s* ucmd);

static Scr_AddObject_t Scr_AddObject = Scr_AddObject_t(0x140438160);
static Scr_AddEntity_t Scr_AddEntity = Scr_AddEntity_t(0x1403D3480);
static Scr_AddHudElem_t Scr_AddHudElem = Scr_AddHudElem_t(0x1403D3490);
static Scr_AddEntityNum_t Scr_AddEntityNum = Scr_AddEntityNum_t(0x140437F60);
static Scr_AddUndefined_t Scr_AddUndefined = Scr_AddUndefined_t(0x1404382C0);
static Scr_GetEntityId_t Scr_GetEntityId = Scr_GetEntityId_t(0x140436D60);
static Scr_AddString_t Scr_AddString = Scr_AddString_t(0x1404381D0);
static Scr_AddInt_t Scr_AddInt = Scr_AddInt_t(0x140437E70);
static Scr_AddFloat_t Scr_AddFloat = Scr_AddFloat_t(0x140438000);
static AddRefToObject_t AddRefToObject = AddRefToObject_t(0x1404326D0);
static AllocThread_t AllocThread = AllocThread_t(0x1404329B0);
static RemoveRefToObject_t RemoveRefToObject = RemoveRefToObject_t(0x140433FB0);
static Scr_NotifyLevel_t Scr_NotifyLevel = Scr_NotifyLevel_t(0x1404397D0);
static PM_WeaponProcessHand_t PM_WeaponProcessHand = PM_WeaponProcessHand_t(0x140230BE0);
static PM_CrashLand_t PM_CrashLand = PM_CrashLand_t(0x140220000);
static G_GetWeaponForName_t G_GetWeaponForName = G_GetWeaponForName_t(0x1403DA060);
static ClientThink_real_t ClientThink_real = ClientThink_real_t(0x1403832E0);
