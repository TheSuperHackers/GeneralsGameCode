add_executable(z_imagepacker WIN32)

set_target_file_info(z_imagepacker
    OUTPUT_NAME imagepacker${RTS_BUILD_OUTPUT_SUFFIX}
    DESCRIPTION "Image Packer"
    RC_FILE ${CMAKE_SOURCE_DIR}/Core/Tools/ImagePacker/Resource/ImagePacker.rc
)

target_link_libraries(z_imagepacker PRIVATE
    corei_imagepacker
    z_gameenginedevice
    zi_always
)
