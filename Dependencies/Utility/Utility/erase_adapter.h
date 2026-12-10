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

// This file provides std::erase and std::erase_if for std::vector, std::list and std::deque. C++20 declares them in
// each container header, so this file includes those headers. VC6 has no C++20 and gets function templates that do
// what the standard functions do: on a vector or deque they move the kept elements to the front with std::remove_if
// and erase the rest in one call, and on a list they move the matching nodes to the front and erase them at the end, so
// iterators to the kept elements still point to the same values.
// Use them instead of writing a loop that erases the elements that equal a value or match a predicate.
//
// The VC6 functions differ from the standard functions in these points:
// - std::erase converts the value to the element type before it compares them.
// - They return size_t instead of the size_type of the container.

#pragma once

#include <deque>
#include <list>
#include <vector>

#if defined(_MSC_VER) && _MSC_VER < 1300

#include <algorithm>
#include <functional>
#include <stddef.h>

namespace std
{
template <class T, class Alloc, class Predicate>
inline size_t erase_if(vector<T, Alloc>& container, Predicate pred)
{
	const size_t oldSize = container.size();
	container.erase(std::remove_if(container.begin(), container.end(), pred), container.end());
	return oldSize - container.size();
}

template <class T, class Alloc, class Predicate>
inline size_t erase_if(deque<T, Alloc>& container, Predicate pred)
{
	const size_t oldSize = container.size();
	container.erase(std::remove_if(container.begin(), container.end(), pred), container.end());
	return oldSize - container.size();
}

template <class T, class Alloc, class Predicate>
inline size_t erase_if(list<T, Alloc>& container, Predicate pred)
{
	// std::remove_if would move values between the nodes, so move the matching nodes to the front of the list instead,
	// in front of the first kept node. Like the standard function, this destroys them only after the predicate has seen
	// every element.
	size_t count = 0;
	typename list<T, Alloc>::iterator kept = container.end();
	typename list<T, Alloc>::iterator it = container.begin();
	while (it != container.end())
	{
		typename list<T, Alloc>::iterator next = it;
		++next;
		if (pred(*it))
		{
			container.splice(container.begin(), container, it);
			++count;
		}
		else if (kept == container.end())
		{
			kept = it;
		}

		it = next;
	}

	container.erase(container.begin(), kept);
	return count;
}

template <class Container, class T>
inline size_t erase(Container& container, const T& value)
{
	typedef typename Container::value_type value_type;
	return std::erase_if(container, std::bind2nd(std::equal_to<value_type>(), value));
}
}

#endif
