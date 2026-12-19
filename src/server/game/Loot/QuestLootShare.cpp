/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#include "QuestLootShare.h"
#include "Creature.h"
#include "Config.h"
#include "GameObject.h"
#include "Group.h"
#include "Guild.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Loot.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "World.h"
#include <algorithm>

namespace
{
    bool IsEnabled()
    {
        return sConfigMgr->GetBoolDefault("QuestLootShare.Enable", false);
    }

    bool IsQuestItemsOnly()
    {
        return sConfigMgr->GetBoolDefault("QuestLootShare.QuestItemsOnly", false);
    }

    bool IsShareableItem(ItemTemplate const* proto)
    {
        if (!proto || !proto->GetId())
            return false;

        // Equipment follows its normal group-loot rules in every mode, even
        // when its binding is BIND_QUEST (for example a quest-themed weapon).
        if (proto->IsWeapon() || proto->IsArmor())
            return false;

        // These are intrinsically quest items even when their database class or
        // binding differs from the usual ITEM_CLASS_QUEST / BIND_QUEST pair.
        if (proto->GetClass() == ITEM_CLASS_QUEST || proto->GetBonding() == BIND_QUEST)
            return true;

        if (IsQuestItemsOnly())
            return false;

        // Ordinary materials and consumables needed by a real collection
        // objective use the default mode.
        return true;
    }

