cmake_minimum_required(VERSION 3.16)
project(kamus_batak_toba LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(KAMUS_ENABLE_WARNINGS "Enable useful compiler warnings" ON)

find_package(Threads REQUIRED)

add_library(kamus-core
    backend/src/dictionary.cpp
    backend/src/csv_parser.cpp
    backend/src/rbt.cpp
)
target_include_directories(kamus-core PUBLIC backend/include PRIVATE backend/third_party)
if(KAMUS_ENABLE_WARNINGS)
    if(MSVC)
        target_compile_options(kamus-core PRIVATE /W4)
    else()
        target_compile_options(kamus-core PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

add_executable(kamus-server backend/src/main.cpp)
target_include_directories(kamus-server PRIVATE backend/third_party)
target_link_libraries(kamus-server PRIVATE kamus-core Threads::Threads)
if(WIN32)
    target_link_libraries(kamus-server PRIVATE ws2_32)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(kamus-tests backend/tests/rbt_dictionary_test.cpp)
    target_link_libraries(kamus-tests PRIVATE kamus-core)
    add_test(NAME kamus-tests COMMAND kamus-tests ${CMAKE_CURRENT_SOURCE_DIR}/data/toba_batak_dengan_keterangan-v2.csv)
endif()
