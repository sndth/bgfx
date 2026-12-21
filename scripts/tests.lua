--
-- Copyright 2011-2026 Branimir Karadzic. All rights reserved.
-- License: https://github.com/bkaradzic/bgfx/blob/master/LICENSE
--

local function testProject(_name, _pattern)
	project (_name)
	uuid (os.uuid(_name))
	kind "ConsoleApp"

	removeflags { "NoExceptions" }

	includedirs {
		path.join(BX_DIR, "3rdparty"),
		path.join(BGFX_DIR, "include"),
		path.join(BGFX_DIR, "src"),
	}

	files {
		path.join(BGFX_DIR, "src/topology.cpp"),
		path.join(BGFX_DIR, "src/vertexlayout.cpp"),
		path.join(BX_DIR, "3rdparty/catch/catch_amalgamated.cpp"),
		path.join(BGFX_DIR, _pattern),
		path.join(BGFX_DIR, "tests/*.h"),
	}

	using_bx()

	configuration { "vs* or mingw*" }
		links { "psapi" }

	configuration { "linux-*" }
		links { "pthread" }

	configuration { "osx*" }
		links { "Cocoa.framework" }

	configuration {}
end

if _OPTIONS["with-tests"] then
	testProject("bgfx-test", "tests/*-test.cpp")
end

if _OPTIONS["with-property-tests"] then
	testProject("bgfx-properties", "tests/properties/*.cpp")
	defines { "CATCH_AMALGAMATED_CUSTOM_MAIN" }
	files { path.join(BGFX_DIR, "tests/properties/*.h") }
end
