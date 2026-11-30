cmake_minimum_required(VERSION 3.25)

project(ADR
    VERSION 0.1.0
    DESCRIPTION "Engineering Companion"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

# Доменное ядро без I/O и внешних зависимостей.
add_library(adr_core STATIC
    src/core/task.cpp
)
target_include_directories(adr_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_compile_features(adr_core PUBLIC cxx_std_20)

add_executable(adr
    src/main.cpp
)
target_link_libraries(adr PRIVATE adr_core)

if(BUILD_TESTING)
    add_executable(adr_tests
        tests/task_test.cpp
    )
    target_link_libraries(adr_tests PRIVATE adr_core)
    target_compile_features(adr_tests PRIVATE cxx_std_20)
    add_test(NAME adr_task_test COMMAND adr_tests)
endif()
