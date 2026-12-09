-- Northgate Exile's Reach diagnostics. Run against the world schema.
-- The exception queries should return zero rows. Inspect the final
-- placement and script summaries before testing on a live map.
START TRANSACTION READ ONLY;

WITH expected (Stage, AllianceQuest, HordeQuest) AS (
    SELECT 'Ship dummy',56775,59926 UNION ALL SELECT 'Ship spar',58209,59927
    UNION ALL SELECT 'Shipwreck',58208,59928 UNION ALL SELECT 'Murloc Mania',55122,59929
    UNION ALL SELECT 'First Aid',54951,59930 UNION ALL SELECT 'Lost expedition',54952,59931
    UNION ALL SELECT 'Cooking',55174,59932 UNION ALL SELECT 'Combat tactics',59254,59933
    UNION ALL SELECT 'Monk combat tactics',59339,59934 UNION ALL SELECT 'Northbound',55173,59935
    UNION ALL SELECT 'Taming the Wilds',59342,59937
    UNION ALL SELECT 'Grekog',55186,59938 UNION ALL SELECT 'Quilboar',55184,59939
    UNION ALL SELECT 'Scout',55193,59940 UNION ALL SELECT 'Re-sizing',56034,59941
    UNION ALL SELECT 'Boar/Re-Deather',55879,59942 UNION ALL SELECT 'Supplies',55194,59950
    UNION ALL SELECT 'Harpy handoff',55196,59943 UNION ALL SELECT 'Harpy rescue',55763,59944
    UNION ALL SELECT 'Harpy culling',55764,59945 UNION ALL SELECT 'Harpy totems',55881,59946
    UNION ALL SELECT 'Message to Base',55882,59947 UNION ALL SELECT 'Freeing the Light',54933,54933
    UNION ALL SELECT 'Westward Bound',55965,59948 UNION ALL SELECT 'Who Lurks in the Pit',55639,59949
    UNION ALL SELECT 'Repair',85678,85679 UNION ALL SELECT 'Druid',59350,59951
    UNION ALL SELECT 'Hunter gathering',59355,59952 UNION ALL SELECT 'Hunter stalker',59356,59953
    UNION ALL SELECT 'Hunter taming',60168,60162 UNION ALL SELECT 'Mage gathering',59352,59954
    UNION ALL SELECT 'Mage practice',59354,59955 UNION ALL SELECT 'Monk meditation',59347,59956
    UNION ALL SELECT 'Monk spar',59349,59957 UNION ALL SELECT 'Paladin ghost',58923,59958
    UNION ALL SELECT 'Paladin shield',58946,60174 UNION ALL SELECT 'Priest ghost',58953,59961
    UNION ALL SELECT 'Priest resurrection',58960,59965 UNION ALL SELECT 'Rogue reagents',58917,59967
    UNION ALL SELECT 'Rogue poison',58933,59968 UNION ALL SELECT 'Shaman',59002,59002
    UNION ALL SELECT 'Warlock',58962,59970 UNION ALL SELECT 'Warrior ghost',58914,59971
    UNION ALL SELECT 'Warrior duel',58915,59972 UNION ALL SELECT 'Bridge',56344,59975
    UNION ALL SELECT 'Killclaw',56839,56839 UNION ALL SELECT 'Disguise',55981,59978
    UNION ALL SELECT 'Ward stones',55990,59981 UNION ALL SELECT 'Catapults',55989,59980
    UNION ALL SELECT 'Outer ogres',55988,59979 UNION ALL SELECT 'Dungeon',55992,59984
    UNION ALL SELECT 'Departure',55991,59985 UNION ALL SELECT 'Coast specialization',87547,90840
    UNION ALL SELECT 'Coast mount and bind',87555,90842 UNION ALL SELECT 'Coast campaign',87562,90843
), route AS (
    SELECT Stage,AllianceQuest AS Quest FROM expected
    UNION DISTINCT SELECT Stage,HordeQuest FROM expected
), checks AS (
    SELECT r.Stage,r.Quest,q.ID AS WorldTemplate,
           EXISTS (SELECT 1 FROM creature_queststarter c JOIN creature_template t ON t.entry=c.id WHERE c.quest=r.Quest)
             OR EXISTS (SELECT 1 FROM gameobject_queststarter g JOIN gameobject_template t ON t.entry=g.id WHERE g.quest=r.Quest) AS HasOffer,
           EXISTS (SELECT 1 FROM creature_questender c JOIN creature_template t ON t.entry=c.id WHERE c.quest=r.Quest)
             OR EXISTS (SELECT 1 FROM gameobject_questender g JOIN gameobject_template t ON t.entry=g.id WHERE g.quest=r.Quest) AS HasReward
    FROM route r LEFT JOIN quest_template q ON q.ID=r.Quest
)
SELECT Stage,Quest,WorldTemplate,HasOffer,HasReward FROM checks
WHERE WorldTemplate IS NULL OR NOT HasOffer OR NOT HasReward
ORDER BY Quest;

