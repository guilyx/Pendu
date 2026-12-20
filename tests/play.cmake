# Runs PENDU with ARGS, feeding INPUT on stdin. Checks the exit code is
# EXPECT_CODE and, if EXPECT is set, that stdout matches that file exactly.
execute_process(
  COMMAND ${PENDU} ${ARGS}
  INPUT_FILE ${INPUT}
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err
  RESULT_VARIABLE code)
message("${out}")
if(NOT code STREQUAL EXPECT_CODE)
  message(FATAL_ERROR "exit code ${code}, expected ${EXPECT_CODE}\n${err}")
endif()
if(DEFINED EXPECT)
  file(READ ${EXPECT} expected)
  if(NOT out STREQUAL expected)
    message(FATAL_ERROR "output differs from ${EXPECT}")
  endif()
endif()
