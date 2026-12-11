#include "UdpServer.h"
#include "sudoku/Solver.h"
#include <iostream>
#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

UdpServer::UdpServer(uint16_t port) : m_port(port) {
#ifdef _WIN32
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    m_sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(m_port);
    bind(m_sock, (struct sockaddr*)&addr, sizeof(addr));
}

UdpServer::~UdpServer() {
#ifdef _WIN32
    closesocket(m_sock); WSACleanup();
#else
    close(m_sock);
#endif
}

void UdpServer::run() {
    Packet inPkt, outPkt;
    sockaddr_in clientAddr;
    socklen_t clientLen = sizeof(clientAddr);

    while (true) {
        int bytes = recvfrom(m_sock, (char*)&inPkt, sizeof(Packet), 0,
            (struct sockaddr*)&clientAddr, &clientLen);
        if (bytes != sizeof(Packet)) continue;

        char ipStr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &clientAddr.sin_addr, ipStr, INET_ADDRSTRLEN);
        std::string clientIp(ipStr);

        processPacket(inPkt, outPkt, clientIp);

        sendto(m_sock, (const char*)&outPkt, sizeof(Packet), 0,
            (struct sockaddr*)&clientAddr, clientLen);
    }
}

void UdpServer::processPacket(const Packet& in, Packet& out, const std::string& clientIp) {
    memset(&out, 0, sizeof(Packet));

    if (in.type == MsgType::ReqNewGame) {
        Session& s = m_sessions[clientIp];
        s.board = m_generator.generatePuzzle(45, s.solution);
        s.valid = true;

        out.type = MsgType::ResState;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                int v = s.board.get(r, c);
                out.grid[r][c] = v;
                out.fixed[r][c] = (v != 0) ? 1 : 0;
            }
        }
    }
    else if (in.type == MsgType::ReqMove && m_sessions.count(clientIp)) {
        Session& s = m_sessions[clientIp];
        int r = in.r, c = in.c, v = in.val;

        if (r >= 0 && r < 9 && c >= 0 && c < 9 && v >= 0 && v <= 9) {
            // Проверяем ход по правилам судоку и по эталонному решению
            if (v == 0 || (s.board.isValid(r, c, v) && s.solution.get(r, c) == v)) {
                s.board.setRaw(r, c, v);
                out.type = MsgType::ResState;
                for (int i = 0; i < 9; ++i)
                    for (int j = 0; j < 9; ++j) {
                        out.grid[i][j] = s.board.get(i, j);
                        out.fixed[i][j] = (s.solution.get(i, j) == s.board.get(i, j)) ? 1 : 0; // В этой упрощенной логике fixed = правильный
                    }
            }
            else {
                out.type = MsgType::ResError;
            }
        }
    }
}