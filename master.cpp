// master.cpp - Master sử dụng SerialPort
#include "serial.h"
#include <iostream>
#include <thread>
#include <chrono>

class MasterDevice {
private:
    SerialPort port;
    bool running;
    
public:
    MasterDevice() : running(false) {}
    
    bool initialize(const std::string& comPort, DWORD baudRate = CBR_9600) {
        return port.connect(comPort, baudRate);
    }
    
    void startCommunication() {
        if (!port.isConnected()) {
            std::cerr << "Port not connected!" << std::endl;
            return;
        }
        
        running = true;
        std::cout << "Master started. Type commands or 'exit' to quit." << std::endl;
        
        while (running) {
            // Gửi lệnh
            std::string command;
            std::cout << "\nMaster> ";
            std::getline(std::cin, command);
            
            if (command == "exit") {
                running = false;
                break;
            }
            
            if (command == "scan") {
                scanSlave();
                continue;
            }
            
            if (!command.empty()) {
                sendCommand(command);
            }
        }
        
        std::cout << "Master stopped." << std::endl;
    }
    
    void sendCommand(const std::string& command) {
        // Thêm ký tự kết thúc
        std::string fullCommand = "CMD:" + command + "\n";
        
        if (port.writeData(fullCommand)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            
            // Nhận phản hồi
            std::string response = port.readString();
            if (!response.empty()) {
                std::cout << "Response: " << response;
            } else {
                std::cout << "No response from slave." << std::endl;
            }
        }
    }
    
    void scanSlave() {
        std::cout << "Scanning slave devices..." << std::endl;
        
        // Gửi lệnh ping
        port.writeData("PING\n");
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        
        // Kiểm tra phản hồi
        std::string response = port.readString();
        if (!response.empty()) {
            std::cout << "Slave detected: " << response;
        } else {
            std::cout << "No slave detected." << std::endl;
        }
    }
    
    void stop() {
        running = false;
        port.disconnect();
    }
};

int main() {
    MasterDevice master;
    
    std::cout << "RS232 Master Device" << std::endl;
    std::cout << "===================" << std::endl;
    
    // Cấu hình kết nối
    std::string comPort;
    DWORD baudRate;
    
    std::cout << "Enter COM port (e.g., COM1): ";
    std::getline(std::cin, comPort);
    
    std::cout << "Enter baud rate (9600, 115200, etc.): ";
    std::cin >> baudRate;
    std::cin.ignore(); // Xóa bộ đệm
    
    // Khởi tạo kết nối
    if (!master.initialize(comPort, baudRate)) {
        std::cerr << "Failed to initialize master!" << std::endl;
        return 1;
    }
    
    // Bắt đầu giao tiếp
    master.startCommunication();
    
    return 0;
}