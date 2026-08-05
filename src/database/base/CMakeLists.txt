qt_add_library(database_base STATIC
    dbconnectionpool.cpp
    dbconnectionpool.h
    databaseresult.h
    deleter.cpp
    deleter.h
    inserter.cpp
    inserter.h
    query.cpp
    query.h
    sqlstatement.h
    scopeddatabaseconnection.cpp
    scopeddatabaseconnection.h
    selector.cpp
    selector.h
    updater.cpp
    updater.h
    transactioncontext.cpp
    transactioncontext.h
    where.cpp
    where.h
)

target_include_directories(database_base PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_link_libraries(database_base PUBLIC
    Qt6::Core
    Qt6::Sql
)

if(MSVC)
    target_compile_options(database_base PRIVATE /W4 /permissive-)
else()
    target_compile_options(database_base PRIVATE -Wall -Wextra -Wpedantic)
endif()
