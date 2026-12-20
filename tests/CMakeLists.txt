include(CTest)

file(GLOB_RECURSE YACSL_TESTS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
foreach(path IN LISTS YACSL_TESTS)
  get_filename_component(name "${path}" NAME_WE)

  if("${name}" STREQUAL "test_vector" AND YACSL_NO_LIBCPP)
    continue()
  endif()

  message(STATUS "Added test ${name} (${path})")

  add_executable("${name}" "${path}")
  add_warnings("${name}")

  if(YACSL_LINT)
    enable_iwyu("${name}" -Xiwyu --use_c_headers)
    enable_clang_tidy("${name}")
  endif()

  target_compile_definitions(
    "${name}" PRIVATE "YACSL_TESTS_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")

  target_link_libraries("${name}" PRIVATE yacsl)
  add_test(NAME "${name}" COMMAND "${name}")
endforeach()

add_executable(test_process_cat
               "${CMAKE_CURRENT_SOURCE_DIR}/share/test_process/cat.c")
add_executable(test_process_std_streams
               "${CMAKE_CURRENT_SOURCE_DIR}/share/test_process/std_streams.c")
add_executable(test_process_hello_world
               "${CMAKE_CURRENT_SOURCE_DIR}/share/test_process/hello_world.c")
add_executable(test_process_pwd
               "${CMAKE_CURRENT_SOURCE_DIR}/share/test_process/pwd.c")

target_compile_definitions(
  test_process
  PRIVATE "CAT_EXECUTABLE=\"$<TARGET_FILE:test_process_cat>\""
          "STD_STREAMS_EXECUTABLE=\"$<TARGET_FILE:test_process_std_streams>\""
          "HELLO_WORLD_EXECUTABLE=\"$<TARGET_FILE:test_process_hello_world>\""
          "PWD_EXECUTABLE=\"$<TARGET_FILE:test_process_pwd>\"")
