#include "file_system.hpp"
#include "input_parser.hpp"
#include "memory.hpp"
#include "output_formatter.hpp"
#include "resource_manager.hpp"
#include "scheduler.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr int NO_PROCESS = -1;

// Caminhos dos arquivos de entrada
struct InputPaths {
    std::string processes;
    std::string files;
    std::string references;
};

InputPaths parseArguments(int argc, char* argv[]) {
    if (argc != 4) {
        throw std::runtime_error(std::string("Uso: ") + argv[0] + " <processes.txt> <files.txt> <references.txt>");
    }
    return InputPaths{argv[1], argv[2], argv[3]};
}

// Primeira parte: Imprime o que o escalonador registrou em cada tick na ordem
void printExecution(const std::vector<ExecutionEvent>& events, const std::vector<Process>& processes) {
    int pidOnCpu = NO_PROCESS; // Detecta troca de processo na CPU para imprimir cabeçalho

    for (const ExecutionEvent& event : events) {
        const Process& process = processes[event.pid];

        switch (event.type) {
            case ExecutionEventType::Rejected:
                output::printProcessRejected(process, event.reason);
                break;

            case ExecutionEventType::Dispatched:
                output::printDispatcherHeader(process);
                break;

            case ExecutionEventType::Started:
                output::printProcessStart(process);
                pidOnCpu = process.pid;
                break;

            case ExecutionEventType::Instruction:
                if (event.pid != pidOnCpu) {
                    output::printProcessResume(process);
                    pidOnCpu = event.pid;
                }
                output::printProcessInstruction(process, event.instructionNumber);
                break;

            case ExecutionEventType::Finished:
                output::printProcessFinish(process);
                break;
        }
    }
}

// Segunda parte: Executa as operações de arquivo na ordem do files.txt
std::vector<OperationResult> executeFileOperations(FileSystem& fileSystem,
                                                   const std::vector<FileOperation>& operations,
                                                   const std::vector<Process>& processes) {
        std::vector<OperationResult> results;
        for (const FileOperation& operation : operations) {
            results.push_back(fileSystem.execute(operation, processes));
        }
        return results;
}


// Ler as entradas, criar os módulos e conduzir as duas fases da simulação
int runPseudoOS(const InputPaths& paths) {
    // Toda entrada é lida e validada antes de qualquer saída
    // Para um arquivo malformado não interromper a simulação no meio
    std::vector<Process> processes = parser::readProcess(paths.processes);
    parser::readReferenceStrings(paths.references, processes);
    FileSystemInput diskInput = parser::readFileSystemInput(paths.files);
    FileSystem fileSystem(diskInput.totalBlocks, diskInput.initialSegments);

    Memory memory;
    ResourceManager resources;
    Scheduler scheduler(processes, memory, resources);

    printExecution(scheduler.run(), processes);

    std::vector<OperationResult> results = executeFileOperations(fileSystem, diskInput.operations, processes);
    output::printFileSystemReport(results, fileSystem);
    output::printPageFaultSummary(processes);
    return 0;
}


} // namespace

int main(int argc, char* argv[]) {
    try {
        return runPseudoOS(parseArguments(argc, argv));
    } catch (const std::exception& error) {
        std::cerr << "erro: " << error.what() << std::endl;
        return 1;
    }
}