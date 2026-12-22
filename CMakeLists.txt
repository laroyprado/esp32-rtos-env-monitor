cmake_minimum_required(VERSION 3.20)
project(esp32_rtos_env_monitor C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options(/W3 /D_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra)
endif()

enable_testing()

file(GLOB CORE_SRC CONFIGURE_DEPENDS core/*.c)
add_library(core STATIC ${CORE_SRC})
target_include_directories(core PUBLIC core)

file(GLOB TEST_SRC CONFIGURE_DEPENDS tests/test_*.c)
foreach(src ${TEST_SRC})
  get_filename_component(name ${src} NAME_WE)
  add_executable(${name} ${src})
  target_link_libraries(${name} PRIVATE core)
  target_compile_definitions(${name} PRIVATE SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  add_test(NAME ${name} COMMAND ${name})
endforeach()
