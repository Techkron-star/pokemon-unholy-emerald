/* Injected only into an isolated test ROM; never linked into the deliverable. */
#include "global.h"
#include "unholy_enchantments.h"
#include "unholy_equipment.h"
#include "unholy_save.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "battle.h"
#include "battle_controllers.h"
#include "gear.h"
#include "item.h"
#include "event_data.h"
#include "malloc.h"
extern u8 __iwram_start[], __iwram_lma[], __iwram_end[];
extern u8 __ewram_start[], __ewram_lma[], __ewram_end[];
#define CHECK(condition) do { *(volatile u32 *)0x40150000 = __LINE__; if (!(condition)) return __LINE__; } while (0)

u32 Enchantment_ArmFixture(void)
{
    // Synthetic entry must perform CRT data/code relocation before native
    // inventory services call the fast IWRAM copier or the ordinary heap.
    const volatile u8 *src = __iwram_lma;
    for (volatile u8 *dst = __iwram_start; dst < __iwram_end;) *dst++ = *src++;
    src = __ewram_lma;
    for (volatile u8 *dst = __ewram_start; dst < __ewram_end;) *dst++ = *src++;
    InitHeap(gHeap, HEAP_SIZE);
    gSaveBlock1Ptr = (void *)0x40100000;
    gSaveBlock2Ptr = (void *)0x40110000;
    gSaveBlock3Ptr = (void *)0x40120000;
    gPokemonStoragePtr = (void *)0x40130000;
    gBattleStruct = (void *)0x40140000;
    memset(gSaveBlock1Ptr, 0, sizeof(*gSaveBlock1Ptr));
    memset(gSaveBlock2Ptr, 0, sizeof(*gSaveBlock2Ptr));
    memset(gSaveBlock3Ptr, 0, sizeof(*gSaveBlock3Ptr));
    memset(gPokemonStoragePtr, 0, sizeof(*gPokemonStoragePtr));
    memset(gBattleStruct, 0, sizeof(*gBattleStruct));
    memset(gParties, 0, sizeof(gParties));
    gMain.inBattle = FALSE;
    UnholySave4_Reset(); UnholySave5_Reset(); SetBagItemsPointers(); ClearBag();
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    *(volatile u32 *)0x40150000 = __LINE__;
    CreateMonWithIVs(mon, SPECIES_TREECKO, 20, 0x12345678, OTID_STRUCT_PRESET(0xAABBCCDD), 20);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    u16 item = ITEM_LEFTOVERS;
    SetMonData(mon, MON_DATA_HELD_ITEM, &item); Gear_SetEquipped(mon, GEAR_SKI_MASK);
    struct Pokemon before = *mon;
    CHECK(AddBagItem(ITEM_RUNE_KINDNESS, 1));
    CHECK(GetItemDisplayPocket(ITEM_RUNE_KINDNESS) == POCKET_GEARS);
    CHECK(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_KINDNESS) == ENCHANT_EQUIP_OK);
    CHECK(Enchantment_GetEquipped(mon) == ENCHANTMENT_KINDNESS);
    gSpecialVar_0x8004 = 0; CHECK(Enchantment_SelectedTradeHasRune());
    CHECK(!memcmp(&before, mon, sizeof(*mon)));
    CHECK(Enchantment_AdjustExp(mon, 1000, 25) == 1250);
    CHECK(!CheckBagHasItem(ITEM_RUNE_KINDNESS, 1));
    CHECK(GetMonData(mon, MON_DATA_HELD_ITEM) == ITEM_LEFTOVERS);
    CHECK(Gear_GetEquipped(mon) == GEAR_SKI_MASK);
    // Real encrypted BoxPokemon -> PC -> party, not a host codec stand-in.
    gPokemonStoragePtr->boxes[2][7] = mon->box; ZeroMonData(mon);
    BoxMonToMon(&gPokemonStoragePtr->boxes[2][7], mon);
    ZeroBoxMonData(&gPokemonStoragePtr->boxes[2][7]);
    CHECK(Enchantment_GetEquipped(mon) == ENCHANTMENT_KINDNESS);
    gPokemonStoragePtr->boxes[3][8] = mon->box;
    CHECK(Enchantment_GetEquipped(mon) == ENCHANTMENT_NONE);
    CHECK(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_WRATH) == ENCHANT_EQUIP_AMBIGUOUS);
    ZeroBoxMonData(&gPokemonStoragePtr->boxes[3][8]);
    CHECK(AddBagItem(ITEM_RUNE_SLOTH, 1));
    struct UnholyEquipmentPlan plan;
    CHECK(UnholyEquipment_Prepare(0, UNHOLY_SLOT_ENCHANTMENT, ITEM_RUNE_SLOTH, &plan) == UNHOLY_EQUIP_OK);
    CHECK(UnholyEquipment_Apply(&plan) == UNHOLY_EQUIP_OK);
    CHECK(CheckBagHasItem(ITEM_RUNE_KINDNESS, 1));
    CHECK(UnholyEquipment_Apply(&plan) == UNHOLY_EQUIP_CHANGED);
    u32 hp = 1; SetMonData(mon, MON_DATA_HP, &hp); VarSet(VAR_ENCHANTMENT_STEPS, 0);
    for (u32 i = 0; i < 49; i++) Enchantment_FieldStep();
    CHECK(GetMonData(mon, MON_DATA_HP) == 1);
    Enchantment_FieldStep();
    CHECK(GetMonData(mon, MON_DATA_HP) == 1 + max(1, GetMonData(mon, MON_DATA_MAX_HP) * 5 / 100));
    CHECK(AddBagItem(ITEM_RUNE_WRATH, 1));
    CHECK(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_WRATH) == ENCHANT_EQUIP_OK);
    gBattlersCount = 2; gBattleTypeFlags = 0; gAbsentBattlerFlags = 0;
    gBattlerPositions[0] = B_POSITION_PLAYER_LEFT; gBattlerPositions[1] = B_POSITION_OPPONENT_LEFT;
    gBattlerPartyIndexes[0] = 0; gBattlerPartyIndexes[1] = 0;
    gBattleMons[0].hp = 50; gBattleMons[0].maxHP = 100;
    CHECK(Enchantment_GetAttackPercent(0) == 107);
    CHECK(Enchantment_GetAttackPercent(0) == 107);
    CHECK(Enchantment_GetBattler(1) == ENCHANTMENT_NONE);
    // Exercise the real damage modifier pipeline, including its AI preview path.
    gBattleMons[0].species = gBattleMons[1].species = SPECIES_TREECKO;
    gBattleMons[0].types[0] = gBattleMons[1].types[0] = TYPE_GRASS;
    gBattleMons[0].types[1] = gBattleMons[1].types[1] = TYPE_GRASS;
    struct DamageContext ctx = {.battlerAtk = 0, .battlerDef = 1, .move = MOVE_TACKLE,
        .moveType = TYPE_NORMAL, .typeEffectivenessModifier = UQ_4_12(1.0), .aiCalc = TRUE};
    gBattleMons[0].hp = 100;
    s32 fullHpDamage = ApplyModifiersAfterDmgRoll(&ctx, 10000);
    gBattleMons[0].hp = 50;
    s32 wrathDamage = ApplyModifiersAfterDmgRoll(&ctx, 10000);
    CHECK(wrathDamage > fullHpDamage && wrathDamage < fullHpDamage * 108 / 100);
    CHECK(ApplyModifiersAfterDmgRoll(&ctx, 10000) == wrathDamage);
    ctx.move = MOVE_DRAGON_RAGE;
    CHECK(DoFixedDamageMoveCalc(&ctx) == 40);

    CHECK(AddBagItem(ITEM_RUNE_PATIENCE, 1));
    CHECK(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_PATIENCE) == ENCHANT_EQUIP_OK);
    memset(gBattleStruct, 0, sizeof(*gBattleStruct));
    CHECK(Enchantment_GetDefensePercent(0) == 100);
    // A selected status move cancelled by sleep must not grant the stance.
    gBattleResources = (void *)0x40160000;
    memset(gBattleResources, 0, sizeof(*gBattleResources));
    gBattleResources->battleScriptsStack = (void *)0x40162000;
    gBattleResources->battleCallbackStack = (void *)0x40163000;
    gBattleMons[0].moves[0] = MOVE_GROWL;
    gBattleMons[0].status1 = STATUS1_SLEEP_TURN(2);
    gBattleMons[1].hp = gBattleMons[1].maxHP = 100;
    gChosenMoveByBattler[0] = MOVE_GROWL;
    gBattlerByTurnOrder[0] = 0; gCurrentTurnActionNumber = 0;
    gCurrentActionFuncId = B_ACTION_USE_MOVE;
    HandleAction_UseMove();
    CHECK(gCurrentMove == MOVE_GROWL && Enchantment_GetDefensePercent(0) == 100);
    // Only an actual post-canceller announcement activates status protection.
    const u8 announce[] = {B_SCR_OP_PRINTATTACKSTRING};
    gBattleMons[0].status1 = 0; gBattleControllerExecFlags = 0;
    gBattlescriptCurrInstr = announce;
    gBattleScriptingCommandsTable[B_SCR_OP_PRINTATTACKSTRING]();
    CHECK(Enchantment_GetDefensePercent(0) == 90);
    Enchantment_OnMoveUsed(0, MOVE_GROWL); CHECK(Enchantment_GetDefensePercent(0) == 90);
    gBattleStruct->paladinTurnSerial++; CHECK(Enchantment_GetDefensePercent(0) == 100);
    Enchantment_OnConcentration(0); CHECK(Enchantment_GetDefensePercent(0) == 90);
    Enchantment_OnMoveUsed(0, MOVE_FOCUS_PUNCH); CHECK(Enchantment_GetDefensePercent(0) == 100);
    gProtectStructs[0].chargingTurn = TRUE; CHECK(Enchantment_GetDefensePercent(0) == 90);
    gProtectStructs[0].chargingTurn = FALSE;
    CHECK(AddBagItem(ITEM_RUNE_GREED, 1));
    CHECK(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_GREED) == ENCHANT_EQUIP_OK);
    memset(gBattleStruct, 0, sizeof(*gBattleStruct));
    gBattleMons[1].hp = 0;
    Enchantment_OnOpponentFainted(1); Enchantment_OnOpponentFainted(1);
    CHECK(Enchantment_AdjustMoney(1000) == 1080);
    hp = 0; SetMonData(mon, MON_DATA_HP, &hp); CHECK(Enchantment_AdjustMoney(1000) == 1000);
    CHECK(UnholySave4_Validate(&gSaveBlock3Ptr->unholySave4));
    gSaveBlock3Ptr->unholySave4.payload[UNHOLY_SAVE4_ENCHANTMENT_OFFSET] ^= 1;
    CHECK(Enchantment_GetEquipped(mon) == ENCHANTMENT_NONE);
    CHECK(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_WRATH) == ENCHANT_EQUIP_STORAGE);
    return 0;
}

