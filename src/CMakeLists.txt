set(project "cnh")

set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR})
list(APPEND ${project}_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/../Main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/BunchFileBehavior.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CodeNowHere.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Helper.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ICommandBehavior.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ManyFileBehavior.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/OnlyFileBehavior.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/cnh_cli.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/cnh_structs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/injawrap.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/cnhengine.cpp
)
add_executable(cnh ${${project}_SOURCES} )
target_link_libraries(cnh PRIVATE docopt inja cnh_warnings)

# The version for cnh --version, and where Helper looks for the installed
# templates (see the top-level CMakeLists.txt).
target_compile_definitions(cnh PRIVATE
    CNH_VERSION="${PROJECT_VERSION}"
    CNH_DATADIR="${CNH_INSTALL_DATADIR}"
    CNH_DATADIR_FROM_BINDIR="${CNH_DATADIR_FROM_BINDIR}"
)

# Statically link the GCC runtime so the binary does not depend on the
# libstdc++ version of the target system. These flags are GCC/MinGW-specific:
# AppleClang and Clang with libc++ have no libstdc++ to link statically.
# std::filesystem is part of the standard library since GCC 9, so no separate
# filesystem library is linked. A sanitized build (CNH_SANITIZE) links them
# dynamically: the sanitizer runtimes intercept libstdc++ functions, which
# does not work with a static copy.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND NOT CNH_SANITIZE)
    target_link_options(cnh PRIVATE -static-libgcc -static-libstdc++)
endif()
