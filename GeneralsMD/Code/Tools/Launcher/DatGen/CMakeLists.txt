add_executable(z_datgen WIN32)

set_target_file_info(z_datgen
    OUTPUT_NAME datgen
    DESCRIPTION "Launcher Data Generator"
)

target_link_libraries(z_datgen PRIVATE
    corei_datgen
    zi_always
)
