#pragma once
#include "Board.h"
#include <random>

class SudokuSolver {
public:
    static bool solveRandom(SudokuBoard& board, std::mt19937& rng);
    static int countSolutions(SudokuBoard board, int limit = 2);
private:
    static bool findEmpty(const SudokuBoard& b, int& r, int& c);
    static void countRec(SudokuBoard& board, int& count, int limit);
};
