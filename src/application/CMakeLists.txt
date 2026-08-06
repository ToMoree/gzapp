qt_add_library(gz_application STATIC
    patternservice.cpp
    patternservice.h
    projectservice.cpp
    projectservice.h
    textpatternparser.cpp
    textpatternparser.h
)

target_include_directories(gz_application PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/.."
)

target_link_libraries(gz_application PUBLIC
    database_sp_call
    gz_domain
    Qt6::Core
)

if(MSVC)
    target_compile_options(gz_application PRIVATE /W4 /permissive-)
else()
    target_compile_options(gz_application PRIVATE -Wall -Wextra -Wpedantic)
endif()
