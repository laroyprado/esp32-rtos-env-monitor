# Runs sim_host on a scenario and checks the JSON output with regular expressions.
#   -DSIM=... -DCSV=... -DOUT=... -DCANDUMP=... -DEXPECT_1=regex ... -DNOT_1=regex ...
# A "." in a regex stands for the quote characters of the JSON text.
execute_process(
  COMMAND ${SIM} --scenario ${CSV} --speed 50 --out ${OUT} --candump ${CANDUMP}
  RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "sim_host failed with ${rc}")
endif()

file(READ ${OUT} text)
foreach(i RANGE 1 8)
  if(DEFINED EXPECT_${i})
    if(NOT text MATCHES "${EXPECT_${i}}")
      message(FATAL_ERROR "expected to find: ${EXPECT_${i}}\n--- output ---\n${text}")
    endif()
  endif()
  if(DEFINED NOT_${i})
    if(text MATCHES "${NOT_${i}}")
      message(FATAL_ERROR "did not expect: ${NOT_${i}}\n--- output ---\n${text}")
    endif()
  endif()
endforeach()
