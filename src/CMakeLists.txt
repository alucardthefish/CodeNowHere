set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR})

# Everything except main(), linked by cnh and by the tests (CNH-38).
add_library(cnh_core STATIC
    BunchFileBehavior.cpp
    CodeNowHere.cpp
    FileCreator.cpp
    Helper.cpp
    LegacyGenerator.cpp
    ManyFileBehavior.cpp
    OnlyFileBehavior.cpp
    Prompter.cpp
    RunReport.cpp
    cnh_cli.cpp
    cnh_structs.cpp
    cnhengine.cpp
    injawrap.cpp
)
# docopt and inja are PUBLIC because the headers of cnh_core include theirs.
target_link_libraries(cnh_core PUBLIC docopt inja PRIVATE cnh_warnings)

add_executable(cnh ../Main.cpp)
target_link_libraries(cnh PRIVATE cnh_core cnh_warnings)

# The version for cnh --version, and where Helper looks for the installed
# templates (see the top-level CMakeLists.txt).
target_compile_definitions(cnh_core PRIVATE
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
