#define BOOST_TEST_MODULE NearTieTest

#include <boost/test/tools/old/interface.hpp>
#include <boost/test/unit_test.hpp>
#include <boost/test/unit_test_suite.hpp>

#include <boost/multiprecision/cpp_int.hpp>
#include <boost/type_index.hpp>

#include <charconv>
#include <cmath>
#include <cstdint>
#include <format>
#include <iostream>
#include <limits>
#include <locale>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <type_traits>

#include "include/Algos/Competition.hpp"
#include "include/Algos/Floating/Exponential.hpp"
#include "include/Helpers/Assembly.hpp"
#include "include/Helpers/Tests.hpp"

using namespace Bin2Chars::Tests;

namespace
{
  using boost::multiprecision::cpp_int;

  inline cpp_int Pow10(const int exponent)
  {
    cpp_int result = 1;

    for(int i = 0; i < exponent; ++i)
      result *= 10;

    return result;
  }

  inline std::string ScientificString(const cpp_int &coefficient, const int quantum_exp)
  {
    const auto digits = coefficient.convert_to<std::string>();

    // midpoint = coefficient * 10^(quantum_exp - 1)
    const int exponent = quantum_exp + static_cast<int>(digits.size()) - 2;

    std::string result;
    result.push_back(digits[0]);

    if(digits.size() > 1)
    {
      result.push_back('.');
      result.append(digits, 1, std::string::npos);
    }

    result.push_back('e');

    if(exponent >= 0)
      result.push_back('+');

    result += std::to_string(exponent);

    return result;
  }

  inline std::string DecimalMidpointNearPow2(const int binary_exp, const int precision, const bool is_exponential)
  {
    cpp_int numerator = 1;
    cpp_int denominator = 1;

    if(binary_exp >= 0)
      numerator <<= binary_exp;
    else
      denominator <<= -binary_exp;

    auto compare_pow10 = [&](const int e)
    {
      cpp_int lhs = numerator;
      cpp_int rhs = denominator;

      if(e >= 0)
        rhs *= Pow10(e);
      else
        lhs *= Pow10(-e);

      if(lhs < rhs)
        return -1;

      if(lhs > rhs)
        return 1;

      return 0;
    };

    // Estimate the decimal exponent, then correct it exactly.
    int decimal_exp = static_cast<int>(std::floor(static_cast<long double>(binary_exp) * std::log10(2.0L)));

    while(compare_pow10(decimal_exp) < 0)
      --decimal_exp;

    while(compare_pow10(decimal_exp + 1) >= 0)
      ++decimal_exp;

    const int quantum_exp = is_exponential ? decimal_exp - precision : -precision;

    cpp_int scaled_num = numerator;
    cpp_int scaled_den = denominator;

    if(quantum_exp >= 0)
      scaled_den *= Pow10(quantum_exp);
    else
      scaled_num *= Pow10(-quantum_exp);

    // m = floor(2^binary_exp / 10^quantum_exp).
    const cpp_int m = scaled_num / scaled_den;
    const cpp_int remainder = scaled_num % scaled_den;

    cpp_int coefficient;
    int midpoint_quantum_exp = quantum_exp;

    if(is_exponential && m == Pow10(precision) && 40 * remainder <= 9 * scaled_den)
    {
      const cpp_int last = Pow10(precision + 1) - 1;

      coefficient = (2 * last + 1) * 5;

      // Previous decade has a quantum ten times smaller.
      --midpoint_quantum_exp;
    }
    else
    {
      coefficient = (2 * m + 1) * 5;
    }

    return ScientificString(coefficient, midpoint_quantum_exp);
  }

