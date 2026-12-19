# Cases of the end-to-end golden tests (CNH-28). Included by tests/CMakeLists.txt,
# which registers one CTest test CliGolden.<case> per entry, and by
# CliGoldenTest.cmake, which holds what each case runs and checks.
#
# Expected output lives in tests/e2e/golden/<case>/. After an intentional change
# to cnh's output, re-record it with:
#
#   cmake --build build --target update-golden
#
# and review the diff of tests/e2e/golden/ before committing it.

set(CNH_GOLDEN_CASES
  this_py
  this_desc_cr
  this_crs
  these_three
  bunchof_go
  bunchof_upper_ext
  unknown_ext_closed_stdin
  existing_file_closed_stdin
  parent_templates_ignored
  missing_templates
  invalid_numfiles
  invalid_file_name
)

# Cases that fail until a pending fix lands. They are registered with WILL_FAIL,
# so CTest reports an error as soon as one starts passing: then remove it from
# this list and record its golden files with the update-golden target.
set(CNH_GOLDEN_EXPECTED_FAILURES
  # CNH-21 (H5): at end of input the overwrite prompt still means "yes", so
  # an existing file is replaced instead of being skipped.
  existing_file_closed_stdin
)
