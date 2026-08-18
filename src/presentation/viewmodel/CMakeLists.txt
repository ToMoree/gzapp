qt_add_library(gz_presentation_viewmodel STATIC
    completionhistoryviewmodel.cpp
    completionhistoryviewmodel.h
    completionsummarylistmodel.cpp
    completionsummarylistmodel.h
    imagerecognitionviewmodel.cpp
    imagerecognitionviewmodel.h
    homeviewmodel.cpp
    homeviewmodel.h
    patterneditorviewmodel.cpp
    patterneditorviewmodel.h
    projectexecutionviewmodel.cpp
    projectexecutionviewmodel.h
    textimportviewmodel.cpp
    textimportviewmodel.h
)

target_include_directories(gz_presentation_viewmodel PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_link_libraries(gz_presentation_viewmodel PUBLIC
    gz_presentation_model
    Qt6::Core
    Qt6::Concurrent
    Qt6::Qml
)

if(MSVC)
    target_compile_options(gz_presentation_viewmodel PRIVATE /W4 /permissive-)
else()
    target_compile_options(gz_presentation_viewmodel PRIVATE -Wall -Wextra -Wpedantic)
endif()
