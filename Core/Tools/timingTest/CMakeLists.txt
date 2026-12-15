set(TIMINGTEST_SRC
    "StdAfx.cpp"
    "StdAfx.h"
    "timingTest.cpp"
)

add_executable(core_timingtest WIN32)

set_target_file_info(core_timingtest
    OUTPUT_NAME timingtest
    DESCRIPTION "Timing Test"
)

target_sources(core_timingtest PRIVATE ${TIMINGTEST_SRC})

target_link_libraries(core_timingtest PRIVATE
    corei_always
    winmm
)

if(WIN32 OR "${CMAKE_SYSTEM}" MATCHES "Windows")
    target_link_options(core_timingtest PRIVATE /subsystem:console)
endif()
