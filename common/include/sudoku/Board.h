#pragma once
#include <array>

class SudokuBoard {
public:
    static constexpr int SIZE = 9;
    static constexpr int EMPTY = 0;

    SudokuBoard() { clear(); }
    void clear() { for (auto& r : m_grid) for (int& v : r) v = EMPTY; }
    int get(int r, int c) const { return m_grid[r][c]; }
    void setRaw(int r, int c, int v) { m_grid[r][c] = v; }

    bool isValid(int r, int c, int v) const {
        if (v < 1 || v > 9) return false;
        for (int i = 0; i < SIZE; ++i) if (m_grid[r][i] == v) return false;
        for (int i = 0; i < SIZE; ++i) if (m_grid[i][c] == v) return false;
        int br = (r / 3) * 3, bc = (c / 3) * 3;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                if (m_grid[br + i][bc + j] == v) return false;
        return true;
    }
    bool isComplete() const {
        for (int r = 0; r < SIZE; ++r)
            for (int c = 0; c < SIZE; ++c)
                if (m_grid[r][c] == EMPTY) return false;
        return true;
    }
private:
    std::array<std::array<int, SIZE>, SIZE> m_grid;
};
