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
