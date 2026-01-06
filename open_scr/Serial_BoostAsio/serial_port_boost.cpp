#include "serial_port_boost.h"

SerialPortBoost::SerialPortBoost() 
    : serial_port_(nullptr), connected_(false), baud_rate_(9600) {}

SerialPortBoost::~SerialPortBoost() {
    disconnect();
}

bool SerialPortBoost::connect(const std::string& port, unsigned int baud_rate) {
    if (connected_) disconnect();
    
    try {
        serial_port_ = std::make_unique<boost::asio::serial_port>(io_service_);
        serial_port_->open(port);
        
        if (!configurePort(baud_rate)) {
            serial_port_->close();
            return false;
        }
        
        port_ = port;
        baud_rate_ = baud_rate;
        connected_ = true;
        
        // Khởi động thread cho io_service
        io_thread_ = boost::thread(boost::bind(&SerialPortBoost::runIOService, this));
        
        std::cout << "Connected to " << port << " at " << baud_rate << " baud" << std::endl;
        return true;
    }
    catch (const boost::system::system_error& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return false;
    }
}

void SerialPortBoost::runIOService() {
    boost::asio::io_service::work work(io_service_);
    io_service_.run();
}

bool SerialPortBoost::configurePort(unsigned int baud_rate) {
    try {
        if (!serial_port_) return false;
        
        // Thiết lập baud rate
        serial_port_->set_option(boost::asio::serial_port_base::baud_rate(baud_rate));
        
        // 8 bits dữ liệu
        serial_port_->set_option(boost::asio::serial_port_base::character_size(8));
        
        // No parity
        serial_port_->set_option(boost::asio::serial_port_base::parity(
            boost::asio::serial_port_base::parity::none));
        
        // 1 stop bit
        serial_port_->set_option(boost::asio::serial_port_base::stop_bits(
            boost::asio::serial_port_base::stop_bits::one));
        
        // No flow control
        serial_port_->set_option(boost::asio::serial_port_port::flow_control(
            boost::asio::serial_port_base::flow_control::none));
        
        return true;
    }
    catch (const boost::system::system_error& e) {
        std::cerr << "Configuration error: " << e.what() << std::endl;
        return false;
    }
}

void SerialPortBoost::disconnect() {
    if (connected_) {
        connected_ = false;
        
        if (serial_port_) {
            try {
                serial_port_->cancel();
                serial_port_->close();
            }
            catch (...) {
                // Ignore errors during disconnect
            }
        }
        
        io_service_.stop();
        if (io_thread_.joinable()) {
            io_thread_.join();
        }
        
        serial_port_.reset();
        std::cout << "Disconnected from " << port_ << std::endl;
    }
}

bool SerialPortBoost::isConnected() const {
    return connected_;
}

bool SerialPortBoost::write(const std::string& data) {
    if (!connected_ || !serial_port_) return false;
    
    try {
        size_t bytes_written = boost::asio::write(*serial_port_, 
            boost::asio::buffer(data.c_str(), data.length()));
        
        std::cout << "Sent: " << data << " (" << bytes_written << " bytes)" << std::endl;
        return bytes_written == data.length();
    }
    catch (const boost::system::system_error& e) {
        std::cerr << "Write error: " << e.what() << std::endl;
        return false;
    }
}

bool SerialPortBoost::write(const std::vector<uint8_t>& data) {
    if (!connected_ || !serial_port_) return false;
    
    try {
        size_t bytes_written = boost::asio::write(*serial_port_, 
            boost::asio::buffer(data.data(), data.size()));
        
        std::cout << "Sent binary data (" << bytes_written << " bytes)" << std::endl;
        return bytes_written == data.size();
    }
    catch (const boost::system::system_error& e) {
        std::cerr << "Write error: " << e.what() << std::endl;
        return false;
    }
}

std::string SerialPortBoost::readString(size_t max_bytes) {
    if (!connected_ || !serial_port_) return "";
    
    try {
        std::vector<char> buffer(max_bytes);
        boost::system::error_code ec;
        
        size_t bytes_read = serial_port_->read_some(
            boost::asio::buffer(buffer), ec);
        
        if (ec) {
            std::cerr << "Read error: " << ec.message() << std::endl;
            return "";
        }
        
        if (bytes_read > 0) {
            return std::string(buffer.data(), bytes_read);
        }
    }
    catch (const boost::system::system_error& e) {
        std::cerr << "Read error: " << e.what() << std::endl;
    }
    
    return "";
}

void SerialPortBoost::asyncRead(const boost::function<void(const boost::system::error_code&, size_t)>& handler) {
    if (!connected_ || !serial_port_) return;
    
    std::vector<char> buffer(256);
    serial_port_->async_read_some(
        boost::asio::buffer(buffer),
        handler);
}

// Các phương thức khác tương tự...