cmake_minimum_required(VERSION 3.21)
project(dreamlight-remap VERSION 3.1.1 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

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

# Fenêtre X11 sur le socket, dessin dans un tampon logiciel.
configure_file(cmake/illustration.S.in illustration.S @ONLY)
set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/illustration.S PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/vallee.png;${CMAKE_CURRENT_SOURCE_DIR}/assets/baie.png")
add_executable(dreamlight-remap
    ${CMAKE_CURRENT_BINARY_DIR}/illustration.S
    src/main.cpp
    src/config.cpp
    src/remapper.cpp
    src/gui.cpp
    src/ui/window_x11.cpp
    src/ui/garden.cpp
    src/ui/cove.cpp
)
target_include_directories(dreamlight-remap PRIVATE src)
target_link_libraries(dreamlight-remap PRIVATE window-focus PkgConfig::CAIRO)
target_compile_options(dreamlight-remap PRIVATE -Wall -Wextra)

install(TARGETS dreamlight-remap RUNTIME DESTINATION bin)
install(FILES dreamlight-remap.desktop DESTINATION share/applications)

include(CTest)
if(BUILD_TESTING)
    add_executable(input-test tests/input.cpp src/config.cpp)
    target_include_directories(input-test PRIVATE src)
    target_link_libraries(input-test PRIVATE window-focus)
    add_test(NAME input COMMAND input-test)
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
