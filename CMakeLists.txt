cmake_minimum_required(VERSION 4.4)
project(crepl C)

set(CMAKE_C_STANDARD 23)

set(SOURCES
        src/main.c
        src/lexer.c
        src/token_list.c
        src/parser.c
)

add_executable(crepl ${SOURCES})
target_include_directories(crepl PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)