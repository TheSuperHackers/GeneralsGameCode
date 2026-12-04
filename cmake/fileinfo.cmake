# Windows file info (the VERSIONINFO resource shown in the file properties) and output names
# for the executables and libraries we ship.

# Other projects that build this code can set their own company name, for example on their CI.
set(RTS_BUILD_COMPANY_NAME "TheSuperHackers" CACHE STRING "Company name in the Windows file info of the binaries")

set(FILEINFO_COMPANY_NAME "${RTS_BUILD_COMPANY_NAME}")
set(FILEINFO_COPYRIGHT "Electronic Arts, TheSuperHackers, Licensed under the terms of the GPL version 3 or later")

set(FILEINFO_TEMPLATE_DIR "${CMAKE_SOURCE_DIR}/resources/fileinfo")

# set_common_file_info(PRODUCT_NAME <name> VERSION <major>.<minor>.<build>)
#   Sets the product name and version that every set_target_file_info call in the calling
#   directory and in all directories added below it uses. Call it before add_subdirectory.

function(set_common_file_info)
    cmake_parse_arguments(PARSE_ARGV 0 arg "" "PRODUCT_NAME;VERSION" "")

    if(NOT arg_PRODUCT_NAME)
        message(FATAL_ERROR "set_common_file_info: PRODUCT_NAME is required")
    endif()
    if(NOT arg_VERSION MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)$")
        message(FATAL_ERROR "set_common_file_info: VERSION must be <major>.<minor>.<build>, got '${arg_VERSION}'")
    endif()

    set(FILEINFO_PRODUCT_NAME "${arg_PRODUCT_NAME}" PARENT_SCOPE)
    set(FILEINFO_VERSION "${arg_VERSION}" PARENT_SCOPE)
    set(FILEINFO_VERSION_MAJOR "${CMAKE_MATCH_1}" PARENT_SCOPE)
    set(FILEINFO_VERSION_MINOR "${CMAKE_MATCH_2}" PARENT_SCOPE)
    set(FILEINFO_VERSION_BUILD "${CMAKE_MATCH_3}" PARENT_SCOPE)
endfunction()

# set_target_file_info(<target>
#     OUTPUT_NAME <name>     Name of the binary without extension. It is lowercased when not
#                            building for Windows.
#     [OUTPUT_SUFFIX]        Append RTS_BUILD_OUTPUT_SUFFIX to the name. It keeps its case.
#     DESCRIPTION <text>     FileDescription. The compiler and build configuration are
#                            appended to it.
#     [RC_FILE <file>]       Resource script of the target that does #include "FileInfo.rc".
#                            Without it, the generated FileInfo.rc is added to the target.
#     [VERSION_HEADERS]      Also generate BuildVersion.h and GeneratedVersion.h for WinMain.
# )
#   The file and product version is the common version with the git revision as the fourth
#   number. The resource is rebuilt whenever the git state changes.

function(set_target_file_info target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "VERSION_HEADERS;OUTPUT_SUFFIX" "OUTPUT_NAME;DESCRIPTION;RC_FILE" "")

    if(NOT arg_OUTPUT_NAME OR NOT arg_DESCRIPTION)
        message(FATAL_ERROR "set_target_file_info(${target}): OUTPUT_NAME and DESCRIPTION are required")
    endif()
    if(NOT FILEINFO_PRODUCT_NAME)
        message(FATAL_ERROR "set_target_file_info(${target}): no set_common_file_info call in this or a parent directory")
    endif()

    set(output_name "${arg_OUTPUT_NAME}")
    if(NOT (WIN32 OR "${CMAKE_SYSTEM}" MATCHES "Windows"))
        string(TOLOWER "${output_name}" output_name)
    endif()
    if(arg_OUTPUT_SUFFIX)
        string(APPEND output_name "${RTS_BUILD_OUTPUT_SUFFIX}")
    endif()
    set_target_properties(${target} PROPERTIES OUTPUT_NAME "${output_name}")

    set(generated_dir "${CMAKE_CURRENT_BINARY_DIR}/fileinfo/${target}")

    if(arg_VERSION_HEADERS)
        configure_file(
            "${FILEINFO_TEMPLATE_DIR}/BuildVersion.h.in"
            "${generated_dir}/BuildVersion.h"
            @ONLY
        )
        configure_file(
            "${FILEINFO_TEMPLATE_DIR}/GeneratedVersion.h.in"
            "${generated_dir}/GeneratedVersion.h"
            @ONLY
        )
        target_include_directories(${target} PRIVATE "${generated_dir}")
    endif()

    if(WIN32 OR "${CMAKE_SYSTEM}" MATCHES "Windows")
        set_windows_target_file_info(${target} "${generated_dir}" "${arg_DESCRIPTION}" "${arg_RC_FILE}")
    endif()
