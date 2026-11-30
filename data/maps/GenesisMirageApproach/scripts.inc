GenesisMirageApproach_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, GenesisMirageApproach_OnLoad
	map_script MAP_SCRIPT_ON_TRANSITION, GenesisMirageApproach_OnTransition
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, GenesisMirageApproach_OnWarp
	map_script MAP_SCRIPT_ON_FRAME_TABLE, GenesisMirageApproach_OnFrame
	.byte 0

GenesisMirageApproach_OnLoad:
	call_if_eq VAR_MIRAGE_TOWER_STATE, 1, Route111_EventScript_ShowTemporaryMirageTower
	end

GenesisMirageApproach_OnTransition:
	goto_if_ge VAR_MIRAGE_TOWER_STATE, 2, GenesisMirageApproach_Gone
	goto_if_eq VAR_MIRAGE_TOWER_STATE, 1, GenesisMirageApproach_Falling
	setflag FLAG_MIRAGE_TOWER_VISIBLE
	callnative G2_MirageStartPulse
	end

GenesisMirageApproach_Falling:
	clearflag FLAG_MIRAGE_TOWER_VISIBLE
	call Route111_EventScript_SetFallingPlayerGfx
	end

GenesisMirageApproach_Gone:
	setmaplayoutindex LAYOUT_GENESIS_MIRAGE_APPROACH_NO_TOWER
	setvar VAR_MIRAGE_TOWER_STATE, 3
	end

GenesisMirageApproach_OnWarp:
	map_script_2 VAR_MIRAGE_TOWER_STATE, 1, GenesisMirageApproach_HidePlayer
	.2byte 0

GenesisMirageApproach_HidePlayer:
	hideobjectat LOCALID_PLAYER, MAP_LITTLEROOT_TOWN
	end

GenesisMirageApproach_OnFrame:
	map_script_2 VAR_MIRAGE_TOWER_STATE, 1, GenesisMirageApproach_Collapse
	.2byte 0

GenesisMirageApproach_Collapse:
	lockall
	special StartMirageTowerShake
	delay 24
	playse SE_FALL
	addobject LOCALID_GENESIS_MIRAGE_PLAYER_FALLING
	special StartPlayerDescendMirageTower
	showobjectat LOCALID_PLAYER, MAP_LITTLEROOT_TOWN
	removeobject LOCALID_GENESIS_MIRAGE_PLAYER_FALLING
	delay 16
	turnobject LOCALID_PLAYER, DIR_NORTH
	delay 16
	special StartMirageTowerDisintegration
	special StartMirageTowerFossilFallAndSink
	setvar VAR_MIRAGE_TOWER_STATE, 2
	clearflag FLAG_HIDE_DESERT_UNDERPASS_FOSSIL
	goto_if_set FLAG_CHOSE_CLAW_FOSSIL, Route111_EventScript_RootFossilDisappeared
	msgbox Route111_Text_ClawFossilDisappeared, MSGBOX_DEFAULT
	releaseall
	end

GenesisMirageApproach_EventScript_Enter::
	lockall
	checkitem ITEM_GO_GOGGLES
	goto_if_eq VAR_RESULT, FALSE, GenesisMirageApproach_NoGoggles
	callnative G2_MirageBeginEntry
	goto_if_eq VAR_RESULT, FALSE, GenesisMirageApproach_Unavailable
	warp MAP_GENESIS_MIRAGE_APPROACH, 19, 60
	waitstate
	releaseall
	end

GenesisMirageApproach_NoGoggles:
	callnative G2_MirageCheckLanguage
	goto_if_eq VAR_RESULT, TRUE, GenesisMirageApproach_NoGogglesSpanish
	msgbox GenesisMirageApproach_Text_NoGogglesEnglish, MSGBOX_DEFAULT
	releaseall
	end

GenesisMirageApproach_NoGogglesSpanish:
	msgbox GenesisMirageApproach_Text_NoGogglesSpanish, MSGBOX_DEFAULT
	releaseall
	end

GenesisMirageApproach_Unavailable:
	releaseall
	end

GenesisMirageApproach_Text_NoGogglesEnglish:
	.string "A tower shimmers beyond the sand.\p"
	.string "You need the GO-GOGGLES\n"
	.string "to cross safely.$"

GenesisMirageApproach_Text_NoGogglesSpanish:
	.string "Una torre brilla tras la arena.\p"
	.string "Necesitas las GAFAS AISLANTES\n"
	.string "para cruzar con seguridad.$"
