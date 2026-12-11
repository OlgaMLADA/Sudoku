#include "sudoku/Generator.h"
#include "sudoku/Solver.h"
#include <algorithm>
#include <vector>

// Реализация Solver
bool SudokuSolver::solveRandom(SudokuBoard& board, std::mt19937& rng) {
    int r, c;
    if (!findEmpty(board, r, c)) return true;
    std::array<int, 9> nums = { 1,2,3,4,5,6,7,8,9 };
    std::shuffle(nums.begin(), nums.end(), rng);
    for (int v : nums) {
        if (board.isValid(r, c, v)) {
            board.setRaw(r, c, v);
            if (solveRandom(board, rng)) return true;
            board.setRaw(r, c, 0);
        }
    }
    return false;
}
bool SudokuSolver::findEmpty(const SudokuBoard& b, int& r, int& c) {
    for (r = 0; r < 9; ++r)
        for (c = 0; c < 9; ++c)
            if (b.get(r, c) == 0) return true;
    return false;
}
int SudokuSolver::countSolutions(SudokuBoard board, int limit) {
    int count = 0;
    countRec(board, count, limit);
    return count;
}
void SudokuSolver::countRec(SudokuBoard& board, int& count, int limit) {
    if (count >= limit) return;
    int r, c;
    if (!findEmpty(board, r, c)) { ++count; return; }
    for (int v = 1; v <= 9; ++v) {
        if (board.isValid(r, c, v)) {
            board.setRaw(r, c, v);
            countRec(board, count, limit);
            board.setRaw(r, c, 0);
            if (count >= limit) return;
        }
    }
}

// Реализация Generator
SudokuGenerator::SudokuGenerator(unsigned seed) : m_rng(seed) {}

SudokuBoard SudokuGenerator::generateFull() {
    SudokuBoard b;
    SudokuSolver::solveRandom(b, m_rng);
    return b;
}

SudokuBoard SudokuGenerator::generatePuzzle(int holes, SudokuBoard& solutionOut) {
    solutionOut = generateFull();
    SudokuBoard b = solutionOut;
    std::vector<std::pair<int, int>> cells;
    for (int r = 0; r < 9; ++r)
        for (int c = 0; c < 9; ++c) cells.push_back({ r, c });
    std::shuffle(cells.begin(), cells.end(), m_rng);
    int removed = 0;
    for (auto [r, c] : cells) {
        if (removed >= holes) break;
        int saved = b.get(r, c);
        b.setRaw(r, c, 0);
        if (SudokuSolver::countSolutions(b, 2) != 1) b.setRaw(r, c, saved);
        else ++removed;
    }
    return b;
}