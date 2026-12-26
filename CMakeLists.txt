cmake_minimum_required(VERSION 3.16)
# The only place the version number is written. cnh --version, the CPack packages
# and the tag check in .github/workflows/release.yml all read it from here.
project(cnh VERSION 3.0.0)
# set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Compiler warnings for first-party code only. Targets opt in by linking
# cnh_warnings, so GoogleTest and the vendored code in third_party/ are not
# built with these flags. CI turns on CNH_WARNINGS_AS_ERRORS.
option(CNH_WARNINGS_AS_ERRORS "Treat compiler warnings in cnh's own code as errors" OFF)
add_library(cnh_warnings INTERFACE)
target_compile_options(cnh_warnings INTERFACE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wsign-compare>
)
# MSVC deprecates standard functions such as getenv and localtime in favour of
# its own _s variants (C4996); cnh uses the portable standard ones.
target_compile_definitions(cnh_warnings INTERFACE
    $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>
)
if(CNH_WARNINGS_AS_ERRORS)
    target_compile_options(cnh_warnings INTERFACE
        $<IF:$<CXX_COMPILER_ID:MSVC>,/WX,-Werror>
    )
endif()

# AddressSanitizer and UndefinedBehaviorSanitizer (CNH-34). The flags apply to
# every target, GoogleTest and third_party/ included, so the sanitizer sees all
# the code it runs. A UBSan report aborts the program instead of printing a
# warning and going on, so a test that triggers one fails. CI runs a Linux job
# with this on. Not supported with MSVC.
option(CNH_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(CNH_SANITIZE)
    if(MSVC)
        message(FATAL_ERROR "CNH_SANITIZE is not supported with MSVC")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
    add_link_options(-fsanitize=address,undefined)
endif()

include_directories(headers)

# Install layout. cnh looks for its data next to the executable first
# (<bindir>/<CNH_DATADIR_FROM_BINDIR>, so an install moved to another prefix or
# an NSIS install to any folder works), then in CNH_INSTALL_DATADIR, the absolute
# path for the prefix configured here. It never looks in the current directory.
include(GNUInstallDirs)
set(CNH_INSTALL_DATADIR "${CMAKE_INSTALL_FULL_DATADIR}/cnh")
file(RELATIVE_PATH CNH_DATADIR_FROM_BINDIR "${CMAKE_INSTALL_FULL_BINDIR}" "${CNH_INSTALL_DATADIR}")

add_subdirectory(third_party)
add_subdirectory(src)

# Provides the BUILD_TESTING option (ON by default) and enables testing. It must
# be in the top-level directory so ctest finds the tests from the build root.
# Configure with -DBUILD_TESTING=OFF to build only cnh: GoogleTest is then not
# downloaded and the configure step needs no network access.
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
# install(DIRECTORY "extdata/"
#   DESTINATION "${CMAKE_INSTALL_PREFIX}/cnh"
#   FILES_MATCHING PATTERN *.tpl)
# install(FILES "extdata/InlineComments.txt" "extdata/lang.dat"
#   DESTINATION "${CMAKE_INSTALL_PREFIX}/cnh")
# install(DIRECTORY "templates/"
#   DESTINATION "${CMAKE_INSTALL_PREFIX}/cnh_templates"
#   FILES_MATCHING PATTERN *.tpl)
# install(TARGETS cnh
#   DESTINATION ${CNH_BINARY_DEST})
if(APPLE)
  # The .pkg needs its files in a component (see CPACK_COMPONENTS_ALL below).
  set(CMAKE_INSTALL_DEFAULT_COMPONENT_NAME cli)
endif()
install(DIRECTORY "extdata/"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/cnh/cnh"
  FILES_MATCHING PATTERN *.tpl)
install(FILES "extdata/InlineComments.txt" "extdata/lang.dat"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/cnh/cnh")
install(DIRECTORY "templates/"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/cnh/cnh_templates"
  FILES_MATCHING PATTERN *.tpl)
install(TARGETS cnh
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)
  message(STATUS "CMAKE_INSTALL_PREFIX is set to: ${CMAKE_INSTALL_PREFIX}")

# Set package metadata. CPack takes the package version from project().
set(CPACK_PACKAGE_NAME "CodeNowHere")
set(CPACK_PACKAGE_CONTACT "sergiop18@gmail.com")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")

# Set platform-specific settings
if(WIN32)
    set(CPACK_GENERATOR "NSIS")  # Use NSIS for Windows
    # Show the installer page that offers to add cnh to PATH. The scripts in
    # packaging/windows/ make the change, and undo it on uninstall. No variable is
    # set for the templates: cnh finds them relative to the executable.
    set(CPACK_NSIS_MODIFY_PATH ON)
    set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY "${CPACK_PACKAGE_NAME} ${PROJECT_VERSION}")
    set(CPACK_NSIS_DEFINES "  !define CNH_UNINSTALL_KEY \\\"Software\\\\Microsoft\\\\Windows\\\\CurrentVersion\\\\Uninstall\\\\${CPACK_PACKAGE_INSTALL_REGISTRY_KEY}\\\"")
    # NSIS needs backslashes here; they are escaped for CPackConfig.cmake as well.
    string(REPLACE "/" "\\\\" CNH_NSIS_DIR "${CMAKE_SOURCE_DIR}/packaging/windows")
    set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "  !include \\\"${CNH_NSIS_DIR}\\\\install_path.nsh\\\"")
    set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "  !include \\\"${CNH_NSIS_DIR}\\\\uninstall_path.nsh\\\"")
    set(CPACK_PACKAGE_FILE_NAME "cnh-windows-${PROJECT_VERSION}")
