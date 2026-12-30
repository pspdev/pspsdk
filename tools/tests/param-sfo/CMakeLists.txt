cmake_minimum_required(VERSION 3.13)
project(param_sfo_regression C)

# Exercise the source-tree helper rather than a potentially older installed one.
include("${CMAKE_CURRENT_LIST_DIR}/../../../src/base/CreatePBP.cmake")
# An alternate host-tool staging directory allows testing without modifying
# an existing PSPDEV installation. The compiler still uses the real toolchain.
if(DEFINED PSPSDK_TEST_PSPDEV)
  set(PSPDEV "${PSPSDK_TEST_PSPDEV}")
endif()

if(PSPSDK_TEST_INVALID)
  add_executable(invalid "../../../src/samples/template/param_sfo/main.c")
  target_link_libraries(invalid PRIVATE pspdebug pspdisplay pspge)
  if(PSPSDK_TEST_INVALID STREQUAL "missing")
    create_pbp_file(TARGET invalid TITLE "Invalid" ATTRIBUTE)
  elseif(PSPSDK_TEST_INVALID STREQUAL "duplicate")
    create_pbp_file(TARGET invalid TITLE "Invalid" TITLE_3 "One" TITLE_03 "Two")
  elseif(PSPSDK_TEST_INVALID STREQUAL "language")
    create_pbp_file(TARGET invalid TITLE "Invalid" TITLE_12 "Unsupported")
  elseif(PSPSDK_TEST_INVALID STREQUAL "integer")
    create_pbp_file(TARGET invalid TITLE "Invalid" ATTRIBUTE "1junk")
  else()
    message(FATAL_ERROR "Unknown invalid test case")
  endif()
  return()
endif()

foreach(target default legacy custom pboot pboot-custom external)
  add_executable(${target} "../../../src/samples/template/param_sfo/main.c")
  target_link_libraries(${target} PRIVATE pspdebug pspdisplay pspge)
  set_target_properties(${target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin")
endforeach()

create_pbp_file(TARGET default TITLE "Default title"
  OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/default")
create_pbp_file(TARGET legacy TITLE "Legacy title" VERSION "01.30" MEMSIZE 1
  OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/legacy")
create_pbp_file(
  TARGET custom
  BUILD_PRX
  TITLE "-Default title"
  VERSION "01.23"
  OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/custom space"
  ATTRIBUTE 0xffffffff
  BOOTABLE 0
  CATEGORY EG
  DISC_ID TEST12345
  DISC_NUMBER 1
  DISC_TOTAL 2
  DISC_VERSION "2.50"
  DRIVER_PATH "ms0:/Test Driver.prx"
  HRKGMP_VER 0
  PARENTAL_LEVEL 0
  PBOOT_TITLE "Patch title"
  PSP_SYSTEM_VER "6.60"
  REGION 0x1234
  UPDATER_VER "6.61"
  USE_USB 0
  MEMSIZE 0
  EFAWARE 0
  TITLE_0 "日本語 タイトル"
  TITLE_1 "English title"
  TITLE_2 "Titre français"
  TITLE_03 "Título español; PSP"
  TITLE_4 "Deutscher Titel"
  TITLE_5 "Titolo italiano"
  TITLE_6 "Nederlandse titel"
  TITLE_7 "Título português"
  TITLE_8 "Русский текст"
  TITLE_9 "한국어 제목"
  TITLE_10 "繁體中文"
  TITLE_11 "简体中文"
)

create_pbp_file(TARGET pboot PBOOT TITLE "PBOOT default"
  OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/pboot")
create_pbp_file(TARGET pboot-custom PBOOT TITLE "PBOOT default"
  PBOOT_TITLE "Override title" OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/pboot-custom")

set(external_sfo "${CMAKE_CURRENT_BINARY_DIR}/external.sfo")
execute_process(
  COMMAND "${PSPDEV}/bin/mksfoex" -d CUSTOM=42 "External SFO" "${external_sfo}"
  RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "Could not generate test SFO")
endif()
create_pbp_file(TARGET external SFO_PATH "${external_sfo}" TITLE "Ignored"
  ATTRIBUTE 1 OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/external")
