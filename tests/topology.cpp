/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include <bx/blk-allocators.h>
#include <utility>

#include "test.h"
#include "topology.h"

namespace
{
	struct ScratchAllocator
	{
		bx::DebugStompAllocator m_stomp{bx::DebugStompAllocator::Mode::Overrun, 1024*1024};
		bx::StatsAllocatorT<bx::DebugStompAllocator> m_stats{m_stomp};
		bx::ImplementAllocatorBlkInterfaceT<decltype(m_stats)> m_allocator{m_stats};
	};

	template<typename IndexT, uint32_t NumSrc, uint32_t NumDst>
	void checkConvert(
		  bgfx::TopologyConvert::Enum _conversion
		, const IndexT (&_src)[NumSrc]
		, const IndexT (&_expected)[NumDst]
		)
	{
		using namespace bgfx;

		const bool index32 = 4 == sizeof(IndexT);
		if (TopologyConvert::TriListFlipWinding  == _conversion
		||  TopologyConvert::TriStripFlipWinding == _conversion)
		{
			REQUIRE(NumDst == topologyConvert(_conversion, NULL, 0, _src, NumSrc, index32, NULL) );
		}

		IndexT dst[NumDst+1] = {};
		const uint32_t size = sizeof(_expected);
		REQUIRE(NumDst == topologyConvert(_conversion, dst, size, _src, NumSrc, index32, NULL) );
		for (uint32_t ii = 0; ii < NumDst; ++ii)
		{
			CAPTURE(ii);
			REQUIRE(_expected[ii] == dst[ii]);
		}

		REQUIRE(0 == dst[NumDst]);
	}
} // namespace

TEMPLATE_TEST_CASE("topologyConvert: winding", "", uint16_t, uint32_t)
{
	using namespace bgfx;
	using IndexT = TestType;

	const IndexT hi = IndexT(-1);

	SECTION("TriList")
	{
		const IndexT src[] = { hi, 2, 3, 4, 5, 6 };
		const IndexT dst[] = { hi, 3, 2, 4, 6, 5 };
		checkConvert(TopologyConvert::TriListFlipWinding, src, dst);
	}

	SECTION("TriStrip even")
	{
		const IndexT src[] = { hi, 2, 3, 4 };
		const IndexT dst[] = { 4, 4, 3, 2, hi };
		checkConvert(TopologyConvert::TriStripFlipWinding, src, dst);
	}

	SECTION("TriStrip odd")
	{
		const IndexT src[] = { hi, 2, 3, 4, 5 };
		const IndexT dst[] = { 5, 4, 3, 2, hi };
		checkConvert(TopologyConvert::TriStripFlipWinding, src, dst);
	}
}

TEMPLATE_TEST_CASE("topologyConvert: strips", "", uint16_t, uint32_t)
{
	using namespace bgfx;
	using IndexT = TestType;

	const IndexT hi = IndexT(-1);

	SECTION("TriStripToTriList")
	{
		const IndexT src[] = { hi, 2, 3, 4, 4, 5, 6 };
		const IndexT dst[] = { hi, 2, 3, 2, 3, 4, 4, 5, 6 };
		checkConvert(TopologyConvert::TriStripToTriList, src, dst);
	}

	SECTION("LineStripToLineList")
	{
		const IndexT src[] = { hi, 2, 2, 4, 5 };
		const IndexT dst[] = { hi, 2, 2, 4, 4, 5 };
		checkConvert(TopologyConvert::LineStripToLineList, src, dst);
	}
}

TEMPLATE_TEST_CASE("topologyConvert: shared edge", "", uint16_t, uint32_t)
{
	using namespace bgfx;
	using IndexT = TestType;

	const bool index32 = 4 == sizeof(IndexT);
	const IndexT hi = IndexT(-1);
	const IndexT src[] = { hi, 2, 1, 2, hi, 3 };
	const TopologyConvert::Enum mode = TopologyConvert::TriListToLineList;
	ScratchAllocator scratch;
	bx::AllocatorBlkI* allocator = &scratch.m_allocator;

	REQUIRE( 0 == topologyConvert(mode, NULL, 0, src, 6, index32, NULL) );
	REQUIRE(10 == topologyConvert(mode, NULL, 0, src, 6, index32, allocator) );

	IndexT dst[12] = {};
	REQUIRE(10 == topologyConvert(mode, dst, sizeof(dst), src, 6, index32, allocator) );
	REQUIRE(0 == dst[10]);
	REQUIRE(0 == scratch.m_stats.getNumBlocks() );

	using Edge = std::pair<uint32_t, uint32_t>;
	const Edge expected[] = { { 1u, 2u }, { 1u, hi }, { 2u, 3u }, { 2u, hi }, { 3u, hi } };
	Edge edges[BX_COUNTOF(expected)];
	for (uint32_t ii = 0; ii < BX_COUNTOF(edges); ++ii)
	{
		const IndexT a = dst[2*ii];
		const IndexT b = dst[2*ii+1];
		edges[ii] = { bx::min(a, b), bx::max(a, b) };
	}

	REQUIRE_THAT(edges, Catch::Matchers::UnorderedRangeEquals(expected) );
}

