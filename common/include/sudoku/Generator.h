#pragma once
#include "Board.h"
#include <random>

class SudokuGenerator {
public:
    SudokuGenerator(unsigned seed = std::random_device{}());
    SudokuBoard generatePuzzle(int holes, SudokuBoard& solutionOut);
private:
    SudokuBoard generateFull();
    std::mt19937 m_rng;
};