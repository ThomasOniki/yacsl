cmake_minimum_required(VERSION 3.28)
project(yacsl LANGUAGES CXX C)

include(
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/cmake-helpers/cmake-helpers.cmake")

include(CMakeDependentOption)

cmake_dependent_option(YACSL_WERROR "Treat warnings as errors." ON
                       "PROJECT_IS_TOP_LEVEL" OFF)
cmake_dependent_option(
  YACSL_LINT "Enable linting." ON
  "PROJECT_IS_TOP_LEVEL AND (CMAKE_CXX_COMPILER_ID STREQUAL Clang)" OFF)
option(YACSL_NO_LIBCPP "Don't link with the c++ standard library." OFF)
option(YACSL_PCH "Use a precompiled header." ON)

add_library(yacsl)
add_library(yacsl::yacsl ALIAS yacsl)

source_directory(yacsl "${CMAKE_CURRENT_SOURCE_DIR}/src")
public_include_directory(yacsl "${CMAKE_CURRENT_SOURCE_DIR}/include")
gen_export_header(yacsl "yacsl/compiler/export.hpp" "YACSL_API")

add_warnings(yacsl)

if(YACSL_LINT)
  enable_clang_tidy(yacsl)
  enable_iwyu(yacsl -Xiwyu --use_c_headers)
endif()

set_utf8(yacsl)
set_hidden_visibility(yacsl)
link_threads(yacsl)
target_compile_features(yacsl PUBLIC cxx_std_26)

set_target_properties(yacsl PROPERTIES COMPILE_WARNING_AS_ERROR
                                       $<BOOL:YACSL_WERROR>)

if(YACSL_NO_LIBCPP)
  target_compile_options(yacsl PUBLIC "-nostdinc++" "-fno-exceptions")
  target_link_options(yacsl PUBLIC "-nostdlib++")
  target_compile_definitions(yacsl PUBLIC YACSL_NO_LIBCPP)
endif()

if(YACSL_PCH)
  target_precompile_headers(yacsl PUBLIC
                            "${CMAKE_CURRENT_SOURCE_DIR}/src/pch.hpp")
endif()

if(PROJECT_IS_TOP_LEVEL)
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/tests")
endif()

install_project_targets(yacsl TARGETS yacsl DEPENDENCIES Threads)
