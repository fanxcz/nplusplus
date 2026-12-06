# Interpolated strings must compile in both backends and run identically in
# the tree interpreter and stack VM.
if(NOT DEFINED NPP_BIN OR NOT DEFINED NPP_SOURCE_DIR)
  message(FATAL_ERROR "NPP_BIN and NPP_SOURCE_DIR are required")
endif()

set(SOURCE "${NPP_SOURCE_DIR}/tests/string_interpolation_smoke.npp")
set(SCRATCH "${CMAKE_BINARY_DIR}/string-interpolation-smoke")
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")

get_filename_component(NPP_BIN_NAME "${NPP_BIN}" NAME)
if(NPP_BIN_NAME MATCHES "\\.exe$")
  set(NPP_EXE_SUFFIX ".exe")
else()
  set(NPP_EXE_SUFFIX "")
endif()

foreach(BACKEND native llvm)
  execute_process(
    COMMAND "${NPP_BIN}" check "${SOURCE}" --backend ${BACKEND}
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
  )
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "${BACKEND} check failed:\n${out}\n${err}")
  endif()

  set(EXE "${SCRATCH}/string-interpolation-${BACKEND}${NPP_EXE_SUFFIX}")
  execute_process(
    COMMAND "${NPP_BIN}" build "${SOURCE}" -o "${EXE}" --backend ${BACKEND}
    RESULT_VARIABLE build_rc
    OUTPUT_VARIABLE build_out
    ERROR_VARIABLE build_err
    TIMEOUT 60
  )
  if(NOT build_rc EQUAL 0)
    message(FATAL_ERROR "${BACKEND} build failed:\n${build_out}\n${build_err}")
  endif()
  execute_process(
    COMMAND "${EXE}"
    RESULT_VARIABLE run_rc
    OUTPUT_VARIABLE run_out
    ERROR_VARIABLE run_err
    TIMEOUT 30
  )
  if(NOT run_rc EQUAL 0)
    message(FATAL_ERROR "${BACKEND} executable failed:\n${run_out}\n${run_err}")
  endif()
  string(REPLACE "\r\n" "\n" run_out "${run_out}")
  string(REGEX REPLACE "\n+$" "" run_out "${run_out}")
  if(NOT run_out STREQUAL "N++ string interpolation: PASS")
    message(FATAL_ERROR "${BACKEND} executable output mismatch: [${run_out}]\n${run_err}")
  endif()
endforeach()

foreach(MODE "" "--vm")
  execute_process(
    COMMAND "${NPP_BIN}" run "${SOURCE}" ${MODE}
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    TIMEOUT 30
  )
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "run ${MODE} failed:\n${out}\n${err}")
  endif()
  string(REPLACE "\r\n" "\n" out "${out}")
  string(REGEX REPLACE "\n+$" "" out "${out}")
  if(NOT out STREQUAL "N++ string interpolation: PASS")
    message(FATAL_ERROR "unexpected output for ${MODE}: [${out}]")
  endif()
endforeach()

message(STATUS "N++ string interpolation: PASS")
