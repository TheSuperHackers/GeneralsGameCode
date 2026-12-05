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

#include "ICU/bidi.h"
#include "ICU/IcuLoader.h"

#include <limits.h>
#include <wchar.h>

#if defined(RTS_HAS_ICU)
#include <unicode/ubidi.h>
#include <unicode/ushape.h>
#include <algorithm>
#include <vector>
#endif

namespace
{

// ICU constants, defined here because icu.dll comes without ICU headers.
const unsigned char DefaultLtr = 0xFE; // UBIDI_DEFAULT_LTR
const unsigned short DoMirroring = 2; // UBIDI_DO_MIRRORING
const unsigned short RemoveBidiControls = 8; // UBIDI_REMOVE_BIDI_CONTROLS
const unsigned int RemoveControls = 2; // UBIDI_OPTION_REMOVE_CONTROLS, also leaves them out of the visual map
const unsigned int ShapeLetters = 8; // U_SHAPE_LETTERS_SHAPE, in logical order, and lam-alef shrinks the text

bool FitsInt(size_t length)
{
	return length <= static_cast<size_t>(INT_MAX);
}

bool IsHighSurrogate(unichar c)
{
	return c >= 0xD800 && c <= 0xDBFF;
}

bool IsLowSurrogate(unichar c)
{
	return c >= 0xDC00 && c <= 0xDFFF;
}

#if defined(RTS_HAS_ICU)

static_assert(DefaultLtr == UBIDI_DEFAULT_LTR, "UBIDI_DEFAULT_LTR");
static_assert(DoMirroring == UBIDI_DO_MIRRORING, "UBIDI_DO_MIRRORING");
static_assert(RemoveBidiControls == UBIDI_REMOVE_BIDI_CONTROLS, "UBIDI_REMOVE_BIDI_CONTROLS");
static_assert(RemoveControls == UBIDI_OPTION_REMOVE_CONTROLS, "UBIDI_OPTION_REMOVE_CONTROLS");
static_assert(ShapeLetters == (U_SHAPE_LETTERS_SHAPE | U_SHAPE_LENGTH_GROW_SHRINK | U_SHAPE_TEXT_DIRECTION_LOGICAL),
	"U_SHAPE_LETTERS_SHAPE");

// unichar can hold UTF-32 here. Each unit becomes one UTF-16 unit, so indices stay the same.
// shortcut: text with characters above U+FFFF is rejected, use surrogate pairs and index maps once these platforms draw text.
bool ToUtf16(std::vector<UChar>& dest, const unichar* src, int length)
{
	dest.resize(length);
	for (int i = 0; i < length; ++i)
	{
		if (static_cast<unsigned long>(src[i]) > 0xFFFF)
		{
			return false;
		}

		dest[i] = static_cast<UChar>(src[i]);
	}

	return true;
}

// IcuLoader::bidi makes the same ICU calls on Windows.
// ICU functions do nothing once error holds a failure, so the calls can run in sequence.
// A line object must be closed before its paragraph.
bool RunBidi(const unichar* text, int length, unsigned char* level, int lineStart, int lineLength, int* resultLength,
	unichar* dest, int* visualMap)
{
	std::vector<UChar> utf16;
	if (!ToUtf16(utf16, text, length))
	{
		return false;
	}

	UBiDi* paragraph = ubidi_open();
	if (paragraph == nullptr)
	{
		return false;
	}

	UErrorCode error = U_ZERO_ERROR;
	ubidi_setReorderingOptions(paragraph, RemoveControls);
	ubidi_setPara(paragraph, &utf16[0], length, *level, nullptr, &error);
	if (U_SUCCESS(error))
	{
		*level = ubidi_getParaLevel(paragraph);
	}

	std::vector<UChar> reordered(dest != nullptr ? lineLength : 0);
	if (resultLength != nullptr)
	{
		UBiDi* line = ubidi_open();
		if (line == nullptr)
		{
			error = U_MEMORY_ALLOCATION_ERROR;
		}
		else
		{
			ubidi_setLine(paragraph, lineStart, lineStart + lineLength, line, &error);
			*resultLength = ubidi_getResultLength(line, &error);
			if (dest != nullptr)
			{
				ubidi_writeReordered(line, &reordered[0], lineLength, DoMirroring | RemoveBidiControls, &error);
			}

			if (visualMap != nullptr)
			{
				ubidi_getVisualMap(line, visualMap, &error);
			}

			ubidi_close(line);
		}
	}

	ubidi_close(paragraph);
	if (U_FAILURE(error))
	{
		return false;
	}

	if (dest != nullptr)
	{
		std::copy(reordered.begin(), reordered.begin() + *resultLength, dest);
	}

	return true;
}

bool RunShape(const unichar* text, int length, unichar* dest, int* destLength)
{
	std::vector<UChar> utf16;
	if (!ToUtf16(utf16, text, length))
	{
		return false;
	}

	std::vector<UChar> shaped(length);
	UErrorCode error = U_ZERO_ERROR;
	*destLength = u_shapeArabic(&utf16[0], length, &shaped[0], length, ShapeLetters, &error);
	if (U_FAILURE(error))
	{
		return false;
	}

	std::copy(shaped.begin(), shaped.begin() + *destLength, dest);
	return true;
}

#elif defined(RTS_ICU_DYNAMIC)

// unichar holds UTF-16 on Windows, which ICU uses as is.
#if !defined(WCHAR_MAX) || (WCHAR_MAX > 0xFFFF)
#error "IcuLoader requires a 16-bit unichar"
#endif

bool RunBidi(const unichar* text, int length, unsigned char* level, int lineStart, int lineLength, int* resultLength,
	unichar* dest, int* visualMap)
{
	IcuLoader::ErrorCode error = 0;
	return IcuLoader::bidi(reinterpret_cast<const IcuLoader::Char*>(text), length, level, RemoveControls, lineStart,
		lineLength, resultLength, reinterpret_cast<IcuLoader::Char*>(dest), DoMirroring | RemoveBidiControls,
		visualMap, &error) && error <= 0;
}

bool RunShape(const unichar* text, int length, unichar* dest, int* destLength)
{
	IcuLoader::ErrorCode error = 0;
	return IcuLoader::shapeArabic(reinterpret_cast<const IcuLoader::Char*>(text), length,
		reinterpret_cast<IcuLoader::Char*>(dest), length, ShapeLetters, destLength, &error) && error <= 0;
}

#endif

} // namespace

