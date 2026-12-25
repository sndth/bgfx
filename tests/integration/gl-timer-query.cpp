/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include <bgfx/bgfx.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include <stdio.h>
#include <string.h>

int main(int _argc, char** _argv)
{
	if (2 != _argc
	||  (0 != strcmp(_argv[1], "enabled") && 0 != strcmp(_argv[1], "disabled") ) )
	{
		fprintf(stderr, "Usage: %s <enabled|disabled>\n", _argv[0]);
		return 2;
	}

	const bool expectTimings = 0 == strcmp(_argv[1], "enabled");
	bgfx::Init init;
	init.type = bgfx::RendererType::OpenGLES;
	init.fallback = false;
	init.swapChain.width  = 0;
	init.swapChain.height = 0;
	if (!bgfx::init(init) )
	{
		fprintf(stderr, "Could not initialize headless OpenGL ES.\n");
		return 2;
	}

	// An unsupported timer would make the disabled case pass on its own.
	const PFNGLGETQUERYIVEXTPROC getQueryiv =
		(PFNGLGETQUERYIVEXTPROC)eglGetProcAddress("glGetQueryivEXT");
	GLint timestampBits = 0;
	if (NULL != getQueryiv)
	{
		getQueryiv(GL_TIMESTAMP_EXT, GL_QUERY_COUNTER_BITS_EXT, &timestampBits);
	}
	if (0 == timestampBits)
	{
		bgfx::shutdown();
		fprintf(stderr, "The test context does not support timestamp queries.\n");
		return 2;
	}

	bool haveTimings = false;
	for (uint32_t ii = 0; ii < 64 && !haveTimings; ++ii)
	{
		bgfx::frame();
		const bgfx::Stats* stats = bgfx::getStats();
		haveTimings = 0 != stats->gpuTimeBegin || 0 != stats->gpuTimeEnd;
	}
	bgfx::shutdown();

	if (expectTimings != haveTimings)
	{
		fprintf(stderr, "Expected GPU timings %s, but they were %s.\n"
			, _argv[1]
			, haveTimings ? "reported" : "absent"
			);
		return 1;
	}

	return 0;
}
