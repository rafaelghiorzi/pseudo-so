#include "resource_manager.hpp"

#include <stdexcept>
#include <string>

bool ResourceManager::hasRequestedDevices(const DeviceRequest& devices) {
    return devices.scanner !=0 || devices.printer != 0 || devices.modem != 0 || devices.sata != 0;
}

void ResourceManager::validateRequest(const Process& process) {

    if (process.devices.scanner < 0  || process.devices.scanner > 1){
        throw std::runtime_error("PID " + std::to_string(process.pid) + 
        ": scanner inválido " + std::to_string(process.devices.scanner) + " (esperado 0 ou 1)");
    }
        
    if (process.devices.modem < 0  || process.devices.modem > 1){
        throw std::runtime_error("PID " + std::to_string(process.pid) + 
        ": modem inválido " + std::to_string(process.devices.modem) + " (esperado 0 ou 1)");
    }

    if (process.devices.printer < 0  || process.devices.printer > PRINTER_COUNT){
        throw std::runtime_error("PID " + std::to_string(process.pid) + 
        ": impressora inválida " + std::to_string(process.devices.printer) + " (esperado 0, 1 ou 2)");
    }

    if (process.devices.sata < 0  || process.devices.sata > SATA_COUNT){
        throw std::runtime_error("PID " + std::to_string(process.pid) + 
        ": sata inválido " + std::to_string(process.devices.sata) + " (esperado 0, 1 ou 2)");
    }

    if (process.isRealTime() && hasRequestedDevices(process.devices)){
        throw std::runtime_error("PID " + std::to_string(process.pid) + 
        ": Processos real time não podem alocar E/S");
    }
}

bool ResourceManager::canAllocate(const Process& process) const {

    validateRequest(process);

    if (process.isRealTime()){
        return true;
    }

    // checa cada recurso pedido:
    const bool scannerOK = process.devices.scanner == 0 || scannerOwner == FREE;
    const bool modemOK = process.devices.modem == 0 || modemOwner == FREE;
    const bool printerOK = process.devices.printer == 0 || printerOwners [process.devices.printer - 1] == FREE; 
    const bool sataOK = process.devices.sata == 0 || sataOwners [process.devices.sata - 1] == FREE;
    // se todos os recursos pedidos estiverem livres, retornar true
    return scannerOK && modemOK && printerOK && sataOK;
}

bool ResourceManager::allocate(const Process& process) {

    if (!canAllocate(process)){
        return false;
    }
    if (process.isRealTime()){
        return true;
    }
    if (process.devices.scanner == 1){
        scannerOwner = process.pid;
    }
    if (process.devices.modem == 1){
        modemOwner = process.pid;
    }
    if (process.devices.printer > 0){
        printerOwners[process.devices.printer - 1] = process.pid;
    }
    if (process.devices.sata > 0){
        sataOwners[process.devices.sata - 1] = process.pid;
    }
    return true;
}

void ResourceManager::release(const Process& process) {
    // TODO:
    // Percorrer todos os recursos e voltar para FREE os que pertencem a process.pid:
    // - se scannerOwner == process.pid -> scannerOwner = FREE
    // - se modemOwner   == process.pid -> modemOwner = FREE
    // - para cada slot em printerOwners: se slot == process.pid -> slot = FREE
    // - para cada slot em sataOwners:    se slot == process.pid -> slot = FREE
}
