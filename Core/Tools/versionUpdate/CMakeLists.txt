set(VERSIONUPDATE_SRC
    "versionUpdate.cpp"
)

add_executable(core_versionupdate WIN32)

set_target_file_info(core_versionupdate
    OUTPUT_NAME versionupdate
    DESCRIPTION "Version Update Tool"
)

target_sources(core_versionupdate PRIVATE ${VERSIONUPDATE_SRC})

target_link_libraries(core_versionupdate PRIVATE
    core_wwvegas
    corei_always
)
