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
const unsigned int ShapeLetters = 8; // U_SHAPE_LETTERS_SHAPE, in logical order, and lam-alef shrinks the text

bool FitsInt(size_t length)
{
	return length <= static_cast<size_t>(INT_MAX);
}

#if defined(RTS_HAS_ICU)

static_assert(DefaultLtr == UBIDI_DEFAULT_LTR, "UBIDI_DEFAULT_LTR");
static_assert(DoMirroring == UBIDI_DO_MIRRORING, "UBIDI_DO_MIRRORING");
static_assert(ShapeLetters == (U_SHAPE_LETTERS_SHAPE | U_SHAPE_LENGTH_GROW_SHRINK | U_SHAPE_TEXT_DIRECTION_LOGICAL),
	"U_SHAPE_LETTERS_SHAPE");

// Linked ICU runs where unichar holds UTF-32. Each unit becomes one UTF-16 unit, so indices stay the same.
// shortcut: characters above U+FFFF become U+FFFD, use surrogate pairs and index maps once these platforms draw text.
void ToUtf16(std::vector<UChar>& dest, const unichar* src, int length)
{
	dest.resize(length);
	for (int i = 0; i < length; ++i)
	{
		dest[i] = src[i] <= 0xFFFF ? static_cast<UChar>(src[i]) : static_cast<UChar>(0xFFFD);
	}
}

bool RunBidi(const unichar* text, int length, unsigned char* level, unichar* dest, int* visualMap)
{
	std::vector<UChar> utf16;
	std::vector<UChar> reordered(length);
	ToUtf16(utf16, text, length);

	UBiDi* handle = ubidi_open();
	if (handle == nullptr)
	{
		return false;
	}

	// ICU functions do nothing once error holds a failure, so the calls can run in sequence.
	UErrorCode error = U_ZERO_ERROR;
	ubidi_setPara(handle, &utf16[0], length, *level, nullptr, &error);
	if (U_SUCCESS(error))
	{
		*level = ubidi_getParaLevel(handle);
	}

	if (dest != nullptr)
	{
		ubidi_writeReordered(handle, &reordered[0], length, DoMirroring, &error);
	}

	if (visualMap != nullptr)
	{
		ubidi_getVisualMap(handle, visualMap, &error);
	}

	ubidi_close(handle);
	if (U_FAILURE(error))
	{
		return false;
	}

	if (dest != nullptr)
	{
		std::copy(reordered.begin(), reordered.end(), dest);
	}

	return true;
}

bool RunShape(const unichar* text, int length, unichar* dest, int* destLength)
{
	std::vector<UChar> utf16;
	std::vector<UChar> shaped(length);
	ToUtf16(utf16, text, length);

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
bool RunBidi(const unichar* text, int length, unsigned char* level, unichar* dest, int* visualMap)
{
	IcuLoader::ErrorCode error = 0;
	return IcuLoader::bidi(reinterpret_cast<const IcuLoader::Char*>(text), length, level,
		reinterpret_cast<IcuLoader::Char*>(dest), DoMirroring, visualMap, &error) && error <= 0;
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
	if (!FitsInt(length) || !RunBidi(text, static_cast<int>(length), &paraLevel, nullptr, nullptr))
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

bool Bidi_Reorder_Line(unichar* dest, int* logicalIndex, const unichar* text, size_t length, int level)
{
	if (length == 0)
	{
		return level == 0 || level == 1;
	}

	unsigned char paraLevel = static_cast<unsigned char>(level);
	return FitsInt(length) && (level == 0 || level == 1)
		&& RunBidi(text, static_cast<int>(length), &paraLevel, dest, logicalIndex);
}
