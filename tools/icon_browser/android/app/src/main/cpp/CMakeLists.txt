set(KTUI_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../..")

add_library(
    lucidebrowser
    SHARED
    main_android.cpp
    "${KTUI_ROOT}/third_party/nanovg/nanovg.c"
)

target_include_directories(
    lucidebrowser
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${KTUI_ROOT}/include"
        "${KTUI_ROOT}/third_party/nanovg"
        "${KTUI_ROOT}/tools/icon_browser/shared"
)
