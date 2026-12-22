# End-to-end test for failed file creation (CNH-16), run by CTest in script mode:
#
#   cmake -DCNH_EXE=... -DTEMPLATES=... -DEXTDATA=... -DWORK_DIR=... -P WriteFailureTest.cmake
#
# A file that cannot be written or rendered must be reported on stderr as
# "cnh: <file>: <reason>", never announced as created, never left behind empty,
# and must make cnh exit 1. Before CNH-16 every one of these printed "created!"
# and exited 0.

cmake_minimum_required(VERSION 3.16)

foreach(var CNH_EXE TEMPLATES EXTDATA WORK_DIR)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "${var} is not set")
  endif()
endforeach()

# A read-only directory left by an interrupted run would make the removal fail.
if(UNIX AND EXISTS "${WORK_DIR}")
  execute_process(COMMAND chmod -R u+w "${WORK_DIR}")
endif()
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")
set(empty_stdin "${WORK_DIR}/empty_stdin.txt")
file(WRITE "${empty_stdin}" "")
set(yes_stdin "${WORK_DIR}/yes_stdin.txt")
file(WRITE "${yes_stdin}" "y\n")

# Fixture templates: good.tpl renders py and js files, broken.tpl (brk) has an
# expression that is never closed, so inja cannot parse it.
set(fixture_templates "${WORK_DIR}/templates")
file(WRITE "${fixture_templates}/good.tpl"
     "!!cnh {\"suffix\":[\"py\",\"js\"]}\nFile: {{ cnh_file }}\n")
file(WRITE "${fixture_templates}/broken.tpl"
     "!!cnh {\"suffix\":\"brk\"}\nFile: {{ cnh_file \n")

# Runs cnh with the given arguments in `dir` with templates from `templates` and
# an empty stdin, or the file named by `cnh_stdin` if set. Sets cnh_rc, cnh_out and cnh_err in the caller.
function(run_cnh dir templates)
  if(NOT cnh_stdin)
    set(cnh_stdin "${empty_stdin}")
  endif()
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "CNH_TEMPLATES=${templates}" "CNH_EXTDATA=${EXTDATA}"
            "${CNH_EXE}" ${ARGN}
    WORKING_DIRECTORY "${dir}"
    INPUT_FILE "${cnh_stdin}"
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    TIMEOUT 30
  )
  set(cnh_rc "${rc}" PARENT_SCOPE)
  set(cnh_out "${out}" PARENT_SCOPE)
  set(cnh_err "${err}" PARENT_SCOPE)
endfunction()

# Fails unless the last run exited 1 and reported `file` on stderr without
# announcing it as created.
function(expect_reported_failure what file)
  set(output "stdout:\n${cnh_out}\nstderr:\n${cnh_err}")
  if(NOT cnh_rc EQUAL 1)
    message(FATAL_ERROR "${what}: expected exit code 1, got ${cnh_rc}.\n${output}")
  endif()
  string(FIND "${cnh_err}" "cnh: ${file}: " pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "${what}: stderr does not report '${file}'.\n${output}")
  endif()
  string(FIND "${cnh_out}" "${file} created!" pos)
  if(NOT pos EQUAL -1)
    message(FATAL_ERROR "${what}: '${file}' was announced as created.\n${output}")
  endif()
endfunction()

# 1. The target cannot be opened: a.py is a directory (with content, so it cannot
#    be removed either). Portable stand-in for a read-only directory. It exists,
#    so the overwrite prompt has to be answered with "y" (CNH-21).
set(dir "${WORK_DIR}/unopenable")
file(MAKE_DIRECTORY "${dir}/a.py")
file(WRITE "${dir}/a.py/keep.txt" "")
set(cnh_stdin "${yes_stdin}")
run_cnh("${dir}" "${TEMPLATES}" this a.py)
unset(cnh_stdin)
expect_reported_failure("this a.py (a.py is a directory)" a.py)

# 1b. A read-only directory, where permissions are enforced (not on Windows, not as root).
if(UNIX)
  set(dir "${WORK_DIR}/readonly")
  file(MAKE_DIRECTORY "${dir}")
  execute_process(COMMAND chmod 555 "${dir}")
  execute_process(COMMAND touch "${dir}/probe" RESULT_VARIABLE writable_rc OUTPUT_QUIET ERROR_QUIET)
  if(writable_rc EQUAL 0)
    message(STATUS "Skipping the read-only directory case: permissions are not enforced for this user")
  else()
    run_cnh("${dir}" "${TEMPLATES}" this a.py)
    expect_reported_failure("this a.py (read-only directory)" a.py)
    if(EXISTS "${dir}/a.py")
      message(FATAL_ERROR "a.py exists in the read-only directory")
    endif()
  endif()
  execute_process(COMMAND chmod 755 "${dir}")
endif()

# 2. The template does not render: no file is created and the error names the template.
set(dir "${WORK_DIR}/broken_template")
file(MAKE_DIRECTORY "${dir}")
run_cnh("${dir}" "${fixture_templates}" this bad.brk)
expect_reported_failure("this bad.brk (broken template)" bad.brk)
string(FIND "${cnh_err}" "broken.tpl" pos)
if(pos EQUAL -1)
  message(FATAL_ERROR "The render error does not name the template:\n${cnh_err}")
endif()
if(EXISTS "${dir}/bad.brk")
  message(FATAL_ERROR "bad.brk was created although its template does not render")
endif()

# 3. One bad file among good ones: the others are still created and counted.
set(dir "${WORK_DIR}/these")
file(MAKE_DIRECTORY "${dir}")
run_cnh("${dir}" "${fixture_templates}" these ok.py bad.brk ok2.js)
expect_reported_failure("these ok.py bad.brk ok2.js" bad.brk)
string(FIND "${cnh_out}" "2/3 files were created" pos)
if(pos EQUAL -1)
  message(FATAL_ERROR "Expected '2/3 files were created':\n${cnh_out}")
endif()
foreach(name ok.py ok2.js)
  if(NOT EXISTS "${dir}/${name}")
    message(FATAL_ERROR "${name} was not created:\n${cnh_out}\n${cnh_err}")
  endif()
endforeach()
if(EXISTS "${dir}/bad.brk")
  message(FATAL_ERROR "bad.brk was created although its template does not render")
endif()

message(STATUS "cnh reported every failed file on stderr and exited 1")
