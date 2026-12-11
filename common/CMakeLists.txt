add_library(sudoku_common STATIC src/Generator.cpp)
target_include_directories(sudoku_common PUBLIC include)
# Подключаем i18n на всякий случай, если нужно будет логировать
target_link_libraries(sudoku_common PUBLIC sudoku_i18n)