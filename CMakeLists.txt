cmake_minimum_required(VERSION 3.20)
project(Sudoku3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Автоматическое копирование DLL
set(X_VCPKG_APPLOCAL_DEPS ON)

add_subdirectory(i18n)
add_subdirectory(common)
add_subdirectory(client)
add_subdirectory(server)