endfunction()

# set_windows_target_file_info(<target> <generated_dir> <description> <rc_file>)
#   The Windows part of set_target_file_info: generates FileInfo.rc in <generated_dir> and
#   compiles it into the target, through <rc_file> when it is not empty.

function(set_windows_target_file_info target generated_dir description rc_file)
    # The Details tab of the file properties shows the description but not the comments,
    # so the compiler and build configuration are appended to it.
    if(IS_VS6_BUILD)
        set(build_notes "VC6")
    else()
        set(build_notes "${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
    endif()

    set(FILEINFO_FLAGS "0x0L")
    if(RTS_BUILD_OPTION_DEBUG)
        string(APPEND FILEINFO_FLAGS "|VS_FF_DEBUG")
        list(APPEND build_notes "Debug")
    endif()
    if(RTS_BUILD_OPTION_PROFILE)
        string(APPEND FILEINFO_FLAGS "|VS_FF_PRERELEASE")
        list(APPEND build_notes "Profile")
    endif()
    list(JOIN build_notes ", " build_notes)
    set(FILEINFO_DESCRIPTION "${description} (${build_notes})")

    get_target_property(target_type ${target} TYPE)
    if(target_type STREQUAL "EXECUTABLE")
        set(FILEINFO_FILETYPE VFT_APP)
    elseif(target_type STREQUAL "SHARED_LIBRARY" OR target_type STREQUAL "MODULE_LIBRARY")
        set(FILEINFO_FILETYPE VFT_DLL)
    else()
        message(FATAL_ERROR "set_target_file_info(${target}): unsupported target type ${target_type}")
    endif()

    # The file name is resolved at generate time so that it includes the prefix and suffix
    # that CMake gives the binary, for example the .dle of the 3ds Max plugin.
    set(FILEINFO_FILE_NAME "$<TARGET_FILE_NAME:${target}>")
    set(FILEINFO_INTERNAL_NAME "$<TARGET_FILE_BASE_NAME:${target}>")

    configure_file(
        "${FILEINFO_TEMPLATE_DIR}/FileInfo.rc.in"
        "${generated_dir}/FileInfo.rc.genex"
        @ONLY
    )
    # One output for all configurations, so the file name must not depend on the configuration.
    file(GENERATE
        OUTPUT "${generated_dir}/FileInfo.rc"
        INPUT "${generated_dir}/FileInfo.rc.genex"
    )

    get_target_property(gitinfo_values_file resources GITINFO_VALUES_FILE)
    get_filename_component(gitinfo_values_dir "${gitinfo_values_file}" DIRECTORY)
    target_include_directories(${target} PRIVATE
        "$<$<COMPILE_LANGUAGE:RC>:${generated_dir}>"
        "$<$<COMPILE_LANGUAGE:RC>:${gitinfo_values_dir}>"
    )
    add_dependencies(${target} check_git)

    if(rc_file)
        # The VC6 linker takes only one .res file per binary and ignores any further one
        # (LNK4059), so the target's own resource script includes FileInfo.rc instead.
        # OBJECT_DEPENDS rebuilds that script when the included files change, because Ninja
        # gets no include dependencies from the VC6 resource compiler.
        get_filename_component(rc_path "${rc_file}" ABSOLUTE)
        set_property(SOURCE "${rc_path}" TARGET_DIRECTORY ${target} APPEND PROPERTY OBJECT_DEPENDS
            "${generated_dir}/FileInfo.rc"
            "${gitinfo_values_file}"
        )
    else()
        target_sources(${target} PRIVATE "${generated_dir}/FileInfo.rc")
        set_property(SOURCE "${generated_dir}/FileInfo.rc" TARGET_DIRECTORY ${target} APPEND PROPERTY OBJECT_DEPENDS
            "${gitinfo_values_file}"
        )
    endif()
endfunction()
