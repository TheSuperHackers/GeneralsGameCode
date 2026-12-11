/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

// GameClient/Eva.cpp /////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine
#include "GameClient/ControlBar.h"
#include "GameClient/Eva.h"

#include "Common/GameUtility.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameLogic/GameLogic.h"
#include <Utility/erase_adapter.h>


//-------------------------------------------------------------------------------------------------
const char *const TheEvaMessageNames[] =
{
	"LOWPOWER",
	"INSUFFICIENTFUNDS",

	// TheSuperHackers @info Added in Zero Hour, with legacy names for Generals data in INI::parseEvaEvent:
	"SUPERWEAPONDETECTED_OWN_PARTICLECANNON",
	"SUPERWEAPONDETECTED_OWN_NUKE",
	"SUPERWEAPONDETECTED_OWN_SCUDSTORM",
  "SUPERWEAPONDETECTED_ALLY_PARTICLECANNON",
  "SUPERWEAPONDETECTED_ALLY_NUKE",
  "SUPERWEAPONDETECTED_ALLY_SCUDSTORM",
  "SUPERWEAPONDETECTED_ENEMY_PARTICLECANNON",
  "SUPERWEAPONDETECTED_ENEMY_NUKE",
  "SUPERWEAPONDETECTED_ENEMY_SCUDSTORM",
	"SUPERWEAPONLAUNCHED_OWN_PARTICLECANNON",
	"SUPERWEAPONLAUNCHED_OWN_NUKE",
	"SUPERWEAPONLAUNCHED_OWN_SCUDSTORM",
  "SUPERWEAPONLAUNCHED_ALLY_PARTICLECANNON",
  "SUPERWEAPONLAUNCHED_ALLY_NUKE",
  "SUPERWEAPONLAUNCHED_ALLY_SCUDSTORM",
  "SUPERWEAPONLAUNCHED_ENEMY_PARTICLECANNON",
  "SUPERWEAPONLAUNCHED_ENEMY_NUKE",
  "SUPERWEAPONLAUNCHED_ENEMY_SCUDSTORM",
  "SUPERWEAPONREADY_OWN_PARTICLECANNON",
  "SUPERWEAPONREADY_OWN_NUKE",
  "SUPERWEAPONREADY_OWN_SCUDSTORM",
  "SUPERWEAPONREADY_ALLY_PARTICLECANNON",
  "SUPERWEAPONREADY_ALLY_NUKE",
  "SUPERWEAPONREADY_ALLY_SCUDSTORM",
  "SUPERWEAPONREADY_ENEMY_PARTICLECANNON",
  "SUPERWEAPONREADY_ENEMY_NUKE",
  "SUPERWEAPONREADY_ENEMY_SCUDSTORM",

	"BUILDINGLOST",
	"BASEUNDERATTACK",
	"ALLYUNDERATTACK",
	"BEACONDETECTED",

	// TheSuperHackers @info Added in Zero Hour:
  "ENEMYBLACKLOTUSDETECTED",
  "ENEMYJARMENKELLDETECTED",
  "ENEMYCOLONELBURTONDETECTED",
  "OWNBLACKLOTUSDETECTED",
  "OWNJARMENKELLDETECTED",
  "OWNCOLONELBURTONDETECTED",

	"UNITLOST",
	"GENERALLEVELUP",
	"VEHICLESTOLEN",
	"BUILDINGSTOLEN",
	"CASHSTOLEN",
	"UPGRADECOMPLETE",
	"BUILDINGBEINGSTOLEN",

	// TheSuperHackers @info Added in Zero Hour:
	"BUILDINGSABOTAGED",
  "SUPERWEAPONLAUNCHED_OWN_GPS_SCRAMBLER",
  "SUPERWEAPONLAUNCHED_ALLY_GPS_SCRAMBLER",
  "SUPERWEAPONLAUNCHED_ENEMY_GPS_SCRAMBLER",
  "SUPERWEAPONLAUNCHED_OWN_SNEAK_ATTACK",
  "SUPERWEAPONLAUNCHED_ALLY_SNEAK_ATTACK",
  "SUPERWEAPONLAUNCHED_ENEMY_SNEAK_ATTACK",

	//****************************************************************************
	//Kris: Don't forget to add another handler below -- it's ghey-ly implemented.
	//****************************************************************************
};
static_assert(ARRAY_SIZE(TheEvaMessageNames) == EVA_COUNT, "Incorrect array size");

