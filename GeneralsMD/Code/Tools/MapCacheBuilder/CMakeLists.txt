add_executable(z_mapcachebuilder WIN32)

set_target_file_info(z_mapcachebuilder
    OUTPUT_NAME mapcachebuilder${RTS_BUILD_OUTPUT_SUFFIX}
    DESCRIPTION "Map Cache Builder"
    RC_FILE ${CMAKE_SOURCE_DIR}/Core/Tools/MapCacheBuilder/Resource/MapCacheBuilder.rc
)

target_link_libraries(z_mapcachebuilder PRIVATE
    corei_mapcachebuilder
    z_gameenginedevice
    zi_always
)
