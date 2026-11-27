/*KJL***************************************
*    Language Internationalization Code    *
***************************************KJL*/
#include "3dc.h"
#include "inline.h"
#include "module.h"
#include "gamedef.h"


#include "langenum.h"
#include "language.h"
#include "huffman.hpp"

// DHM 12 Nov 97: hooks for C++ string handling code:
#include "strtab.hpp"

#define UseLocalAssert Yes
#include "ourasert.h"
#include "avp_menus.h"


#ifdef AVP_DEBUG_VERSION
	#define USE_LANGUAGE_TXT 0
#else
	#define USE_LANGUAGE_TXT 1
#endif

static char EmptyString[]="";

static char *TextStringPtr[MAX_NO_OF_TEXTSTRINGS] = { EmptyString };
static char *TextBufferPtr;

void InitTextStrings(void)
{
	char *filename;
	char *textPtr;
	int i;

	/* language select here! */
	GLOBALASSERT(AvP.Language>=0);
	GLOBALASSERT(AvP.Language<I_MAX_NO_OF_LANGUAGES);
	
#if MARINE_DEMO
	filename = "menglish.txt";
#elif ALIEN_DEMO
	filename = "aenglish.txt";
#elif USE_LANGUAGE_TXT
	filename = "language.txt";
#else
	filename = LanguageFilename[AvP.Language];
#endif
	TextBufferPtr = LoadTextFile(filename);
		
	if (TextBufferPtr == NULL) {
		/* NOTE:
		   if this load fails, then most likely the game is not 
		   installed correctly. 
		   SBF
		  */ 
		fprintf(stderr, "ERROR: unable to load %s language text file\n",
			 filename);
		exit(1);
	}
	
	if (!strncmp (TextBufferPtr, "REBCRIF1", 8))
	{
		textPtr = (char*)HuffmanDecompress((HuffmanPackage*)(TextBufferPtr)); 		
		DeallocateMem(TextBufferPtr);
		TextBufferPtr=textPtr;
	}
	else
	{
		textPtr = TextBufferPtr;
	}

	AddToTable( EmptyString );

	for (i=1; i<MAX_NO_OF_TEXTSTRINGS; i++)
	{	
		/* scan for a quote mark */
		while (*textPtr++ != '"')  {
			if (*textPtr == '@') {
				// should be an error as this language file
				// doesn't match the game.
				return; /* '@' should be EOF */
			}
		}

		/* now pointing to a text string after quote mark*/
		TextStringPtr[i] = textPtr;

		/* scan for a quote mark */
		while (*textPtr != '"')
		{	
			textPtr++;
		}

		/* change quote mark to zero terminator */
		*textPtr = 0;
		textPtr++;

		AddToTable( TextStringPtr[i] );
	}
}

void KillTextStrings(void)
{
	UnloadTextFile(LanguageFilename[AvP.Language],TextBufferPtr);

	UnloadTable();
}

char *GetTextString(enum TEXTSTRING_ID stringID)
{
	// Not good.
	// These strings do not exist in data.
	if (stringID > MIN_NEW_TEXTSTRINGS && stringID < MAX_NEW_TEXTSTRINGS) {
		switch (stringID) {
			case TEXTSTRING_MAINMENU_EXITGAME_HELP_NEW: return "Exit the game.";
			case TEXTSTRING_MAINMENU_CREDITS_NEW: return "Credits";
			case TEXTSTRING_MAINMENU_CREDITS_HELP_NEW: return "View the credits.";
			case TEXTSTRING_MULTIPLAYER_GENERATORBALANCE_NEW: return "Adaptive alien spawns";
			case TEXTSTRING_MULTIPLAYER_GENERATORBALANCE_UNITS_NEW: return "kills per death";
			case TEXTSTRING_MULTIPLAYER_GENERATORBALANCE_OFF_NEW: return "Off";
			case TEXTSTRING_MPHELP_GENERATORBALANCE_NEW: return "With AI aliens, the host speeds up or slows down alien spawning to match how the players are doing. The number is how many alien kills one player death counts as.";
			case TEXTSTRING_MULTIPLAYER_WAVE_NEW: return "Wave";
			case TEXTSTRING_MULTIPLAYER_HIVEREGROUPING_NEW: return "The aliens are regrouping";
			case TEXTSTRING_MULTIPLAYER_COOPWAVES_NEW: return "Co-op alien waves";
			case TEXTSTRING_MULTIPLAYER_COOPWAVES_CLASSIC_NEW: return "Classic";
			case TEXTSTRING_MULTIPLAYER_COOPWAVES_MODERN_NEW: return "Modern";
			case TEXTSTRING_MPHELP_COOPWAVES_NEW: return "Classic: aliens trickle in from the level's generators. Modern: endless waves, each bigger than the last, with predaliens and praetorians joining in later waves.";
			case TEXTSTRING_MULTIPLAYER_WAVECLEARED_NEW: return "cleared";
			case TEXTSTRING_MULTIPLAYER_ALIENSLEFT_NEW: return "aliens left";
			case TEXTSTRING_MULTIPLAYER_NEXTWAVEIN_NEW: return "Next wave in";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_NEW: return "Wave difficulty";
			case TEXTSTRING_MULTIPLAYER_SPAWN_NEW: return "Spawn";
			case TEXTSTRING_MPHELP_SPAWN_NEW: return "Play as the species above. If you are already playing, you switch the next time you respawn.";
			case TEXTSTRING_MULTIPLAYER_CHOOSESPECIES_NEW: return "Press Esc to choose your species";
			case TEXTSTRING_MULTIPLAYER_SPECIESNEXTRESPAWN_NEW: return "You will switch species when you next respawn";
			case TEXTSTRING_MULTIPLAYER_RESPAWNAFTERWAVE_NEW: return "You respawn when this wave is cleared. Press Use to watch another player.";
			case TEXTSTRING_MULTIPLAYER_TEAMWIPED_NEW: return "Everyone is down. Game over at wave";
			case TEXTSTRING_MPHELP_WAVEDIFFICULTY_NEW: return "Modern waves only. 1 is normal. Higher values multiply the wave size, spawn speed, number of aliens alive at once, alien health and the chance of predaliens and praetorians.";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_1_NEW: return "1";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_2_NEW: return "2";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_3_NEW: return "3";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_4_NEW: return "4";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_5_NEW: return "5";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_6_NEW: return "6";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_7_NEW: return "7";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_8_NEW: return "8";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_9_NEW: return "9";
			case TEXTSTRING_MULTIPLAYER_WAVEDIFFICULTY_10_NEW: return "10";
			case TEXTSTRING_MULTIPLAYER_BOSSPREDALIEN_NEW: return "Predalien pack incoming!";
			case TEXTSTRING_MULTIPLAYER_BOSSPRAETORIAN_NEW: return "Praetorians incoming!";
			default: break;
		}
	}

	/* web port: main menu title */
	if (stringID == TEXTSTRING_MAINMENU_TITLE) return "Aliens vs Predator";
	if (stringID == TEXTSTRING_MAINMENU_SUBTITLE) return "Gold Edition +";

	LOCALASSERT(stringID<MAX_NO_OF_TEXTSTRINGS);
	if (stringID < MAX_NO_OF_TEXTSTRINGS) {
		return TextStringPtr[stringID];
	}
	return EmptyString;
}