-- Per-spawn progress is essential for each of these repeated interactions.
WITH expected (Entry, ObjectiveID, MinimumSpawns) AS (
    SELECT 327146,389809,5 UNION ALL SELECT 350803,397286,5
    UNION ALL SELECT 339568,391939,5 UNION ALL SELECT 350796,397290,5
    UNION ALL SELECT 326651,389991,4 UNION ALL SELECT 351477,397369,4
    UNION ALL SELECT 339865,394292,3 UNION ALL SELECT 351476,397379,3
    UNION ALL SELECT 326716,390022,1 UNION ALL SELECT 326717,390023,1
    UNION ALL SELECT 326718,390024,1 UNION ALL SELECT 326719,390025,1
)
SELECT e.Entry,e.ObjectiveID,e.MinimumSpawns,COUNT(DISTINCT o.SpawnTrackingId) AS TrackedSpawns
FROM expected e
LEFT JOIN gameobject g ON g.id=e.Entry AND g.map=2175
LEFT JOIN spawn_tracking t ON t.SpawnType=1 AND t.SpawnId=g.guid
LEFT JOIN spawn_tracking_quest_objective o ON o.SpawnTrackingId=t.SpawnTrackingId AND o.QuestObjectiveId=e.ObjectiveID
GROUP BY e.Entry,e.ObjectiveID,e.MinimumSpawns
HAVING TrackedSpawns<e.MinimumSpawns;

WITH expected (Entry, ObjectiveID) AS (
    SELECT 163137,395224 UNION ALL SELECT 167592,397323
    UNION ALL SELECT 163338,395318
)
SELECT e.Entry,e.ObjectiveID,COUNT(DISTINCT o.SpawnTrackingId) AS TrackedSpawns
FROM expected e
LEFT JOIN creature c ON c.id=e.Entry AND c.map=2175
LEFT JOIN spawn_tracking t ON t.SpawnType=0 AND t.SpawnId=c.guid
LEFT JOIN spawn_tracking_quest_objective o ON o.SpawnTrackingId=t.SpawnTrackingId AND o.QuestObjectiveId=e.ObjectiveID
GROUP BY e.Entry,e.ObjectiveID
HAVING TrackedSpawns<3;

WITH expected (ID, NextID, GroupID) AS (
    SELECT 55763,55882,-55882 UNION ALL SELECT 55764,55882,-55882 UNION ALL SELECT 55881,55882,-55882
    UNION ALL SELECT 59944,59947,-59947 UNION ALL SELECT 59945,59947,-59947 UNION ALL SELECT 59946,59947,-59947
    UNION ALL SELECT 55988,55992,-55992 UNION ALL SELECT 55989,55992,-55992 UNION ALL SELECT 55990,55992,-55992
    UNION ALL SELECT 59979,59984,-59984 UNION ALL SELECT 59980,59984,-59984 UNION ALL SELECT 59981,59984,-59984
)
SELECT e.ID,e.NextID,e.GroupID,a.NextQuestID,a.ExclusiveGroup
FROM expected e LEFT JOIN quest_template_addon a ON a.ID=e.ID
WHERE a.ID IS NULL OR a.NextQuestID<>e.NextID OR a.ExclusiveGroup<>e.GroupID;

