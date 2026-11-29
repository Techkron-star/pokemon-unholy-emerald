#include "global.h"
#include "unholy_enchantments.h"
#include "unholy_save.h"
#include "unholy_mon_identity.h"
#include "unholy_cofradia.h"
#include "unholy_localization.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "battle.h"
#include "battle_controllers.h"
#include "item.h"
#include "main.h"
#include "event_data.h"
#include "constants/vars.h"
#include "constants/party_menu.h"

#define ENCHANTMENT_MAGIC 0x454E4331u
#define ENCHANTMENT_VERSION 1

struct EnchantmentEntry
{
    struct UnholyMonLegacyKey key;
    u16 id;
    u16 reserved;
};
struct EnchantmentRecord
{
    u32 magic;
    u16 version, capacity;
    u32 reserved;
    struct EnchantmentEntry entries[ENCHANTMENT_SAVE_CAPACITY];
};
STATIC_ASSERT(sizeof(struct EnchantmentEntry) == 12, EnchantmentEntrySize);
STATIC_ASSERT(UNHOLY_SAVE4_ENCHANTMENT_OFFSET + sizeof(struct EnchantmentRecord) <= UNHOLY_SAVE4_PAYLOAD_BYTES, EnchantmentsFitSave4);

struct EnchantmentInfo
{
    enum Item item;
    u8 family;
    const u8 *nameEn, *nameEs, *descriptionEn, *descriptionEs;
};
#define E_INFO(itemId, group, en, es, descEn, descEs) \
    {itemId, group, COMPOUND_STRING(en), COMPOUND_STRING(es), COMPOUND_STRING(descEn), COMPOUND_STRING(descEs)}
static const struct EnchantmentInfo sEnchantments[ENCHANTMENT_COUNT] =
{
    [ENCHANTMENT_NONE] = E_INFO(ITEM_NONE, ENCHANTMENT_SUPPORT, "None", "Ninguno", "No enchantment.", "Sin encantamiento."),
    [ENCHANTMENT_KINDNESS] = E_INFO(ITEM_RUNE_KINDNESS, ENCHANTMENT_SUPPORT, "Kindness", "Bondad",
        "+5% EXP per level\nthe defeated foe\nis above the wearer.", "+5% EXP por nivel\nque el rival supere\nal portador."),
    [ENCHANTMENT_WRATH] = E_INFO(ITEM_RUNE_WRATH, ENCHANTMENT_OFFENSIVE, "Wrath", "Ira",
        "Damage rises with\nlost HP, up to +15%.", "Daño según PS\nperdidos, hasta +15%."),
    [ENCHANTMENT_SLOTH] = E_INFO(ITEM_RUNE_SLOTH, ENCHANTMENT_SUPPORT, "Sloth", "Pereza",
        "Living team heals 5%\nHP every 50 steps.\nDoes not stack.", "Equipo vivo: +5% PS\ncada 50 pasos.\nNo se acumula."),
    [ENCHANTMENT_PATIENCE] = E_INFO(ITEM_RUNE_PATIENCE, ENCHANTMENT_DEFENSIVE, "Patience", "Paciencia",
        "-10% damage while\ncharging/recharging,\nor after status moves.", "-10% daño al cargar,\nrecargar o tras un\nmov. de estado."),
    [ENCHANTMENT_GREED] = E_INFO(ITEM_RUNE_GREED, ENCHANTMENT_JOKER, "Greed", "Avaricia",
        "+8% prize per unique\nfoe KO seen on field.\nMust survive; no stack.", "+8% premio por rival\ncaído en el campo.\nSobrevive; no acumula."),
};
#undef E_INFO

static enum Enchantment ValidId(enum Enchantment id) { return (u32)id < ENCHANTMENT_COUNT ? id : ENCHANTMENT_NONE; }
enum Enchantment Enchantment_FromItem(enum Item item)
{
    for (u16 i = 1; i < ENCHANTMENT_COUNT; i++)
        if (sEnchantments[i].item == item) return i;
    return ENCHANTMENT_NONE;
}
enum Item Enchantment_ToItem(enum Enchantment id) { return sEnchantments[ValidId(id)].item; }
enum EnchantmentFamily Enchantment_GetFamily(enum Enchantment id) { return sEnchantments[ValidId(id)].family; }
const u8 *Enchantment_GetName(enum Enchantment id)
{
    const struct EnchantmentInfo *info = &sEnchantments[ValidId(id)];
    return UnholyLocalize(info->nameEn, info->nameEs);
}
const u8 *Enchantment_GetDescription(enum Enchantment id)
{
    const struct EnchantmentInfo *info = &sEnchantments[ValidId(id)];
    return UnholyLocalize(info->descriptionEn, info->descriptionEs);
}