  template <bool is_exponential, typename Type>
  void lopper_format_T(const int &PRECISION, uint64_t &test_ct, uint64_t &err_ct)
  {
    static_assert(std::numeric_limits<Type>::radix == 2);

    constexpr int FIRST_EXP = std::numeric_limits<Type>::min_exponent - std::numeric_limits<Type>::digits;

    // Includes the first exponent outside the finite floating-point range.
    constexpr int LAST_EXP = std::numeric_limits<Type>::max_exponent;

    const Type NEG_INF = -std::numeric_limits<Type>::infinity();

    const Type POS_INF = std::numeric_limits<Type>::infinity();

    auto check = [&](const Type val)
    {
      ++test_ct;

      std::string bin2chars;
      std::string std_format;
      std::string ryu;

      if constexpr(is_exponential)
      {
        bin2chars = Bin2Chars::Numeric::Floating::ExponentialNotation::ToStr(val, PRECISION);
        std_format = Bin2Chars::Numeric::Std::to_string<true>(val, PRECISION);
        ryu = Bin2Chars::Numeric::Ryu::Exponential::ToStr(val, PRECISION);
      }
      else
      {
        bin2chars = Bin2Chars::Numeric::Floating::DigitsPrecision::ToStr(val, PRECISION);
        std_format = Bin2Chars::Numeric::Std::to_string<false>(val, PRECISION);
        ryu = Bin2Chars::Numeric::Ryu::Fixed::ToStr(val, PRECISION);
      }

      if(bin2chars == std_format || (bin2chars.contains("nan") && std_format.contains("nan")))
        return;

      ++err_ct;

      // for debugging
      if constexpr(is_exponential)
      {
        bin2chars = Bin2Chars::Numeric::Floating::ExponentialNotation::ToStr(val, PRECISION);
      }
      else
      {
        bin2chars = Bin2Chars::Numeric::Floating::DigitsPrecision::ToStr(val, PRECISION);
      }

      log_str_and_into_hex(LogHexStr("bin2chars", bin2chars), LogHexStr("std::format", std_format), LogHexStr("ryu", ryu));

#ifdef BIN2CHARS_CIBUILD
      BOOST_REQUIRE(bin2chars == std_format);
#else
      BOOST_CHECK_EQUAL(bin2chars, std_format);
#endif
    };

    // Parse an explicit decimal value and test its three adjacent floating-point values.
    // These are the five concrete FP-01 regression cases from the audit report.
    auto check_decimal_neighbours = [&](const std::string_view text)
    {
      Type value{};

      const auto [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value, std::chars_format::general);

      BOOST_REQUIRE(ec == std::errc{});
      BOOST_REQUIRE(ptr == text.data() + text.size());

      // Positive neighbours.
      check(std::nextafter(value, NEG_INF));
      check(value);
      check(std::nextafter(value, POS_INF));

      // Negative neighbours.
      const Type negative = -value;

      check(std::nextafter(negative, NEG_INF));
      check(negative);
      check(std::nextafter(negative, POS_INF));
    };

    // Explicit FP-01 regressions
    // Test the exact decimal literals reported by the audit, plus the immediately adjacent floating-point values
    if constexpr(std::is_same_v<Type, double>)
    {
      if constexpr(is_exponential)
      {
        if(PRECISION == 0)
        {
          // Exponential: 1.5e-300 -> 2e-300.
          check_decimal_neighbours("1.5e-300");

          // Exponential: 8.5e+256 -> 9e+256.
          check_decimal_neighbours("8.5e256");
        }

        if(PRECISION == 1)
        {
          // Exponential: 4.25e+299 -> 4.3e+299.
          check_decimal_neighbours("4.25e299");
        }
      }
      else
      {
        if(PRECISION == 9)
        {
          // Fixed: 5e-10 -> 0.000000001.
          check_decimal_neighbours("5e-10");
        }

        if(PRECISION == 14)
        {
          // Fixed: 3.5e-14 -> 0.00000000000004.
          check_decimal_neighbours("3.5e-14");
        }
      }
    }

    // Sweep every binary exponent.
    // double: [-1074, 1024] float:  [-149, 128]
    for(int n = FIRST_EXP; n <= LAST_EXP; ++n)
    {
      const std::string midpoint = DecimalMidpointNearPow2(n, PRECISION, is_exponential);

      Type nearest{};

      const auto [ptr, ec] = std::from_chars(midpoint.data(), midpoint.data() + midpoint.size(), nearest, std::chars_format::scientific);

      if(ec == std::errc::result_out_of_range)
      {
        // The midpoint is outside the finite Type range - Exercise the overflow boundary separately.
        if(n == LAST_EXP)
        {
          const Type max = std::numeric_limits<Type>::max();

          check(std::nextafter(max, NEG_INF));
          check(max);
          check(std::nextafter(max, POS_INF));

          continue;
        }

        BOOST_REQUIRE_MESSAGE(false, "Midpoint unexpectedly outside floating-point range: " + midpoint);
      }

      BOOST_REQUIRE(ec == std::errc{});
      BOOST_REQUIRE(ptr == midpoint.data() + midpoint.size());

      // Three consecutive representable values around the midpoint.
      const Type before = std::nextafter(nearest, NEG_INF);

      const Type after = std::nextafter(nearest, POS_INF);

      check(before);
      check(nearest);
      check(after);

      // Also exercise the negative equivalents.
      const Type negative = -nearest;

      check(std::nextafter(negative, NEG_INF));
      check(negative);
      check(std::nextafter(negative, POS_INF));
    }
  }

