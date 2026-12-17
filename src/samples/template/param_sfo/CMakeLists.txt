cmake_minimum_required(VERSION 3.13)
project(param_sfo C)

add_executable(param_sfo main.c)
target_link_libraries(param_sfo PRIVATE pspdebug pspdisplay pspge)

create_pbp_file(
  TARGET param_sfo
  TITLE "PARAM.SFO sample"
  VERSION "01.00"
  DISC_VERSION "1.01"
  CATEGORY MG
  PARENTAL_LEVEL 1
  PSP_SYSTEM_VER "6.60"
  MEMSIZE 1
  TITLE_0 "PARAM.SFO サンプル"
  TITLE_2 "Exemple PARAM.SFO"
  TITLE_3 "Ejemplo de PARAM.SFO"
)
