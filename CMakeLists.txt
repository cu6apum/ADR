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
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
)
target_compile_features(adr_core PUBLIC cxx_std_20)

# Абстракция репозитория: контракт и типы ошибок (header-only, без
# единиц трансляции). Отдельная INTERFACE-цель фиксирует владение абстракцией
# независимо от конкретной реализации — ни InMemory, ни SQLite её не владеют.
# Объявляет собственный корень включений ${src}/repo и переэкспортирует
# зависимость от домена через INTERFACE. Корень включений приведён в
# соответствие с границей компонента (M1); физическая структура заголовков
# не изменена.
add_library(adr_repo_api INTERFACE)
target_include_directories(adr_repo_api INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/repo)
target_link_libraries(adr_repo_api INTERFACE adr_core)
target_compile_features(adr_repo_api INTERFACE cxx_std_20)

# Доменный репозиторий: контракт + реализация в памяти. Зависит от домена,
# но сам внешних зависимостей не имеет (SQLite будет отдельной целью позже).
add_library(adr_repo STATIC
    src/repo/in_memory_task_repository.cpp
)
target_link_libraries(adr_repo PUBLIC adr_repo_api)
target_compile_features(adr_repo PUBLIC cxx_std_20)

# SQLite-адаптер репозитория. Отдельная цель: домен и InMemory-репозиторий
# остаются без зависимости от SQLite. Связь с SQLite приватна — публичный
# интерфейс адаптера (PImpl) не зависит от заголовков SQLite.
find_package(SQLite3 REQUIRED)
add_library(adr_sqlite_repo STATIC
    src/repo/sqlite_task_repository.cpp
)
target_link_libraries(adr_sqlite_repo PUBLIC adr_repo_api
    PRIVATE SQLite::SQLite3)
target_compile_features(adr_sqlite_repo PUBLIC cxx_std_20)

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

    add_executable(adr_repo_tests
        tests/in_memory_repository_test.cpp
    )
    target_link_libraries(adr_repo_tests PRIVATE adr_repo)
    target_compile_features(adr_repo_tests PRIVATE cxx_std_20)
    add_test(NAME adr_repository_test COMMAND adr_repo_tests)

    add_executable(adr_sqlite_repo_tests
        tests/sqlite_repository_test.cpp
    )
    target_link_libraries(adr_sqlite_repo_tests PRIVATE adr_sqlite_repo
        SQLite::SQLite3)
    target_compile_features(adr_sqlite_repo_tests PRIVATE cxx_std_20)
    add_test(NAME adr_sqlite_repo_test COMMAND adr_sqlite_repo_tests)
endif()
