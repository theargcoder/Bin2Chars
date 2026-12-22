#define BOOST_TEST_MODULE R02I55NearTieTest

#include <boost/test/tools/old/interface.hpp>
#include <boost/test/unit_test.hpp>
#include <boost/test/unit_test_suite.hpp>

#include <charconv>
#include <cmath>
#include <cstdint>
#include <format>
#include <iostream>
#include <limits>
#include <locale>
#include <random>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>

#include "include/Algos/Competition.hpp"
#include "include/Algos/Floating/DecimalExpansion.hpp"
#include "include/Algos/Floating/Exponential.hpp"
#include "include/Helpers/Assembly.hpp"
#include "include/Helpers/Tests.hpp"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"

using namespace Bin2Chars::Tests;

namespace
{
  namespace E = Bin2Chars::Numeric::Floating::ExponentialNotation;
  namespace F = Bin2Chars::Numeric::Floating::DigitsPrecision;
  namespace S = Bin2Chars::Numeric::Std;
  namespace R = Bin2Chars::Numeric::Ryu;

  template <typename T>
  struct Stats
  {
    uint64_t tested = 0;
    uint64_t errors = 0;
  };

  template <typename T>
  void check(Stats<T> &stats, const T value, const int precision, const bool scientific, const char *tag)
  {
    ++stats.tested;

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
      return;

    ++stats.errors;

    std::cout << "\n[R02 " << tag << "] " << (sizeof(T) == sizeof(float) ? "float" : "double") << " P=" << precision
              << " value=" << std::format("{:.17g}", static_cast<double>(value)) << " bits=" << std::format("{:a}", static_cast<double>(value)) << '\n';

    log_str_and_into_hex(LogHexStr("bin2chars", bin2chars), LogHexStr("std::format", std_format), LogHexStr("ryu", ryu));

#ifdef BIN2CHARS_CIBUILD
    BOOST_REQUIRE_MESSAGE(bin2chars == std_format, "R02 near-tie mismatch: " << tag);
#else
    BOOST_CHECK_EQUAL(bin2chars, std_format);
#endif
  }

  template <typename T>
  std::string std_fmt(const T value, const std::chars_format format, const int precision)
  {
    static thread_local char buffer[4096];

    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value, format, precision);

    return { buffer, result.ptr };
  }

  template <typename T>
  void check_neighbours(Stats<T> &stats, const T value, const int precision, const bool scientific, const char *tag)
  {
    const T NEG_INF = -std::numeric_limits<T>::infinity();
    const T POS_INF = std::numeric_limits<T>::infinity();

    check(stats, value, precision, scientific, tag);

    check(stats, std::nextafter(value, POS_INF), precision, scientific, "near-tie+1ulp");

    check(stats, std::nextafter(value, NEG_INF), precision, scientific, "near-tie-1ulp");
  }

  template <typename T>
  void test_near_tie(const long N, std::mt19937_64 &rng, const bool scientific, Stats<T> &stats)
  {
    auto dig = [&rng](const int lower) { return static_cast<char>('0' + lower + static_cast<int>(rng() % static_cast<unsigned>(10 - lower))); };

    for(long i = 0; i < N; ++i)
    {
      if constexpr(std::is_same_v<T, double>)
      {
        if(scientific)
        {
          const int precision = static_cast<int>(rng() % 18);
          const int exponent = static_cast<int>(rng() % 629) - 320;

          std::string decimal(1, dig(1));

          if(precision > 0)
            decimal += '.';

          for(int k = 0; k < precision; ++k)
            decimal += dig(0);

          decimal += (precision == 0 ? ".5" : "5");
          decimal += "e" + std::to_string(exponent);

          T value{};

          std::from_chars(decimal.data(), decimal.data() + decimal.size(), value, std::chars_format::general);

          if(!std::isfinite(value) || value == T{ 0 })
            continue;

          check_neighbours(stats, value, precision, true, "sci");
        }
        else
        {
          const int precision = static_cast<int>(rng() % 40);

          const int leading_zeros = precision > 0 ? static_cast<int>(rng() % static_cast<unsigned>(precision + 1)) : 0;

          std::string decimal = (rng() % 4 == 0) ? std::string(1, dig(1)) : std::string("0");

          decimal += '.';

          for(int k = 0; k < precision; ++k)
          {
            decimal += (k < leading_zeros) ? '0' : dig(0);
          }

          decimal += '5';

          T value{};

          std::from_chars(decimal.data(), decimal.data() + decimal.size(), value, std::chars_format::general);

          if(value == T{ 0 })
            continue;

          check_neighbours(stats, value, precision, false, "fix");
        }
      }
      else if constexpr(std::is_same_v<T, float>)
      {
        const int precision = static_cast<int>(rng() % 8);
        const int exponent = static_cast<int>(rng() % 84) - 45;

        std::string decimal(1, dig(1));

        if(precision > 0)
          decimal += '.';

        for(int k = 0; k < precision; ++k)
          decimal += dig(0);

        decimal += (precision == 0 ? ".5" : "5");
        decimal += "e" + std::to_string(exponent);

        T value{};

        std::from_chars(decimal.data(), decimal.data() + decimal.size(), value, std::chars_format::general);

        if(!std::isfinite(value) || value == T{ 0 })
          continue;

        check_neighbours(stats, value, precision, true, "sci");
      }
    }
  }

  template <typename T>
  void run_test(const long N)
  {
    std::mt19937_64 rng(20261218);

    Stats<T> exponential;
    Stats<T> fixed;

    test_near_tie(N, rng, true, exponential);

    if constexpr(std::is_same_v<T, double>)
      test_near_tie(N, rng, false, fixed);

    const auto pretty_name = boost::typeindex::type_id<T>().pretty_name();

    constexpr std::string_view RESET = "\033[0m";
    constexpr std::string_view GREEN = "\033[32m";
    constexpr std::string_view RED = "\033[31m";

    const std::locale us_locale("en_US.UTF-8");

    std::cout << std::format(us_locale, "\nR02 EXPONENTIAL {}: {:L} tested, {}{}{} mismatches\n", pretty_name, exponential.tested, exponential.errors == 0 ? GREEN : RED,
                             exponential.errors, RESET);

    if constexpr(std::is_same_v<T, double>)
    {
      std::cout << std::format(us_locale, "R02 FIXED       {}: {:L} tested, {}{}{} mismatches\n", pretty_name, fixed.tested, fixed.errors == 0 ? GREEN : RED, fixed.errors, RESET);
    }

    BOOST_CHECK_EQUAL(exponential.errors, 0);

    if constexpr(std::is_same_v<T, double>)
      BOOST_CHECK_EQUAL(fixed.errors, 0);
  }

} // namespace

BOOST_AUTO_TEST_CASE(test_R02_I55_near_tie_rounding)
{
  Bin2Chars::Helpers::Assembly::pin_thread_to_cpu(0);

  const long N = 200000;

  // Float: exponential notation.
  run_test<float>(N);

  // Double: exponential and fixed notation.
  run_test<double>(N);
}

#pragma GCC diagnostic pop
//
