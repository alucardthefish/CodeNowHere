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
    ${CMAKE_CURRENT_SOURCE_DIR}/cnh_structs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/docopt.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/injawrap.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/cnhengine.cpp
)
add_executable(cnh ${${project}_SOURCES} )

# Statically link the GCC runtime so the binary does not depend on the
# libstdc++ version of the target system. These flags are GCC/MinGW-specific:
# AppleClang and Clang with libc++ have no libstdc++ to link statically.
# std::filesystem is part of the standard library since GCC 9, so no separate
# filesystem library is linked.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(cnh PRIVATE -static-libgcc -static-libstdc++)
endif()
