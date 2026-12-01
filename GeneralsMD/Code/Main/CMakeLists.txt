add_executable(z_generals WIN32)

# RTS.RC is compiled only with MSVC, see below. Other compilers get the generated FileInfo.rc on its own.
if(MSVC)
    set(rts_rc_file RC_FILE RTS.RC)
endif()

# Uses a binary name that does not conflict with the original game.
set_target_file_info(z_generals
    OUTPUT_NAME generalszh${RTS_BUILD_OUTPUT_SUFFIX}
    DESCRIPTION "Game App"
    ${rts_rc_file}
    VERSION_HEADERS
)

target_link_libraries(z_generals PRIVATE
    comctl32
    imm32
    vfw32
    winmm
    z_gameenginedevice
    zi_always
)

if(MSVC)
    target_link_options(z_generals PRIVATE "/NODEFAULTLIB:libci.lib")
endif()

target_include_directories(z_generals PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_sources(z_generals PRIVATE
    WinMain.cpp
    WinMain.h
)

# RTS.RC is optional for MinGW builds
# Icon: LoadIcon() handles missing resource gracefully (uses default system icon)
# Manifest: DPI awareness metadata (nice to have but not essential)
if(MSVC)
    # VS2005 and later adds default manifest, we need to turn it off to prevent conflict with custom manifest
    if(NOT IS_VS6_BUILD)
        target_link_options(z_generals PRIVATE
            "/MANIFEST:NO"
        )
    endif()

    target_sources(z_generals PRIVATE
        RTS.RC
    )
endif()

# Strip debug symbols to separate file for MinGW Release builds
# This creates generalszh${RTS_BUILD_OUTPUT_SUFFIX}.exe.debug (similar to MSVC .pdb files)
if(MINGW AND COMMAND add_debug_strip_target)
    add_debug_strip_target(z_generals)
endif()
