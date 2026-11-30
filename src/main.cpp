#include "core/task.hpp"

#include <iostream>

int main()
{
    using namespace adr::core;

    std::cout << "Engineering Companion core bootstrap\n";

    Task task("T-1", "Fix the leaking valve");
    std::cout << "Task: " << task.id() << " [" << task.statusText() << "]\n";

    if (task.transitionTo(TaskStatus::InProgress)) {
        std::cout << "  -> " << task.statusText() << "\n";
    }
    if (task.transitionTo(TaskStatus::Completed)) {
        std::cout << "  -> " << task.statusText() << " (terminal)\n";
    }
    // Переход из терминального состояния отклоняется — состояние стабилено.
    if (!task.transitionTo(TaskStatus::InProgress)) {
        std::cout << "  terminal state is stable (transition rejected)\n";
    }

    return 0;
}
