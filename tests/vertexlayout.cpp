/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include <bx/string.h>

#include "test.h"
#include "vertexlayout.h"

TEST_CASE("VertexLayout: stride and offsets")
{
	using namespace bgfx;

	VertexLayout layout;
	REQUIRE(0 == layout.getStride() );

	layout.begin()
		.add(Attrib::Position, 3, AttribType::Float)
		.skip(4)
		.add(Attrib::Color0, 4, AttribType::Uint8, true)
		.add(Attrib::TexCoord0, 2, AttribType::Half)
		.end();

	REQUIRE(layout.has(Attrib::Position) );
	REQUIRE_FALSE(layout.has(Attrib::Normal) );
	REQUIRE( 0 == layout.getOffset(Attrib::Position) );
	REQUIRE(16 == layout.getOffset(Attrib::Color0) );
	REQUIRE(20 == layout.getOffset(Attrib::TexCoord0) );
	REQUIRE(24 == layout.getStride() );
	REQUIRE(240000 == layout.getSize(10000) );

	layout.begin().end();
	REQUIRE_FALSE(layout.has(Attrib::Color0) );
	REQUIRE(0 == layout.getStride() );

	VertexLayout empty;
	empty.begin().end();
	REQUIRE(empty.m_hash == layout.m_hash);
}

TEST_CASE("VertexLayout: Half3 padding")
{
	using namespace bgfx;

	VertexLayout layout;
	layout.begin(RendererType::OpenGL).add(Attrib::Position, 3, AttribType::Half).end();
	REQUIRE(6 == layout.getStride() );
	layout.begin(RendererType::Direct3D11).add(Attrib::Position, 3, AttribType::Half).end();
	REQUIRE(8 == layout.getStride() );
}

TEST_CASE("VertexLayout: decode")
{
	using namespace bgfx;

	struct Test
	{
		AttribType::Enum type;
		uint8_t num;
		bool normalized;
		bool asInt;
		bool expectedAsInt;
	};

	const Test tests[] =
	{
		{ AttribType::Int8,   1, false, true,  true  },
		{ AttribType::Uint8,  4, true,  false, false },
		{ AttribType::Uint10, 4, true,  true,  true  },
		{ AttribType::Int16,  2, false, false, false },
		{ AttribType::Uint16, 2, true,  true,  true  },
		{ AttribType::Half,   2, false, true,  false },
		{ AttribType::Float,  3, false, true,  false },
		{ AttribType::Int32,  1, false, true,  true  },
		{ AttribType::Uint32, 4, false, true,  true  },
	};

	for (const Test& test : tests)
	{
		CAPTURE(test.type);
		VertexLayout layout;
		layout.begin()
			.add(Attrib::TexCoord7, test.num, test.type, test.normalized, test.asInt)
			.end();

		uint8_t num;
		AttribType::Enum type;
		bool normalized, asInt;
		layout.decode(Attrib::TexCoord7, num, type, normalized, asInt);
		REQUIRE(test.num           == num);
		REQUIRE(test.type          == type);
		REQUIRE(test.normalized    == normalized);
		REQUIRE(test.expectedAsInt == asInt);
	}
}

TEST_CASE("VertexLayout: hash")
{
	using namespace bgfx;

	auto hash = [](uint8_t _before, uint8_t _after, bool _normalized)
	{
		VertexLayout layout;
		layout.begin()
			.skip(_before)
			.add(Attrib::Color0, 4, AttribType::Uint8, _normalized)
			.skip(_after)
			.end();
		return layout.m_hash;
	};

	const uint32_t base = hash(0, 4, true);
	REQUIRE(base == hash(0, 4, true) );
	REQUIRE(base != hash(4, 0, true) );
	REQUIRE(base != hash(0, 0, true) );
	REQUIRE(base != hash(0, 4, false) );
}

