cmake_minimum_required(VERSION 3.22)

project(gz_app VERSION 0.1 LANGUAGES CXX)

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

include(cmake/GzOutputLayout.cmake)
gzapp_configure_output_layout()

include(CTest)

option(GZAPP_BUILD_DB_EXAMPLE "Build the database base QML example" ON)

add_subdirectory(src/domain)
add_subdirectory(src/recognition)
add_subdirectory(src/database/base)
add_subdirectory(src/database/migration)
add_subdirectory(src/database/sp_call)
add_subdirectory(src/application)
add_subdirectory(src/presentation/model)
add_subdirectory(src/presentation/viewmodel)
add_subdirectory(src/app)

if(GZAPP_BUILD_DB_EXAMPLE)
    add_subdirectory(src/examples/db_example)
endif()

if(BUILD_TESTING AND NOT ANDROID)
    find_package(Qt6 6.10.3 REQUIRED COMPONENTS Test)
    add_subdirectory(tests/unit)
    add_subdirectory(tests/integration)
endif()
