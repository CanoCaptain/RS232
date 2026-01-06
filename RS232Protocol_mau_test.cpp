// Có thể mở rộng thêm giao thức riêng
class RS232Protocol {
private:
    SerialPort& port;
    
public:
    RS232Protocol(SerialPort& serial) : port(serial) {}
    
    bool sendPacket(const std::vector<uint8_t>& data) {
        // Thêm header, checksum, v.v.
        std::vector<uint8_t> packet;
        packet.push_back(0xAA); // Start byte
        packet.insert(packet.end(), data.begin(), data.end());
        packet.push_back(calculateChecksum(data));
        
        return port.writeData(packet);
    }
    
    // ... thêm các phương thức xử lý giao thức
};