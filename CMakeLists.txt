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

add_executable(adr
    src/main.cpp
)

target_compile_features(adr PRIVATE cxx_std_20)

if(BUILD_TESTING)
    add_executable(adr_tests
        tests/smoke_test.cpp
    )
    target_compile_features(adr_tests PRIVATE cxx_std_20)
    add_test(NAME adr_smoke_test COMMAND adr_tests)
endif()
