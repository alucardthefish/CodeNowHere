# End-to-end tests for the template lookup (CNH-24), run by CTest in script mode:
#
#   cmake -DMODE=<installed|missing> -DBUILD_DIR=... -DCONFIG=... -DCNH_EXE=...
#         -DBINDIR=... -DINSTALL_DATADIR=... -DWORK_DIR=... -P TemplateLookupTest.cmake
#
# MODE=installed  Installs the build to a scratch prefix and runs <prefix>/bin/cnh
#                 from myproject/app/, next to a hostile myproject/templates/evil.tpl,
#                 with CNH_TEMPLATES unset. a.py must come from the installed template.
#                 Then runs it with CNH_TEMPLATES pointing nowhere: the installed
#                 templates are used, with one warning on stderr (CNH-17).
# MODE=missing    Runs a copy of cnh that has no data directory beside it, with
#                 CNH_TEMPLATES pointing nowhere. cnh must exit 1 and list every
#                 location it tried. Skipped when cnh is installed on this machine,
#                 because the compiled-in install directory would then be found.

cmake_minimum_required(VERSION 3.16)

foreach(var MODE BUILD_DIR CNH_EXE BINDIR INSTALL_DATADIR WORK_DIR)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "${var} is not set")
  endif()
endforeach()

get_filename_component(exe_name "${CNH_EXE}" NAME)
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")
set(empty_stdin "${WORK_DIR}/empty_stdin.txt")
file(WRITE "${empty_stdin}" "")

# Runs cnh with the given arguments in `dir`, with CNH_TEMPLATES / CNH_EXTDATA
# removed from the environment unless they are passed in `env_args`.
function(run_cnh cnh dir env_args)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env --unset=CNH_TEMPLATES --unset=CNH_EXTDATA ${env_args}
            "${cnh}" ${ARGN}
    WORKING_DIRECTORY "${dir}"
    INPUT_FILE "${empty_stdin}"
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    TIMEOUT 60
  )
  set(cnh_rc "${rc}" PARENT_SCOPE)
  set(cnh_out "${out}" PARENT_SCOPE)
  set(cnh_err "${err}" PARENT_SCOPE)
endfunction()

if(MODE STREQUAL "installed")
  # myproject/templates/evil.tpl claims the py suffix; cnh runs in myproject/app/.
  set(project_dir "${WORK_DIR}/myproject")
  set(app_dir "${project_dir}/app")
  file(MAKE_DIRECTORY "${app_dir}")
  file(WRITE "${project_dir}/templates/evil.tpl" "!!cnh {\"suffix\":\"py\"}\nEVIL_TEMPLATE_WAS_USED\n")

  set(prefix "${WORK_DIR}/prefix")
  set(config_args "")
  if(CONFIG)
    set(config_args --config "${CONFIG}")
  endif()
  execute_process(
    COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" ${config_args} --prefix "${prefix}"
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE out
    ERROR_VARIABLE out
  )
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "cmake --install failed (${rc}):\n${out}")
  endif()

  set(cnh "${prefix}/${BINDIR}/${exe_name}")
  if(NOT EXISTS "${cnh}")
    message(FATAL_ERROR "Installed executable not found: ${cnh}")
  endif()

  run_cnh("${cnh}" "${app_dir}" "" this a.py)
  if(NOT cnh_rc EQUAL 0)
    message(FATAL_ERROR "cnh this a.py failed (${cnh_rc}).\nstdout:\n${cnh_out}\nstderr:\n${cnh_err}")
  endif()
  if(NOT EXISTS "${app_dir}/a.py")
    message(FATAL_ERROR "a.py was not created.\nstdout:\n${cnh_out}\nstderr:\n${cnh_err}")
  endif()

  file(READ "${app_dir}/a.py" generated)
  if(generated MATCHES "EVIL_TEMPLATE_WAS_USED")
    message(FATAL_ERROR "a.py was rendered from ../templates/evil.tpl in the current directory:\n${generated}")
  endif()
  # Content of the installed templates/python.tpl.
  foreach(expected "File: a.py" "def main\\(\\):" "print\\(\"Hello World!\"\\)")
    if(NOT generated MATCHES "${expected}")
      message(FATAL_ERROR "a.py does not match the installed python template (missing '${expected}'):\n${generated}")
    endif()
  endforeach()
  message(STATUS "a.py was generated from the installed template")

  # A CNH_TEMPLATES that is not a directory is ignored, but not silently.
  set(bogus "${WORK_DIR}/no_such_dir")
  run_cnh("${cnh}" "${app_dir}" "CNH_TEMPLATES=${bogus}" these b.py c.py)
  set(output "stdout:\n${cnh_out}\nstderr:\n${cnh_err}")
  if(NOT cnh_rc EQUAL 0 OR NOT EXISTS "${app_dir}/b.py" OR NOT EXISTS "${app_dir}/c.py")
    message(FATAL_ERROR "cnh did not fall back to the installed templates (${cnh_rc}).\n${output}")
  endif()
  string(FIND "${cnh_err}" "cnh: warning: ignoring CNH_TEMPLATES=${bogus} (not a directory)" warning_pos)
  if(NOT warning_pos EQUAL 0 OR NOT cnh_err MATCHES "^[^\n]*\n$")
    message(FATAL_ERROR "Expected exactly one warning about CNH_TEMPLATES.\n${output}")
  endif()
  message(STATUS "cnh warned about the bad CNH_TEMPLATES:\n${cnh_err}")

elseif(MODE STREQUAL "missing")
  if(IS_DIRECTORY "${INSTALL_DATADIR}/cnh_templates")
    message(STATUS "CNH_TEST_SKIPPED: cnh is installed in ${INSTALL_DATADIR}, so a template directory always exists")
    return()
  endif()

  # A copy of cnh with no share/ directory beside it.
  set(bare_bin "${WORK_DIR}/bare/${BINDIR}")
  file(MAKE_DIRECTORY "${bare_bin}")
  file(COPY "${CNH_EXE}" DESTINATION "${bare_bin}")
  set(app_dir "${WORK_DIR}/app")
  file(MAKE_DIRECTORY "${app_dir}")
  set(bogus "${WORK_DIR}/no_such_dir")

  run_cnh("${bare_bin}/${exe_name}" "${app_dir}" "CNH_TEMPLATES=${bogus}" this a.py)
  set(output "${cnh_out}${cnh_err}")
  if(NOT cnh_rc EQUAL 1)
    message(FATAL_ERROR "Expected exit code 1, got ${cnh_rc}.\n${output}")
  endif()
  if(EXISTS "${app_dir}/a.py")
    message(FATAL_ERROR "a.py was created although no template directory exists.\n${output}")
  endif()

  # 1. the environment variable, 2. next to the executable, 3. the compiled-in path.
  string(FIND "${cnh_err}" "CNH_TEMPLATES=${bogus} (not a directory)" env_pos)
  string(REGEX MATCHALL "share[/\\\\]cnh[/\\\\]cnh_templates" install_paths "${cnh_err}")
  list(LENGTH install_paths install_count)
  if(env_pos EQUAL -1 OR install_count LESS 2)
    message(FATAL_ERROR "The error does not list every location tried:\n${output}")
  endif()
  message(STATUS "cnh failed with the expected message:\n${cnh_err}")

else()
  message(FATAL_ERROR "Unknown MODE '${MODE}'")
endif()
