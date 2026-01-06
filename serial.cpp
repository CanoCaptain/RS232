// serial.cpp - Triển khai lớp SerialPort
#include "serial.h"
#include <iostream>
#include <sstream>

SerialPort::SerialPort() 
    : hSerial(INVALID_HANDLE_VALUE), connected(false), baudRate(CBR_9600) {}

SerialPort::~SerialPort() {
    disconnect();
}

SerialPort::SerialPort(SerialPort&& other) noexcept 
    : hSerial(other.hSerial), connected(other.connected),
      portName(std::move(other.portName)), baudRate(other.baudRate) {
    other.hSerial = INVALID_HANDLE_VALUE;
    other.connected = false;
}

SerialPort& SerialPort::operator=(SerialPort&& other) noexcept {
    if (this != &other) {
        disconnect();
        hSerial = other.hSerial;
        connected = other.connected;
        portName = std::move(other.portName);
        baudRate = other.baudRate;
        
        other.hSerial = INVALID_HANDLE_VALUE;
        other.connected = false;
    }
    return *this;
}

bool SerialPort::connect(const std::string& portName, DWORD baudRate,
                         BYTE dataBits, BYTE stopBits, BYTE parity) {
    
    if (connected) {
        disconnect();
    }
    
    // Mở cổng COM
    this->portName = portName;
    this->baudRate = baudRate;
    
    std::string fullPortName = "\\\\.\\" + portName; // Hỗ trợ COM > 9
    
    hSerial = CreateFileA(
        fullPortName.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    
    if (hSerial == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        std::cerr << "Error opening port " << portName 
                  << " (Error: " << error << ")" << std::endl;
        return false;
    }
    
    // Cấu hình cổng
    if (!configurePort(baudRate, dataBits, stopBits, parity)) {
        CloseHandle(hSerial);
        hSerial = INVALID_HANDLE_VALUE;
        return false;
    }
    
    // Thiết lập timeout mặc định
    if (!setTimeouts()) {
        CloseHandle(hSerial);
        hSerial = INVALID_HANDLE_VALUE;
        return false;
    }
    
    connected = true;
    std::cout << "Connected to " << portName << " at " << baudRate << " baud" << std::endl;
    return true;
}

void SerialPort::disconnect() {
    if (connected) {
        flushBuffers();
        CloseHandle(hSerial);
        hSerial = INVALID_HANDLE_VALUE;
        connected = false;
        std::cout << "Disconnected from " << portName << std::endl;
    }
}

bool SerialPort::isConnected() const {
    return connected;
}

bool SerialPort::configurePort(DWORD baudRate, BYTE dataBits, 
                               BYTE stopBits, BYTE parity) {
    DCB dcbSerialParams = {0};
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    
    if (!GetCommState(hSerial, &dcbSerialParams)) {
        std::cerr << "Error getting port state" << std::endl;
        return false;
    }
    
    dcbSerialParams.BaudRate = baudRate;
    dcbSerialParams.ByteSize = dataBits;
    dcbSerialParams.StopBits = stopBits;
    dcbSerialParams.Parity = parity;
    
    // Cài đặt thông số khác
    dcbSerialParams.fBinary = TRUE;
    dcbSerialParams.fParity = (parity != NOPARITY);
    dcbSerialParams.fOutxCtsFlow = FALSE;
    dcbSerialParams.fOutxDsrFlow = FALSE;
    dcbSerialParams.fDtrControl = DTR_CONTROL_ENABLE;
    dcbSerialParams.fDsrSensitivity = FALSE;
    dcbSerialParams.fTXContinueOnXoff = TRUE;
    dcbSerialParams.fOutX = FALSE;
    dcbSerialParams.fInX = FALSE;
    dcbSerialParams.fErrorChar = FALSE;
    dcbSerialParams.fNull = FALSE;
    dcbSerialParams.fRtsControl = RTS_CONTROL_ENABLE;
    dcbSerialParams.fAbortOnError = FALSE;
    
    if (!SetCommState(hSerial, &dcbSerialParams)) {
        std::cerr << "Error setting port parameters" << std::endl;
        return false;
    }
    
    return true;
}

bool SerialPort::setTimeouts(DWORD readIntervalTimeout,
                            DWORD readTotalTimeoutConstant,
                            DWORD readTotalTimeoutMultiplier,
                            DWORD writeTotalTimeoutConstant,
                            DWORD writeTotalTimeoutMultiplier) {
    
    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout = readIntervalTimeout;
    timeouts.ReadTotalTimeoutConstant = readTotalTimeoutConstant;
    timeouts.ReadTotalTimeoutMultiplier = readTotalTimeoutMultiplier;
    timeouts.WriteTotalTimeoutConstant = writeTotalTimeoutConstant;
    timeouts.WriteTotalTimeoutMultiplier = writeTotalTimeoutMultiplier;
    
    if (!SetCommTimeouts(hSerial, &timeouts)) {
        std::cerr << "Error setting timeouts" << std::endl;
        return false;
    }
    
    return true;
}

bool SerialPort::writeData(const std::string& data) {
    if (!connected) return false;
    
    DWORD bytesWritten;
    if (!WriteFile(hSerial, data.c_str(), static_cast<DWORD>(data.length()), 
                   &bytesWritten, NULL)) {
        std::cerr << "Write error" << std::endl;
        return false;
    }
    
    std::cout << "Sent string: " << data << " (" << bytesWritten << " bytes)" << std::endl;
    return true;
}

bool SerialPort::writeData(const std::vector<uint8_t>& data) {
    if (!connected) return false;
    
    DWORD bytesWritten;
    if (!WriteFile(hSerial, data.data(), static_cast<DWORD>(data.size()), 
                   &bytesWritten, NULL)) {
        std::cerr << "Write error" << std::endl;
        return false;
    }
    
    std::cout << "Sent binary data (" << bytesWritten << " bytes)" << std::endl;
    return true;
}

std::string SerialPort::readString() {
    if (!connected) return "";
    
    const size_t BUFFER_SIZE = 256;
    char buffer[BUFFER_SIZE];
    DWORD bytesRead;
    
    if (!ReadFile(hSerial, buffer, BUFFER_SIZE - 1, &bytesRead, NULL)) {
        std::cerr << "Read error" << std::endl;
        return "";
    }
    
    if (bytesRead > 0) {
        buffer[bytesRead] = '\0';
        return std::string(buffer);
    }
    
    return "";
}

std::vector<uint8_t> SerialPort::readBytes(size_t maxBytes) {
    std::vector<uint8_t> data;
    if (!connected || maxBytes == 0) return data;
    
    data.resize(maxBytes);
    DWORD bytesRead;
    
    if (!ReadFile(hSerial, data.data(), static_cast<DWORD>(maxBytes), 
                  &bytesRead, NULL)) {
        std::cerr << "Read error" << std::endl;
        return std::vector<uint8_t>();
    }
    
    data.resize(bytesRead);
    return data;
}

bool SerialPort::readByte(uint8_t& byte) {
    if (!connected) return false;
    
    DWORD bytesRead;
    if (!ReadFile(hSerial, &byte, 1, &bytesRead, NULL)) {
        std::cerr << "Read error" << std::endl;
        return false;
    }
    
    return (bytesRead == 1);
}

bool SerialPort::setBaudRate(DWORD newBaudRate) {
    if (!connected) return false;
    
    DCB dcb = {0};
    dcb.DCBlength = sizeof(dcb);
    
    if (!GetCommState(hSerial, &dcb)) {
        return false;
    }
    
    dcb.BaudRate = newBaudRate;
    
    if (!SetCommState(hSerial, &dcb)) {
        return false;
    }
    
    baudRate = newBaudRate;
    return true;
}

std::string SerialPort::getPortName() const {
    return portName;
}

DWORD SerialPort::getBaudRate() const {
    return baudRate;
}

void SerialPort::clearInputBuffer() {
    if (connected) {
        PurgeComm(hSerial, PURGE_RXCLEAR);
    }
}

void SerialPort::clearOutputBuffer() {
    if (connected) {
        PurgeComm(hSerial, PURGE_TXCLEAR);
    }
}

size_t SerialPort::getBytesAvailable() const {
    if (!connected) return 0;
    
    COMSTAT comStat;
    DWORD errors;
    
    if (ClearCommError(hSerial, &errors, &comStat)) {
        return comStat.cbInQue;
    }
    
    return 0;
}

bool SerialPort::flushBuffers() {
    if (!connected) return false;
    return FlushFileBuffers(hSerial) != 0;
}