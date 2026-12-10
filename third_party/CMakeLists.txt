# Vendored third-party code. It is built without the project's warning flags
# (cnh_warnings) and its headers are SYSTEM include directories, so compiler
# warnings inside it are not reported in first-party code and do not break a
# build with CNH_WARNINGS_AS_ERRORS.
#
#   docopt/    docopt.cpp, include paths adapted to this layout
#   inja/      inja (single header), includes <nlohmann/json.hpp>
#   nlohmann/  nlohmann/json 3.11.2 (single header)

# docopt: #include <docopt/docopt.h>
add_library(docopt STATIC docopt/docopt.cpp)
target_include_directories(docopt SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# inja and nlohmann/json: #include <inja/inja.hpp>
add_library(inja INTERFACE)
target_include_directories(inja SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
