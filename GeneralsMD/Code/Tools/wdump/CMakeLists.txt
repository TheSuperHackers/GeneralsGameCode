set(WDUMP_SRC
    "chunk_d.cpp"
    "FindDialog.cpp"
    "mainfrm.cpp"
    "stdafx.cpp"
    "wdeview.cpp"
    "wdlview.cpp"
    "wdtview.cpp"
    "wdump.cpp"
    "wdumpdoc.cpp"
    "wdview.cpp"
)

add_executable(z_wdump WIN32)

set_target_file_info(z_wdump
    OUTPUT_NAME wdump${RTS_BUILD_OUTPUT_SUFFIX}
    DESCRIPTION "W3D Dump"
    RC_FILE wdump.rc
)

target_sources(z_wdump PRIVATE ${WDUMP_SRC})

target_link_libraries(z_wdump PRIVATE
    core_wwstub # avoid linking GameEngine
    imm32
    vfw32
    winmm
    z_wwvegas
    zi_always
)

if(WIN32 OR "${CMAKE_SYSTEM}" MATCHES "Windows")
    target_compile_definitions(z_wdump PRIVATE _AFXDLL)
    target_sources(z_wdump PRIVATE wdump.rc)
endif()
