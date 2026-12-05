# Static CRT, matching the package, so no VC runtime DLLs ship beside the game.
add_library(rts_crashpad SHARED CrashpadBridge.cpp CrashpadBridge.h CrashpadBridge.def)
target_compile_features(rts_crashpad PRIVATE cxx_std_20)
target_link_libraries(rts_crashpad PRIVATE deps_crashpad)
set_target_properties(rts_crashpad PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    MSVC_DEBUG_INFORMATION_FORMAT Embedded
    DISABLE_PRECOMPILE_HEADERS ON)
target_link_options(rts_crashpad PRIVATE /DEBUG)
target_compile_definitions(rts_crashpad PRIVATE
    "RTS_CRASHPAD_COMPILER=\"${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}\""
    "RTS_CRASHPAD_CONFIGURATION=\"$<CONFIG>\"")
