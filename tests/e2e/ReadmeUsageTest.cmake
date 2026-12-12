# Checks that README.md shows the usage text exactly as cnh prints it (CNH-37),
# run by CTest in script mode:
#
#   cmake -DCNH_EXE=... -DREADME=... -P ReadmeUsageTest.cmake
#
# The README must contain a ```text block that holds the output of `cnh --help`
# and nothing else. Line endings and the final newlines are not compared.

cmake_minimum_required(VERSION 3.16)

foreach(var CNH_EXE README)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "${var} is not set")
  endif()
endforeach()

execute_process(
  COMMAND "${CNH_EXE}" --help
  RESULT_VARIABLE rc
  OUTPUT_VARIABLE help
  ERROR_VARIABLE err
  TIMEOUT 10
)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "cnh --help failed (${rc}):\n${err}")
endif()
string(REPLACE "\r\n" "\n" help "${help}")
string(REGEX REPLACE "\n+$" "" help "${help}")
if(help STREQUAL "")
  message(FATAL_ERROR "cnh --help printed nothing")
endif()

file(READ "${README}" readme)
string(REPLACE "\r\n" "\n" readme "${readme}")

string(FIND "${readme}" "\n```text\n${help}\n```\n" pos)
if(pos EQUAL -1)
  message(FATAL_ERROR
    "The Usage section of ${README} differs from the output of cnh --help. "
    "Copy the output of ${CNH_EXE} --help into its ```text block.")
endif()
