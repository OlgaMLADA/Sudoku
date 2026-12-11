#pragma once
#include <cstdint>

enum class MsgType : uint8_t {
    ReqNewGame, // Клиент просит новую игру
    ReqMove,    // Клиент делает ход
    ResState,   // Сервер присылает обновленное поле
    ResError    // Сервер сообщает об ошибке (нарушение правил)
};

struct Packet {
    MsgType type;
    uint8_t r, c, val;
    uint8_t grid[9][9];
    uint8_t fixed[9][9];
};