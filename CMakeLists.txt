cmake_minimum_required(VERSION 3.21)
project(guikit_showroom VERSION 1.0.0 LANGUAGES CXX)

if (PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)

    if (NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    endif()

    if (MSVC)
        add_compile_options(/utf-8 /Zc:__cplusplus /MP)
    endif()
endif()

# Resolve GuiKit ecosystem targets when built standalone outside guikit/bundle
if (NOT TARGET guikit::guikit)
    if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../CMakeLists.txt" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../guikit/CMakeLists.txt")
        set(GUIKIT_BUNDLE_BUILD_SHOWROOM OFF)
        set(GUIKIT_BUNDLE_BUILD_TESTS OFF)
        add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/.." "${CMAKE_CURRENT_BINARY_DIR}/bundle")
    else()
        include(FetchContent)
        set(GUIKIT_BUNDLE_BUILD_SHOWROOM OFF)
        set(GUIKIT_BUNDLE_BUILD_TESTS OFF)
        FetchContent_Declare(
            guikit_bundle
            GIT_REPOSITORY https://github.com/guikit/bundle.git
            GIT_TAG main
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(guikit_bundle)
    endif()
endif()

set(GUIKIT_SHOWROOM_SOURCES
    src/main.cpp
    src/showroom_window.cpp
    src/locales/showroom_locales.cpp
    # 1. STYLE
    src/style/theme_studio_screen.cpp
    src/style/localization_screen.cpp
    src/style/keymap_screen.cpp
    # 2. LAYOUT
    src/layout/row_screen.cpp
    src/layout/column_screen.cpp
    src/layout/wrap_screen.cpp
    src/layout/grid_screen.cpp
    src/layout/scroll_area_screen.cpp
    src/layout/split_view_screen.cpp
    src/layout/element_screen.cpp
    # 3. SURFACES
    src/surfaces/box_screen.cpp
    src/surfaces/card_screen.cpp
    src/surfaces/accordion_screen.cpp
    src/surfaces/carousel_screen.cpp
    src/surfaces/menu_bar_screen.cpp
    src/surfaces/toolbar_screen.cpp
    src/surfaces/sidebar_screen.cpp
    src/surfaces/activity_bar_screen.cpp
    src/surfaces/bottom_panel_screen.cpp
    src/surfaces/status_bar_screen.cpp
    src/surfaces/header_bar_screen.cpp
    src/surfaces/dock_area_screen.cpp
    # 4. OVERLAYS
    src/overlays/modal_screen.cpp
    src/overlays/popover_screen.cpp
    src/overlays/context_menu_screen.cpp
    src/overlays/toast_screen.cpp
    src/overlays/command_palette_screen.cpp
    src/overlays/tooltip_screen.cpp
    src/overlays/system_dialogs_screen.cpp
    # 5. ACTIONS
    src/actions/button_screen.cpp
    src/actions/menu_button_screen.cpp
    src/actions/split_button_screen.cpp
    src/actions/segmented_screen.cpp
    src/actions/tab_bar_screen.cpp
    src/actions/breadcrumb_screen.cpp
    src/actions/pagination_screen.cpp
    # 6. FIELDS
    src/fields/input_screen.cpp
    src/fields/select_screen.cpp
    src/fields/spin_box_screen.cpp
    src/fields/date_picker_screen.cpp
    src/fields/tag_input_screen.cpp
    src/fields/color_picker_screen.cpp
    # 7. CONTROLS
    src/controls/checkbox_screen.cpp
    src/controls/radio_screen.cpp
    src/controls/switch_screen.cpp
    src/controls/slider_screen.cpp
    src/controls/knob_screen.cpp
    # 8. DISPLAY
    src/display/heading_screen.cpp
    src/display/tag_screen.cpp
    src/display/progress_bar_screen.cpp
    src/display/level_meter_screen.cpp
    src/display/readout_screen.cpp
    src/display/image_screen.cpp
    # 9. VIEWS
    src/views/table_screen.cpp
    src/views/tree_view_screen.cpp
    src/views/markdown_screen.cpp
    src/views/code_editor_screen.cpp
    src/views/console_screen.cpp
    src/views/image_view_screen.cpp
    src/views/schematic_screen.cpp
    # 10. MODULES
    src/modules/osm_map_screen.cpp
    src/modules/signal_screen.cpp
    src/modules/sonar_screen.cpp
    src/modules/waterfall_screen.cpp
    src/modules/attitude_screen.cpp
    src/modules/car_dashboard_screen.cpp
    src/modules/bpmn_screen.cpp
    src/modules/plot_screen.cpp
)

if (WIN32)
    list(APPEND GUIKIT_SHOWROOM_SOURCES
        resources/guikit_showroom.rc
    )
endif()

# 1. Primary Native Target: guikit_showroom (Win32 / X11 / Wayland / Android NDK / WebGL2 — zero SDL3, zero ThorVG)
if (TARGET guikit::native)
    guikit_add_app(guikit_showroom ${GUIKIT_SHOWROOM_SOURCES})
    if (NOT ANDROID)
        set_target_properties(guikit_showroom PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
        )
    endif()
    target_include_directories(guikit_showroom PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
    target_compile_definitions(guikit_showroom PRIVATE
        GUIKIT_SHOWROOM_USE_NATIVE=1
    )
    target_link_libraries(guikit_showroom PRIVATE
        guikit::guikit
        guikit::native
        guikit::geo
        guikit::signal
        guikit::cockpit
        guikit::diagram
        guikit::plot
    )
    if (TARGET guikit::text)
        target_link_libraries(guikit_showroom PRIVATE guikit::text)
    endif()
    guikit_embed_assets(guikit_showroom
        ASSETS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        NAMESPACE "guikit::showroom"
        REGISTER_FUNCTION "RegisterShowroomEmbeddedAssets"
    )
    guikit_enforce_guidelines(guikit_showroom
        HEADERS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
    if (EMSCRIPTEN)
        set_target_properties(guikit_showroom PROPERTIES SUFFIX ".html")
        target_link_options(guikit_showroom PRIVATE
            "-Oz"
            "-flto"
            "-sSTACK_SIZE=1048576"
            "-Wl,--stack-first"
            "-sALLOW_MEMORY_GROWTH=1"
            "-sINITIAL_MEMORY=33554432"
            "-sMAX_WEBGL_VERSION=2"
            "-sMIN_WEBGL_VERSION=2"
            "-sEXIT_RUNTIME=0"
            "--shell-file" "${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html"
        )
    endif()
endif()

# 2. Optional SDL3 + ThorVG Target: guikit_showroom_sdl
if (TARGET guikit::backend_sdl3)
    guikit_add_app(guikit_showroom_sdl ${GUIKIT_SHOWROOM_SOURCES})
    if (NOT ANDROID)
        set_target_properties(guikit_showroom_sdl PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
        )
    endif()
    target_include_directories(guikit_showroom_sdl PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
    target_link_libraries(guikit_showroom_sdl PRIVATE
        guikit::all
    )
    guikit_embed_assets(guikit_showroom_sdl
        ASSETS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        NAMESPACE "guikit::showroom"
        REGISTER_FUNCTION "RegisterShowroomEmbeddedAssets"
    )
    guikit_enforce_guidelines(guikit_showroom_sdl)
    if (EMSCRIPTEN)
        set_target_properties(guikit_showroom_sdl PROPERTIES SUFFIX ".html")
        target_link_options(guikit_showroom_sdl PRIVATE
            "-Oz"
            "-flto"
            "-sSTACK_SIZE=1048576"
            "-Wl,--stack-first"
            "-sALLOW_MEMORY_GROWTH=1"
            "-sINITIAL_MEMORY=67108864"
            "-sMAX_WEBGL_VERSION=2"
            "-sMIN_WEBGL_VERSION=1"
            "-sEXIT_RUNTIME=0"
            "--shell-file" "${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html"
        )
    endif()
endif()

# 3. Freestanding Bare-Metal Target: guikit_showroom_bare (AArch64 QEMU virt / x86_64 UEFI OVMF)
if (TARGET guikit::bare AND COMMAND guikit_add_bare_app AND (KEEL_FREESTANDING OR CMAKE_SYSTEM_NAME STREQUAL "Generic"))
    set(_SHOWROOM_GEN_ASSETS_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/../guikit/cmake/GenerateEmbeddedAssets.cmake")
    set(_SHOWROOM_BARE_ASSET_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/guikit_showroom_bare_embedded_assets.cpp")
    file(GLOB_RECURSE _SHOWROOM_BARE_ASSETS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/*")
    add_custom_command(
        OUTPUT "${_SHOWROOM_BARE_ASSET_CPP}"
        COMMAND "${CMAKE_COMMAND}"
            "-DASSET_MODE=APP"
            "-DASSETS_DIR=${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "-DOUTPUT_FILE=${_SHOWROOM_BARE_ASSET_CPP}"
            "-DNAMESPACE=guikit::showroom"
            "-DREGISTER_FUNCTION=RegisterShowroomEmbeddedAssets"
            -P "${_SHOWROOM_GEN_ASSETS_SCRIPT}"
        DEPENDS "${_SHOWROOM_GEN_ASSETS_SCRIPT}" ${_SHOWROOM_BARE_ASSETS}
        COMMENT "Embedding showroom assets for guikit_showroom_bare"
        VERBATIM
    )
    set(_SHOWROOM_BARE_LIBS
        guikit::guikit
        guikit::bare
        guikit::geo
        guikit::signal
        guikit::cockpit
        guikit::diagram
        guikit::plot
    )
    if (TARGET guikit::text)
        list(APPEND _SHOWROOM_BARE_LIBS guikit::text)
    endif()
    guikit_add_bare_app(guikit_showroom_bare
        OUTPUT_NAME "guikit_showroom_bare"
        SOURCES
            ${GUIKIT_SHOWROOM_SOURCES}
            "${_SHOWROOM_BARE_ASSET_CPP}"
        INCLUDE_DIRS
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
        COMPILE_DEFINITIONS
            GUIKIT_SHOWROOM_USE_BARE=1
        LIBRARIES
            ${_SHOWROOM_BARE_LIBS}
    )
endif()
