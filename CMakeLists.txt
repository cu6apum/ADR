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

# Task Management: контролируемая граница ADR-CONTRACT-003 (Tier 2, Approved).
# Реализация STATIC (STRATA D1): публичная зависимость от домена (PUBLIC —
# публичный API возвращает Task по значению и принимает TaskStatus); приватная
# зависимость от абстракции репозитория (PRIVATE) — записанное провизорное
# выражение установленной внутренней зависимости (component-boundaries.md,
# форма, проверенная пробой M1, для статической цели). Публичный заголовок не
# экспонирует заголовки Repository:
# инвариант «consumer не получает Repository как compile/interface dependency
# через Task Management» сохраняется; сохранность демонстрируется пробами P2/P3.
add_library(adr_task_management STATIC
    src/app/task_management.cpp
)
target_include_directories(adr_task_management PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/app
)
target_link_libraries(adr_task_management PUBLIC adr_core PRIVATE adr_repo_api)
target_compile_features(adr_task_management PUBLIC cxx_std_20)

# Model Provider Adapter: граница ADR-CONTRACT-004 (Tier 2, Approved).
# STATIC. Публичных зависимостей нет: ни домен (adr_core), ни репозиторий,
# ни Task Management, ни Result Store (записанная граница: no dependency on
# adr_core, repository, Task Management, result store). Транспорт конкретного
# клиента провайдера (libcurl) — PRIVATE: публичный заголовок (PImpl) не
# зависит от curl; паттерн SQLite::SQLite3, private to adr_sqlite_repo.
find_package(CURL REQUIRED)
add_library(adr_provider_adapter STATIC
    src/provider/model_provider_adapter.cpp
)
target_include_directories(adr_provider_adapter PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/provider
)
target_link_libraries(adr_provider_adapter PRIVATE CURL::libcurl)
target_compile_features(adr_provider_adapter PUBLIC cxx_std_20)

# Result Store: граница ADR-CONTRACT-005 (Tier 2, Approved).
# STATIC. Публичных зависимостей нет: ни домен (adr_core), ни репозиторий,
# ни Task Management, ни provider adapter (записанная граница: no dependency
# on adr_core, repository, Task Management, provider adapter). Конкретный
# механизм хранения (SQLite) — PRIVATE: публичный заголовок (PImpl) не
# зависит от SQLite; паттерн SQLite::SQLite3, private to adr_sqlite_repo.
# Пакет SQLite3 найден выше (find_package для adr_sqlite_repo).
add_library(adr_result_store STATIC
    src/result/result_store.cpp
)
target_include_directories(adr_result_store PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/result
)
target_link_libraries(adr_result_store PRIVATE SQLite::SQLite3)
target_compile_features(adr_result_store PUBLIC cxx_std_20)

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

    # Контрактные тесты Task Management (STRATA Level A, T1–T10): двойник с
    # счётчиками/отказами + smoke на настоящем InMemoryTaskRepository.
    add_executable(adr_task_management_tests
        tests/task_management_test.cpp
    )
    target_link_libraries(adr_task_management_tests PRIVATE
        adr_task_management adr_repo)
    target_compile_features(adr_task_management_tests PRIVATE cxx_std_20)
    add_test(NAME adr_task_management_test COMMAND adr_task_management_tests)

    # Контрактные тесты Model Provider Adapter (ADR-CONTRACT-004 §8):
    # controlled/fake provider — локальный сервер с заданными ответами.
    add_executable(adr_provider_adapter_tests
        tests/provider_adapter_test.cpp
    )
    target_link_libraries(adr_provider_adapter_tests PRIVATE adr_provider_adapter)
    target_compile_features(adr_provider_adapter_tests PRIVATE cxx_std_20)
    add_test(NAME adr_provider_adapter_test COMMAND adr_provider_adapter_tests)

    # Живая интеграционная проверка против локального STRATA: включается
    # переменной ADR_PROVIDER_LIVE_URL; без неё тест пропускается (exit 0),
    # поэтому обычный прогон ctest не зависит от внешнего сервиса.
    add_executable(adr_provider_live_tests
        tests/provider_live_test.cpp
    )
    target_link_libraries(adr_provider_live_tests PRIVATE adr_provider_adapter)
    target_compile_features(adr_provider_live_tests PRIVATE cxx_std_20)
    add_test(NAME adr_provider_live_test COMMAND adr_provider_live_tests)

    # Контрактные тесты Result Store (ADR-CONTRACT-005 §10): инъекция
    # триггера отказов записи на стороне теста (цель напрямую линкует
    # SQLite::SQLite3 — тестовая инфраструктура, не API компонента);
    # controlled clock через внутренний test seam (дизайн §4.4); restart
    # durability через настоящую границу процесса (§9.3).
    add_executable(adr_result_store_tests
        tests/result_store_test.cpp
    )
    target_link_libraries(adr_result_store_tests PRIVATE
        adr_result_store SQLite::SQLite3)
    target_compile_features(adr_result_store_tests PRIVATE cxx_std_20)
    add_test(NAME adr_result_store_test COMMAND adr_result_store_tests)
endif()
