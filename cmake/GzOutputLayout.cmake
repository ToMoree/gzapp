function(gzapp_configure_output_layout)
    if(ANDROID)
        # Qt Creator and androiddeployqt expect the application library,
        # deployment settings and APK staging directory to remain together in
        # the target build tree. Relocating the .so breaks deploy and run.
        set(GZAPP_PLATFORM_OUTPUT_DIRECTORY
            "${CMAKE_BINARY_DIR}"
            PARENT_SCOPE
        )
        message(STATUS "gz_app Android output: Qt default build directory")
        return()
    endif()

    if(WIN32 AND MSVC)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(platform_directory "windows-msvc-x64")
        else()
            set(platform_directory "windows-msvc-x86")
        endif()
    elseif(WIN32)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(platform_directory "windows-${CMAKE_CXX_COMPILER_ID}-x64")
        else()
            set(platform_directory "windows-${CMAKE_CXX_COMPILER_ID}-x86")
        endif()
        string(TOLOWER "${platform_directory}" platform_directory)
    elseif(APPLE)
        set(platform_directory "macos-${CMAKE_SYSTEM_PROCESSOR}")
    else()
        set(platform_directory "linux-${CMAKE_SYSTEM_PROCESSOR}")
    endif()

    get_filename_component(
        project_root
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/.."
        ABSOLUTE
    )
    set(platform_output_directory "${project_root}/bin/${platform_directory}")
    if(CMAKE_CONFIGURATION_TYPES)
        set(configuration_directory "$<LOWER_CASE:$<CONFIG>>")
    else()
        if(CMAKE_BUILD_TYPE)
            string(TOLOWER "${CMAKE_BUILD_TYPE}" configuration_directory)
        else()
            set(configuration_directory "debug")
        endif()
    endif()
    set(configuration_output_directory
        "${platform_output_directory}/${configuration_directory}"
    )

    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY
        "${configuration_output_directory}"
        PARENT_SCOPE
    )
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY
        "${configuration_output_directory}"
        PARENT_SCOPE
    )
    set(GZAPP_PLATFORM_OUTPUT_DIRECTORY
        "${platform_output_directory}"
        PARENT_SCOPE
    )

    message(STATUS "gz_app binary output: ${platform_output_directory}/<configuration>")
endfunction()
