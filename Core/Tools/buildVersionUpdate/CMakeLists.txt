set(BUILDVERSIONUPDATE_SRC
    "buildVersionUpdate.cpp"
)

add_executable(core_buildversionupdate WIN32)

set_target_file_info(core_buildversionupdate
    OUTPUT_NAME buildversionupdate
    DESCRIPTION "Build Version Update Tool"
)

target_sources(core_buildversionupdate PRIVATE ${BUILDVERSIONUPDATE_SRC})

target_link_libraries(core_buildversionupdate PRIVATE
    core_wwvegas
    corei_always
)
