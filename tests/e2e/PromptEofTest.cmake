# End-to-end test for prompts at end of input (CNH-13), run by CTest in script mode:
#
#   cmake -DCNH_EXE=... -DTEMPLATES=... -DEXTDATA=... -DWORK_DIR=... -P PromptEofTest.cmake
#
# Runs cnh on files with an unknown extension with an empty stdin, as in an IDE
# task or a CI step. Every command must finish, exit 0 and write the files
# without a comment header. Before CNH-13 the header prompt looped forever; since
# CNH-30 nothing is asked at all when stdin is not a terminal.

cmake_minimum_required(VERSION 3.16)

foreach(var CNH_EXE TEMPLATES EXTDATA WORK_DIR)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "${var} is not set")
  endif()
endforeach()

file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")
set(empty_stdin "${WORK_DIR}/empty_stdin.txt")
file(WRITE "${empty_stdin}" "")

# Runs cnh with the given arguments in WORK_DIR with an empty stdin and fails
# the test unless it exits 0 within the timeout.
function(run_cnh_at_eof)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "CNH_TEMPLATES=${TEMPLATES}" "CNH_EXTDATA=${EXTDATA}"
            "${CNH_EXE}" ${ARGN}
    WORKING_DIRECTORY "${WORK_DIR}"
    INPUT_FILE "${empty_stdin}"
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    TIMEOUT 20
  )
  string(SUBSTRING "${out}" 0 2000 out_head)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "cnh ${ARGN} with an empty stdin did not exit 0 (${rc}).\n"
                        "stdout (first 2000 chars):\n${out_head}\nstderr:\n${err}")
  endif()
  if("${out}${err}" MATCHES "Do you want|Input cannot be empty")
    message(FATAL_ERROR "cnh ${ARGN} prompted although stdin is not a terminal:\n${out_head}\n${err}")
  endif()
endfunction()

# Fails unless WORK_DIR/<name> exists and was written without a comment header.
function(expect_headerless name)
  if(NOT EXISTS "${WORK_DIR}/${name}")
    message(FATAL_ERROR "${name} was not created")
  endif()
  file(READ "${WORK_DIR}/${name}" content)
  if(content MATCHES "File: " OR content MATCHES "Author: ")
    message(FATAL_ERROR "${name} has a comment header:\n${content}")
  endif()
  if(NOT content MATCHES "Start your coding!")
    message(FATAL_ERROR "${name} was not rendered from the unknown-extension template:\n${content}")
  endif()
endfunction()

run_cnh_at_eof(this notes.xyz)
expect_headerless(notes.xyz)

run_cnh_at_eof(these a.xyz b.xyz)
expect_headerless(a.xyz)
expect_headerless(b.xyz)

run_cnh_at_eof(bunchof 2 --ext=.xyz)
expect_headerless(File1.xyz)
expect_headerless(File2.xyz)

message(STATUS "cnh asked nothing and wrote the files without a header")
