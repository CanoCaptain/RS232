#include "serial_port.h"
#include <iostream>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#endif

SerialPort::SerialPort() : opened(false) {
#ifdef _WIN32
    handle = INVALID_HANDLE_VALUE;
    readTimeout = 100; // 100ms default
    writeTimeout = 100;
#else
    fd = -1;
    readTimeout = 100;
    writeTimeout = 100;
#endif
}

SerialPort::~SerialPort() {
    close();
}

bool SerialPort::open(const std::string& portName, unsigned int baudRate) {
    if (opened) {
        close();
    }

#ifdef _WIN32
    std::string fullPortName = "\\\\.\\" + portName;
    handle = CreateFileA(fullPortName.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        std::cerr << "Failed to open port " << portName << std::endl;
        return false;
    }
#else
    fd = ::open(portName.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd == -1) {
        std::cerr << "Failed to open port " << portName << std::endl;
        return false;
    }
    // Clear the O_NDELAY flag to block on read
    fcntl(fd, F_SETFL, 0);
#endif

    if (!configure(baudRate)) {
        close();
        return false;
    }

    opened = true;
    return true;
}

void SerialPort::close() {
    if (opened) {
#ifdef _WIN32
        if (handle != INVALID_HANDLE_VALUE) {
            CloseHandle(handle);
            handle = INVALID_HANDLE_VALUE;
        }
#else
        if (fd != -1) {
            ::close(fd);
            fd = -1;
        }
#endif
        opened = false;
    }
}

bool SerialPort::isOpen() const {
    return opened;
}

bool SerialPort::configure(unsigned int baudRate) {
#ifdef _WIN32
    DCB dcb = {0};
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(handle, &dcb)) {
        std::cerr << "GetCommState failed" << std::endl;
        return false;
    }

    dcb.BaudRate = baudRate;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;

    if (!SetCommState(handle, &dcb)) {
        std::cerr << "SetCommState failed" << std::endl;
        return false;
    }

    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout = readTimeout;
    timeouts.ReadTotalTimeoutConstant = readTimeout;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    timeouts.WriteTotalTimeoutConstant = writeTimeout;
    timeouts.WriteTotalTimeoutMultiplier = 10;
    if (!SetCommTimeouts(handle, &timeouts)) {
        std::cerr << "SetCommTimeouts failed" << std::endl;
        return false;
    }
#else
    struct termios options;
    if (tcgetattr(fd, &options) != 0) {
        std::cerr << "tcgetattr failed" << std::endl;
        return false;
    }

    // Set baud rate
    speed_t speed;
    switch (baudRate) {
        case 9600: speed = B9600; break;
        case 19200: speed = B19200; break;
        case 38400: speed = B38400; break;
        case 57600: speed = B57600; break;
        case 115200: speed = B115200; break;
        default: speed = B9600; break;
    }
    cfsetispeed(&options, speed);
    cfsetospeed(&options, speed);

    // 8N1
    options.c_cflag &= ~PARENB;
    options.c_cflag &= ~CSTOPB;
    options.c_cflag &= ~CSIZE;
    options.c_cflag |= CS8;
    options.c_cflag |= (CLOCAL | CREAD);

    // Disable hardware flow control
    options.c_cflag &= ~CRTSCTS;

    // Raw input
    options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);

    // Raw output
    options.c_oflag &= ~OPOST;

    // Set timeouts
    options.c_cc[VMIN] = 0; // Non-blocking read
    options.c_cc[VTIME] = readTimeout / 100; // Timeout in tenths of a second

    if (tcsetattr(fd, TCSANOW, &options) != 0) {
        std::cerr << "tcsetattr failed" << std::endl;
        return false;
    }
#endif

    return true;
}

bool SerialPort::write(const std::string& data) {
    if (!opened) return false;

#ifdef _WIN32
    DWORD bytesWritten;
    if (!WriteFile(handle, data.c_str(), static_cast<DWORD>(data.length()), &bytesWritten, NULL)) {
        std::cerr << "WriteFile failed" << std::endl;
        return false;
    }
    return bytesWritten == data.length();
#else
    ssize_t bytesWritten = ::write(fd, data.c_str(), data.length());
    if (bytesWritten < 0) {
        std::cerr << "write failed" << std::endl;
        return false;
    }
    return static_cast<size_t>(bytesWritten) == data.length();
#endif
}

bool SerialPort::write(const std::vector<uint8_t>& data) {
    if (!opened) return false;

#ifdef _WIN32
    DWORD bytesWritten;
    if (!WriteFile(handle, data.data(), static_cast<DWORD>(data.size()), &bytesWritten, NULL)) {
        std::cerr << "WriteFile failed" << std::endl;
        return false;
    }
    return bytesWritten == data.size();
#else
    ssize_t bytesWritten = ::write(fd, data.data(), data.size());
    if (bytesWritten < 0) {
        std::cerr << "write failed" << std::endl;
        return false;
    }
    return static_cast<size_t>(bytesWritten) == data.size();
#endif
}

std::string SerialPort::readString() {
    if (!opened) return "";

    const size_t BUFFER_SIZE = 256;
    char buffer[BUFFER_SIZE];
    size_t totalRead = 0;

#ifdef _WIN32
    DWORD bytesRead;
    if (!ReadFile(handle, buffer, BUFFER_SIZE - 1, &bytesRead, NULL)) {
        std::cerr << "ReadFile failed" << std::endl;
        return "";
    }
    totalRead = bytesRead;
#else
    ssize_t bytesRead = ::read(fd, buffer, BUFFER_SIZE - 1);
    if (bytesRead < 0) {
        std::cerr << "read failed" << std::endl;
        return "";
    }
    totalRead = bytesRead;
#endif

    if (totalRead > 0) {
        buffer[totalRead] = '\0';
        return std::string(buffer);
    }
    return "";
}

std::vector<uint8_t> SerialPort::readBytes(size_t maxBytes) {
    std::vector<uint8_t> data;
    if (!opened || maxBytes == 0) return data;

    data.resize(maxBytes);
#ifdef _WIN32
    DWORD bytesRead;
    if (!ReadFile(handle, data.data(), static_cast<DWORD>(maxBytes), &bytesRead, NULL)) {
        std::cerr << "ReadFile failed" << std::endl;
        return std::vector<uint8_t>();
    }
    data.resize(bytesRead);
#else
    ssize_t bytesRead = ::read(fd, data.data(), maxBytes);
    if (bytesRead < 0) {
        std::cerr << "read failed" << std::endl;
        return std::vector<uint8_t>();
    }
    data.resize(bytesRead);
#endif
    return data;
}

bool SerialPort::readByte(uint8_t& byte) {
    if (!opened) return false;

#ifdef _WIN32
    DWORD bytesRead;
    if (!ReadFile(handle, &byte, 1, &bytesRead, NULL)) {
        std::cerr << "ReadFile failed" << std::endl;
        return false;
    }
    return bytesRead == 1;
#else
    ssize_t bytesRead = ::read(fd, &byte, 1);
    if (bytesRead < 0) {
        std::cerr << "read failed" << std::endl;
        return false;
    }
    return bytesRead == 1;
#endif
}

void SerialPort::setReadTimeout(int timeout) {
    readTimeout = timeout;
    if (opened) {
        // Reconfigure the port with new timeout
        // Note: For simplicity, we don't store the baud rate, so we cannot reconfigure here.
        // In a more complete implementation, you might want to store the baud rate and other settings.
    }
}

void SerialPort::setWriteTimeout(int timeout) {
    writeTimeout = timeout;
    if (opened) {
        // Similarly, reconfigure if needed
    }
}