cmake_minimum_required(VERSION 4.2)
project(ToDo C)

set(CMAKE_C_STANDARD 11)

add_executable(ToDo
        sourcefiles/main.c
        sourcefiles/datetime.c
        sourcefiles/list.c
        sourcefiles/display.c
        sourcefiles/fileio.c
        headers/task.h
        headers/datetime.h
        )

target_include_directories(ToDo PRIVATE headers)
