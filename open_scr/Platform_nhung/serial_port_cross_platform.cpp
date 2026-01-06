#include "serial_port_cross_platform.h"

#ifdef _WIN32
    #include <windows.h>
#else
    #include <fcntl.h>
    #include <termios.h>
    #include <unistd.h>
    #include <sys/ioctl.h>
#endif

#include <iostream>
#include <chrono>
#include <thread>

class SerialPortCrossPlatform::Impl {
private:
#ifdef _WIN32
    HANDLE handle;
#else
    int fd;
#endif
    bool connected;
    std::string port;
    int read_timeout_ms;
    int write_timeout_ms;
    
public:
    Impl() : 
#ifdef _WIN32
        handle(INVALID_HANDLE_VALUE),
#else
        fd(-1),
#endif
        connected(false), read_timeout_ms(100), write_timeout_ms(100) {}
    
    ~Impl() {
        disconnect();
    }
    
    bool connect(const std::string& port, unsigned int baud_rate,
                 int data_bits, Parity parity, StopBits stop_bits, 
                 FlowControl flow_control) {
        
        disconnect();
        
#ifdef _WIN32
        // Windows implementation
        std::string full_port_name = "\\\\.\\" + port;
        handle = CreateFileA(full_port_name.c_str(),
                            GENERIC_READ | GENERIC_WRITE,
                            0,
                            NULL,
                            OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL,
                            NULL);
        
        if (handle == INVALID_HANDLE_VALUE) {
            return false;
        }
        
        // Cấu hình DCB
        DCB dcb = {0};
        dcb.DCBlength = sizeof(dcb);
        
        if (!GetCommState(handle, &dcb)) {
            CloseHandle(handle);
            return false;
        }
        
        dcb.BaudRate = baud_rate;
        dcb.ByteSize = data_bits;
        dcb.Parity = (parity == PARITY_NONE) ? NOPARITY : 
                     (parity == PARITY_ODD) ? ODDPARITY : EVENPARITY;
        dcb.StopBits = (stop_bits == STOP_BITS_1) ? ONESTOPBIT :
                       (stop_bits == STOP_BITS_2) ? TWOSTOPBITS : ONE5STOPBITS;
        
        // Flow control
        dcb.fOutxCtsFlow = (flow_control == FLOW_CONTROL_HARDWARE);
        dcb.fRtsControl = (flow_control == FLOW_CONTROL_HARDWARE) ? RTS_CONTROL_HANDSHAKE : RTS_CONTROL_ENABLE;
        
        if (!SetCommState(handle, &dcb)) {
            CloseHandle(handle);
            return false;
        }
        
        // Thiết lập timeout
        COMMTIMEOUTS timeouts = {0};
        timeouts.ReadIntervalTimeout = read_timeout_ms;
        timeouts.ReadTotalTimeoutConstant = read_timeout_ms;
        timeouts.ReadTotalTimeoutMultiplier = 10;
        timeouts.WriteTotalTimeoutConstant = write_timeout_ms;
        timeouts.WriteTotalTimeoutMultiplier = 10;
        
        if (!SetCommTimeouts(handle, &timeouts)) {
            CloseHandle(handle);
            return false;
        }
#else
        // Linux/POSIX implementation
        fd = ::open(port.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);
        if (fd == -1) {
            return false;
        }
        
        // Lấy cấu hình hiện tại
        termios options;
        tcgetattr(fd, &options);
        
        // Set baud rate
        speed_t speed;
        switch (baud_rate) {
            case 9600: speed = B9600; break;
            case 19200: speed = B19200; break;
            case 38400: speed = B38400; break;
            case 57600: speed = B57600; break;
            case 115200: speed = B115200; break;
            case 230400: speed = B230400; break;
            default: speed = B9600; break;
        }
        cfsetispeed(&options, speed);
        cfsetospeed(&options, speed);
        
        // 8N1
        options.c_cflag &= ~PARENB; // No parity
        options.c_cflag &= ~CSTOPB; // 1 stop bit
        options.c_cflag &= ~CSIZE;  // Clear data bits
        options.c_cflag |= CS8;     // 8 data bits
        
        // Raw input
        options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
        
        // Raw output
        options.c_oflag &= ~OPOST;
        
        // No flow control
        options.c_cflag &= ~CRTSCTS;
        
        // Enable receiver and set local mode
        options.c_cflag |= (CLOCAL | CREAD);
        
        // Set parity
        if (parity != PARITY_NONE) {
            options.c_cflag |= PARENB;
            if (parity == PARITY_ODD) {
                options.c_cflag |= PARODD;
            }
        }
        
        // Set timeout
        options.c_cc[VMIN] = 0;
        options.c_cc[VTIME] = read_timeout_ms / 100; // VTIME is in tenths of seconds
        
        // Apply settings
        tcsetattr(fd, TCSANOW, &options);
        
        // Clear O_NDELAY to make read blocking
        fcntl(fd, F_SETFL, 0);
#endif
        
        this->port = port;
        connected = true;
        return true;
    }
    
    void disconnect() {
        if (connected) {
#ifdef _WIN32
            if (handle != INVALID_HANDLE_VALUE) {
                CloseHandle(handle);
                handle = INVALID_HANDLE_VALUE;
            }
#else
            if (fd != -1) {
                close(fd);
                fd = -1;
            }
#endif
            connected = false;
        }
    }
    
    bool write(const std::string& data) {
        if (!connected) return false;
        
#ifdef _WIN32
        DWORD bytes_written;
        return WriteFile(handle, data.c_str(), data.length(), &bytes_written, NULL) &&
               bytes_written == data.length();
#else
        ssize_t bytes_written = ::write(fd, data.c_str(), data.length());
        return bytes_written == static_cast<ssize_t>(data.length());
#endif
    }
    
    std::string readString(size_t max_bytes, int timeout_ms) {
        if (!connected) return "";
        
        std::string result;
        char buffer[256];
        
        auto start_time = std::chrono::steady_clock::now();
        
        while (result.length() < max_bytes) {
#ifdef _WIN32
            DWORD bytes_read;
            if (ReadFile(handle, buffer, sizeof(buffer), &bytes_read, NULL) && bytes_read > 0) {
                result.append(buffer, bytes_read);
            }
#else
            ssize_t bytes_read = ::read(fd, buffer, sizeof(buffer));
            if (bytes_read > 0) {
                result.append(buffer, bytes_read);
            }
#endif
            
            // Check timeout
            auto current_time = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - start_time).count();
            
            if (elapsed > timeout_ms) {
                break;
            }
            
            if (bytes_read == 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }
        
        return result;
    }
    
    bool isConnected() const { return connected; }
};

// Implement SerialPortCrossPlatform methods
SerialPortCrossPlatform::SerialPortCrossPlatform() : pimpl(new Impl()) {}
SerialPortCrossPlatform::~SerialPortCrossPlatform() { delete pimpl; }

bool SerialPortCrossPlatform::connect(const std::string& port, unsigned int baud_rate,
                                     int data_bits, Parity parity, StopBits stop_bits,
                                     FlowControl flow_control) {
    return pimpl->connect(port, baud_rate, data_bits, parity, stop_bits, flow_control);
}

void SerialPortCrossPlatform::disconnect() { pimpl->disconnect(); }
bool SerialPortCrossPlatform::isConnected() const { return pimpl->isConnected(); }
bool SerialPortCrossPlatform::write(const std::string& data) { return pimpl->write(data); }
std::string SerialPortCrossPlatform::readString(size_t max_bytes, int timeout_ms) {
    return pimpl->readString(max_bytes, timeout_ms);
}