#include "global.h"
#include "unholy_enchantments.h"
#include "unholy_equipment.h"
#include "unholy_save.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "battle.h"
#include "battle_controllers.h"
#include "gear.h"
#include "main.h"
#include "item.h"
#include "menu_helpers.h"
#include <assert.h>
#include <stdio.h>

static struct SaveBlock1 sSave1;
static struct SaveBlock2 sSave2;
static struct SaveBlock3 sSave3;
static struct PokemonStorage sStorage;
static struct BattleStruct sBattle;
struct SaveBlock1 *gSaveBlock1Ptr = &sSave1;
struct SaveBlock2 *gSaveBlock2Ptr = &sSave2;
struct SaveBlock3 *gSaveBlock3Ptr = &sSave3;
struct PokemonStorage *gPokemonStoragePtr = &sStorage;
struct BattleStruct *gBattleStruct = &sBattle;
struct Main gMain;
struct Pokemon gParties[MAX_BATTLE_TRAINERS][PARTY_SIZE];
u8 gPartiesCount[MAX_BATTLE_TRAINERS];
struct BattlePokemon gBattleMons[MAX_BATTLERS_COUNT];
struct ProtectStruct gProtectStructs[MAX_BATTLERS_COUNT];
u32 gBattleTypeFlags;
u8 gBattlersCount, gBattlerPositions[MAX_BATTLERS_COUNT], gAbsentBattlerFlags;
u16 gBattlerPartyIndexes[MAX_BATTLERS_COUNT], gLockedMoves[MAX_BATTLERS_COUNT];
struct BagPocket gBagPockets[POCKETS_COUNT];
static u16 sInventory[ITEMS_COUNT], sSteps;
u16 gSpecialVar_0x8004;
struct BoxPokemon *GetSelectedBoxMonFromPcOrParty(void) { return &gParties[0][gSpecialVar_0x8004].box; }
static bool32 sFullBag, sCofradia;
const struct MoveInfo gMovesInfo[MOVES_COUNT_ALL] = {[MOVE_SOLAR_BEAM] = {.effect = EFFECT_SOLAR_BEAM}};
const struct BattleMoveEffect gBattleMoveEffects[NUM_BATTLE_MOVE_EFFECTS] = {[EFFECT_SOLAR_BEAM] = {.twoTurnEffect = TRUE}};

void AssertfCrashScreen(const void *return0, const char *fmt, ...) { assert(0); }

// Native services are deterministic boundaries, not copies of rune logic.
u32 GetBoxMonData2(struct BoxPokemon *box, s32 field)
{
    if (field == MON_DATA_SPECIES) return box->hasSpecies ? SPECIES_TREECKO : SPECIES_NONE;
    assert(0); return 0;
}
u32 GetMonData2(struct Pokemon *mon, s32 field)
{
    switch (field) {
    case MON_DATA_LEVEL: return mon->level;
    case MON_DATA_SPECIES: return mon->box.hasSpecies ? SPECIES_TREECKO : SPECIES_NONE;
    case MON_DATA_IS_EGG: return mon->box.isEgg;
    case MON_DATA_SANITY_IS_BAD_EGG: return mon->box.isBadEgg;
    case MON_DATA_HP: return mon->hp;
    case MON_DATA_MAX_HP: return mon->maxHP;
    case MON_DATA_HELD_ITEM: return mon->box.secure.substructs[0].type0.heldItem;
    case MON_DATA_GEAR: return mon->box.secure.substructs[1].type1.gear;
    default: assert(0); return 0;
    }
}
void SetMonData(struct Pokemon *mon, s32 field, const void *value)
{
    if (field == MON_DATA_HP) { mon->hp = *(const u16 *)value; return; }
    if (field == MON_DATA_HELD_ITEM) { mon->box.secure.substructs[0].type0.heldItem = *(const u16 *)value; return; }
    assert(0);
}
bool32 IsValidForBattle(struct Pokemon *mon) { return mon->box.hasSpecies && !mon->box.isEgg && !mon->box.isBadEgg && mon->hp; }
bool32 CheckBagHasItem(enum Item item, u16 count) { return item > ITEM_NONE && item < ITEMS_COUNT && sInventory[item] >= count; }
bool32 RemoveBagItem(enum Item item, u16 count) { if (!CheckBagHasItem(item, count)) return FALSE; sInventory[item] -= count; return TRUE; }
bool32 AddBagItem(enum Item item, u16 count) { if (sFullBag && !sInventory[item]) return FALSE; sInventory[item] += count; return TRUE; }
u16 VarGet(u16 var) { assert(var == VAR_ENCHANTMENT_STEPS); return sSteps; }
bool8 VarSet(u16 var, u16 value) { assert(var == VAR_ENCHANTMENT_STEPS); sSteps = value; return TRUE; }
bool32 CofradiaBattleActive(void) { return sCofradia; }
enum BattleTrainer GetBattlerTrainer(enum BattlerId battler) { return (gBattlerPositions[battler] & BIT_SIDE) ? B_TRAINER_OPPONENT_A : B_TRAINER_PLAYER; }
enum DamageCategory GetBattleMoveCategory(enum Move move) { return move == MOVE_GROWL ? DAMAGE_CATEGORY_STATUS : DAMAGE_CATEGORY_PHYSICAL; }
enum Gear Gear_FromItem(enum Item item) { return item == ITEM_GEAR_SKI_MASK ? GEAR_SKI_MASK : GEAR_NONE; }
enum Item Gear_ToItem(enum Gear gear) { return gear == GEAR_SKI_MASK ? ITEM_GEAR_SKI_MASK : ITEM_NONE; }
enum Gear Gear_GetEquipped(struct Pokemon *mon) { return mon->box.secure.substructs[1].type1.gear; }
void Gear_SetEquipped(struct Pokemon *mon, enum Gear gear) { mon->box.secure.substructs[1].type1.gear = gear; }
enum GearEquipResult Gear_TryEquipFromBag(struct Pokemon *mon, enum Item item) { assert(0); return GEAR_EQUIP_NOT_GEAR; }
bool8 ItemIsMail(enum Item item) { return item == ITEM_ORANGE_MAIL; }
u8 GetItemImportance(enum Item item) { return Enchantment_FromItem(item) || Gear_FromItem(item); }
enum Pocket GetItemPocket(enum Item item) { return GetItemImportance(item) ? POCKET_KEY_ITEMS : POCKET_ITEMS; }
bool8 IsHoldingItemAllowed(enum Item item) { return !GetItemImportance(item); }
struct ItemSlot BagPocket_GetSlotData(struct BagPocket *pocket, u32 slot) { return pocket->itemSlots[slot]; }

