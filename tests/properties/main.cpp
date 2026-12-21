/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
 */

#include <charconv>
#include <cstdio>
#include <string>

#include "properties.h"

uint32_t g_seed;
uint32_t g_iterations;

static bool parsePositive(const std::string& _str, uint32_t& _value)
{
	const char* end = _str.data() + _str.size();
	const auto result = std::from_chars(_str.data(), end, _value);
	return std::errc() == result.ec && end == result.ptr && 0 != _value;
}

int main(int _argc, char** _argv)
{
	using Catch::Clara::Opt;

	Catch::Session session;
	std::string seed = "1";
	std::string iterations = "1024";
	session.cli(session.cli()
		| Opt(seed, "n")["--seed"]("First property seed (default 1)")
		| Opt(iterations, "n")["--iterations"]("Inputs per property (default 1024)")
		);

	const int result = session.applyCommandLine(_argc, _argv);
	if (0 != result)
	{
		return result;
	}

	if (!parsePositive(seed, g_seed)
	||  !parsePositive(iterations, g_iterations)
	||  g_iterations-1 > UINT32_MAX-g_seed)
	{
		std::fprintf(stderr, "Expected a positive iteration count and seeds in [1, 4294967295].\n");
		return 1;
	}

	return session.run();
}
