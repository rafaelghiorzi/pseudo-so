#ifndef MEMORY_HPP
#define MEMORY_HPP

#include "process.hpp"

#include <list>
#include <map>
#include <vector>

// Memória principal simulada com paginação (Seção 1.2 da especificação):
// - 20 frames de 1 KB: frames 0..7 só para tempo real, frames 8..19 só para usuário;
// - cada processo reserva, ao ser admitido, uma quantidade de frames igual ao
//   tamanho máximo do seu conjunto de trabalho (working set);
// - substituição LRU com escopo local: a vítima sai sempre dos frames do próprio processo;
// - pré-carga de 1 página: a primeira página da string de referência já está
//   carregada quando o processo começa, sem contar como falta de página.
class Memory {
public:
    static constexpr int TOTAL_FRAMES     = 20;
    static constexpr int REAL_TIME_FRAMES = 8;
    static constexpr int FRAME_SIZE_KB    = 1;

    Memory();

    // O processo cabe na sua área de memória algum dia (com a área vazia)?
    // Falso quando o working set é <= 0 ou maior que a área (8 ou 12 frames).
    static bool canEverFit(const Process& process);

    // Há frames livres suficientes, agora, na área do processo?
    bool canAllocate(const Process& process) const;

    // Reserva os frames do working set. Retorna false sem alterar nada se não couber.
    bool allocate(const Process& process);

    // Devolve todos os frames do processo e apaga sua tabela de páginas.
    void release(const Process& process);

    // Executa a string de referência do processo e devolve o número de faltas de página.
    // O processo precisa ter sido alocado antes.
    int runReferenceString(const Process& process);

    // Quantidade de frames reservados para o processo (0 se não alocado).
    int framesAllocatedTo(int pid) const;

    // Dono de cada frame (FREE = livre), útil para depuração e para o relatório.
    const std::vector<int>& frameOwners() const;

    static constexpr int FREE = -1;

private:
    // Visão de memória de um único processo. Só ele acessa a própria tabela,
    // o que garante que um processo não acessa frames de outro.
    struct ProcessMemory {
        std::vector<int> reservedFrames;  // frames da área que pertencem ao processo
        std::map<int, int> pageTable;     // página -> frame (só páginas presentes)
        std::list<int> lruOrder;          // início = menos recente, fim = mais recente
    };

    std::vector<int> owners;                 // pid dono de cada frame (FREE = livre)
    std::map<int, ProcessMemory> processes;  // pid -> memória do processo

    static int firstFrameOfArea(const Process& process);
    static int areaSize(const Process& process);
    int countFreeFramesInArea(const Process& process) const;

    // Acessa uma página. Retorna true se houve falta de página.
    bool accessPage(ProcessMemory& memory, int page);
    void loadPage(ProcessMemory& memory, int page);
    void markAsMostRecent(ProcessMemory& memory, int page);
};

#endif // MEMORY_HPP