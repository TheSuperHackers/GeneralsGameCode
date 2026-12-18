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

/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : G                                                            *
 *                                                                                             *
 *                     $Archive:: /G/wwlib/wwfile.cpp                                         $*
 *                                                                                             *
 *                      $Author:: Eric_c                                                      $*
 *                                                                                             *
 *                     $Modtime:: 8/19/99 2:36p                                               $*
 *                                                                                             *
 *                    $Revision:: 2                                                           $*
 *                                                                                             *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include <Utility/stdio_adapter.h>
#include <stdarg.h>
#include <memory.h>
#include "WWFILE.h"

#pragma warning(disable : 4514)

// TheSuperHackers @fix CryoTheRenegade 11/12/2026 Truncated text returns -1 on VC6 and the full length elsewhere.
// Return the length of the text that is in the buffer.
static int Truncated_Length(int length, int bufferSize)
{
	if (length < 0 || length >= bufferSize)
		return bufferSize > 0 ? bufferSize - 1 : 0;

	return length;
}

int FileClass::Printf(char *str, ...)
{
	char text[PRINTF_BUFFER_SIZE];
	va_list args;
	va_start(args, str);
	int length = vsnprintf(text, PRINTF_BUFFER_SIZE, str, args);
	va_end(args);
	return Write(text, Truncated_Length(length, PRINTF_BUFFER_SIZE));
}

int FileClass::Printf(char *buffer, int bufferSize, char *str, ...)
{
	va_list args;
	va_start(args, str);
	int length = vsnprintf(buffer, bufferSize, str, args);
	va_end(args);
	return Write(buffer, Truncated_Length(length, bufferSize));
}

int FileClass::Printf_Indented(unsigned depth, char *str, ...)
{
	char text[PRINTF_BUFFER_SIZE];
	va_list args;
	va_start(args, str);

	if(depth > PRINTF_BUFFER_SIZE)
		depth = PRINTF_BUFFER_SIZE;

	memset(text, '\t', depth);

	int length;
	if(depth < PRINTF_BUFFER_SIZE)
	{
		length = vsnprintf(text + depth, PRINTF_BUFFER_SIZE - depth, str, args);
		length = Truncated_Length(length, PRINTF_BUFFER_SIZE - depth);
	}
	else
		length = 0; // TheSuperHackers @fix CryoTheRenegade 11/12/2026 Write only the tabs when they fill the buffer.

	va_end(args);

	return Write(text, length + depth);
}

