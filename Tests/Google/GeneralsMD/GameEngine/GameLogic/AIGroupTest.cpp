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
#include <algorithm>
#include <vector>

#include "GameLogic/AI.h"

namespace
{
	AIGroup::SmartLoadCandidatePair makePair( Int unitIdx, Int transIdx, Real distSq )
	{
		AIGroup::SmartLoadCandidatePair p;
		p.unitIndex = unitIdx;
		p.transportIndex = transIdx;
		p.distSq = distSq;
		p.unitID = (ObjectID)(100 + unitIdx);
		p.transportID = (ObjectID)(1000 + transIdx);
		return p;
	}

	Coord3D makePos( Real x, Real y )
	{
		Coord3D c;
		c.x = x;
		c.y = y;
		c.z = 0.0f;
		return c;
	}
}

TEST(AIGroupSmartLoad, TwentyUnitsAndThreeHumveesAssignsFifteenClosest)
{
	// 20 1-slot units laid out along X = 0, 10, 20, ..., 190
	// 3 transports (capacity 5 each) at X = 0, 50, 100
	std::vector<Int> unitSlotCosts( 20, 1 );
	std::vector<Int> remainingSlots( 3, 5 );
	const Real transportX[ 3 ] = { 0.0f, 50.0f, 100.0f };

	std::vector<AIGroup::SmartLoadCandidatePair> pairs;
	for( Int u = 0; u < 20; ++u )
	{
		Real ux = (Real)(u * 10);
		for( Int t = 0; t < 3; ++t )
		{
			Real dx = ux - transportX[ t ];
			pairs.push_back( makePair( u, t, dx * dx ) );
		}
	}

	std::vector<Int> assigned = AIGroup::solveSmartLoadAssignments( unitSlotCosts, remainingSlots, pairs );
	ASSERT_EQ( assigned.size(), 20u );

	Int assignedCount = 0;
	Int perTransport[ 3 ] = { 0, 0, 0 };
	for( Int u = 0; u < 20; ++u )
	{
		if( assigned[ u ] >= 0 )
		{
			++assignedCount;
			++perTransport[ assigned[ u ] ];
		}
	}

	EXPECT_EQ( assignedCount, 15 );
	EXPECT_EQ( perTransport[ 0 ], 5 );
	EXPECT_EQ( perTransport[ 1 ], 5 );
	EXPECT_EQ( perTransport[ 2 ], 5 );
	EXPECT_EQ( remainingSlots[ 0 ], 0 );
	EXPECT_EQ( remainingSlots[ 1 ], 0 );
	EXPECT_EQ( remainingSlots[ 2 ], 0 );

	// The 5 farthest units (X = 150..190) should remain unassigned.
	for( Int u = 15; u < 20; ++u )
	{
		EXPECT_EQ( assigned[ u ], -1 );
	}
}

TEST(AIGroupSmartLoad, RespectsPartiallyFilledTransportsAndOverflowsToNextNearest)
{
	// 6 1-slot units all closest to transport 0, which only has 2 slots remaining.
	// Transport 1 has 5 slots remaining and should receive the remaining 4 units.
	std::vector<Int> unitSlotCosts( 6, 1 );
	std::vector<Int> remainingSlots;
	remainingSlots.push_back( 2 );
	remainingSlots.push_back( 5 );

	std::vector<AIGroup::SmartLoadCandidatePair> pairs;
	for( Int u = 0; u < 6; ++u )
	{
		// Unit 0 is closest to T0, unit 5 is farthest from T0.
		Real distToT0 = (Real)((u + 1) * 10);
		Real distToT1 = (Real)((u + 1) * 10 + 100);
		pairs.push_back( makePair( u, 0, distToT0 * distToT0 ) );
		pairs.push_back( makePair( u, 1, distToT1 * distToT1 ) );
	}

	std::vector<Int> assigned = AIGroup::solveSmartLoadAssignments( unitSlotCosts, remainingSlots, pairs );
	ASSERT_EQ( assigned.size(), 6u );

	// Closest two units (0 and 1) get T0; remaining four (2..5) overflow to T1.
	EXPECT_EQ( assigned[ 0 ], 0 );
	EXPECT_EQ( assigned[ 1 ], 0 );
	for( Int u = 2; u < 6; ++u )
	{
		EXPECT_EQ( assigned[ u ], 1 );
	}
	EXPECT_EQ( remainingSlots[ 0 ], 0 );
	EXPECT_EQ( remainingSlots[ 1 ], 1 );
}

