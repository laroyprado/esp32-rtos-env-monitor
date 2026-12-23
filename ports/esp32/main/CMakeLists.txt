# The same core/, drivers/ and app/ sources as the host build; only the port files are different.
set(ROOT ${CMAKE_CURRENT_LIST_DIR}/../../..)
file(GLOB SHARED_SRC ${ROOT}/core/*.c ${ROOT}/drivers/*.c ${ROOT}/app/*.c)

idf_component_register(
  SRCS main.c os_freertos.c hal_esp32.c ${SHARED_SRC}
  INCLUDE_DIRS . ${ROOT}/include ${ROOT}/core ${ROOT}/drivers ${ROOT}/app
  REQUIRES driver esp_timer esp_system log)
