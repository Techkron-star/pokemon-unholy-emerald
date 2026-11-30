#ifndef GUARD_UNHOLY_ENCHANTMENTS_H
#define GUARD_UNHOLY_ENCHANTMENTS_H

#include "constants/enchantments.h"

struct Pokemon;
struct BoxPokemon;

enum EnchantmentEquipResult
{
    ENCHANT_EQUIP_OK, ENCHANT_EQUIP_ALREADY, ENCHANT_EQUIP_MISSING,
    ENCHANT_EQUIP_BAG_FULL, ENCHANT_EQUIP_STORAGE, ENCHANT_EQUIP_AMBIGUOUS,
    ENCHANT_EQUIP_INVALID,
};

enum Enchantment Enchantment_FromItem(enum Item item);
enum Item Enchantment_ToItem(enum Enchantment enchantment);
enum EnchantmentFamily Enchantment_GetFamily(enum Enchantment enchantment);
const u8 *Enchantment_GetName(enum Enchantment enchantment);
const u8 *Enchantment_GetDescription(enum Enchantment enchantment);
enum Enchantment Enchantment_GetEquipped(const struct Pokemon *mon);
enum EnchantmentEquipResult Enchantment_TryEquipFromBag(struct Pokemon *mon, enum Item item);

// Native trade packets cannot carry this local registry; remove runes first.
bool32 Enchantment_SelectedTradeHasRune(void);

// Called only for a completed, voluntary overworld step. Never from menus.
void Enchantment_FieldStep(void);
u32 Enchantment_AdjustExp(const struct Pokemon *mon, u32 exp, u32 defeatedLevel);

// Battle cache follows trainer/party identity and has no consumable cycle.
enum Enchantment Enchantment_GetBattler(enum BattlerId battler);
void Enchantment_OnMoveUsed(enum BattlerId battler, enum Move move);
void Enchantment_OnConcentration(enum BattlerId battler);
u32 Enchantment_GetAttackPercent(enum BattlerId battler);
u32 Enchantment_GetDefensePercent(enum BattlerId battler);
void Enchantment_OnOpponentFainted(enum BattlerId battler);
u32 Enchantment_AdjustMoney(u32 money);

#endif
