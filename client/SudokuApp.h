#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <SFML/Graphics.hpp>
#include "sudoku/Board.h"
#include "sudoku/Protocol.h"
#include <thread>
#include <mutex>
#include <atomic>

class SudokuApp {
public:
    SudokuApp();
    ~SudokuApp();
    void run();

private:
    void draw();
    void onKey(sf::Keyboard::Key key);
    void networkLoop();
    void sendPacket(const Packet& pkt);

    sf::RenderWindow m_window;
    sf::Font m_font;

    SudokuBoard m_board;
    bool m_fixed[9][9] = {};
    bool m_solved = false;
    int m_selR = -1, m_selC = -1;
    std::string m_status;

    std::mutex m_boardMutex;

    int m_sock;
    struct sockaddr_in m_serverAddr;
    std::thread m_netThread;
    std::atomic<bool> m_running{ true };
};