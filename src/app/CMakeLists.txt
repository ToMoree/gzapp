qt_add_executable(gz_app
    main.cpp
)

set_source_files_properties(
    "${PROJECT_SOURCE_DIR}/qml/Main.qml"
    PROPERTIES QT_RESOURCE_ALIAS Main.qml
)

set_source_files_properties(
    "${PROJECT_SOURCE_DIR}/qml/components/AppTheme.qml"
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

set(gz_app_qml_files
    "${PROJECT_SOURCE_DIR}/qml/components/AppTheme.qml"
    "${PROJECT_SOURCE_DIR}/qml/components/ErrorBanner.qml"
    "${PROJECT_SOURCE_DIR}/qml/components/ImageCropper.qml"
    "${PROJECT_SOURCE_DIR}/qml/components/PageTitle.qml"
    "${PROJECT_SOURCE_DIR}/qml/components/PrimaryButton.qml"
    "${PROJECT_SOURCE_DIR}/qml/components/SoftButton.qml"
    "${PROJECT_SOURCE_DIR}/qml/components/SoftCard.qml"
    "${PROJECT_SOURCE_DIR}/qml/dialogs/ConfirmActionDialog.qml"
    "${PROJECT_SOURCE_DIR}/qml/pages/HomePage.qml"
    "${PROJECT_SOURCE_DIR}/qml/pages/ImageRecognitionPage.qml"
    "${PROJECT_SOURCE_DIR}/qml/pages/NewPatternPage.qml"
    "${PROJECT_SOURCE_DIR}/qml/pages/PatternEditorPage.qml"
    "${PROJECT_SOURCE_DIR}/qml/pages/ProjectPage.qml"
    "${PROJECT_SOURCE_DIR}/qml/pages/TextImportPage.qml"
)

foreach(qml_file IN LISTS gz_app_qml_files)
    file(RELATIVE_PATH qml_alias "${PROJECT_SOURCE_DIR}/qml" "${qml_file}")
    set_source_files_properties("${qml_file}" PROPERTIES QT_RESOURCE_ALIAS "${qml_alias}")
endforeach()

qt_add_qml_module(gz_app
    URI GzApp
    VERSION 1.0
    QML_FILES
        "${PROJECT_SOURCE_DIR}/qml/Main.qml"
        ${gz_app_qml_files}
    SOURCES
        appcontroller.cpp
        appcontroller.h
        qmltypes.h
)

target_link_libraries(gz_app PRIVATE
    database_migration
    gz_presentation_viewmodel
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

set_target_properties(gz_app PROPERTIES
    WIN32_EXECUTABLE TRUE
)

if(ANDROID)
    set_target_properties(gz_app PROPERTIES
        QT_ANDROID_APP_NAME "钩织进度"
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 36
        QT_ANDROID_COMPILE_SDK_VERSION 36
        QT_ANDROID_PACKAGE_NAME "com.tomoree.gzapp"
        QT_ANDROID_PACKAGE_SOURCE_DIR "${PROJECT_SOURCE_DIR}/android"
        QT_ANDROID_ABIS "arm64-v8a"
    )
endif()

if(BUILD_TESTING AND NOT ANDROID)
    add_test(NAME gz_app_qml_smoke
        COMMAND gz_app
            --qml-smoke
            --database-path "$<TARGET_FILE_DIR:gz_app>/gz_app_qml_smoke.sqlite"
    )
    set_tests_properties(gz_app_qml_smoke PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
        ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
        TIMEOUT 30
    )
endif()

if(MSVC)
    target_compile_options(gz_app PRIVATE /W4 /permissive-)
else()
    target_compile_options(gz_app PRIVATE -Wall -Wextra -Wpedantic)
endif()
