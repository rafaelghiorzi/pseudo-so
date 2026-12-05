//   mkdir -p build && g++ -std=c++17 -Wall -Wextra -Iinclude tests/test_memoria.cpp src/memory.cpp -o build/test_memoria && ./build/test_memoria

#include "memory.hpp"
#include "process.hpp"

#include <iostream>
#include <string>
#include <vector>

static int failures = 0;

static void check(bool condition, const std::string& description) {
    std::cout << (condition ? "[OK]    " : "[FALHA] ") << description << "\n";
    if (!condition) {
        ++failures;
    }
}

static Process makeProcess(int pid, int priority, int workingSet, const std::vector<int>& references) {
    Process process(pid, 0, priority, 1, workingSet, DeviceRequest{});
    process.referenceString = references;
    return process;
}

// Aloca um processo sozinho na memória e devolve as faltas da string
static int faultsFor(int workingSet, const std::vector<int>& references) {
    Memory memory;
    Process process = makeProcess(0, Process::REAL_TIME_PRIORITY, workingSet, references);
    memory.allocate(process);
    return memory.runReferenceString(process);
}

static void testPdfExample() {
    check(faultsFor(4, {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5}) == 7,
          "exemplo do PDF, P0: 4 frames -> 7 faltas");
    check(faultsFor(8, {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 1, 0, 2, 8, 9, 10, 11, 12,
                        9, 7, 8, 3, 0, 1, 15}) == 15,
          "exemplo do PDF, P1: 8 frames -> 15 faltas");
}

static void testLruNotFifo() {
    check(faultsFor(3, {1, 2, 3, 1, 4, 1, 2}) == 4,
          "LRU: com 3 frames, '1 2 3 1 4 1 2' -> 4 faltas (FIFO daria 5)");
}

static void testPreload() {
    check(faultsFor(1, {5}) == 0, "pré-carga: '5' com 1 frame -> 0 faltas");
    check(faultsFor(1, {5, 5, 5}) == 0, "pré-carga: '5 5 5' -> 0 faltas");
    check(faultsFor(2, {}) == 0, "string vazia -> 0 faltas");
}

static void testAreas() {
    Memory memory;
    Process realTime = makeProcess(0, Process::REAL_TIME_PRIORITY, 8, {});
    Process user = makeProcess(1, 1, 12, {});
    Process extraUser = makeProcess(2, 1, 1, {});

    check(memory.allocate(realTime), "tempo real com 8 frames cabe");
    check(memory.allocate(user), "usuário com 12 frames cabe junto");
    check(!memory.canAllocate(extraUser), "área de usuário cheia: não cabe mais nenhum");

    const std::vector<int>& owners = memory.frameOwners();
    bool realTimeArea = true;
    bool userArea = true;
    for (int frame = 0; frame < 8; ++frame) realTimeArea = realTimeArea && owners[frame] == 0;
    for (int frame = 8; frame < 20; ++frame) userArea = userArea && owners[frame] == 1;
    check(realTimeArea, "frames 0-7 são do tempo real");
    check(userArea, "frames 8-19 são do usuário");

    memory.release(user);
    check(memory.canAllocate(extraUser), "depois de liberar, o próximo cabe");

    check(!Memory::canEverFit(makeProcess(3, Process::REAL_TIME_PRIORITY, 9, {})),
          "tempo real com 9 frames nunca cabe");
    check(!Memory::canEverFit(makeProcess(4, 2, 13, {})),
          "usuário com 13 frames nunca cabe");
}

static void testIsolation() {
    Memory memory;
    Process first = makeProcess(0, 1, 2, {1, 2, 3, 4, 5});
    Process second = makeProcess(1, 1, 2, {1, 1, 1});
    memory.allocate(first);
    memory.allocate(second);
    memory.runReferenceString(first);
    check(memory.runReferenceString(second) == 0,
          "processos com a mesma página '1' não compartilham frames");
    check(memory.framesAllocatedTo(0) == 2 && memory.framesAllocatedTo(1) == 2,
          "cada processo tem exatamente o seu working set");
}

int main() {
    testPdfExample();
    testLruNotFifo();
    testPreload();
    testAreas();
    testIsolation();

    std::cout << "\n" << (failures == 0 ? "Todos os testes passaram." : "Há falhas.") << "\n";
    return failures == 0 ? 0 : 1;
}