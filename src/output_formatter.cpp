#include "output_formatter.hpp"

#include <iostream>

void printDispatcherHeader(const Process& process) {
    // TODO: Exibir informações de despacho do processo 
}

void printProcessStart(const Process& process) {
    // TODO: Exibir início da execução do processo 
}

void printProcessInstruction(const Process& process, int instructionNumber) {
    // TODO: Exibir instrução atual em execução 
}

void printProcessFinish(const Process& process) {
    // TODO: Exibir encerramento do processo 
}

void printFileSystemReport(const std::vector<OperationResult>& results,
                           const FileSystem& fileSystem) {
    // TODO: Exibir resultado das operações de arquivo e mapa de ocupação do disco 
}

void printPageFaultSummary(const std::vector<Process>& processes) {
    // TODO: Exibir total de faltas de página por processo 
}
