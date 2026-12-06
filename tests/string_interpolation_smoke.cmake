# Interpolated strings must pass frontend checks for both backends, execute
# on every native emitter target, and agree with the tree interpreter and VM.
if(NOT DEFINED NPP_BIN OR NOT DEFINED NPP_SOURCE_DIR OR NOT DEFINED NPP_TARGET_SYSTEM)
  message(FATAL_ERROR "NPP_BIN, NPP_SOURCE_DIR and NPP_TARGET_SYSTEM are required")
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

  # The builtin emitter intentionally targets x86-64 Linux and Windows.
  # On macOS we still validate the source against its subset, but LLVM is the
  # executable backend used for end-to-end testing.
  if(BACKEND STREQUAL "native" AND NPP_TARGET_SYSTEM STREQUAL "Darwin")
    continue()
  endif()

  set(EXE "${SCRATCH}/string-interpolation-${BACKEND}${NPP_EXE_SUFFIX}")
  execute_process(
    COMMAND "${NPP_BIN}" build "${SOURCE}" -o "${EXE}" --backend ${BACKEND}
    RESULT_VARIABLE build_rc
    OUTPUT_VARIABLE build_out
    ERROR_VARIABLE build_err
    TIMEOUT 120
  )
  if(NOT build_rc EQUAL 0)
    message(FATAL_ERROR "${BACKEND} build failed:\n${build_out}\n${build_err}")
  endif()
  execute_process(
    COMMAND "${EXE}"
    RESULT_VARIABLE run_rc
    OUTPUT_VARIABLE run_out
    ERROR_VARIABLE run_err
    TIMEOUT 60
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

# An unterminated interpolation marker must fail deterministically with a
# lexer diagnostic rather than being accepted as an ordinary string.
set(INVALID_SOURCE "${SCRATCH}/unterminated-interpolation.npp")
file(WRITE "${INVALID_SOURCE}" [=[fn main() { print("value ${unfinished") }]=])
execute_process(
  COMMAND "${NPP_BIN}" check "${INVALID_SOURCE}"
  RESULT_VARIABLE invalid_rc
  OUTPUT_VARIABLE invalid_out
  ERROR_VARIABLE invalid_err
  TIMEOUT 30
)
if(invalid_rc EQUAL 0)
  message(FATAL_ERROR "unterminated interpolation was unexpectedly accepted")
endif()
if(NOT "${invalid_out}\n${invalid_err}" MATCHES "unterminated string interpolation")
  message(FATAL_ERROR "unterminated interpolation did not produce the expected lexer diagnostic:\n${invalid_out}\n${invalid_err}")
endif()

message(STATUS "N++ string interpolation: PASS")