static bool32 Blank(const void *data, u32 size)
{
    const u8 *p = data;
    while (size--) if (*p++) return FALSE;
    return TRUE;
}
// Reads are side-effect free. Only a successful installation creates a record.
static struct EnchantmentRecord *Record(bool32 create)
{
    struct SaveBlock4 *block;
    if (gSaveBlock3Ptr == NULL) return NULL;
    block = create ? UnholySave4_Get() : &gSaveBlock3Ptr->unholySave4;
    if (!block || !UnholySave4_Validate(block)) return NULL;
    struct EnchantmentRecord *r = (void *)(block->payload + UNHOLY_SAVE4_ENCHANTMENT_OFFSET);
    if (create && Blank(r, sizeof(*r))) return r;
    if (r->magic != ENCHANTMENT_MAGIC || r->version != ENCHANTMENT_VERSION
     || r->capacity != ENCHANTMENT_SAVE_CAPACITY || r->reserved) return NULL;
    for (u32 i = 0; i < ENCHANTMENT_SAVE_CAPACITY; i++)
    {
        const struct EnchantmentEntry *e = &r->entries[i];
        if (e->id >= ENCHANTMENT_COUNT || e->reserved
         || (!e->id && (e->key.personality || e->key.otId))) return NULL;
        for (u32 j = 0; e->id && j < i; j++)
            if (r->entries[j].id && UnholyMonIdentity_KeyEquals(&e->key, &r->entries[j].key)) return NULL;
    }
    return r;
}
static u32 Matches(const struct BoxPokemon *mon, const struct UnholyMonLegacyKey *key)
{
    return mon->hasSpecies && !mon->isBadEgg && mon->personality == key->personality && mon->otId == key->otId;
}
// The legacy fingerprint is not a UID. Refuse ambiguous clones everywhere
// the local game can keep a mon, instead of silently sharing a rune.
static u32 CollectionMatches(const struct UnholyMonLegacyKey *key)
{
    u32 count = 0;
    for (u32 i = 0; i < PARTY_SIZE; i++) count += Matches(&gParties[B_TRAINER_PLAYER][i].box, key);
    if (gPokemonStoragePtr)
    {
        for (u32 box = 0; box < TOTAL_BOXES_COUNT; box++)
            for (u32 slot = 0; slot < IN_BOX_COUNT; slot++)
                count += Matches(&gPokemonStoragePtr->boxes[box][slot], key);
        for (u32 i = 0; i < MAX_FUSION_STORAGE; i++) count += Matches(&gPokemonStoragePtr->fusions[i].box, key);
        count += CofradiaVaultCountIdentity(key->personality, key->otId);
    }
    if (gSaveBlock1Ptr)
        for (u32 i = 0; i < DAYCARE_MON_COUNT; i++) count += Matches(&gSaveBlock1Ptr->daycare.mons[i].mon, key);
    return count;
}
static bool32 Unique(const struct UnholyMonLegacyKey *key) { return CollectionMatches(key) == 1; }
static s32 Find(const struct EnchantmentRecord *r, const struct UnholyMonLegacyKey *key)
{
    if (r)
        for (u32 i = 0; i < ENCHANTMENT_SAVE_CAPACITY; i++)
            if (r->entries[i].id && UnholyMonIdentity_KeyEquals(&r->entries[i].key, key)) return i;
    return -1;
}
enum Enchantment Enchantment_GetEquipped(const struct Pokemon *mon)
{
    struct UnholyMonLegacyKey key;
    struct EnchantmentRecord *r = Record(FALSE);
    if (!r || !UnholyMonIdentity_ReadMon(mon, &key)) return ENCHANTMENT_NONE;
    s32 index = Find(r, &key);
    return index >= 0 && Unique(&key) ? r->entries[index].id : ENCHANTMENT_NONE;
}
bool32 Enchantment_SelectedTradeHasRune(void)
{
    if (gSpecialVar_0x8004 >= PARTY_SIZE && gSpecialVar_0x8004 != PC_MON_CHOSEN) return FALSE;
    struct BoxPokemon *box = GetSelectedBoxMonFromPcOrParty();
    if (!box) return FALSE;
    struct Pokemon copy = {.box = *box};
    return Enchantment_GetEquipped(&copy) != ENCHANTMENT_NONE;
}
enum EnchantmentEquipResult Enchantment_TryEquipFromBag(struct Pokemon *mon, enum Item item)
{
    struct UnholyMonLegacyKey key;
    enum Enchantment requested = Enchantment_FromItem(item);
    if (gMain.inBattle || !UnholyMonIdentity_ReadMon(mon, &key)
     || GetMonData(mon, MON_DATA_IS_EGG) || (item != ITEM_NONE && !requested)) return ENCHANT_EQUIP_INVALID;
    if (!Unique(&key)) return ENCHANT_EQUIP_AMBIGUOUS;
    struct EnchantmentRecord *r = Record(TRUE);
    if (!r) return ENCHANT_EQUIP_STORAGE;
    s32 index = Find(r, &key);
    enum Enchantment current = index >= 0 ? r->entries[index].id : ENCHANTMENT_NONE;
    if (current == requested) return ENCHANT_EQUIP_ALREADY;
    if (index < 0)
    {
        for (u32 i = 0; i < ENCHANTMENT_SAVE_CAPACITY; i++)
            if (!r->entries[i].id) { index = i; break; }
        // Reclaim only an identity no longer present anywhere in local custody.
        // Ambiguous/unknown custody is retained and no portable rune is minted.
        if (index < 0)
            for (u32 i = 0; i < ENCHANTMENT_SAVE_CAPACITY; i++)
                if (!CollectionMatches(&r->entries[i].key)) { index = i; break; }
        if (index < 0) return ENCHANT_EQUIP_STORAGE;
    }
    if (item != ITEM_NONE && !CheckBagHasItem(item, 1)) return ENCHANT_EQUIP_MISSING;
    enum Item previous = Enchantment_ToItem(current);
    // Same inventory exchange as artifacts: return the old rune or roll back.
    if (item != ITEM_NONE && !RemoveBagItem(item, 1)) return ENCHANT_EQUIP_MISSING;
    if (previous != ITEM_NONE && !AddBagItem(previous, 1))
    {
        if (item != ITEM_NONE) AddBagItem(item, 1);
        return ENCHANT_EQUIP_BAG_FULL;
    }
    struct EnchantmentEntry old = r->entries[index];
    u32 oldMagic = r->magic;
    r->magic = ENCHANTMENT_MAGIC; r->version = ENCHANTMENT_VERSION;
    r->capacity = ENCHANTMENT_SAVE_CAPACITY;
    r->entries[index] = requested ? (struct EnchantmentEntry){key, requested, 0} : (struct EnchantmentEntry){0};
    if (!UnholySave4_Commit())
    {
        r->entries[index] = old;
        if (!oldMagic) { r->magic = 0; r->version = 0; r->capacity = 0; }
        if (previous != ITEM_NONE) RemoveBagItem(previous, 1);
        if (item != ITEM_NONE) AddBagItem(item, 1);
        return ENCHANT_EQUIP_STORAGE;
    }
    return ENCHANT_EQUIP_OK;
}
u32 Enchantment_AdjustExp(const struct Pokemon *mon, u32 exp, u32 defeatedLevel)
{
    if (Enchantment_GetEquipped(mon) != ENCHANTMENT_KINDNESS) return exp;
    struct Pokemon copy = *mon;
    u32 level = GetMonData(&copy, MON_DATA_LEVEL);
    if (defeatedLevel <= level) return exp;
    u64 result = (u64)exp * (100 + 5 * (min(defeatedLevel, MAX_LEVEL) - level)) / 100;
    return min(result, UINT32_MAX);
}
// A potential wearer is only a cheap rejection filter, never authority to heal.
// CRC, identity and custody are validated at the actual 50-step effect. This
// keeps full-save CRC work out of each walking frame (especially with no rune).
static bool32 PotentialSlothWearer(void)
{
    if (!gSaveBlock3Ptr) return FALSE;
    const struct SaveBlock4 *block = &gSaveBlock3Ptr->unholySave4;
    const struct EnchantmentRecord *r = (const void *)(block->payload + UNHOLY_SAVE4_ENCHANTMENT_OFFSET);
    if (block->magic != UNHOLY_SAVE4_MAGIC || block->version != UNHOLY_SAVE4_VERSION
     || r->magic != ENCHANTMENT_MAGIC || r->version != ENCHANTMENT_VERSION
     || r->capacity != ENCHANTMENT_SAVE_CAPACITY) return FALSE;
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        const struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (!mon->hp || !mon->box.hasSpecies || mon->box.isEgg || mon->box.isBadEgg) continue;
        for (u32 j = 0; j < ENCHANTMENT_SAVE_CAPACITY; j++)
            if (r->entries[j].id == ENCHANTMENT_SLOTH
             && mon->box.personality == r->entries[j].key.personality
             && mon->box.otId == r->entries[j].key.otId) return TRUE;
    }
    return FALSE;
}
void Enchantment_FieldStep(void)
{
    if (!PotentialSlothWearer()) { VarSet(VAR_ENCHANTMENT_STEPS, 0); return; }
    u16 steps = VarGet(VAR_ENCHANTMENT_STEPS);
    steps = steps < ENCHANTMENT_SLOTH_STEPS ? steps + 1 : 1;
    VarSet(VAR_ENCHANTMENT_STEPS, steps == ENCHANTMENT_SLOTH_STEPS ? 0 : steps);
    if (steps != ENCHANTMENT_SLOTH_STEPS) return;
    struct EnchantmentRecord *r = Record(FALSE);
    bool32 active = FALSE;
    for (u32 i = 0; r && i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        struct UnholyMonLegacyKey key = {mon->box.personality, mon->box.otId};
        s32 index = Find(r, &key);
        if (index >= 0 && r->entries[index].id == ENCHANTMENT_SLOTH && IsValidForBattle(mon) && Unique(&key))
        { active = TRUE; break; }
    }
    if (!active) return;
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (!IsValidForBattle(mon)) continue;
        u32 maxHp = GetMonData(mon, MON_DATA_MAX_HP), hp = GetMonData(mon, MON_DATA_HP);
        hp = min(maxHp, hp + max(1, maxHp * 5 / 100));
        SetMonData(mon, MON_DATA_HP, &hp);
    }
}
