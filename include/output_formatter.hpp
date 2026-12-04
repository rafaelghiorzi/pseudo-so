// Autor: WallyssonMQSilva

#ifndef OUTPUT_FORMATTER_HPP
#define OUTPUT_FORMATTER_HPP

#include "file_system.hpp"
#include "process.hpp"

#include <vector>
#include <string>

//  Responsável por padronizar toda a saída do pseudo-SO na tela
namespace output {

// Imprime o bloco "dispatcher =>" com os dados do processo selecionado
void printDispatcherHeader(const Process& process);
// Imprime o cabeçalho "process <pid> =>" e a linha "P<pid> STARTED"
void printProcessStart(const Process& process);
// Imprime a execução de uma instrução: "P<pid> instruction <instructionNumber>"
void printProcessInstruction(const Process& process, int instructionNumber);
// Imprime o encerramento do processo: "P<pid> return SIGINT"
void printProcessFinish(const Process& process);
// Imprime o cabeçalho "process <pid> =>" quando um processo volta à CPU após preempção
void printProcessResume(const Process& process);
// Imprime que o processo foi recusado na chegada e o motivo
void printProcessRejected(const Process& process, const std::string& reason);


// Imprime o relatório completo do sistema de arquivos:
// cabeçalho "Sistema de arquivos =>", resultado de cada operação e mapa do disco
void printFileSystemReport(const std::vector<OperationResult>& results,
                           const FileSystem& fileSystem);

// Imprime o resumo final de faltas de página de cada processo:
// "P<pid> = <pageFaultCount> faltas de páginas"
void printPageFaultSummary(const std::vector<Process>& processes);

} // namespace output

#endif // OUTPUT_FORMATTER_HPP