#include "unholy_summary_ui.h"
#include "pokemon_summary_screen.h"
#include "main_menu.h"
u32 Enchantment_ArmUiFixture(void)
{
    // Called only after a real native New Game has established the UI runtime.
    gMain.inBattle = FALSE;
    UnholySave4_Reset(); UnholySave5_Reset();
    SetBagItemsPointers(); ClearBag();
    memset(gParties[B_TRAINER_PLAYER], 0, sizeof(gParties[B_TRAINER_PLAYER]));
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    CreateMonWithIVs(mon, SPECIES_TREECKO, 20, 0x12345678, OTID_STRUCT_PRESET(0xAABBCCDD), 20);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    gSaveBlock2Ptr->optionsLanguageSpanish = TRUE;
    for (u32 i = 1; i < ENCHANTMENT_COUNT; i++) AddBagItem(Enchantment_ToItem(i), 1);
    if (Enchantment_TryEquipFromBag(mon, ITEM_RUNE_KINDNESS) != ENCHANT_EQUIP_OK) return 0;
    AddBagItem(ITEM_RUNE_KINDNESS, 1);
    return UnholySummary_TryOpen(SUMMARY_MODE_NORMAL, gParties[B_TRAINER_PLAYER], 0, 0, CB2_InitMainMenu);
}

u32 Enchantment_ArmUiCurrent(void)
{
    return Enchantment_GetEquipped(&gParties[B_TRAINER_PLAYER][0]);
}
