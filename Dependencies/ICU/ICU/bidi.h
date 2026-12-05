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

#include <stddef.h>

// Right-to-left text support backed by ICU4C, for scripts such as Arabic and Hebrew.
// Text is stored in logical order, the order in which it is typed and read. Display order is the
// order in which its glyphs are drawn from left to right. Lengths count unichar units.
// Each function returns false when ICU is unavailable or fails, and the caller keeps the text as it is.
// dest must not overlap the input text, because ICU rejects overlapping buffers.

// Gets the direction of the first paragraph from its first strong character, such as a Latin or an
// Arabic letter: 0 for left to right and 1 for right to left. Text without one is left to right.
bool Bidi_Get_Paragraph_Level(const unichar* text, size_t length, int* level);

// Replaces the Arabic letters with the presentation forms (U+FB50 to U+FEFF) that join them to their
// neighbors, in logical order. dest needs room for length units. A lam followed by an alef becomes one
// ligature, so destLength can be less than length.
bool Bidi_Shape_Arabic(unichar* dest, size_t* destLength, const unichar* text, size_t length);

// Reorders the line of lineLength units at lineStart in a paragraph from logical to display order at
// the paragraph level, and mirrors brackets in right-to-left runs. The whole paragraph is analyzed, so a
// wrapped line displays the same as in the unwrapped paragraph. ICU ends a paragraph at '\n', '\r' and
// U+2029, so the caller splits the text there, and a line across one fails.
// Bidi control characters, such as the isolates U+2066 to U+2069 and the marks U+200E and U+200F, are
// left out, so destLength receives the display length, which can be less than lineLength. dest can be
// null; otherwise it needs room for lineLength units. When logicalIndex is not null, it needs room for
// lineLength ints and receives the logical index within the line of the character at each display position.
bool Bidi_Reorder_Line(unichar* dest, size_t* destLength, int* logicalIndex, const unichar* paragraph,
	size_t paragraphLength, size_t lineStart, size_t lineLength, int level);
