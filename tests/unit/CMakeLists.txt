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
