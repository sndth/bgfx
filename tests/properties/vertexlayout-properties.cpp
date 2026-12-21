/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include "properties.h"
#include "vertexlayout.h"

TEST_CASE("VertexLayout: serialization preserves attribute placement")
{
	using namespace bgfx;

	for (uint32_t iteration = 0; iteration < g_iterations; ++iteration)
	{
		const uint32_t seed = g_seed + iteration;
		CAPTURE(seed);
		bx::RngShr3 rng(seed);
		const uint8_t padding = uint8_t(4*(rng.gen()%4) );
		CAPTURE(padding);
		VertexLayout src;
		src.begin()
			.add(Attrib::Position, 3, AttribType::Float)
			.skip(padding)
			.add(Attrib::Color0, 4, AttribType::Uint8, true)
			.add(Attrib::TexCoord0, uint8_t(1+rng.gen()%4), AttribType::Float)
			.end();

		uint8_t data[64];
		bx::StaticMemoryBlockWriter writer(data, sizeof(data) );
		bx::Error err;
		const int32_t size = bgfx::write(&writer, src, &err);
		REQUIRE(err.isOk() );

		VertexLayout dst;
		bx::MemoryReader reader(data, size);
		REQUIRE(size == bgfx::read(&reader, dst, &err) );
		REQUIRE(err.isOk() );
		REQUIRE(src.getStride() == dst.getStride() );
		REQUIRE(src.getOffset(Attrib::Color0) == dst.getOffset(Attrib::Color0) );
		REQUIRE(src.getOffset(Attrib::TexCoord0) == dst.getOffset(Attrib::TexCoord0) );
		REQUIRE(src.m_hash == dst.m_hash);
	}
}

TEST_CASE("vertexConvert: normalized color agrees with vertexUnpack")
{
	using namespace bgfx;

	VertexLayout src, dst;
	src.begin().add(Attrib::Color0, 4, AttribType::Uint8, true).end();
	dst.begin().add(Attrib::Color0, 4, AttribType::Float).end();

	for (uint32_t iteration = 0; iteration < g_iterations; ++iteration)
	{
		const uint32_t seed = g_seed + iteration;
		CAPTURE(seed);
		bx::RngShr3 rng(seed);
		uint8_t colors[8][4];
		for (auto& color : colors)
		{
			for (uint8_t& component : color)
			{
				component = uint8_t(rng.gen() );
			}
		}

		float converted[8][4];
		vertexConvert(dst, converted, src, colors, BX_COUNTOF(colors) );
		for (uint32_t ii = 0; ii < BX_COUNTOF(colors); ++ii)
		{
			CAPTURE(ii);
			float unpacked[4];
			vertexUnpack(unpacked, Attrib::Color0, src, colors, ii);
			for (uint32_t jj = 0; jj < 4; ++jj)
			{
				REQUIRE(converted[ii][jj] == Catch::Approx(colors[ii][jj]/255.0f) );
				REQUIRE(converted[ii][jj] == unpacked[jj]);
			}
		}
	}
}

TEST_CASE("vertexPack: half round trip for exactly representable values")
{
	using namespace bgfx;

	VertexLayout layout;
	layout.begin().add(Attrib::TexCoord0, 4, AttribType::Half).end();
	for (uint32_t iteration = 0; iteration < g_iterations; ++iteration)
	{
		const uint32_t seed = g_seed + iteration;
		CAPTURE(seed);
		bx::RngShr3 rng(seed);
		float input[4];
		for (float& value : input)
		{
			value = (int32_t(rng.gen()%4097) - 2048)/16.0f;
		}

		uint16_t packed[4];
		float output[4];
		vertexPack(input, false, Attrib::TexCoord0, layout, packed);
		vertexUnpack(output, Attrib::TexCoord0, layout, packed);
		for (uint32_t ii = 0; ii < 4; ++ii)
		{
			REQUIRE(input[ii] == output[ii]);
		}
	}
}
