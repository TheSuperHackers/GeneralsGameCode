/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 TheSuperHackers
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

#pragma once

#include "Lib/BaseType.h"
#include "Common/AsciiString.h"
#include "Common/GameDefines.h"
#include "Common/UnicodeString.h"

class Player;
class ThingTemplate;
class UpgradeTemplate;
class SpecialPowerTemplate;

enum ScienceType CPP_11(: Int);

// TheSuperHackers @feature Host-configurable Pro Rules bitmask for custom matches.
enum ProRuleFlags
{
	PRO_RULE_NONE                      = 0,
	PRO_RULE_NO_SUPERWEAPONS           = (1 << 0), // 0x0001: Ban superweapons (China is always allowed max 1 Nuclear Silo for upgrades only, launch disabled)
	PRO_RULE_SWG_ONE_PARTICLE_CANNON   = (1 << 1), // 0x0002: Allow USA Superweapon General max 1 Particle Cannon
	PRO_RULE_NO_AURORAS                = (1 << 2), // 0x0004: Ban all USA Aurora and Aurora Alpha bombers
	PRO_RULE_NO_DEMO_BIKES             = (1 << 3), // 0x0008: Block GLA Terrorists from Combat Cycles; GLA Demolition General Combat Cycle spawns with GLA Rebel
	PRO_RULE_NO_DEMO_UPGRADE           = (1 << 4), // 0x0010: Ban GLA Demolition General Palace Demolitions upgrade (Free-For-All)
	PRO_RULE_NO_TACTICAL_NUKE_MIG      = (1 << 5), // 0x0020: Ban China Nuke General Tactical Nuke MiG upgrade (Neutron Shells and Mines remain allowed)
	PRO_RULE_NO_STEALTH_COMANCHE       = (1 << 6), // 0x0040: Ban USA Air Force General Stealth Comanche upgrade
	PRO_RULE_LIMIT_AFG_COMBAT_CHINOOK  = (1 << 7), // 0x0080: Limit USA Air Force General Combat Chinook to max 2
	PRO_RULE_AFG_CARPET_BOMB_RANK3     = (1 << 8), // 0x0100: Require Rank 3 (3-Star General) for USA Air Force General Carpet Bombing

	PRO_RULE_COUNT                     = 9,
	PRO_RULE_ALL_MASK                  = 0x01FF,

	// Team / 3v3 Pro Rules preset: 0 superweapons (China Nuclear Silo tech-only), GLA Demolition General Demolitions upgrade allowed, USA Air Force General Carpet Bombing at Rank 3
	PRO_RULES_PRESET_3V3               = (PRO_RULE_NO_SUPERWEAPONS |
	                                      PRO_RULE_NO_AURORAS |
	                                      PRO_RULE_NO_DEMO_BIKES |
	                                      PRO_RULE_NO_TACTICAL_NUKE_MIG |
	                                      PRO_RULE_NO_STEALTH_COMANCHE |
	                                      PRO_RULE_LIMIT_AFG_COMBAT_CHINOOK |
	                                      PRO_RULE_AFG_CARPET_BOMB_RANK3),

	// Free-For-All Pro Rules preset: 3v3 rules + USA Superweapon General gets 1 Particle Cannon + GLA Demolition General Demolitions upgrade banned
	PRO_RULES_PRESET_FFA               = (PRO_RULES_PRESET_3V3 |
	                                      PRO_RULE_SWG_ONE_PARTICLE_CANNON |
	                                      PRO_RULE_NO_DEMO_UPGRADE),

	PRO_RULES_DEFAULT_PRESET           = PRO_RULES_PRESET_3V3
};

namespace ProRules
{
	UnsignedShort getActiveMask();
	Bool isEnabled();
	Bool hasRule(UnsignedShort ruleFlag);

	// Unit and structure build restrictions (shared between GameClient UI and GameLogic)
	Bool isThingBannedForPlayer(const Player *player, const ThingTemplate *tmplate);
	UnsignedInt getThingMaxSimultaneousOverride(const Player *player, const ThingTemplate *tmplate);

	// Upgrade, SpecialPower, Science, and Transport restrictions
	Bool isUpgradeBanned(const UpgradeTemplate *upgrade);
	Bool isSpecialPowerBanned(const SpecialPowerTemplate *powerTemplate);
	Bool hasSciencePrereqs(const Player *player, ScienceType science);
	Bool isTerroristTemplate(const ThingTemplate *tmplate);
	Bool isChinaNuclearSiloTemplate(const ThingTemplate *tmplate);

	// Human-readable summary for lobby tooltips and chat announcements
	UnicodeString buildSummaryText(UnsignedShort mask);
}
