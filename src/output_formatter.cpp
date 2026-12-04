#include "output_formatter.hpp"

#include <iostream>

namespace output {

void printDispatcherHeader(const Process& process) {
    std::cout << "dispatcher =>\n";
    std::cout << "    PID: " << process.pid << '\n';
    std::cout << "    frames: " << process.workingSetSize << '\n';
    std::cout << "    priority: " << process.initialPriority << '\n';
    std::cout << "    time: " << process.totalCpuTime << '\n';
    std::cout << "    printers: " << (process.devices.printer != 0) << '\n';
    std::cout << "    scanners: " << process.devices.scanner << '\n';
    std::cout << "    modems: " << process.devices.modem << '\n';
    std::cout << "    drives: " << (process.devices.sata != 0) << "\n\n";
}

void printProcessStart(const Process& process) {
    std::cout << "process " << process.pid << " =>\n";
    std::cout << "P" << process.pid << " STARTED\n";
}

void printProcessInstruction(const Process& process, int instructionNumber) {
    std::cout << "P" << process.pid << " instruction " << instructionNumber << "\n";
}

void printProcessFinish(const Process& process) {
    std::cout << "P" << process.pid << " return SIGINT \n\n";
}

void printProcessResume(const Process& process) {
    std::cout << "\nprocess " << process.pid << " =>\n";
}

void printProcessRejected(const Process& process, const std::string& reason) {
    std::cout << "dispatcher =>\n";
    std::cout << "    PID " << process.pid << " rejeitado (" << reason << ")\n\n";
}

void printFileSystemReport(const std::vector<OperationResult>& results,
                           const FileSystem& fileSystem) {
    std::cout << "Sistema de arquivos =>\n\n";
    for (size_t i = 0; i < results.size(); ++i) {
        std::cout << "Operação " << (i + 1) << " => "
                  << (results[i].success ? "Sucesso" : "Falha") << '\n';
        std::cout << results[i].message << "\n\n";
    }
    std::cout << "Mapa de ocupação do disco:\n";
    std::cout << fileSystem.diskMap() << "\n\n";
}

void printPageFaultSummary(const std::vector<Process>& processes) {
    std::cout << "Número de Faltas de Páginas por processo: \n";
    for (const Process& process : processes) {
        std::cout << "P" << process.pid << " = " << process.pageFaultCount << " faltas de páginas\n";
    }
}

} // namespace output