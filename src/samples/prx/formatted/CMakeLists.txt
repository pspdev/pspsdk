cmake_minimum_required(VERSION 3.13)
project(formatted C)

add_prx_module(formatted main.c exports.exp)
target_link_libraries(formatted PRIVATE pspdebug pspdisplay pspge)
