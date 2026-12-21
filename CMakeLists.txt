cmake_minimum_required(VERSION 3.21)
project(dreamlight-remap VERSION 3.2.0 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Les deux interfaces dessinent dans le même tampon Cairo et embarquent les PNG.
configure_file(cmake/illustration.S.in illustration.S @ONLY)
set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/illustration.S PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/vallee.png;${CMAKE_CURRENT_SOURCE_DIR}/assets/baie.png")
add_executable(dreamlight-remap
    ${CMAKE_CURRENT_BINARY_DIR}/illustration.S
    src/config.cpp
    src/gui.cpp
    src/ui/garden.cpp
    src/ui/cove.cpp
)
target_include_directories(dreamlight-remap PRIVATE src)
target_compile_definitions(dreamlight-remap PRIVATE DREAMLIGHT_VERSION="${PROJECT_VERSION}")
target_compile_options(dreamlight-remap PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra>")

if(WIN32)
    if(NOT MINGW)
        message(FATAL_ERROR "Utiliser MinGW-w64 (MSYS2 UCRT64) pour compiler sous Windows.")
    endif()
    find_path(CAIRO_INCLUDE_DIR cairo/cairo.h REQUIRED)
    find_library(CAIRO_LIBRARY cairo REQUIRED)
    add_library(win-input STATIC src/win32/input.cpp src/win32/remapper.cpp)
    target_include_directories(win-input PUBLIC src)
    target_compile_definitions(win-input PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
    target_compile_options(win-input PRIVATE -Wall -Wextra)
    target_link_libraries(win-input PUBLIC user32)

    # Les ressources Windows et NSIS exigent quatre composantes numériques.
    set(WIN_VERSION "${PROJECT_VERSION}.0")
    string(REPLACE "." "," WIN_VERSION_RC "${WIN_VERSION}")
    configure_file(src/win32/version.rc.in version.rc @ONLY)
    target_sources(dreamlight-remap PRIVATE src/win32/main.cpp src/ui/window_win32.cpp
                   "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
    target_include_directories(dreamlight-remap PRIVATE ${CAIRO_INCLUDE_DIR})
    target_link_libraries(dreamlight-remap PRIVATE win-input gdi32 ${CAIRO_LIBRARY})
    target_link_options(dreamlight-remap PRIVATE -municode)
    set_target_properties(dreamlight-remap PROPERTIES WIN32_EXECUTABLE TRUE)
    install(TARGETS dreamlight-remap RUNTIME DESTINATION .)
    get_filename_component(MINGW_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(CAIRO_PREFIX "${CAIRO_INCLUDE_DIR}" DIRECTORY)
    configure_file(cmake/WindowsRuntime.cmake.in WindowsRuntime.cmake @ONLY)
    install(SCRIPT "${CMAKE_CURRENT_BINARY_DIR}/WindowsRuntime.cmake")
    install(FILES LICENSE README.md README.fr.md DESTINATION .)
    install(DIRECTORY docs/images DESTINATION docs FILES_MATCHING PATTERN "mappings*.webp")
    install(DIRECTORY LICENSES DESTINATION .)
    foreach(dep brotli bzip2 cairo expat fontconfig freetype gcc-libs gettext-runtime glib2 graphite2
                harfbuzz libgcc libiconv libpng libstdc++ libwinpthread pcre2 pixman winpthreads zlib)
        install(DIRECTORY "${CAIRO_PREFIX}/share/licenses/${dep}" DESTINATION third-party-licenses OPTIONAL)
    endforeach()

    find_program(MAKENSIS makensis)
    if(MAKENSIS)
        configure_file(installer/setup.nsi.in setup.nsi @ONLY)
        add_custom_target(setup
            COMMAND ${CMAKE_COMMAND} -E rm -rf "${CMAKE_CURRENT_BINARY_DIR}/portable"
            COMMAND ${CMAKE_COMMAND} --install . --prefix "${CMAKE_CURRENT_BINARY_DIR}/portable"
            COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_SOURCE_DIR}/installer/manifest.cmake"
            COMMAND "${MAKENSIS}" -V2 setup.nsi
            BYPRODUCTS setup.exe uninstall-files.nsh
            DEPENDS dreamlight-remap VERBATIM)
    endif()
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(FOCUS REQUIRED IMPORTED_TARGET xcb wayland-client)
    pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
    find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)
    set(_proto ${CMAKE_CURRENT_SOURCE_DIR}/third_party/wlr-protocols/wlr-foreign-toplevel-management-unstable-v1.xml)
    add_custom_command(
        OUTPUT toplevel-client.h toplevel-protocol.c
        COMMAND ${WAYLAND_SCANNER} client-header ${_proto} toplevel-client.h
        COMMAND ${WAYLAND_SCANNER} private-code ${_proto} toplevel-protocol.c
        DEPENDS ${_proto} VERBATIM)
    add_library(window-focus STATIC src/window_focus.cpp toplevel-client.h toplevel-protocol.c)
    target_include_directories(window-focus PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
    target_link_libraries(window-focus PUBLIC PkgConfig::FOCUS)
    target_compile_options(window-focus PRIVATE -Wall -Wextra)

    target_sources(dreamlight-remap PRIVATE src/main.cpp src/remapper.cpp src/ui/window_x11.cpp)
    target_link_libraries(dreamlight-remap PRIVATE window-focus PkgConfig::CAIRO)
    install(TARGETS dreamlight-remap RUNTIME DESTINATION bin)
    install(FILES dreamlight-remap.desktop DESTINATION share/applications)
    install(FILES assets/dreamlight-remap.svg DESTINATION share/icons/hicolor/scalable/apps)

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
        add_custom_target(appimage
            COMMAND ${CMAKE_COMMAND} "-DEXECUTABLE=$<TARGET_FILE:dreamlight-remap>" "-DVERSION=${PROJECT_VERSION}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/AppImage.cmake"
            BYPRODUCTS dreamlight-remap-x86_64.AppImage
            DEPENDS dreamlight-remap VERBATIM)
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(input-test tests/input.cpp src/config.cpp)
    target_include_directories(input-test PRIVATE src)
    add_test(NAME input COMMAND input-test)
    add_test(NAME version COMMAND dreamlight-remap --version)
    set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "Dreamlight Remap ${PROJECT_VERSION}")
    add_test(NAME render-themes COMMAND dreamlight-remap --screen themes --screenshot themes.ppm)
    if(WIN32)
        target_sources(input-test PRIVATE tests/win32.cpp src/ui/window_win32.cpp)
        target_link_libraries(input-test PRIVATE win-input shell32 gdi32)
        add_test(NAME launch-win32 COMMAND dreamlight-remap run $<TARGET_FILE_NAME:input-test> --window)
        set_tests_properties(launch-win32 PROPERTIES TIMEOUT 30
            ENVIRONMENT "APPDATA=${CMAKE_CURRENT_BINARY_DIR}/Testing")
    else()
        target_link_libraries(input-test PRIVATE window-focus)
        add_test(NAME language COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/language.sh $<TARGET_FILE:dreamlight-remap>)
        find_program(XVFB_RUN xvfb-run)
        if(XVFB_RUN)
            add_test(NAME focus-x11 COMMAND ${CMAKE_COMMAND} -E env --unset=WAYLAND_DISPLAY
                XDG_STATE_HOME=${CMAKE_CURRENT_BINARY_DIR}/Testing
                ${XVFB_RUN} -a $<TARGET_FILE:input-test> --x11)
            find_program(XDOTOOL xdotool)
            if(XDOTOOL)
                add_test(NAME themes COMMAND ${XVFB_RUN} -a -s "-screen 0 1280x900x24"
                    ${CMAKE_CURRENT_SOURCE_DIR}/tests/themes.sh $<TARGET_FILE:dreamlight-remap>)
                set_tests_properties(themes PROPERTIES TIMEOUT 20)
            endif()
        endif()
    endif()
endif()
