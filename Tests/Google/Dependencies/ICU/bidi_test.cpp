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

#include <gtest/gtest.h>

#include "ICU/bidi.h"

#include <string>
#include <wchar.h>

#if defined(RTS_ICU_DYNAMIC)
#include <windows.h>
#endif

namespace
{

typedef std::basic_string<unichar> String;

// Windows before 10 1903 and Wine have no system icu.dll, and the functions return false.
// When the DLL exists, the tests must pass, so a broken IcuLoader fails them instead of skipping.
bool IcuAvailable()
{
#if defined(RTS_ICU_DYNAMIC)
	std::wstring path(MAX_PATH, L'\0');
	path.resize(GetSystemDirectoryW(&path[0], MAX_PATH));
	path += L"\\icu.dll";
	return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
#else
	return true;
#endif
}

#define SKIP_WITHOUT_ICU() \
	if (!IcuAvailable()) \
		GTEST_SKIP() << "Windows has no icu.dll"

int ParagraphLevel(const unichar* text)
{
	int level = -1;
	EXPECT_TRUE(Bidi_Get_Paragraph_Level(text, wcslen(text), &level));
	return level;
}

String ReorderLine(const unichar* paragraph, size_t lineStart, size_t lineLength, int level)
{
	String display(lineLength, L'?');
	size_t displayLength = 0;
	EXPECT_TRUE(Bidi_Reorder_Line(&display[0], &displayLength, nullptr, paragraph, wcslen(paragraph), lineStart,
		lineLength, level));
	display.resize(displayLength);
	return display;
}

String Reorder(const unichar* text, int level)
{
	return ReorderLine(text, 0, wcslen(text), level);
}

String Shape(const unichar* text)
{
	const size_t length = wcslen(text);
	String shaped(length, L'?');
	size_t shapedLength = 0;
	EXPECT_TRUE(Bidi_Shape_Arabic(&shaped[0], &shapedLength, text, length));
	shaped.resize(shapedLength);
	return shaped;
}

} // namespace

TEST(Bidi, ParagraphLevelFollowsFirstStrongCharacter)
{
	SKIP_WITHOUT_ICU();
	EXPECT_EQ(ParagraphLevel(L""), 0);
	EXPECT_EQ(ParagraphLevel(L"123 !"), 0);
	EXPECT_EQ(ParagraphLevel(L"Hello"), 0);
	EXPECT_EQ(ParagraphLevel(L"Hello \x05E9\x05DC\x05D5\x05DD"), 0);
	EXPECT_EQ(ParagraphLevel(L"\x05E9\x05DC\x05D5\x05DD Hello"), 1);
	EXPECT_EQ(ParagraphLevel(L"123 \x0633\x0644\x0627\x0645"), 1);
}

TEST(Bidi, ReordersRightToLeftRuns)
{
	SKIP_WITHOUT_ICU();

	// Hebrew "shalom" reads right to left, so its letters are drawn in reverse.
	EXPECT_EQ(Reorder(L"\x05E9\x05DC\x05D5\x05DD", 1), String(L"\x05DD\x05D5\x05DC\x05E9"));

	// A Hebrew word inside left-to-right text is reversed in place.
	EXPECT_EQ(Reorder(L"ab \x05D0\x05D1 cd", 0), String(L"ab \x05D1\x05D0 cd"));

	// Digits keep their order inside right-to-left text.
	EXPECT_EQ(Reorder(L"\x05D0 123", 1), String(L"123 \x05D0"));

	// Latin text keeps its order.
	EXPECT_EQ(Reorder(L"Hello (1)", 0), String(L"Hello (1)"));
}

TEST(Bidi, ReordersLineWithParagraphContext)
{
	SKIP_WITHOUT_ICU();

	// After an Arabic letter, "1-2" holds Arabic numbers and the hyphen is drawn as right to left.
	EXPECT_EQ(ReorderLine(L"\x0628 1-2", 2, 3, 1), String(L"2-1"));

	// The same line on its own holds European numbers and stays one number.
	EXPECT_EQ(Reorder(L"1-2", 1), String(L"1-2"));
}

TEST(Bidi, MirrorsBracketsInRightToLeftRuns)
{
	SKIP_WITHOUT_ICU();
	EXPECT_EQ(Reorder(L"\x05D0(\x05D1)", 1), String(L"(\x05D1)\x05D0"));
}

