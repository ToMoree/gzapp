qt_add_library(database_sp_call STATIC
    activeprojectrepository.cpp
    activeprojectrepository.h
    completionsummaryrepository.cpp
    completionsummaryrepository.h
    imageassetrepository.cpp
    imageassetrepository.h
    patternrepository.cpp
    patternrepository.h
)

target_include_directories(database_sp_call PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_link_libraries(database_sp_call PUBLIC
    database_base
    gz_domain
    Qt6::Core
    Qt6::Sql
)

if(MSVC)
    target_compile_options(database_sp_call PRIVATE /W4 /permissive-)
else()
    target_compile_options(database_sp_call PRIVATE -Wall -Wextra -Wpedantic)
endif()
