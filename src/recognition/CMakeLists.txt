qt_add_library(gz_recognition STATIC
    README.md
    ocrengine.h
    tesseractocrengine.cpp
    tesseractocrengine.h
)

if(ANDROID)
    target_sources(gz_recognition PRIVATE
        androidmlkitocrengine.cpp
        androidmlkitocrengine.h
    )
endif()

target_include_directories(gz_recognition PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(gz_recognition PUBLIC gz_domain Qt6::Core Qt6::Gui)

set(gzapp_dev_tesseract "${PROJECT_SOURCE_DIR}/../gz/tools/tesseract/tesseract.exe")
if(EXISTS "${gzapp_dev_tesseract}")
    target_compile_definitions(gz_recognition PRIVATE
        GZAPP_DEV_TESSERACT_PATH="${gzapp_dev_tesseract}"
    )
endif()

if(MSVC)
    target_compile_options(gz_recognition PRIVATE /W4 /permissive-)
else()
    target_compile_options(gz_recognition PRIVATE -Wall -Wextra -Wpedantic)
endif()
