qt_add_library(gz_presentation_model STATIC
    homemodel.cpp
    homemodel.h
    patternlibraryfiltermodel.cpp
    patternlibraryfiltermodel.h
    patterneditormodel.cpp
    patterneditormodel.h
    patternsummarylistmodel.cpp
    patternsummarylistmodel.h
    patternstructurelistmodel.cpp
    patternstructurelistmodel.h
    projectexecutionmodel.cpp
    projectexecutionmodel.h
    projectsteplistmodel.cpp
    projectsteplistmodel.h
    projectsummarylistmodel.cpp
    projectsummarylistmodel.h
    textimportmodel.cpp
    textimportmodel.h
    textparseissuelistmodel.cpp
    textparseissuelistmodel.h
)

target_include_directories(gz_presentation_model PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_link_libraries(gz_presentation_model PUBLIC
    gz_application
    Qt6::Core
)

if(MSVC)
    target_compile_options(gz_presentation_model PRIVATE /W4 /permissive-)
else()
    target_compile_options(gz_presentation_model PRIVATE -Wall -Wextra -Wpedantic)
endif()
