# Installed-package fixture

A small CMake project that uses an installed Relic instead of the Relic
source tree. It builds ten programs with `relic_add_program`:

- `fixture_hello` uses `std/strings`.
- `fixture_stats` uses `std/lists`.
- `fixture_greet` uses the shared module `lib/greeting`.
- `fixture_report` reads arguments, also uses `lib/greeting`, and
  installs into `tools/`.
- `fixture_json` uses `std/json` and `std/csv`.
- `fixture_nested` is an entry point in `src/` importing `../lib/greeting`.
- `fixture_generated` is built from a source generated in the build folder.
- `fixture_tool` installs as its own `fixture-tools` component.
- `fixture_graphics` asks for `GRAPHICS` and links the stub runtime,
  since the installed package carries no SDL2 runtime.
- `fixture_sub` lives in `sub/`, which calls `find_package` again.

The `cmake_install_fixture` test runs `check.cmake`, which installs Relic,
copies this folder to a scratch folder, and builds, runs, installs and
rebuilds the programs there: whole and component installs, a `DESTDIR`
staged install off Windows, shared-module and entry-point edits, a no-op
build, a deleted generated C file, a relocated Relic prefix reached by
prefix path and by `Relic_DIR`, a clean rebuild, and the failure cases of
configuring without the package or asking for version 2. To try it by
hand from the Relic root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix /tmp/relic-prefix
cp -r tests/install_fixture /tmp/fixture
cmake -S /tmp/fixture -B /tmp/fixture-build -DCMAKE_PREFIX_PATH=/tmp/relic-prefix
cmake --build /tmp/fixture-build
ctest --test-dir /tmp/fixture-build --output-on-failure
cmake --install /tmp/fixture-build --prefix /tmp/fixture-install
/tmp/fixture-install/bin/fixture_hello
```
