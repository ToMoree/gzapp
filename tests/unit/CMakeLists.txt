function(gzapp_add_domain_test target source)
    add_executable(${target} ${source})
    target_link_libraries(${target} PRIVATE
        gz_domain
        Qt6::Test
    )

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
        TIMEOUT 10
    )
endfunction()

gzapp_add_domain_test(domain_patternvalidator_tests patternvalidatortest.cpp)
gzapp_add_domain_test(domain_progressnavigator_tests progressnavigatortest.cpp)
gzapp_add_domain_test(domain_patternsnapshotjson_tests patternsnapshotjsontest.cpp)

add_executable(application_service_tests applicationservicetest.cpp)
target_link_libraries(application_service_tests PRIVATE
    gz_application
    Qt6::Test
)
if(MSVC)
    target_compile_options(application_service_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(application_service_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME application_service_tests COMMAND application_service_tests)
set_tests_properties(application_service_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    TIMEOUT 10
)

add_executable(project_execution_model_tests projectexecutionmodeltest.cpp)
target_link_libraries(project_execution_model_tests PRIVATE
    gz_presentation_model
    Qt6::Test
)
if(MSVC)
    target_compile_options(project_execution_model_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(project_execution_model_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME project_execution_model_tests COMMAND project_execution_model_tests)
set_tests_properties(project_execution_model_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    TIMEOUT 10
)

add_executable(home_model_tests homemodeltest.cpp)
target_link_libraries(home_model_tests PRIVATE
    gz_presentation_model
    Qt6::Test
)
if(MSVC)
    target_compile_options(home_model_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(home_model_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME home_model_tests COMMAND home_model_tests)
set_tests_properties(home_model_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    TIMEOUT 10
)

add_executable(pattern_editor_model_tests patterneditormodeltest.cpp)
target_link_libraries(pattern_editor_model_tests PRIVATE
    gz_presentation_model
    Qt6::Test
)
if(MSVC)
    target_compile_options(pattern_editor_model_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(pattern_editor_model_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME pattern_editor_model_tests COMMAND pattern_editor_model_tests)
set_tests_properties(pattern_editor_model_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    TIMEOUT 10
)

add_executable(text_import_model_tests textimportmodeltest.cpp)
target_link_libraries(text_import_model_tests PRIVATE
    gz_presentation_model
    Qt6::Test
)
if(MSVC)
    target_compile_options(text_import_model_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(text_import_model_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME text_import_model_tests COMMAND text_import_model_tests)
set_tests_properties(text_import_model_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    TIMEOUT 10
)

add_executable(home_viewmodel_tests homeviewmodeltest.cpp)
target_link_libraries(home_viewmodel_tests PRIVATE
    gz_presentation_viewmodel
    Qt6::Test
)
if(MSVC)
    target_compile_options(home_viewmodel_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(home_viewmodel_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME home_viewmodel_tests COMMAND home_viewmodel_tests)
set_tests_properties(home_viewmodel_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    TIMEOUT 10
)

add_executable(workflow_viewmodel_tests workflowviewmodeltest.cpp)
target_link_libraries(workflow_viewmodel_tests PRIVATE
    gz_presentation_viewmodel
    Qt6::Test
)
if(MSVC)
    target_compile_options(workflow_viewmodel_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(workflow_viewmodel_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME workflow_viewmodel_tests COMMAND workflow_viewmodel_tests)
set_tests_properties(workflow_viewmodel_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
    TIMEOUT 10
)
