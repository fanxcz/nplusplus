cmake_minimum_required(VERSION 3.22.1)
project(npp_mobile_runtime LANGUAGES C CXX)

if(NOT ANDROID)
  message(FATAL_ERROR "The N++ android template must be built with the Android NDK toolchain.")
endif()

if(NOT CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a")
  message(FATAL_ERROR "This first Android target supports arm64-v8a only (got: ${CMAKE_ANDROID_ARCH_ABI}).")
endif()

set(NPP_COMPILER "" CACHE FILEPATH "Host N++ compiler executable")
if(NOT NPP_COMPILER AND DEFINED ENV{NPP_COMPILER} AND NOT "$ENV{NPP_COMPILER}" STREQUAL "")
  set(NPP_COMPILER "$ENV{NPP_COMPILER}" CACHE FILEPATH "Host N++ compiler executable" FORCE)
endif()
if(NOT NPP_COMPILER)
  find_program(_NPP_DISCOVERED_COMPILER NAMES npp)
  if(_NPP_DISCOVERED_COMPILER)
    set(NPP_COMPILER "${_NPP_DISCOVERED_COMPILER}")
  endif()
endif()
if(NOT NPP_COMPILER)
  message(FATAL_ERROR "N++ compiler not found. Set NPP_COMPILER to the host npp executable.")
endif()

set(NPP_RUNTIME_DIR "" CACHE PATH "Directory containing runtime.cpp and the N++ runtime .inc files")
if(NOT NPP_RUNTIME_DIR AND DEFINED ENV{NPP_RUNTIME_DIR})
  set(NPP_RUNTIME_DIR "$ENV{NPP_RUNTIME_DIR}")
endif()
if(NOT NPP_RUNTIME_DIR)
  get_filename_component(_npp_bin_dir "${NPP_COMPILER}" DIRECTORY)
  foreach(_candidate
      "${_npp_bin_dir}/../share/npp/runtime"
      "${_npp_bin_dir}/../runtime"
      "${_npp_bin_dir}/runtime")
    if(EXISTS "${_candidate}/runtime.cpp")
      get_filename_component(NPP_RUNTIME_DIR "${_candidate}" ABSOLUTE)
      break()
    endif()
  endforeach()
endif()
if(NOT EXISTS "${NPP_RUNTIME_DIR}/runtime.cpp" OR
   NOT EXISTS "${NPP_RUNTIME_DIR}/core/prelude.inc")
  message(FATAL_ERROR
    "N++ runtime sources were not found. Set NPP_RUNTIME_DIR to the directory "
    "containing runtime.cpp and core/prelude.inc.")
endif()

set(NPP_PROJECT_ROOT "${CMAKE_CURRENT_LIST_DIR}")
if(NOT NPP_SOURCE_FILE)
  set(NPP_SOURCE_FILE "${NPP_PROJECT_ROOT}/src/main.npp")
endif()
if(NOT EXISTS "${NPP_SOURCE_FILE}")
  message(FATAL_ERROR "N++ source file not found: ${NPP_SOURCE_FILE}")
endif()

set(NPP_IR_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(NPP_IR_BASE "${NPP_IR_DIR}/npp_app")
set(NPP_IR_FILE "${NPP_IR_BASE}.ll")
file(MAKE_DIRECTORY "${NPP_IR_DIR}")

add_custom_command(
  OUTPUT "${NPP_IR_FILE}"
  COMMAND "${NPP_COMPILER}" build "${NPP_SOURCE_FILE}"
          --target aarch64-android --backend llvm --emit-ir -o "${NPP_IR_BASE}"
  WORKING_DIRECTORY "${NPP_PROJECT_ROOT}"
  DEPENDS "${NPP_SOURCE_FILE}"
  COMMENT "Compiling N++ source to Android ARM64 LLVM IR"
  VERBATIM
)

set_source_files_properties("${NPP_IR_FILE}" PROPERTIES
  GENERATED TRUE
  LANGUAGE C
  COMPILE_OPTIONS "-x;ir"
)

add_library(nppmobile SHARED
  app_jni.cpp
  "${NPP_RUNTIME_DIR}/runtime.cpp"
  "${NPP_IR_FILE}"
)
target_compile_features(nppmobile PRIVATE cxx_std_20)
target_link_libraries(nppmobile PRIVATE android log dl m)
target_link_options(nppmobile PRIVATE "-Wl,--no-undefined")
set_target_properties(nppmobile PROPERTIES
  OUTPUT_NAME "nppmobile"
  CXX_VISIBILITY_PRESET default
  VISIBILITY_INLINES_HIDDEN OFF
)
