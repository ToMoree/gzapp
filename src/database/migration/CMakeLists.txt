qt_add_library(database_migration STATIC
    migrationmanager.cpp
    migrationmanager.h
)

set_source_files_properties(migrations/001_initial.sql PROPERTIES
    QT_RESOURCE_ALIAS "001_initial.sql")
set_source_files_properties(migrations/002_step_execution_state.sql PROPERTIES
    QT_RESOURCE_ALIAS "002_step_execution_state.sql")
set_source_files_properties(migrations/003_pattern_metadata_and_projects.sql PROPERTIES
    QT_RESOURCE_ALIAS "003_pattern_metadata_and_projects.sql")
qt_add_resources(database_migration migration_resources
    PREFIX "/gzapp/database/migrations"
    FILES
        migrations/001_initial.sql
        migrations/002_step_execution_state.sql
        migrations/003_pattern_metadata_and_projects.sql
)

target_include_directories(database_migration PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_link_libraries(database_migration PUBLIC
    database_base
    Qt6::Core
    Qt6::Sql
)

if(MSVC)
    target_compile_options(database_migration PRIVATE /W4 /permissive-)
else()
    target_compile_options(database_migration PRIVATE -Wall -Wextra -Wpedantic)
endif()
