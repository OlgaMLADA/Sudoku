#include "SudokuApp.h"
#include "i18n/Local.h"
#include <iostream>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

SudokuApp::SudokuApp() : m_window(sf::VideoMode(700, 760), "Sudoku") {
    const char* fontPaths[] = {
        "fonts/DejaVuSans.ttf",
        "DejaVuSans.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf"
    };
    bool fontLoaded = false;
    for (const char* p : fontPaths) {
        if (m_font.loadFromFile(p)) {
            std::cout << "Loaded font: " << p << "\n";
            fontLoaded = true;
            break;
        }
    }
    if (!fontLoaded) {
        std::cerr << "Font not found in any path!\n";
    }
    m_status = T("gui.waiting");

    // Инициализация сокета
#ifdef _WIN32
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    m_sock = socket(AF_INET, SOCK_DGRAM, 0);
    m_serverAddr.sin_family = AF_INET;
    m_serverAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &m_serverAddr.sin_addr);

    // Запрос новой игры у сервера
    Packet pkt{}; pkt.type = MsgType::ReqNewGame;
    sendPacket(pkt);

    // Поток для приема данных
    m_netThread = std::thread(&SudokuApp::networkLoop, this);
}

SudokuApp::~SudokuApp() {
    m_running = false;
    if (m_netThread.joinable()) m_netThread.join();
#ifdef _WIN32
    closesocket(m_sock); WSACleanup();
#else
    close(m_sock);
#endif
}

void SudokuApp::sendPacket(const Packet& pkt) {
    sendto(m_sock, (const char*)&pkt, sizeof(Packet), 0,
        (struct sockaddr*)&m_serverAddr, sizeof(m_serverAddr));
}

void SudokuApp::networkLoop() {
    Packet pkt;
    sockaddr_in from; socklen_t fromLen = sizeof(from);
    while (m_running) {
        int bytes = recvfrom(m_sock, (char*)&pkt, sizeof(Packet), 0, (struct sockaddr*)&from, &fromLen);
        if (bytes == sizeof(Packet)) {
            std::lock_guard<std::mutex> lock(m_boardMutex);
            if (pkt.type == MsgType::ResState) {
                for (int r = 0; r < 9; ++r) {
                    for (int c = 0; c < 9; ++c) {
                        m_board.setRaw(r, c, pkt.grid[r][c]);
                        m_fixed[r][c] = pkt.fixed[r][c] != 0;
                    }
                }
                if (m_board.isComplete()) {
                    m_solved = true;
                    m_status = T("gui.status.solved");
                }
                else {
                    m_status = T("gui.status.ok");
                }
            }
            else if (pkt.type == MsgType::ResError) {
                m_status = T("gui.status.rule");
            }
        }
    }
}

void SudokuApp::run() {
    while (m_window.isOpen()) {
        sf::Event ev;
        while (m_window.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed) m_window.close();
            else if (ev.type == sf::Event::MouseButtonPressed && ev.mouseButton.button == sf::Mouse::Left) {
                // Обработка клика по доске
                int x = ev.mouseButton.x, y = ev.mouseButton.y;
                if (x >= 98 && x < 98 + 504 && y >= 70 && y < 70 + 504) {
                    std::lock_guard<std::mutex> lock(m_boardMutex);
                    m_selC = (x - 98) / 56;
                    m_selR = (y - 70) / 56;
                }
            }
            else if (ev.type == sf::Event::KeyPressed) onKey(ev.key.code);
        }
        draw();
    }
}