  template <bool exponential, typename T>
  auto tester_format_exponential(const T &, const int &PRECISION)
  {
    uint64_t test_ct{ 0 };
    uint64_t err_ct{ 0 };

    lopper_format_T<exponential, T>(PRECISION, test_ct, err_ct);

    return std::make_tuple(test_ct, err_ct);
  }

  template <typename T>
    requires std::is_floating_point_v<T>
  void test_and_benchmark_float(const T &, const int &PRECISION)
  {
    constexpr std::string_view RESET = "\033[0m";
    constexpr std::string_view GREEN = "\033[32m";
    constexpr std::string_view RED = "\033[31m";

    const auto pretty_name = boost::typeindex::type_id<T>().pretty_name();

    const std::locale us_locale("en_US.UTF-8");

    // Exponential formatting.
    {
      const auto [test_ct, err_ct] = tester_format_exponential<true>(static_cast<T>(0), PRECISION);

      std::cout << std::format(us_locale,
                               "All {:L} exponential formatting tests {} {} {} "
                               "for type '{}' with precision '{}'",
                               test_ct, (err_ct == 0) ? GREEN : RED, (err_ct == 0) ? "passed" : "failed", RESET, pretty_name, PRECISION)
                << "\n";
    }

    // Fixed formatting.
    {
      const auto [test_ct, err_ct] = tester_format_exponential<false>(static_cast<T>(0), PRECISION);

      std::cout << std::format(us_locale,
                               "All {:L} fixed       formatting tests {} {} {} "
                               "for type '{}' with precision '{}'",
                               test_ct, (err_ct == 0) ? GREEN : RED, (err_ct == 0) ? "passed" : "failed", RESET, pretty_name, PRECISION)
                << "\n";
    }
  }

} // namespace

BOOST_AUTO_TEST_CASE(test_all_floating_point_v)
{
  Bin2Chars::Helpers::Assembly::pin_thread_to_cpu(0);

  // Floats.
  for(int i = 0; i <= 20; i++)
    test_and_benchmark_float(static_cast<float>(0), i);

  test_and_benchmark_float(static_cast<float>(0), 50);
  test_and_benchmark_float(static_cast<float>(0), 60);
  test_and_benchmark_float(static_cast<float>(0), 70);
  test_and_benchmark_float(static_cast<float>(0), 80);
  test_and_benchmark_float(static_cast<float>(0), 90);
  test_and_benchmark_float(static_cast<float>(0), 100);
  test_and_benchmark_float(static_cast<float>(0), 110);
  test_and_benchmark_float(static_cast<float>(0), 120);
  test_and_benchmark_float(static_cast<float>(0), 130);
  test_and_benchmark_float(static_cast<float>(0), 140);
  test_and_benchmark_float(static_cast<float>(0), 150);
  test_and_benchmark_float(static_cast<float>(0), 160);
  test_and_benchmark_float(static_cast<float>(0), 170);
  test_and_benchmark_float(static_cast<float>(0), 180);

  // Doubles.
  for(int i = 0; i <= 50; i++)
    test_and_benchmark_float(static_cast<double>(0), i);

  test_and_benchmark_float(static_cast<double>(0), 100);
  test_and_benchmark_float(static_cast<double>(0), 150);
  test_and_benchmark_float(static_cast<double>(0), 200);
  test_and_benchmark_float(static_cast<double>(0), 250);
  test_and_benchmark_float(static_cast<double>(0), 300);
  test_and_benchmark_float(static_cast<double>(0), 350);
  test_and_benchmark_float(static_cast<double>(0), 400);
  test_and_benchmark_float(static_cast<double>(0), 450);
  test_and_benchmark_float(static_cast<double>(0), 500);
  test_and_benchmark_float(static_cast<double>(0), 550);
  test_and_benchmark_float(static_cast<double>(0), 600);
  test_and_benchmark_float(static_cast<double>(0), 650);
  test_and_benchmark_float(static_cast<double>(0), 700);
  test_and_benchmark_float(static_cast<double>(0), 750);
  test_and_benchmark_float(static_cast<double>(0), 800);
}
