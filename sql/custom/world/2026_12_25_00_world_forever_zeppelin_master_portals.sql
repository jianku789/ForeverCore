-- ForeverCore world data: permanent Horde-only portals beside the three classic zeppelin masters.
--
-- Scope:
--   Templates: 48199101 (Portal to Orgrimmar), 48199102 (Portal to Undercity),
--              48199103 (Portal to Grom'gol)
--   Spawns:    48198101..48198106 (two per zeppelin tower, one beside each master)
--   Conditions: Horde (ConditionValue1 = 67) or GM visibility for all three templates.
--
-- The 3D portal spawn coords are computed from admin spawn position/orientation
-- (2.4 yd to each NPC's left, same floor z), not runtime-ground-tested.
-- The three templates are static type-22 portal shells: Data0/default spell is 0,
-- so no spell is cast if the C++ AI is absent; ScriptName binds the server-side AI.
-- This migration touches only the rows listed above; it does not alter existing
-- portals, zeppelin masters, zeppelins, or unrelated GUIDs such as 293684.

-- Idempotent scope reset: children first, then templates.
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 32
  AND `SourceGroup` = 8
  AND `SourceEntry` IN (48199101, 48199102, 48199103);

DELETE FROM `gameobject`
WHERE `guid` BETWEEN 48198101 AND 48198106;

DELETE FROM `gameobject_template`
WHERE `entry` IN (48199101, 48199102, 48199103);

-- Static destination portal templates. Full gameobject_template schema (49 columns).
-- Data0 is deliberately 0. All other payload fields stay zero like the existing
-- custom portal template convention; Data2 is not set to 1.
INSERT INTO `gameobject_template` (
    `entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
    `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`,
    `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`,
    `Data20`, `Data21`, `Data22`, `Data23`, `Data24`, `Data25`, `Data26`, `Data27`, `Data28`, `Data29`,
    `Data30`, `Data31`, `Data32`, `Data33`, `Data34`,
    `ContentTuningId`, `RequiredLevel`, `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`
) VALUES
(
    48199101, 22, 4395, 'Portal to Orgrimmar', '', '', '', 1,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, '', 'classic_go_forever_zeppelin_portal', NULL, 0
),
(
    48199102, 22, 4398, 'Portal to Undercity', '', '', '', 1,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, '', 'classic_go_forever_zeppelin_portal', NULL, 0
),
(
    48199103, 22, 4395, 'Portal to Grom''gol', '', '', '', 1,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, '', 'classic_go_forever_zeppelin_portal', NULL, 0
);

-- Six permanent static spawns. Rotation2/Rotation3 are sin/cos of orientation/2.
-- Default static generation values: spawntimesecs 120, animprogress 255, state 1.
-- zoneId/areaId are 0/0 as in recent custom world spawns; phase fields match the
-- ordinary world/admins (no phase restriction, no terrain swap).
INSERT INTO `gameobject` (
    `guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`,
    `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`,
    `position_x`, `position_y`, `position_z`, `orientation`,
    `rotation0`, `rotation1`, `rotation2`, `rotation3`,
    `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`
) VALUES
-- Grom'gol: to Orgrimmar beside Nez'raz.
(48198101, 48199101, 0, 0, 0, '0', 0, 0, 0, -1,
 -12439.725, 216.829, 31.3224, 2.42601,
 0, 0, 0.936673, 0.350206, 120, 255, 1, '', NULL, 0),
-- Grom'gol: to Undercity beside Squibby Overspeck.
(48198102, 48199102, 0, 0, 0, '0', 0, 0, 0, -1,
 -12417.674, 205.932, 31.3224, 0.05236,
 0, 0, 0.026177, 0.999657, 120, 255, 1, '', NULL, 0),
-- Orgrimmar: to Undercity beside Frezza.
(48198103, 48199102, 1, 0, 0, '0', 0, 0, 0, -1,
 1331.110, -4647.050, 53.6269, 3.14159,
 0, 0, 1.000000, 0.000001, 120, 255, 1, '', NULL, 0),
-- Orgrimmar: to Grom'gol beside Snurk Bucksquick.
(48198104, 48199103, 1, 0, 0, '0', 0, 0, 0, -1,
 1355.480, -4644.425, 53.6269, 0.68068,
 0, 0, 0.333808, 0.942641, 120, 255, 1, '', NULL, 0),
-- Undercity: to Orgrimmar beside Zapetta.
(48198105, 48199101, 0, 0, 0, '0', 0, 0, 0, -1,
 2066.374, 288.987, 97.1146, 1.74533,
 0, 0, 0.766045, 0.642787, 120, 255, 1, '', NULL, 0),
-- Undercity: to Grom'gol beside Hin Denburg.
(48198106, 48199103, 0, 0, 0, '0', 0, 0, 0, -1,
 2052.395, 242.693, 99.8521, 4.27605,
 0, 0, 0.843393, -0.537297, 120, 255, 1, '', NULL, 0);

-- Hide the three destination portals from ordinary Alliance players. ElseGroup 0
-- admits the Horde; ElseGroup 1 admits any GM so both factions can be tested.
-- The C++ AI still enforces the Horde team for non-GM players.
INSERT INTO `conditions` (
    `SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
    `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`,
    `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`,
    `ErrorTextId`, `ScriptName`, `Comment`
) VALUES
(32, 8, 48199101, 0, 0, 6, 0, 67, 0, 0, '', 0, 0, 0, '',
 'Zeppelin master portal: Portal to Orgrimmar (Horde only)'),
(32, 8, 48199102, 0, 0, 6, 0, 67, 0, 0, '', 0, 0, 0, '',
 'Zeppelin master portal: Portal to Undercity (Horde only)'),
(32, 8, 48199103, 0, 0, 6, 0, 67, 0, 0, '', 0, 0, 0, '',
 'Zeppelin master portal: Portal to Grom''gol (Horde only)'),
-- GM visibility uses a separate ElseGroup (OR): any GM can inspect and use the portals.
(32, 8, 48199101, 0, 1, 50, 0, 0, 0, 0, '', 0, 0, 0, '',
 'Zeppelin master portal: Portal to Orgrimmar (GM visibility)'),
(32, 8, 48199102, 0, 1, 50, 0, 0, 0, 0, '', 0, 0, 0, '',
 'Zeppelin master portal: Portal to Undercity (GM visibility)'),
(32, 8, 48199103, 0, 1, 50, 0, 0, 0, 0, '', 0, 0, 0, '',
 'Zeppelin master portal: Portal to Grom''gol (GM visibility)');
