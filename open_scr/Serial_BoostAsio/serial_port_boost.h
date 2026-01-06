#ifndef SERIAL_PORT_BOOST_H
#define SERIAL_PORT_BOOST_H

#include <boost/asio.hpp>
#include <boost/asio/serial_port.hpp>
#include <boost/system/error_code.hpp>
#include <boost/system/system_error.hpp>
#include <boost/bind/bind.hpp>
#include <boost/thread.hpp>
#include <memory>
#include <string>
#include <vector>
#include <iostream>

class SerialPortBoost {
public:
    SerialPortBoost();
    ~SerialPortBoost();
    
    // Kết nối
    bool connect(const std::string& port, unsigned int baud_rate = 9600);
    void disconnect();
    bool isConnected() const;
    
    // Ghi dữ liệu
    bool write(const std::string& data);
    bool write(const std::vector<uint8_t>& data);
    
    // Đọc dữ liệu (đồng bộ)
    std::string readString(size_t max_bytes = 256);
    std::vector<uint8_t> readBytes(size_t max_bytes = 256);
    
    // Đọc dữ liệu (bất đồng bộ)
    void asyncRead(const boost::function<void(const boost::system::error_code&, size_t)>& handler);
    
    // Thiết lập
    bool setBaudRate(unsigned int baud_rate);
    bool setParity(const std::string& parity); // "none", "odd", "even"
    bool setStopBits(const std::string& stop_bits); // "1", "1.5", "2"
    bool setFlowControl(const std::string& flow_control); // "none", "hardware", "software"
    
    // Thông tin
    std::string getPort() const;
    unsigned int getBaudRate() const;
    
private:
    boost::asio::io_service io_service_;
    std::unique_ptr<boost::asio::serial_port> serial_port_;
    boost::thread io_thread_;
    bool connected_;
    std::string port_;
    unsigned int baud_rate_;
    
    void runIOService();
    bool configurePort(unsigned int baud_rate);
};

#endif // SERIAL_PORT_BOOST_H