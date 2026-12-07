#see https://google.github.io/googletest/quickstart-cmake.html
if(${CMAKE_VERSION} VERSION_GREATER_EQUAL "3.24.0")
  cmake_policy(SET CMP0135 NEW)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
# we dont want to install gtest see https://github.com/google/googletest/blob/main/CMakeLists.txt
set(INSTALL_GTEST OFF)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(
    AllTests
    AllTests.cpp
    TemplatePipelineTest.cpp
    ../src/ICommandBehavior.cpp ../src/OnlyFileBehavior.cpp ../src/Helper.cpp ../src/cnh_structs.cpp ../src/injawrap.cpp ../src/cnhengine.cpp
)
target_link_libraries(
    AllTests
    GTest::gtest_main
)
# Fallback resource locations for running AllTests by hand from any directory.
# The CNH_TEMPLATES / CNH_EXTDATA environment variables still take precedence.
target_compile_definitions(
    AllTests PRIVATE
    CNH_TEST_TEMPLATES_DIR="${CMAKE_SOURCE_DIR}/templates"
    CNH_TEST_EXTDATA_DIR="${CMAKE_SOURCE_DIR}/extdata"
)

include(GoogleTest)
# Point the tests at the source tree explicitly so they never depend on the
# current working directory or on an installed copy of cnh.
gtest_discover_tests(
    AllTests
    PROPERTIES ENVIRONMENT "CNH_TEMPLATES=${CMAKE_SOURCE_DIR}/templates;CNH_EXTDATA=${CMAKE_SOURCE_DIR}/extdata"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
