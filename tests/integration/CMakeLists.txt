add_executable(database_repository_tests
    databaserepositorytest.cpp
)

target_link_libraries(database_repository_tests PRIVATE
    database_migration
    database_sp_call
    gz_domain
    gz_application
    Qt6::Sql
    Qt6::Test
)

if(MSVC)
    target_compile_options(database_repository_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(database_repository_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME database_repository_tests COMMAND database_repository_tests)
set_tests_properties(database_repository_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    TIMEOUT 20
)

add_executable(database_base_tests
    databasebasetest.cpp
)

target_link_libraries(database_base_tests PRIVATE
    database_base
    Qt6::Sql
    Qt6::Test
)

if(MSVC)
    target_compile_options(database_base_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(database_base_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME database_base_tests COMMAND database_base_tests)
set_tests_properties(database_base_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    TIMEOUT 20
)
