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

//Что делает при создании приложения:
//1.Создаёт окно SFML 700×760 с заголовком "Sudoku".
//2.Загружает шрифт: перебирает пути fontPaths — сначала локальные(fonts / DejaVuSans.ttf), 
// затем системные(C : / Windows / Fonts / arial.ttf, Linux / macOS).
// Как только m_font.loadFromFile(p) вернул true — печатает "Loaded font: ..." и выходит из цикла.
// Если ни один не подошёл — выводит ошибку.
//3.Устанавливает начальный статус m_status = T("gui.waiting") («Ожидание сервера...»).
//4.Инициализирует сеть :
//На Windows вызывает WSAStartup.
//Создаёт UDP - сокет socket(AF_INET, SOCK_DGRAM, 0).
//Заполняет адрес сервера : 127.0.0.1, порт 8080.
//Отправляет стартовый пакет MsgType::ReqNewGame(«дай новую игру»).
//5.Запускает фоновый поток m_netThread на функцию networkLoop() — чтобы приём пакетов не тормозил отрисовку окна.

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

//Вызывается при закрытии окна/программы:
//Ставит флаг m_running = false — даёт сигнал сетевому потоку завершиться.
//m_netThread.join() — дожидается окончания потока.
//Закрывает сокет closesocket и вызывает WSACleanup() (на Windows).

SudokuApp::~SudokuApp() {
    m_running = false;
    if (m_netThread.joinable()) m_netThread.join();
#ifdef _WIN32
    closesocket(m_sock); WSACleanup();
#else
    close(m_sock);
#endif
}

void SudokuApp::sendPacket(const Packet& pkt) { //Отправляет UDP-пакет на сервер: 
                                                //Вызывает sendto(...) с адресом m_serverAddr(127.0.0.1:8080).
                                                //Передаёт сырые байты структуры Packet(её размер sizeof(Packet)).
                                                //Используется и для стартового запроса игры, и для отправки ходов.
    sendto(m_sock, (const char*)&pkt, sizeof(Packet), 0,
        (struct sockaddr*)&m_serverAddr, sizeof(m_serverAddr));
}

void SudokuApp::networkLoop() {     //  Определение метода класса SudokuApp. Выполняется в отдельном потоке (m_netThread), запущенном в конструкторе.     
    Packet pkt;     //Локальная переменная для приёма одного UDP-пакета. Сюда recvfrom запишет байты, пришедшие от сервера.
    sockaddr_in from; socklen_t fromLen = sizeof(from); //from — структура, куда recvfrom запишет адрес и порт отправителя (сервера).
      //fromLen — размер этой структуры; recvfrom принимает его по указателю и может изменить.
      //(Нюанс: в Windows MSVC иногда нужен int fromLen, а не socklen_t.И перед каждым recvfrom в цикле лучше снова писать fromLen = sizeof(from);.)
    while (m_running) { //Бесконечный цикл, пока приложение живо. m_running — std::atomic<bool>, изначально true; деструктор ставит false, чтобы поток завершился.
        //Блокирующий приём UDP-датаграммы:
        //m_sock — сокет клиента;
        //(char*)&pkt — буфер, куда положить данные;
        //sizeof(Packet) — максимальный размер буфера;
        // 0 — флаги;
        //(struct sockaddr*)&from и& fromLen — куда записать адрес отправителя.
        //Возвращает число принятых байт, -1 / SOCKET_ERROR при ошибке или таймауте.
        int bytes = recvfrom(m_sock, (char*)&pkt, sizeof(Packet), 0, (struct sockaddr*)&from, &fromLen);
        if (bytes == sizeof(Packet)) { //Проверка, что пришёл ровно один целый Packet, а не обрывок/мусор. 
            //Если размер не совпал (например, sizeof(Packet) на клиенте и сервере разный) — пакет молча игнорируется, и клиент остаётся в «Ожидании сервера...».
            std::lock_guard<std::mutex> lock(m_boardMutex); //Захват мьютекса на время обработки пакета. 
            //Нужен, чтобы фоновый поток не менял m_board, m_fixed, m_solved, m_status одновременно с draw() или onKey(). Освобождается автоматически при выходе из блока if (bytes == ...) (RAII).
            if (pkt.type == MsgType::ResState) { //Ветка «сервер прислал состояние поля» (новый пазл, ответ на ход или результат генерации).
                for (int r = 0; r < 9; ++r) {
                    for (int c = 0; c < 9; ++c) {
                        m_board.setRaw(r, c, pkt.grid[r][c]);
                        m_fixed[r][c] = pkt.fixed[r][c] != 0;
                    }
                }
                if (m_board.isComplete()) { //метод SudokuBoard проверяет: нет пустых клеток и нет дублей в строках, столбцах и блоках 3×3.
                    m_solved = true; //помечает игру как решённую
                    m_status = T("gui.status.solved"); //берёт из Local строку «Поздравляем! Судоку решено!».
                }
                else {
                    m_status = T("gui.status.ok"); //если поле ещё не заполнено, ставит статус «Всё верно: конфликтов и ошибок нет».
                }
            }
            else if (pkt.type == MsgType::ResError) { //Ветка «сервер отклонил ход игрока» (например, цифра нарушает правило или клетка фиксированная).
                m_status = T("gui.status.rule"); //Устанавливает статус «Нарушение правил: цифра уже есть в строке/столбце/квадрате».
            }
        }
    }
}