TEMPLATE_TEST_CASE("topologyConvert: truncation", "", uint16_t, uint32_t)
{
	using namespace bgfx;
	using IndexT = TestType;

	const bool index32 = 4 == sizeof(IndexT);
	const IndexT src[] = { 1, 2, 3, 4, 5, 6 };

	struct Test
	{
		TopologyConvert::Enum mode;
		uint32_t capacity;
		uint32_t result;
	};

	const Test tests[] =
	{
		{ TopologyConvert::TriListFlipWinding,  3, 6 },
		{ TopologyConvert::TriStripFlipWinding, 0, 7 },
		{ TopologyConvert::TriStripFlipWinding, 2, 7 },
		{ TopologyConvert::TriStripToTriList,   3, 3 },
		{ TopologyConvert::LineStripToLineList, 2, 2 },
		{ TopologyConvert::TriListToLineList,   2, 2 },
	};

	bx::AllocatorBlkI* allocator = bx::getDefaultAllocatorBlk();
	for (const Test& test : tests)
	{
		CAPTURE(test.mode);
		IndexT dst[12] = {};
		const uint32_t size = test.capacity*sizeof(IndexT);
		const uint32_t num = topologyConvert(test.mode, dst, size, src, 6, index32, allocator);
		REQUIRE(test.result == num);
		for (uint32_t ii = 0; ii < test.capacity; ++ii)
		{
			REQUIRE(0 != dst[ii]);
		}

		REQUIRE(0 == dst[test.capacity]);
	}
}

TEST_CASE("topologyConvert: invalid conversion")
{
	using namespace bgfx;

	const uint16_t src[] = { 1, 2, 3 };
	uint16_t dst[] = { 4, 5, 6 };
	REQUIRE(0 == topologyConvert(TopologyConvert::Count, dst, sizeof(dst), src, 3, false, NULL) );
	REQUIRE(4 == dst[0]);
	REQUIRE(5 == dst[1]);
	REQUIRE(6 == dst[2]);
}

TEMPLATE_TEST_CASE("topologySortTriList", "", uint16_t, uint32_t)
{
	using namespace bgfx;
	using IndexT = TestType;

	const float dir[] = { 0, 0, 1 };
	const float pos[] = { 0, 0, 1 };
	const float vertices[][4] =
	{
		{ 0, 0, -9, 0 }, { 0, 0,  1, 0 }, { 0, 0, 2, 0 },
		{ 0, 0, -4, 0 }, { 0, 0, -3, 0 }, { 0, 0, 8, 0 },
		{ 0, 0, -2, 0 }, { 0, 0, -1, 0 }, { 0, 0, 0, 0 },
	};
	const IndexT src[] = { 2, 0, 1, 3, 5, 4, 7, 6, 8 };

	struct Test
	{
		TopologySort::Enum sort;
		uint8_t order[3];
	};

	const Test tests[] =
	{
		{ TopologySort::DirectionFrontToBackMin, { 0, 1, 2 } },
		{ TopologySort::DirectionFrontToBackAvg, { 0, 2, 1 } },
		{ TopologySort::DirectionFrontToBackMax, { 2, 0, 1 } },
		{ TopologySort::DirectionBackToFrontMin, { 2, 1, 0 } },
		{ TopologySort::DirectionBackToFrontAvg, { 1, 2, 0 } },
		{ TopologySort::DirectionBackToFrontMax, { 1, 0, 2 } },
		{ TopologySort::DistanceFrontToBackMin,  { 0, 2, 1 } },
		{ TopologySort::DistanceFrontToBackAvg,  { 2, 0, 1 } },
		{ TopologySort::DistanceFrontToBackMax,  { 2, 1, 0 } },
		{ TopologySort::DistanceBackToFrontMin,  { 1, 2, 0 } },
		{ TopologySort::DistanceBackToFrontAvg,  { 1, 0, 2 } },
		{ TopologySort::DistanceBackToFrontMax,  { 0, 1, 2 } },
		// Unknown modes fall back to DirectionFrontToBackMin.
		{ TopologySort::Count,                   { 0, 1, 2 } },
	};

	ScratchAllocator scratch;
	for (const Test& test : tests)
	{
		CAPTURE(test.sort);
		IndexT dst[BX_COUNTOF(src)];
		topologySortTriList(test.sort, dst, sizeof(dst), dir, pos, vertices, sizeof(vertices[0])
			, src, BX_COUNTOF(src), 4 == sizeof(IndexT), &scratch.m_allocator);
		REQUIRE(0 == scratch.m_stats.getNumBlocks() );
		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			REQUIRE(0 == bx::memCmp(&dst[ii*3], &src[test.order[ii]*3], 3*sizeof(IndexT) ) );
		}
	}
}

