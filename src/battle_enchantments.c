#include "global.h"
#include "unholy_enchantments.h"
#include "battle.h"
#include "battle_controllers.h"
#include "battle_util.h"
#include "pokemon.h"
#include "unholy_cofradia.h"

enum Enchantment Enchantment_GetBattler(enum BattlerId battler)
{
    if (!gBattleStruct || battler >= gBattlersCount || GetBattlerTrainer(battler) != B_TRAINER_PLAYER
     || gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED | BATTLE_TYPE_FRONTIER)
     || CofradiaBattleActive()) return ENCHANTMENT_NONE;
    u32 slot = gBattlerPartyIndexes[battler];
    if (slot >= PARTY_SIZE) return ENCHANTMENT_NONE;
    u8 owner = slot + 1;
    if (gBattleStruct->enchantmentOwner[battler] != owner)
    {
        gBattleStruct->enchantmentOwner[battler] = owner;
        gBattleStruct->enchantmentId[battler] = Enchantment_GetEquipped(&gParties[B_TRAINER_PLAYER][slot]);
        gBattleStruct->enchantmentPatientTurn[battler] = 0;
    }
    return gBattleStruct->enchantmentId[battler];
}
void Enchantment_OnMoveUsed(enum BattlerId battler, enum Move move)
{
    if (Enchantment_GetBattler(battler) == ENCHANTMENT_PATIENCE)
        gBattleStruct->enchantmentPatientTurn[battler] = IsBattleMoveStatus(move) ? gBattleStruct->paladinTurnSerial + 1 : 0;
}
void Enchantment_OnConcentration(enum BattlerId battler)
{
    // Only the publicly executed Focus Punch/Beak Blast/Shell Trap setup calls
    // this. Damage previews never inspect an opponent's hidden chosen move.
    if (Enchantment_GetBattler(battler) == ENCHANTMENT_PATIENCE)
        gBattleStruct->enchantmentPatientTurn[battler] = gBattleStruct->paladinTurnSerial + 1;
}
u32 Enchantment_GetAttackPercent(enum BattlerId battler)
{
    if (Enchantment_GetBattler(battler) != ENCHANTMENT_WRATH || !gBattleMons[battler].maxHP) return 100;
    u32 hp = min(gBattleMons[battler].hp, gBattleMons[battler].maxHP);
    return 100 + ENCHANTMENT_WRATH_MAX_PERCENT * (gBattleMons[battler].maxHP - hp) / gBattleMons[battler].maxHP;
}
u32 Enchantment_GetDefensePercent(enum BattlerId battler)
{
    if (Enchantment_GetBattler(battler) != ENCHANTMENT_PATIENCE) return 100;
    if (gBattleMons[battler].volatiles.rechargeTimer
     || gProtectStructs[battler].chargingTurn
     || (gBattleMons[battler].volatiles.multipleTurns
      && gBattleMoveEffects[GetMoveEffect(gLockedMoves[battler])].twoTurnEffect)
     || (gBattleStruct->enchantmentPatientTurn[battler] != 0
      && gBattleStruct->enchantmentPatientTurn[battler] == (u16)(gBattleStruct->paladinTurnSerial + 1)))
        return 100 - ENCHANTMENT_PATIENCE_REDUCTION_PERCENT;
    return 100;
}
void Enchantment_OnOpponentFainted(enum BattlerId fainted)
{
    if (!gBattleStruct || fainted >= gBattlersCount || IsOnPlayerSide(fainted)
     || gBattlerPartyIndexes[fainted] >= PARTY_SIZE || gBattleMons[fainted].hp) return;
    u32 shift = gBattlerPartyIndexes[fainted] + ((GetBattlerTrainer(fainted) & BIT_FLANK) ? PARTY_SIZE : 0);
    for (u32 battler = 0; battler < gBattlersCount; battler++)
        if (IsBattlerAlive(battler) && Enchantment_GetBattler(battler) == ENCHANTMENT_GREED)
            gBattleStruct->enchantmentGreedDefeats[gBattlerPartyIndexes[battler]] |= 1u << shift;
}
u32 Enchantment_AdjustMoney(u32 money)
{
    if (!gBattleStruct || CofradiaBattleActive()
     || gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED | BATTLE_TYPE_FRONTIER)) return money;
    u32 best = 0;
    for (u32 slot = 0; slot < PARTY_SIZE; slot++)
    {
        u32 mask = gBattleStruct->enchantmentGreedDefeats[slot], count = 0;
        if (!mask || !IsValidForBattle(&gParties[B_TRAINER_PLAYER][slot])
         || Enchantment_GetEquipped(&gParties[B_TRAINER_PLAYER][slot]) != ENCHANTMENT_GREED) continue;
        for (; mask; mask >>= 1) count += mask & 1;
        best = max(best, count);
    }
    return min((u64)money * (100 + best * 8) / 100, UINT32_MAX);
}