TEST(Bidi, MapsDisplayPositionsToLogicalIndices)
{
	SKIP_WITHOUT_ICU();

	// The second line of the paragraph, "ab " followed by two Hebrew letters. Indices are within the line.
	const unichar text[] = L"xy ab \x05D0\x05D1";
	unichar display[5];
	int logicalIndex[5] = { -1, -1, -1, -1, -1 };
	size_t displayLength = 0;
	ASSERT_TRUE(Bidi_Reorder_Line(display, &displayLength, logicalIndex, text, 8, 3, 5, 0));
	ASSERT_EQ(displayLength, 5u);

	const int expected[5] = { 0, 1, 2, 4, 3 };
	for (int i = 0; i < 5; ++i)
	{
		EXPECT_EQ(logicalIndex[i], expected[i]);
	}
}

TEST(Bidi, LeavesOutBidiControls)
{
	SKIP_WITHOUT_ICU();

	// A Hebrew name in first strong isolates (U+2068, U+2069) inside left-to-right text.
	const unichar text[] = L"a \x2068\x05D0\x05D1\x2069 b";
	unichar display[8];
	size_t displayLength = 0;
	int logicalIndex[8];
	ASSERT_TRUE(Bidi_Reorder_Line(display, &displayLength, logicalIndex, text, 8, 0, 8, 0));
	ASSERT_EQ(displayLength, 6u);
	EXPECT_EQ(String(display, displayLength), String(L"a \x05D1\x05D0 b"));

	const int expected[6] = { 0, 1, 4, 3, 6, 7 };
	for (int i = 0; i < 6; ++i)
	{
		EXPECT_EQ(logicalIndex[i], expected[i]);
	}
}

TEST(Bidi, RejectsLineAcrossParagraphSeparator)
{
	SKIP_WITHOUT_ICU();

	// ICU ends a paragraph at '\n', so a line across it fails, and a line after it works.
	unichar display[3];
	size_t displayLength = 0;
	EXPECT_FALSE(Bidi_Reorder_Line(display, &displayLength, nullptr, L"ab\ncd", 5, 1, 3, 0));
	EXPECT_TRUE(Bidi_Reorder_Line(display, &displayLength, nullptr, L"ab\ncd", 5, 3, 2, 0));
}

TEST(Bidi, MapsSurrogatePairsInRightToLeftRuns)
{
	SKIP_WITHOUT_ICU();
	if (sizeof(unichar) != 2)
	{
		GTEST_SKIP() << "unichar holds UTF-32";
	}

	// An emoji (U+1F600) between two Hebrew letters keeps its two units in order in the display text and map.
	const unichar text[] = { 0x05D0, 0xD83D, 0xDE00, 0x05D1, 0 };
	unichar display[4];
	int logicalIndex[4] = { -1, -1, -1, -1 };
	size_t displayLength = 0;
	ASSERT_TRUE(Bidi_Reorder_Line(display, &displayLength, logicalIndex, text, 4, 0, 4, 1));
	ASSERT_EQ(displayLength, 4u);

	const unichar expectedDisplay[4] = { 0x05D1, 0xD83D, 0xDE00, 0x05D0 };
	const int expectedIndex[4] = { 3, 1, 2, 0 };
	for (int i = 0; i < 4; ++i)
	{
		EXPECT_EQ(display[i], expectedDisplay[i]);
		EXPECT_EQ(logicalIndex[i], expectedIndex[i]);
	}
}

TEST(Bidi, ShapesArabicLetters)
{
	SKIP_WITHOUT_ICU();

	// Beh joins both neighbors: initial, medial and final forms.
	EXPECT_EQ(Shape(L"\x0628\x0628\x0628"), String(L"\xFE91\xFE92\xFE90"));

	// "Salam": the lam and alef become one ligature, so the text gets one unit shorter.
	EXPECT_EQ(Shape(L"\x0633\x0644\x0627\x0645"), String(L"\xFEB3\xFEFC\xFEE1"));

	// Text without Arabic letters is unchanged.
	EXPECT_EQ(Shape(L"Hello 123"), String(L"Hello 123"));
}

TEST(Bidi, RejectsInvalidArguments)
{
	unichar display[2];
	size_t displayLength = 0;
	EXPECT_FALSE(Bidi_Reorder_Line(display, &displayLength, nullptr, L"ab", 2, 0, 2, 2));
	EXPECT_FALSE(Bidi_Reorder_Line(display, &displayLength, nullptr, L"ab", 2, 0, 2, -1));
	EXPECT_FALSE(Bidi_Reorder_Line(display, &displayLength, nullptr, L"ab", 2, 1, 2, 0));
	EXPECT_FALSE(Bidi_Reorder_Line(display, &displayLength, nullptr, L"ab", 2, 3, 0, 0));
}
