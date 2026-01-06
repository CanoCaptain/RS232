// serial.h - Lớp SerialPort đa năng
#ifndef SERIAL_PORT_H
#define SERIAL_PORT_H

#include <windows.h>
#include <string>
#include <vector>
#include <cstdint>

class SerialPort {
public:
    // Constructor/Destructor
    SerialPort();
    ~SerialPort();
    
    // Không cho phép copy (C++11)
    SerialPort(const SerialPort&) = delete;
    SerialPort& operator=(const SerialPort&) = delete;
    
    // Di chuyển (C++11)
    SerialPort(SerialPort&& other) noexcept;
    SerialPort& operator=(SerialPort&& other) noexcept;
    
    // Kết nối/ngắt kết nối
    bool connect(const std::string& portName, DWORD baudRate = CBR_9600, 
                 BYTE dataBits = 8, BYTE stopBits = ONESTOPBIT, 
                 BYTE parity = NOPARITY);
    void disconnect();
    bool isConnected() const;
    
    // Gửi/nhận dữ liệu
    bool writeData(const std::string& data);
    bool writeData(const std::vector<uint8_t>& data);
    std::string readString();
    std::vector<uint8_t> readBytes(size_t maxBytes = 256);
    bool readByte(uint8_t& byte);
    
    // Thiết lập cấu hình
    bool setBaudRate(DWORD baudRate);
    bool setTimeouts(DWORD readIntervalTimeout = 50, 
                     DWORD readTotalTimeoutConstant = 50,
                     DWORD readTotalTimeoutMultiplier = 10,
                     DWORD writeTotalTimeoutConstant = 50,
                     DWORD writeTotalTimeoutMultiplier = 10);
    
    // Thông tin
    std::string getPortName() const;
    DWORD getBaudRate() const;
    
    // Kiểm tra và xóa buffer
    void clearInputBuffer();
    void clearOutputBuffer();
    size_t getBytesAvailable() const;

private:
    HANDLE hSerial;
    bool connected;
    std::string portName;
    DWORD baudRate;
    
    // Helper methods
    bool configurePort(DWORD baudRate, BYTE dataBits, BYTE stopBits, BYTE parity);
    bool flushBuffers();
};

#endif // SERIAL_PORT_H