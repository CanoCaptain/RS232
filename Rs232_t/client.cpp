// client.cpp - RS232 Client (Slave)
#include <windows.h>
#include <iostream>
#include <string>

class SerialPort {
private:
    HANDLE hSerial;
    bool connected;

public:
    SerialPort() : hSerial(INVALID_HANDLE_VALUE), connected(false) {}
    
    ~SerialPort() {
        if (connected) {
            CloseHandle(hSerial);
        }
    }

    bool connect(const std::string& portName, DWORD baudRate = CBR_9600) {
        hSerial = CreateFileA(
            portName.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            0,
            NULL,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            NULL
        );

        if (hSerial == INVALID_HANDLE_VALUE) {
            std::cerr << "Error opening port " << portName << std::endl;
            return false;
        }

        DCB dcbSerialParams = {0};
        dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
        
        if (!GetCommState(hSerial, &dcbSerialParams)) {
            std::cerr << "Error getting port state" << std::endl;
            return false;
        }

        dcbSerialParams.BaudRate = baudRate;
        dcbSerialParams.ByteSize = 8;
        dcbSerialParams.StopBits = ONESTOPBIT;
        dcbSerialParams.Parity = NOPARITY;
        dcbSerialParams.fDtrControl = DTR_CONTROL_ENABLE;

        if (!SetCommState(hSerial, &dcbSerialParams)) {
            std::cerr << "Error setting port parameters" << std::endl;
            return false;
        }

        COMMTIMEOUTS timeouts = {0};
        timeouts.ReadIntervalTimeout = 50;
        timeouts.ReadTotalTimeoutConstant = 50;
        timeouts.ReadTotalTimeoutMultiplier = 10;
        timeouts.WriteTotalTimeoutConstant = 50;
        timeouts.WriteTotalTimeoutMultiplier = 10;

        if (!SetCommTimeouts(hSerial, &timeouts)) {
            std::cerr << "Error setting timeouts" << std::endl;
            return false;
        }

        connected = true;
        std::cout << "Connected to " << portName << " at " << baudRate << " baud" << std::endl;
        return true;
    }

    std::string readData() {
        if (!connected) return "";

        char buffer[256];
        DWORD bytesRead;
        
        if (!ReadFile(hSerial, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
            std::cerr << "Read error" << std::endl;
            return "";
        }

        if (bytesRead > 0) {
            buffer[bytesRead] = '\0';
            return std::string(buffer);
        }
        return "";
    }

    bool writeData(const std::string& data) {
        if (!connected) return false;

        DWORD bytesWritten;
        if (!WriteFile(hSerial, data.c_str(), data.length(), &bytesWritten, NULL)) {
            std::cerr << "Write error" << std::endl;
            return false;
        }

        std::cout << "Sent: " << data << " (" << bytesWritten << " bytes)" << std::endl;
        return true;
    }
};





int main() {
    SerialPort client;
    
    // Kết nối tới cổng COM (ví dụ: COM2)
    if (!client.connect("COM20", CBR_9600)) {
        std::cerr << "Connection failed!" << std::endl;
        return 1;
    }

    std::cout << "Client started. Listening for data..." << std::endl;
    
    while (true) {
        // Nhận dữ liệu từ master
        std::string received = client.readData();
        if (!received.empty()) {
            std::cout << "Received: " << received;
            
            // Gửi phản hồi
            client.writeData("CLIENT: Received [" + received.substr(8) + "]");
        }
        
        Sleep(100); // Tránh chiếm CPU
    }

    std::cout << "Client stopped." << std::endl;
    return 0;
}