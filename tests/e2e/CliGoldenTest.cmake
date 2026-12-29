# End-to-end golden test of the cnh command line (CNH-28), run by CTest in script mode:
#
#   cmake -DCASE=<case> -DCNH_EXE=... -DTEMPLATES=... -DEXTDATA=... -DGOLDEN_DIR=...
#         -DWORK_DIR=... -DBINDIR=... -DDATADIR_FROM_BINDIR=... -DINSTALL_DATADIR=...
#         -P CliGoldenTest.cmake
#
# Runs the built cnh once in a fresh directory, WORK_DIR/<case>/run, with an
# empty stdin (as in an IDE task or a CI step) unless the case gives one, a fixed author (-a), the
# templates of the source tree (CNH_TEMPLATES) and CNH_COPYRIGHT unset. Then:
#
#   1. checks the exit code, and stderr or stdout where a case gives a pattern;
#   2. checks that every file in the run directory ends with exactly one newline;
#   3. compares against GOLDEN_DIR/<case>/:
#        files/<path>  every file in the run directory, and no other file
#        stdout.txt    standard output (absent: it must be empty)
#        stderr.txt    standard error (absent: it must be empty), unless the
#                      case checks stderr with a pattern instead
#
# Before comparing, output is normalised: CRLF becomes LF (cnh writes text-mode
# files, so CRLF on Windows), the creation date becomes <DATE> and the year of a
# copyright line becomes <YEAR>. Golden files are written with LF endings on
# every OS, checked out with LF (.gitattributes) and must not contain CR.
#
# With the environment variable CNH_UPDATE_GOLDEN set to 1, the golden files of
# the case are rewritten from this run instead, provided checks 1 and 2 pass.
# The update-golden build target does this for every case.

cmake_minimum_required(VERSION 3.16)

foreach(var CASE CNH_EXE TEMPLATES EXTDATA GOLDEN_DIR WORK_DIR BINDIR DATADIR_FROM_BINDIR INSTALL_DATADIR)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "${var} is not set")
  endif()
endforeach()

include("${CMAKE_CURRENT_LIST_DIR}/CliGoldenCases.cmake")
if(NOT CASE IN_LIST CNH_GOLDEN_CASES)
  message(FATAL_ERROR "Unknown case '${CASE}': it is not listed in CliGoldenCases.cmake")
endif()

set(update_golden OFF)
if("$ENV{CNH_UPDATE_GOLDEN}")
  set(update_golden ON)
endif()

# Seconds a single cnh run may take: a hang (e.g. a prompt looping at end of
# input) fails the case instead of blocking the CI job.
set(cnh_timeout 10)
set(author "Jane Doe")

set(case_dir "${WORK_DIR}/${CASE}")
set(golden "${GOLDEN_DIR}/${CASE}")
file(REMOVE_RECURSE "${case_dir}")

get_filename_component(exe_name "${CNH_EXE}" NAME)

# Makes a copy of cnh in <root>/<bindir>/ and sets `cnh` to it. No data directory
# is beside the copy unless the case adds one, so what lies around the build
# directory cannot affect the template lookup.
macro(use_bare_cnh_copy root)
  file(MAKE_DIRECTORY "${root}/${BINDIR}")
  file(COPY "${CNH_EXE}" DESTINATION "${root}/${BINDIR}")
  set(cnh "${root}/${BINDIR}/${exe_name}")
endmacro()

# ---------------------------------------------------------------------------
# Case definitions. Defaults: run in case_dir/run with the source templates,
# expect exit code 0, compare stdout and stderr with the golden files.
# ---------------------------------------------------------------------------
set(run_dir "${case_dir}/run")
set(cnh "${CNH_EXE}")
set(templates_dir "${TEMPLATES}") # CNH_TEMPLATES; empty: unset
set(cnh_args "")
set(expect_exit 0)
set(stderr_regex "")     # if set, stderr is matched against it instead of golden
set(stdout_regex "")     # if set, stdout must also match it
set(original_content "") # if set, original_file is created with it and must keep it
set(original_file a.py)
set(expect_replaced OFF) # ON: the original content must be gone instead
set(stdin_content "")

if(CASE STREQUAL "this_py")
  set(cnh_args this a.py -a "${author}")

elseif(CASE STREQUAL "this_desc_cr")
  # --cr with CNH_COPYRIGHT unset: the author is the copyright holder.
  set(cnh_args this a.py -a "${author}" -d "Prints a greeting" --cr)

elseif(CASE STREQUAL "this_crs")
  # A holder ending with a dot must not give a doubled period.
  set(cnh_args this a.py -a "${author}" "--crs=Acme Inc.")

