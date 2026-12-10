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

#include "Common/ProRules.h"

class GameInfo;
class GameWindow;

typedef GameInfo *(*ProRulesGetGameFunc)();
typedef void (*ProRulesChangedCallback)(UnsignedShort newMask);

// TheSuperHackers @feature Provide staging-room Pro Rules controls and a modal configuration dialog.
namespace ProRulesGUI
{
	void initStagingControls(GameWindow *parent,
	                         GameWindow *templateCheckBox,
	                         GameWindow *templateButton,
	                         GameWindow *focusRestoreWindow,
	                         ProRulesGetGameFunc getGameFunc,
	                         ProRulesChangedCallback onChangedCallback,
	                         Bool canEdit,
	                         UnsignedShort initialPresetMask = PRO_RULES_DEFAULT_PRESET);

	void shutdownStagingControls();

	void syncFromGame(const GameInfo *game, Bool canEdit);

	void setMapSelectOpen(Bool mapSelectOpen);

	Bool handleGadgetClicked(GameWindow *control);
}