TEMPLATE_TEST_CASE("topologyConvert: source range", "", uint16_t, uint32_t)
{
	using namespace bgfx;
	using IndexT = TestType;

	const bool index32 = 4 == sizeof(IndexT);
	const IndexT src[] = { 1, 2, 3, 4, 5, 6 };
	IndexT dst[12] = {};

	SECTION("TriListFlipWinding")
	{
		const TopologyConvert::Enum mode = TopologyConvert::TriListFlipWinding;
		REQUIRE(3 == topologyConvert(mode, dst, sizeof(dst), src, 3, index32, NULL) );
		REQUIRE(0 == dst[3]);
	}

	SECTION("TriStripToTriList")
	{
		const TopologyConvert::Enum mode = TopologyConvert::TriStripToTriList;
		REQUIRE(3 == topologyConvert(mode, dst, sizeof(dst), src, 3, index32, NULL) );
		REQUIRE(0 == dst[3]);
	}

	SECTION("LineStripToLineList")
	{
		const TopologyConvert::Enum mode = TopologyConvert::LineStripToLineList;
		REQUIRE(4 == topologyConvert(mode, dst, sizeof(dst), src, 3, index32, NULL) );
		REQUIRE(0 == dst[4]);
	}
}

TEMPLATE_TEST_CASE("topologyConvert: duplicate triangles", "", uint16_t, uint32_t)
{
	using namespace bgfx;
	using IndexT = TestType;

	const IndexT indices[] = { 0, 1, 2, 2, 1, 0 };
	const bool index32 = 4 == sizeof(IndexT);
	const TopologyConvert::Enum mode = TopologyConvert::TriListToLineList;
	ScratchAllocator scratch;
	bx::AllocatorBlkI* allocator = &scratch.m_allocator;

	// End the index buffer at the guard page so an extra triangle read is caught.
	const size_t size = bx::alignUp(sizeof(indices), bx::Blk::kMinBlockAlignment);
	uint8_t* data = (uint8_t*)bx::allocPtr(allocator, size);
	uint8_t* src = data + (size - sizeof(indices) );
	bx::memCopy(src, indices, sizeof(indices) );

	IndexT dst[12] = {};
	const uint32_t num = BX_COUNTOF(indices);
	const uint32_t count = topologyConvert(mode, NULL, 0, src, num, index32, allocator);
	const uint32_t written = topologyConvert(mode, dst, sizeof(dst), src, num, index32, allocator);
	bx::freePtr(data);

	REQUIRE(6 == count);
	REQUIRE(6 == written);
	REQUIRE(0 == dst[6]);
	REQUIRE(0 == scratch.m_stats.getNumBlocks() );
}

TEST_CASE("topologySortTriList: large projected depths")
{
	using namespace bgfx;

	// Both sums fit in a float. Scaling them up before sorting would overflow.
	const float vertices[][3] =
	{
		{ 0, 0, 8e37f }, { 1, 0, 8e37f }, { 0, 1, 8e37f },
		{ 0, 0, 5e37f }, { 1, 0, 5e37f }, { 0, 1, 5e37f },
	};
	const float dir[] = { 0, 0, 1 };
	const float pos[] = { 0, 0, 0 };
	const uint16_t src[] = { 0, 1, 2, 3, 4, 5 };
	const uint16_t expected[] = { 3, 4, 5, 0, 1, 2 };
	uint16_t dst[6] = {};
	topologySortTriList(TopologySort::DirectionFrontToBackAvg, dst, sizeof(dst)
		, dir, pos, vertices, sizeof(vertices[0]), src, BX_COUNTOF(src), false
		, bx::getDefaultAllocatorBlk() );
	REQUIRE(0 == bx::memCmp(expected, dst, sizeof(dst) ) );
}
