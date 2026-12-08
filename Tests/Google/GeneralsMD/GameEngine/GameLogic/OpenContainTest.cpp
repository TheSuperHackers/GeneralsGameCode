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

#include "WWMath/matrix3d.h"
#include "GameLogic/Module/OpenContain.h"

namespace
{
	// Fake slot lookup for unit tests:
	// - IDs 1..99: 1-slot infantry
	// - IDs 100..199: 3-slot vehicles
	// - IDs >= 200: dead or already-contained objects (0 slots)
	Int fakePendingSlotLookup( ObjectID id, const Object * /*container*/ )
	{
		UnsignedInt rawId = (UnsignedInt)id;
		if( rawId >= 1 && rawId < 100 )
			return 1;
		if( rawId >= 100 && rawId < 200 )
			return 3;
		return 0;
	}
}

TEST(OpenContainSmartLoad, IsObjectIDExcludedHandlesNullAndMatches)
{
	EXPECT_FALSE( OpenContain::isObjectIDExcluded( (ObjectID)10, nullptr, 0 ) );
	EXPECT_FALSE( OpenContain::isObjectIDExcluded( (ObjectID)10, nullptr, 3 ) );

	const ObjectID excluded[] = { (ObjectID)5, (ObjectID)10, (ObjectID)25 };
	EXPECT_TRUE( OpenContain::isObjectIDExcluded( (ObjectID)5, excluded, 3 ) );
	EXPECT_TRUE( OpenContain::isObjectIDExcluded( (ObjectID)10, excluded, 3 ) );
	EXPECT_TRUE( OpenContain::isObjectIDExcluded( (ObjectID)25, excluded, 3 ) );
	EXPECT_FALSE( OpenContain::isObjectIDExcluded( (ObjectID)11, excluded, 3 ) );
	EXPECT_FALSE( OpenContain::isObjectIDExcluded( (ObjectID)10, excluded, 0 ) );
}

TEST(OpenContainSmartLoad, SumPendingEnterSlotsCountsOnlyWantsToEnter)
{
	OpenContain::ObjectEnterExitMap map;
	map[ (ObjectID)1 ] = WANTS_TO_ENTER;
	map[ (ObjectID)2 ] = WANTS_TO_ENTER;
	map[ (ObjectID)3 ] = WANTS_TO_EXIT;
	map[ (ObjectID)4 ] = WANTS_NEITHER;

	Int total = OpenContain::sumPendingEnterSlots( map, nullptr, nullptr, 0, fakePendingSlotLookup );
	EXPECT_EQ( total, 2 );
}

TEST(OpenContainSmartLoad, SumPendingEnterSlotsAccountsForMultiSlotAndDeadEntries)
{
	OpenContain::ObjectEnterExitMap map;
	map[ (ObjectID)1 ] = WANTS_TO_ENTER;    // 1 slot
	map[ (ObjectID)101 ] = WANTS_TO_ENTER;  // 3 slots (e.g. vehicle entering USA Chinook)
	map[ (ObjectID)205 ] = WANTS_TO_ENTER;  // 0 slots (dead / already contained)

	Int total = OpenContain::sumPendingEnterSlots( map, nullptr, nullptr, 0, fakePendingSlotLookup );
	EXPECT_EQ( total, 4 );
}

TEST(OpenContainSmartLoad, SumPendingEnterSlotsSkipsExcludedSelectedUnits)
{
	OpenContain::ObjectEnterExitMap map;
	map[ (ObjectID)1 ] = WANTS_TO_ENTER;    // 1 slot (not excluded)
	map[ (ObjectID)2 ] = WANTS_TO_ENTER;    // 1 slot (excluded)
	map[ (ObjectID)102 ] = WANTS_TO_ENTER;  // 3 slots (excluded)
	map[ (ObjectID)103 ] = WANTS_TO_ENTER;  // 3 slots (not excluded)

	const ObjectID excluded[] = { (ObjectID)2, (ObjectID)102 };
	Int total = OpenContain::sumPendingEnterSlots( map, nullptr, excluded, 2, fakePendingSlotLookup );
	EXPECT_EQ( total, 4 );
}

TEST(OpenContainSmartLoad, SumPendingEnterSlotsHandlesEmptyMapAndNullLookup)
{
	OpenContain::ObjectEnterExitMap emptyMap;
	EXPECT_EQ( OpenContain::sumPendingEnterSlots( emptyMap, nullptr, nullptr, 0, fakePendingSlotLookup ), 0 );

	OpenContain::ObjectEnterExitMap map;
	map[ (ObjectID)1 ] = WANTS_TO_ENTER;
	EXPECT_EQ( OpenContain::sumPendingEnterSlots( map, nullptr, nullptr, 0, nullptr ), 0 );
}