    void ShareToEligibleMembers(Player* actor, Player* originalRecipient, Loot* loot, uint32 lootListId, uint32 amount)
    {
        if (!actor || !originalRecipient || !loot || !amount || !actor->IsInWorld() || !originalRecipient->IsInWorld())
            return;

        if (lootListId >= loot->items.size())
            return;

        LootItem const item = loot->items[lootListId];
        if (item.type != LootItemType::Item)
            return;

        // Disenchanting, prospecting and milling turn the actor's own item into
        // a personal result. Taking that result from its loot window is not
        // picking up ordinary group loot and must not duplicate crafting output.
        switch (loot->loot_type)
        {
            case LOOT_DISENCHANTING:
            case LOOT_PROSPECTING:
            case LOOT_MILLING:
                return;
            default:
                break;
        }

        Group* group = actor->GetGroup();
        if (!group || originalRecipient->GetGroup() != group || originalRecipient->GetMap() != actor->GetMap())
            return;

        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(item.itemid);
        if (!IsShareableItem(proto))
            return;

        Map* map = actor->GetMap();
        WorldObject const* rewardSource = actor;
        ObjectGuid const& ownerGuid = loot->GetOwnerGUID();
        if (Creature* creature = map->GetCreature(ownerGuid))
            rewardSource = creature;
        else if (GameObject* gameObject = map->GetGameObject(ownerGuid))
            rewardSource = gameObject;

        for (GroupReference const& memberRef : group->GetMembers())
        {
            Player* recipient = memberRef.GetSource();
            if (!recipient || !recipient->IsInWorld())
                continue;

            if (recipient->GetGUID() == originalRecipient->GetGUID())
                continue;

            if (recipient->GetGroup() != group || recipient->GetMap() != map)
                continue;

            if (!recipient->IsAtGroupRewardDistance(rewardSource))
                continue;

            // Personal chests are generated with only the opener in
            // _allowedLooters. Other party members normally never receive an
            // entitlement to that loot view, even when the item advances their
            // own quest. Granting their independent copy below must therefore
            // not depend on that opener-only entitlement. This does not add
            // anyone to the chest's loot view or its FFA bookkeeping.
            bool const isPersonalChestItem = loot->loot_type == LOOT_CHEST && loot->IsPersonalLoot() && !item.freeforall;
            if (!item.HasAllowedLooter(recipient->GetGUID()) && !isPersonalChestItem)
                continue;

            if (item.freeforall && !loot->CanLootFFAItemFor(recipient->GetGUID(), lootListId))
                continue;

            bool boundObjectiveOnly = false;
            uint32 const demand = recipient->GetQuestItemLootDemand(item.itemid, &boundObjectiveOnly);
            if (!demand)
                continue;

            uint32 const grant = std::min(amount, demand);
            if (!grant)
                continue;

            ItemPosCountVec storePos;
            if (boundObjectiveOnly)
            {
                // Bound-only objectives consume the native pass before any item
                // is created. StoreNewItem still needs the intended amount.
                storePos.emplace_back(NULL_BAG, grant);
            }
            else
            {
                InventoryResult const msg = recipient->CanStoreNewItem(NULL_BAG, NULL_SLOT, storePos, item.itemid, grant);
                if (msg != EQUIP_ERR_OK)
                    continue;
            }

            bool hadBoundItemObjective = false;
            std::vector<int32> const* bonusListIds = item.BonusListIDs.empty() ? nullptr : &item.BonusListIDs;
            // The shared copy belongs only to this recipient. Passing the
            // original pickup's looter set would grant it the temporary
            // bind-on-pickup trading window of the original loot.
            Item* newItem = recipient->StoreNewItem(storePos, item.itemid, true, item.randomBonusListId, GuidSet(),
                item.context, bonusListIds, true, &hadBoundItemObjective);

            // A null result is a successful account-only award when the native
            // bound-objective pass reports progress. Otherwise it is a failure.
            if (!newItem && !hadBoundItemObjective)
                continue;

            if (newItem)
            {
                sScriptMgr->OnPlayerLootItem(recipient, newItem);
                recipient->SendNewItem(newItem, grant, false, false, true, loot->GetDungeonEncounterId());
                if (newItem->GetQuality() > ITEM_QUALITY_EPIC || (newItem->GetQuality() == ITEM_QUALITY_EPIC && newItem->GetItemLevel(recipient) >= MinNewsItemLevel))
                    if (Guild* guild = recipient->GetGuild())
                        guild->AddGuildNews(GUILD_NEWS_ITEM_LOOTED, recipient->GetGUID(), 0, item.itemid);
            }

            recipient->UpdateCriteria(CriteriaType::LootItem, item.itemid, grant);
            recipient->UpdateCriteria(CriteriaType::GetLootByType, item.itemid, grant, GetLootTypeForClient(loot->loot_type));
            recipient->UpdateCriteria(CriteriaType::LootAnyItem, item.itemid, grant);

            if (newItem)
                recipient->ApplyItemLootedSpell(newItem, true);
            else
                recipient->ApplyItemLootedSpell(proto);

            if (item.freeforall)
            {
                loot->MarkFFAItemLootedFor(recipient->GetGUID(), lootListId);
                // The recipient may already have the loot window open. Keep
                // their personal FFA list in sync without touching anyone
                // else's entitlement or the shared corpse state.
                if (recipient->GetAELootView().contains(loot->GetGUID()))
                    recipient->SendNotifyLootItemRemoved(loot->GetGUID(), loot->GetOwnerGUID(), uint8(lootListId));
            }
        }
    }
}

namespace QuestLootShare
{
    bool IsEnabled()
    {
        return ::IsEnabled();
    }

    bool IsShareableItem(uint32 itemId)
    {
        return ::IsShareableItem(sObjectMgr->GetItemTemplate(itemId));
    }

    void OnItemLooted(Player* originalRecipient, Loot* loot, uint32 lootListId, uint32 amount, AELootResult* pendingResult)
    {
        if (!::IsEnabled() || !originalRecipient || !loot || !amount)
            return;

        if (pendingResult)
        {
            pendingResult->AddPendingQuestLootShare(loot, lootListId, amount);
            return;
        }

        ShareToEligibleMembers(originalRecipient, originalRecipient, loot, lootListId, amount);
    }

    void OnAELootFlushed(Player* actor, Player* originalRecipient, AELootResult& result)
    {
        if (!::IsEnabled() || result._pendingQuestLootShares.empty())
            return;

        std::vector<AELootResult::PendingQuestLootShare> pending = std::move(result._pendingQuestLootShares);
        result._pendingQuestLootShares.clear();
        for (AELootResult::PendingQuestLootShare const& entry : pending)
            ShareToEligibleMembers(actor, originalRecipient, entry.loot, entry.lootListId, entry.count);
    }
}