TEST_CASE("VertexLayout: attribute ids")
{
	using namespace bgfx;

	REQUIRE(0 == bx::strCmp("Attrib::Position", getAttribName(Attrib::Position) ) );
	REQUIRE(0 == bx::strCmp("Attrib::Color2", getAttribName(Attrib::Color2) ) );
	REQUIRE(0 == bx::strCmp("T15", getAttribNameShort(Attrib::TexCoord15) ) );
	REQUIRE(0x0018 == attribToId(Attrib::Color2) );
	for (uint32_t ii = 0; ii < Attrib::Count; ++ii)
	{
		const Attrib::Enum attr = Attrib::Enum(ii);
		REQUIRE(attr == idToAttrib(attribToId(attr) ) );
	}

	const uint16_t ids[] = { 6, 1, 5, 2, 7, 3, 4, 8, 9 };
	static_assert(BX_COUNTOF(ids) == AttribType::Count);
	for (uint32_t ii = 0; ii < AttribType::Count; ++ii)
	{
		const AttribType::Enum type = AttribType::Enum(ii);
		REQUIRE(ids[ii] == attribTypeToId(type) );
		REQUIRE(type == idToAttribType(ids[ii]) );
		REQUIRE( (AttribType::Float == type || AttribType::Half == type) == isFloat(type) );
	}

	REQUIRE(0x100 == instanceDataToId(0) );
	REQUIRE(0x10f == instanceDataToId(15) );
	REQUIRE(       0 == idToInstanceData(0x100) );
	REQUIRE(      15 == idToInstanceData(0x10f) );
	REQUIRE(UINT8_MAX == idToInstanceData(0x0ff) );
	REQUIRE(UINT8_MAX == idToInstanceData(0x110) );
}

TEST_CASE("VertexLayout: default renderer")
{
	using namespace bgfx;

	VertexLayout gl, d3d;
	initAttribTypeSizeTable(RendererType::OpenGL);
	gl.begin().add(Attrib::Position, 3, AttribType::Half).end();
	initAttribTypeSizeTable(RendererType::Direct3D11);
	d3d.begin().add(Attrib::Position, 3, AttribType::Half).end();

	REQUIRE(6 == gl.getStride() );
	REQUIRE(8 == d3d.getStride() );
}

TEST_CASE("VertexLayout: empty layout")
{
	using namespace bgfx;

	VertexLayout src, dst;
	src.begin().end();
	dst.begin().add(Attrib::Position, 3, AttribType::Float).end();

	uint8_t data[3];
	bx::StaticMemoryBlockWriter writer(data, sizeof(data) );
	REQUIRE(3 == bgfx::write(&writer, src) );

	bx::MemoryReader reader(data, sizeof(data) );
	REQUIRE(3 == bgfx::read(&reader, dst) );
	REQUIRE_FALSE(dst.has(Attrib::Position) );
	REQUIRE(0 == dst.getStride() );
	REQUIRE(src.m_hash == dst.m_hash);
}

