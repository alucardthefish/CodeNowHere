#see https://google.github.io/googletest/quickstart-cmake.html
if(${CMAKE_VERSION} VERSION_GREATER_EQUAL "3.24.0")
  cmake_policy(SET CMP0135 NEW)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
# we dont want to install gtest see https://github.com/google/googletest/blob/main/CMakeLists.txt
set(INSTALL_GTEST OFF)

include(FetchContent)
# The release archive is pinned by its SHA-256 (from the GitHub release page),
# so a download that does not match fails the configure step. To update
# GoogleTest, change the URL and the hash together.
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/releases/download/v1.18.0/googletest-1.18.0.tar.gz
  URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
# Only GoogleTest is used, not GoogleMock.
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Include the GoogleTest headers as SYSTEM headers, so warnings inside them are
# not reported in the tests. (FetchContent_Declare(... SYSTEM) does the same
# but needs CMake 3.25.)
foreach(gtest_target IN ITEMS gtest gtest_main)
  get_target_property(gtest_includes ${gtest_target} INTERFACE_INCLUDE_DIRECTORIES)
  set_target_properties(${gtest_target} PROPERTIES
    INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${gtest_includes}")
endforeach()

add_executable(
    AllTests
    AllTests.cpp
    TemplatePipelineTest.cpp
    TemplateDiscoveryTest.cpp
    ResourceLookupTest.cpp
    CliTest.cpp
    PromptTest.cpp
    WriteFailureTest.cpp
    OverwriteTest.cpp
    StaleDataTest.cpp
    LowerCaseTest.cpp
    PaddingHelpersTest.cpp
    ../src/ICommandBehavior.cpp ../src/OnlyFileBehavior.cpp ../src/Helper.cpp ../src/cnh_structs.cpp ../src/injawrap.cpp ../src/cnhengine.cpp
    ../src/ManyFileBehavior.cpp ../src/BunchFileBehavior.cpp ../src/CodeNowHere.cpp ../src/cnh_cli.cpp
)
target_link_libraries(
    AllTests
    GTest::gtest_main
    docopt
    inja
    cnh_warnings
)
# Fallback resource locations for running AllTests by hand from any directory.
# The CNH_TEMPLATES / CNH_EXTDATA environment variables still take precedence.
# CNH_VERSION is needed by ../src/cnh_cli.cpp, as in src/CMakeLists.txt.
target_compile_definitions(
    AllTests PRIVATE
    CNH_VERSION="${PROJECT_VERSION}"
    CNH_TEST_TEMPLATES_DIR="${CMAKE_SOURCE_DIR}/templates"
    CNH_TEST_EXTDATA_DIR="${CMAKE_SOURCE_DIR}/extdata"
)

include(GoogleTest)
# Point the tests at the source tree explicitly so they never depend on the
# current working directory or on an installed copy of cnh.
# Discovery runs AllTests --gtest_list_tests after each build. The default
# 5 s timeout is too short on a cold Windows CI runner and fails the build
# (CNH-46), so allow 60 s.
gtest_discover_tests(
    AllTests
    PROPERTIES ENVIRONMENT "CNH_TEMPLATES=${CMAKE_SOURCE_DIR}/templates;CNH_EXTDATA=${CMAKE_SOURCE_DIR}/extdata"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    DISCOVERY_TIMEOUT 60
)

# cnh --version prints the version of the project() call (CNH-25).
string(REPLACE "." "[.]" CNH_VERSION_REGEX "${PROJECT_VERSION}")
add_test(NAME Version.MatchesProjectVersion COMMAND cnh --version)
set_tests_properties(Version.MatchesProjectVersion PROPERTIES
    PASS_REGULAR_EXPRESSION "^CodeNowHere ${CNH_VERSION_REGEX}\r?\n$"
    TIMEOUT 30)

# End-to-end test of templates with an unusable header (CNH-17).
add_test(
    NAME TemplateDiscovery.BadTemplatesAreSkippedWithOneWarning
    COMMAND ${CMAKE_COMMAND}
            -DCNH_EXE=$<TARGET_FILE:cnh>
            -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/e2e_template_discovery
            -P ${CMAKE_CURRENT_SOURCE_DIR}/e2e/TemplateDiscoveryTest.cmake
)
set_tests_properties(TemplateDiscovery.BadTemplatesAreSkippedWithOneWarning PROPERTIES TIMEOUT 180)

# End-to-end tests of the template lookup against an installed cnh (CNH-24).
# They run outside the CTest environment above: CNH_TEMPLATES is removed.
set(CNH_LOOKUP_TEST_ARGS
    -DBUILD_DIR=${CMAKE_BINARY_DIR}
    -DCONFIG=$<CONFIG>
    -DCNH_EXE=$<TARGET_FILE:cnh>
    -DBINDIR=${CMAKE_INSTALL_BINDIR}
    -DINSTALL_DATADIR=${CNH_INSTALL_DATADIR}
)
add_test(
    NAME TemplateLookup.InstalledTemplatesNotCurrentDirectory
    COMMAND ${CMAKE_COMMAND} -DMODE=installed ${CNH_LOOKUP_TEST_ARGS}
            -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/e2e_installed
            -P ${CMAKE_CURRENT_SOURCE_DIR}/e2e/TemplateLookupTest.cmake
)
add_test(
    NAME TemplateLookup.MissingTemplatesListsEveryLocation
    COMMAND ${CMAKE_COMMAND} -DMODE=missing ${CNH_LOOKUP_TEST_ARGS}
            -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/e2e_missing
            -P ${CMAKE_CURRENT_SOURCE_DIR}/e2e/TemplateLookupTest.cmake
)
set_tests_properties(TemplateLookup.MissingTemplatesListsEveryLocation
    PROPERTIES SKIP_REGULAR_EXPRESSION "CNH_TEST_SKIPPED")

# End-to-end test of the prompts with stdin at end of input (CNH-13).
add_test(
    NAME Prompts.EmptyStdinEndsPromptsWithoutHeader
    COMMAND ${CMAKE_COMMAND}
            -DCNH_EXE=$<TARGET_FILE:cnh>
            -DTEMPLATES=${CMAKE_SOURCE_DIR}/templates
            -DEXTDATA=${CMAKE_SOURCE_DIR}/extdata
            -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/e2e_prompt_eof
            -P ${CMAKE_CURRENT_SOURCE_DIR}/e2e/PromptEofTest.cmake
)
set_tests_properties(Prompts.EmptyStdinEndsPromptsWithoutHeader PROPERTIES TIMEOUT 90)

# End-to-end test of failed file creation (CNH-16).
add_test(
    NAME WriteFailures.ReportedOnStderrWithExitCodeOne
    COMMAND ${CMAKE_COMMAND}
            -DCNH_EXE=$<TARGET_FILE:cnh>
            -DTEMPLATES=${CMAKE_SOURCE_DIR}/templates
            -DEXTDATA=${CMAKE_SOURCE_DIR}/extdata
            -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/e2e_write_failures
            -P ${CMAKE_CURRENT_SOURCE_DIR}/e2e/WriteFailureTest.cmake
)
set_tests_properties(WriteFailures.ReportedOnStderrWithExitCodeOne PROPERTIES TIMEOUT 120)

# End-to-end golden tests of the cnh command line (CNH-28): one test per case in
# e2e/CliGoldenCases.cmake, comparing files, stdout and stderr with
# e2e/golden/<case>/. After an intentional output change, re-record them with
#   cmake --build build --target update-golden
include(${CMAKE_CURRENT_SOURCE_DIR}/e2e/CliGoldenCases.cmake)
foreach(case IN LISTS CNH_GOLDEN_CASES)
    add_test(
        NAME CliGolden.${case}
        COMMAND ${CMAKE_COMMAND}
                -DCASE=${case}
                -DCNH_EXE=$<TARGET_FILE:cnh>
                -DTEMPLATES=${CMAKE_SOURCE_DIR}/templates
                -DEXTDATA=${CMAKE_SOURCE_DIR}/extdata
                -DGOLDEN_DIR=${CMAKE_CURRENT_SOURCE_DIR}/e2e/golden
                -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/e2e_golden
                -DBINDIR=${CMAKE_INSTALL_BINDIR}
                -DDATADIR_FROM_BINDIR=${CNH_DATADIR_FROM_BINDIR}
                -DINSTALL_DATADIR=${CNH_INSTALL_DATADIR}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/e2e/CliGoldenTest.cmake
    )
    # Each cnh run has its own 10 s limit inside the script.
    set_tests_properties(CliGolden.${case} PROPERTIES
        TIMEOUT 60
        SKIP_REGULAR_EXPRESSION "CNH_TEST_SKIPPED")
    if(case IN_LIST CNH_GOLDEN_EXPECTED_FAILURES)
        set_tests_properties(CliGolden.${case} PROPERTIES WILL_FAIL TRUE)
    endif()
endforeach()

# Rewrites tests/e2e/golden/ from the current cnh: runs the CliGolden tests with
# CNH_UPDATE_GOLDEN=1. Review the resulting diff before committing it.
add_custom_target(update-golden
    COMMAND ${CMAKE_COMMAND} -E env CNH_UPDATE_GOLDEN=1
            ${CMAKE_CTEST_COMMAND} --output-on-failure -R "^CliGolden[.]"
            "$<$<BOOL:$<CONFIG>>:-C;$<CONFIG>>"
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Recording the CliGolden golden files in ${CMAKE_CURRENT_SOURCE_DIR}/e2e/golden"
    COMMAND_EXPAND_LISTS
    VERBATIM
)
add_dependencies(update-golden cnh)

# The usage text in README.md is a copy of the output of cnh --help (CNH-37).
add_test(
    NAME Docs.ReadmeUsageMatchesHelp
    COMMAND ${CMAKE_COMMAND}
            -DCNH_EXE=$<TARGET_FILE:cnh>
            -DREADME=${CMAKE_SOURCE_DIR}/README.md
            -P ${CMAKE_CURRENT_SOURCE_DIR}/e2e/ReadmeUsageTest.cmake
)
set_tests_properties(Docs.ReadmeUsageMatchesHelp PROPERTIES TIMEOUT 30)

# The script with which the Windows installer edits PATH (CNH-33).
if(WIN32)
    add_test(
        NAME Installer.EditPathRestoresPath
        COMMAND powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass
                -File ${CMAKE_CURRENT_SOURCE_DIR}/package/edit_path_test.ps1
    )
    set_tests_properties(Installer.EditPathRestoresPath PROPERTIES TIMEOUT 300)
endif()

# With CNH_SANITIZE, the end-to-end tests above run cnh with these sanitizer
# options (CNH-34). A sanitizer report then ends cnh with exit code 86 instead
# of the default 1, so a test that expects cnh to exit 1 still fails on a
# report. (abort_on_error would not help: `cmake -E env`, which the scripts run
# cnh through, turns a SIGABRT into exit code 1.) The GoogleTest tests need no
# options: any report makes AllTests exit non-zero and the test fail.
if(CNH_SANITIZE)
    get_property(cnh_e2e_tests DIRECTORY PROPERTY TESTS)
    set_property(TEST ${cnh_e2e_tests} APPEND PROPERTY ENVIRONMENT
        "ASAN_OPTIONS=exitcode=86"
        "UBSAN_OPTIONS=exitcode=86:print_stacktrace=1"
    )
endif()
