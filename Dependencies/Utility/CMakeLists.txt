set(UTILITY_SRC
    Allocator/SystemAllocator.h
    Utility/algorithm_adapter.h
    Utility/aligned_pod.h
    Utility/array_adapter.h
    Utility/atomic_adapter.h
    Utility/atomic_x86interlocked.inl
    Utility/bit_adapter.h
    Utility/cmath_adapter.h
    Utility/compat.h
    Utility/endian_compat.h
    Utility/erase_adapter.h
    Utility/fstream_adapter.h
    Utility/hash_map_adapter.h
    Utility/interlocked_adapter.h
    Utility/interlocked_x86asm.inl
    Utility/intrin_compat.h
    Utility/iostream_adapter.h
    Utility/lazy_static.h
    Utility/mem_compat.h
    Utility/numeric_adapter.h
    Utility/premultiply_alpha.h
    Utility/premultiply_alpha.inl
    Utility/premultiply_alpha_sse2.inl
    Utility/premultiply_alpha_x86asm.inl
    Utility/sstream_adapter.h
    Utility/stdio_adapter.h
    Utility/STLUtils.h
    Utility/string_adapter.h
    Utility/string_compat.h
    Utility/stringex.h
    Utility/stringex_memcchr.inl
    Utility/stringex_memcchr_sse2.inl
    Utility/stringex_memcchr_x86asm.inl
    Utility/tchar_compat.h
    Utility/thread_compat.h
    Utility/time_compat.h
    Utility/utility_adapter.h
    Utility/wchar_compat.h
)

add_library(deps_utility INTERFACE)
target_include_directories(deps_utility INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(deps_utility PRIVATE ${UTILITY_SRC})

target_link_libraries(deps_utility INTERFACE
    depsi_always # Gives force included headers. Link early.
)
