#include "file_system.hpp"

#include <stdexcept>
#include <string>

FileSystem::FileSystem(int totalBlocks, const std::vector<DiskSegment>& initialSegments) {

    if (totalBlocks <= 0) throw std::runtime_error("Quantidade inválida de blocos totais!");

    blocks.assign(totalBlocks, "");

    for (const DiskSegment& segment : initialSegments) { 
        const int endBlock = segment.firstBlock + segment.blockCount;

        if (segment.firstBlock < 0 || segment.blockCount <= 0 || endBlock > totalBlocks) {
            throw std::runtime_error("segmento " + segment.fileName + " fora dos limites do disco");
        }

        if (files.find(segment.fileName) != files.end()) { 
            throw std::runtime_error("arquivo " + segment.fileName + " aparece mais de uma vez");
        }

        for (int i = segment.firstBlock; i < endBlock; ++i) {
            if (!blocks[i].empty()) {
                throw std::runtime_error(
                    "segmento " + segment.fileName + " se sobrepõe ao arquivo " + blocks[i]);
            }
        }

        placeFile(segment.fileName, segment.firstBlock, segment.blockCount, NO_OWNER);
    }
}

OperationResult FileSystem::success(const std::string& message) {
    OperationResult result;
    result.success = true;
    result.message = message;
    return result;
}

OperationResult FileSystem::failure(const std::string& message) {
    OperationResult result;
    result.success = false;
    result.message = message;
    return result;
}

OperationResult FileSystem::execute(const FileOperation& operation, const std::vector<Process>& processes) {
    
    if (operation.pid < 0 || static_cast<size_t>(operation.pid) >= processes.size()) {
        return failure("O processo " + std::to_string(operation.pid) + " não existe.");
    }

    if (processes[operation.pid].state == ProcessState::Rejected) {
        return failure("O processo " + std::to_string(operation.pid) + " foi rejeitado e não executou");
    }

    if (operation.type == FileOperationType::Create) {
        return createFile(operation);
    }

    return deleteFile(operation, processes[operation.pid]);
}

OperationResult FileSystem::createFile(const FileOperation& operation) {

    const std::string processName = "O processo " + std::to_string(operation.pid);

    if (files.find(operation.fileName) != files.end()) {
        return failure(processName + " não pode criar o arquivo " + operation.fileName + " (O nome já existe)");
    }

    if (operation.blockCount <= 0) {
        return failure(processName + " não pode criar o arquivo " + operation.fileName + " (Tamanho inválido)");
    }

    int firstBlock = findFirstFit(operation.blockCount);
    if (firstBlock == NOT_FOUND) {
        return failure(processName + " não pode criar o arquivo " + operation.fileName + " (Falta de espaço)");
    }    

    placeFile(operation.fileName, firstBlock, operation.blockCount, operation.pid);
    return success(processName + " criou o arquivo " + operation.fileName + " (" + formatBlockList(firstBlock, operation.blockCount) + ")");
}

OperationResult FileSystem::deleteFile(const FileOperation& operation, const Process& process) {
    const std::string processName = "O processo " + std::to_string(operation.pid);

    auto fileIt = files.find(operation.fileName);
    if (fileIt == files.end()) {
        // Não tem um arquivo com esse nome
        return failure(processName + " não pode deletar o arquivo " + operation.fileName + " (Ele não existe)");
    }

    const FileEntry& file = fileIt->second;
    bool isOwner = (file.ownerPid == process.pid);
    
    if (!process.isRealTime() && !isOwner) {
        return failure(processName + " não pode deletar o arquivo " + operation.fileName + " (Sem permissões necessárias)");
    }

    for (int i = file.firstBlock; i < file.firstBlock + file.blockCount; ++i) {
        blocks[i] = "";
    }
    files.erase(fileIt);  // depois daqui, 'file' e 'fileIt' não podem mais ser usados

    return success(processName + " deletou o arquivo " + operation.fileName);
}

int FileSystem::findFirstFit(int blockCount) const {

    int count = 0;

    for (size_t i = 0; i < blocks.size(); ++i) {
        if (blocks[i].empty()) {
            count++;
            if (count == blockCount) {
                return static_cast<int>(i - blockCount + 1);
            }
        } else {
            count = 0;
        }
    }

    return NOT_FOUND;
}

void FileSystem::placeFile(const std::string& name, int firstBlock, int blockCount, int ownerPid) {
    for (int i = firstBlock; i < firstBlock + blockCount; ++i) {
        blocks[i] = name;
    }    

    FileEntry entry;
    entry.firstBlock = firstBlock;
    entry.blockCount = blockCount;
    entry.ownerPid   = ownerPid;
    files[name]      = entry;
}

std::string FileSystem::formatBlockList(int firstBlock, int blockCount) {

    if (blockCount == 1) {
        return "bloco " + std::to_string(firstBlock);
    }

    std::string text = "blocos ";
    for (int i = 0; i < blockCount; ++i) {
        bool isFirst = (i == 0);
        bool isLast  = (i == blockCount - 1);

        if (isLast) {
            text += " e ";
        } else if (!isFirst) {
            text += ", ";
        }
        text += std::to_string(firstBlock + i);
    }

    return text;
}

std::string FileSystem::diskMap() const {
    std::string map;
    for (size_t i = 0; i < blocks.size(); ++i) {
        if (i > 0) {
            map += " ";
        }
        map += blocks[i].empty() ? "0" : blocks[i];
    }
    return map;
}