static void MakeMon(struct Pokemon *mon, u32 identity)
{
    memset(mon, 0, sizeof(*mon)); mon->box.hasSpecies = TRUE;
    mon->box.personality = identity; mon->box.otId = 0xAABBCCDD;
    mon->level = 20; mon->hp = 100; mon->maxHP = 100;
    mon->box.secure.substructs[0].type0.heldItem = ITEM_LEFTOVERS;
    mon->box.secure.substructs[1].type1.gear = GEAR_SKI_MASK;
}
static void Reset(void)
{
    memset(&sSave1, 0, sizeof(sSave1)); memset(&sSave3, 0, sizeof(sSave3));
    memset(&sStorage, 0, sizeof(sStorage)); memset(gParties, 0, sizeof(gParties));
    memset(sInventory, 0, sizeof(sInventory)); memset(&sBattle, 0, sizeof(sBattle));
    memset(gBattleMons, 0, sizeof(gBattleMons)); memset(gProtectStructs, 0, sizeof(gProtectStructs));
    gMain.inBattle = FALSE; gBattleTypeFlags = 0; gAbsentBattlerFlags = 0;
    sSteps = 0; sFullBag = sCofradia = FALSE; gBattlersCount = 4;
    for (u32 i = 0; i < 4; i++) { gBattlerPositions[i] = i; gBattlerPartyIndexes[i] = i / 2; gBattleMons[i].hp = gBattleMons[i].maxHP = 100; }
    MakeMon(&gParties[0][0], 1); MakeMon(&gParties[0][1], 2); gPartiesCount[0] = 2;
    UnholySave4_Reset();
}
static void Equip(struct Pokemon *mon, enum Enchantment rune)
{
    enum Item item = Enchantment_ToItem(rune); if (item) sInventory[item]++;
    assert(Enchantment_TryEquipFromBag(mon, item) == ENCHANT_EQUIP_OK);
    assert(Enchantment_GetEquipped(mon) == rune);
}
static void CatalogList(void)
{
    Reset();
    struct ItemSlot items[] = {{ITEM_RUNE_WRATH, 1}, {ITEM_GEAR_SKI_MASK, 1}, {ITEM_LEFTOVERS, 1}};
    gBagPockets[0].itemSlots = items; gBagPockets[0].capacity = 3;
    sInventory[ITEM_RUNE_WRATH] = sInventory[ITEM_GEAR_SKI_MASK] = sInventory[ITEM_LEFTOVERS] = 1;
    u16 list[4] = {0};
    assert(UnholyEquipment_List(UNHOLY_SLOT_ENCHANTMENT, list, 4) == 2 && list[1] == ITEM_RUNE_WRATH);
    assert(UnholyEquipment_List(UNHOLY_SLOT_GEAR, list, 4) == 2 && list[1] == ITEM_GEAR_SKI_MASK);
    assert(UnholyEquipment_List(UNHOLY_SLOT_ITEM, list, 4) == 2 && list[1] == ITEM_LEFTOVERS);
    memset(gBagPockets, 0, sizeof(gBagPockets));
    puts("PASS catalog: rune, artifact and held-item lists remain separate");
}
static void StorageAndEquipment(void)
{
    Reset(); struct Pokemon *mon = &gParties[0][0], before = *mon;
    struct SaveBlock4 saveBefore = sSave3.unholySave4;
    assert(Enchantment_GetEquipped(mon) == ENCHANTMENT_NONE);
    assert(!memcmp(&saveBefore, &sSave3.unholySave4, sizeof(saveBefore)));
    assert(Enchantment_FromItem(ITEM_LEFTOVERS) == ENCHANTMENT_NONE);
    for (u32 i = 1; i < ENCHANTMENT_COUNT; i++) assert(Enchantment_FromItem(Enchantment_ToItem(i)) == i);
    assert(Enchantment_ToItem(65537) == ITEM_NONE);
    Equip(mon, ENCHANTMENT_WRATH); assert(!memcmp(mon, &before, sizeof(*mon)));
    gSpecialVar_0x8004 = 0; assert(Enchantment_SelectedTradeHasRune());
    gSpecialVar_0x8004 = PARTY_SIZE; assert(!Enchantment_SelectedTradeHasRune());
    gSpecialVar_0x8004 = 0;
    Equip(mon, ENCHANTMENT_KINDNESS); assert(sInventory[ITEM_RUNE_WRATH] == 1);
    memset(&sStorage.unholySave5, 0xFF, sizeof(sStorage.unholySave5));
    assert(Enchantment_GetEquipped(mon) == ENCHANTMENT_KINDNESS);
    assert(sStorage.unholySave5.magic == UINT32_MAX); // read does not initialize legacy erased data
    sStorage.unholySave5.magic = 0xDEADBEEF;
    assert(Enchantment_GetEquipped(mon) == ENCHANTMENT_NONE);
    memset(&sStorage.unholySave5, 0, sizeof(sStorage.unholySave5));
    assert(Enchantment_AdjustExp(mon, 100, 25) == 125);
    assert(Enchantment_AdjustExp(mon, 100, 20) == 100);
    assert(Enchantment_AdjustExp(mon, 100, 10) == 100);
    assert(Enchantment_AdjustExp(mon, UINT32_MAX, 100) == UINT32_MAX);
    // Save/load + PC movement + daycare + fusion all retain the same identity.
    struct SaveBlock3 saved = sSave3; sSave3 = saved;
    sStorage.boxes[4][7] = mon->box; memset(mon, 0, sizeof(*mon));
    struct Pokemon moved = before; assert(Enchantment_GetEquipped(&moved) == ENCHANTMENT_KINDNESS);
    sSave1.daycare.mons[0].mon = sStorage.boxes[4][7]; memset(&sStorage.boxes[4][7], 0, sizeof(struct BoxPokemon));
    assert(Enchantment_GetEquipped(&moved) == ENCHANTMENT_KINDNESS);
    sStorage.fusions[0] = moved; memset(&sSave1.daycare.mons[0].mon, 0, sizeof(struct BoxPokemon));
    assert(Enchantment_GetEquipped(&moved) == ENCHANTMENT_KINDNESS);
    *mon = moved; assert(Enchantment_GetEquipped(mon) == ENCHANTMENT_NONE); // ambiguous clone
    sInventory[ITEM_RUNE_SLOTH] = 2;
    assert(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_SLOTH) == ENCHANT_EQUIP_AMBIGUOUS);
    memset(&sStorage.fusions[0], 0, sizeof(struct Pokemon));
    sFullBag = TRUE; // Old rune cannot return; incoming rune already exists.
    assert(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_SLOTH) == ENCHANT_EQUIP_BAG_FULL);
    assert(sInventory[ITEM_RUNE_SLOTH] == 2 && Enchantment_GetEquipped(mon) == ENCHANTMENT_KINDNESS);
    sFullBag = FALSE;
    struct UnholyEquipmentPlan plan;
    assert(UnholyEquipment_Prepare(0, UNHOLY_SLOT_ITEM, ITEM_RUNE_SLOTH, &plan) == UNHOLY_EQUIP_INVALID);
    assert(UnholyEquipment_Prepare(0, UNHOLY_SLOT_GEAR, ITEM_RUNE_SLOTH, &plan) == UNHOLY_EQUIP_INVALID);
    assert(UnholyEquipment_Prepare(0, UNHOLY_SLOT_ENCHANTMENT, ITEM_RUNE_SLOTH, &plan) == UNHOLY_EQUIP_OK);
    assert(UnholyEquipment_Apply(&plan) == UNHOLY_EQUIP_OK);
    assert(UnholyEquipment_Apply(&plan) == UNHOLY_EQUIP_CHANGED);
    assert(!memcmp(mon, &before, sizeof(*mon)));
    assert(UnholyEquipment_Prepare(0, UNHOLY_SLOT_ENCHANTMENT, ITEM_RUNE_WRATH, &plan) == UNHOLY_EQUIP_OK);
    Equip(mon, ENCHANTMENT_PATIENCE);
    assert(UnholyEquipment_Apply(&plan) == UNHOLY_EQUIP_CHANGED); // registry changed, bytes did not
    Equip(mon, ENCHANTMENT_NONE); assert(sInventory[ITEM_RUNE_PATIENCE] == 1);
    assert(!Enchantment_SelectedTradeHasRune());
    assert(UnholySave4_Validate(&sSave3.unholySave4));
    sSave3.unholySave4.payload[UNHOLY_SAVE4_ENCHANTMENT_OFFSET] ^= 1;
    saveBefore = sSave3.unholySave4;
    assert(Enchantment_GetEquipped(mon) == ENCHANTMENT_NONE);
    assert(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_WRATH) == ENCHANT_EQUIP_STORAGE);
    assert(!memcmp(&saveBefore, &sSave3.unholySave4, sizeof(saveBefore)));
    puts("PASS equipment: independent slot, one rune, exchange rollback, confirmation race, clone refusal, PC/daycare/fusion/save identity and CRC");
}
static void CapacityAndUnknown(void)
{
    Reset(); struct Pokemon *mon = &gParties[0][0];
    for (u32 i = 0; i < ENCHANTMENT_SAVE_CAPACITY; i++) {
        MakeMon(mon, 100+i); Equip(mon, ENCHANTMENT_KINDNESS);
        sStorage.boxes[0][i] = mon->box; memset(mon, 0, sizeof(*mon));
    }
    MakeMon(mon, 1000); sInventory[ITEM_RUNE_WRATH] = 1;
    struct SaveBlock4 before = sSave3.unholySave4;
    assert(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_WRATH) == ENCHANT_EQUIP_STORAGE);
    assert(sInventory[ITEM_RUNE_WRATH] == 1 && !memcmp(&before, &sSave3.unholySave4, sizeof(before)));
    // Released identities are reclaimable; never manufacture their old rune.
    memset(&sStorage.boxes[0][0], 0, sizeof(struct BoxPokemon));
    assert(Enchantment_TryEquipFromBag(mon, ITEM_RUNE_WRATH) == ENCHANT_EQUIP_OK);
    assert(!sInventory[ITEM_RUNE_KINDNESS]);
    sStorage.boxes[0][0] = mon->box;
    memset(mon, 0, sizeof(*mon)); mon->box = sStorage.boxes[0][1]; memset(&sStorage.boxes[0][1], 0, sizeof(struct BoxPokemon));
    mon->hp = mon->maxHP = 100; Equip(mon, ENCHANTMENT_NONE); Equip(mon, ENCHANTMENT_WRATH);
    sSave3.unholySave4.payload[UNHOLY_SAVE4_ENCHANTMENT_OFFSET + 4] = 2; UnholySave4_Commit();
    before = sSave3.unholySave4;
    assert(Enchantment_TryEquipFromBag(mon, ITEM_NONE) == ENCHANT_EQUIP_STORAGE);
    assert(!memcmp(&before, &sSave3.unholySave4, sizeof(before)));
    puts("PASS bounded storage: no eviction, reclaim removal/released identities without item minting, future record preserved");
}
static void Field(void)
{
    Reset(); Equip(&gParties[0][0], ENCHANTMENT_SLOTH); Equip(&gParties[0][1], ENCHANTMENT_SLOTH);
    gParties[0][0].hp = 30; gParties[0][1].hp = 99;
    MakeMon(&gParties[0][2], 3); gParties[0][2].hp = 0;
    MakeMon(&gParties[0][3], 4); gParties[0][3].box.isEgg = TRUE; gParties[0][3].hp = 30;
    for (u32 i = 0; i < 49; i++) Enchantment_FieldStep();
    assert(gParties[0][0].hp == 30 && gParties[0][1].hp == 99 && sSteps == 49);
    Enchantment_FieldStep();
    assert(gParties[0][0].hp == 35 && gParties[0][1].hp == 100 && sSteps == 0);
    assert(!gParties[0][2].hp && gParties[0][3].hp == 30);
    gParties[0][0].hp = gParties[0][1].hp = 0; sSteps = 49; Enchantment_FieldStep(); assert(sSteps == 0);
    Reset(); Equip(&gParties[0][0], ENCHANTMENT_SLOTH); gParties[0][0].hp = 30;
    sSave3.unholySave4.payload[UNHOLY_SAVE4_ENCHANTMENT_OFFSET + 12] ^= 1;
    for (u32 i = 0; i < 50; i++) Enchantment_FieldStep();
    assert(gParties[0][0].hp == 30); // cheap filter cannot authorize healing from corrupt data
    puts("PASS Sloth: exactly 50 steps, one party heal, HP caps, eggs and fainted excluded, dead wearers inactive");
}
static void Battle(void)
{
    Reset(); Equip(&gParties[0][0], ENCHANTMENT_WRATH);
    assert(Enchantment_GetAttackPercent(0) == 100); gBattleMons[0].hp = 50;
    assert(Enchantment_GetAttackPercent(0) == 107);
    struct BattleStruct snapshot = sBattle;
    for (u32 i = 0; i < 100; i++) assert(Enchantment_GetAttackPercent(0) == 107);
    assert(!memcmp(&snapshot, &sBattle, sizeof(snapshot)));
    assert(Enchantment_GetBattler(1) == ENCHANTMENT_NONE);
    gBattlerPartyIndexes[0] = 1; assert(Enchantment_GetAttackPercent(0) == 100);
    Equip(&gParties[0][1], ENCHANTMENT_PATIENCE); memset(&sBattle, 0, sizeof(sBattle));
    assert(Enchantment_GetDefensePercent(0) == 100);
    Enchantment_OnMoveUsed(0, MOVE_GROWL); assert(Enchantment_GetDefensePercent(0) == 90);
    sBattle.paladinTurnSerial++; assert(Enchantment_GetDefensePercent(0) == 100);
    Enchantment_OnConcentration(0); assert(Enchantment_GetDefensePercent(0) == 90);
    Enchantment_OnMoveUsed(0, MOVE_FOCUS_PUNCH); assert(Enchantment_GetDefensePercent(0) == 100);
    gBattleMons[0].volatiles.rechargeTimer = 1; assert(Enchantment_GetDefensePercent(0) == 90);
    gBattleMons[0].volatiles.rechargeTimer = 0; gProtectStructs[0].chargingTurn = TRUE;
    assert(Enchantment_GetDefensePercent(0) == 90); gProtectStructs[0].chargingTurn = FALSE;
    gBattleMons[0].volatiles.multipleTurns = TRUE; gLockedMoves[0] = MOVE_SOLAR_BEAM;
    assert(Enchantment_GetDefensePercent(0) == 90); gBattleMons[0].volatiles.multipleTurns = FALSE;
    gBattleTypeFlags = BATTLE_TYPE_LINK; assert(Enchantment_GetBattler(0) == ENCHANTMENT_NONE);
    gBattleTypeFlags = 0; sCofradia = TRUE; assert(Enchantment_GetBattler(0) == ENCHANTMENT_NONE); sCofradia = FALSE;
    Reset(); Equip(&gParties[0][0], ENCHANTMENT_GREED); Equip(&gParties[0][1], ENCHANTMENT_GREED);
    gBattleMons[1].hp = 0; Enchantment_OnOpponentFainted(1); Enchantment_OnOpponentFainted(1);
    assert(Enchantment_AdjustMoney(1000) == 1080); // two wearers, still one bonus
    gBattlerPartyIndexes[1] = 1; Enchantment_OnOpponentFainted(1); assert(Enchantment_AdjustMoney(1000) == 1160);
    gParties[0][0].hp = gParties[0][1].hp = 0; assert(Enchantment_AdjustMoney(1000) == 1000);
    puts("PASS battle: pure previews, owner changes, Wrath, Patience states/turns, Greed unique foes/survival/non-stacking and excluded battles");
}
int main(void) { CatalogList(); StorageAndEquipment(); CapacityAndUnknown(); Field(); Battle(); return 0; }
