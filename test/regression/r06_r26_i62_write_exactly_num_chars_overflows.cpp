// R06: scalar (non-AVX2) WriteExactlyNumCharsToPtrFowardReturnLength with a value wider than Num.
// R26: scalar ExactlyNumChars<1> with a value >= 100 reads past the 201-byte digits table.
// SIMD paths keep the low Num digits; the scalar path walks `pos` below zero (unsigned wrap).

#define BOOST_TEST_MODULE R06R26IntegerTest

#include <boost/test/tools/old/interface.hpp>
#include <boost/test/unit_test.hpp>
#include <boost/test/unit_test_suite.hpp>

#include <string>

#include "include/Algos/Integer.hpp"

BOOST_AUTO_TEST_CASE(test_R06_scalar_exactly_num_preserves_low_digits)
{
  char buffer[16] = {};

  const unsigned result = Bin2Chars::Numeric::Integral::ToStrBufferedExactlyNumChars<1>(buffer, 123U);

  BOOST_CHECK_EQUAL(result, 1U);
  BOOST_CHECK_EQUAL(buffer[0], '3');
  BOOST_CHECK_EQUAL(buffer[1], '\0');
}

BOOST_AUTO_TEST_CASE(test_R26_exactly_num_does_not_underwrite_or_overwrite)
{
  char buffer[32] = {};

  const unsigned n_len = Bin2Chars::Numeric::Integral::ToStrBufferedExactlyNumChars<2>(buffer + 8, 12345U);

  // Preserve the buffer before the output.
  BOOST_CHECK_EQUAL(buffer[7], '\0');
  // Only the lowest two digits must be written.
  BOOST_CHECK_EQUAL(std::string(buffer + 8, n_len), "45");
  // Preserve the buffer immediately after the output.
  BOOST_CHECK_EQUAL(buffer[8 + n_len], '\0');
  BOOST_CHECK_EQUAL(n_len, 2U);
}
