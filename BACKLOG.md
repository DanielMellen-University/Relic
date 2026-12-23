# Relic backlog

Relic 1.0.53 has a C-only bootstrap and an optional reference host. These items build on the recent standard-library batches, diagnostics work, and standalone tablecheck example. Items are ranked from highest priority.

1. **Validated tablecheck exports (done, #65)**. Done when tablecheck can validate a whole file and export selected, filtered, sorted, and paginated rows as CSV, TSV, or JSON.
2. **Standalone JSON inspector (done, #66)**. Done when a C-only build produces a CLI that validates JSON, inspects nested values and their kinds, and writes compact or pretty JSON.
3. **CMake consumer integration (done, #67)**. Done when an external CMake project can declare several Relic executables, install them, and verify portable rebuild and target behavior with a standalone fixture.
4. **Source diagnostics reports (done, #68)**. Done when a standalone tool checks a source tree and reports ordered diagnostics in human-readable and machine-readable formats for editors and CI.
5. **Editor text coordinates (done, #73)**. Done when std/text can convert between code-point offsets and line/column positions and read or splice line ranges with explicit newline rules.
6. **Calendar scheduling (done, #75)**. Done when std/time can count, move by, and align to weekdays and calendar intervals across month, year, and leap-day boundaries.
8. **VFS snapshots (done, #78)**. Done when std/vfs can export and restore portable snapshots with empty directories, file contents, and deterministic ordering.
9. **Seeded simulation distributions (done, #77)**. Done when std/random can reproduce normal and exponential draws from its seeded generator, validate distribution parameters, and run fixed-seed examples.
10. **Embedded interpreter cancellation (done, #80)**. Done when a host application can cancel a running script through the existing interpreter hooks and distinguish cancellation from an input pause or runtime error.

## Next phase

12. **External CMake build and install fixture (done, #79)**. Done when a clean outside project, separate from the Relic source tree, finds an installed Relic with `find_package(Relic CONFIG)`, then builds, installs and rebuilds several Relic executables on Linux and Windows in CI. The M0N0LITH-2 Relic pin stays untouched.

## Uplink prerequisite: UDP sockets

Uplink, the rollback netcode demo in M0N0LITH-2, needs UDP sockets in Relic's standard library. This is item 1 of the Uplink plan. M0N0LITH-2 pins Relic as a submodule, so the pin moves to a Relic version with UDP before Uplink networking starts.

11. **UDP sockets in std (done, #76).** Send and receive UDP datagrams from Relic. Done when two Relic programs exchange a datagram on localhost. Also check early whether Relic can do non-blocking receives and fine-grained timing, which rollback needs, and note the answer in the PR.
