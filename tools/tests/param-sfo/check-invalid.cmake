cmake_minimum_required(VERSION 3.15)

if(NOT DEFINED TEST_BINARY_DIR OR NOT DEFINED ENV{PSPDEV})
  message(FATAL_ERROR "Set TEST_BINARY_DIR and PSPDEV")
endif()

function(check_invalid case expected)
  set(binary_dir "${TEST_BINARY_DIR}/${case}")
  set(args)
  if(DEFINED PSPSDK_TEST_PSPDEV)
    list(APPEND args "-DPSPSDK_TEST_PSPDEV=${PSPSDK_TEST_PSPDEV}")
  endif()
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}" -B "${binary_dir}"
      "-DCMAKE_TOOLCHAIN_FILE=$ENV{PSPDEV}/psp/share/pspdev.cmake"
      "-DPSPSDK_TEST_INVALID=${case}" ${args}
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error
  )
  if(case STREQUAL "integer" AND result EQUAL 0)
    execute_process(
      COMMAND "${CMAKE_COMMAND}" --build "${binary_dir}"
      RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error
    )
  endif()
  if(result EQUAL 0 OR NOT "${output}${error}" MATCHES "${expected}")
    message(FATAL_ERROR "${case}: expected '${expected}', got:\n${output}\n${error}")
  endif()
  if(EXISTS "${binary_dir}/EBOOT.PBP")
    message(FATAL_ERROR "${case}: invalid metadata produced a PBP")
  endif()
  message(STATUS "${case}: PASS")
endfunction()

check_invalid(missing "missing value for ATTRIBUTE")
check_invalid(duplicate "both TITLE_3 and TITLE_03")
check_invalid(language "unsupported localized title key TITLE_12")
check_invalid(integer "Invalid DWORD for ATTRIBUTE")
