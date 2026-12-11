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

#include "Common/GlobalData.h"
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

TEST(AIGroupSmartLoad, TwentyUnitsAndFiveHumveesAssignsAllToNearestWithinCap)
{
	// 20 1-slot units near 5 transports (capacity 5 each = 25 total slots).
	// All 20 units should be assigned and no transport should exceed 5.
	std::vector<Int> unitSlotCosts( 20, 1 );
	std::vector<Int> remainingSlots( 5, 5 );
	const Real transportX[ 5 ] = { 0.0f, 40.0f, 80.0f, 120.0f, 160.0f };

	std::vector<AIGroup::SmartLoadCandidatePair> pairs;
	for( Int u = 0; u < 20; ++u )
	{
		Real ux = (Real)(u * 8);
		for( Int t = 0; t < 5; ++t )
		{
			Real dx = ux - transportX[ t ];
			pairs.push_back( makePair( u, t, dx * dx ) );
		}
	}

	std::vector<Int> assigned = AIGroup::solveSmartLoadAssignments( unitSlotCosts, remainingSlots, pairs );
	ASSERT_EQ( assigned.size(), 20u );

	Int perTransport[ 5 ] = { 0, 0, 0, 0, 0 };
	for( Int u = 0; u < 20; ++u )
	{
		ASSERT_GE( assigned[ u ], 0 );
		ASSERT_LT( assigned[ u ], 5 );
		++perTransport[ assigned[ u ] ];
	}

	Int totalRemaining = 0;
	for( Int t = 0; t < 5; ++t )
	{
		EXPECT_LE( perTransport[ t ], 5 );
		EXPECT_EQ( remainingSlots[ t ], 5 - perTransport[ t ] );
		totalRemaining += remainingSlots[ t ];
	}
	EXPECT_EQ( totalRemaining, 5 );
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

TEST(AIGroupSmartLoad, TieBreakingByUnitIDAndTransportIDIsDeterministic)
{
	// 1) Equal distance between two units for 1-slot transport -> lower unitID wins.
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

	// 2) Equal distance and same unitID across two transports -> lower transportID wins.
	std::vector<Int> oneUnitCost( 1, 1 );
	std::vector<Int> twoTransSlotsF( 2, 5 );
	std::vector<Int> twoTransSlotsR( 2, 5 );

	std::vector<AIGroup::SmartLoadCandidatePair> transForward;
	transForward.push_back( makePair( 0, 0, 250.0f ) );
	transForward.push_back( makePair( 0, 1, 250.0f ) );

	std::vector<AIGroup::SmartLoadCandidatePair> transReverse;
	transReverse.push_back( makePair( 0, 1, 250.0f ) );
	transReverse.push_back( makePair( 0, 0, 250.0f ) );

	std::vector<Int> tResF = AIGroup::solveSmartLoadAssignments( oneUnitCost, twoTransSlotsF, transForward );
	std::vector<Int> tResR = AIGroup::solveSmartLoadAssignments( oneUnitCost, twoTransSlotsR, transReverse );

	EXPECT_EQ( tResF, tResR );
	EXPECT_EQ( tResF[ 0 ], 0 );
	EXPECT_EQ( twoTransSlotsF[ 0 ], 4 );
	EXPECT_EQ( twoTransSlotsF[ 1 ], 5 );
}

TEST(AIGroupSmartLoad, SolverHandlesEmptyInvalidIndicesAndZeroSlotCostsSafely)
{
	// Empty pairs returns all -1 without modifying remainingSlots.
	std::vector<Int> costs( 2, 1 );
	std::vector<Int> slots( 1, 5 );
	std::vector<AIGroup::SmartLoadCandidatePair> emptyPairs;
	std::vector<Int> emptyRes = AIGroup::solveSmartLoadAssignments( costs, slots, emptyPairs );
	ASSERT_EQ( emptyRes.size(), 2u );
	EXPECT_EQ( emptyRes[ 0 ], -1 );
	EXPECT_EQ( emptyRes[ 1 ], -1 );
	EXPECT_EQ( slots[ 0 ], 5 );

	// Out-of-bounds indices and zero/negative slot costs are safely skipped.
	std::vector<Int> mixedCosts;
	mixedCosts.push_back( 0 );   // invalid 0-slot unit
	mixedCosts.push_back( -1 );  // invalid negative-slot unit
	mixedCosts.push_back( 1 );   // valid unit

	std::vector<Int> singleSlot( 1, 1 );
	std::vector<AIGroup::SmartLoadCandidatePair> badAndGoodPairs;
	badAndGoodPairs.push_back( makePair( -1, 0, 1.0f ) );   // unitIndex < 0
	badAndGoodPairs.push_back( makePair( 99, 0, 2.0f ) );   // unitIndex >= size
	badAndGoodPairs.push_back( makePair( 2, -1, 3.0f ) );   // transportIndex < 0
	badAndGoodPairs.push_back( makePair( 2, 99, 4.0f ) );   // transportIndex >= size
	badAndGoodPairs.push_back( makePair( 0, 0, 5.0f ) );    // slotCost == 0
	badAndGoodPairs.push_back( makePair( 1, 0, 6.0f ) );    // slotCost < 0
	badAndGoodPairs.push_back( makePair( 2, 0, 10.0f ) );   // valid pair

	std::vector<Int> res = AIGroup::solveSmartLoadAssignments( mixedCosts, singleSlot, badAndGoodPairs );
	ASSERT_EQ( res.size(), 3u );
	EXPECT_EQ( res[ 0 ], -1 );
	EXPECT_EQ( res[ 1 ], -1 );
	EXPECT_EQ( res[ 2 ], 0 );
	EXPECT_EQ( singleSlot[ 0 ], 0 );
}

TEST(AIGroupSmartLoad, SearchRadiusUsesConfiguredGlobalDataOrDefault)
{
	// Without GlobalData initialized, falls back to the default search radius.
	EXPECT_GT( AIGroup::getSmartLoadSearchRadius(), 0.0f );

	// Temporarily point TheWritableGlobalData at a local instance to verify INI-configured overrides.
	GlobalData *previousGlobalData = TheWritableGlobalData;
	GlobalData testGlobalData;
	TheWritableGlobalData = &testGlobalData;

	// Default initialized value matches GameData.ini default.
	EXPECT_FLOAT_EQ( AIGroup::getSmartLoadSearchRadius(), testGlobalData.m_smartLoadSearchRadius );

	// Custom positive value from GameData.ini is respected.
	testGlobalData.m_smartLoadSearchRadius = 250.0f;
	EXPECT_FLOAT_EQ( AIGroup::getSmartLoadSearchRadius(), 250.0f );

	testGlobalData.m_smartLoadSearchRadius = 750.0f;
	EXPECT_FLOAT_EQ( AIGroup::getSmartLoadSearchRadius(), 750.0f );

	// Non-positive values fall back safely to the positive default.
	testGlobalData.m_smartLoadSearchRadius = 0.0f;
	EXPECT_GT( AIGroup::getSmartLoadSearchRadius(), 0.0f );
	testGlobalData.m_smartLoadSearchRadius = -50.0f;
	EXPECT_GT( AIGroup::getSmartLoadSearchRadius(), 0.0f );

	TheWritableGlobalData = previousGlobalData;
}

TEST(AIGroupSmartLoad, RangeCheckRespectsConfiguredSearchRadiusAndClickedCluster)
{
	const Real radius = 250.0f;
	const Real maxRangeSq = radius * radius;
	const Coord3D unitPos = makePos( 0.0f, 0.0f );
	const Coord3D nearUnitTrans = makePos( 20.0f, 0.0f );
	const Coord3D exactUnitBoundary = makePos( radius, 0.0f );
	const Coord3D justOutsideUnit = makePos( radius + 0.5f, 0.0f );
	const Coord3D clickedFarTrans = makePos( 1000.0f, 0.0f );
	const Coord3D clusteredNearClicked = makePos( 1000.0f + radius * 0.5f, 0.0f );
	const Coord3D exactClickedBoundary = makePos( 1000.0f + radius, 0.0f );
	const Coord3D justOutsideClicked = makePos( 1000.0f + radius + 0.5f, 0.0f );

	// No preferred target: check relative to unitPos (inclusive at configured radius).
	EXPECT_TRUE( AIGroup::isTransportInSmartLoadRange( unitPos, nearUnitTrans, nullptr, FALSE, maxRangeSq ) );
	EXPECT_TRUE( AIGroup::isTransportInSmartLoadRange( unitPos, exactUnitBoundary, nullptr, FALSE, maxRangeSq ) );
	EXPECT_FALSE( AIGroup::isTransportInSmartLoadRange( unitPos, justOutsideUnit, nullptr, FALSE, maxRangeSq ) );

	// Explicitly clicked transport at 1000 units -> always allowed.
	EXPECT_TRUE( AIGroup::isTransportInSmartLoadRange( unitPos, clickedFarTrans, &clickedFarTrans, TRUE, maxRangeSq ) );

	// Secondary transports within configured radius of clicked transport (inclusive) -> allowed.
	EXPECT_TRUE( AIGroup::isTransportInSmartLoadRange( unitPos, clusteredNearClicked, &clickedFarTrans, FALSE, maxRangeSq ) );
	EXPECT_TRUE( AIGroup::isTransportInSmartLoadRange( unitPos, exactClickedBoundary, &clickedFarTrans, FALSE, maxRangeSq ) );
	EXPECT_FALSE( AIGroup::isTransportInSmartLoadRange( unitPos, justOutsideClicked, &clickedFarTrans, FALSE, maxRangeSq ) );

	// Transport right next to the unit (x=20) is NOT eligible when player clicked a transport at x=1000.
	EXPECT_FALSE( AIGroup::isTransportInSmartLoadRange( unitPos, nearUnitTrans, &clickedFarTrans, FALSE, maxRangeSq ) );
}

TEST(AIGroupSmartLoad, NullAndEmptyGuardsReturnFalse)
{
	EXPECT_FALSE( AIGroup::isValidSmartLoadTransport( nullptr, nullptr ) );

	std::vector<const Object *> emptyUnits;
	EXPECT_FALSE( AIGroup::canSelectionSmartLoadNearTransport( emptyUnits, nullptr, CMD_FROM_PLAYER ) );

	std::vector<const Object *> nullUnits( 2, nullptr );
	EXPECT_FALSE( AIGroup::canSelectionSmartLoadNearTransport( nullUnits, nullptr, CMD_FROM_PLAYER ) );
}