//-------------------------------------------------------------------------------------------------
const ShouldPlayFunc Eva::s_shouldPlayFuncs[] =
{
	Eva::shouldPlayLowPower,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
	Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
  Eva::shouldPlayGenericHandler,
};

#if RTS_GENERALS
//-------------------------------------------------------------------------------------------------
// TheSuperHackers @info Generals INI data uses one event name per superweapon for all launches.
// Copy its settings to the separate Own, Ally and Enemy launch events used by the shared code.
// Map the legacy detected names only to the Enemy events, matching Generals behavior.
struct EvaLegacyEventName
{
	const char *m_name;
	EvaMessage m_message;
};

static const EvaLegacyEventName TheEvaLegacyEventNames[] =
{
	{ "SUPERWEAPONDETECTED_PARTICLECANNON", EVA_SuperweaponDetected_Enemy_ParticleCannon },
	{ "SUPERWEAPONDETECTED_NUKE", EVA_SuperweaponDetected_Enemy_Nuke },
	{ "SUPERWEAPONDETECTED_SCUDSTORM", EVA_SuperweaponDetected_Enemy_ScudStorm },
	{ "SUPERWEAPONLAUNCHED_PARTICLECANNON", EVA_SuperweaponLaunched_Own_ParticleCannon },
	{ "SUPERWEAPONLAUNCHED_PARTICLECANNON", EVA_SuperweaponLaunched_Ally_ParticleCannon },
	{ "SUPERWEAPONLAUNCHED_PARTICLECANNON", EVA_SuperweaponLaunched_Enemy_ParticleCannon },
	{ "SUPERWEAPONLAUNCHED_NUKE", EVA_SuperweaponLaunched_Own_Nuke },
	{ "SUPERWEAPONLAUNCHED_NUKE", EVA_SuperweaponLaunched_Ally_Nuke },
	{ "SUPERWEAPONLAUNCHED_NUKE", EVA_SuperweaponLaunched_Enemy_Nuke },
	{ "SUPERWEAPONLAUNCHED_SCUDSTORM", EVA_SuperweaponLaunched_Own_ScudStorm },
	{ "SUPERWEAPONLAUNCHED_SCUDSTORM", EVA_SuperweaponLaunched_Ally_ScudStorm },
	{ "SUPERWEAPONLAUNCHED_SCUDSTORM", EVA_SuperweaponLaunched_Enemy_ScudStorm },
};
#endif

//------------------------------------------------------------------------------ INI::parseEvaEvent
void INI::parseEvaEvent( INI* ini )
{
	AsciiString name;

	// read the name
	const char* c = ini->getNextToken();
	name.set( c );

#if RTS_GENERALS
	Bool isLegacyName = FALSE;
	EvaCheckInfo *legacyCheck = nullptr;
	for (size_t i = 0; i < ARRAY_SIZE(TheEvaLegacyEventNames); ++i)
	{
		if (name.compareNoCase(TheEvaLegacyEventNames[i].m_name) != 0)
			continue;

		isLegacyName = TRUE;
		EvaCheckInfo *check = TheEva->newEvaCheckInfo( Eva::messageToName( TheEvaLegacyEventNames[i].m_message ) );
		if (!check) {
			// could be null because it already exists.
			continue;
		}

		if (legacyCheck) {
			// copy the definition parsed for the first message of this legacy name
			*check = *legacyCheck;
			check->m_message = TheEvaLegacyEventNames[i].m_message;
		} else {
			// parse the ini definition
			ini->initFromINI( check, check->getFieldParse() );
			legacyCheck = check;
		}
	}

	if (isLegacyName)
		return;
#endif

	EvaCheckInfo *check = TheEva->newEvaCheckInfo( name );
	if (!check) {
		// could be null because it already exists.
		return;
	}

	// parse the ini definition
	ini->initFromINI( check, check->getFieldParse() );
}

//----------------------------------------------------------------------------------- EvaSideSounds
static void parseSideSoundsList( INI *ini, void *instance, void *store, const void* userData )
{
	std::vector<EvaSideSounds> *sounds = (std::vector<EvaSideSounds>*) store;
	EvaSideSounds newSounds;

	ini->initFromINI( &newSounds, newSounds.getFieldParse() );

	// This could be made more efficient, but to be honest, it shouldn't be that slow.
	sounds->push_back(newSounds);
}

