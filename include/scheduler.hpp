#ifndef SCHEDULER_HPP
#define SCHEDULER_HPP

#include "memory.hpp"
#include "process.hpp"
#include "process_queues.hpp"
#include "resource_manager.hpp"

#include <string>
#include <vector>

// O que aconteceu em cada tick da simulação. O escalonador só registra os eventos;
// quem imprime é o main, com o output_formatter.
enum class ExecutionEventType {
    Rejected,    // processo recusado na chegada (working set não cabe na área dele)
    Dispatched,  // despachante leu os dados do processo e o entregou à CPU
    Started,     // primeira vez do processo na CPU ("P<pid> STARTED")
    Instruction, // execução de uma instrução (1 tick)
    Finished     // fim do processo ("P<pid> return SIGINT")
};

struct ExecutionEvent {
    ExecutionEventType type = ExecutionEventType::Instruction;
    int pid               = 0;
    int tick              = 0;
    int instructionNumber = 0;  // só em Instruction
    std::string reason;         // só em Rejected
};

// Escalonador do pseudo-SO, com 1 tick = 1 instrução = 1 ms (o quantum):
// - tempo real: FIFO sem preempção (Seção 1.1);
// - usuário: 3 filas com realimentação (quem gasta o quantum desce 1 nível) e aging
//   (quem espera AGING_THRESHOLD ticks na mesma fila sobe 1 nível);
// - admissão tudo-ou-nada: um processo só sai da fila global quando há memória
//   e todos os dispositivos que ele pede.
class Scheduler {
public:
    // Lança std::runtime_error se algum processo tiver prioridade ou tempos inválidos,
    // ou se houver mais de ProcessQueues::MAX_PROCESSES processos.
    Scheduler(std::vector<Process>& processList, Memory& memoryManager,
              ResourceManager& resourceManager);

    // Simula até todos os processos terminarem (ou serem rejeitados) e devolve os eventos em ordem
    std::vector<ExecutionEvent> run();

private:
    static constexpr int NO_PROCESS      = -1;
    static constexpr int AGING_THRESHOLD = 10; // ticks na mesma fila até subir de prioridade

    std::vector<Process>& processes;
    Memory& memory;
    ResourceManager& resources;
    ProcessQueues queues;

    int currentTick         = 0;
    int runningRealTimePid  = NO_PROCESS; // processo de tempo real que está com a CPU, se houver
    std::vector<ExecutionEvent> events;

    void validateProcesses() const;
    bool allProcessesDone() const;
    bool hasFutureArrivals() const;

    void handleArrivals();
    static std::string findRejectionReason(const Process& process);
    void admitWaitingProcesses();
    bool tryAdmit(Process& process);
    void applyAging();

    void executeOneTick();
    int chooseProcessToRun();
    void runInstruction(Process& process);
    void startProcess(Process& process);
    void finishProcess(Process& process);
    void requeueAfterQuantum(Process& process);

    void addEvent(ExecutionEventType type, int pid, int instructionNumber = 0,
                  const std::string& reason = "");
};

#endif // SCHEDULER_HPP