void SudokuApp::onKey(sf::Keyboard::Key key) {
    if (m_selR < 0) return;
    std::lock_guard<std::mutex> lock(m_boardMutex);
    if (m_fixed[m_selR][m_selC] || m_solved) return;

    int v = -1;
    if (key >= sf::Keyboard::Num1 && key <= sf::Keyboard::Num9) v = key - sf::Keyboard::Num1 + 1;
    else if (key >= sf::Keyboard::Numpad1 && key <= sf::Keyboard::Numpad9) v = key - sf::Keyboard::Numpad1 + 1;
    else if (key == sf::Keyboard::BackSpace) v = 0;

    if (v >= 0) {
        Packet pkt{}; pkt.type = MsgType::ReqMove;
        pkt.r = m_selR; pkt.c = m_selC; pkt.val = v;
        sendPacket(pkt);
    }
}

// Вспомогательная функция для безопасного перевода строк в SFML
sf::String toSfString(const std::string& str) {
    return sf::String::fromUtf8(str.begin(), str.end());
}

void SudokuApp::draw() {
    m_window.clear(sf::Color(250, 250, 250));

    // Блокировка мьютексом на время отрисовки, чтобы сетевой поток не менял данные
    std::lock_guard<std::mutex> lock(m_boardMutex);

    // 1. Отрисовка заголовка
    std::string titleStr = T("gui.title");
    sf::Text title;
    title.setFont(m_font);
    title.setString(toSfString(titleStr));
    title.setCharacterSize(28);
    title.setFillColor(sf::Color(33, 33, 33));
    title.setStyle(sf::Text::Bold);
    title.setPosition(98, 18);
    m_window.draw(title);

    // 2. Отрисовка сетки и цифр
    const int CELL = 56;
    const int BOARD_X = 98;
    const int BOARD_Y = 70;

    for (int r = 0; r < 9; ++r) {
        for (int c = 0; c < 9; ++c) {
            float x = BOARD_X + c * CELL;
            float y = BOARD_Y + r * CELL;

            // Фон клетки
            sf::RectangleShape cell({ (float)CELL, (float)CELL });
            cell.setPosition(x, y);
            if (m_selR == r && m_selC == c)
                cell.setFillColor(sf::Color(187, 222, 251)); // Синий (выделение)
            else if (m_fixed[r][c])
                cell.setFillColor(sf::Color(235, 235, 235)); // Серый (неизменяемые)
            else
                cell.setFillColor(sf::Color::White);
            m_window.draw(cell);

            // Цифры
            int v = m_board.get(r, c);
            if (v != 0) {
                sf::Text t;
                t.setFont(m_font);
                t.setString(std::to_string(v));
                t.setCharacterSize(24);
                t.setStyle(sf::Text::Bold);
                t.setFillColor(m_fixed[r][c] ? sf::Color(33, 33, 33) : sf::Color(21, 101, 192));

                // Центрирование цифры
                sf::FloatRect b = t.getLocalBounds();
                t.setPosition(x + (CELL - b.width) / 2 - b.left, y + (CELL - b.height) / 2 - b.top);
                m_window.draw(t);
            }
        }
    }

    // 3. Отрисовка линий сетки (тонкие и толстые)
    for (int i = 0; i <= 9; ++i) {
        float thickness = (i % 3 == 0) ? 2.0f : 1.0f;
        sf::Color col = (i % 3 == 0) ? sf::Color(50, 50, 50) : sf::Color(190, 190, 190);

        sf::RectangleShape h({ (float)(CELL * 9) + thickness, thickness });
        h.setPosition(BOARD_X, BOARD_Y + i * CELL);
        h.setFillColor(col);
        m_window.draw(h);

        sf::RectangleShape v({ thickness, (float)(CELL * 9) + thickness });
        v.setPosition(BOARD_X + i * CELL, BOARD_Y);
        v.setFillColor(col);
        m_window.draw(v);
    }

    // 4. Отрисовка статуса (в самом низу)
    sf::Text statusText;
    statusText.setFont(m_font);
    statusText.setString(toSfString(m_status));
    statusText.setCharacterSize(16);
    statusText.setFillColor(sf::Color(60, 60, 60));
    statusText.setPosition(98, BOARD_Y + CELL * 9 + 20);
    m_window.draw(statusText);

    m_window.display();
}