TEST_CASE("VertexLayout: read/write")
{
	using namespace bgfx;

	VertexLayout layout;
	layout.begin()
		.add(Attrib::Position, 3, AttribType::Float)
		.add(Attrib::Color0, 4, AttribType::Uint8, true, true)
		.end();

	uint8_t data[32];
	bx::StaticMemoryBlockWriter writer(data, sizeof(data) );
	bx::Error err;
	const int32_t size = bgfx::write(&writer, layout, &err);
	REQUIRE(err.isOk() );
	REQUIRE(21 == size);

	VertexLayout result;
	SECTION("Round trip")
	{
		bx::MemoryReader reader(data, size);
		REQUIRE(size == bgfx::read(&reader, result, &err) );
		REQUIRE(err.isOk() );
		REQUIRE(layout.m_hash == result.m_hash);
		REQUIRE(16 == result.getStride() );
		REQUIRE(12 == result.getOffset(Attrib::Color0) );
	}

	SECTION("Trailing padding changes the hash")
	{
		VertexLayout padded;
		padded.begin().add(Attrib::Position, 3, AttribType::Float).skip(4).end();
		bx::StaticMemoryBlockWriter paddedWriter(data, sizeof(data) );
		const int32_t bytes = bgfx::write(&paddedWriter, padded, &err);
		REQUIRE(err.isOk() );
		bx::MemoryReader reader(data, bytes);
		REQUIRE(bytes == bgfx::read(&reader, result, &err) );
		REQUIRE(err.isOk() );
		REQUIRE(16 == result.getStride() );
		REQUIRE(padded.m_hash == result.m_hash);
	}

	SECTION("Unknown attribute or type")
	{
		// First record starts after the count and stride. Keep the second intact.
		const uint32_t offsets[] = { 5, 8 };
		for (uint32_t offset : offsets)
		{
			const uint16_t invalid = UINT16_MAX;
			uint8_t copy[sizeof(data)];
			bx::memCopy(copy, data, size);
			bx::memCopy(&copy[offset], &invalid, sizeof(invalid) );
			bx::MemoryReader reader(copy, size);
			REQUIRE(size == bgfx::read(&reader, result, &err) );
			REQUIRE(err.isOk() );
			REQUIRE_FALSE(result.has(Attrib::Position) );
			REQUIRE(result.has(Attrib::Color0) );
			REQUIRE(12 == result.getOffset(Attrib::Color0) );
			REQUIRE(16 == result.getStride() );
		}
	}

	SECTION("Truncated input")
	{
		for (int32_t ii = 0; ii < size; ++ii)
		{
			CAPTURE(ii);
			err.reset();
			bx::MemoryReader reader(data, ii);
			REQUIRE(ii == bgfx::read(&reader, result, &err) );
			REQUIRE_FALSE(err.isOk() );
		}
	}
}

namespace
{
	template<typename Ty>
	void checkPack(
		  bgfx::AttribType::Enum _type
		, bool _asInt
		, const float _input[4]
		, const Ty (&_packed)[4]
		, bool _raw = false
		)
	{
		using namespace bgfx;

		CAPTURE(_type);
		CAPTURE(_asInt);
		for (uint8_t num = 1; num <= 4; ++num)
		{
			CAPTURE(num);
			VertexLayout layout;
			layout.begin()
				.skip(4)
				.add(Attrib::TexCoord0, num, _type, true, _asInt)
				.end();

			Ty data[2*(4/sizeof(Ty) + 4) + 1] = {};
			const uint32_t offset = (layout.getStride() + 4)/sizeof(Ty);
			vertexPack(_input, true, Attrib::TexCoord0, layout, data, 1);
			REQUIRE(0 == data[offset-1]);
			REQUIRE(0 == bx::memCmp(&data[offset], _packed, num*sizeof(Ty) ) );
			REQUIRE(0 == data[offset+num]);

			float output[4] = { 9, 9, 9, 9 };
			vertexUnpack(output, Attrib::TexCoord0, layout, data, 1);
			for (uint32_t ii = 0; ii < 4; ++ii)
			{
				REQUIRE(output[ii] == Catch::Approx(ii < num ? _input[ii] : 0.0f) );
			}

			if (_raw)
			{
				const float raw[] = { 23, 17, 3, 99 };
				const Ty expected[] = { 23, 17, 3, 99 };
				vertexPack(raw, false, Attrib::TexCoord0, layout, data, 1);
				REQUIRE(0 == bx::memCmp(&data[offset], expected, num*sizeof(Ty) ) );
				REQUIRE(0 == data[offset+num]);
			}
		}
	}
} // namespace

