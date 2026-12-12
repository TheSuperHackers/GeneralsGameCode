# ICU selection and public link settings are configured in cmake/icu.cmake.
target_sources(deps_icu PRIVATE
    ICU/bidi.cpp
    ICU/bidi.h
    ICU/IcuLoader.cpp
    ICU/IcuLoader.h
    ICU/utf8.cpp
    ICU/utf8.h
)

target_include_directories(deps_icu PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(deps_icu PRIVATE
    depsi_always # Gives force included headers. Link early.
    deps_utility
    stlport
)

# Windows tests also run the ICU functions against linked ICU, next to IcuLoader in the game tests.
if(WIN32 AND RTS_BUILD_OPTION_TESTS AND ICU_FOUND)
    add_library(deps_icu_linked STATIC
        ICU/bidi.cpp
        ICU/bidi.h
        ICU/utf8.cpp
        ICU/utf8.h
    )

    target_include_directories(deps_icu_linked PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    # Makes ICU's UChar the same type as unichar, which is wchar_t on Windows.
    target_compile_definitions(deps_icu_linked PRIVATE RTS_HAS_ICU UCHAR_TYPE=wchar_t)
    target_link_libraries(deps_icu_linked PRIVATE
        depsi_always # Gives force included headers. Link early.
        stlport
    )
    target_link_libraries(deps_icu_linked PUBLIC ICU::uc)
    if(TARGET ICU::data)
        target_link_libraries(deps_icu_linked PUBLIC ICU::data)
    endif()
endif()
