/* Injected only in the isolated shop test ROM, never the deliverable. */
#include "global.h"
#include "shop.h"
#include "item.h"
#include "money.h"
#include "event_data.h"
#include "overworld.h"
#include "field_screen_effect.h"
#include "constants/maps.h"
#include "constants/items.h"

u32 RuneVendor_ArmVisit(void)
{
    SetWarpDestination(MAP_GROUP(MAP_MT_PYRE_1F),MAP_NUM(MAP_MT_PYRE_1F),WARP_ID_NONE,15,9);
    DoWarp();
    return 1;
}

u32 RuneVendor_ArmShopSetup(u32 stockAddress)
{
    // Called after the real native boot has initialized the field/heap/UI.
    // Keep that field's graphics as the shop backdrop; test only the counter.
    gSaveBlock1Ptr->location.mapGroup = MAP_GROUP(MAP_MT_PYRE_1F);
    gSaveBlock1Ptr->location.mapNum = MAP_NUM(MAP_MT_PYRE_1F);
    ClearBag();
    memset(gSaveBlock1Ptr->pcItems, 0, sizeof(gSaveBlock1Ptr->pcItems));
    SetMoney(&gSaveBlock1Ptr->money, 100000);
    if (!AddBagItem(ITEM_RUNE_KINDNESS, 1) || !AddPCItem(ITEM_RUNE_KINDNESS, 1)) return 0;
    gSaveBlock2Ptr->optionsTextSpeed = OPTIONS_TEXT_SPEED_INSTANT;
    gSaveBlock2Ptr->optionsLanguageSpanish = FALSE;
    RuneVendor_CheckLanguage();
    if (gSpecialVar_Result) return 0;
    gSaveBlock2Ptr->optionsLanguageSpanish = TRUE;
    RuneVendor_CheckLanguage();
    if (!gSpecialVar_Result || GetItemPrice(ITEM_RUNE_KINDNESS) != 0
        || !GetItemImportance(ITEM_RUNE_KINDNESS)
        || GetRuneVendorPrice(ITEM_RUNE_KINDNESS) != 8000
        || GetRuneVendorPrice(ITEM_RUNE_WRATH) != 12000
        || GetRuneVendorPrice(ITEM_RUNE_SLOTH) != 12000
        || GetRuneVendorPrice(ITEM_RUNE_PATIENCE) != 10000
        || GetRuneVendorPrice(ITEM_RUNE_GREED) != 15000
        || GetRuneVendorPrice(ITEM_POTION) != 0) return 0;
    CreatePokemartMenu((const u16 *)stockAddress);
    return 1;
}

u32 RuneVendor_ArmRead(u32 index)
{
    if (!index) return GetMoney(&gSaveBlock1Ptr->money);
    return CountTotalItemQuantityInBag(ITEM_RUNE_KINDNESS);
}

u32 RuneVendor_ArmSetMoney(u32 amount)
{
    SetMoney(&gSaveBlock1Ptr->money, amount);
    return GetMoney(&gSaveBlock1Ptr->money);
}

u32 RuneVendor_ArmFillBag(void)
{
    ClearBag();
    struct BagPocket *pocket = &gBagPockets[POCKET_KEY_ITEMS];
    for (u32 k=0;k<pocket->capacity;++k)
        BagPocket_SetSlotItemIdAndCount(pocket,k,ITEM_BICYCLE,MAX_BAG_ITEM_CAPACITY);
    return !CheckBagHasSpace(ITEM_RUNE_KINDNESS,1);
}