TEST_CASE("vertexPack/Unpack")
{
	using namespace bgfx;

	const float unorm[] = { 1, 0, 1, 0 };
	const float snorm[] = { -1, 0, 1, -1 };
	const float real[]  = { -2, 0.5f, 1, 4 };

	const uint8_t u8[]  = { 255, 0, 255, 0 };
	const uint8_t s8[]  = { 1, 128, 255, 1 };
	const int16_t u16[] = { 32767, -32768, 32767, -32768 };
	const int16_t s16[] = { -32767, 0, 32767, -32767 };
	const uint16_t half[] = { 0xc000, 0x3800, 0x3c00, 0x4400 };

	checkPack(AttribType::Uint8, false, unorm, u8, true);
	checkPack(AttribType::Uint8, true,  snorm, s8);
	checkPack(AttribType::Int16, false, unorm, u16, true);
	checkPack(AttribType::Int16, true,  snorm, s16);
	checkPack(AttribType::Half,  false, real, half);
	checkPack(AttribType::Float, false, real, real);
}

TEST_CASE("vertexPack/Unpack: Uint10")
{
	using namespace bgfx;

	struct Test
	{
		bool normalized;
		bool asInt;
		float input[4];
		uint32_t packed;
		float output[3];
	};

	const Test tests[] =
	{
		{ true,  false, {  1, 0, 1, 0 }, 0x3ff003ff, {  1, 0, 1 } },
		{ true,  true,  { -1, 0, 1, 0 }, 0x3ff80001, { -1, 0, 1 } },
		{ true,  false, { 0, 1, 0, 0 }, 0x000ffc00, { 0, 1, 0 } },
		{ true,  true,  { 0, 1, -1, 0 }, 0x001ffe00, { 0, 1, -1 } },
		{ false, false, { 1025, 2, 3, 0 }, 0x00300801, { 1/1023.0f, 2/1023.0f, 3/1023.0f } },
	};

	for (const Test& test : tests)
	{
		for (uint8_t num = 1; num <= 4; ++num)
		{
			CAPTURE(num);
			VertexLayout layout;
			layout.begin().add(Attrib::Normal, num, AttribType::Uint10, true, test.asInt).end();
			uint32_t packed = UINT32_MAX;
			vertexPack(test.input, test.normalized, Attrib::Normal, layout, &packed);
			const uint32_t count = bx::min<uint32_t>(num, 3);
			const uint32_t mask = (1u << (10*count) ) - 1;
			REQUIRE( (test.packed & mask) == packed);

			float output[4] = {};
			vertexUnpack(output, Attrib::Normal, layout, &packed);
			for (uint32_t ii = 0; ii < count; ++ii)
			{
				REQUIRE(output[ii] == Catch::Approx(test.output[ii]) );
			}
		}
	}
}

TEST_CASE("vertexPack/Unpack: byte fallback")
{
	using namespace bgfx;

	// Int8 has no dedicated packer. The default path uses Uint8 conversion.
	VertexLayout layout;
	layout.begin().add(Attrib::Color0, 4, AttribType::Int8).end();
	const float input[] = { 0, 1, 42, 127 };
	uint8_t data[4] = {};
	vertexPack(input, false, Attrib::Color0, layout, data);

	float output[4];
	vertexUnpack(output, Attrib::Color0, layout, data);
	for (uint32_t ii = 0; ii < 4; ++ii)
	{
		REQUIRE(input[ii] == data[ii]);
		REQUIRE(output[ii] == Catch::Approx(input[ii]/255.0f) );
	}
}

TEST_CASE("vertexPack/Unpack: missing attribute")
{
	using namespace bgfx;

	VertexLayout layout;
	layout.begin().add(Attrib::Position, 1, AttribType::Float).end();
	float data = 42;
	float value[] = { 1, 2, 3, 4 };
	vertexPack(value, false, Attrib::Normal, layout, &data);
	REQUIRE(42 == data);
	vertexUnpack(value, Attrib::Normal, layout, &data);
	for (float component : value)
	{
		REQUIRE(0 == component);
	}
}

