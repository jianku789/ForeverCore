/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#ifndef QuestLootShare_h__
#define QuestLootShare_h__

#include "Define.h"

class AELootResult;
struct Loot;
class Player;

namespace QuestLootShare
{
    // Shared by native loot generation and Playerbot's loot decisions.
    [[nodiscard]] bool IsEnabled();
    [[nodiscard]] bool IsShareableItem(uint32 itemId);

    // Successful item pickups only. A pending result is committed after the
    // original receiver's loot transaction and notifications have completed.
    void OnItemLooted(Player* originalRecipient, Loot* loot, uint32 lootListId, uint32 amount, AELootResult* pendingResult = nullptr);

    // actor is the player whose group and loot source define eligibility;
    // originalRecipient is the only member that already received this pickup.
    void OnAELootFlushed(Player* actor, Player* originalRecipient, AELootResult& result);
}

#endif // QuestLootShare_h__
