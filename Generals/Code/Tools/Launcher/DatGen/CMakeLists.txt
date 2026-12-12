add_executable(g_datgen WIN32)

set_target_file_info(g_datgen
    OUTPUT_NAME datgen
    DESCRIPTION "Launcher Data Generator"
)

target_link_libraries(g_datgen PRIVATE
    corei_datgen
    gi_always
)
