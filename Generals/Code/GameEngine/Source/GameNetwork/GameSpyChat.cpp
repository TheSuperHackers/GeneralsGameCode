/*
**	Command & Conquer Generals(tm)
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

// FILE: GameSpyChat.cpp //////////////////////////////////////////////////////
// GameSpy chat handlers
// Author: Matthew D. Campbell, February 2002

#include "PreRTS.h"    // This must go first in EVERY cpp file in the GameEngine

#include "GameClient/GameText.h"
#include "GameClient/GadgetListBox.h"
#include "GameClient/LanguageFilter.h"
#include "GameNetwork/GameSpy.h"
#include "GameNetwork/GameSpyChat.h"
#include "Common/QuotedPrintable.h"

typedef set<AsciiString>::const_iterator AsciiSetIter;

/**
 * handleSlashCommands looks for slash ccommands and handles them,
 * returning true if it found one, false otherwise.
 *   /i,/ignore									list ignored players
 *   /i,/ignore +name1 -name2		ignore name1, stop ignoring name2
 *   /m,/me:											shorthand for an action
 *   /o,/on:											find command to look up a user's location
 *   /f,/find:										find command to look up a user's location
 *   /p,/page:										page user(s)
 *   /r,/reply:									reply to last page
 *   /raw:												raw IRC command (only in debug & internal)
 *   /oper:											become an IRC op (only in debug & internal)
 *   /quit:											send the IRC quit command to exit WOL
 */
static Bool handleSlashCommands(UnicodeString message, Bool isAction, GameWindow* playerListbox)
{
	return false;
}

static handleUnicodeMessage(const char* nick, UnicodeString msg, Bool isPublic, Bool isAction);

Bool GameSpySendChat(UnicodeString message, Bool isAction, GameWindow* playerListbox)
{
	RoomType roomType = StagingRoom;
	if (TheGameSpyChat->getCurrentGroupRoomID())
		roomType = GroupRoom;

	message.trim();
	// Echo the user's input to the chat window
	if (!message.isEmpty())
	{
		// Check for slash commands
		if (handleSlashCommands(message, isAction, playerListbox))
		{
			return false;    // already handled
		}

		if (!playerListbox)
		{
			// Public message
			if (isAction)
			{
				peerMessageRoom(TheGameSpyChat->getPeer(), roomType, UnicodeStringToQuotedPrintable(message).str(), ActionMessage);
				// if (roomType == StagingRoom)
				// handleUnicodeMessage(TheGameSpyChat->getloginName().str(), message, true, true);
			}
			else
			{
				peerMessageRoom(TheGameSpyChat->getPeer(), roomType, UnicodeStringToQuotedPrintable(message).str(), NormalMessage);
				// if (roomType == StagingRoom)
				// handleUnicodeMessage(TheGameSpyChat->getloginName().str(), message, true, false);
			}
			return false;
		}

		// Get the selections (is this a private message?)
		Int maxSel = GadgetListBoxGetListLength(playerListbox);
		Int* selections;
		GadgetListBoxGetSelected(playerListbox, (Int*)&selections);

		if (selections[0] == -1)
		{
			// Public message
			if (isAction)
			{
				peerMessageRoom(TheGameSpyChat->getPeer(), roomType, UnicodeStringToQuotedPrintable(message).str(), ActionMessage);
				// if (roomType == StagingRoom)
				// handleUnicodeMessage(TheGameSpyChat->getloginName().str(), message, true, true);
			}
			else
			{
				peerMessageRoom(TheGameSpyChat->getPeer(), roomType, UnicodeStringToQuotedPrintable(message).str(), NormalMessage);
				// if (roomType == StagingRoom)
				// handleUnicodeMessage(TheGameSpyChat->getloginName().str(), message, true, false);
			}
			return false;
		}
		else
		{
			// Private message

			// Construct a list
			AsciiString names = AsciiString::TheEmptyString;
			AsciiString tmp = AsciiString::TheEmptyString;
			AsciiString aStr;    // AsciiString buf for translating Unicode entries
			names.format("%s", TheGameSpyChat->getLoginName().str());
			for (int i = 0; i < maxSel; i++)
			{
				if (selections[i] != -1)
				{
					aStr.translate(GadgetListBoxGetText(playerListbox, selections[i], 0));
					if (aStr.compareNoCase(TheGameSpyChat->getLoginName()))
					{
						tmp.format(",%s", aStr.str());
						names.concat(tmp);
					}
				}
				else
				{
					break;
				}
			}

			if (!names.isEmpty())
			{
				if (isAction)
				{
					peerMessagePlayer(TheGameSpyChat->getPeer(), names.str(), UnicodeStringToQuotedPrintable(message).str(), ActionMessage);
				}
				else
				{
					peerMessagePlayer(TheGameSpyChat->getPeer(), names.str(), UnicodeStringToQuotedPrintable(message).str(), NormalMessage);
				}
			}

			return true;
		}
	}
	return false;
}

