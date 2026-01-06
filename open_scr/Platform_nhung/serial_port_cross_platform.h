#ifndef SERIAL_PORT_CROSS_PLATFORM_H
#define SERIAL_PORT_CROSS_PLATFORM_H

#include <string>
#include <vector>

// Định nghĩa các kiểu dữ liệu chung
enum Parity {
    PARITY_NONE,
    PARITY_ODD,
    PARITY_EVEN
};

enum StopBits {
    STOP_BITS_1,
    STOP_BITS_1_5,
    STOP_BITS_2
};

enum FlowControl {
    FLOW_CONTROL_NONE,
    FLOW_CONTROL_HARDWARE,
    FLOW_CONTROL_SOFTWARE
};

class SerialPortCrossPlatform {
public:
    SerialPortCrossPlatform();
    ~SerialPortCrossPlatform();
    
    bool connect(const std::string& port, unsigned int baud_rate = 9600,
                 int data_bits = 8,
                 Parity parity = PARITY_NONE,
                 StopBits stop_bits = STOP_BITS_1,
                 FlowControl flow_control = FLOW_CONTROL_NONE);
    
    void disconnect();
    bool isConnected() const;
    
    bool write(const std::string& data);
    bool write(const std::vector<uint8_t>& data);
    
    std::string readString(size_t max_bytes = 256, int timeout_ms = 100);
    std::vector<uint8_t> readBytes(size_t max_bytes = 256, int timeout_ms = 100);
    
    // Thiết lập timeout
    void setReadTimeout(int timeout_ms);
    void setWriteTimeout(int timeout_ms);
    
private:
    // Ẩn implementation chi tiết
    class Impl;
    Impl* pimpl;
    
    // Không cho phép copy
    SerialPortCrossPlatform(const SerialPortCrossPlatform&) = delete;
    SerialPortCrossPlatform& operator=(const SerialPortCrossPlatform&) = delete;
};

#endif // SERIAL_PORT_CROSS_PLATFORM_H