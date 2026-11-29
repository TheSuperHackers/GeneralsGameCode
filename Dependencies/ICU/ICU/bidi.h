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

// Gets the direction of the first paragraph from its first strong character, such as a Latin or an
// Arabic letter: 0 for left to right and 1 for right to left. Text without one is left to right.
bool Bidi_Get_Paragraph_Level(const unichar* text, size_t length, int* level);

// Replaces the Arabic letters with the presentation forms (U+FB50 to U+FEFF) that join them to their
// neighbors, in logical order. dest needs room for length units. A lam followed by an alef becomes one
// ligature, so destLength can be less than length.
bool Bidi_Shape_Arabic(unichar* dest, size_t* destLength, const unichar* text, size_t length);

// Reorders one line from logical to display order at the paragraph level, and mirrors brackets in
// right-to-left runs. dest needs room for length units. When logicalIndex is not null, it receives the
// logical index of the character at each display position.
bool Bidi_Reorder_Line(unichar* dest, int* logicalIndex, const unichar* text, size_t length, int level);