TEST_CASE("vertexConvert")
{
	using namespace bgfx;

	VertexLayout src;
	src.begin()
		.add(Attrib::Position, 1, AttribType::Float)
		.add(Attrib::Color0, 4, AttribType::Uint8, true)
		.end();

	struct Vertex
	{
		float x;
		uint8_t rgba[4];
	};

	const Vertex vertices[] = { { 3, { 255, 0, 0, 255 } }, { -7, { 0, 255, 0, 0 } } };

	SECTION("Same layout")
	{
		Vertex dst[2] = {};
		vertexConvert(src, dst, src, vertices, 1);
		REQUIRE(0 == bx::memCmp(vertices, dst, sizeof(Vertex) ) );
		REQUIRE(0 == dst[1].x);
		vertexConvert(src, dst, src, vertices, 2);
		REQUIRE(0 == bx::memCmp(vertices, dst, sizeof(vertices) ) );
	}

	SECTION("Copy color at a nonzero offset")
	{
		VertexLayout layout;
		layout.begin().add(Attrib::Color0, 4, AttribType::Uint8, true).end();
		uint8_t dst[2][4] = {};
		vertexConvert(layout, dst, src, vertices, 2);
		REQUIRE(0 == bx::memCmp(vertices[0].rgba, dst[0], 4) );
		REQUIRE(0 == bx::memCmp(vertices[1].rgba, dst[1], 4) );
	}

	SECTION("Missing attributes are zero-filled before padding")
	{
		VertexLayout layout;
		layout.begin()
			.add(Attrib::Position, 1, AttribType::Half)
			.add(Attrib::Normal, 1, AttribType::Int16, true)
			.skip(4)
			.end();

		// A zero-filled Int16 differs from a packed normalized 0.0f.
		uint16_t dst[] = { 1, 2, 3, 4, 5, 6, 7, 8 };
		vertexConvert(layout, dst, src, vertices, 2);
		const uint16_t expected[] = { 0x4200, 0, 3, 4, 0xc700, 0, 7, 8 };
		REQUIRE(0 == bx::memCmp(expected, dst, sizeof(dst) ) );
	}

	SECTION("Drop color")
	{
		VertexLayout layout;
		layout.begin().add(Attrib::Position, 1, AttribType::Float).end();
		float dst[2] = {};
		vertexConvert(layout, dst, src, vertices, 2);
		REQUIRE( 3 == dst[0]);
		REQUIRE(-7 == dst[1]);
	}

	SECTION("Reorder, expand color and add UV")
	{
		VertexLayout layout;
		layout.begin()
			.add(Attrib::Color0, 4, AttribType::Float)
			.add(Attrib::Position, 1, AttribType::Float)
			.add(Attrib::TexCoord0, 2, AttribType::Float)
			.end();

		float dst[2][7];
		bx::memSet(dst, 0xff, sizeof(dst) );
		vertexConvert(layout, dst, src, vertices, 2);
		const float expected[][7] = { { 1, 0, 0, 1, 3, 0, 0 }, { 0, 1, 0, 0, -7, 0, 0 } };
		REQUIRE(0 == bx::memCmp(expected, dst, sizeof(dst) ) );
	}
}

TEST_CASE("vertexConvert: multiple attributes")
{
	using namespace bgfx;

	VertexLayout src, dst;
	src.begin()
		.add(Attrib::Position, 1, AttribType::Float)
		.add(Attrib::TexCoord0, 1, AttribType::Float)
		.end();
	dst.begin()
		.add(Attrib::TexCoord0, 1, AttribType::Half)
		.add(Attrib::Position, 1, AttribType::Half)
		.end();

	const float input[] = { 1, -2, 4, 0.5f, 1, 1 };
	uint16_t output[6] = {};
	vertexConvert(dst, output, src, input, 2);
	const uint16_t expected[] = { 0xc000, 0x3c00, 0x3800, 0x4400, 0, 0 };
	REQUIRE(0 == bx::memCmp(expected, output, sizeof(expected) ) );
}