elseif(CASE STREQUAL "this_hplusplus")
  # "+" is accepted in the extension (CNH-26): h++.tpl is used.
  set(cnh_args this x.h++ -a "${author}")

elseif(CASE STREQUAL "these_three")
  set(cnh_args these a.py b.js c.cpp -a "${author}")
  set(stdout_regex "Output: 3/3 files were created")

elseif(CASE STREQUAL "bunchof_go")
  set(cnh_args bunchof 3 --ext=.go -a "${author}")

elseif(CASE STREQUAL "bunchof_upper_ext")
  # --ext is lower-cased (CNH-19): File1.py, from the Python template.
  set(cnh_args bunchof 1 --ext=.PY -a "${author}")

elseif(CASE STREQUAL "unknown_ext_closed_stdin")
  # stdin is not a terminal, so nothing is asked (CNH-30): the file has no header.
  set(cnh_args this notes.xyz -a "${author}")

elseif(CASE STREQUAL "existing_file_closed_stdin")
  # stdin is not a terminal, so nothing is asked (CNH-30): a.py is kept.
  set(cnh_args this a.py -a "${author}")
  set(original_content "old\n")

elseif(CASE STREQUAL "existing_file_piped_yes")
  # echo y | cnh this a.py: a pipe is not a terminal either, the answer is not read.
  set(cnh_args this a.py -a "${author}")
  set(original_content "old\n")
  set(stdin_content "y\n")

elseif(CASE STREQUAL "existing_file_no_prompt")
  set(cnh_args this a.py -a "${author}" --no-prompt)
  set(original_content "old\n")

elseif(CASE STREQUAL "existing_file_force")
  set(cnh_args this a.py -a "${author}" --force)
  set(original_content "old\n")
  set(expect_replaced ON)

elseif(CASE STREQUAL "bunchof_existing_file")
  set(cnh_args bunchof 2 --ext=.py -a "${author}")
  set(original_content "old\n")
  set(original_file File1.py)

elseif(CASE STREQUAL "parent_templates_ignored")
  # cnh runs in myproject/app/ next to templates that claim the py suffix, where
  # cnh looked before CNH-24 (H2). CNH_TEMPLATES is unset, so the templates must
  # come from the data directory beside the executable: a copy of cnh with the
  # source templates installed beside it. a.py must match this_py.
  # TemplateLookup.InstalledTemplatesNotCurrentDirectory checks a real install.
  use_bare_cnh_copy("${case_dir}/prefix")
  file(COPY "${TEMPLATES}/"
       DESTINATION "${case_dir}/prefix/${BINDIR}/${DATADIR_FROM_BINDIR}/cnh_templates")
  set(run_dir "${case_dir}/myproject/app")
  set(evil "!!cnh {\"suffix\":\"py\"}\nEVIL_TEMPLATE_WAS_USED\n")
  foreach(evil_dir templates share/cnh/cnh_templates)
    file(WRITE "${case_dir}/myproject/${evil_dir}/evil.tpl" "${evil}")
  endforeach()
  set(templates_dir "")
  set(cnh_args this a.py -a "${author}")

elseif(CASE STREQUAL "missing_templates")
  # The template directory does not exist anywhere: exit 1, message on stderr,
  # nothing written. Run a copy of cnh with no data directory beside it.
  if(IS_DIRECTORY "${INSTALL_DATADIR}/cnh_templates")
    message(STATUS "CNH_TEST_SKIPPED: cnh is installed in ${INSTALL_DATADIR}, so a template directory always exists")
    return()
  endif()
  use_bare_cnh_copy("${case_dir}/bare")
  set(templates_dir "${case_dir}/no_such_dir")
  set(cnh_args this a.py -a "${author}")
  set(expect_exit 1)
  set(stderr_regex "^cnh: cannot find the template directory\\. Looked in:")

elseif(CASE STREQUAL "missing_argument")
  # docopt rejects the command line: the reason and the usage text go to stderr.
  set(cnh_args this)
  set(expect_exit 2)
  set(stderr_regex "^cnh: [^\n]+\nCode Now Here.*Usage:")

elseif(CASE STREQUAL "invalid_numfiles")
  set(cnh_args bunchof abc -a "${author}")
  set(expect_exit 2)

elseif(CASE STREQUAL "numfiles_above_limit")
  # The limit of bunchof (CNH-39): nothing is created.
  set(cnh_args bunchof 1001 --ext=.py -a "${author}")
  set(expect_exit 2)

elseif(CASE STREQUAL "invalid_file_name")
  set(cnh_args this "bad name" -a "${author}")
  set(expect_exit 2)

