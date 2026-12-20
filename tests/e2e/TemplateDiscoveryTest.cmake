# End-to-end test of bad templates (CNH-17), run by CTest in script mode:
#
#   cmake -DCNH_EXE=... -DWORK_DIR=... -P TemplateDiscoveryTest.cmake
#
# A template with an unusable header must not stop cnh from using the others:
# the file is created, cnh exits 0, and stderr has one warning per bad template,
# however many files are created. Before CNH-17 cnh aborted or ignored it silently.

cmake_minimum_required(VERSION 3.16)

foreach(var CNH_EXE WORK_DIR)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "${var} is not set")
  endif()
endforeach()

file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")
set(empty_stdin "${WORK_DIR}/empty_stdin.txt")
file(WRITE "${empty_stdin}" "")

# Runs cnh with one valid py.tpl and a bad.tpl whose first line is `header`, and
# checks the exit code, the files created and the single warning on stderr.
function(check name header files)
  set(templates "${WORK_DIR}/${name}/templates")
  set(dir "${WORK_DIR}/${name}/work")
  file(MAKE_DIRECTORY "${dir}")
  file(WRITE "${templates}/py.tpl" "!!cnh {\"suffix\":\"py\"}\nFile: {{ cnh_file }}\n")
  file(WRITE "${templates}/bad.tpl" "${header}\nbody\n")

  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "CNH_TEMPLATES=${templates}" "${CNH_EXE}" ${ARGN}
    WORKING_DIRECTORY "${dir}"
    INPUT_FILE "${empty_stdin}"
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    TIMEOUT 30
  )
  set(output "stdout:\n${out}\nstderr:\n${err}")
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "${name}: expected exit code 0, got ${rc}.\n${output}")
  endif()
  foreach(file IN LISTS files)
    if(NOT EXISTS "${dir}/${file}")
      message(FATAL_ERROR "${name}: ${file} was not created.\n${output}")
    endif()
  endforeach()
  if(NOT err MATCHES "^cnh: warning: [^\n]*bad\\.tpl[^\n]*\n$")
    message(FATAL_ERROR "${name}: expected exactly one warning line naming bad.tpl.\n${output}")
  endif()
endfunction()

check(invalid_json "!!cnh {broken" "a.py" this a.py)
check(marker_only "!!cnh" "a.py" this a.py)
check(no_suffix "!!cnh {\"name\":\"py\"}" "a.py" this a.py)
check(these "!!cnh {broken" "a.py;b.py;c.py" these a.py b.py c.py)
check(bunchof "!!cnh {broken" "File1.py;File2.py" bunchof 2 --ext .py)

message(STATUS "cnh ignored the bad templates with one warning each")
