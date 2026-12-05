# ICU integration

`deps_icu` provides UTF conversions and right-to-left text functions backed by ICU4C. Include `ICU/utf8.h` for conversions and `ICU/bidi.h` for Arabic shaping, paragraph direction and line reordering.

| Build configuration | ICU access | Fallback |
| --- | --- | --- |
| Non-Windows, ICU from vcpkg or the system (required) | Linked ICU C APIs | None needed |
| Windows, including VC6 | `IcuLoader` loads the OS `icu.dll` and resolves `u_strFromUTF8`, `u_strToUTF8WithSub`, `u_shapeArabic` and the `ubidi_*` functions, which every `icu.dll` since Windows 10 1903 has | Win32 `CP_UTF8` when the DLL or an export is unavailable. The `ICU/bidi.h` functions return false, and the caller keeps the text as it is |

Windows test builds also compile these functions against ICU from vcpkg, when it is found. `icu_linked_googletest` runs the same `bidi_test.cpp` and `utf8_test.cpp` against linked ICU, so its results can be compared with `g_googletest` and `z_googletest`, which use `IcuLoader`.
