#include "resource_manager.hpp"

#include <stdexcept>
#include <string>

bool ResourceManager::hasRequestedDevices(const DeviceRequest& devices) {
    return devices.scanner !=0 || devices.printer != 0 || devices.modem != 0 || devices.sata != 0;
}

std::string ResourceManager::findRequestProblem(const Process& process) {
    const DeviceRequest& devices = process.devices;

    if (devices.scanner < 0  || devices.scanner > 1){
        return "scanner inválido " + std::to_string(devices.scanner) + " (esperado 0 ou 1)";
    }

    if (devices.modem < 0  || devices.modem > 1){
        return "modem inválido " + std::to_string(devices.modem) + " (esperado 0 ou 1)";
    }

    if (devices.printer < 0  || devices.printer > PRINTER_COUNT){
        return "impressora inválida " + std::to_string(devices.printer) + " (esperado 0, 1 ou 2)";
    }

    if (devices.sata < 0  || devices.sata > SATA_COUNT){
        return "sata inválido " + std::to_string(devices.sata) + " (esperado 0, 1 ou 2)";
    }

    if (process.isRealTime() && hasRequestedDevices(devices)){
        return "processos real time não podem alocar E/S";
    }

    return "";
}

void ResourceManager::validateRequest(const Process& process) {
    const std::string problem = findRequestProblem(process);
    if (!problem.empty()){
        throw std::runtime_error("Requisição de E/S inválida para PID " + std::to_string(process.pid) + ": " + problem);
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
    if (scannerOwner == process.pid){
        scannerOwner = FREE;
    } 
    if (modemOwner == process.pid){
        modemOwner = FREE;
    } 
    for (int& slot : printerOwners){
        if (slot == process.pid){
            slot = FREE;
        }
    }
    for (int& slot : sataOwners){
        if (slot == process.pid){
            slot = FREE;
        }
    }
}