void SudokuApp::run() { //Точка входа в главный цикл приложения. Вызывается из main() после создания объекта SudokuApp и загрузки шрифта/сокета.
    while (m_window.isOpen()) { //Главный цикл программы. Пока окно SFML открыто, каждый кадр:
                                //обрабатываются события, рисуется новый кадр.
                                //Когда пользователь закрывает окно, isOpen() становится false, и цикл завершается.
        sf::Event ev;       //Локальная переменная для хранения одного события SFML (закрытие, клик, нажатие клавиши и т. д.).
        while (m_window.pollEvent(ev)) {    //Извлекает из очереди SFML все накопившиеся события по одному. 
            //pollEvent возвращает true, пока очередь не пуста. Внутренний while нужен, чтобы за один кадр обработать сразу все события (например, быстрое нажатие нескольких клавиш).
            if (ev.type == sf::Event::Closed) m_window.close(); //Обработка нажатия на крестик окна. Закрывает окно; на следующей итерации внешнего while m_window.isOpen() вернёт false.
            else if (ev.type == sf::Event::MouseButtonPressed && ev.mouseButton.button == sf::Mouse::Left) { //Проверяет, что:
                //это событие нажатия кнопки мыши(MouseButtonPressed),нажата именно левая кнопка(sf::Mouse::Left).
                //Если да — переходит к обработке клика по доске.
                
                // Обработка клика по доске
                int x = ev.mouseButton.x, y = ev.mouseButton.y;//Достаёт пиксельные координаты курсора в момент клика. Начало координат (0, 0) — левый верхний угол окна.
                if (x >= 98 && x < 98 + 504 && y >= 70 && y < 70 + 504) {//Проверка, попал ли клик внутрь поля 9×9:
                    //98 — отступ доски от левого края окна(BOARD_X);70 — отступ сверху(BOARD_Y);504 — ширина / высота доски(9 * 56, где 56 — размер клетки CELL).
                    //Если клик вне доски — координаты выбора не меняются.
                    std::lock_guard<std::mutex> lock(m_boardMutex);//Захват мьютекса на время изменения m_selC и m_selR. 
                     //Это защищает данные от гонки с фоновым сетевым потоком networkLoop(), который тоже может обращаться к состоянию игры. Мьютекс автоматически освободится при выходе из блока if.
                    m_selC = (x - 98) / 56; //Вычисляет индекс столбца (0..8): вычитаем отступ 98, получаем координату внутри доски;
                    //целочисленно делим на ширину клетки 56. Пример: клик в x = 98 →(0) / 56 = 0 (первый столбец); x = 153 → 55 / 56 = 0; x = 154 → 56 / 56 = 1 (второй столбец).
                    m_selR = (y - 70) / 56;//То же самое для строки, но с вертикальным отступом 70.
                }
            }
            else if (ev.type == sf::Event::KeyPressed) onKey(ev.key.code);//Если событие — нажатие клавиши, вызывает onKey(...) 
            //и передаёт код нажатой клавиши. Внутри onKey уже определяется, цифра это (1..9), 
            //Backspace или что-то другое, и при необходимости отправляется пакет ReqMove серверу.
        }
        draw(); //отрисовка
    }
}

void SudokuApp::onKey(sf::Keyboard::Key key) {//Определение метода. Вызывается из run() при получении события sf::Event::KeyPressed; параметр key — код нажатой клавиши.
    if (m_selR < 0) return;//Проверка, выбрана ли какая-нибудь клетка. Изначально m_selR = -1 (и m_selC = -1), пока игрок не кликнул по доске. Если клетка не выбрана — клавиатурный ввод игнорируется.
    std::lock_guard<std::mutex> lock(m_boardMutex);//Захват мьютекса на всю оставшуюся часть функции. 
    //Нужен, чтобы фоновый поток networkLoop() не изменил m_fixed, m_solved, m_board во время проверок. Освободится автоматически при выходе из функции (RAII).
    if (m_fixed[m_selR][m_selC] || m_solved) return;//Запрет ввода в двух случаях:
    //m_fixed[r][c] == true — клетка задана изначально, её менять нельзя;
    //m_solved == true — судоку уже решено / показано решение. В обоих случаях функция тихо завершается.

    int v = -1; //Переменная для значения, которое нужно отправить: 1..9 — поставить цифру, 0 — очистить клетку, -1 — «клавиша не относится к вводу цифр».
    if (key >= sf::Keyboard::Num1 && key <= sf::Keyboard::Num9) v = key - sf::Keyboard::Num1 + 1;
    //Если нажата цифра верхнего ряда (1..9): В SFML перечисления Num1..Num9 идут подряд с шагом 1;
    //key - sf::Keyboard::Num1 даёт 0..8;+1 превращает в 1..9. Пример: Num5 - Num1 + 1 = 4 + 1 = 5.
    else if (key >= sf::Keyboard::Numpad1 && key <= sf::Keyboard::Numpad9) v = key - sf::Keyboard::Numpad1 + 1;
    //То же самое для цифрового блока (NumPad справа). Нужно, потому что коды клавиш там отдельные (Numpad1..Numpad9).
    else if (key == sf::Keyboard::BackSpace) v = 0;//BackSpace трактуется как «очистить клетку». Значение 0 совпадает с SudokuBoard::EMPTY.

    if (v >= 0) { //Если v осталось -1 (например, нажали Shift, Enter, A), ничего не отправляем. Иначе формируем ход.
        Packet pkt{}; pkt.type = MsgType::ReqMove; //Packet pkt{}; — value-инициализация: все поля структуры обнуляются (grid, fixed и прочее — нули), чтобы в сеть не ушёл мусор.
        //pkt.type = MsgType::ReqMove; — тип пакета «запрос хода».
        pkt.r = m_selR; pkt.c = m_selC; pkt.val = v; //Заполняются координаты выбранной клетки (0..8) и значение (0..9).
        sendPacket(pkt); //Отправка пакета на сервер (127.0.0.1:8080).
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