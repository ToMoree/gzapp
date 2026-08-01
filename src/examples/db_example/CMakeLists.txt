cmake_minimum_required(VERSION 3.22)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(gz_database_example VERSION 0.1 LANGUAGES CXX)

    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    find_package(Qt6 6.10.3 REQUIRED COMPONENTS
        Core
        Concurrent
        Gui
        Qml
        Quick
        QuickControls2
        Sql
    )

    qt_standard_project_setup(REQUIRES 6.10)

    include("${CMAKE_CURRENT_SOURCE_DIR}/../../../cmake/GzOutputLayout.cmake")
    gzapp_configure_output_layout()

    include(CTest)
endif()

if(NOT TARGET database_base)
    add_subdirectory(
        ../../database/base
        "${CMAKE_CURRENT_BINARY_DIR}/database_base"
    )
endif()

qt_add_executable(db_example
    main.cpp
)

qt_add_qml_module(db_example
    URI GzApp.DbExample
    VERSION 1.0
    QML_FILES
        Main.qml
    SOURCES
        demorunner.cpp
        demorunner.h
)

target_link_libraries(db_example PRIVATE
    database_base
    Qt6::Concurrent
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

set_target_properties(db_example PROPERTIES WIN32_EXECUTABLE FALSE)

if(BUILD_TESTING)
    add_test(NAME db_example_headless
        COMMAND db_example
            --headless
            --database-path "$<TARGET_FILE_DIR:db_example>/db_example_headless_test.sqlite"
    )
    add_test(NAME db_example_qml_smoke
        COMMAND db_example
            --qml-smoke
            --database-path "$<TARGET_FILE_DIR:db_example>/db_example_qml_smoke_test.sqlite"
    )
    set_tests_properties(
        db_example_headless
        db_example_qml_smoke
        PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
            ENVIRONMENT_MODIFICATION
                "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
            TIMEOUT 30
    )
endif()

if(MSVC)
    target_compile_options(db_example PRIVATE /W4 /permissive-)
else()
    target_compile_options(db_example PRIVATE -Wall -Wextra -Wpedantic)
endif()
