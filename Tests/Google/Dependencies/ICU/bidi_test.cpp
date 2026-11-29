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

namespace
{

typedef std::basic_string<unichar> String;

int ParagraphLevel(const unichar* text)
{
	int level = -1;
	EXPECT_TRUE(Bidi_Get_Paragraph_Level(text, wcslen(text), &level));
	return level;
}

String Reorder(const unichar* text, int level)
{
	const size_t length = wcslen(text);
	String display(length, L'?');
	EXPECT_TRUE(Bidi_Reorder_Line(&display[0], nullptr, text, length, level));
	return display;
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
	EXPECT_EQ(ParagraphLevel(L""), 0);
	EXPECT_EQ(ParagraphLevel(L"123 !"), 0);
	EXPECT_EQ(ParagraphLevel(L"Hello"), 0);
	EXPECT_EQ(ParagraphLevel(L"Hello \x05E9\x05DC\x05D5\x05DD"), 0);
	EXPECT_EQ(ParagraphLevel(L"\x05E9\x05DC\x05D5\x05DD Hello"), 1);
	EXPECT_EQ(ParagraphLevel(L"123 \x0633\x0644\x0627\x0645"), 1);
}

TEST(Bidi, ReordersRightToLeftRuns)
{
	// Hebrew "shalom" reads right to left, so its letters are drawn in reverse.
	EXPECT_EQ(Reorder(L"\x05E9\x05DC\x05D5\x05DD", 1), String(L"\x05DD\x05D5\x05DC\x05E9"));

	// A Hebrew word inside left-to-right text is reversed in place.
	EXPECT_EQ(Reorder(L"ab \x05D0\x05D1 cd", 0), String(L"ab \x05D1\x05D0 cd"));

	// Digits keep their order inside right-to-left text.
	EXPECT_EQ(Reorder(L"\x05D0 123", 1), String(L"123 \x05D0"));

	// Latin text keeps its order.
	EXPECT_EQ(Reorder(L"Hello (1)", 0), String(L"Hello (1)"));
}

TEST(Bidi, MirrorsBracketsInRightToLeftRuns)
{
	EXPECT_EQ(Reorder(L"\x05D0(\x05D1)", 1), String(L"(\x05D1)\x05D0"));
}

TEST(Bidi, MapsDisplayPositionsToLogicalIndices)
{
	const unichar text[] = L"ab \x05D0\x05D1";
	unichar display[5];
	int logicalIndex[5] = { -1, -1, -1, -1, -1 };
	ASSERT_TRUE(Bidi_Reorder_Line(display, logicalIndex, text, 5, 0));

	const int expected[5] = { 0, 1, 2, 4, 3 };
	for (int i = 0; i < 5; ++i)
	{
		EXPECT_EQ(logicalIndex[i], expected[i]);
	}
}

TEST(Bidi, ShapesArabicLetters)
{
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
	EXPECT_FALSE(Bidi_Reorder_Line(display, nullptr, L"ab", 2, 2));
	EXPECT_FALSE(Bidi_Reorder_Line(display, nullptr, L"ab", 2, -1));
}
