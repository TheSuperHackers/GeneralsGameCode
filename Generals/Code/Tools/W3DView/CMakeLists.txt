add_executable(g_w3dview WIN32)

set_target_file_info(g_w3dview
    OUTPUT_NAME W3DViewV${RTS_BUILD_OUTPUT_SUFFIX}
    DESCRIPTION "W3D Viewer"
    RC_FILE ${CMAKE_SOURCE_DIR}/Core/Tools/W3DView/W3DView.rc
)

target_link_libraries(g_w3dview PRIVATE
    core_wwstub # avoid linking GameEngine
    corei_w3dview # this interface gets the source files for the tool
    d3d8lib
    deps_miles
    g_wwaudio
    g_wwvegas
    gi_always
    imm32
    Version
    vfw32
    winmm
)

if(WIN32 OR "${CMAKE_SYSTEM}" MATCHES "Windows")
    target_compile_definitions(g_w3dview PRIVATE _AFXDLL)
endif()
