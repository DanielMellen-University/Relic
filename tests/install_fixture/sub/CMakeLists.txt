# A subdirectory of the outside project: find_package again here must be
# harmless, and relic_add_program must work from this scope too.
find_package(Relic 1.0 CONFIG REQUIRED)
relic_add_program(fixture_sub sub.relic INSTALL)
add_test(NAME fixture_sub COMMAND fixture_sub)
set_tests_properties(fixture_sub PROPERTIES
  PASS_REGULAR_EXPRESSION "^hello from a subdirectory\n$")
