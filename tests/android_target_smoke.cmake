if(NOT DEFINED NPP_BIN OR NOT DEFINED NPP_SOURCE_DIR)
  message(FATAL_ERROR "NPP_BIN and NPP_SOURCE_DIR are required")
endif()

set(SOURCE "${NPP_SOURCE_DIR}/tests/android_target_smoke.npp")
set(SCRATCH "${CMAKE_BINARY_DIR}/android-target-smoke")
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")

execute_process(
  COMMAND "${NPP_BIN}" build "${SOURCE}"
          --target aarch64-android --backend llvm --emit-ir
          -o "${SCRATCH}/npp_android"
  RESULT_VARIABLE rc
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err
  TIMEOUT 30
)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "Android IR generation failed:\n${out}\n${err}")
endif()

set(IR "${SCRATCH}/npp_android.ll")
if(NOT EXISTS "${IR}")
  message(FATAL_ERROR "Android IR file was not generated: ${IR}")
endif()
file(READ "${IR}" ir_text)
if(NOT ir_text MATCHES "target triple = \"aarch64-linux-android24\"")
  message(FATAL_ERROR "Android target triple/API level missing from generated IR")
endif()
if(NOT ir_text MATCHES "declare void @npp_mobile_set_title\\(ptr\\)")
  message(FATAL_ERROR "std.mobile host bridge declarations are missing")
endif()
if(NOT ir_text MATCHES "declare void @npp_mobile_add_input\\(i64, ptr\\)")
  message(FATAL_ERROR "std.mobile text-input declaration is missing")
endif()
if(NOT ir_text MATCHES "define i64 @main\\(")
  message(FATAL_ERROR "N++ Android main entry point was not generated")
endif()
if(NOT ir_text MATCHES "define void @mobile_on_text_changed\\(i64, ptr")
  message(FATAL_ERROR "N++ text-change callback was not emitted")
endif()

message(STATUS "N++ Android ARM64 LLVM target smoke test: PASS")
