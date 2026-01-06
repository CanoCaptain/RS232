#ifndef SERIAL_PORT_H
#define SERIAL_PORT_H

#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#endif
#include <cstdint>

class SerialPort {
public:
    SerialPort();
    ~SerialPort();

    // Mở cổng serial
    bool open(const std::string& portName, unsigned int baudRate = 9600);
    // Đóng cổng
    void close();
    // Kiểm tra cổng đã mở chưa
    bool isOpen() const;

    // Ghi dữ liệu
    bool write(const std::string& data);
    bool write(const std::vector<uint8_t>& data);
    // Đọc dữ liệu
    std::string readString();
    std::vector<uint8_t> readBytes(size_t maxBytes = 256);
    // Đọc một byte
    bool readByte(uint8_t& byte);

    // Thiết lập timeout (đơn vị: milliseconds)
    void setReadTimeout(int timeout);
    void setWriteTimeout(int timeout);

private:
#ifdef _WIN32
    HANDLE handle;
    DWORD readTimeout;
    DWORD writeTimeout;
#else
    int fd;
    int readTimeout; // milliseconds
    int writeTimeout;
#endif
    bool opened;

    // Cấu hình cổng
    bool configure(unsigned int baudRate);
};

#endif // SERIAL_PORT_H