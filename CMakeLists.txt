cmake_minimum_required(VERSION 3.21)
project(vMAR_Prototypes VERSION 0.3.5 LANGUAGES C)

include(GNUInstallDirs)
include(CTest)
include(CMakePackageConfigHelpers)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
option(VMAR_PROTO_BUILD_TESTS "Build PT-F1/F2/F3-F1 regressions and PT-F3-F2 tests" ON)
option(VMAR_PROTO_BUILD_EXAMPLES "Build image-independent C23 integration examples" ON)
option(VMAR_PROTO_BUILD_SHARED "Build a shared library for Python ctypes and other FFI consumers" OFF)

set(VMAR_PROTO_SOURCES src/prototypes.c src/calibration.c src/incremental.c src/recalibration.c src/persistence.c src/checkpoint.c)

add_library(vmar_prototypes STATIC ${VMAR_PROTO_SOURCES})
add_library(vmar_prototypes::prototypes ALIAS vmar_prototypes)
set_target_properties(vmar_prototypes PROPERTIES EXPORT_NAME prototypes)
target_include_directories(vmar_prototypes PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
if(NOT MSVC)
  target_link_libraries(vmar_prototypes PUBLIC m)
endif()
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(vmar_prototypes PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(VMAR_PROTO_BUILD_SHARED)
  add_library(vmar_prototypes_shared SHARED ${VMAR_PROTO_SOURCES})
  set_target_properties(vmar_prototypes_shared PROPERTIES OUTPUT_NAME vmar_prototypes)
  target_include_directories(vmar_prototypes_shared PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
  if(NOT MSVC)
    target_link_libraries(vmar_prototypes_shared PUBLIC m)
  endif()
  if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(vmar_prototypes_shared PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endif()

if(BUILD_TESTING AND VMAR_PROTO_BUILD_TESTS)
  add_executable(test_pt_checkpoint tests/test_checkpoint.c)
  target_link_libraries(test_pt_checkpoint PRIVATE vmar_prototypes)
  add_test(NAME pt_o5e_incremental_checkpoint COMMAND test_pt_checkpoint)
  add_executable(test_pt_persistence tests/test_persistence.c)
  target_link_libraries(test_pt_persistence PRIVATE vmar_prototypes)
  add_test(NAME pt_o5_persistence_contracts COMMAND test_pt_persistence)
  add_executable(test_pt_f1 tests/test_pt_f1.c)
  target_link_libraries(test_pt_f1 PRIVATE vmar_prototypes)
  add_test(NAME pt_f1_math_contracts COMMAND test_pt_f1)

  add_executable(emit_pt_f1 tests/emit_pt_f1.c)
  target_link_libraries(emit_pt_f1 PRIVATE vmar_prototypes)
  add_test(NAME pt_f1_fixture_smoke COMMAND emit_pt_f1)

  add_executable(test_pt_f2 tests/test_pt_f2.c)
  target_link_libraries(test_pt_f2 PRIVATE vmar_prototypes)
  add_test(NAME pt_f2_calibration_contracts COMMAND test_pt_f2)

  add_executable(emit_pt_f2 tests/emit_pt_f2.c)
  target_link_libraries(emit_pt_f2 PRIVATE vmar_prototypes)
  add_test(NAME pt_f2_fixture_smoke COMMAND emit_pt_f2)

  add_executable(test_pt_f3 tests/test_pt_f3.c)
  target_link_libraries(test_pt_f3 PRIVATE vmar_prototypes)
  add_test(NAME pt_f3_incremental_contracts COMMAND test_pt_f3)

  add_executable(emit_pt_f3 tests/emit_pt_f3.c)
  target_link_libraries(emit_pt_f3 PRIVATE vmar_prototypes)
  add_test(NAME pt_f3_fixture_smoke COMMAND emit_pt_f3)

  add_executable(test_pt_f3_f2 tests/test_pt_f3_f2.c)
  target_link_libraries(test_pt_f3_f2 PRIVATE vmar_prototypes)
  add_test(NAME pt_f3_f2_revision_calibration_contracts COMMAND test_pt_f3_f2)

  add_executable(emit_pt_f3_f2 tests/emit_pt_f3_f2.c)
  target_link_libraries(emit_pt_f3_f2 PRIVATE vmar_prototypes)
  add_test(NAME pt_f3_f2_fixture_smoke COMMAND emit_pt_f3_f2)
endif()

if(VMAR_PROTO_BUILD_EXAMPLES)
  add_executable(vmar_proto_generic_features examples/generic_features.c)
  target_link_libraries(vmar_proto_generic_features PRIVATE vmar_prototypes::prototypes)
  add_executable(vmar_proto_telemetry_incremental examples/telemetry_incremental.c)
  target_link_libraries(vmar_proto_telemetry_incremental PRIVATE vmar_prototypes::prototypes)
  if(BUILD_TESTING AND VMAR_PROTO_BUILD_TESTS)
    add_test(NAME pt_c1_generic_features COMMAND vmar_proto_generic_features)
    add_test(NAME pt_c1_incremental_telemetry COMMAND vmar_proto_telemetry_incremental)
  endif()
endif()

install(TARGETS vmar_prototypes EXPORT vmar_prototypesTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(VMAR_PROTO_BUILD_SHARED)
  install(TARGETS vmar_prototypes_shared
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
install(DIRECTORY include/vmar_prototypes DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT vmar_prototypesTargets FILE vmar_prototypesTargets.cmake
  NAMESPACE vmar_prototypes:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vmar_prototypes)

configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/vmar_prototypesConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/vmar_prototypesConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vmar_prototypes)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/vmar_prototypesConfigVersion.cmake
  VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/vmar_prototypesConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/vmar_prototypesConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vmar_prototypes)
install(FILES LICENSE README_PT_C1.es.md
  DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/vmar_prototypes)
install(DIRECTORY docs/ DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/vmar_prototypes/docs
  PATTERN ".DS_Store" EXCLUDE
  PATTERN "._*" EXCLUDE)