elseif(APPLE)
    # A .pkg installer. /usr/local/bin is on the default PATH of macOS, and cnh
    # finds its templates relative to the executable, so no script has to run.
    set(CPACK_GENERATOR "productbuild")
    set(CPACK_PACKAGING_INSTALL_PREFIX "/usr/local")
    set(CPACK_PRODUCTBUILD_IDENTIFIER "com.github.alucardthefish.cnh")
    # Without components, CPack does not name the package in the one it builds.
    set(CPACK_COMPONENTS_ALL cli)
    # The directory of our CPack.distribution.dist.in, and a value it uses.
    set(CPACK_MODULE_PATH "${CMAKE_SOURCE_DIR}/packaging/macos")
    if(CMAKE_OSX_ARCHITECTURES)
        string(REPLACE ";" "," CPACK_CNH_HOST_ARCHITECTURES "${CMAKE_OSX_ARCHITECTURES}")
    else()
        set(CPACK_CNH_HOST_ARCHITECTURES "${CMAKE_SYSTEM_PROCESSOR}")
    endif()
    # productbuild only accepts a license file with a known extension.
    configure_file("${CMAKE_SOURCE_DIR}/LICENSE" "${CMAKE_BINARY_DIR}/LICENSE.txt" COPYONLY)
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_BINARY_DIR}/LICENSE.txt")
    set(CPACK_PACKAGE_FILE_NAME "cnh-macos-${PROJECT_VERSION}")
else()
    set(CPACK_GENERATOR "DEB")  # Use DEB for Linux
    # No maintainer scripts: cnh finds its templates relative to the executable,
    # so the package only has files, and dpkg removes all of them.
    set(CPACK_PACKAGE_FILE_NAME "cnh-linux-${PROJECT_VERSION}")
    set(CPACK_DEBIAN_PACKAGE_NAME "codenowhere")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Sergio Ortiz Paz <${CPACK_PACKAGE_CONTACT}>")
    set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://github.com/alucardthefish/CodeNowHere")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "create source files from templates on the command line")
    set(CPACK_DEBIAN_PACKAGE_DESCRIPTION
"cnh creates source code files in the current directory. Each file starts with
a header comment (file name, date, author, description) and, depending on the
language, a small sample program.")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)  # Depends: from the binary, needs dpkg-dev
    set(CPACK_STRIP_FILES ON)

    # Debian policy requires a copyright file and a compressed changelog.
    set(CNH_DEB_DOCDIR "${CMAKE_INSTALL_DATADIR}/doc/${CPACK_DEBIAN_PACKAGE_NAME}")
    install(FILES "LICENSE" DESTINATION "${CNH_DEB_DOCDIR}" RENAME copyright)
    find_program(GZIP_EXECUTABLE gzip)
    if(GZIP_EXECUTABLE)
        string(TIMESTAMP CNH_DEB_DATE "%a, %d %b %Y %H:%M:%S +0000" UTC)
        file(WRITE "${CMAKE_BINARY_DIR}/changelog"
"${CPACK_DEBIAN_PACKAGE_NAME} (${PROJECT_VERSION}) unstable; urgency=medium

  * Release notes:
    ${CPACK_DEBIAN_PACKAGE_HOMEPAGE}/releases/tag/v${PROJECT_VERSION}

 -- ${CPACK_DEBIAN_PACKAGE_MAINTAINER}  ${CNH_DEB_DATE}
")
        execute_process(COMMAND "${GZIP_EXECUTABLE}" -9nf "${CMAKE_BINARY_DIR}/changelog")
        install(FILES "${CMAKE_BINARY_DIR}/changelog.gz" DESTINATION "${CNH_DEB_DOCDIR}")
    endif()
endif()

# Enable CPack
include(CPack)

# uninstall target
if(NOT TARGET uninstall)
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake_uninstall.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
    IMMEDIATE @ONLY)
  add_custom_target(uninstall
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake
    COMMENT "Removing files listed in install_manifest.txt"
  )
endif()
