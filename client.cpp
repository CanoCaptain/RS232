// client.cpp - Client (Slave) sử dụng SerialPort
#include "serial.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <algorithm>

class SlaveDevice {
private:
    SerialPort port;
    bool running;
    
public:
    SlaveDevice() : running(false) {}
    
    bool initialize(const std::string& comPort, DWORD baudRate = CBR_9600) {
        return port.connect(comPort, baudRate);
    }
    
    void startListening() {
        if (!port.isConnected()) {
            std::cerr << "Port not connected!" << std::endl;
            return;
        }
        
        running = true;
        std::cout << "Slave started. Listening for commands..." << std::endl;
        
        // Xóa buffer đầu vào
        port.clearInputBuffer();
        
        while (running) {
            // Đọc dữ liệu từ master
            std::string received = port.readString();
            
            if (!received.empty()) {
                processCommand(received);
            }
            
            // Sleep để tránh chiếm CPU
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        
        std::cout << "Slave stopped." << std::endl;
    }
    
    void processCommand(const std::string& command) {
        std::cout << "Received: " << command;
        
        // Xử lý lệnh
        if (command.find("PING") != std::string::npos) {
            sendResponse("PONG - Slave Ready\n");
        }
        else if (command.find("CMD:") != std::string::npos) {
            // Trích xuất lệnh thực sự
            size_t pos = command.find("CMD:");
            if (pos != std::string::npos) {
                std::string actualCommand = command.substr(pos + 4);
                executeCommand(actualCommand);
            }
        }
        else {
            sendResponse("ACK: Unknown command\n");
        }
    }
    
    void executeCommand(const std::string& command) {
        std::string trimmed = command;
        trimmed.erase(std::remove(trimmed.begin(), trimmed.end(), '\n'), trimmed.end());
        trimmed.erase(std::remove(trimmed.begin(), trimmed.end(), '\r'), trimmed.end());
        
        std::string response = "EXEC: " + trimmed + " - Done\n";
        sendResponse(response);
        
        // Có thể thêm logic xử lý lệnh cụ thể ở đây
        if (trimmed == "GET_STATUS") {
            sendResponse("STATUS: Ready\n");
        }
        else if (trimmed == "GET_DATA") {
            sendResponse("DATA: Sample data from slave\n");
        }
    }
    
    void sendResponse(const std::string& response) {
        if (port.writeData(response)) {
            std::cout << "Sent response: " << response;
        }
    }
    
    void stop() {
        running = false;
        port.disconnect();
    }
};

int main() {
    SlaveDevice slave;
    
    std::cout << "RS232 Slave Device" << std::endl;
    std::cout << "==================" << std::endl;
    
    // Cấu hình kết nối
    std::string comPort;
    DWORD baudRate;
    
    std::cout << "Enter COM port (e.g., COM2): ";
    std::getline(std::cin, comPort);
    
    std::cout << "Enter baud rate (9600, 115200, etc.): ";
    std::cin >> baudRate;
    std::cin.ignore(); // Xóa bộ đệm
    
    // Khởi tạo kết nối
    if (!slave.initialize(comPort, baudRate)) {
        std::cerr << "Failed to initialize slave!" << std::endl;
        return 1;
    }
    
    // Bắt đầu lắng nghe
    slave.startListening();
    
    return 0;
}