find_package(SFML 2.6 COMPONENTS graphics window system CONFIG REQUIRED)

add_executable(sudoku_client main.cpp SudokuApp.cpp)
target_link_libraries(sudoku_client PRIVATE 
    sudoku_common 
    sfml-graphics sfml-window sfml-system
    ws2_32 # Windows sockets
)