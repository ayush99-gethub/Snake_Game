cmake_minimum_required(VERSION 3.16)
project(SnakeGameCpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(snake_game WIN32
    src/main.cpp
)

if(WIN32)
    target_compile_definitions(snake_game PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(snake_game PRIVATE msimg32)
    target_link_options(snake_game PRIVATE -static-libgcc -static-libstdc++ -Wl,-Bstatic -lpthread -Wl,-Bdynamic)
endif()
