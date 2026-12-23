#define BOOST_TEST_MODULE R01I56SignedZeroTest

#include <boost/test/tools/old/interface.hpp>
#include <boost/test/unit_test.hpp>
#include <boost/test/unit_test_suite.hpp>

#include <cmath>
#include <iostream>
#include <limits>
#include <string>

#include "include/Algos/Competition.hpp"
#include "include/Algos/Floating/DecimalExpansion.hpp"
#include "include/Algos/Floating/Exponential.hpp"
#include "include/Helpers/Assembly.hpp"
#include "include/Helpers/Tests.hpp"

using namespace Bin2Chars::Tests;

namespace
{
  namespace E = Bin2Chars::Numeric::Floating::ExponentialNotation;
  namespace F = Bin2Chars::Numeric::Floating::DigitsPrecision;
  namespace S = Bin2Chars::Numeric::Std;
  namespace R = Bin2Chars::Numeric::Ryu;

  template <typename T>
  void check(const char *what, const T value, const int precision, const bool scientific)
  {
    std::string bin2chars;
    std::string std_format;
    std::string ryu;

    if(scientific)
    {
      bin2chars = E::ToStr(value, precision);
      std_format = S::to_string<true>(value, precision);
      ryu = R::Exponential::ToStr(value, precision);
    }
    else
    {
      bin2chars = F::ToStr(value, precision);
      std_format = S::to_string<false>(value, precision);
      ryu = R::Fixed::ToStr(value, precision);
    }

    if(bin2chars == std_format)
    {
      return;
    }

    std::cout << "\n[R01 " << what << "] " << (sizeof(T) == sizeof(float) ? "float" : "double") << " P=" << precision << " signbit=" << std::signbit(value) << '\n';

    log_str_and_into_hex(LogHexStr("bin2chars", bin2chars), LogHexStr("std::format", std_format), LogHexStr("ryu", ryu));

#ifdef BIN2CHARS_CIBUILD
    BOOST_REQUIRE_MESSAGE(bin2chars == std_format, "R01 signed-zero mismatch: " << what);
#else
    BOOST_CHECK_EQUAL(bin2chars, std_format);
#endif
  }

  template <typename T>
  void check_negative_zero(const char *type_name)
  {
    const T negative_zero = -T{ 0 };

    BOOST_REQUIRE(std::signbit(negative_zero));

    for(const int precision : { 0, 3 })
    {
      check(type_name, negative_zero, precision, true);

      check(type_name, negative_zero, precision, false);
    }
  }

  void check_negative_infinity()
  {
    const double negative_infinity = -std::numeric_limits<double>::infinity();

    BOOST_REQUIRE(std::isinf(negative_infinity));
    BOOST_REQUIRE(std::signbit(negative_infinity));

    check("negative infinity", negative_infinity, 2, true);
  }

} // namespace

BOOST_AUTO_TEST_CASE(test_R01_I55_signed_zero_and_special_values)
{
  Bin2Chars::Helpers::Assembly::pin_thread_to_cpu(1);

  // Negative zero.
  check_negative_zero<double>("negative zero");
  check_negative_zero<float>("negative zero");

  // Negative infinity.
  check_negative_infinity();
}