void RoomMessageCallback(PEER peer, RoomType roomType,
                         const char* nick, const char* message,
                         MessageType messageType, void* param)
{
	DEBUG_LOG(("RoomMessageCallback"));
	handleUnicodeMessage(nick, QuotedPrintableToUnicodeString(message), true, (messageType == ActionMessage));
}

void PlayerMessageCallback(PEER peer,
                           const char* nick, const char* message,
                           MessageType messageType, void* param)
{
	DEBUG_LOG(("PlayerMessageCallback"));
	handleUnicodeMessage(nick, QuotedPrintableToUnicodeString(message), false, (messageType == ActionMessage));
}

static handleUnicodeMessage(const char* nick, UnicodeString msg, Bool isPublic, Bool isAction)
{
	GameSpyColors style;

	Bool isOwner = false;
	Int flags = 0;
	if (TheGameSpyChat->getCurrentGroupRoomID())
		peerGetPlayerFlags(TheGameSpyChat->getPeer(), nick, GroupRoom, &flags);
	else
		peerGetPlayerFlags(TheGameSpyChat->getPeer(), nick, StagingRoom, &flags);
	isOwner = flags & PEER_FLAG_OP;

	if (isPublic && isAction)
	{
		style = (isOwner) ? GSCOLOR_CHAT_OWNER_EMOTE : GSCOLOR_CHAT_EMOTE;
	}
	else if (isPublic)
	{
		style = (isOwner) ? GSCOLOR_CHAT_OWNER : GSCOLOR_CHAT_NORMAL;
	}
	else if (isAction)
	{
		style = (isOwner) ? GSCOLOR_CHAT_PRIVATE_OWNER_EMOTE : GSCOLOR_CHAT_PRIVATE_EMOTE;
	}
	else
	{
		style = (isOwner) ? GSCOLOR_CHAT_PRIVATE_OWNER : GSCOLOR_CHAT_PRIVATE;
	}

	UnicodeString name;
	name.translate(nick);

	// filters language
	//  if( TheGlobalData->m_languageFilterPref )
	//  {
	TheLanguageFilter->filterLine(msg);
	//	}

	UnicodeString fullMsg;
	if (isAction)
	{
		fullMsg.format(L"%ls %ls", name.str(), msg.str());
	}
	else
	{
		fullMsg.format(L"[%ls] %ls", name.str(), msg.str());
	}
	GameSpyAddText(fullMsg, style);
}

void GameSpyAddText(UnicodeString message, GameSpyColors color)
{
	GameWindow* textWindow = nullptr;

	if (!textWindow)
		textWindow = listboxLobbyChat;
	if (!textWindow)
		textWindow = listboxGameSetupChat;

	if (!textWindow)
		return;

	GadgetListBoxAddEntryText(textWindow, message, GameSpyColor[color], -1, -1);
}