//----------------------------------------------------------------------------------- EvaSideSounds
const FieldParse EvaSideSounds::s_evaSideSounds[] =
{
	{ "Side",									INI::parseAsciiString,					nullptr,			offsetof( EvaSideSounds, m_side) },
	{ "Sounds",								INI::parseSoundsList,						nullptr,			offsetof( EvaSideSounds, m_soundNames) },
	{ nullptr, nullptr, nullptr, 0 },
};

//------------------------------------------------------------------------------------ EvaCheckInfo
EvaCheckInfo::EvaCheckInfo() :
	m_message(EVA_COUNT),
	m_priority(1), // lowest of all priorities
	m_framesBetweenChecks(900),	// 30 seconds at 30 fps
	m_framesToExpire(150) // 5 seconds at 30 fps
{


}

//-------------------------------------------------------------------------------------------------
const FieldParse EvaCheckInfo::s_evaEventInfo[] =
{
	{ "Priority",							INI::parseUnsignedInt,					nullptr,			offsetof( EvaCheckInfo, m_priority ) },
	{ "TimeBetweenChecksMS",	INI::parseDurationUnsignedInt,	nullptr,			offsetof( EvaCheckInfo, m_framesBetweenChecks ) },
	{ "ExpirationTimeMS",			INI::parseDurationUnsignedInt,	nullptr,			offsetof( EvaCheckInfo, m_framesToExpire) },
	{ "SideSounds",						parseSideSoundsList,						nullptr,			offsetof( EvaCheckInfo, m_evaSideSounds ) },
	{ nullptr, nullptr, nullptr, 0 },

};

//-------------------------------------------------------------------------------------------------
EvaCheck::EvaCheck() :
	m_evaInfo(nullptr),
	m_triggeredOnFrame(TRIGGEREDON_NOT),
	m_timeForNextCheck(NEXT_CHECK_NOW),
	m_alreadyPlayed(FALSE)
{

}

//-------------------------------------------------------------------------------------------------
Eva::Eva() :
	m_localPlayer(nullptr),
	m_previousBuildingCount(0),
	m_previousUnitCount(0),
	m_enabled(TRUE)
{

	for (Int i = 0; i < EVA_COUNT; ++i) {
		m_shouldPlay[i] = FALSE;
	}
}

//-------------------------------------------------------------------------------------------------
Eva::~Eva()
{
	EvaCheckInfoPtrVecIt it;
	for (it = m_allCheckInfos.begin(); it != m_allCheckInfos.end(); ++it) {
		deleteInstance(*it);
	}
}

//-------------------------------------------------------------------------------------------------
void Eva::init()
{
	// parse the INI here, etc.
	INI ini;
	ini.loadFileDirectory( "Data\\INI\\Eva", INI_LOAD_OVERWRITE, nullptr);
}

//-------------------------------------------------------------------------------------------------
void Eva::reset()
{
	m_previousUnitCount = 0;
	m_previousBuildingCount = 0;

	// remove all pending counters, etc, here.
	m_checks.clear();

	// remove all things flagged as "need to play"
	for (Int i = 0; i < EVA_COUNT; ++i) {
		m_shouldPlay[i] = FALSE;
	}

	// If we were previously disabled, re-enable ourselves.
	m_enabled = TRUE;
}

//-------------------------------------------------------------------------------------------------
void Eva::update()
{
	if (!m_enabled) {
		return;
	}

	m_localPlayer = rts::getObservedOrLocalPlayer();
	UnsignedInt frame = TheGameLogic->getFrame();

	// Don't update for the first few frames. This way, we don't have to deal with our initial power
	// being 0, etc.
	if (frame < 2) {
		return;
	}

	for (Int mesg = (Int)EVA_FIRST; mesg < (Int)EVA_COUNT; ++mesg) {
		if (isTimeForCheck((EvaMessage)mesg, frame)) {
			if (messageShouldPlay((EvaMessage)mesg, frame)) {
				playMessage((EvaMessage)mesg, frame);
			}
		}
	}

	processPlayingMessages(frame);
	m_localPlayer = nullptr;

	// Reset all of the flags that have been set to true that haven't actually been probed, because
	// they will need to trigger again to be valid messages.
	for (Int i = EVA_FIRST; i < EVA_COUNT; ++i) {
		m_shouldPlay[i] = FALSE;
	}
}

