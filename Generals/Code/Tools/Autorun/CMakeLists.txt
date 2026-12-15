macro(setup_autorun appname output_name)
    add_executable(${appname} WIN32)

    set_target_file_info(${appname}
        OUTPUT_NAME ${output_name}
        DESCRIPTION "Autorun"
        RC_FILE ${CMAKE_SOURCE_DIR}/Core/Tools/Autorun/AUTORUN.RC
    )

    target_link_libraries(${appname} PRIVATE
        corei_autorun
        gi_always
    )
endmacro()

setup_autorun(g_autorun_en autorun_en)
setup_autorun(g_autorun_de autorun_de)
setup_autorun(g_autorun_fr autorun_fr)
setup_autorun(g_autorun_es autorun_es)

# TODO: Configure different resources for languages. See Autorun.dsp
