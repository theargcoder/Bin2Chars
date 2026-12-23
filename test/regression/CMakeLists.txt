# ------------------------------------------------------------
# Targets & Tests Setup
# ------------------------------------------------------------

add_bin2chars_executable(test_r01_i56_signed_zero r01_i56_signed_zero.cpp)
add_bin2chars_executable(test_r02_i55_near_tie r02_i55_near_tie.cpp)
add_bin2chars_executable(test_r06_r26_i62_write_exactly_num_chars_overflows
                         r06_r26_i62_write_exactly_num_chars_overflows.cpp)

add_bin2chars_test(test_r02_i55_near_tie)
add_bin2chars_test(test_r01_i56_signed_zero)
add_bin2chars_test(test_r06_r26_i62_write_exactly_num_chars_overflows)
