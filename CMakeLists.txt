cmake_minimum_required(VERSION 3.10)
project(RS232_Communication)

set(CMAKE_CXX_STANDARD 11)

# Thư viện cần thiết cho Windows
if(WIN32)
    set(WIN32_LIBS kernel32 user32)
endif()

# Build lớp SerialPort
add_library(serial_port STATIC serial.cpp)

# Build Master
add_executable(master master.cpp)
target_link_libraries(master serial_port ${WIN32_LIBS})

# Build Client (Slave)
add_executable(client client.cpp)
target_link_libraries(client serial_port ${WIN32_LIBS})