cmake_minimum_required(VERSION 3.21)
get_filename_component(source "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(appdir "${CMAKE_CURRENT_BINARY_DIR}/DreamlightRemap.AppDir")
set(output "${CMAKE_CURRENT_BINARY_DIR}/dreamlight-remap-x86_64.AppImage")
set(tools "${CMAKE_CURRENT_BINARY_DIR}/appimage-tools")

# Téléchargements vérifiés et mis en cache, uniquement pour la cible appimage.
file(MAKE_DIRECTORY "${tools}")
file(DOWNLOAD
    "https://github.com/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1/linuxdeploy-x86_64.AppImage"
    "${tools}/linuxdeploy"
    EXPECTED_HASH SHA256=c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d
    TLS_VERIFY ON)
file(DOWNLOAD
    "https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64"
    "${tools}/runtime-x86_64"
    EXPECTED_HASH SHA256=2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d
    TLS_VERIFY ON)
file(CHMOD "${tools}/linuxdeploy" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)

file(REMOVE_RECURSE "${appdir}")
file(COPY "${source}/LICENSE" "${source}/LICENSES" "${source}/appimage/runtime.LICENSE"
          "${source}/README.md" "${source}/README.fr.md" DESTINATION "${appdir}/usr/share/doc/dreamlight-remap")
file(COPY "${source}/docs/images" DESTINATION "${appdir}/usr/share/doc/dreamlight-remap/docs"
     FILES_MATCHING PATTERN "mappings*.webp")
file(COPY "${source}/data/" DESTINATION "${appdir}/usr/share/dreamlight-remap")
# linuxdeploy exclut ces bibliothèques par défaut. Même sur un bureau X11 seul,
# le chargeur a besoin des deux fichiers, avec leur nom de version exact.
file(GET_RUNTIME_DEPENDENCIES EXECUTABLES "${EXECUTABLE}"
    RESOLVED_DEPENDENCIES_VAR focus_libraries
    PRE_INCLUDE_REGEXES "^lib(xcb|wayland-client)[.]so[.]"
    PRE_EXCLUDE_REGEXES ".*")
foreach(library IN LISTS focus_libraries)
    list(APPEND extra_libraries --library "${library}")
endforeach()
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env APPIMAGE_EXTRACT_AND_RUN=1 NO_STRIP=1 ARCH=x86_64
        "LDAI_RUNTIME_FILE=${tools}/runtime-x86_64" "LDAI_OUTPUT=${output}" "LINUXDEPLOY_OUTPUT_VERSION=${VERSION}"
        "${tools}/linuxdeploy" --appdir "${appdir}" --executable "${EXECUTABLE}" ${extra_libraries}
        --desktop-file "${source}/dreamlight-remap.desktop" --icon-file "${source}/assets/dreamlight-remap.svg"
        --custom-apprun "${source}/appimage/AppRun" --output appimage
    COMMAND_ERROR_IS_FATAL ANY)
