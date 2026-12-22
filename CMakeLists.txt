cmake_minimum_required(VERSION 3.20)
project(esp32_rtos_env_monitor C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options(/W3 /D_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra)
endif()

find_package(Threads REQUIRED)
enable_testing()

# Pure C core: no RTOS, no hardware.
file(GLOB CORE_SRC CONFIGURE_DEPENDS core/*.c)
add_library(core STATIC ${CORE_SRC})
target_include_directories(core PUBLIC core)

# Host build of the firmware: the task code (app/, drivers/) on top of the host port.
file(GLOB APP_SRC CONFIGURE_DEPENDS app/*.c drivers/*.c)
file(GLOB HOST_SRC CONFIGURE_DEPENDS ports/host/*.cpp)
list(FILTER HOST_SRC EXCLUDE REGEX "sim_main\\.cpp$")
add_library(hostsim STATIC ${APP_SRC} ${HOST_SRC})
target_include_directories(hostsim PUBLIC include app drivers ports/host)
target_link_libraries(hostsim PUBLIC core Threads::Threads)

# tests/test_*.c   : only the core
# tests/host_*.c   : the task code on the host port
file(GLOB TEST_SRC CONFIGURE_DEPENDS tests/test_*.c)
foreach(src ${TEST_SRC})
  get_filename_component(name ${src} NAME_WE)
  add_executable(${name} ${src})
  target_link_libraries(${name} PRIVATE core)
  target_compile_definitions(${name} PRIVATE SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  add_test(NAME ${name} COMMAND ${name})
endforeach()

file(GLOB HOST_TEST_SRC CONFIGURE_DEPENDS tests/host_*.c)
foreach(src ${HOST_TEST_SRC})
  get_filename_component(name ${src} NAME_WE)
  add_executable(${name} ${src})
  target_link_libraries(${name} PRIVATE hostsim)
  target_compile_definitions(${name} PRIVATE SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  add_test(NAME ${name} COMMAND ${name})
endforeach()

# The simulator program and the scenario tests appear in later commits.
if(EXISTS ${CMAKE_SOURCE_DIR}/ports/host/sim_main.cpp)
  add_executable(sim_host ports/host/sim_main.cpp)
  target_link_libraries(sim_host PRIVATE hostsim)
endif()
include(tests/scenarios.cmake OPTIONAL)
