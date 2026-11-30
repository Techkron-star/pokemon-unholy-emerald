#ifndef GUARD_UNHOLY_EQUIPMENT_H
#define GUARD_UNHOLY_EQUIPMENT_H

#include "pokemon.h"

enum UnholyEquipmentResult
{
    UNHOLY_EQUIP_OK, UNHOLY_EQUIP_ALREADY, UNHOLY_EQUIP_MISSING,
    UNHOLY_EQUIP_BAG_FULL, UNHOLY_EQUIP_MAIL, UNHOLY_EQUIP_INVALID, UNHOLY_EQUIP_CHANGED,
    UNHOLY_EQUIP_STORAGE, UNHOLY_EQUIP_AMBIGUOUS,
};

enum UnholyEquipmentSlot { UNHOLY_SLOT_ITEM, UNHOLY_SLOT_GEAR, UNHOLY_SLOT_ENCHANTMENT };

struct UnholyEquipmentPlan
{
    struct Pokemon before;
    u16 item;
    u8 partySlot;
    u8 slot;
    bool8 applied;
    u16 previousItem;
};

u16 UnholyEquipment_GetItem(struct Pokemon *mon, u8 slot);
u16 UnholyEquipment_List(u8 slot, u16 *items, u16 capacity);
u8 UnholyEquipment_Prepare(u8 partySlot, u8 slot, enum Item item, struct UnholyEquipmentPlan *plan);
u8 UnholyEquipment_Apply(struct UnholyEquipmentPlan *plan);

#endif