else()
  message(FATAL_ERROR "Case '${CASE}' is listed in CliGoldenCases.cmake but not defined here")
endif()

set(stdin_file "${case_dir}/stdin.txt")
file(WRITE "${stdin_file}" "${stdin_content}")
file(MAKE_DIRECTORY "${run_dir}")
if(NOT original_content STREQUAL "")
  file(WRITE "${run_dir}/${original_file}" "${original_content}")
endif()

# ---------------------------------------------------------------------------
# Run cnh.
# ---------------------------------------------------------------------------
# The environment is set in this script's own process, which cnh inherits, rather
# than with `cmake -E env`: on timeout execute_process kills only the process it
# started, and a cnh left running behind a wrapper would keep stdout open and
# hold the test until CTest's own timeout.
unset(ENV{CNH_COPYRIGHT})
unset(ENV{CNH_TEMPLATES})
if(NOT templates_dir STREQUAL "")
  set(ENV{CNH_TEMPLATES} "${templates_dir}")
endif()
set(ENV{CNH_EXTDATA} "${EXTDATA}")

execute_process(
  COMMAND "${cnh}" ${cnh_args}
  WORKING_DIRECTORY "${run_dir}"
  INPUT_FILE "${stdin_file}"
  RESULT_VARIABLE rc
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err
  TIMEOUT ${cnh_timeout}
)

# Every problem found is collected here and reported together at the end.
# Takes a single argument, so text containing semicolons stays whole.
set(failures "")
function(add_failure)
  set(failures "${failures}\n  - ${ARGV0}" PARENT_SCOPE)
endfunction()

# CRLF to LF, and the parts of the output that change from run to run.
function(normalize var)
  set(text "${${var}}")
  string(REPLACE "\r\n" "\n" text "${text}")
  # "%a %b %d %H:%M:%S %Y", as written by cnh::FileCreator.
  string(REGEX REPLACE
         "[A-Z][a-z][a-z] [A-Z][a-z][a-z] [0-9][0-9] [0-9][0-9]:[0-9][0-9]:[0-9][0-9] [0-9][0-9][0-9][0-9]"
         "<DATE>" text "${text}")
  string(REGEX REPLACE "Copyright \\(C\\) [0-9][0-9][0-9][0-9] " "Copyright (C) <YEAR> " text "${text}")
  set(${var} "${text}" PARENT_SCOPE)
endfunction()

# A cnh stuck in a prompt loop prints hundreds of MB before the timeout stops it;
# processing that would take longer than CTest allows. Real output is tiny.
foreach(stream out err)
  string(LENGTH "${${stream}}" length)
  if(length GREATER 65536)
    string(SUBSTRING "${${stream}}" 0 65536 ${stream})
    string(APPEND ${stream} "\n[... truncated, ${length} characters in all]\n")
    add_failure("cnh wrote ${length} characters to std${stream}")
  endif()
endforeach()

normalize(out)
normalize(err)

# file(WRITE) and file(READ) use text mode on Windows: WRITE turns "\n" into
# CRLF and READ turns CRLF back into "\n". Golden files are written with
# file(CONFIGURE ... NEWLINE_STYLE UNIX) instead, so they get LF on every OS.
# @ONLY substitutes only @VAR@: escaping every "@" as @AT@ keeps the text as is.
function(write_lf path content)
  if(CMAKE_VERSION VERSION_LESS 3.18)
    file(WRITE "${path}" "${content}")   # no file(CONFIGURE): CRLF on Windows
    return()
  endif()
  if(content MATCHES "#cmakedefine")
    message(FATAL_ERROR "${path}: content with #cmakedefine cannot be written with file(CONFIGURE)")
  endif()
  set(AT "@")
  string(REPLACE "@" "@AT@" escaped "${content}")
  file(CONFIGURE OUTPUT "${path}" CONTENT "${escaped}" @ONLY NEWLINE_STYLE UNIX)
endfunction()

# True if the file contains a CR byte. Read as hex: a text-mode READ would hide it.
function(file_has_cr path result)
  file(READ "${path}" hex HEX)
  if(hex MATCHES "^(..)*0d")
    set(${result} TRUE PARENT_SCOPE)
  else()
    set(${result} FALSE PARENT_SCOPE)
  endif()
endfunction()

# ---------------------------------------------------------------------------
# 1. Exit code and patterns.
# ---------------------------------------------------------------------------
if(rc MATCHES "timeout")
  add_failure("cnh did not finish within ${cnh_timeout} s (${rc})")
elseif(NOT rc STREQUAL "${expect_exit}")
  add_failure("expected exit code ${expect_exit}, got ${rc}")
