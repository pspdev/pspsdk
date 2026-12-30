# File defining function outputting PSP-specific EBOOT.PBP out of passed executable target.
#
# Copyright 2020 - Daniel 'dbeef' Zalega
# Copyright 2021 - max_ishere

cmake_minimum_required(VERSION 3.10)

option(PBOOT "Generates a PBOOT.PBP instead of EBOOT.PBP" OFF)
option(PSPEMU "Does VITA PSPemu specific processes when needed" OFF)
option(BUILD_PRX "Build a PRX for use with PSPLink" OFF)
option(ENC_PRX "Encrypt the PRX to allow running on official firmware" OFF)

function(create_pbp_file)

  set(sfoDwordArgs
    ATTRIBUTE BOOTABLE DISC_NUMBER DISC_TOTAL HRKGMP_VER
    PARENTAL_LEVEL REGION USE_USB EFAWARE
  )
  set(sfoStringArgs
    CATEGORY DISC_ID DISC_VERSION DRIVER_PATH PBOOT_TITLE
    PSP_SYSTEM_VER UPDATER_VER
  )
  # PSP firmware uses unpadded language IDs (PSP_SYSTEMPARAM_LANGUAGE_*).
  # Also accept the two-digit spelling used in PARAM.SFO documentation.
  set(localizedTitleAliases)
  foreach(language RANGE 0 11)
    list(APPEND sfoStringArgs "TITLE_${language}")
    if(language LESS 10)
      list(APPEND localizedTitleAliases "TITLE_0${language}")
    endif()
  endforeach()

  set(oneValueArgs
    TARGET          # defined by an add_executable call before calling create_pbp_file
    SFO_PATH        # optional, absolute path to pre-built PARAM.SFO
    TITLE           # optional, string, target's name in PSP menu
    ICON_PATH       # optional, absolute path to .png file, 144x82
    ANIM_PATH       # optional, absolute path to .pmf file
    BACKGROUND_PATH # optional, absolute path to .png file, 480x272
    PREVIEW_PATH    # optional, absolute path to .png file, 480x272
    MUSIC_PATH      # optional, absolute path to .at3 file
    PSAR_PATH       # optional, absolute path to data.psar file
    VERSION         # optional, adds version information to PARAM.SFO
    OUTPUT_DIR      # optional, set the output directory for the EBOOT.PBP
    MEMSIZE         # optional, defaults to 2 for Vita compatibility; use 1 for all available memory
  )
  set(options
    PBOOT     # optional, generates a PBOOT.PBP instead of EBOOT.PBP
    PSPEMU    # optional, does VITA PSPemu specific processes when needed
    BUILD_PRX # optional, generates and uses PRX file instead of ELF in EBOOT.PBP
    ENC_PRX   # optional, replaces PRX file with encrypted version.
  )
  cmake_parse_arguments(PARSE_ARGV 0 ARG "${options}"
    "${oneValueArgs};${sfoDwordArgs};${sfoStringArgs};${localizedTitleAliases}" "")

  foreach(arg IN LISTS ARG_KEYWORDS_MISSING_VALUES)
    if(arg IN_LIST sfoDwordArgs OR arg IN_LIST sfoStringArgs OR arg IN_LIST localizedTitleAliases)
      message(FATAL_ERROR "create_pbp_file: missing value for ${arg}")
    endif()
  endforeach()
  foreach(arg IN LISTS ARG_UNPARSED_ARGUMENTS)
    if(arg MATCHES "^TITLE_[0-9]+$")
      message(FATAL_ERROR "create_pbp_file: unsupported localized title key ${arg}")
    endif()
  endforeach()
  foreach(language RANGE 0 9)
    if(DEFINED ARG_TITLE_0${language})
      if(DEFINED ARG_TITLE_${language})
        message(FATAL_ERROR "create_pbp_file: both TITLE_${language} and TITLE_0${language} were specified")
      endif()
      set(ARG_TITLE_${language} "${ARG_TITLE_0${language}}")
    endif()
  endforeach()

  # set mksfoex parameter if VERSION was not defined
  if (NOT DEFINED ARG_VERSION)
    set(ARG_VERSION "")
  endif()

  # set ARG_SFO_PATH if not defined
  if (NOT DEFINED ARG_SFO_PATH)
    set(ARG_SFO_PATH "")
  endif()

  if (PBOOT OR ARG_PBOOT)
    set(PBP_FILENAME "PBOOT.PBP")
  else()
    set(PBP_FILENAME "EBOOT.PBP")
  endif()

  # set output directory to where the target is build if not set
  if (NOT DEFINED ARG_OUTPUT_DIR)
    set(ARG_OUTPUT_DIR $<TARGET_FILE_DIR:${ARG_TARGET}>)
  else()
    # Make sure the output directory exists
    if(NOT IS_DIRECTORY "${ARG_OUTPUT_DIR}")
      add_custom_command(
        TARGET ${ARG_TARGET}
        POST_BUILD COMMAND
        ${CMAKE_COMMAND} -E make_directory
        "${ARG_OUTPUT_DIR}"
        VERBATIM
      )
    endif()
  endif()

  # As pack-pbp takes undefined arguments in form of "NULL" string,
  # set each undefined legacy packaging argument to such value:
  foreach(arg ${oneValueArgs})
    if (NOT DEFINED ARG_${arg})
      set(ARG_${arg} "NULL")
    endif()
  endforeach()

  # Build a PRX anyway if the -DBUILD_PRX=ON was set
  if(${BUILD_PRX})
    set(ARG_BUILD_PRX ${BUILD_PRX})
  endif()

  # Encrypt the PRX anyway if the -DENC_PRX=ON was set
  if(${ENC_PRX})
	  set(ARG_ENC_PRX ${ENC_PRX})
  endif()

  if(NOT ${ARG_BUILD_PRX} AND ${ARG_ENC_PRX})
    message(WARNING "Encrypting PRX requires BUILD_PRX to be set, otherwise there is nothing to encrypt.\n"
      "ENC_PRX flag for target '${ARG_TARGET}' will be ignored.")
  endif()

  if(${ARG_BUILD_PRX})
    target_link_options(${ARG_TARGET}
      PUBLIC -specs=${PSPDEV}/psp/sdk/lib/prxspecs
      PUBLIC -Wl,-q,-T${PSPDEV}/psp/sdk/lib/linkfile.prx
      PUBLIC ${PSPDEV}/psp/sdk/lib/prxexports.o)
  endif()

  if("${CMAKE_BUILD_TYPE}" STREQUAL "Release" AND NOT ${ARG_BUILD_PRX})
    add_custom_command(
      TARGET ${ARG_TARGET}
      POST_BUILD COMMAND
      "${PSPDEV}/bin/psp-strip" "$<TARGET_FILE:${ARG_TARGET}>"
      COMMENT "Stripping binary for target ${ARG_TARGET}"
    )
  elseif(${ARG_BUILD_PRX})
    add_custom_command(
      TARGET ${ARG_TARGET}
      POST_BUILD COMMAND
      ${CMAKE_COMMAND} -E cmake_echo_color --cyan "Not stripping binary for target ${ARG_TARGET} because building PRX."
    )
  else()
    add_custom_command(
      TARGET ${ARG_TARGET}
      POST_BUILD COMMAND
      ${CMAKE_COMMAND} -E cmake_echo_color --cyan "Not stripping binary for target ${ARG_TARGET}, build type is ${CMAKE_BUILD_TYPE}."
    )
  endif()

  add_custom_command(
    TARGET ${ARG_TARGET}
    POST_BUILD COMMAND
    "$ENV{PSPDEV}/bin/psp-fixup-imports" "$<TARGET_FILE:${ARG_TARGET}>"
    COMMENT "Calling psp-fixup-imports for target ${ARG_TARGET}"
  )

  if (${ARG_BUILD_PRX})
    add_custom_command(
      TARGET ${ARG_TARGET}
      POST_BUILD COMMAND
      "${PSPDEV}/bin/psp-prxgen" "$<TARGET_FILE:${ARG_TARGET}>"
      "$<TARGET_FILE:${ARG_TARGET}>.prx"
      COMMENT "Calling prxgen for target ${ARG_TARGET}"
    )

    if (ARG_ENC_PRX AND (PBOOT OR ARG_PBOOT) AND PSPEMU)
      set(ENC_VITA_PBOOT_PARAM "--pspemu-pboot")
    else()
      set(ENC_VITA_PBOOT_PARAM "")
    endif()

    if(${ARG_ENC_PRX})
      add_custom_command(
      TARGET ${ARG_TARGET}
      POST_BUILD COMMAND
      "${PSPDEV}/bin/PrxEncrypter" "${ENC_VITA_PBOOT_PARAM}" "$<TARGET_FILE_DIR:${ARG_TARGET}>/$<TARGET_FILE_NAME:${ARG_TARGET}>.prx"
      "$<TARGET_FILE:${ARG_TARGET}>.prx"
      COMMENT "Calling PrxEncrypter for target ${ARG_TARGET}"
    )
    else()
      add_custom_command(
        TARGET ${ARG_TARGET}
        POST_BUILD COMMAND
        ${CMAKE_COMMAND} -E cmake_echo_color --cyan "Not encrypting PRX for target ${ARG_TARGET}, use ENC_PRX flag if you need to."
    )
    endif()

  else()
    add_custom_command(
      TARGET ${ARG_TARGET}
      POST_BUILD COMMAND
      ${CMAKE_COMMAND} -E cmake_echo_color --cyan "Not building PRX for target ${ARG_TARGET}"
      )
  endif()

  if ("${ARG_MEMSIZE}" STREQUAL "NULL")
    set(ARG_MEMSIZE "2")
  endif()

  if(NOT ARG_SFO_PATH)
    set(mksfoArgs)
    if(PBOOT OR ARG_PBOOT)
      list(APPEND mksfoArgs "-p")
    endif()
    # Test presence, not truthiness: zero is a valid DWORD value.
    foreach(arg IN LISTS sfoDwordArgs sfoStringArgs)
      if(DEFINED ARG_${arg} AND NOT (arg STREQUAL "EFAWARE" AND ARG_EFAWARE STREQUAL "NULL"))
        if(arg IN_LIST sfoDwordArgs)
          set(type "-d")
        else()
          set(type "-s")
        endif()
        string(REPLACE ";" "\\;" value "${ARG_${arg}}")
        list(APPEND mksfoArgs "${type}" "${arg}=${value}")
      endif()
    endforeach()
    add_custom_command(
      TARGET ${ARG_TARGET}
      POST_BUILD COMMAND
      "${PSPDEV}/bin/mksfoex" ${mksfoArgs} "-d" "MEMSIZE=${ARG_MEMSIZE}" "-s" "APP_VER=${ARG_VERSION}"
      -- "${ARG_TITLE}" "${ARG_OUTPUT_DIR}/PARAM.SFO"
      COMMENT "Calling mksfoex for target ${ARG_TARGET}"
      VERBATIM
      )
    set(SFO_PATH "${ARG_OUTPUT_DIR}/PARAM.SFO")
  else()
    set(SFO_PATH "${ARG_SFO_PATH}")
  endif()

  if(${ARG_BUILD_PRX})
    add_custom_command(
      TARGET ${ARG_TARGET}
      POST_BUILD COMMAND
      "${PSPDEV}/bin/pack-pbp" "${ARG_OUTPUT_DIR}/${PBP_FILENAME}" "${SFO_PATH}" "${ARG_ICON_PATH}" "${ARG_ANIM_PATH}" "${ARG_PREVIEW_PATH}"
      "${ARG_BACKGROUND_PATH}" "${ARG_MUSIC_PATH}" "$<TARGET_FILE:${ARG_TARGET}>.prx" "${ARG_PSAR_PATH}"
      COMMENT "Calling pack-pbp with PRX file for target ${ARG_TARGET}"
      VERBATIM
      )
  else()
    add_custom_command(
      TARGET ${ARG_TARGET}
      POST_BUILD COMMAND
      "${PSPDEV}/bin/pack-pbp" "${ARG_OUTPUT_DIR}/${PBP_FILENAME}" "${SFO_PATH}" "${ARG_ICON_PATH}" "${ARG_ANIM_PATH}" "${ARG_PREVIEW_PATH}"
      "${ARG_BACKGROUND_PATH}" "${ARG_MUSIC_PATH}" "$<TARGET_FILE:${ARG_TARGET}>" "${ARG_PSAR_PATH}"
      COMMENT "Calling pack-pbp with ELF file for target ${ARG_TARGET}"
      VERBATIM
      )
  endif()

  if(NOT ARG_SFO_PATH)
    add_custom_command(
      TARGET ${ARG_TARGET} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E remove
      "${ARG_OUTPUT_DIR}/PARAM.SFO"
      COMMENT "Cleaning up PARAM.SFO for target ${ARG_TARGET}"
      VERBATIM
    )
  endif()

  add_custom_command(
    TARGET ${ARG_TARGET}
    POST_BUILD COMMAND
    ${CMAKE_COMMAND} -E cmake_echo_color --cyan "${PBP_FILENAME} file created for target ${ARG_TARGET}."
  )

endfunction()
