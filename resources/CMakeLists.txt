# Create gitinfo_values.h. The check_git target rewrites it at build time whenever the git state changes.
set(GIT_PRE_CONFIGURE_FILE "${CMAKE_CURRENT_SOURCE_DIR}/gitinfo/gitinfo_values.h.in")
set(GIT_POST_CONFIGURE_FILE "${CMAKE_CURRENT_BINARY_DIR}/gitinfo/gitinfo_values.h")

include(gitinfo/git_watcher.cmake)

# Create resources library
add_library(resources STATIC)

target_sources(resources PRIVATE
    gitinfo/gitinfo.cpp
    gitinfo/gitinfo.h
    "${GIT_POST_CONFIGURE_FILE}"
)

target_include_directories(resources PUBLIC
    gitinfo
)

target_include_directories(resources PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/gitinfo"
)

add_dependencies(resources check_git)

# Ninja gets no include dependencies from the VC6 compiler, so name the generated header here.
set_property(SOURCE gitinfo/gitinfo.cpp APPEND PROPERTY OBJECT_DEPENDS "${GIT_POST_CONFIGURE_FILE}")

# Resource scripts include gitinfo_values.h as well, see cmake/fileinfo.cmake.
set_target_properties(resources PROPERTIES GITINFO_VALUES_FILE "${GIT_POST_CONFIGURE_FILE}")

# Add resources (optional)
if (MSVC_IDE)
    target_sources(resources PRIVATE
        visualstudio/asciistring.natvis
        visualstudio/stllist.natvis
        visualstudio/stlvector.natvis
        visualstudio/unicodestring.natvis
        visualstudio/wwlib/hash.natvis
        visualstudio/wwlib/hashtemplate.natvis
        visualstudio/wwlib/listnode.natvis
        visualstudio/wwlib/mpsc_intrusive_queue.natvis
        visualstudio/wwlib/multilist.natvis
        visualstudio/wwlib/sharebuf.natvis
        visualstudio/wwlib/simplevec.natvis
        visualstudio/wwlib/slist.natvis
        visualstudio/wwlib/uarray.natvis
        visualstudio/wwlib/vector.natvis
        visualstudio/wwlib/widestring.natvis
        visualstudio/wwlib/wwstring.natvis
    )
endif()
