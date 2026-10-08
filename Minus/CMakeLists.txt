cmake_minimum_required(VERSION 3.20)
project(minus C)

set(CMAKE_C_STANDARD 11)

add_executable(minus
        main.c
        contas.c
        contas.h
        interface.c
        interface.h
        lancamentos.c
        lancamentos.h
        tipos.h
)