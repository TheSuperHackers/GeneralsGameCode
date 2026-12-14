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

// This file contains WCHAR and related macros for compatibility with non-windows platforms.
#pragma once

#include <assert.h>
#include <stdlib.h>

// WCHAR
typedef wchar_t WCHAR;
typedef const WCHAR* LPCWSTR;
typedef WCHAR* LPWSTR;

#define _wcsicmp wcscasecmp
#define wcsicmp wcscasecmp

// MultiByteToWideChar
#define CP_ACP 0
// Like Win32, the returned count includes the null terminator, a zero output size queries the count and 0 means failure.
// Code pages are ignored and the input is always read up to its null terminator, so the input length must be -1.
inline int MultiByteToWideChar(unsigned int /*cp*/, unsigned int /*flags*/, const char* mbstr, [[maybe_unused]] int cb, wchar_t* wcstr, int cch)
{
	assert(cb == -1);
	const size_t len = mbstowcs(nullptr, mbstr, 0);
	if (len == (size_t)-1 || (cch != 0 && len >= (size_t)cch))
		return 0;

	if (cch != 0)
		mbstowcs(wcstr, mbstr, cch);

	return (int)len + 1;
}

inline int WideCharToMultiByte(unsigned int /*cp*/, unsigned int /*flags*/, const wchar_t* wcstr, [[maybe_unused]] int cch, char* mbstr, int cb, const char* /*defchar*/, int* used)
{
	assert(cch == -1);
	const size_t len = wcstombs(nullptr, wcstr, 0);
	if (used != nullptr)
		*used = (len == (size_t)-1);

	if (len == (size_t)-1 || (cb != 0 && len >= (size_t)cb))
		return 0;

	if (cb != 0)
		wcstombs(mbstr, wcstr, cb);

	return (int)len + 1;
}