endif()
if(NOT stderr_regex STREQUAL "" AND NOT err MATCHES "${stderr_regex}")
  add_failure("stderr does not match '${stderr_regex}'")
endif()
if(NOT stdout_regex STREQUAL "" AND NOT out MATCHES "${stdout_regex}")
  add_failure("stdout does not match '${stdout_regex}'")
endif()
if(NOT original_content STREQUAL "")
  set(kept "")
  if(EXISTS "${run_dir}/${original_file}")
    file(READ "${run_dir}/${original_file}" kept)
  endif()
  if(expect_replaced)
    if(kept STREQUAL original_content)
      add_failure("the existing ${original_file} was not replaced")
    endif()
  elseif(NOT kept STREQUAL original_content)
    add_failure("the existing ${original_file} was changed; it now contains:\n${kept}")
  endif()
endif()

# ---------------------------------------------------------------------------
# 2. Collect the actual output as golden entries (path relative to the case's
#    golden directory -> normalised content), checking the end of every file.
# ---------------------------------------------------------------------------
# `entries` lists the paths; the content of each is in the variable entry_<path>.
set(entries "")
if(NOT out STREQUAL "")
  list(APPEND entries stdout.txt)
  set(entry_stdout.txt "${out}")
endif()
if(stderr_regex STREQUAL "" AND NOT err STREQUAL "")
  list(APPEND entries stderr.txt)
  set(entry_stderr.txt "${err}")
endif()

file(GLOB_RECURSE produced RELATIVE "${run_dir}" LIST_DIRECTORIES false "${run_dir}/*")
list(SORT produced)
foreach(path IN LISTS produced)
  file(READ "${run_dir}/${path}" content)
  normalize(content)
  if(NOT content MATCHES "\n$" OR content MATCHES "\n\n$")
    add_failure("${path} does not end with exactly one newline (CNH-23)")
  endif()
  list(APPEND entries "files/${path}")
  set("entry_files/${path}" "${content}")
endforeach()

set(output_summary "exit code: ${rc}\nstdout:\n${out}\nstderr:\n${err}")

# ---------------------------------------------------------------------------
# 3. Update or compare the golden files.
# ---------------------------------------------------------------------------
if(update_golden)
  if(NOT failures STREQUAL "")
    message(FATAL_ERROR "CliGolden.${CASE}: golden files not updated, the run failed its checks:"
                        "${failures}\n\n${output_summary}")
  endif()
  file(REMOVE_RECURSE "${golden}")
  file(MAKE_DIRECTORY "${golden}")
  foreach(path IN LISTS entries)
    write_lf("${golden}/${path}" "${entry_${path}}")
  endforeach()
  message(STATUS "CliGolden.${CASE}: golden files updated in ${golden}")
  return()
endif()

# A case that produces nothing to compare (no files, empty stdout, stderr checked
# by a pattern) has an empty golden directory, which git does not keep: a missing
# directory means "nothing expected", and any output then has no golden file.
set(expected "")
if(IS_DIRECTORY "${golden}")
  file(GLOB_RECURSE expected RELATIVE "${golden}" LIST_DIRECTORIES false "${golden}/*")
endif()
# Golden entries that this run did not produce.
foreach(path IN LISTS expected)
  if(NOT path IN_LIST entries)
    add_failure("${path} is in the golden files but was not produced")
  endif()
endforeach()

# Write the normalised output beside the run so a mismatch can be diffed.
set(actual_dir "${case_dir}/actual")
foreach(path IN LISTS entries)
  set(actual_file "${actual_dir}/${path}")
  write_lf("${actual_file}" "${entry_${path}}")
  if(NOT EXISTS "${golden}/${path}")
    add_failure("${path} was produced but has no golden file; record it with: cmake --build <build dir> --target update-golden")
    continue()
  endif()
  file(READ "${golden}/${path}" golden_content)
  file_has_cr("${golden}/${path}" golden_has_cr)
  if(golden_has_cr)
    add_failure("${golden}/${path} contains CR characters; golden files must use LF (see .gitattributes)")
  elseif(NOT golden_content STREQUAL entry_${path})
    add_failure("${path} differs from the golden file:\n      expected: ${golden}/${path}\n      actual:   ${actual_file}\n--- actual ---\n${entry_${path}}--------------")
  endif()
endforeach()

if(NOT failures STREQUAL "")
  message(FATAL_ERROR "CliGolden.${CASE} (cnh ${cnh_args}):${failures}\n\n${output_summary}")
endif()
message(STATUS "CliGolden.${CASE}: output matches the golden files")
