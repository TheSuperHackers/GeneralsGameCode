# Acquire separately with this directory's manifest. Disabled builds never run
# vcpkg or look for Crashpad. A copied, pinned installed prefix works without a
# vcpkg toolchain in the game build.
set(RTS_CRASHPAD_PACKAGE_ROOT "" CACHE PATH "Pinned x86-windows-static Crashpad installed prefix")
set(RTS_CRASHPAD_REVISION "7e0af1d4d45b526f01677e74a56f4a951b70517d")
set(RTS_CRASHPAD_MINI_CHROMIUM_REVISION "dce72d97d1c2e9beb5e206c6a05a702269794ca3")
set(package "${RTS_CRASHPAD_PACKAGE_ROOT}")
if(NOT EXISTS "${package}/share/crashpad/vcpkg.spdx.json")
    message(FATAL_ERROR "Set RTS_CRASHPAD_PACKAGE_ROOT to the x86-windows-static prefix built with Dependencies/Crashpad/vcpkg.json. See Dependencies/Crashpad/README.md.")
endif()
file(READ "${package}/share/crashpad/vcpkg.spdx.json" provenance)
foreach(required "crashpad:x86-windows-static@2024-04-11#7"
        "${RTS_CRASHPAD_REVISION}" "${RTS_CRASHPAD_MINI_CHROMIUM_REVISION}")
    string(FIND "${provenance}" "${required}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Crashpad package does not match the pinned x86 package: missing ${required}")
    endif()
endforeach()

# The baseline port's config uses these two variables even outside a vcpkg
# toolchain. Keep the workaround scoped to this dependency directory.
get_filename_component(_VCPKG_INSTALLED_DIR "${package}" DIRECTORY)
get_filename_component(VCPKG_TARGET_TRIPLET "${package}" NAME)
list(PREPEND CMAKE_PREFIX_PATH "${package}")
find_package(crashpad CONFIG REQUIRED PATHS "${package}/share/crashpad" NO_DEFAULT_PATH)
set(handler "${package}/tools/crashpad/crashpad_handler.exe")
if(NOT EXISTS "${handler}")
    message(FATAL_ERROR "The pinned package is missing its matching crashpad_handler.exe")
endif()
set(RTS_CRASHPAD_HANDLER "${handler}" PARENT_SCOPE)

# The rts_crashpad bridge in Core/Libraries/Source/Crashpad links this.
add_library(deps_crashpad INTERFACE)
target_link_libraries(deps_crashpad INTERFACE crashpad::crashpad)
target_compile_definitions(deps_crashpad INTERFACE "RTS_CRASHPAD_REVISION=\"${RTS_CRASHPAD_REVISION}\"")

set(notices "${CMAKE_CURRENT_BINARY_DIR}/notices")
file(MAKE_DIRECTORY "${notices}")
configure_file("${package}/share/crashpad/copyright" "${notices}/crashpad-LICENSE" COPYONLY)
configure_file("${package}/share/zlib/copyright" "${notices}/zlib-LICENSE" COPYONLY)
configure_file("${package}/share/crashpad/vcpkg.spdx.json" "${notices}/crashpad-package.spdx.json" COPYONLY)
configure_file("${package}/share/zlib/vcpkg.spdx.json" "${notices}/zlib-package.spdx.json" COPYONLY)
configure_file(getopt-LICENSE "${notices}/getopt-LICENSE" COPYONLY)
configure_file(mini-chromium-LICENSE "${notices}/mini-chromium-LICENSE" COPYONLY)
set(RTS_CRASHPAD_NOTICES "${notices}" PARENT_SCOPE)
