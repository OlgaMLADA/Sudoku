add_executable(sudoku_server main.cpp UdpServer.cpp)
target_link_libraries(sudoku_server PRIVATE 
    sudoku_common 
    ws2_32 # Windows sockets
)