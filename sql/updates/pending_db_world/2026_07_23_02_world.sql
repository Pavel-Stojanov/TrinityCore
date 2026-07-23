-- Quest 29422 "Huo, the Spirit of Fire": using Huo's Offerings (item 72583) does
-- nothing. The item casts Fan the Flames (102522, channeled, 10yd), whose
-- EFFECT_1 (SPELL_EFFECT_DUMMY) uses TARGET_UNIT_NEARBY_ENTRY and therefore
-- needs an implicit-target condition plus server-side handling. Quest objective
-- 252007 requires kill credit for Huo (54787), who is spawned at the shrine
-- next to the Huo's Flame gameobject (209800).

-- Route the dummy effect at Huo
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=102522;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,2,102522,0,0,31,0,3,54787,0,0,0,0,'','Fan the Flames (102522) effect 1 can only hit Huo');

-- Huo: on spellhit give quest credit and light the flame
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=54787;
DELETE FROM `smart_scripts` WHERE `entryorguid`=54787 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(54787,0,0,1,'',8,0,100,0,102522,0,0,0,0,'',33,54787,0,0,0,0,0,0,'',7,0,0,0,0,'',0,0,0,0,'Huo - On Spellhit ''Fan the Flames'' - Kill Credit ''Huo'''),
(54787,0,1,0,'',61,0,100,0,0,0,0,0,0,'',9,0,0,0,0,0,0,0,'',40,209800,10,0,0,'',0,0,0,0,'Huo - On Link - Activate Gameobject ''Huo''s Flame''');
