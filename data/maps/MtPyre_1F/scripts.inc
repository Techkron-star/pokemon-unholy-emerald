MtPyre_1F_MapScripts::
	.byte 0

MtPyre_1F_EventScript_CleanseTagWoman::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_CLEANSE_TAG, MtPyre_1F_EventScript_ReceivedCleanseTag
	msgbox MtPyre_1F_Text_TakeThisForYourOwnGood, MSGBOX_DEFAULT
	giveitem ITEM_CLEANSE_TAG
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_CLEANSE_TAG
	release
	end

MtPyre_1F_EventScript_ReceivedCleanseTag::
	msgbox MtPyre_1F_Text_ExplainCleanseTag, MSGBOX_DEFAULT
	release
	end

MtPyre_1F_EventScript_PokefanF::
	msgbox MtPyre_1F_Text_ComeToPayRespects, MSGBOX_NPC
	end

MtPyre_1F_EventScript_Man::
	msgbox MtPyre_1F_Text_RestingPlaceOfZigzagoon, MSGBOX_NPC
	end

MtPyre_1F_EventScript_RuneMedium::
	lock
	faceplayer
	callnative RuneVendor_CheckLanguage
	goto_if_eq VAR_RESULT, TRUE, MtPyre_1F_EventScript_RuneMediumSpanish
	message MtPyre_1F_Text_RuneMediumEnglish
	goto MtPyre_1F_EventScript_RuneMediumShop

MtPyre_1F_EventScript_RuneMediumSpanish::
	message MtPyre_1F_Text_RuneMediumSpanish

MtPyre_1F_EventScript_RuneMediumShop::
	waitmessage
	pokemart MtPyre_1F_Pokemart_Runes
	callnative RuneVendor_CheckLanguage
	goto_if_eq VAR_RESULT, TRUE, MtPyre_1F_EventScript_RuneMediumFarewellSpanish
	msgbox MtPyre_1F_Text_RuneMediumFarewellEnglish, MSGBOX_DEFAULT
	release
	end

MtPyre_1F_EventScript_RuneMediumFarewellSpanish::
	msgbox MtPyre_1F_Text_RuneMediumFarewellSpanish, MSGBOX_DEFAULT
	release
	end

	.align 2
MtPyre_1F_Pokemart_Runes:
	.2byte ITEM_RUNE_KINDNESS
	.2byte ITEM_RUNE_WRATH
	.2byte ITEM_RUNE_SLOTH
	.2byte ITEM_RUNE_PATIENCE
	.2byte ITEM_RUNE_GREED
	pokemartlistend

MtPyre_1F_Text_RuneMediumEnglish:
	.string "These runes hold the whispers\n"
	.string "of spirits. Take a look.$"

MtPyre_1F_Text_RuneMediumSpanish:
	.string "Estas runas guardan susurros\n"
	.string "de los espíritus. Echa un vistazo.$"

MtPyre_1F_Text_RuneMediumFarewellEnglish:
	.string "Your POKéMON can wear them from\n"
	.string "Summary, START, Enchantment.\p"
	.string "May the spirits watch over you.$"

MtPyre_1F_Text_RuneMediumFarewellSpanish:
	.string "Puedes equiparlas desde Resumen,\n"
	.string "START, Encantamiento.\p"
	.string "Que los espíritus te acompañen.$"

MtPyre_1F_Text_TakeThisForYourOwnGood:
	.string "All sorts of beings wander the slopes\n"
	.string "of MT. PYRE…\p"
	.string "There is no telling what may happen.\n"
	.string "Take this. It's for your own good.$"

MtPyre_1F_Text_ExplainCleanseTag:
	.string "Have a POKéMON hold that\n"
	.string "CLEANSE TAG.\p"
	.string "It will help ward off wild POKéMON.$"

MtPyre_1F_Text_ComeToPayRespects:
	.string "Did you come to pay your respect\n"
	.string "to the spirits of departed POKéMON?\p"
	.string "You must care for your POKéMON a lot.$"

MtPyre_1F_Text_RestingPlaceOfZigzagoon:
	.string "This is the final resting place of my\n"
	.string "ZIGZAGOON. I cherished it…$"

