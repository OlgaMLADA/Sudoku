#pragma once
#include "sudoku/Generator.h"
#include "sudoku/Protocol.h"
#include <map>
#include <string>

class UdpServer {
public:
    UdpServer(uint16_t port);
    ~UdpServer();
    void run();

private:
    struct Session {
        SudokuBoard board;
        SudokuBoard solution;
        bool valid = false;
    };

    void processPacket(const Packet& in, Packet& out, const std::string& clientIp);

    uint16_t m_port;
    int m_sock;
    std::map<std::string, Session> m_sessions;
    SudokuGenerator m_generator;
};