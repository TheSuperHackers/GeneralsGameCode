add_subdirectory(DatGen)

add_executable(z_launcher WIN32)

set_target_file_info(z_launcher
    OUTPUT_NAME launcher
    DESCRIPTION "Launcher"
    RC_FILE ${CMAKE_SOURCE_DIR}/Core/Tools/Launcher/launcher1.rc
)

target_link_libraries(z_launcher PRIVATE
    corei_launcher
    zi_always
)
