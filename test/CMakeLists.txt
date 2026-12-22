# ============================================================
# Helper for its child subdirectories
# ============================================================

function(add_bin2chars_executable name src)
  add_executable(${name} ${src})
  target_link_libraries(${name} PRIVATE Bin2Chars Boost::unit_test_framework)

  # Required on Linux/Unix when dynamically linking against system Boost
  if(NOT WIN32)
    target_compile_definitions(${name} PRIVATE BOOST_TEST_DYN_LINK)
  endif()

  if(BIN2CHARS_CIBUILD)
    target_compile_definitions(${name} PRIVATE BIN2CHARS_CIBUILD)
  endif()

endfunction()

function(add_bin2chars_test name)
  add_test(NAME ${name} COMMAND ${name})
endfunction()

# ============================================================
# Tests & Benchmarks
# ============================================================

enable_testing()

add_subdirectory(unit)
add_subdirectory(regression)
