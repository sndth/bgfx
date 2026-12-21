# bgfx tests

Run the commands below from the bgfx root with bx and bimg checked out
beside it. The tests use Catch2 from bx and run without a renderer or GPU.

GENie builds neither test executable by default. Use `--with-tests` for
`bgfx-test` or `--with-property-tests` for `bgfx-properties`. The two options
can be used together.

## Linux (GCC)

```sh
../bx/tools/bin/linux/genie --with-tests --with-property-tests \
  --gcc=linux-gcc gmake
make -R -C .build/projects/gmake-linux-gcc config=release64 \
  bgfx-test bgfx-properties
.build/linux64_gcc/bin/bgfx-testRelease
.build/linux64_gcc/bin/bgfx-propertiesRelease
```

## Windows (Visual Studio 2022 developer prompt)

```bat
..\bx\tools\bin\windows\genie.exe --with-tests --with-property-tests vs2022
msbuild .build\projects\vs2022\bgfx-test.vcxproj ^
  /p:Configuration=Debug /p:Platform=x64
msbuild .build\projects\vs2022\bgfx-properties.vcxproj ^
  /p:Configuration=Debug /p:Platform=x64
.build\win64_vs2022\bin\bgfx-testDebug.exe
.build\win64_vs2022\bin\bgfx-propertiesDebug.exe
```

## macOS

On Intel, build [GENie](https://github.com/bkaradzic/GENie) next to bgfx
as shown below. On Apple Silicon use `../bx/tools/bin/darwin/genie` and
replace `osx-x64` with `osx-arm64`.

```sh
make -C ../genie
../genie/bin/darwin/genie --with-tests --with-property-tests \
  --with-macos=13.0 --gcc=osx-x64 gmake
make -C .build/projects/gmake-osx-x64 config=debug bgfx-test bgfx-properties
.build/osx-x64/bin/bgfx-testDebug
.build/osx-x64/bin/bgfx-propertiesDebug
```

## Replay a property test

Local runs start at seed 1 and use 1024 iterations. The seed increases by
one per iteration. To replay a seed printed by Catch2, pass the case filter
and the seed to the property executable:

```sh
.build/linux64_gcc/bin/bgfx-propertiesRelease "vertexPack:*" \
  --seed 23 --iterations 1
```

Seeds must stay between 1 and 4294967295. Catch2's `--rng-seed` controls
Catch2 itself. Use `--list-tests` to see case names.

## CI

[Unit tests](../.github/workflows/tests.yml) runs both suites on Linux,
Windows and macOS. Each run picks one random starting seed for all platforms.
The job summary shows the test counts and the arguments to replay that run.

Clang runs both suites with ASan and UBSan. LLVM measures unit test coverage.
Open `index.html` in the coverage artifact.

[Mutation tests](../.github/workflows/mutations.yml) runs separately on
relevant pushes to `master` and `tests/**`, or manually. Mull requires at
least 90% on the two source files in [mull.yml](mull.yml). See `mull.log`
in the mutations artifact for the surviving changes.