TEST(AIGroupSmartLoad, MultiSlotUnitsDoNotOverfillTransport)
{
	// Unit 0: 3-slot vehicle, Unit 1: 3-slot vehicle, Unit 2: 1-slot infantry
	// Transport 0 has 5 slots: should take Unit 0 (3 slots) + Unit 2 (1 slot), leaving 1 slot,
	// and skip Unit 1 (3 slots) because 3 > 2 remaining.
	std::vector<Int> unitSlotCosts;
	unitSlotCosts.push_back( 3 );
	unitSlotCosts.push_back( 3 );
	unitSlotCosts.push_back( 1 );

	std::vector<Int> remainingSlots( 1, 5 );
	std::vector<AIGroup::SmartLoadCandidatePair> pairs;
	pairs.push_back( makePair( 0, 0, 100.0f ) );
	pairs.push_back( makePair( 1, 0, 200.0f ) );
	pairs.push_back( makePair( 2, 0, 300.0f ) );

	std::vector<Int> assigned = AIGroup::solveSmartLoadAssignments( unitSlotCosts, remainingSlots, pairs );
	ASSERT_EQ( assigned.size(), 3u );
	EXPECT_EQ( assigned[ 0 ], 0 );
	EXPECT_EQ( assigned[ 1 ], -1 );
	EXPECT_EQ( assigned[ 2 ], 0 );
	EXPECT_EQ( remainingSlots[ 0 ], 1 );
}

TEST(AIGroupSmartLoad, TieBreakingIsDeterministicRegardlessOfPairOrder)
{
	// Two units at identical distance from a 1-slot transport: lower unitID must always win.
	std::vector<Int> unitSlotCosts( 2, 1 );
	std::vector<Int> slotsForward( 1, 1 );
	std::vector<Int> slotsReverse( 1, 1 );

	std::vector<AIGroup::SmartLoadCandidatePair> pairsForward;
	pairsForward.push_back( makePair( 0, 0, 400.0f ) );
	pairsForward.push_back( makePair( 1, 0, 400.0f ) );

	std::vector<AIGroup::SmartLoadCandidatePair> pairsReverse;
	pairsReverse.push_back( makePair( 1, 0, 400.0f ) );
	pairsReverse.push_back( makePair( 0, 0, 400.0f ) );

	std::vector<Int> resForward = AIGroup::solveSmartLoadAssignments( unitSlotCosts, slotsForward, pairsForward );
	std::vector<Int> resReverse = AIGroup::solveSmartLoadAssignments( unitSlotCosts, slotsReverse, pairsReverse );

	EXPECT_EQ( resForward, resReverse );
	EXPECT_EQ( resForward[ 0 ], 0 );
	EXPECT_EQ( resForward[ 1 ], -1 );
}

TEST(AIGroupSmartLoad, RangeCheckRespects400UnitRadiusAndClickedCluster)
{
	const Real maxRangeSq = 400.0f * 400.0f;
	const Coord3D unitPos = makePos( 0.0f, 0.0f );
	const Coord3D nearUnitTrans = makePos( 20.0f, 0.0f );
	const Coord3D clickedFarTrans = makePos( 1000.0f, 0.0f );
	const Coord3D clusteredNearClicked = makePos( 1150.0f, 0.0f );
	const Coord3D unrelatedFar = makePos( 1600.0f, 0.0f );

	// No preferred target: within 400 units of unit -> allowed; beyond 400 -> rejected.
	EXPECT_TRUE( AIGroup::isTransportInSmartLoadRange( unitPos, nearUnitTrans, nullptr, FALSE, maxRangeSq ) );
	EXPECT_FALSE( AIGroup::isTransportInSmartLoadRange( unitPos, clickedFarTrans, nullptr, FALSE, maxRangeSq ) );

	// Explicitly clicked transport at 1000 units -> allowed.
	EXPECT_TRUE( AIGroup::isTransportInSmartLoadRange( unitPos, clickedFarTrans, &clickedFarTrans, TRUE, maxRangeSq ) );

	// Secondary transport clustered 150 units from the clicked transport -> allowed.
	EXPECT_TRUE( AIGroup::isTransportInSmartLoadRange( unitPos, clusteredNearClicked, &clickedFarTrans, FALSE, maxRangeSq ) );

	// Transport right next to the unit (x=20) is NOT eligible when player clicked a transport at x=1000.
	EXPECT_FALSE( AIGroup::isTransportInSmartLoadRange( unitPos, nearUnitTrans, &clickedFarTrans, FALSE, maxRangeSq ) );

	// Unrelated transport 600 units from clicked transport -> rejected.
	EXPECT_FALSE( AIGroup::isTransportInSmartLoadRange( unitPos, unrelatedFar, &clickedFarTrans, FALSE, maxRangeSq ) );
}
