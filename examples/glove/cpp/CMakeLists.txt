cmake_minimum_required(VERSION 3.16)
project(qnbot_cpp_examples LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

include(CheckCXXSourceCompiles)
include(CMakePushCheckState)

find_package(qnbot_glove CONFIG REQUIRED)
find_package(Threads REQUIRED)

set(_qnbot_prev_try_compile_target_type_defined FALSE)
if(DEFINED CMAKE_TRY_COMPILE_TARGET_TYPE)
  set(_qnbot_prev_try_compile_target_type_defined TRUE)
  set(_qnbot_prev_try_compile_target_type "${CMAKE_TRY_COMPILE_TARGET_TYPE}")
endif()
set(_qnbot_prev_cxx_standard_defined FALSE)
if(DEFINED CMAKE_CXX_STANDARD)
  set(_qnbot_prev_cxx_standard_defined TRUE)
  set(_qnbot_prev_cxx_standard "${CMAKE_CXX_STANDARD}")
endif()
set(_qnbot_prev_cxx_standard_required_defined FALSE)
if(DEFINED CMAKE_CXX_STANDARD_REQUIRED)
  set(_qnbot_prev_cxx_standard_required_defined TRUE)
  set(_qnbot_prev_cxx_standard_required "${CMAKE_CXX_STANDARD_REQUIRED}")
endif()

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
cmake_push_check_state(RESET)
set(CMAKE_REQUIRED_LIBRARIES qnbot::glove)
set(CMAKE_REQUIRED_QUIET TRUE)
unset(QNBOT_GLOVE_HAS_CAPTURE_QUALITY_DEVICE_FACTORY)
unset(QNBOT_GLOVE_HAS_CAPTURE_QUALITY_DEVICE_FACTORY CACHE)
check_cxx_source_compiles("
#include <qnbot/glove.hpp>
#include <utility>
int main() {
  using Session = decltype(
      std::declval<const qnbot::GloveDevice&>().create_capture_quality_session());
  static_assert(sizeof(Session) > 0);
  return 0;
}
" QNBOT_GLOVE_HAS_CAPTURE_QUALITY_DEVICE_FACTORY)
unset(QNBOT_GLOVE_HAS_CALIBRATION_ARCHIVE)
unset(QNBOT_GLOVE_HAS_CALIBRATION_ARCHIVE CACHE)
check_cxx_source_compiles("
#include <qnbot/glove.hpp>
int main() {
  qnbot::CalibrationImportOptions import_options;
  import_options.path = \"archive.zip\";
  import_options.operator_id = \"default\";
  using ImportResult = decltype(qnbot::import_calibration(import_options));
  qnbot::CalibrationExportOptions export_options;
  export_options.destination = \"archive.zip\";
  export_options.operator_id = \"default\";
  using ExportResult = decltype(qnbot::export_calibration(export_options));
  static_assert(sizeof(ImportResult) > 0 && sizeof(ExportResult) > 0);
  return 0;
}
" QNBOT_GLOVE_HAS_CALIBRATION_ARCHIVE)
unset(QNBOT_GLOVE_HAS_PHYSICAL_IMU)
unset(QNBOT_GLOVE_HAS_PHYSICAL_IMU CACHE)
check_cxx_source_compiles("
#include <qnbot/glove.hpp>
#include <type_traits>
int main() {
  static_assert(std::is_same_v<decltype(qnbot::GloveImuSample::values),
                               qnbot::GloveImuPhysicalValues>);
}
" QNBOT_GLOVE_HAS_PHYSICAL_IMU)
unset(QNBOT_GLOVE_HAS_EMF_RATE)
unset(QNBOT_GLOVE_HAS_EMF_RATE CACHE)
check_cxx_source_compiles("
#include <qnbot/glove.hpp>
#include <utility>
int main() {
  using Status = decltype(
      std::declval<const qnbot::GloveDevice&>().enable_emf(qnbot::GloveEmfRate::hz_100));
  static_assert(sizeof(Status) > 0);
  return 0;
}
" QNBOT_GLOVE_HAS_EMF_RATE)
cmake_pop_check_state()

if(_qnbot_prev_try_compile_target_type_defined)
  set(CMAKE_TRY_COMPILE_TARGET_TYPE "${_qnbot_prev_try_compile_target_type}")
else()
  unset(CMAKE_TRY_COMPILE_TARGET_TYPE)
endif()
if(_qnbot_prev_cxx_standard_defined)
  set(CMAKE_CXX_STANDARD "${_qnbot_prev_cxx_standard}")
else()
  unset(CMAKE_CXX_STANDARD)
endif()
if(_qnbot_prev_cxx_standard_required_defined)
  set(CMAKE_CXX_STANDARD_REQUIRED "${_qnbot_prev_cxx_standard_required}")
else()
  unset(CMAKE_CXX_STANDARD_REQUIRED)
endif()

add_library(qnbot_cpp17_examples INTERFACE)
target_compile_features(qnbot_cpp17_examples INTERFACE cxx_std_17)
target_link_libraries(qnbot_cpp17_examples INTERFACE qnbot::glove Threads::Threads)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(qnbot_cpp17_examples INTERFACE
    -Wall -Wextra -Werror -Wpedantic)
endif()

function(add_qnbot_cpp17_example target)
  add_executable(${target} src/${target}.cpp)
  target_link_libraries(${target} PRIVATE qnbot_cpp17_examples)
endfunction()

add_qnbot_cpp17_example(external_input_run_background)
add_qnbot_cpp17_example(external_input_manual_update)
add_qnbot_cpp17_example(discover_gloves)
add_qnbot_cpp17_example(device_info)
add_qnbot_cpp17_example(skeleton)
add_qnbot_cpp17_example(quick_start)
add_qnbot_cpp17_example(time_sync)
add_qnbot_cpp17_example(foreground_runtime)
add_qnbot_cpp17_example(background_runtime)
add_qnbot_cpp17_example(manual_runtime)
add_qnbot_cpp17_example(haptics)
if(QNBOT_GLOVE_HAS_PHYSICAL_IMU)
  add_qnbot_cpp17_example(imu)
else()
  message(STATUS "imu skipped; requires GloveImuSample with direct physical values")
endif()
if(qnbot_glove_VERSION VERSION_GREATER_EQUAL "2.1.0")
  add_qnbot_cpp17_example(emf)
  if(QNBOT_GLOVE_HAS_EMF_RATE)
    target_compile_definitions(emf PRIVATE QNBOT_EXAMPLE_HAS_EMF_RATE=1)
  else()
    target_compile_definitions(emf PRIVATE QNBOT_EXAMPLE_HAS_EMF_RATE=0)
    message(STATUS
      "emf built without --rate selection; requires GloveEmfRate API "
      "(installed: ${qnbot_glove_VERSION})")
  endif()
else()
  message(STATUS
    "emf skipped; requires Glove 2.1.0 or a later compatible release "
    "(installed: ${qnbot_glove_VERSION})")
endif()
add_qnbot_cpp17_example(host_capture_calibration)
if(QNBOT_GLOVE_HAS_CAPTURE_QUALITY_DEVICE_FACTORY)
  add_qnbot_cpp17_example(capture_quality)
else()
  message(STATUS
    "capture_quality skipped; requires GloveDevice::create_capture_quality_session() "
    "(installed: ${qnbot_glove_VERSION})")
endif()
add_qnbot_cpp17_example(debug_trace)
add_qnbot_cpp17_example(multiple_outputs)
add_qnbot_cpp17_example(device_lifecycle)
option(QNBOT_BUILD_PRESSURE_EXAMPLE "Build the pressure example with a matching SDK" OFF)
if(QNBOT_BUILD_PRESSURE_EXAMPLE)
  add_qnbot_cpp17_example(pressure)
endif()
if(qnbot_glove_VERSION VERSION_GREATER_EQUAL "1.5.0")
  add_qnbot_cpp17_example(device_selection)
  add_qnbot_cpp17_example(subscription_config)
else()
  message(STATUS
    "device_selection/subscription_config skipped; requires Glove 1.5.0 or a later compatible release "
    "(installed: ${qnbot_glove_VERSION})")
endif()
if(qnbot_glove_VERSION VERSION_GREATER_EQUAL "2.0.0")
  add_qnbot_cpp17_example(algorithm_configuration)
  if(QNBOT_GLOVE_HAS_CALIBRATION_ARCHIVE)
    target_compile_definitions(algorithm_configuration PRIVATE
      QNBOT_EXAMPLE_HAS_CALIBRATION_ARCHIVE=1)
  else()
    target_compile_definitions(algorithm_configuration PRIVATE
      QNBOT_EXAMPLE_HAS_CALIBRATION_ARCHIVE=0)
    message(STATUS
      "algorithm_configuration built without offline calibration archive "
      "import/export; requires offline calibration archive API "
      "(installed: ${qnbot_glove_VERSION})")
  endif()
else()
  message(STATUS
    "algorithm_configuration skipped; requires Glove 2.0.0 or a later compatible release "
    "(installed: ${qnbot_glove_VERSION})")
endif()

add_library(qnbot_cpp20_examples INTERFACE)
target_compile_features(qnbot_cpp20_examples INTERFACE cxx_std_20)
target_link_libraries(qnbot_cpp20_examples INTERFACE
  qnbot::glove qnbot::core_coro Threads::Threads)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(qnbot_cpp20_examples INTERFACE
    -Wall -Wextra -Werror -Wpedantic)
endif()

add_executable(async_runtime src/async_runtime.cpp)
target_link_libraries(async_runtime PRIVATE qnbot_cpp20_examples)
