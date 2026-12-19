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

#if defined(RTS_ICU_DYNAMIC)

// Loads icu.dll on the first call and caches success or failure until unload.
// ICU calls and unload are serialized with a Windows critical section,
// including on VC6. Function pointers stay private and cannot outlive the DLL.
// An explicit unload releases the DLL and allows the next call to retry.
class IcuLoader
{
public:
	// These types match the Windows ICU C ABI, including its 32-bit error enum.
	typedef unsigned short Char;
	typedef int Char32;
	typedef int ErrorCode;
	typedef unsigned char Level;

	static void unload();

	// Return false when ICU is unavailable; otherwise call ICU and return true.
	// The caller checks error for the conversion result, including preflight.
	static bool fromUtf8(Char* dest, int capacity, int* length, const char* src, int srcLength, ErrorCode* error);
	static bool toUtf8WithSub(char* dest, int capacity, int* length, const Char* src, int srcLength,
		Char32 substitution, int* substitutions, ErrorCode* error);
	static bool shapeArabic(const Char* src, int srcLength, Char* dest, int capacity, unsigned int options,
		int* length, ErrorCode* error);

	// Runs the bidi algorithm on one paragraph of text with the ubidi_setReorderingOptions options. level
	// is the paragraph level to use, or UBIDI_DEFAULT_LTR to detect it, and receives the level used.
	// When resultLength is not null, it receives the display length of the line of lineLength units at
	// lineStart. dest then receives that line in display order, written with the ubidi_writeReordered
	// options, and visualMap the logical index within the line of each display position.
	static bool bidi(const Char* text, int length, Level* level, unsigned int reorderingOptions, int lineStart,
		int lineLength, int* resultLength, Char* dest, unsigned short writeOptions, int* visualMap, ErrorCode* error);

private:
	IcuLoader();
	IcuLoader(const IcuLoader&);
	IcuLoader& operator=(const IcuLoader&);
};

#endif
