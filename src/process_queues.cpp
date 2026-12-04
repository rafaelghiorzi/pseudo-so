#include "process_queues.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

std::deque<int>& ProcessQueues::userQueue(int priority) {
    if (priority < Process::HIGHEST_USER_PRIORITY || priority > Process::LOWEST_USER_PRIORITY) {
        throw std::runtime_error("prioridade de usuário inválida " + std::to_string(priority));
    }
    return user[priority - Process::HIGHEST_USER_PRIORITY];
}

const std::deque<int>& ProcessQueues::userQueue(int priority) const {
    if (priority < Process::HIGHEST_USER_PRIORITY || priority > Process::LOWEST_USER_PRIORITY) {
        throw std::runtime_error("prioridade de usuário inválida " + std::to_string(priority));
    }
    return user[priority - Process::HIGHEST_USER_PRIORITY];
}

void ProcessQueues::removePid(std::deque<int>& queue, int pid) {
    queue.erase(std::remove(queue.begin(), queue.end(), pid), queue.end());
}

int ProcessQueues::totalQueued() const {
    int total = static_cast<int>(global.size() + realTime.size());
    for (const std::deque<int>& queue : user) {
        total += static_cast<int>(queue.size());
    }
    return total;
}

void ProcessQueues::addToGlobal(int pid) {
    if (totalQueued() >= MAX_PROCESSES) {
        throw std::runtime_error("as filas suportam no máximo " +
                                 std::to_string(MAX_PROCESSES) + " processos");
    }
    global.push_back(pid);
}

const std::deque<int>& ProcessQueues::globalQueue() const {
    return global;
}

void ProcessQueues::removeFromGlobal(int pid) {
    removePid(global, pid);
}

void ProcessQueues::addToReady(const Process& process) {
    if (process.isRealTime()) {
        realTime.push_back(process.pid);
    } else {
        userQueue(process.priority).push_back(process.pid);
    }
}

bool ProcessQueues::hasRealTimeReady() const {
    return !realTime.empty();
}

bool ProcessQueues::hasReady() const {
    if (hasRealTimeReady()) {
        return true;
    }
    for (const std::deque<int>& queue : user) {
        if (!queue.empty()) {
            return true;
        }
    }
    return false;
}

int ProcessQueues::popNextReady() {
    if (!realTime.empty()) {
        const int pid = realTime.front();
        realTime.pop_front();
        return pid;
    }

    for (std::deque<int>& queue : user) { // user[0] = prioridade 1 (a maior)
        if (!queue.empty()) {
            const int pid = queue.front();
            queue.pop_front();
            return pid;
        }
    }

    throw std::runtime_error("nenhum processo pronto");
}

std::vector<int> ProcessQueues::userReadyPids() const {
    std::vector<int> pids;
    for (const std::deque<int>& queue : user) {
        pids.insert(pids.end(), queue.begin(), queue.end());
    }
    return pids;
}

void ProcessQueues::moveUserProcess(int pid, int fromPriority, const Process& process) {
    removePid(userQueue(fromPriority), pid);
    userQueue(process.priority).push_back(pid);
}
