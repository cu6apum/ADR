#pragma once

// Внутренний test seam компонента adr_result_store (дизайн Rev 3 §4.4) —
// НЕ часть публичной границы компонента. Публичный интерфейс — только
// result_store.hpp; этот заголовок подключается исключительно тестовыми
// целями и объявляет фабрику controlled clock для контрактных тестов
// (C5 §6.5: поведение, зависящее от времени, должно быть controllable/testable
// под controlled clock).
//
// Фабрика — friend класса ResultStore (объявление в result_store.hpp);
// её определение живёт в result_store.cpp, где Impl полный. Публичной
// конфигурации часов нет: публичный конструктор всегда использует
// std::chrono::system_clock.

#include "result_store.hpp"

#include <chrono>
#include <memory>
#include <string>
#include <utility>

namespace adr::result {

// Конструирует ResultStore с controlled clock source (функция без
// захвата; состояние — на стороне теста). Путь валидируется и схема
// проверяется/инициализируется так же, как в публичном конструкторе.
std::unique_ptr<ResultStore> makeResultStoreForTest(
    std::string databasePath, std::chrono::system_clock::time_point (*now)());

} // namespace adr::result
