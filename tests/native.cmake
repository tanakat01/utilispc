execute_process(
  COMMAND "${utilisp}" -n -h 512 "${script}"
  RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors
  TIMEOUT 30)
set(expected "interpreted\nfixnum-boundary\nbignum\nfloat\nlowercase\ngc-reference\ngc-vector\nheap-extension\ncompiled\nnegative-product\nremainder-fixnum\nspread\nrecompiled\n")
if(NOT result EQUAL 0 OR NOT output STREQUAL expected)
  message(FATAL_ERROR "UtiLisp/C test failed (${result})\n${output}${errors}")
endif()


set(test_dir "${CMAKE_CURRENT_BINARY_DIR}/native module test")
file(MAKE_DIRECTORY "${test_dir}")
file(REMOVE "${test_dir}/square test.o" "${test_dir}/top level.o")
file(WRITE "${test_dir}/square.l" "(defun square (x) (times x x))\n")
file(WRITE "${test_dir}/top.l" "(setq module-answer 42)\n")
execute_process(
  COMMAND "${utilisp}" -n -E "(progn (compfile \"square.l\" \"square test.o\") (compfile \"top.l\" \"top level.o\"))"
  WORKING_DIRECTORY "${test_dir}"
  RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors TIMEOUT 15)
if(NOT result EQUAL 0 OR NOT EXISTS "${test_dir}/square test.o")
  message(FATAL_ERROR "compfile failed (${result})\n${output}${errors}")
endif()
execute_process(
  COMMAND "${utilisp}" -n -E "(progn (system-code-load \"square test.o\" \"top level.o\") (print (square 12)) (print module-answer))"
  WORKING_DIRECTORY "${test_dir}"
  RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors TIMEOUT 15)
if(NOT result EQUAL 0 OR NOT output STREQUAL "144\n42\n")
  message(FATAL_ERROR "system-code-load failed (${result})\n${output}${errors}")
endif()
