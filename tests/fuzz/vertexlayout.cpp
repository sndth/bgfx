/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include <stdio.h>
#include <stdlib.h>

#include "vertexlayout.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* _data, size_t _size)
{
	using namespace bgfx;

	const uint8_t layoutFlags = 0 == _size ? 0 : _data[0];
	const RendererType::Enum renderer = 0 == (layoutFlags&1)
		? RendererType::Direct3D11
		: RendererType::OpenGL
		;
	VertexLayout src;
	src.begin(renderer);

	// Each group selects an attribute, its format flags and its leading padding.
	const size_t end = bx::min<size_t>(_size, 1 + 3*Attrib::Count);
	for (size_t ii = 1; ii+2 < end; ii += 3)
	{
		const Attrib::Enum attr = Attrib::Enum(_data[ii]%Attrib::Count);
		if (src.has(attr) )
		{
			continue;
		}

		const uint8_t flags = _data[ii+1];
		const AttribType::Enum type = AttribType::Enum( (flags>>4)%AttribType::Count);
		const uint8_t num = (flags&3)+1;
		src.skip(_data[ii+2]&15).add(attr, num, type, 0 != (flags&4), 0 != (flags&8) );
	}
	src.skip(layoutFlags>>1).end();

	uint8_t data[3 + 9*Attrib::Count];
	bx::StaticMemoryBlockWriter writer(data, sizeof(data) );
	bx::Error err;
	const int32_t size = bgfx::write(&writer, src, &err);
	if (!err.isOk() )
	{
		fprintf(stderr, "Could not write generated VertexLayout.\n");
		abort();
	}

	VertexLayout dst;
	bx::MemoryReader reader(data, size);
	const int32_t readSize = bgfx::read(&reader, dst, &err);
	if (!err.isOk()
	||  size != readSize
	||  src.getStride() != dst.getStride()
	||  src.m_hash != dst.m_hash
	||  0 != bx::memCmp(src.m_attributes, dst.m_attributes, sizeof(src.m_attributes) )
	||  0 != bx::memCmp(src.m_offset, dst.m_offset, sizeof(src.m_offset) ) )
	{
		fprintf(stderr, "VertexLayout round trip did not preserve the layout.\n");
		abort();
	}

	return 0;
}
