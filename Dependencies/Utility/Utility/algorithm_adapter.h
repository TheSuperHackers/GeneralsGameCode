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

#include <algorithm>

#if defined(_MSC_VER) && _MSC_VER < 1300 && !defined(USING_STLPORT)

// The VC6 standard library names std::min and std::max _cpp_min and _cpp_max,
// because the Windows headers define min and max macros.
namespace std
{
	template <typename T>
	inline const T& min(const T& a, const T& b)
	{
		return _cpp_min(a, b);
	}

	template <typename T>
	inline const T& max(const T& a, const T& b)
	{
		return _cpp_max(a, b);
	}
}

#endif
