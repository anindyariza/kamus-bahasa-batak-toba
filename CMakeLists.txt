cmake_minimum_required(VERSION 3.16)
project(kamus_batak_toba LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(KAMUS_ENABLE_WARNINGS "Enable useful compiler warnings" ON)
set(KAMUS_DATASET "${CMAKE_CURRENT_SOURCE_DIR}/data/toba_batak_dengan_keterangan-v2.csv"
    CACHE FILEPATH "CSV dataset used by the test suite")

find_package(Threads REQUIRED)

add_library(kamus-core
    backend/src/dictionary.cpp
    backend/src/csv_parser.cpp
    backend/src/rbt.cpp
)
target_include_directories(kamus-core PUBLIC backend/include)
target_include_directories(kamus-core SYSTEM PRIVATE backend/third_party)

add_executable(kamus-server backend/src/main.cpp)
target_include_directories(kamus-server SYSTEM PRIVATE backend/third_party)
target_link_libraries(kamus-server PRIVATE kamus-core Threads::Threads)
if(WIN32)
    target_link_libraries(kamus-server PRIVATE ws2_32)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(kamus-tests backend/tests/rbt_dictionary_test.cpp)
    target_link_libraries(kamus-tests PRIVATE kamus-core)
    add_test(NAME kamus-tests COMMAND kamus-tests "${KAMUS_DATASET}")
    set_tests_properties(kamus-tests PROPERTIES TIMEOUT 60)
endif()

if(KAMUS_ENABLE_WARNINGS)
    foreach(target kamus-core kamus-server kamus-tests)
        if(TARGET ${target})
            if(MSVC)
                target_compile_options(${target} PRIVATE /W4)
            else()
                target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
            endif()
        endif()
    endforeach()
endif()

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT kamus-server)
