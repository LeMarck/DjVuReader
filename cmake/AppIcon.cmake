function(reader_app_icon target)
    set(assets "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    if(APPLE AND NOT IOS)
        # Modern macOS uses the layered Icon Composer catalog. Keep an ICNS
        # fallback for older Xcode versions and command-line-only installations.
        set(icon "${assets}/DjVuReader.icns")
        execute_process(COMMAND xcrun xcodebuild -version OUTPUT_VARIABLE version ERROR_QUIET)
        if(version MATCHES "Xcode ([0-9]+)" AND CMAKE_MATCH_1 GREATER_EQUAL 26)
            set(out "${CMAKE_CURRENT_BINARY_DIR}/reader-icon")
            file(MAKE_DIRECTORY "${out}")
            set(icon "${out}/DjVuReader.icns")
            set(catalog "${out}/Assets.car")
            set(source "${assets}/DjVuReader.icon")
            file(GLOB_RECURSE layers CONFIGURE_DEPENDS "${source}/*")
            add_custom_command(OUTPUT "${icon}" "${catalog}"
                COMMAND xcrun actool --compile "${out}" --platform macosx
                    --minimum-deployment-target 12.0 --app-icon DjVuReader
                    --output-partial-info-plist "${out}/partial.plist" "${source}"
                DEPENDS ${layers} VERBATIM)
            set_source_files_properties("${catalog}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
            target_sources(${target} PRIVATE "${catalog}")
            get_target_property(plist ${target} MACOSX_BUNDLE_INFO_PLIST)
            if(NOT plist)
                set(plist "${CMAKE_ROOT}/Modules/MacOSXBundleInfo.plist.in")
            endif()
            file(READ "${plist}" template)
            string(REPLACE "<key>CFBundleIconFile</key>"
                "<key>CFBundleIconName</key><string>DjVuReader</string>
    <key>CFBundleIconFile</key>"
                template "${template}")
            file(WRITE "${out}/Info.plist.in" "${template}")
            set_property(TARGET ${target} PROPERTY MACOSX_BUNDLE_INFO_PLIST "${out}/Info.plist.in")
        endif()
        set_source_files_properties("${icon}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
        target_sources(${target} PRIVATE "${icon}")
        set_property(TARGET ${target} PROPERTY MACOSX_BUNDLE_ICON_FILE DjVuReader.icns)
    elseif(WIN32)
        target_sources(${target} PRIVATE "${assets}/DjVuReader.rc")
        target_include_directories(${target} PRIVATE "${assets}")
        set_source_files_properties("${assets}/DjVuReader.rc" PROPERTIES OBJECT_DEPENDS "${assets}/DjVuReader.ico")
    elseif(ANDROID)
        include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/AndroidIcon.cmake")
        reader_android_icon(${target})
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        install(FILES "${assets}/org.openreader.djvu.desktop" DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
        install(FILES "${assets}/DjVuReader.png"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps"
            RENAME org.openreader.djvu.png)
    endif()
endfunction()
