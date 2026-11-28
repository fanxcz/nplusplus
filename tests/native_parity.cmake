# Audit every stdlib module against the builtin native backend.
# Each module is imported by a minimal program and checked with
# `npp check --backend native`. The generated report is saved in the build tree.
if(NOT DEFINED NPP_BIN OR NOT DEFINED NPP_SOURCE_DIR OR NOT DEFINED PARITY_DIR)
  message(FATAL_ERROR "NPP_BIN, NPP_SOURCE_DIR and PARITY_DIR are required")
endif()

set(SCRATCH "${PARITY_DIR}")
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")

file(GLOB MODULES "${NPP_SOURCE_DIR}/stdlib/*.npp")
list(SORT MODULES)

set(SUPPORTED "")
set(UNSUPPORTED "")
foreach(module ${MODULES})
  get_filename_component(name "${module}" NAME_WE)
  set(source "${SCRATCH}/${name}.npp")
  file(WRITE "${source}" "import std.${name}\nfn main() { }\n")
  execute_process(
    COMMAND "${NPP_BIN}" check "${source}" --backend native
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(rc EQUAL 0)
    list(APPEND SUPPORTED "${name}")
  else()
    list(APPEND UNSUPPORTED "${name}")
    string(STRIP "${out}\n${err}" detail)
    set("DETAIL_${name}" "${detail}")
  endif()
endforeach()

string(REPLACE ";" "\n" supported_text "${SUPPORTED}")
string(REPLACE ";" "\n" unsupported_text "${UNSUPPORTED}")
set(report "${PARITY_DIR}/native-parity-report.txt")
file(WRITE "${report}"
  "N++ native backend stdlib parity report\n\n"
  "[supported]\n${supported_text}\n\n"
  "[unsupported by builtin native backend]\n${unsupported_text}\n")

# These modules are pure N++ or native builtin wrappers and must never regress.
set(EXPECTED base64 collections crypto datetime deque env fs io json map math
             memory option os random result set string sys text time uuid vec2 vec3)
foreach(name ${EXPECTED})
  if(NOT "${name}" IN_LIST SUPPORTED)
    message(FATAL_ERROR
      "Expected std.${name} to work on the native backend. Diagnostic:\n${DETAIL_${name}}\nReport: ${report}")
  endif()
endforeach()

message(STATUS "Native stdlib parity: ${report}")
message(STATUS "  supported: ${SUPPORTED}")
message(STATUS "  LLVM-only: ${UNSUPPORTED}")
