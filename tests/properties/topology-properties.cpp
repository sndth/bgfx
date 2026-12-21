/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include <bx/blk.h>

#include "properties.h"
#include "topology.h"

TEMPLATE_TEST_CASE("topologyConvert: flip winding twice", "", uint16_t, uint32_t)
{
	using namespace bgfx;
	using IndexT = TestType;

	const bool index32 = 4 == sizeof(IndexT);
	const TopologyConvert::Enum mode = TopologyConvert::TriListFlipWinding;
	for (uint32_t iteration = 0; iteration < g_iterations; ++iteration)
	{
		const uint32_t seed = g_seed + iteration;
		CAPTURE(seed);
		bx::RngShr3 rng(seed);
		IndexT src[48], flipped[48], dst[48];
		for (IndexT& index : src)
		{
			index = IndexT(rng.gen() );
		}

		const uint32_t num = 3*(1+rng.gen()%16);
		const uint32_t size = num*sizeof(IndexT);
		REQUIRE(num == topologyConvert(mode, flipped, size, src, num, index32, NULL) );
		REQUIRE(num == topologyConvert(mode, dst, size, flipped, num, index32, NULL) );
		REQUIRE(0 == bx::memCmp(src, dst, size) );
		for (uint32_t ii = 0; ii < num; ii += 3)
		{
			REQUIRE(src[ii]   == flipped[ii]);
			REQUIRE(src[ii+1] == flipped[ii+2]);
			REQUIRE(src[ii+2] == flipped[ii+1]);
		}
	}
}

TEMPLATE_TEST_CASE("topologySortTriList: depth order and permutation", "", uint16_t, uint32_t)
{
	using namespace bgfx;
	using IndexT = TestType;

	const float dir[] = { 0, 0, 1 };
	const float pos[] = { 0, 0, 0 };
	for (uint32_t iteration = 0; iteration < g_iterations; ++iteration)
	{
		const uint32_t seed = g_seed + iteration;
		CAPTURE(seed);
		bx::RngShr3 rng(seed);
		float vertices[24][3];
		IndexT src[24], dst[24];
		for (uint32_t ii = 0; ii < BX_COUNTOF(src); ++ii)
		{
			src[ii] = IndexT(ii);
			vertices[ii][0] = 1 == ii%3 ? 1.0f : 0.0f;
			vertices[ii][1] = 2 == ii%3 ? 1.0f : 0.0f;
			vertices[ii][2] = float(int32_t(rng.gen()%201) - 100);
		}

		topologySortTriList(TopologySort::DirectionFrontToBackAvg, dst, sizeof(dst)
			, dir, pos, vertices, sizeof(vertices[0]), src, BX_COUNTOF(src)
			, 4 == sizeof(IndexT), bx::getDefaultAllocatorBlk() );

		bool seen[8] = {};
		float previous = -301.0f;
		for (uint32_t ii = 0; ii < BX_COUNTOF(dst); ii += 3)
		{
			const uint32_t first = dst[ii];
			REQUIRE(first < BX_COUNTOF(src) );
			REQUIRE(0 == first%3);
			REQUIRE_FALSE(seen[first/3]);
			seen[first/3] = true;
			REQUIRE(first+1 == dst[ii+1]);
			REQUIRE(first+2 == dst[ii+2]);

			const float depth = vertices[first][2] + vertices[first+1][2] + vertices[first+2][2];
			REQUIRE(previous <= depth);
			previous = depth;
		}
	}
}
