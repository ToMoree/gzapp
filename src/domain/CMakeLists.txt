add_library(gz_domain STATIC
    activeproject.cpp
    activeproject.h
    completionsummary.h
    imagecard.h
    imageasset.h
    pattern.h
    patternsnapshotjson.cpp
    patternsnapshotjson.h
    patternvalidator.cpp
    patternvalidator.h
    progressnavigator.cpp
    progressnavigator.h
    projectprogress.h
    recognizedtext.h
    round.h
    step.h
    stepexecutionstate.h
    validationresult.cpp
    validationresult.h
)

target_include_directories(gz_domain PUBLIC
    ${PROJECT_SOURCE_DIR}/src
)

target_link_libraries(gz_domain PUBLIC
    Qt6::Core
)

if(MSVC)
    target_compile_options(gz_domain PRIVATE /W4 /permissive-)
else()
    target_compile_options(gz_domain PRIVATE -Wall -Wextra -Wpedantic)
endif()
