macro(setup_patchgrabber appname output_name)
    add_executable(${appname} WIN32)

    set_target_file_info(${appname}
        OUTPUT_NAME ${output_name}
        DESCRIPTION "Patch Grabber"
        RC_FILE ${CMAKE_SOURCE_DIR}/Core/Tools/PATCHGET/SCRIPT1.RC
    )

    target_link_libraries(${appname} PRIVATE
        corei_patchgrabber
        z_gameenginedevice
        zi_always
    )
endmacro()

setup_patchgrabber(z_patchgrabber_en patchgrabber_en)
setup_patchgrabber(z_patchgrabber_de patchgrabber_de)
setup_patchgrabber(z_patchgrabber_fr patchgrabber_fr)
setup_patchgrabber(z_patchgrabber_es patchgrabber_es)
target_compile_definitions(z_patchgrabber_en PRIVATE AFX_RESOURCE_DLL)
target_compile_definitions(z_patchgrabber_de PRIVATE AFX_TARG_DEU AFX_RESOURCE_DLL)
target_compile_definitions(z_patchgrabber_fr PRIVATE AFX_TARG_FRA AFX_RESOURCE_DLL)
target_compile_definitions(z_patchgrabber_es PRIVATE AFX_TARG_ESN AFX_RESOURCE_DLL)

# TODO: Add language codes with MSVC
