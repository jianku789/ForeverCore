/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Classic 1.60 custom world script: fixed Horde-only portals beside the zeppelin tower masters.
// World DB ScriptName: classic_go_forever_zeppelin_portal

#include "ScriptMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Log.h"
#include "Player.h"
#include "Position.h"
#include "SharedDefines.h"
#include "WorldSession.h"

namespace
{
    struct ZeppelinPortalDestination
    {
        uint32 Entry;
        WorldLocation Where;
    };

    // Entry 48199101 -> Orgrimmar, 48199102 -> Undercity, 48199103 -> Grom'gol.
    constexpr ZeppelinPortalDestination ZeppelinPortalDestinations[] =
    {
        { 48199101, WorldLocation(1, 1331.11f, -4651.45f, 53.6269f, 1.5707964f) },
        { 48199102, WorldLocation(0, 2062.040f, 288.223f, 97.1146f, 0.1745329f) },
        { 48199103, WorldLocation(0, -12442.612f, 213.509f, 31.3224f, 0.8552113f) }
    };
}

class classic_go_forever_zeppelin_portal : public GameObjectAI
{
public:
    classic_go_forever_zeppelin_portal(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        WorldLocation const* destination = nullptr;
        for (ZeppelinPortalDestination const& portal : ZeppelinPortalDestinations)
        {
            if (portal.Entry == me->GetEntry())
            {
                destination = &portal.Where;
                break;
            }
        }

        if (!destination)
            return false;

        // These portals are Horde-only in the world data; GMs are exempt for testing.
        if (!player->IsGameMaster() && player->GetTeam() != HORDE)
        {
            player->GetSession()->SendNotification("Only Horde players can use this zeppelin tower portal.");
            return true;
        }

        if (player->IsBeingTeleported())
        {
            player->GetSession()->SendNotification("You are already being teleported.");
            return true;
        }

        if (!player->TeleportTo(*destination))
        {
            TC_LOG_ERROR("scripts", "classic_go_forever_zeppelin_portal: failed to teleport player '{}' (map {}, portal entry {})",
                player->GetName(), player->GetMapId(), me->GetEntry());
            player->GetSession()->SendNotification("The zeppelin tower portal failed to teleport you. Please try again.");
        }

        // Reporting the interaction as handled makes GameObject::Use return before the default gossip and cooldown path.
        return true;
    }
};

void AddSC_classic_forever_zeppelin_portals()
{
    RegisterGameObjectAI(classic_go_forever_zeppelin_portal);
}