bool Bidi_Get_Paragraph_Level(const unichar* text, size_t length, int* level)
{
	if (length == 0)
	{
		*level = 0;
		return true;
	}

	unsigned char paraLevel = DefaultLtr;
	if (!FitsInt(length) || !RunBidi(text, static_cast<int>(length), &paraLevel, 0, 0, nullptr, nullptr, nullptr))
	{
		return false;
	}

	*level = paraLevel;
	return true;
}

bool Bidi_Shape_Arabic(unichar* dest, size_t* destLength, const unichar* text, size_t length)
{
	if (length == 0)
	{
		*destLength = 0;
		return true;
	}

	int shapedLength = 0;
	if (!FitsInt(length) || !RunShape(text, static_cast<int>(length), dest, &shapedLength))
	{
		return false;
	}

	*destLength = static_cast<size_t>(shapedLength);
	return true;
}

bool Bidi_Reorder_Line(unichar* dest, size_t* destLength, int* logicalIndex, const unichar* paragraph,
	size_t paragraphLength, size_t lineStart, size_t lineLength, int level)
{
	if ((level != 0 && level != 1) || lineStart > paragraphLength || lineLength > paragraphLength - lineStart)
	{
		return false;
	}

	if (lineLength == 0)
	{
		*destLength = 0;
		return true;
	}

	unsigned char paraLevel = static_cast<unsigned char>(level);
	int displayLength = 0;
	if (!FitsInt(paragraphLength) || !RunBidi(paragraph, static_cast<int>(paragraphLength), &paraLevel,
		static_cast<int>(lineStart), static_cast<int>(lineLength), &displayLength, dest, logicalIndex))
	{
		return false;
	}

	*destLength = static_cast<size_t>(displayLength);

	// ubidi_writeReordered keeps a surrogate pair in order, but ubidi_getVisualMap reverses its units
	// in right-to-left runs. Swap them back so the map matches the written text.
	if (logicalIndex != nullptr)
	{
		const unichar* line = paragraph + lineStart;
		for (size_t i = 0; i + 1 < *destLength; ++i)
		{
			const int first = logicalIndex[i];
			const int second = logicalIndex[i + 1];
			if (first == second + 1 && IsHighSurrogate(line[second]) && IsLowSurrogate(line[first]))
			{
				logicalIndex[i] = second;
				logicalIndex[i + 1] = first;
				++i;
			}
		}
	}

	return true;
}
