#include "memory.hpp"

#include <stdexcept>
#include <string>

Memory::Memory() : owners(TOTAL_FRAMES, FREE) {}

int Memory::firstFrameOfArea(const Process& process) {
    return process.isRealTime() ? 0 : REAL_TIME_FRAMES;
}

int Memory::areaSize(const Process& process) {
    return process.isRealTime() ? REAL_TIME_FRAMES : TOTAL_FRAMES - REAL_TIME_FRAMES;
}

bool Memory::canEverFit(const Process& process) {
    return process.workingSetSize > 0 && process.workingSetSize <= areaSize(process);
}

int Memory::countFreeFramesInArea(const Process& process) const {
    const int first = firstFrameOfArea(process);
    const int last  = first + areaSize(process);

    int freeFrames = 0;
    for (int frame = first; frame < last; ++frame) {
        if (owners[frame] == FREE) {
            ++freeFrames;
        }
    }
    return freeFrames;
}

bool Memory::canAllocate(const Process& process) const {
    return canEverFit(process) && countFreeFramesInArea(process) >= process.workingSetSize;
}

bool Memory::allocate(const Process& process) {
    if (processes.find(process.pid) != processes.end()) {
        throw std::runtime_error("PID " + std::to_string(process.pid) + ": memória já alocada");
    }
    if (!canAllocate(process)) {
        return false;
    }

    // Pega os primeiros frames livres da área. Na paginação os frames não
    // precisam ser contíguos: qualquer frame livre serve para qualquer página.
    ProcessMemory memory;
    const int first = firstFrameOfArea(process);
    const int last  = first + areaSize(process);

    for (int frame = first; frame < last; ++frame) {
        if (static_cast<int>(memory.reservedFrames.size()) == process.workingSetSize) {
            break;
        }
        if (owners[frame] == FREE) {
            owners[frame] = process.pid;
            memory.reservedFrames.push_back(frame);
        }
    }

    processes[process.pid] = memory;
    return true;
}

void Memory::release(const Process& process) {
    for (int& owner : owners) {
        if (owner == process.pid) {
            owner = FREE;
        }
    }
    processes.erase(process.pid);
}

int Memory::runReferenceString(const Process& process) {
    auto memoryIt = processes.find(process.pid);
    if (memoryIt == processes.end()) {
        throw std::runtime_error("PID " + std::to_string(process.pid) +
                                 ": string de referência executada sem memória alocada");
    }

    ProcessMemory& memory = memoryIt->second;
    const std::vector<int>& references = process.referenceString;
    if (references.empty()) {
        return 0;
    }

    // Pré-carga 1 página 
    loadPage(memory, references.front());

    int pageFaults = 0;
    for (int page : references) {
        if (accessPage(memory, page)) {
            ++pageFaults;
        }
    }
    return pageFaults;
}

bool Memory::accessPage(ProcessMemory& memory, int page) {
    if (memory.pageTable.find(page) != memory.pageTable.end()) {
        markAsMostRecent(memory, page); // acerto
        return false;
    }

    loadPage(memory, page); // falta de página
    return true;
}

void Memory::loadPage(ProcessMemory& memory, int page) {
    int frame = 0;
    const bool hasUnusedFrame = memory.pageTable.size() < memory.reservedFrames.size();

    if (hasUnusedFrame) {
        frame = memory.reservedFrames[memory.pageTable.size()];
    } else {
        // LRU local: a vítima é a página menos recente do próprio processo
        const int victimPage = memory.lruOrder.front();
        memory.lruOrder.pop_front();
        frame = memory.pageTable[victimPage];
        memory.pageTable.erase(victimPage);
    }

    memory.pageTable[page] = frame;
    memory.lruOrder.push_back(page);
}

void Memory::markAsMostRecent(ProcessMemory& memory, int page) {
    memory.lruOrder.remove(page);
    memory.lruOrder.push_back(page);
}

int Memory::framesAllocatedTo(int pid) const {
    auto memoryIt = processes.find(pid);
    if (memoryIt == processes.end()) {
        return 0;
    }
    return static_cast<int>(memoryIt->second.reservedFrames.size());
}

const std::vector<int>& Memory::frameOwners() const {
    return owners;
}