-- Quest 53028 "A Dying World" is not acceptable or completable: the quest,
-- Magni Bronzebeard (130216, spawned in Silithus at -7071.03 1269.81, matching
-- the quest POI) and the Earthen Guardian herald (154464, spawned in Boralus at
-- 1154.52 -612.885, matching the quest POI) all exist, but the quest has no
-- queststarter/questender relations.
DELETE FROM `creature_queststarter` WHERE `quest`=53028;
INSERT INTO `creature_queststarter` (`id`,`quest`) VALUES
(154464,53028);

DELETE FROM `creature_questender` WHERE `quest`=53028;
INSERT INTO `creature_questender` (`id`,`quest`) VALUES
(130216,53028);
