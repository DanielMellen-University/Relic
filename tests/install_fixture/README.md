# Installed-package fixture

A small CMake project that uses an installed Relic instead of the Relic
source tree. It builds four programs with `relic_add_program`:

- `fixture_hello` uses `std/strings`.
- `fixture_stats` uses `std/lists`.
- `fixture_greet` uses the shared module `lib/greeting`.
- `fixture_report` reads arguments and also uses `lib/greeting`.

The `cmake_install_fixture` test runs `check.cmake`, which installs Relic,
copies this folder to a scratch folder, and builds, runs, installs and
rebuilds the programs there. To try it by hand from the Relic root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix /tmp/relic-prefix
cp -r tests/install_fixture /tmp/fixture
cmake -S /tmp/fixture -B /tmp/fixture-build -DCMAKE_PREFIX_PATH=/tmp/relic-prefix
cmake --build /tmp/fixture-build
ctest --test-dir /tmp/fixture-build --output-on-failure
```
