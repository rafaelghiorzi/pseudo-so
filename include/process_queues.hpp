#ifndef PROCESS_QUEUES_HPP
#define PROCESS_QUEUES_HPP

#include "process.hpp"

#include <array>
#include <deque>
#include <vector>

// - fila global: processos que chegaram e aguardam memória e dispositivos;
// - fila de tempo real: FIFO, sem preempção, prioridade 0;
// - três filas de usuário (prioridades 1, 2 e 3) com realimentação.
// As filas guardam apenas PIDs; os dados do processo ficam no vetor de processos.
class ProcessQueues {
public:
    static constexpr int MAX_PROCESSES = 1000;

    // Insere o PID no fim da fila global.
    // Lança std::runtime_error se as filas já tiverem MAX_PROCESSES processos.
    void addToGlobal(int pid);
    const std::deque<int>& globalQueue() const;
    void removeFromGlobal(int pid);

    // Insere o processo no fim da fila de pronto que corresponde à sua prioridade atual
    void addToReady(const Process& process);

    bool hasRealTimeReady() const;
    bool hasReady() const;

    // Remove e devolve o próximo PID: tempo real primeiro; depois a fila de usuário
    // não vazia de maior prioridade. Lança std::runtime_error se não houver ninguém pronto.
    int popNextReady();

    // PIDs de todos os processos de usuário que estão nas filas de prontos
    std::vector<int> userReadyPids() const;

    // Tira o PID da fila fromPriority e o coloca no fim da fila da prioridade atual do processo
    void moveUserProcess(int pid, int fromPriority, const Process& process);

private:
    static constexpr int USER_QUEUE_COUNT = Process::LOWEST_USER_PRIORITY - Process::HIGHEST_USER_PRIORITY + 1;

    std::deque<int> global;
    std::deque<int> realTime;
    std::array<std::deque<int>, USER_QUEUE_COUNT> user; // user[0] = prioridade 1 (a maior)

    // Fila de usuário de uma prioridade (1 a 3). Lança std::runtime_error se for inválida.
    std::deque<int>& userQueue(int priority);
    const std::deque<int>& userQueue(int priority) const;

    static void removePid(std::deque<int>& queue, int pid);
    int totalQueued() const;
};

#endif // PROCESS_QUEUES_HPP