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

#include "PreRTS.h"

#include "GameClient/ProRulesGUI.h"

#include "GameClient/Display.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetCheckBox.h"
#include "GameClient/GadgetPushButton.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/GameText.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/WinInstanceData.h"
#include "GameNetwork/GameInfo.h"

namespace ProRulesGUI
{

#if ENABLE_PRO_RULES

struct RuleDescriptor
{
	UnsignedShort flag;
	const char *labelKey;
	const wchar_t *labelFallback;
	const char *tooltipKey;
	const wchar_t *tooltipFallback;
};

static const RuleDescriptor s_ruleDescriptors[PRO_RULE_COUNT] =
{
	{
		PRO_RULE_NO_SUPERWEAPONS,
		"GUI:ProRuleNoSW",
		L"Ban Superweapons (China Allowed 1 Silo for Upgrades)",
		"TOOLTIP:ProRuleNoSW",
		L"Forbids Particle Cannons and Scud Storms; China factions may still build 1 Nuclear Silo strictly for upgrades (missile launch disabled)."
	},
	{
		PRO_RULE_SWG_ONE_PARTICLE_CANNON,
		"GUI:ProRuleSWGOnePC",
		L"Allow USA Superweapon General 1 Particle Cannon (FFA)",
		"TOOLTIP:ProRuleSWGOnePC",
		L"Permits USA Superweapon General to build at most 1 Particle Cannon."
	},
	{
		PRO_RULE_NO_AURORAS,
		"GUI:ProRuleNoAuroras",
		L"Ban All USA Auroras & Aurora Alphas",
		"TOOLTIP:ProRuleNoAuroras",
		L"Forbids training Aurora and Aurora Alpha bombers across all USA factions."
	},
	{
		PRO_RULE_NO_DEMO_BIKES,
		"GUI:ProRuleNoDemoBikes",
		L"Ban GLA Demolition Bikes (Spawn Rebel & Block Terrorist)",
		"TOOLTIP:ProRuleNoDemoBikes",
		L"GLA Demolition General Combat Cycles spawn with a Rebel instead of a Terrorist; blocks Terrorists from mounting bikes."
	},
	{
		PRO_RULE_NO_DEMO_UPGRADE,
		"GUI:ProRuleNoDemoUpgrade",
		L"Ban GLA Demolition General Demolitions Upgrade (FFA)",
		"TOOLTIP:ProRuleNoDemoUpgrade",
		L"Disables GLA Demolition General's Palace Demolitions suicide upgrade (banned in Free-For-All, allowed in 3v3)."
	},
	{
		PRO_RULE_NO_TACTICAL_NUKE_MIG,
		"GUI:ProRuleNoNukeMig",
		L"Ban China Nuke General Tactical Nuke MiG Upgrade",
		"TOOLTIP:ProRuleNoNukeMig",
		L"Disables China Nuke General Tactical Nuke MiG upgrade while keeping Neutron Shells and Neutron Mines allowed."
	},
	{
		PRO_RULE_NO_STEALTH_COMANCHE,
		"GUI:ProRuleNoStealthComanche",
		L"Ban USA Air Force General Stealth Comanche Upgrade",
		"TOOLTIP:ProRuleNoStealthComanche",
		L"Disables the USA Air Force General Stealth Comanche upgrade while allowing normal unstealthed Comanches."
	},
	{
		PRO_RULE_LIMIT_AFG_COMBAT_CHINOOK,
		"GUI:ProRuleLimitCombatChinook",
		L"Limit USA Air Force General Combat Chinooks (Max 2)",
		"TOOLTIP:ProRuleLimitCombatChinook",
		L"Caps USA Air Force General Combat Chinooks at 2 active or queued; Supply Chinooks remain unlimited."
	},
	{
		PRO_RULE_AFG_CARPET_BOMB_RANK3,
		"GUI:ProRuleAFGCarpetRank3",
		L"Require Rank 3 for USA Air Force General Carpet Bombing",
		"TOOLTIP:ProRuleAFGCarpetRank3",
		L"Prevents USA Air Force General from purchasing B-3 Carpet Bombing at Rank 1; unlocks at Rank 3 (3-Star General)."
	}
};

// Staging screen state
static GameWindow *s_stagingParent = nullptr;
static GameWindow *s_templateCheckBox = nullptr;
static GameWindow *s_templateButton = nullptr;
static GameWindow *s_focusRestoreWindow = nullptr;
static GameWindow *s_stagingCheckBox = nullptr;
static GameWindow *s_stagingRulesButton = nullptr;
static ProRulesGetGameFunc s_getGameFunc = nullptr;
static ProRulesChangedCallback s_onChangedCallback = nullptr;
static Bool s_canEdit = FALSE;
static Bool s_mapSelectOpen = FALSE;
static Bool s_isSyncingUI = FALSE;
static UnsignedShort s_lastCustomMask = PRO_RULES_DEFAULT_PRESET;

// Modal dialog state
static GameWindow *s_modalPanel = nullptr;
static GameWindow *s_modalTitle = nullptr;
static GameWindow *s_modalStatusLabel = nullptr;
static GameWindow *s_modalRuleChecks[PRO_RULE_COUNT] = { nullptr };
static GameWindow *s_modalPreset3v3Btn = nullptr;
static GameWindow *s_modalPresetFFABtn = nullptr;
static GameWindow *s_modalClearBtn = nullptr;
static GameWindow *s_modalApplyBtn = nullptr;
static GameWindow *s_modalCancelBtn = nullptr;
static Bool s_modalEditable = FALSE;

static Int scaleX(Int x800)
{
	if (TheDisplay == nullptr)
		return x800;
	return REAL_TO_INT((Real)x800 * (Real)TheDisplay->getWidth() / (Real)DEFAULT_DISPLAY_WIDTH);
}

static Int scaleY(Int y600)
{
	if (TheDisplay == nullptr)
		return y600;
	return REAL_TO_INT((Real)y600 * (Real)TheDisplay->getHeight() / (Real)DEFAULT_DISPLAY_HEIGHT);
}

static void closeRulesModal(Bool restoreFocus = TRUE);

// Moves keyboard focus to the next or previous enabled control inside the modal, wrapping around.
// The window manager's own tab traversal is disabled while a modal window is active.
static void focusNextModalControl(GameWindow *current, Int direction)
{
	GameWindow *order[PRO_RULE_COUNT + 5];
	Int count = 0;
	order[count++] = s_modalPreset3v3Btn;
	order[count++] = s_modalPresetFFABtn;
	order[count++] = s_modalClearBtn;
	for (Int i = 0; i < PRO_RULE_COUNT; ++i)
		order[count++] = s_modalRuleChecks[i];
	order[count++] = s_modalApplyBtn;
	order[count++] = s_modalCancelBtn;

	Int start = -1;
	for (Int i = 0; i < count; ++i)
	{
		if (order[i] == current)
		{
			start = i;
			break;
		}
	}
	if (start < 0)
		start = (direction > 0) ? count - 1 : 0;

	for (Int step = 1; step <= count; ++step)
	{
		const Int index = (start + direction * step + count * 2) % count;
		GameWindow *candidate = order[index];
		if (candidate != nullptr && candidate->winGetEnabled())
		{
			TheWindowManager->winSetFocus(candidate);
			return;
		}
	}
}

// Handles Tab, arrow keys and Escape for controls inside the modal. Returns TRUE when the key was consumed.
static Bool handleModalNavigationKey(GameWindow *window, WindowMsgData mData1, WindowMsgData mData2)
{
	if (s_modalPanel == nullptr || window->winGetParent() != s_modalPanel)
		return FALSE;

	const UnsignedByte key = (UnsignedByte)mData1;
	const UnsignedByte state = (UnsignedByte)mData2;
	switch (key)
	{
		case KEY_ESC:
			if (BitIsSet(state, KEY_STATE_UP))
				closeRulesModal();
			return TRUE;

		case KEY_TAB:
		case KEY_DOWN:
		case KEY_RIGHT:
			if (BitIsSet(state, KEY_STATE_DOWN))
				focusNextModalControl(window, 1);
			return TRUE;

		case KEY_UP:
		case KEY_LEFT:
			if (BitIsSet(state, KEY_STATE_DOWN))
				focusNextModalControl(window, -1);
			return TRUE;

		default:
			return FALSE;
	}
}

// TheSuperHackers @feature Ignore right clicks on Pro Rules checkboxes, because the default checkbox input
// clears the box without sending GBM_SELECTED, which would bypass the dependent rule synchronization.
static WindowMsgHandledType ProRulesCheckBoxInput(GameWindow *window, UnsignedInt msg,
                                                  WindowMsgData mData1, WindowMsgData mData2)
{
	if (msg == GWM_RIGHT_DOWN || msg == GWM_RIGHT_UP)
		return MSG_HANDLED;

	if (msg == GWM_CHAR && handleModalNavigationKey(window, mData1, mData2))
		return MSG_HANDLED;

	return GadgetCheckBoxInput(window, msg, mData1, mData2);
}

static WindowMsgHandledType ProRulesButtonInput(GameWindow *window, UnsignedInt msg,
                                                WindowMsgData mData1, WindowMsgData mData2)
{
	if (msg == GWM_CHAR && handleModalNavigationKey(window, mData1, mData2))
		return MSG_HANDLED;

	return GadgetPushButtonInput(window, msg, mData1, mData2);
}

static void copyDrawArrays(WinInstanceData &dst, GameWindow *src)
{
	if (src == nullptr)
		return;

	WinInstanceData *srcInst = src->winGetInstanceData();
	if (srcInst == nullptr)
		return;

	for (Int i = 0; i < MAX_DRAW_DATA; ++i)
	{
		dst.m_enabledDrawData[i] = srcInst->m_enabledDrawData[i];
		dst.m_disabledDrawData[i] = srcInst->m_disabledDrawData[i];
		dst.m_hiliteDrawData[i] = srcInst->m_hiliteDrawData[i];
	}
	dst.m_enabledText = srcInst->m_enabledText;
	dst.m_disabledText = srcInst->m_disabledText;
	dst.m_hiliteText = srcInst->m_hiliteText;
	dst.m_font = src->winGetFont();
}

static GameWindow *createStyledCheckBox(GameWindow *parent, Int x, Int y, Int w, Int h,
                                        const UnicodeString &label, const UnicodeString &tooltip)
{
	WinInstanceData instData;
	instData.init();
	copyDrawArrays(instData, s_templateCheckBox);
	BitSet(instData.m_style, GWS_CHECK_BOX | GWS_MOUSE_TRACK);

	UnsignedInt status = WIN_STATUS_ENABLED;
	if (s_templateCheckBox != nullptr)
	{
		status |= (s_templateCheckBox->winGetStatus() &
		           (WIN_STATUS_IMAGE | WIN_STATUS_USE_OVERLAY_STATES | WIN_STATUS_ONE_LINE));
	}

	GameFont *font = (s_templateCheckBox != nullptr) ? s_templateCheckBox->winGetFont() : nullptr;
	GameWindow *cb = TheWindowManager->gogoGadgetCheckbox(parent, status, x, y, w, h, &instData, font, FALSE);
	if (cb != nullptr)
	{
		cb->winSetInputFunc(ProRulesCheckBoxInput);
		GadgetCheckBoxSetText(cb, label);
		if (!tooltip.isEmpty())
			cb->winSetTooltip(tooltip);
	}
	return cb;
}

static GameWindow *createStyledButton(GameWindow *parent, Int x, Int y, Int w, Int h,
                                      const UnicodeString &label, const UnicodeString &tooltip)
{
	WinInstanceData instData;
	instData.init();
	copyDrawArrays(instData, s_templateButton);
	BitSet(instData.m_style, GWS_PUSH_BUTTON | GWS_MOUSE_TRACK);

	UnsignedInt status = WIN_STATUS_ENABLED;
	if (s_templateButton != nullptr)
	{
		status |= (s_templateButton->winGetStatus() &
		           (WIN_STATUS_IMAGE | WIN_STATUS_USE_OVERLAY_STATES | WIN_STATUS_BORDER));
	}

	GameFont *font = (s_templateCheckBox != nullptr)
		? s_templateCheckBox->winGetFont()
		: ((s_templateButton != nullptr) ? s_templateButton->winGetFont() : nullptr);
	GameWindow *btn = TheWindowManager->gogoGadgetPushButton(parent, status, x, y, w, h, &instData, font, FALSE);
	if (btn != nullptr)
	{
		btn->winSetInputFunc(ProRulesButtonInput);
		GadgetButtonSetText(btn, label);
		if (!tooltip.isEmpty())
			btn->winSetTooltip(tooltip);
	}
	return btn;
}

static GameWindow *createStyledLabel(GameWindow *parent, Int x, Int y, Int w, Int h,
                                     const UnicodeString &label, Bool centered,
                                     Color textColor = GameMakeColor(255, 215, 110, 255),
                                     Bool useHeaderFont = TRUE)
{
	WinInstanceData instData;
	instData.init();
	BitSet(instData.m_style, GWS_STATIC_TEXT);
	instData.m_enabledText.color = textColor;
	instData.m_enabledText.borderColor = GameMakeColor(0, 0, 0, 255);
	instData.m_disabledText = instData.m_enabledText;
	instData.m_hiliteText = instData.m_enabledText;

	TextData textData;
	textData.text = nullptr;
	textData.centered = centered;
	textData.centeredVertically = TRUE;
	textData.leftMargin = 4;
	textData.topMargin = 0;

	GameFont *headerFont = (s_templateButton != nullptr) ? s_templateButton->winGetFont() : nullptr;
	GameFont *bodyFont = (s_templateCheckBox != nullptr) ? s_templateCheckBox->winGetFont() : headerFont;
	GameFont *font = (useHeaderFont && headerFont != nullptr) ? headerFont : bodyFont;
	GameWindow *txt = TheWindowManager->gogoGadgetStaticText(
		parent, WIN_STATUS_ENABLED | WIN_STATUS_NO_INPUT, x, y, w, h, &instData, &textData, font, FALSE);
	if (txt != nullptr)
	{
		GadgetStaticTextSetText(txt, label);
	}
	return txt;
}

// TheSuperHackers @feature Display the active Pro Rules preset or rule count in the modal subtitle.
static void updateModalStatusLabel(UnsignedShort mask)
{
	if (s_modalStatusLabel == nullptr)
		return;

	mask = (UnsignedShort)(mask & PRO_RULE_ALL_MASK);
	UnicodeString statusText;
	if (mask == PRO_RULE_NONE)
	{
		statusText = TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesStatusOff", L"Preset: Off (Standard Rules)");
	}
	else if (mask == PRO_RULES_PRESET_3V3)
	{
		statusText = TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesStatus3v3", L"Preset: 3v3 / Team");
	}
	else if (mask == PRO_RULES_PRESET_FFA)
	{
		statusText = TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesStatusFFA", L"Preset: Free-For-All");
	}
	else
	{
		Int activeCount = 0;
		for (Int i = 0; i < PRO_RULE_COUNT; ++i)
		{
			if ((mask & s_ruleDescriptors[i].flag) != 0)
				++activeCount;
		}
		statusText.format(
			TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesStatusCustom", L"Preset: Custom (%d of %d rules active)"),
			activeCount,
			PRO_RULE_COUNT);
	}

	GadgetStaticTextSetText(s_modalStatusLabel, statusText);
}

static void setModalMaskChecks(UnsignedShort mask)
{
	s_isSyncingUI = TRUE;
	for (Int i = 0; i < PRO_RULE_COUNT; ++i)
	{
		if (s_modalRuleChecks[i] != nullptr)
		{
			const Bool desired = ((mask & s_ruleDescriptors[i].flag) != 0);
			if (GadgetCheckBoxIsChecked(s_modalRuleChecks[i]) != desired)
				GadgetCheckBoxSetChecked(s_modalRuleChecks[i], desired);
		}
	}
	s_isSyncingUI = FALSE;
	updateModalStatusLabel(mask);
}

static UnsignedShort collectModalMask()
{
	UnsignedShort mask = 0;
	for (Int i = 0; i < PRO_RULE_COUNT; ++i)
	{
		if (s_modalRuleChecks[i] != nullptr && GadgetCheckBoxIsChecked(s_modalRuleChecks[i]))
			mask = (UnsignedShort)(mask | s_ruleDescriptors[i].flag);
	}
	return (UnsignedShort)(mask & PRO_RULE_ALL_MASK);
}

static void clearModalPointers()
{
	s_modalPanel = nullptr;
	s_modalTitle = nullptr;
	s_modalStatusLabel = nullptr;
	for (Int i = 0; i < PRO_RULE_COUNT; ++i)
		s_modalRuleChecks[i] = nullptr;
	s_modalPreset3v3Btn = nullptr;
	s_modalPresetFFABtn = nullptr;
	s_modalClearBtn = nullptr;
	s_modalApplyBtn = nullptr;
	s_modalCancelBtn = nullptr;
}

static void closeRulesModal(Bool restoreFocus)
{
	GameWindow *panel = s_modalPanel;
	clearModalPointers();

	if (panel != nullptr && TheWindowManager != nullptr)
	{
		TheWindowManager->winDestroy(panel);
		if (restoreFocus)
		{
			if (s_focusRestoreWindow != nullptr)
				TheWindowManager->winSetFocus(s_focusRestoreWindow);
			else if (s_stagingParent != nullptr)
				TheWindowManager->winSetFocus(s_stagingParent);
		}
	}
}

static void commitProRulesMask(UnsignedShort newMask)
{
	newMask = (UnsignedShort)(newMask & PRO_RULE_ALL_MASK);
	if (newMask != 0)
		s_lastCustomMask = newMask;

	GameInfo *game = (s_getGameFunc != nullptr) ? s_getGameFunc() : nullptr;
	if (game != nullptr)
	{
		game->setProRules(newMask);
		syncFromGame(game, s_canEdit);
	}

	if (s_onChangedCallback != nullptr)
		s_onChangedCallback(newMask);
}

static WindowMsgHandledType ProRulesModalInput(GameWindow *window, UnsignedInt msg,
                                               WindowMsgData mData1, WindowMsgData mData2)
{
	if (msg == GWM_CHAR)
	{
		const UnsignedByte key = (UnsignedByte)mData1;
		const UnsignedByte state = (UnsignedByte)mData2;
		if (key == KEY_ESC)
		{
			if (BitIsSet(state, KEY_STATE_UP))
				closeRulesModal();
			return MSG_HANDLED;
		}
		// TheSuperHackers @feature Let keyboard users reach the modal controls from the panel with Tab or arrow keys.
		if (BitIsSet(state, KEY_STATE_DOWN))
		{
			if (key == KEY_TAB || key == KEY_DOWN || key == KEY_RIGHT)
				focusNextModalControl(nullptr, 1);
			else if (key == KEY_UP || key == KEY_LEFT)
				focusNextModalControl(nullptr, -1);
		}
		return MSG_HANDLED;
	}
	return MSG_IGNORED;
}

static WindowMsgHandledType ProRulesModalSystem(GameWindow *window, UnsignedInt msg,
                                                WindowMsgData mData1, WindowMsgData mData2)
{
	switch (msg)
	{
		case GWM_DESTROY:
		{
			if (window == s_modalPanel)
				clearModalPointers();
			return MSG_HANDLED;
		}

		case GWM_INPUT_FOCUS:
		{
			if (mData1 == TRUE)
				*(Bool *)mData2 = TRUE;
			return MSG_HANDLED;
		}

		case GBM_SELECTED:
		{
			if (s_isSyncingUI)
				return MSG_HANDLED;

			GameWindow *control = (GameWindow *)mData1;
			if (control == nullptr)
				return MSG_HANDLED;

			if (control == s_modalCancelBtn)
			{
				closeRulesModal();
				return MSG_HANDLED;
			}

			if (!s_modalEditable)
				return MSG_HANDLED;

			if (control == s_modalPreset3v3Btn)
			{
				setModalMaskChecks(PRO_RULES_PRESET_3V3);
				return MSG_HANDLED;
			}
			if (control == s_modalPresetFFABtn)
			{
				setModalMaskChecks(PRO_RULES_PRESET_FFA);
				return MSG_HANDLED;
			}
			if (control == s_modalClearBtn)
			{
				setModalMaskChecks(PRO_RULE_NONE);
				return MSG_HANDLED;
			}

			// Unchecking Ban Superweapons clears the USA Superweapon General 1-Particle-Cannon exception.
			if (control == s_modalRuleChecks[0] && !GadgetCheckBoxIsChecked(control))
			{
				s_isSyncingUI = TRUE;
				if (s_modalRuleChecks[1] != nullptr)
					GadgetCheckBoxSetChecked(s_modalRuleChecks[1], FALSE);
				s_isSyncingUI = FALSE;
			}

			// Checking the USA Superweapon General 1-Particle-Cannon exception requires Ban Superweapons.
			if (control == s_modalRuleChecks[1] &&
			    GadgetCheckBoxIsChecked(control) &&
			    s_modalRuleChecks[0] != nullptr &&
			    !GadgetCheckBoxIsChecked(s_modalRuleChecks[0]))
			{
				s_isSyncingUI = TRUE;
				GadgetCheckBoxSetChecked(s_modalRuleChecks[0], TRUE);
				s_isSyncingUI = FALSE;
			}

			if (control == s_modalApplyBtn)
			{
				const UnsignedShort mask = collectModalMask();
				closeRulesModal();
				commitProRulesMask(mask);
				return MSG_HANDLED;
			}

			updateModalStatusLabel(collectModalMask());
			return MSG_HANDLED;
		}

		default:
			break;
	}
	return MSG_IGNORED;
}

static void openRulesModal()
{
	closeRulesModal();

	if (TheWindowManager == nullptr)
		return;

	GameInfo *game = (s_getGameFunc != nullptr) ? s_getGameFunc() : nullptr;
	if (game == nullptr)
		return;

	s_modalEditable = s_canEdit;

	const Int panelX = scaleX(140);
	const Int panelY = scaleY(78);
	const Int panelW = scaleX(520);
	const Int panelH = scaleY(444);

	WinInstanceData panelInst;
	panelInst.init();
	BitSet(panelInst.m_style, GWS_USER_WINDOW);

	s_modalPanel = TheWindowManager->winCreate(
		nullptr,
		WIN_STATUS_ENABLED | WIN_STATUS_BORDER,
		panelX, panelY, panelW, panelH,
		ProRulesModalSystem,
		&panelInst);

	if (s_modalPanel == nullptr)
		return;

	s_modalPanel->winSetInputFunc(ProRulesModalInput);
	s_modalPanel->winSetEnabledColor(0, GameMakeColor(10, 14, 24, 255));
	s_modalPanel->winSetEnabledBorderColor(0, GameMakeColor(90, 125, 175, 255));

	const UnicodeString titleText = s_modalEditable
		? TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesModalTitleHost", L"Pro Rules Configuration (Host)")
		: TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesModalTitleView", L"Active Pro Rules (Host Controlled)");

	s_modalTitle = createStyledLabel(
		s_modalPanel, scaleX(16), scaleY(12), panelW - scaleX(32), scaleY(22), titleText, TRUE);

	s_modalStatusLabel = createStyledLabel(
		s_modalPanel,
		scaleX(16),
		scaleY(37),
		panelW - scaleX(32),
		scaleY(18),
		UnicodeString::TheEmptyString,
		TRUE,
		GameMakeColor(185, 205, 235, 255),
		FALSE);

	// Preset buttons row
	const Int presetY = scaleY(62);
	const Int presetH = scaleY(24);
	s_modalPreset3v3Btn = createStyledButton(
		s_modalPanel, scaleX(20), presetY, scaleX(152), presetH,
		TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesBtn3v3", L"3v3 / Team Preset"),
		TheGameText->FETCH_OR_SUBSTITUTE("TOOLTIP:ProRulesBtn3v3", L"Apply standard 3v3 / Team Pro Rules (0 Superweapons, China Nuclear Silo tech-only)."));

	s_modalPresetFFABtn = createStyledButton(
		s_modalPanel, scaleX(182), presetY, scaleX(176), presetH,
		TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesBtnFFA", L"FFA Preset (1 Cannon)"),
		TheGameText->FETCH_OR_SUBSTITUTE("TOOLTIP:ProRulesBtnFFA", L"Apply Free-For-All Pro Rules (USA Superweapon General allowed 1 Particle Cannon; GLA Demolition General Demolitions upgrade banned)."));

	s_modalClearBtn = createStyledButton(
		s_modalPanel, scaleX(368), presetY, scaleX(132), presetH,
		TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesBtnClear", L"Clear All"),
		TheGameText->FETCH_OR_SUBSTITUTE("TOOLTIP:ProRulesBtnClear", L"Uncheck all Pro Rules restrictions."));

	if (!s_modalEditable)
	{
		if (s_modalPreset3v3Btn) s_modalPreset3v3Btn->winEnable(FALSE);
		if (s_modalPresetFFABtn) s_modalPresetFFABtn->winEnable(FALSE);
		if (s_modalClearBtn) s_modalClearBtn->winEnable(FALSE);
	}

	// Individual rule checkboxes
	const Int listStartX = scaleX(24);
	const Int listStartY = scaleY(98);
	const Int rowStepY = scaleY(31);
	const Int checkW = panelW - scaleX(48);
	const Int checkH = scaleY(20);

	for (Int i = 0; i < PRO_RULE_COUNT; ++i)
	{
		const RuleDescriptor &desc = s_ruleDescriptors[i];
		const Int indent = (desc.flag == PRO_RULE_SWG_ONE_PARTICLE_CANNON)
			? scaleX(18)
			: 0;
		s_modalRuleChecks[i] = createStyledCheckBox(
			s_modalPanel,
			listStartX + indent,
			listStartY + i * rowStepY,
			checkW - indent,
			checkH,
			TheGameText->FETCH_OR_SUBSTITUTE(desc.labelKey, desc.labelFallback),
			TheGameText->FETCH_OR_SUBSTITUTE(desc.tooltipKey, desc.tooltipFallback));

		if (s_modalRuleChecks[i] != nullptr && !s_modalEditable)
			s_modalRuleChecks[i]->winEnable(FALSE);
	}

	setModalMaskChecks(game->getProRules());

	// Bottom Apply / Cancel buttons
	const Int bottomY = panelH - scaleY(42);
	const Int bottomH = scaleY(26);
	if (s_modalEditable)
	{
		s_modalApplyBtn = createStyledButton(
			s_modalPanel, scaleX(120), bottomY, scaleX(130), bottomH,
			TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesApply", L"Apply"),
			UnicodeString::TheEmptyString);

		s_modalCancelBtn = createStyledButton(
			s_modalPanel, scaleX(270), bottomY, scaleX(130), bottomH,
			TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesCancel", L"Cancel"),
			UnicodeString::TheEmptyString);
	}
	else
	{
		s_modalCancelBtn = createStyledButton(
			s_modalPanel, scaleX(195), bottomY, scaleX(130), bottomH,
			TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesClose", L"Close"),
			UnicodeString::TheEmptyString);
	}

	TheWindowManager->winSetModal(s_modalPanel);
	TheWindowManager->winSetFocus(nullptr);
	TheWindowManager->winSetFocus(s_modalPanel);
}

#endif // ENABLE_PRO_RULES

void initStagingControls(GameWindow *parent,
                         GameWindow *templateCheckBox,
                         GameWindow *templateButton,
                         GameWindow *focusRestoreWindow,
                         ProRulesGetGameFunc getGameFunc,
                         ProRulesChangedCallback onChangedCallback,
                         Bool canEdit,
                         UnsignedShort initialPresetMask)
{
#if ENABLE_PRO_RULES
	shutdownStagingControls();

	if (parent == nullptr || TheWindowManager == nullptr)
		return;

	s_stagingParent = parent;
	s_templateCheckBox = templateCheckBox;
	s_templateButton = templateButton;
	s_focusRestoreWindow = focusRestoreWindow;
	s_getGameFunc = getGameFunc;
	s_onChangedCallback = onChangedCallback;
	s_canEdit = canEdit;
	s_mapSelectOpen = FALSE;
	s_lastCustomMask = (initialPresetMask != PRO_RULE_NONE)
		? (UnsignedShort)(initialPresetMask & PRO_RULE_ALL_MASK)
		: PRO_RULES_DEFAULT_PRESET;

	Int parentX = 0, parentY = 0;
	parent->winGetScreenPosition(&parentX, &parentY);

	// Top-right header area (empty across GameSpyGameOptionsMenu, LanGameOptionsMenu, and SkirmishGameOptionsMenu)
	const Int cbX = scaleX(496) - parentX;
	const Int cbY = scaleY(52) - parentY;
	const Int cbW = scaleX(136);
	const Int cbH = scaleY(20);

	const Int btnX = scaleX(638) - parentX;
	const Int btnY = scaleY(50) - parentY;
	const Int btnW = scaleX(108);
	const Int btnH = scaleY(24);

	s_stagingCheckBox = createStyledCheckBox(
		parent, cbX, cbY, cbW, cbH,
		TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRules", L"Pro Rules"),
		TheGameText->FETCH_OR_SUBSTITUTE("TOOLTIP:ProRulesToggle", L"Enable host-enforced Pro Rules for this match."));

	s_stagingRulesButton = createStyledButton(
		parent, btnX, btnY, btnW, btnH,
		TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesButton", L"Rules..."),
		TheGameText->FETCH_OR_SUBSTITUTE("TOOLTIP:ProRulesButton", L"View or customize active Pro Rules."));

	GameInfo *game = (s_getGameFunc != nullptr) ? s_getGameFunc() : nullptr;
	syncFromGame(game, canEdit);
#endif
}

void shutdownStagingControls()
{
#if ENABLE_PRO_RULES
	closeRulesModal(FALSE);

	GameWindow *parent = s_stagingParent;
	GameWindow *cb = s_stagingCheckBox;
	GameWindow *btn = s_stagingRulesButton;

	s_stagingParent = nullptr;
	s_templateCheckBox = nullptr;
	s_templateButton = nullptr;
	s_focusRestoreWindow = nullptr;
	s_stagingCheckBox = nullptr;
	s_stagingRulesButton = nullptr;
	s_getGameFunc = nullptr;
	s_onChangedCallback = nullptr;
	s_canEdit = FALSE;
	s_mapSelectOpen = FALSE;

	if (TheWindowManager != nullptr && parent != nullptr && !BitIsSet(parent->winGetStatus(), WIN_STATUS_DESTROYED))
	{
		if (cb != nullptr)
			TheWindowManager->winDestroy(cb);
		if (btn != nullptr)
			TheWindowManager->winDestroy(btn);
	}
#endif
}

void syncFromGame(const GameInfo *game, Bool canEdit)
{
#if ENABLE_PRO_RULES
	s_canEdit = canEdit;
	const UnsignedShort mask = (game != nullptr)
		? (UnsignedShort)(game->getProRules() & PRO_RULE_ALL_MASK)
		: PRO_RULE_NONE;
	if (mask != PRO_RULE_NONE)
		s_lastCustomMask = mask;

	s_isSyncingUI = TRUE;
	if (s_stagingCheckBox != nullptr)
	{
		const Bool isChecked = (mask != PRO_RULE_NONE);
		if (GadgetCheckBoxIsChecked(s_stagingCheckBox) != isChecked)
			GadgetCheckBoxSetChecked(s_stagingCheckBox, isChecked);

		s_stagingCheckBox->winEnable(!s_mapSelectOpen && s_canEdit);
		s_stagingCheckBox->winSetTooltip(ProRules::buildSummaryText(mask));
	}

	// TheSuperHackers @feature Show the active Pro Rules preset directly on the staging room button.
	if (s_stagingRulesButton != nullptr)
	{
		UnicodeString buttonText;
		if (mask == PRO_RULE_NONE)
			buttonText = TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesButton", L"Rules...");
		else if (mask == PRO_RULES_PRESET_3V3)
			buttonText = TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesButton3v3", L"Rules: 3v3");
		else if (mask == PRO_RULES_PRESET_FFA)
			buttonText = TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesButtonFFA", L"Rules: FFA");
		else
			buttonText = TheGameText->FETCH_OR_SUBSTITUTE("GUI:ProRulesButtonCustom", L"Rules: Custom");

		GadgetButtonSetText(s_stagingRulesButton, buttonText);
		s_stagingRulesButton->winEnable(!s_mapSelectOpen);
		s_stagingRulesButton->winSetTooltip(ProRules::buildSummaryText(mask));
	}
	s_isSyncingUI = FALSE;

	if (s_modalPanel != nullptr && !s_modalEditable)
		setModalMaskChecks(mask);
#endif
}

void setMapSelectOpen(Bool mapSelectOpen)
{
#if ENABLE_PRO_RULES
	s_mapSelectOpen = mapSelectOpen;
	if (mapSelectOpen)
		closeRulesModal(FALSE);

	if (s_stagingCheckBox != nullptr)
	{
		s_stagingCheckBox->winHide(mapSelectOpen);
		s_stagingCheckBox->winEnable(!mapSelectOpen && s_canEdit);
	}
	if (s_stagingRulesButton != nullptr)
	{
		s_stagingRulesButton->winHide(mapSelectOpen);
		s_stagingRulesButton->winEnable(!mapSelectOpen);
	}
#endif
}

Bool handleGadgetClicked(GameWindow *control)
{
#if ENABLE_PRO_RULES
	if (control == nullptr || s_isSyncingUI)
		return FALSE;

	if (control == s_stagingCheckBox)
	{
		if (!s_canEdit)
			return TRUE;

		const Bool enabled = GadgetCheckBoxIsChecked(s_stagingCheckBox);
		UnsignedShort targetMask = PRO_RULE_NONE;
		if (enabled)
		{
			targetMask = (s_lastCustomMask != PRO_RULE_NONE) ? s_lastCustomMask : PRO_RULES_DEFAULT_PRESET;
		}
		commitProRulesMask(targetMask);
		return TRUE;
	}

	if (control == s_stagingRulesButton)
	{
		openRulesModal();
		return TRUE;
	}
#endif
	return FALSE;
}

} // namespace ProRulesGUI
