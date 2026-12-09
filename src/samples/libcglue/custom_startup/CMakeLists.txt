cmake_minimum_required(VERSION 3.13)
project(formatted_prx C)

add_prx_module(formatted_prx formatted.c formatted_exports.exp)
target_compile_options(formatted_prx PRIVATE -O2 -Wall -Werror)
