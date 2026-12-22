# ------------------------------------------------------------
# Targets & Tests Setup
# ------------------------------------------------------------

add_bin2chars_executable(test_magic_math magic_math.cpp)
add_bin2chars_executable(test_exp_table exp_table.cpp)

add_bin2chars_test(test_magic_math)
add_bin2chars_test(test_exp_table)

add_subdirectory(numeric)
