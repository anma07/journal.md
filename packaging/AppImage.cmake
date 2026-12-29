if(Qt6_VERSION VERSION_LESS 6.10)
    message(FATAL_ERROR "AppImage packaging needs Qt 6.10 or newer for plugin selection.")
endif()

# Use the host's glibc and graphics drivers. Bundle Qt, QML and the app's
# other runtime dependencies even when Qt itself lives in /usr/lib64.
qt_generate_deploy_qml_app_script(
    TARGET journal
    OUTPUT_SCRIPT deploy_journal
    NO_TRANSLATIONS
    EXCLUDE_PLUGIN_TYPES imageformats platformthemes styles qmltooling egldeviceintegrations
    INCLUDE_PLUGINS qwayland qxcb qoffscreen qsvgicon qsvg qgif qjpeg qwebp
    POST_EXCLUDE_REGEXES
        "/ld-linux" "/libc[.]so" "/libm[.]so" "/libpthread[.]so" "/libdl[.]so"
        "/librt[.]so" "/libresolv[.]so" "/libGL" "/libEGL" "/libOpenGL"
)
install(CODE "set(CMAKE_POLICY_DEFAULT_CMP0207 NEW)")
install(SCRIPT ${deploy_journal})