-- Check important actors by physical role. Summoned class helpers and
-- rescue enemies are intentionally absent from the static placement check.
WITH expected (Entry,MapID,MinimumSpawns) AS (
    SELECT 153211,2175,1 UNION ALL SELECT 167298,2175,1
    UNION ALL SELECT 156882,2175,1 UNION ALL SELECT 167182,2175,1
    UNION ALL SELECT 156929,2175,1 UNION ALL SELECT 167254,2175,1
    UNION ALL SELECT 156900,2175,1 UNION ALL SELECT 156941,2175,2
    UNION ALL SELECT 167596,2175,1 UNION ALL SELECT 156943,2175,1
    UNION ALL SELECT 167598,2175,1 UNION ALL SELECT 156965,2175,1 UNION ALL SELECT 167183,2175,1
    UNION ALL SELECT 156960,2175,2 UNION ALL SELECT 167308,2175,1 UNION ALL SELECT 167537,2175,1
    UNION ALL SELECT 166575,2175,1 UNION ALL SELECT 163024,2175,1 UNION ALL SELECT 167586,2175,1
    UNION ALL SELECT 156961,2175,2 UNION ALL SELECT 167675,2175,1
    UNION ALL SELECT 157300,2236,1 UNION ALL SELECT 156814,2236,1 UNION ALL SELECT 156501,2236,1
    UNION ALL SELECT 244389,2175,2 UNION ALL SELECT 244496,2444,1 UNION ALL SELECT 238913,2444,1
    UNION ALL SELECT 187412,2444,1 UNION ALL SELECT 187403,2444,1
    UNION ALL SELECT 184841,2444,1 UNION ALL SELECT 189022,2444,1
)
SELECT e.Entry,e.MapID,e.MinimumSpawns,COUNT(c.guid) AS PresentSpawns
FROM expected e LEFT JOIN creature c ON c.id=e.Entry AND c.map=e.MapID
GROUP BY e.Entry,e.MapID,e.MinimumSpawns
HAVING PresentSpawns<e.MinimumSpawns;

SELECT c.id,c.StringId,c.map,c.PhaseId,c.position_x,c.position_y,c.position_z,
       COALESCE(c.npcflag,t.npcflag) AS Flags,COALESCE(NULLIF(c.ScriptName,''),t.ScriptName) AS ScriptName
FROM creature c JOIN creature_template t ON t.entry=c.id
WHERE c.StringId LIKE 'northgate_exiles_%' OR c.StringId IN ('northgate_pit_escape','exiles_reach_harpy_report_captain_245394')
   OR (c.map=2236 AND c.id IN (157300,156814,156501))
ORDER BY c.map,c.PhaseId,c.id,c.guid;

SELECT ID,Type,ObjectID,Amount,Flags,Flags2 FROM quest_objectives
WHERE ID IN (389775,389809,397282,397286,391939,391940,393740,397290,397291,397292,
  389970,389971,389972,389973,390131,390204,390205,397352,397353,397354,397355,397356,397357,
  389994,389995,389996,394291,394292,397375,397376,397377,397378,397379,
  394065,394461,395924,397380,397381,397382,389997,397387,458503,458529,458592,461657,461662,461663)
ORDER BY QuestID,`Order`;

SELECT map,parent,script FROM instance_template WHERE map=2236;
SELECT dungeonId,name,position_x,position_y,position_z FROM lfg_dungeon_template WHERE dungeonId=2043;
SELECT SceneId,Flags,ScriptPackageID,ScriptName FROM scene_template WHERE SceneId=2379;
SELECT ID,EffectIndex,MapID,PositionX,PositionY,PositionZ FROM spell_target_position WHERE ID=312548;
SELECT name,map,position_x,position_y,position_z FROM game_tele WHERE name LIKE 'NorthgateExiles%' ORDER BY name;

COMMIT;