//-------------------------------------------------------------------------------------------------
EvaMessage Eva::nameToMessage(const AsciiString& name)
{
	for (Int i = EVA_FIRST; i < EVA_COUNT; ++i) {
		if (name.compareNoCase(TheEvaMessageNames[i]) == 0) {
			return (EvaMessage) i;
		}
	}

	DEBUG_CRASH(("Invalid requested Eva message translation :%s: jkmcd", name.str()));
	return EVA_Invalid;
}

//-------------------------------------------------------------------------------------------------
AsciiString Eva::messageToName(EvaMessage message)
{
  if (message >= EVA_FIRST && message < EVA_COUNT)
		return TheEvaMessageNames[message];

	DEBUG_CRASH(("Invalid requested Eva message translation. jkmcd"));
	return AsciiString::TheEmptyString;
}

//-------------------------------------------------------------------------------------------------
EvaCheckInfo *Eva::newEvaCheckInfo(AsciiString name)
{
	EvaMessage mesg = nameToMessage(name);

	// Only return a new one if there isn't an existing one.
	EvaCheckInfoPtrVecIt it;
	for (it = m_allCheckInfos.begin(); it != m_allCheckInfos.end(); ++it) {
		if (*it && (*it)->m_message == mesg)
			return nullptr;
	}

	EvaCheckInfo *checkInfo = newInstance(EvaCheckInfo);
	m_allCheckInfos.push_back(checkInfo);
	checkInfo->m_message = mesg;
	return checkInfo;
}

//-------------------------------------------------------------------------------------------------
const EvaCheckInfo *Eva::getEvaCheckInfo(AsciiString name)
{
	EvaMessage mesg = nameToMessage(name);

	// Only return a new one if there isn't an existing one.
	EvaCheckInfoPtrVecIt it;
	for (it = m_allCheckInfos.begin(); it != m_allCheckInfos.end(); ++it) {
		if (*it && (*it)->m_message == mesg)
			return *it;
	}

	return nullptr;
}

//-------------------------------------------------------------------------------------------------
void Eva::setShouldPlay(EvaMessage messageToPlay)
{
	m_shouldPlay[messageToPlay] = TRUE;

  // DEBUG_LOG( ( "Eva message %s play requested", messageToName( messageToPlay).str() ) );
}

//-------------------------------------------------------------------------------------------------
void Eva::setEvaEnabled(Bool enabled)
{
	// clear out any waiting messages.
	for (Int i = EVA_FIRST; i < EVA_COUNT; ++i) {
		m_shouldPlay[i] = FALSE;
	}
	m_enabled = enabled;
}

//-------------------------------------------------------------------------------------------------
Bool Eva::isTimeForCheck(EvaMessage messageToTest, UnsignedInt currentFrame) const
{
	EvaCheckVec::const_iterator it;
	for (it = m_checks.begin(); it != m_checks.end(); ++it) {
		if (it->m_evaInfo->m_message == messageToTest) {
			return FALSE;
		}
	}

	return TRUE;
}

//-------------------------------------------------------------------------------------------------
Bool Eva::messageShouldPlay(EvaMessage messageToTest, UnsignedInt currentFrame) const
{
	if (m_localPlayer == nullptr) {
		return FALSE;
	}

	static_assert(ARRAY_SIZE(s_shouldPlayFuncs) == EVA_COUNT, "Incorrect array size");

	m_messageBeingTested = messageToTest;
	return s_shouldPlayFuncs[messageToTest](m_localPlayer);
}

//-------------------------------------------------------------------------------------------------
Bool Eva::shouldPlayLowPower( Player *localPlayer )
{

	// @todo make eva sensitive to whether player can do anything about it...
	// "Low power, Low power, Low power, yadda yadda yadda..."
	//const ThingTemplate *chinaReactorTemplate = findTemplate(;
	//const ThingTemplate *americanReactorTemplate;
	//if ( chinaReactorTemplate && americanReactorTemplate )
	//{
	//	if ( ! (localPlayer->canBuild(chinaReactorTemplate) || localPlayer->canBuild(americanReactorTemplate)) )
	//		return FALSE
	//}


	return !localPlayer->getEnergy()->hasSufficientPower();
}

//-------------------------------------------------------------------------------------------------
Bool Eva::shouldPlayGenericHandler( Player * )
{
	if (TheEva->m_shouldPlay[TheEva->m_messageBeingTested]) {
		TheEva->m_shouldPlay[TheEva->m_messageBeingTested] = FALSE;
		return TRUE;
	}
	return FALSE;
}

