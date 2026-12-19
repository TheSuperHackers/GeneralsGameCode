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

#include "Utility/stringex.h"

TEST(StringEx, StrlcpyTruncatesAndTerminates)
{
	char buffer[4];
	EXPECT_EQ(strlcpy_t(buffer, "hello"), 5u);
	EXPECT_STREQ(buffer, "hel");
}

TEST(StringEx, StrnlenStopsAtNullOrMaxlen)
{
	const char buffer[] = { 'a', 'b', 'c', '\0' };
	EXPECT_EQ(strnlen_t(buffer, 2), 2u);
	EXPECT_EQ(strnlen_t(buffer, 0), 0u);
	// maxlen larger than the buffer must stop at the null without forming a pointer past it.
	EXPECT_EQ(strnlen_t(buffer, static_cast<size_t>(-1)), 3u);
}

TEST(StringEx, StartsWithAndEndsWith)
{
	EXPECT_TRUE(startsWith("hello", "he"));
	EXPECT_TRUE(startsWith("hello", "hello"));
	EXPECT_TRUE(startsWith("hello", ""));
	EXPECT_FALSE(startsWith("hello", "hex"));
	EXPECT_FALSE(startsWith("he", "hello"));

	EXPECT_TRUE(endsWith("hello", "lo"));
	EXPECT_TRUE(endsWith("hello", "hello"));
	EXPECT_TRUE(endsWith("hello", ""));
	EXPECT_FALSE(endsWith("hello", "Lo"));
	EXPECT_FALSE(endsWith("lo", "hello"));

	EXPECT_TRUE(startsWith(L"hello", L"he"));
	EXPECT_FALSE(endsWith(L"hello", L"he"));
}
