#include "scheduler.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

Scheduler::Scheduler(std::vector<Process>& processList, Memory& memoryManager,
                     ResourceManager& resourceManager)
    : processes(processList), memory(memoryManager), resources(resourceManager) {
    validateProcesses();
}

void Scheduler::validateProcesses() const {
    if (static_cast<int>(processes.size()) > ProcessQueues::MAX_PROCESSES) {
        throw std::runtime_error("no máximo " + std::to_string(ProcessQueues::MAX_PROCESSES) +
                                 " processos são suportados");
    }
    for (const Process& process : processes) {
        if (!process.hasValidPriority()) {
            throw std::runtime_error("PID " + std::to_string(process.pid) +
                                     ": prioridade inválida " +
                                     std::to_string(process.initialPriority) + " (esperado 0 a 3)");
        }
        if (process.arrivalTime < 0 || process.totalCpuTime <= 0) {
            throw std::runtime_error("PID " + std::to_string(process.pid) +
                                     ": tempo de chegada ou de CPU inválido");
        }
    }
}

std::vector<ExecutionEvent> Scheduler::run() {
    while (!allProcessesDone()) {
        handleArrivals();
        admitWaitingProcesses();
        applyAging();

        const bool cpuIsIdle = runningRealTimePid == NO_PROCESS && !queues.hasReady();
        if (cpuIsIdle && !hasFutureArrivals() && !queues.globalQueue().empty()) {
            // Não deve acontecer: com a CPU vazia, tudo que está na fila global cabe
            throw std::runtime_error("processos na fila global sem possibilidade de admissão");
        }

        executeOneTick();
        ++currentTick;
    }
    return events;
}

bool Scheduler::allProcessesDone() const {
    return std::all_of(processes.begin(), processes.end(), [](const Process& process) {
        return process.state == ProcessState::Finished || process.state == ProcessState::Rejected;
    });
}

bool Scheduler::hasFutureArrivals() const {
    return std::any_of(processes.begin(), processes.end(), [](const Process& process) {
        return process.state == ProcessState::NotArrived;
    });
}

// Motivo para recusar o processo na chegada; vazio se pode ser admitido algum dia
std::string Scheduler::findRejectionReason(const Process& process) {
    if (!Memory::canEverFit(process)) {
        return "conjunto de trabalho maior que a área de memória do processo";
    }
    return ResourceManager::findRequestProblem(process);
}

// Chegadas do tick atual entram na fila global, na ordem do PID
void Scheduler::handleArrivals() {
    for (Process& process : processes) {
        if (process.state != ProcessState::NotArrived || process.arrivalTime != currentTick) {
            continue;
        }

        const std::string rejectionReason = findRejectionReason(process);
        if (!rejectionReason.empty()) {
            process.state = ProcessState::Rejected;
            addEvent(ExecutionEventType::Rejected, process.pid, 0, rejectionReason);
            continue;
        }

        process.state = ProcessState::WaitingAdmission;
        queues.addToGlobal(process.pid);
    }
}

// Percorre a fila global na ordem de chegada e admite quem couber
void Scheduler::admitWaitingProcesses() {
    const std::deque<int> waiting = queues.globalQueue(); // cópia: a fila muda no laço
    for (int pid : waiting) {
        if (tryAdmit(processes[pid])) {
            queues.removeFromGlobal(pid);
        }
    }
}

// Admissão tudo-ou-nada: memória e dispositivos juntos (evita prende-e-espera)
bool Scheduler::tryAdmit(Process& process) {
    if (!memory.canAllocate(process) || !resources.canAllocate(process)) {
        return false;
    }

    memory.allocate(process);
    resources.allocate(process);

    process.state = ProcessState::Ready;
    process.queueEntryTick = currentTick;
    queues.addToReady(process);
    return true;
}

// Processo de usuário parado na mesma fila por AGING_THRESHOLD ticks sobe 1 nível
void Scheduler::applyAging() {
    for (int pid : queues.userReadyPids()) {
        Process& process = processes[pid];
        const bool waitedTooLong = currentTick - process.queueEntryTick >= AGING_THRESHOLD;

        if (waitedTooLong && process.priority > Process::HIGHEST_USER_PRIORITY) {
            const int oldPriority = process.priority;
            --process.priority;
            process.queueEntryTick = currentTick;
            queues.moveUserProcess(pid, oldPriority, process);
        }
    }
}

void Scheduler::executeOneTick() {
    const int pid = chooseProcessToRun();
    if (pid == NO_PROCESS) {
        return; // CPU ociosa neste tick
    }
    runInstruction(processes[pid]);
}

int Scheduler::chooseProcessToRun() {
    if (runningRealTimePid != NO_PROCESS) {
        return runningRealTimePid; // FIFO sem preempção
    }
    if (!queues.hasReady()) {
        return NO_PROCESS;
    }

    const int pid = queues.popNextReady();
    if (processes[pid].isRealTime()) {
        runningRealTimePid = pid;
    }
    return pid;
}

void Scheduler::runInstruction(Process& process) {
    if (!process.hasStarted()) {
        startProcess(process);
    }

    ++process.executedInstructions;
    --process.remainingCpuTime;
    addEvent(ExecutionEventType::Instruction, process.pid, process.executedInstructions);

    if (process.isFinished()) {
        finishProcess(process);
    } else if (!process.isRealTime()) {
        requeueAfterQuantum(process);
    }
}

// Primeira vez na CPU: o despachante imprime os dados e a memória roda a string de referência
void Scheduler::startProcess(Process& process) {
    addEvent(ExecutionEventType::Dispatched, process.pid);
    addEvent(ExecutionEventType::Started, process.pid);
    process.pageFaultCount = memory.runReferenceString(process);
}

void Scheduler::finishProcess(Process& process) {
    process.state = ProcessState::Finished;
    addEvent(ExecutionEventType::Finished, process.pid);

    memory.release(process);
    resources.release(process);

    if (runningRealTimePid == process.pid) {
        runningRealTimePid = NO_PROCESS;
    }
}

// Realimentação: quem usou o quantum inteiro desce 1 nível e vai para o fim da fila
void Scheduler::requeueAfterQuantum(Process& process) {
    process.priority = std::min(process.priority + 1, Process::LOWEST_USER_PRIORITY);
    process.queueEntryTick = currentTick + 1;
    queues.addToReady(process);
}

void Scheduler::addEvent(ExecutionEventType type, int pid, int instructionNumber,
                         const std::string& reason) {
    ExecutionEvent event;
    event.type = type;
    event.pid = pid;
    event.tick = currentTick;
    event.instructionNumber = instructionNumber;
    event.reason = reason;
    events.push_back(event);
}
