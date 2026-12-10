/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 TheSuperHackers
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

#include "PreRTS.h"

#include "Common/ProRules.h"

#include "Common/Player.h"
#include "Common/Science.h"
#include "Common/SpecialPower.h"
#include "Common/SpecialPowerType.h"
#include "Common/ThingTemplate.h"
#include "Common/Upgrade.h"
#include "GameClient/GameText.h"
#include "GameLogic/GameLogic.h"

// TheSuperHackers @feature Evaluate host-enforced Pro Rules for units, upgrades, special powers, and sciences.
namespace ProRules
{

#if ENABLE_PRO_RULES

static Bool matchesAnyName(const AsciiString &name, const char *const *list)
{
	for (Int i = 0; list[i] != nullptr; ++i)
	{
		if (name.compare(list[i]) == 0)
			return TRUE;
	}
	return FALSE;
}

static Bool isAuroraTemplate(const ThingTemplate *tmplate)
{
	if (tmplate == nullptr)
		return FALSE;

	static const char *const s_auroraNames[] =
	{
		"AmericaJetAurora",
		"AirF_AmericaJetAurora",
		"SupW_AmericaJetAurora",
		"Lazr_AmericaJetAurora",
		"Boss_JetAurora",
		nullptr
	};
	return matchesAnyName(tmplate->getName(), s_auroraNames);
}

static Bool isSWGParticleCannonForPlayer(const Player *player, const ThingTemplate *tmplate)
{
	if (player == nullptr || tmplate == nullptr)
		return FALSE;

	return tmplate->getName().compare("SupW_AmericaParticleCannonUplink") == 0 &&
	       player->getSide().compare("AmericaSuperWeaponGeneral") == 0;
}

static Bool isAFGCombatChinookTemplate(const ThingTemplate *tmplate)
{
	if (tmplate == nullptr)
		return FALSE;

	// AirF_AmericaVehicleChinook is the USA Air Force General Combat Chinook (distinct from the Supply Chinook template).
	return tmplate->getName().compare("AirF_AmericaVehicleChinook") == 0;
}

#endif // ENABLE_PRO_RULES

UnsignedShort getActiveMask()
{
#if ENABLE_PRO_RULES
	if (TheGameLogic != nullptr)
		return (UnsignedShort)(TheGameLogic->getProRules() & PRO_RULE_ALL_MASK);
#endif
	return PRO_RULE_NONE;
}

Bool isEnabled()
{
	return getActiveMask() != PRO_RULE_NONE;
}

Bool hasRule(UnsignedShort ruleFlag)
{
	return (getActiveMask() & ruleFlag) != 0;
}

Bool isChinaNuclearSiloTemplate(const ThingTemplate *tmplate)
{
#if ENABLE_PRO_RULES
	if (tmplate == nullptr)
		return FALSE;

	static const char *const s_chinaSiloNames[] =
	{
		"ChinaNuclearMissileLauncher",
		"Tank_ChinaNuclearMissileLauncher",
		"Infa_ChinaNuclearMissileLauncher",
		"Nuke_ChinaNuclearMissileLauncher",
		"Boss_NuclearMissileLauncher",
		nullptr
	};
	return matchesAnyName(tmplate->getName(), s_chinaSiloNames);
#else
	(void)tmplate;
	return FALSE;
#endif
}

Bool isTerroristTemplate(const ThingTemplate *tmplate)
{
#if ENABLE_PRO_RULES
	if (tmplate == nullptr)
		return FALSE;

	static const char *const s_terroristNames[] =
	{
		"GLAInfantryTerrorist",
		"Chem_GLAInfantryTerrorist",
		"Demo_GLAInfantryTerrorist",
		"Slth_GLAInfantryTerrorist",
		"GC_Chem_GLAInfantryTerrorist",
		"GC_Slth_GLAInfantryTerrorist",
		nullptr
	};
	return matchesAnyName(tmplate->getName(), s_terroristNames);
#else
	(void)tmplate;
	return FALSE;
#endif
}

Bool isThingBannedForPlayer(const Player *player, const ThingTemplate *tmplate)
{
#if ENABLE_PRO_RULES
	const UnsignedShort mask = getActiveMask();
	if (mask == PRO_RULE_NONE || tmplate == nullptr)
		return FALSE;

	if ((mask & PRO_RULE_NO_AURORAS) != 0 && isAuroraTemplate(tmplate))
		return TRUE;

	if ((mask & PRO_RULE_NO_SUPERWEAPONS) != 0 && tmplate->isMaxSimultaneousDeterminedBySuperweaponRestriction())
	{
		// China always needs 1 Nuclear Silo for tank, shell, and mine upgrades; missile launch is disabled separately.
		if (isChinaNuclearSiloTemplate(tmplate))
			return FALSE;

		if ((mask & PRO_RULE_SWG_ONE_PARTICLE_CANNON) != 0 && isSWGParticleCannonForPlayer(player, tmplate))
			return FALSE;

		return TRUE;
	}
#else
	(void)player;
	(void)tmplate;
#endif
	return FALSE;
}

UnsignedInt getThingMaxSimultaneousOverride(const Player *player, const ThingTemplate *tmplate)
{
#if ENABLE_PRO_RULES
	const UnsignedShort mask = getActiveMask();
	if (mask == PRO_RULE_NONE || tmplate == nullptr)
		return 0;

	if ((mask & PRO_RULE_LIMIT_AFG_COMBAT_CHINOOK) != 0 && isAFGCombatChinookTemplate(tmplate))
		return 2;

	if ((mask & PRO_RULE_NO_SUPERWEAPONS) != 0 && tmplate->isMaxSimultaneousDeterminedBySuperweaponRestriction())
	{
		if (isChinaNuclearSiloTemplate(tmplate))
			return 1;

		if ((mask & PRO_RULE_SWG_ONE_PARTICLE_CANNON) != 0 && isSWGParticleCannonForPlayer(player, tmplate))
			return 1;
	}
#else
	(void)player;
	(void)tmplate;
#endif
	return 0;
}

Bool isUpgradeBanned(const UpgradeTemplate *upgrade)
{
#if ENABLE_PRO_RULES
	const UnsignedShort mask = getActiveMask();
	if (mask == PRO_RULE_NONE || upgrade == nullptr)
		return FALSE;

	const AsciiString &upgName = upgrade->getUpgradeName();
	if ((mask & PRO_RULE_NO_DEMO_UPGRADE) != 0 && upgName.compare("Demo_Upgrade_SuicideBomb") == 0)
		return TRUE;

	if ((mask & PRO_RULE_NO_TACTICAL_NUKE_MIG) != 0 && upgName.compare("Upgrade_ChinaTacticalNukeMig") == 0)
		return TRUE;

	if ((mask & PRO_RULE_NO_STEALTH_COMANCHE) != 0 && upgName.compare("AirF_Upgrade_StealthComanche") == 0)
		return TRUE;
#else
	(void)upgrade;
#endif
	return FALSE;
}

Bool isSpecialPowerBanned(const SpecialPowerTemplate *powerTemplate)
{
#if ENABLE_PRO_RULES
	const UnsignedShort mask = getActiveMask();
	if (mask == PRO_RULE_NONE || powerTemplate == nullptr)
		return FALSE;

	const SpecialPowerType spType = powerTemplate->getSpecialPowerType();

	// Whenever superweapons are banned, China Nuclear Silo is strictly tech-only and can never arm or fire its missile.
	if ((mask & PRO_RULE_NO_SUPERWEAPONS) != 0)
	{
		if (spType == SPECIAL_NEUTRON_MISSILE ||
		    spType == NUKE_SPECIAL_NEUTRON_MISSILE ||
		    spType == SUPW_SPECIAL_NEUTRON_MISSILE)
		{
			return TRUE;
		}
	}
#else
	(void)powerTemplate;
#endif
	return FALSE;
}

Bool hasSciencePrereqs(const Player *player, ScienceType science)
{
#if ENABLE_PRO_RULES
	const UnsignedShort mask = getActiveMask();
	if ((mask & PRO_RULE_AFG_CARPET_BOMB_RANK3) != 0 && TheScienceStore != nullptr)
	{
		const ScienceType afgCarpet = TheScienceStore->getScienceFromInternalName("SCIENCE_AirF_CarpetBomb");
		if (afgCarpet != SCIENCE_INVALID && science == afgCarpet)
		{
			return (player != nullptr && player->getRankLevel() >= 3);
		}
	}
#else
	(void)player;
	(void)science;
#endif
	return TRUE;
}

UnicodeString buildSummaryText(UnsignedShort mask)
{
	mask = (UnsignedShort)(mask & PRO_RULE_ALL_MASK);
	if (mask == PRO_RULE_NONE)
		return TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesOff", L"Pro Rules: OFF");

	if (mask == PRO_RULES_PRESET_3V3)
		return TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesPreset3v3", L"Pro Rules: 3v3 / Team Preset");

	if (mask == PRO_RULES_PRESET_FFA)
		return TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesPresetFFA", L"Pro Rules: Free-For-All Preset");

	return TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesCustom", L"Pro Rules: Custom");
}

} // namespace ProRules
