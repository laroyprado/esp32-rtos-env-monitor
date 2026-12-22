if(TARGET sim_host)
  function(add_scenario name csv)
    add_test(NAME sim_${name}
      COMMAND ${CMAKE_COMMAND}
        -DSIM=$<TARGET_FILE:sim_host>
        -DCSV=${CMAKE_SOURCE_DIR}/scenarios/${csv}
        -DOUT=${CMAKE_BINARY_DIR}/sim_${name}.jsonl
        -DCANDUMP=${CMAKE_BINARY_DIR}/sim_${name}.candump
        ${ARGN}
        -P ${CMAKE_SOURCE_DIR}/tests/run_scenario.cmake)
  endfunction()

  add_scenario(heat_up heat_up.csv
    "-DEXPECT_1=state.:.normal" "-DEXPECT_2=state.:.warn" "-DEXPECT_3=state.:.alarm"
    "-DEXPECT_4=detail.:.silenced" "-DEXPECT_5=sim_end"
    "-DNOT_1=sensor_fail")

  add_scenario(loose_wire loose_wire.csv
    "-DEXPECT_1=detail.:.sensor_fail" "-DEXPECT_2=state.:.sensor_fail"
    "-DEXPECT_3=detail.:.normal" "-DNOT_1=state.:.alarm")

  add_scenario(absurd_reading absurd_reading.csv
    "-DEXPECT_1=sample_rejected" "-DNOT_1=state.:.alarm" "-DNOT_2=sensor_fail")

  add_scenario(humid_room humid_room.csv
    "-DEXPECT_1=state.:.alarm" "-DNOT_1=sensor_fail")

  add_scenario(wrong_chip wrong_chip.csv
    "-DEXPECT_1=bad_chip_id" "-DNOT_1=sensor_ready")
endif()