//-------------------------------------------------------------------------------------------------
void Eva::playMessage(EvaMessage messageToTest, UnsignedInt currentFrame)
{
	EvaCheck check;
	check.m_evaInfo = getEvaCheckInfo(Eva::messageToName(messageToTest));
	if (!check.m_evaInfo) {
		return;
	}

	check.m_timeForNextCheck = currentFrame + check.m_evaInfo->m_framesBetweenChecks;
	check.m_triggeredOnFrame = currentFrame;
	check.m_alreadyPlayed = FALSE;

	m_checks.push_back(check);
}

//-------------------------------------------------------------------------------------------------
struct EvaCheckIsFinished
{
	explicit EvaCheckIsFinished(UnsignedInt currentFrame) : m_currentFrame(currentFrame) {}

	Bool operator()(const EvaCheck& check) const
	{
		// These are requests that will be available next frame because they've played.
		if (check.m_timeForNextCheck <= m_currentFrame + 1 && check.m_alreadyPlayed)
		{
			return true;
		}

		// These are requests that never got a chance to play and have since expired.
		return check.m_triggeredOnFrame + check.m_evaInfo->m_framesToExpire <= m_currentFrame && !check.m_alreadyPlayed;
	}

	UnsignedInt m_currentFrame;
};

//-------------------------------------------------------------------------------------------------
void Eva::processPlayingMessages(UnsignedInt currentFrame)
{
	// First pass, remove all the objects that can check after this frame.
	std::erase_if(m_checks, EvaCheckIsFinished(currentFrame));

	// It's possible, although unlikely, that we removed everything in the list.
	if (m_checks.begin() == m_checks.end()) {
		return;
	}

	// If we're currently playing some audio, we're done.
	if (m_evaSpeech.isCurrentlyPlaying()) {
		return;
	}

	// Okay. No one is currently playing anything, so lets find an event and trigger it.
	EvaCheckVecIt storedIt = m_checks.end();

	UnsignedInt highestPriority = 0;
	for (EvaCheckVecIt it = m_checks.begin(); it != m_checks.end(); ++it) {
		if (it->m_evaInfo->m_priority > highestPriority && !it->m_alreadyPlayed) {
			storedIt = it;
			highestPriority = it->m_evaInfo->m_priority;
		}
	}

	// There wasn't anything waiting to play.
	if (storedIt == m_checks.end()) {
		return;
	}

	// We've got a winner!
	AsciiString side = rts::getObservedOrLocalPlayer()->getSide();
	Int numSides = storedIt->m_evaInfo->m_evaSideSounds.size();

  // clear it. If we can't find the side we want, don't play anything
  m_evaSpeech.setEventName(AsciiString::TheEmptyString);

	for (Int i = 0; i < numSides; ++i) {
		if (side.compareNoCase(storedIt->m_evaInfo->m_evaSideSounds[i].m_side) == 0) {
			// Its this one.
			if (!storedIt->m_evaInfo->m_evaSideSounds[i].m_soundNames.empty()) {
				Int soundToPlay = GameClientRandomValue(0, storedIt->m_evaInfo->m_evaSideSounds[i].m_soundNames.size() - 1);
				m_evaSpeech.setEventName(storedIt->m_evaInfo->m_evaSideSounds[i].m_soundNames[soundToPlay]);
			}
      break;
		}
	}

	// Update the entry
	storedIt->m_alreadyPlayed = true;
	storedIt->m_timeForNextCheck = currentFrame + storedIt->m_evaInfo->m_framesBetweenChecks;

	// Now that we correctly filter messages, we need to set the player index for who should hear the
	// sound to the local player.
	m_evaSpeech.setPlayerIndex(m_localPlayer->getPlayerIndex());

	m_evaSpeech.setPlayingHandle(TheAudio->addAudioEvent(&m_evaSpeech));
}

//-------------------------------------------------------------------------------------------------
/** Parses the name of an Eva message from an INI file */
//-------------------------------------------------------------------------------------------------
/*static*/void Eva::parseEvaMessageFromIni( INI * ini, void *instance, void *store, const void* userData )
{
  const char *token = ini->getNextToken();

  EvaMessage message = nameToMessage( token );
  if ( message == EVA_Invalid )
  {
    // debug message already displayed
    throw ERROR_BAD_INI;
  }

  *((EvaMessage *)store) = message;
}

//-------------------------------------------------------------------------------------------------
Eva *TheEva = nullptr;

