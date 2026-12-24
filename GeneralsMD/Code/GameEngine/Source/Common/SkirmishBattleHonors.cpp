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

///////////////////////////////////////////////////////////////////////////////////////
// FILE: SkirmishBattleHonors.cpp
// Author: Matthew D. Campbell, April 2002
// Description: Saving/Loading of skirmish battle honors info
///////////////////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------------
// SYSTEM INCLUDES ////////////////////////////////////////////////////////////
//-----------------------------------------------------------------------------
#include "PreRTS.h"    // This must go first in EVERY cpp file in the GameEngine

//-----------------------------------------------------------------------------
// USER INCLUDES //////////////////////////////////////////////////////////////
//-----------------------------------------------------------------------------
#include "Common/UserPreferences.h"
#include "Common/SkirmishBattleHonors.h"
#include "Common/Player.h"
#include "Common/PlayerTemplate.h"
#include "Common/QuotedPrintable.h"
#include "Common/MultiplayerSettings.h"
#include "GameClient/ClientInstance.h"
#include "GameClient/MapUtil.h"

//-----------------------------------------------------------------------------
// DEFINES ////////////////////////////////////////////////////////////////////
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// PRIVATE TYPES //////////////////////////////////////////////////////////////
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// PRIVATE DATA ///////////////////////////////////////////////////////////////
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// PUBLIC DATA ////////////////////////////////////////////////////////////////
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// PRIVATE PROTOTYPES /////////////////////////////////////////////////////////
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// PRIVATE FUNCTIONS //////////////////////////////////////////////////////////
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// PUBLIC FUNCTIONS ///////////////////////////////////////////////////////////
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// SkirmishBattleHonors base class
//-----------------------------------------------------------------------------

SkirmishBattleHonors::SkirmishBattleHonors()
{
	loadFromIniFile();
}

SkirmishBattleHonors::~SkirmishBattleHonors()
{
}

Bool SkirmishBattleHonors::loadFromIniFile()
{
	if (rts::ClientInstance::getInstanceId() > 1u)
	{
		AsciiString fname;
		fname.format("SkirmishStats_Instance%.2u.ini", rts::ClientInstance::getInstanceId());
		return load(fname);
	}

	return load("SkirmishStats.ini");
}

void SkirmishBattleHonors::setWins(Int val)
{
	setInt("Wins", val);
}

Int SkirmishBattleHonors::getWins() const
{
	return getInt("Wins", 0);
}

void SkirmishBattleHonors::setLosses(Int val)
{
	setInt("Losses", val);
}

Int SkirmishBattleHonors::getLosses() const
{
	return getInt("Losses", 0);
}

void SkirmishBattleHonors::setWinStreak(Int val)
{
	setInt("WinStreak", val);
}

Int SkirmishBattleHonors::getWinStreak() const
{
	return getInt("WinStreak", 0);
}

void SkirmishBattleHonors::setBestWinStreak(Int val)
{
	setInt("BestWinStreak", val);
}

Int SkirmishBattleHonors::getBestWinStreak() const
{
	return getInt("BestWinStreak", 0);
}

void SkirmishBattleHonors::setChallengeMedals(Int val)
{
	setInt("Challenge", val);
}

Int SkirmishBattleHonors::getChallengeMedals() const
{
	return getInt("Challenge", 0);
}

void SkirmishBattleHonors::setBuiltSCUD()
{
	setBool("SCUD", TRUE);
}

Bool SkirmishBattleHonors::builtSCUD() const
{
	return getBool("SCUD", FALSE);
}

void SkirmishBattleHonors::setBuiltParticleCannon()
{
	setBool("PPC", TRUE);
}

Bool SkirmishBattleHonors::builtParticleCannon() const
{
	return getBool("PPC", FALSE);
}

void SkirmishBattleHonors::setBuiltNuke()
{
	setBool("Nuke", TRUE);
}

Bool SkirmishBattleHonors::builtNuke() const
{
	return getBool("Nuke", FALSE);
}

void SkirmishBattleHonors::setHonors(Int which)
{
	Int honors = getInt("Honors", 0);
	setInt("Honors", honors | which);
}

Int SkirmishBattleHonors::getHonors() const
{
	return getInt("Honors", 0);
}

// TheSuperHackers @bugfix bobtista 29/11/2026 Keep backslash map paths in medal keys on every platform so saved medals stay readable.
static AsciiString getEnduranceMedalKey(const AsciiString& mapName, Int difficulty)
{
	AsciiString path;
	for (const char* c = mapName.str(); *c; ++c)
	{
		path.concat(*c == '/' ? '\\' : *c);
	}

	AsciiString key;
	key.format("%s_%d", path.str(), difficulty);
	return key;
}

void SkirmishBattleHonors::setEnduranceMedal(AsciiString mapName, Int difficulty, int numAIs)
{
	setInt(getEnduranceMedalKey(mapName, difficulty), numAIs);
}

Int SkirmishBattleHonors::getEnduranceMedal(AsciiString mapName, Int difficulty) const
{
	return getInt(getEnduranceMedalKey(mapName, difficulty), 0);
}

void SkirmishBattleHonors::setLastGeneral(AsciiString val)
{
	setAsciiString("LastHouse", val);
}

AsciiString SkirmishBattleHonors::getLastGeneral() const
{
	return getAsciiString("LastHouse", AsciiString::TheEmptyString);
}

void SkirmishBattleHonors::setNumGamesLoyal(Int val)
{
	setInt("LoyalGames", val);
}

Int SkirmishBattleHonors::getNumGamesLoyal() const
{
	return getInt("LoyalGames", 0);
}

void SkirmishBattleHonors::setUSACampaignComplete(GameDifficulty difficulty)
{
	AsciiString key;
	key.format("USACampaign_%d", (int)difficulty);
	setInt(key, 1);
}

Bool SkirmishBattleHonors::getUSACampaignComplete(GameDifficulty difficulty) const
{
	AsciiString key;
	key.format("USACampaign_%d", (int)difficulty);
	return (getInt(key, 0) != 0);
}

void SkirmishBattleHonors::setCHINACampaignComplete(GameDifficulty difficulty)
{
	AsciiString key;
	key.format("CHINACampaign_%d", (int)difficulty);
	setInt(key, 1);
}

Bool SkirmishBattleHonors::getCHINACampaignComplete(GameDifficulty difficulty) const
{
	AsciiString key;
	key.format("CHINACampaign_%d", (int)difficulty);
	return (getInt(key, 0) != 0);
}

void SkirmishBattleHonors::setGLACampaignComplete(GameDifficulty difficulty)
{
	AsciiString key;
	key.format("GLACampaign_%d", (int)difficulty);
	setInt(key, 1);
}

Bool SkirmishBattleHonors::getGLACampaignComplete(GameDifficulty difficulty) const
{
	AsciiString key;
	key.format("GLACampaign_%d", (int)difficulty);
	return (getInt(key, 0) != 0);
}

void SkirmishBattleHonors::setChallengeCampaignComplete(Int challenge, GameDifficulty difficulty)
{
	AsciiString key;
	key.format("ChallengeCampaign%d_%d", challenge, (int)difficulty);
	setInt(key, 1);
}

Bool SkirmishBattleHonors::getChallengeCampaignComplete(Int challenge, GameDifficulty difficulty) const
{
	AsciiString key;
	key.format("ChallengeCampaign%d_%d", challenge, (int)difficulty);
	return (getInt(key, 0) != 0);
}
