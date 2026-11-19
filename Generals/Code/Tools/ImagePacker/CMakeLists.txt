add_executable(g_imagepacker WIN32)

set_target_file_info(g_imagepacker
    OUTPUT_NAME imagepacker${RTS_BUILD_OUTPUT_SUFFIX}
    DESCRIPTION "Image Packer"
    RC_FILE ${CMAKE_SOURCE_DIR}/Core/Tools/ImagePacker/Resource/ImagePacker.rc
)

target_link_libraries(g_imagepacker PRIVATE
    corei_imagepacker
    g_gameenginedevice
    gi_always
)
