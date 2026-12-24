#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#if defined(_MSC_VER) || defined(__x86_64__) || defined(__i386__)
#include <immintrin.h> // x86 SIMD
#elif defined(__ARM_NEON) || defined(__aarch64__)
#include <arm_neon.h> // ARM SIMD
#endif

#include "include/Helpers/Math.hpp"

namespace Bin2Chars::Helpers::Simd
{
#if (defined(_MSC_VER) || defined(__x86_64__) || defined(__i386__)) && (defined(__AVX512BW__) || defined(__AVX512VL__) || defined(__AVX2__))
  namespace Debug
  {
    /**
     * @brief Maps a bit-width to the appropriate unsigned integer type.
     * Special case: 8-bit lanes are mapped to uint16_t to prevent debugger ASCII rendering.
     */

    template <size_t BitWidth>
    struct LaneType
    {
      using type
          = std::conditional_t<BitWidth == 8, uint16_t,
                               std::conditional_t<BitWidth == 16, uint16_t, std::conditional_t<BitWidth == 32, uint32_t, std::conditional_t<BitWidth == 64, uint64_t, void>>>>;
    };

    /**
     * @brief Extracts lanes from __m128i, __m256i, or __m512i registers into a std::array.
     * @tparam BitWidth The size of the lane in bits (8, 16, 32, 64).
     * @param reg The SIMD register to extract from.
     */
    template <size_t BitWidth, typename RegType>
    inline auto extract_lanes(const RegType &reg)
    {
      constexpr size_t total_bytes = sizeof(RegType);
      constexpr size_t num_lanes = (total_bytes * 8) / BitWidth;
      using NumOfElemns = typename LaneType<BitWidth>::type;

      std::array<NumOfElemns, num_lanes> result;

      if constexpr(BitWidth == 8)
      {
        // Intermediary buffer to avoid debugger ASCII char issues
        alignas(RegType) uint8_t buffer[total_bytes];

        if constexpr(sizeof(RegType) == sizeof(__m64))
        {
          _mm_stream_pi(reinterpret_cast<__m64 *>(static_cast<void *>(buffer)), reg);
        }
        else if constexpr(sizeof(RegType) == sizeof(__m128i))
        {
          _mm_storeu_si128(reinterpret_cast<__m128i_u *>(static_cast<void *>(buffer)), reg);
        }
        else if constexpr(sizeof(RegType) == sizeof(__m256i))
        {
          _mm256_storeu_si256(reinterpret_cast<__m256i_u *>(static_cast<void *>(buffer)), reg);
        }
        else if constexpr(sizeof(RegType) == sizeof(__m512i))
        {
          _mm512_storeu_si512(reinterpret_cast<void *>(static_cast<void *>(buffer)), reg);
        }

        for(size_t i = 0; i < num_lanes; ++i)
        {
          result[i] = static_cast<uint16_t>(buffer[i]);
        }
      }
      else
      {
        // Direct store for 16, 32, and 64-bit lanes
        if constexpr(sizeof(RegType) == sizeof(__m64))
        {
          _mm_stream_pi(reinterpret_cast<__m64 *>(static_cast<void *>(result.data())), reg);
        }
        else if constexpr(sizeof(RegType) == sizeof(__m128i))
        {
          _mm_storeu_si128(reinterpret_cast<__m128i *>(static_cast<void *>(result.data())), reg);
        }
        else if constexpr(sizeof(RegType) == sizeof(__m256i))
        {
          _mm256_storeu_si256(reinterpret_cast<__m256i *>(static_cast<void *>(result.data())), reg);
        }
        else if constexpr(sizeof(RegType) == sizeof(__m512i))
        {
          _mm512_storeu_si512(reinterpret_cast<void *>(static_cast<void *>(result.data())), reg);
        }
      }

      return result;
    }
  } // namespace Debug
#endif

#if defined(_MSC_VER)
#define BIN2CHARS_ALWAYS_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define BIN2CHARS_ALWAYS_INLINE inline __attribute__((always_inline))
#else
#define BIN2CHARS_ALWAYS_INLINE inline
#endif

  struct struct_uint128_t
  {
    uint64_t hi;
    uint64_t lo;
  };

  inline constexpr struct_uint128_t ENTRY(uint64_t digits, uint64_t offset) noexcept
  {
    if(offset == 0)
      return { .hi = digits, .lo = 0 };

    return { .hi = digits - 1U, .lo = uint64_t{ 0 } - offset };
  }

  template <typename T>
    requires std::is_integral_v<T> && std::is_unsigned_v<T>
  struct LenTable;

  template <>
  struct LenTable<uint64_t>
  {
    // clang-format off
  static constexpr struct_uint128_t TABLE[] = { ENTRY(1, 0), ENTRY(1, 0), ENTRY(1, 0), ENTRY(2, 10), ENTRY(2, 10), ENTRY(2, 10), ENTRY(3, 100), ENTRY(3, 100), ENTRY(3, 100), 
                                         ENTRY(4, 1000), ENTRY(4, 1000), ENTRY(4, 1000), ENTRY(4, 1000), ENTRY(5, 10000), ENTRY(5, 10000), ENTRY(5, 10000), 
                                         ENTRY(6, 100000), ENTRY(6, 100000), ENTRY(6, 100000), ENTRY(7, 1000000), ENTRY(7, 1000000), ENTRY(7, 1000000), 
                                         ENTRY(7, 1000000), ENTRY(8, 10000000), ENTRY(8, 10000000), ENTRY(8, 10000000), ENTRY(9, 100000000), ENTRY(9, 100000000), 
                                         ENTRY(9, 100000000), ENTRY(10, 1000000000), ENTRY(10, 1000000000), ENTRY(10, 1000000000), ENTRY(10, 1000000000), 
                                         ENTRY(11, 10000000000ULL), ENTRY(11, 10000000000ULL), ENTRY(11, 10000000000ULL), ENTRY(12, 100000000000ULL), 
                                         ENTRY(12, 100000000000ULL), ENTRY(12, 100000000000ULL), ENTRY(13, 1000000000000ULL), ENTRY(13, 1000000000000ULL),
                                         ENTRY(13, 1000000000000ULL), ENTRY(13, 1000000000000ULL), ENTRY(14, 10000000000000ULL), ENTRY(14, 10000000000000ULL), 
                                         ENTRY(14, 10000000000000ULL), ENTRY(15, 100000000000000ULL), ENTRY(15, 100000000000000ULL), ENTRY(15, 100000000000000ULL), 
                                         ENTRY(16, 1000000000000000ULL), ENTRY(16, 1000000000000000ULL), ENTRY(16, 1000000000000000ULL), ENTRY(16, 1000000000000000ULL), 
                                         ENTRY(17, 10000000000000000ULL), ENTRY(17, 10000000000000000ULL), ENTRY(17, 10000000000000000ULL), 
                                         ENTRY(18, 100000000000000000ULL), ENTRY(18, 100000000000000000ULL), ENTRY(18, 100000000000000000ULL), 
                                         ENTRY(19, 1000000000000000000ULL), ENTRY(19, 1000000000000000000ULL), ENTRY(19, 1000000000000000000ULL), 
                                         ENTRY(19, 1000000000000000000ULL), ENTRY(20, 10000000000000000000ULL) };
    // clang-format on
  };
  template <>
  struct LenTable<uint32_t>
  {
    static constexpr uint64_t TABLE[] = { 4294967296ULL,  8589934582ULL,  8589934582ULL,  8589934582ULL,  12884901788ULL, 12884901788ULL, 12884901788ULL, 17179868184ULL,
                                          17179868184ULL, 17179868184ULL, 21474826480ULL, 21474826480ULL, 21474826480ULL, 21474826480ULL, 25769703776ULL, 25769703776ULL,
                                          25769703776ULL, 30063771072ULL, 30063771072ULL, 30063771072ULL, 34349738368ULL, 34349738368ULL, 34349738368ULL, 34349738368ULL,
                                          38554705664ULL, 38554705664ULL, 38554705664ULL, 41949672960ULL, 41949672960ULL, 41949672960ULL, 42949672960ULL, 42949672960ULL };
  };

  template <>
  struct LenTable<uint16_t>
  {
    static constexpr uint32_t TABLE[] = { 65536, 65536, 65536, 131062, 131072, 131072, 196508, 196608, 196608, 261144, 262144, 262144, 262144, 317680, 327680, 327680 };
  };

  template <typename T>
    requires std::is_integral_v<T> && std::is_unsigned_v<T>
  BIN2CHARS_ALWAYS_INLINE unsigned calculate_len(const T &input)
  {
    using LEN_TABLE = LenTable<T>;
    if constexpr(std::is_same_v<T, uint64_t>)
    {
      const unsigned comp = 63U - static_cast<unsigned>(std::countl_zero(input | uint64_t{ 1 }));
      const struct_uint128_t entry = LEN_TABLE::TABLE[comp];
      const uint64_t lo = input + entry.lo;
      const auto carry = static_cast<uint64_t>(lo < input);

      return static_cast<unsigned>(entry.hi + carry);
    }
    else if constexpr(std::is_same_v<T, uint32_t>)
    {
      const unsigned comp = 31U - static_cast<unsigned>(std::countl_zero(input | 1U));
      return static_cast<unsigned>((input + LEN_TABLE::TABLE[comp]) >> 32U);
    }
    else if constexpr(std::is_same_v<T, uint16_t>)
    {
      const unsigned comp = 31U - static_cast<unsigned>(std::countl_zero(input | 1U));
      return static_cast<unsigned>((input + LEN_TABLE::TABLE[comp]) >> 16U);
    }
  }

#if (defined(__ARM_NEON) || defined(__aarch64__))
  namespace ARM64
  {
    inline __attribute__((always_inline)) void StoreU64(char *dst, uint64_t value) noexcept
    {
      __asm__ volatile("str %x[value], [%[dst]]" : : [dst] "r"(dst), [value] "r"(value) : "memory");
    }

    inline __attribute__((always_inline)) void StoreU32(char *dst, uint32_t value) noexcept
    {
      __asm__ volatile("str %w[value], [%[dst]]" : : [dst] "r"(dst), [value] "r"(value) : "memory");
    }

    inline __attribute__((always_inline)) void StoreU16(char *dst, uint16_t value) noexcept
    {
      __asm__ volatile("strh %w[value], [%[dst]]" : : [dst] "r"(dst), [value] "r"(value) : "memory");
    }

    inline __attribute__((always_inline)) void StoreU8(char *dst, uint8_t value) noexcept
    {
      __asm__ volatile("strb %w[value], [%[dst]]" : : [dst] "r"(dst), [value] "r"(value) : "memory");
    }

    template <size_t Num>
    inline __attribute__((always_inline)) void StoreExactBytes(char *dst, uint64_t value) noexcept
    {
      static_assert(Num >= 1 && Num <= 8);

      if constexpr(Num >= 8)
      {
        StoreU64(dst, value);
      }
      else if constexpr(Num >= 4)
      {
        StoreU32(dst, static_cast<uint32_t>(value));

        if constexpr(Num > 4)
        {
          StoreExactBytes<Num - 4>(dst + 4, value >> 32U);
        }
      }
      else if constexpr(Num >= 2)
      {
        StoreU16(dst, static_cast<uint16_t>(value));

        if constexpr(Num > 2)
        {
          StoreExactBytes<Num - 2>(dst + 2, value >> 16U);
        }
      }
      else
      {
        StoreU8(dst, static_cast<uint8_t>(value));
      }
    }

#if defined(__SIZEOF_INT128__)
    __extension__ using uint128_t = unsigned __int128;
#else
#error "Bin2Chars requires compiler support for unsigned __int128"
#endif

    template <typename T>
      requires(std::is_integral_v<T> && std::is_unsigned_v<T>)
    inline uint32_t WriteCharsToPtrFowardReturnLength(char *buff, const auto &input) noexcept;

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint64_t>(char *buff, const uint64_t &input) noexcept
    {
      const constexpr uint64_t ASCII_ZERO = 0x30303030'30303030;

      const auto dig_1 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x760F253EDB4AB0D3ULL) >> 126U);
      const auto div_2_tmp = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x2725DD1D243ABA0FULL) >> 64U);
      const uint64_t div_2 = (((input - div_2_tmp) >> 1) + div_2_tmp) >> 59;
      const auto div_3_tmp = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x70EF54646D496893ULL) >> 64U);
      const uint64_t div_3 = (((input - div_3_tmp) >> 1) + div_3_tmp) >> 56;
      const auto div_4 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x39A5652FB1137857ULL) >> 115U);
      const auto div_5_tmp = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x203AF9EE756159B3ULL) >> 64U);
      const uint64_t div_5 = (((input - div_5_tmp) >> 1) + div_5_tmp) >> 49;
      const auto div_6 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0xB424DC35095CD81ULL) >> 106U);
      const auto div_7 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x384B84D092ED0385ULL) >> 105U);
      const auto div_8 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x232F33025BD42233ULL) >> 101U);
      const auto div_9 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0xAFEBFF0BCB24AAFFULL) >> 100U);
      const auto div_10 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0xDBE6FECEBDEDD5BFULL) >> 97U);
      const auto div_11_tmp = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x12E0BE826D694B2FULL) >> 64U);
      const uint64_t div_11 = (((input - div_11_tmp) >> 1) + div_11_tmp) >> 29;
      const auto div_12 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0xABCC77118461CEFDULL) >> 90U);
      const auto div_13 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0xD6BF94D5E57A42BDULL) >> 87U);
      const auto div_14 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x431BDE82D7B634DBULL) >> 82U);
      const auto div_15_tmp = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x4F8B588E368F0847ULL) >> 64U);
      const uint64_t div_15 = (((input - div_15_tmp) >> 1) + div_15_tmp) >> 16;
      const auto div_16 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x346DC5D63886594BULL) >> 75);
      const auto div_17_tmp = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x624DD2F1A9FBE77ULL) >> 64U);
      const uint64_t div_17 = (((input - div_17_tmp) >> 1) + div_17_tmp) >> 9;
      const auto div_18_tmp = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x47AE147AE147AE15ULL) >> 64U);
      const uint64_t div_18 = (((input - div_18_tmp) >> 1) + div_18_tmp) >> 6;
      const auto div_19 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0xCCCCCCCCCCCCCCCDULL) >> 67);

      const unsigned len = calculate_len(input);

      const unsigned lead_z_top = 20U - len;
      const unsigned lead_z_mid = (len >= 12U && len >= 4U) ? 0U : 12U - len;
      const unsigned lead_z_bot = (len >= 4U) ? 0U : 4U - len;
      const unsigned mid_offset = (len < 12U) ? 0U : 8U - lead_z_top;
      const unsigned bot_offset = (len < 4U) ? 0U : 16U - lead_z_top;

      const uint64_t dig_2 = div_2 - ((dig_1 << 1U) + (dig_1 << 3U));
      const uint64_t dig_3 = div_3 - ((div_2 << 1U) + (div_2 << 3U));
      const uint64_t dig_4 = div_4 - ((div_3 << 1U) + (div_3 << 3U));
      const uint64_t dig_5 = div_5 - ((div_4 << 1U) + (div_4 << 3U));
      const uint64_t dig_6 = div_6 - ((div_5 << 1U) + (div_5 << 3U));
      const uint64_t dig_7 = div_7 - ((div_6 << 1U) + (div_6 << 3U));
      const uint64_t dig_8 = div_8 - ((div_7 << 1U) + (div_7 << 3U));
      const uint64_t dig_9 = div_9 - ((div_8 << 1U) + (div_8 << 3U));
      const uint64_t dig_10 = div_10 - ((div_9 << 1U) + (div_9 << 3U));
      const uint64_t dig_11 = div_11 - ((div_10 << 1U) + (div_10 << 3U));
      const uint64_t dig_12 = div_12 - ((div_11 << 1U) + (div_11 << 3U));
      const uint64_t dig_13 = div_13 - ((div_12 << 1U) + (div_12 << 3U));
      const uint64_t dig_14 = div_14 - ((div_13 << 1U) + (div_13 << 3U));
      const uint64_t dig_15 = div_15 - ((div_14 << 1U) + (div_14 << 3U));
      const uint64_t dig_16 = div_16 - ((div_15 << 1U) + (div_15 << 3U));
      const uint64_t dig_17 = div_17 - ((div_16 << 1U) + (div_16 << 3U));
      const uint64_t dig_18 = div_18 - ((div_17 << 1U) + (div_17 << 3U));
      const uint64_t dig_19 = div_19 - ((div_18 << 1U) + (div_18 << 3U));
      const uint64_t dig_20 = input - ((div_19 << 1U) + (div_19 << 3U));

      const uint64_t top_digits = dig_1 | dig_2 << 8U | dig_3 << 16U | dig_4 << 24U | dig_5 << 32U | dig_6 << 40U | dig_7 << 48U | dig_8 << 56U;
      const uint64_t mid_digits = dig_9 | dig_10 << 8U | dig_11 << 16U | dig_12 << 24U | dig_13 << 32U | dig_14 << 40U | dig_15 << 48U | dig_16 << 56U;
      const auto bot_digits = static_cast<unsigned>(dig_17 | dig_18 << 8U | dig_19 << 16U | dig_20 << 24U);

      const uint64_t top_chars = top_digits + ASCII_ZERO;
      const uint64_t mid_chars = mid_digits + ASCII_ZERO;
      const auto bot_chars = static_cast<unsigned>(bot_digits + ASCII_ZERO);

      const uint64_t output_top = (lead_z_top >= 8) ? 0ULL : top_chars >> (lead_z_top << 3U);
      const uint64_t output_mid = (lead_z_mid >= 8) ? 0ULL : mid_chars >> (lead_z_mid << 3U);
      const unsigned output_bot = bot_chars >> (lead_z_bot << 3U);

      std::memcpy(buff, &output_top, sizeof(output_top));
      std::memcpy(buff + mid_offset, &output_mid, sizeof(output_mid));
      std::memcpy(buff + bot_offset, &output_bot, sizeof(output_bot));

      return len;
    }

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint32_t>(char *buff, const uint32_t &input) noexcept
    {
      const constexpr uint64_t ASCII_ZERO = 0x30303030'30303030;

      const auto tmp_div_1 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x12E0BE83ULL) >> 32U);
      const uint32_t dig_1 = (((input - tmp_div_1) >> 1) + tmp_div_1) >> 29U;
      const auto div_2 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x55E63B89U) >> 57);
      const auto div_3 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x6B5FCA6BU) >> 54);
      const auto div_4 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x431BDE83U) >> 50);
      const auto tmp_div_5 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x4F8B588FULL) >> 32U);
      const uint32_t div_5 = (((input - tmp_div_5) >> 1) + tmp_div_5) >> 16U;
      const auto div_6 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0xD1B71759ULL) >> 45U);
      const auto div_7 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x10624DD3ULL) >> 38U);
      const auto div_8 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x51EB851FULL) >> 37U);
      const auto div_9 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0xCCCCCCCDULL) >> 35U);

      const unsigned len = calculate_len(input);

      const unsigned lead_z_top = 10U - len;
      const unsigned lead_z_bot = (len >= 2U) ? 0U : 2U - len;
      const unsigned bot_offset = (len < 2U) ? 0U : 8U - lead_z_top;

      const uint64_t dig_2 = div_2 - ((dig_1 << 1) + (dig_1 << 3));
      const uint64_t dig_3 = div_3 - ((div_2 << 1) + (div_2 << 3));
      const uint64_t dig_4 = div_4 - ((div_3 << 1) + (div_3 << 3));
      const uint64_t dig_5 = div_5 - ((div_4 << 1) + (div_4 << 3));
      const uint64_t dig_6 = div_6 - ((div_5 << 1) + (div_5 << 3));
      const uint64_t dig_7 = div_7 - ((div_6 << 1) + (div_6 << 3));
      const uint64_t dig_8 = div_8 - ((div_7 << 1) + (div_7 << 3));
      const uint64_t dig_9 = div_9 - ((div_8 << 1) + (div_8 << 3));
      const uint64_t dig_10 = input - ((div_9 << 1) + (div_9 << 3));

      const uint64_t top_digits = dig_1 | dig_2 << 8U | dig_3 << 16U | dig_4 << 24U | dig_5 << 32U | dig_6 << 40U | dig_7 << 48U | dig_8 << 56U;
      const auto bot_digits = static_cast<unsigned>(dig_9 | dig_10 << 8U);

      const uint64_t top_chars = top_digits + ASCII_ZERO;
      const auto bot_chars = static_cast<unsigned>(bot_digits + ASCII_ZERO);

      const uint64_t output_top = (lead_z_top >= 8) ? 0ULL : top_chars >> (lead_z_top << 3U);
      const unsigned output_bot = bot_chars >> (lead_z_bot << 3U);

      std::memcpy(buff, &output_top, sizeof(output_top));
      std::memcpy(buff + bot_offset, &output_bot, sizeof(output_bot));

      return len;
    }

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint16_t>(char *buff, const uint16_t &input) noexcept
    {
      const uint64_t u8_acii_zero = 0x3030'3030'3030'3030ULL;

      const uint64_t dig_1 = static_cast<uint64_t>(input) * 0xD1B71759U >> 45U;
      const auto prod_2 = static_cast<uint32_t>(static_cast<uint64_t>(input) * 0x10624DD3U >> 38U);
      const auto prod_3 = static_cast<uint32_t>(static_cast<uint64_t>(input) * 0x51EB851FU >> 37U);
      const auto prod_4 = static_cast<uint32_t>(static_cast<uint64_t>(input) * 0xCCCCCCCDU >> 35U);

      const unsigned len = calculate_len(input);
      const unsigned lead_z = (5U - len) << 3U;

      const uint64_t dig_2 = prod_2 - ((dig_1 << 3U) + (dig_1 << 1U));
      const uint64_t dig_3 = prod_3 - ((prod_2 << 3U) + (prod_2 << 1U));
      const uint64_t dig_4 = prod_4 - ((prod_3 << 3U) + (prod_3 << 1U));
      const uint64_t dig_5 = input - ((prod_4 << 3U) + (prod_4 << 1U));

      const uint64_t u8_res = dig_1 | dig_2 << 8U | dig_3 << 16U | dig_4 << 24U | dig_5 << 32U;

      const uint64_t u8_res_shf = u8_res >> lead_z;
      const uint64_t u8_chars = u8_res_shf + u8_acii_zero;

      std::memcpy(buff, &u8_chars, sizeof(u8_chars));

      return len;
    }

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint8_t>(char *buff, const uint8_t &input) noexcept
    {
      const unsigned u8_acii_zero = 0x3030'3030U;

      const unsigned dig_1 = static_cast<unsigned>(input) * 0x0290U >> 16U;
      const unsigned prod_2 = static_cast<unsigned>(input) * 0x199A >> 16U;

      const unsigned len = (input < 10) ? 1U : (input < 100) ? 2U : 3U;
      const unsigned lead_z = (3U - len) << 3U;

      const unsigned dig_2 = prod_2 - ((dig_1 << 3U) + (dig_1 << 1U));
      const unsigned dig_3 = input - ((prod_2 << 3U) + (prod_2 << 1U));

      const unsigned u8_packed = dig_1 | dig_2 << 8U | dig_3 << 16U;

      const unsigned u8_res_shf = u8_packed >> lead_z;
      const unsigned u8_chars = u8_res_shf + u8_acii_zero;

      std::memcpy(buff, &u8_chars, sizeof(u8_chars));

      return len;
    }

    template <size_t Num>
    inline uint32_t WriteExactlyNumCharsToPtrFowardReturnLength(char *buff, const uint32_t &input) noexcept
    {
      static_assert(Num >= 1 && Num <= 10, "uint32_t requires 1-10 digits");
      constexpr unsigned MIN_LEN = Num;

      constexpr uint64_t ASCII_ZERO = 0x30303030'30303030;

      const auto tmp_div_1 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x12E0BE83ULL) >> 32U);
      const uint32_t dig_1 = (((input - tmp_div_1) >> 1) + tmp_div_1) >> 29U;
      const auto div_2 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x55E63B89U) >> 57);
      const auto div_3 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x6B5FCA6BU) >> 54);
      const auto div_4 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x431BDE83U) >> 50);
      const auto tmp_div_5 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x4F8B588FULL) >> 32U);
      const uint32_t div_5 = (((input - tmp_div_5) >> 1) + tmp_div_5) >> 16U;
      const auto div_6 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0xD1B71759ULL) >> 45U);
      const auto div_7 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x10624DD3ULL) >> 38U);
      const auto div_8 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x51EB851FULL) >> 37U);
      const auto div_9 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0xCCCCCCCDULL) >> 35U);

      const uint64_t dig_2 = div_2 - ((dig_1 << 1) + (dig_1 << 3));
      const uint64_t dig_3 = div_3 - ((div_2 << 1) + (div_2 << 3));
      const uint64_t dig_4 = div_4 - ((div_3 << 1) + (div_3 << 3));
      const uint64_t dig_5 = div_5 - ((div_4 << 1) + (div_4 << 3));
      const uint64_t dig_6 = div_6 - ((div_5 << 1) + (div_5 << 3));
      const uint64_t dig_7 = div_7 - ((div_6 << 1) + (div_6 << 3));
      const uint64_t dig_8 = div_8 - ((div_7 << 1) + (div_7 << 3));
      const uint64_t dig_9 = div_9 - ((div_8 << 1) + (div_8 << 3));
      const uint64_t dig_10 = input - ((div_9 << 1) + (div_9 << 3));

      const uint64_t top_digits = dig_1 | dig_2 << 8U | dig_3 << 16U | dig_4 << 24U | dig_5 << 32U | dig_6 << 40U | dig_7 << 48U | dig_8 << 56U;
      const auto bot_digits = static_cast<unsigned>(dig_9 | dig_10 << 8U);

      const uint64_t top_chars = top_digits + ASCII_ZERO;
      const auto bot_chars = static_cast<unsigned>(bot_digits + ASCII_ZERO);

      if constexpr(Num > 2)
      {
        constexpr unsigned LEAD_Z_TOP = 10U - Num;

        const uint64_t output_top = top_chars >> (LEAD_Z_TOP << 3U);

        StoreExactBytes<Num - 2>(buff, output_top);
        StoreExactBytes<2>(buff + Num - 2, bot_chars);
      }
      else if constexpr(Num == 2)
      {
        StoreExactBytes<2>(buff, bot_chars);
      }
      else
      {
        StoreExactBytes<1>(buff, bot_chars >> 8U);
      }

      return MIN_LEN;
    }

    template <size_t Num>
    inline uint32_t WriteAtLeastNumCharsToPtrFowardReturnLength(char *buff, const uint16_t &input) noexcept
    {
      static_assert(Num >= 1 && Num <= 5, "uint16_t requires 1-5 digits");
      constexpr unsigned MIN_LEN = Num;
      constexpr unsigned MIN_LEAD_Z = (5 - Num) << 3U;

      const uint64_t u8_acii_zero = 0x3030'3030'3030'3030ULL;

      const uint64_t dig_1 = static_cast<uint64_t>(input) * 0xD1B71759U >> 45U;
      const auto prod_2 = static_cast<uint32_t>(static_cast<uint64_t>(input) * 0x10624DD3U >> 38U);
      const auto prod_3 = static_cast<uint32_t>(static_cast<uint64_t>(input) * 0x51EB851FU >> 37U);
      const auto prod_4 = static_cast<uint32_t>(static_cast<uint64_t>(input) * 0xCCCCCCCDU >> 35U);

      const unsigned len = calculate_len(input);
      const unsigned lead_z = std::min((5U - len) << 3U, MIN_LEAD_Z);

      const uint64_t dig_2 = prod_2 - ((dig_1 << 3U) + (dig_1 << 1U));
      const uint64_t dig_3 = prod_3 - ((prod_2 << 3U) + (prod_2 << 1U));
      const uint64_t dig_4 = prod_4 - ((prod_3 << 3U) + (prod_3 << 1U));
      const uint64_t dig_5 = input - ((prod_4 << 3U) + (prod_4 << 1U));

      const uint64_t u8_res = dig_1 | dig_2 << 8U | dig_3 << 16U | dig_4 << 24U | dig_5 << 32U;

      const uint64_t u8_res_shf = u8_res >> lead_z;
      const uint64_t u8_chars = u8_res_shf + u8_acii_zero;

      std::memcpy(buff, &u8_chars, sizeof(u8_chars));

      return std::max(MIN_LEN, len);
    }

  } // namespace ARM64
#endif

#if defined(_MSC_VER) || defined(__x86_64__) || defined(__i386__)

  namespace x86_64
  {
#if (defined(__AVX512BW__) && defined(__AVX512VL__)) || defined(__AVX2__)

    template <size_t offset, size_t remaining>
    inline void StoreExactBytesImpl(char *dst, __m128i value) noexcept
    {
      static_assert(offset <= 16);
      static_assert(remaining <= 16 - offset);

      if constexpr(remaining >= 8)
      {
        _mm_storeu_si64(dst + offset, _mm_srli_si128(value, offset));
        StoreExactBytesImpl<offset + 8, remaining - 8>(dst, value);
      }
      else if constexpr(remaining >= 4)
      {
        _mm_storeu_si32(dst + offset, _mm_srli_si128(value, offset));
        StoreExactBytesImpl<offset + 4, remaining - 4>(dst, value);
      }
      else if constexpr(remaining >= 2)
      {
        _mm_storeu_si16(dst + offset, _mm_srli_si128(value, offset));
        StoreExactBytesImpl<offset + 2, remaining - 2>(dst, value);
      }
      else if constexpr(remaining == 1)
      {
        const __m128i shifted = _mm_srli_si128(value, offset);
        dst[offset] = static_cast<char>(static_cast<unsigned char>(_mm_cvtsi128_si32(shifted)));
      }
    }

    template <size_t Num>
    inline void StoreExactBytes(char *dst, __m128i value) noexcept
    {
      static_assert(Num >= 1 && Num <= 10, "uint32_t requires 1-10 digits");

      StoreExactBytesImpl<0, Num>(dst, value);
    }

#endif

    template <typename T>
      requires(std::is_integral_v<T> && std::is_unsigned_v<T>)
    inline uint32_t WriteCharsToPtrFowardReturnLength(char *buff, const T &input) noexcept;

#if defined(__AVX512BW__) && defined(__AVX512VL__)

    using uint128_t = __uint128_t;

    BIN2CHARS_ALWAYS_INLINE __m512i umul_hi_32x16(const __m512i a, const __m512i b) noexcept
    {
      const __m512i even_prod = _mm512_mul_epu32(a, b);
      const __m512i odd_prod = _mm512_mul_epu32(_mm512_srli_epi64(a, 32U), _mm512_srli_epi64(b, 32U));
      return _mm512_mask_blend_epi32(0xAAAAU, _mm512_srli_epi64(even_prod, 32U), odd_prod);
    }

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint64_t>(char *buff, const uint64_t &input) noexcept
    {
      const __m128i M_MAGICS_u16 = _mm_set1_epi64x(0x0000'199A'A3D8'8313);
      const __m128i M_SHIFTS_u16 = _mm_set1_epi64x(0x0000'0000'0006'0009);

      const __m128i INDICES = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);

      const auto res_1 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x39A5652FB1137857ULL) >> 115U);
      const auto prod_2 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x232F33025BD42233ULL) >> 101U);
      const auto prod_3 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0xABCC77118461CEFDULL) >> 90U);
      const auto prod_4 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x346DC5D63886594BULL) >> 75U);

      const uint64_t res_2 = prod_2 - (res_1 * 10'000);
      const uint64_t res_3 = prod_3 - (prod_2 * 10'000);
      const uint64_t res_4 = prod_4 - (prod_3 * 10'000);
      const uint64_t res_5 = input - (prod_4 * 10'000);

      const __m128i u64_res_1 = _mm_set1_epi16(static_cast<int16_t>(res_1));
      const __m128i u64_res_2 = _mm_set1_epi16(static_cast<int16_t>(res_2));
      const __m128i u64_res_3 = _mm_set1_epi16(static_cast<int16_t>(res_3));
      const __m128i u64_res_4 = _mm_set1_epi16(static_cast<int16_t>(res_4));
      const __m128i u64_res_5 = _mm_set1_epi16(static_cast<int16_t>(res_5));

      const unsigned len = calculate_len(input);

      const unsigned lead_z_top = 20U - len;
      const unsigned lead_z_bot = (len >= 4U) ? 0U : 4U - len;
      const unsigned bot_offset = (len < 4U) ? 0U : 16U - lead_z_top;

      const __m128i u16_orig_12 = _mm_blend_epi32(u64_res_1, u64_res_2, 0b1100);
      const __m128i u16_orig_34 = _mm_blend_epi32(u64_res_3, u64_res_4, 0b1100);

      const __m128i u16_prod_12 = _mm_mulhi_epu16(u16_orig_12, M_MAGICS_u16);
      const __m128i u16_prod_34 = _mm_mulhi_epu16(u16_orig_34, M_MAGICS_u16);
      const __m128i u16_prod_5 = _mm_mulhi_epu16(u64_res_5, M_MAGICS_u16);

      const __m128i u16_shifted_12 = _mm_srlv_epi16(u16_prod_12, M_SHIFTS_u16);
      const __m128i u16_shifted_34 = _mm_srlv_epi16(u16_prod_34, M_SHIFTS_u16);
      const __m128i u16_shifted_5 = _mm_srlv_epi16(u16_prod_5, M_SHIFTS_u16);

      const __m128i u16_shifted_12_x8 = _mm_slli_epi16(u16_shifted_12, 3);
      const __m128i u16_shifted_34_x8 = _mm_slli_epi16(u16_shifted_34, 3);
      const __m128i u16_shifted_5_x8 = _mm_slli_epi16(u16_shifted_5, 3);
      const __m128i u16_shifted_12_x2 = _mm_slli_epi16(u16_shifted_12, 1);
      const __m128i u16_shifted_34_x2 = _mm_slli_epi16(u16_shifted_34, 1);
      const __m128i u16_shifted_5_x2 = _mm_slli_epi16(u16_shifted_5, 1);

      const __m128i u16_shf_x10_12 = _mm_add_epi16(u16_shifted_12_x8, u16_shifted_12_x2);
      const __m128i u16_shf_x10_34 = _mm_add_epi16(u16_shifted_34_x8, u16_shifted_34_x2);
      const __m128i u16_shf_x10_5 = _mm_add_epi16(u16_shifted_5_x8, u16_shifted_5_x2);

      const __m128i ZERO_CHAR = _mm_set1_epi8('0');
      const __m128i LEAZ_Z_TOP_MID_LANES = _mm_set1_epi8(static_cast<int8_t>(lead_z_top));
      const __m128i LEAZ_Z_BOT_LANES = _mm_set1_epi8(static_cast<int8_t>(lead_z_bot));

      const __m128i u16_slided_12 = _mm_slli_si128(u16_shf_x10_12, 2);
      const __m128i u16_slided_34 = _mm_slli_si128(u16_shf_x10_34, 2);
      const __m128i u16_slided_5 = _mm_slli_si128(u16_shf_x10_5, 2);
      const __m128i u16_to_sub_12 = _mm_blend_epi16(u16_shifted_12, u16_orig_12, 0b1000'1000);
      const __m128i u16_to_sub_34 = _mm_blend_epi16(u16_shifted_34, u16_orig_34, 0b1000'1000);
      const __m128i u16_to_sub_5 = _mm_blend_epi16(u16_shifted_5, u64_res_5, 0b1000'1000);

      const __m128i u16_res_12 = _mm_sub_epi16(u16_to_sub_12, u16_slided_12);
      const __m128i u16_res_34 = _mm_sub_epi16(u16_to_sub_34, u16_slided_34);
      const __m128i u16_res_5 = _mm_sub_epi16(u16_to_sub_5, u16_slided_5);

      const __m128i u8_res_packed_top = _mm_packus_epi16(u16_res_12, u16_res_34);
      const __m128i u8_res_packed_bot = _mm_packus_epi16(u16_res_5, u16_res_5);

      const __m128i final_indices_top_mid = _mm_add_epi8(INDICES, LEAZ_Z_TOP_MID_LANES);
      const __m128i final_indices_bot = _mm_add_epi8(INDICES, LEAZ_Z_BOT_LANES);

      const __m128i ascii_vec_top = _mm_add_epi8(u8_res_packed_top, ZERO_CHAR);
      const __m128i ascii_vec_bot = _mm_add_epi8(u8_res_packed_bot, ZERO_CHAR);

      const __m128i output_chars_top = _mm_shuffle_epi8(ascii_vec_top, final_indices_top_mid);
      const __m128i output_chars_bot = _mm_shuffle_epi8(ascii_vec_bot, final_indices_bot);

      _mm_storeu_si128(reinterpret_cast<__m128i_u *>(buff), output_chars_top);

      _mm_storeu_si32(reinterpret_cast<void *>(buff + bot_offset), output_chars_bot);

      return len;
    }

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint32_t>(char *buff, const uint32_t &input) noexcept
    {

      const __m512i val = _mm512_set1_epi32(static_cast<int32_t>(input));
      // clang-format off
      const __m512i M_MAGIC_10_0 = _mm512_setr_epi32(static_cast<int32_t>(0x12E0BE83),static_cast<int32_t>( 0x5798EE24),static_cast<int32_t>(0xAD7F29AC), static_cast<int32_t>(0x0C6F7A0C), static_cast<int32_t>(0x4F8B588F), static_cast<int32_t>(0xA36E2EB2), static_cast<int32_t>(0x0624DD30), static_cast<int32_t>(0x47AE147B), static_cast<int32_t>(0x9999999A), 0, 0, 0, 0, 0, 0, 0);
      // clang-format on
      const __m512i M_SHIFTS_10_0 = _mm512_setr_epi32(29, 26, 23, 19, 16, 13, 9, 6, 3, 0, 0, 0, 0, 0, 0, 0);
      const __m128i INDICES = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);

      const __m512i prod = umul_hi_32x16(val, M_MAGIC_10_0);

      const __m512i n_sub_t = _mm512_sub_epi32(val, prod);
      const __m512i n_sub_t_shf = _mm512_srli_epi32(n_sub_t, 1);
      const __m512i n_sub_t_shf_add_t = _mm512_add_epi32(n_sub_t_shf, prod);
      const __m512i shifted_32 = _mm512_srlv_epi32(n_sub_t_shf_add_t, M_SHIFTS_10_0);

      const __m512i res_vec = _mm512_mask_blend_epi32(0x0200, shifted_32, val);

      const unsigned len = calculate_len(input);
      const unsigned lead_z = 10U - len;

      const __m128i LEAD_Z_LANES = _mm_set1_epi8(static_cast<int8_t>(lead_z));
      const __m128i ASCII_ZERO = _mm_set1_epi8('0');

      const __m512i res_times_2 = _mm512_slli_epi32(res_vec, 1);
      const __m512i res_times_8 = _mm512_slli_epi32(res_vec, 3);

      const __m512i res_times_10 = _mm512_add_epi32(res_times_8, res_times_2);

      const __m512i permuted = _mm512_maskz_alignr_epi32(0xFFFE, res_times_10, res_times_10, 15);

      const __m512i full_res = _mm512_sub_epi32(res_vec, permuted);

      const __m128i u8_packed = _mm512_cvtepi32_epi8(full_res);

      const __m128i ascii_vec = _mm_add_epi8(u8_packed, ASCII_ZERO);
      const __m128i final_indices = _mm_add_epi8(INDICES, LEAD_Z_LANES);
      const __m128i output_chars = _mm_shuffle_epi8(ascii_vec, final_indices);

      _mm_storeu_si64(reinterpret_cast<void *>(buff), output_chars);

      const __m128i top_top = _mm_srli_si128(output_chars, 8);

      _mm_storeu_si16(reinterpret_cast<void *>(buff + 8), top_top);

      return len;
    }

    template <size_t Num>
    inline uint32_t WriteExactlyNumCharsToPtrFowardReturnLength(char *buff, const uint32_t &input) noexcept
    {
      static_assert(Num >= 1 && Num <= 10, "uint32_t requires 1-10 digits");
      constexpr unsigned MIN_LEN = Num;
      constexpr unsigned MIN_LEAD_Z = 10 - Num;

      const __m512i val = _mm512_set1_epi32(static_cast<int32_t>(input));
      // clang-format off
      const __m512i M_MAGIC_10_0 = _mm512_setr_epi32(static_cast<int32_t>(0x12E0BE83),static_cast<int32_t>( 0x5798EE24),static_cast<int32_t>(0xAD7F29AC), static_cast<int32_t>(0x0C6F7A0C), static_cast<int32_t>(0x4F8B588F), static_cast<int32_t>(0xA36E2EB2), static_cast<int32_t>(0x0624DD30), static_cast<int32_t>(0x47AE147B), static_cast<int32_t>(0x9999999A), 0, 0, 0, 0, 0, 0, 0);
      // clang-format on
      const __m512i M_SHIFTS_10_0 = _mm512_setr_epi32(29, 26, 23, 19, 16, 13, 9, 6, 3, 0, 0, 0, 0, 0, 0, 0);
      const __m128i INDICES = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);

      const __m512i prod = umul_hi_32x16(val, M_MAGIC_10_0);

      const __m512i n_sub_t = _mm512_sub_epi32(val, prod);
      const __m512i n_sub_t_shf = _mm512_srli_epi32(n_sub_t, 1);
      const __m512i n_sub_t_shf_add_t = _mm512_add_epi32(n_sub_t_shf, prod);
      const __m512i shifted_32 = _mm512_srlv_epi32(n_sub_t_shf_add_t, M_SHIFTS_10_0);

      const __m512i res_vec = _mm512_mask_blend_epi32(0x0200, shifted_32, val);

      const __m128i LEAD_Z_LANES = _mm_set1_epi8(static_cast<int8_t>(MIN_LEAD_Z));
      const __m128i ASCII_ZERO = _mm_set1_epi8('0');

      const __m512i res_times_2 = _mm512_slli_epi32(res_vec, 1);
      const __m512i res_times_8 = _mm512_slli_epi32(res_vec, 3);

      const __m512i res_times_10 = _mm512_add_epi32(res_times_8, res_times_2);

      const __m512i permuted = _mm512_maskz_alignr_epi32(0xFFFE, res_times_10, res_times_10, 15);

      const __m512i full_res = _mm512_sub_epi32(res_vec, permuted);

      const __m128i u8_packed = _mm512_cvtepi32_epi8(full_res);

      const __m128i ascii_vec = _mm_add_epi8(u8_packed, ASCII_ZERO);
      const __m128i final_indices = _mm_add_epi8(INDICES, LEAD_Z_LANES);
      const __m128i output_chars = _mm_shuffle_epi8(ascii_vec, final_indices);

      StoreExactBytes<Num>(buff, output_chars);

      return MIN_LEN;
    }

#elif defined(__AVX2__)

    using uint128_t = __uint128_t;

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint64_t>(char *buff, const uint64_t &input) noexcept
    {
      const __m128i M_MAGICS_u16 = _mm_set_epi32(0x0000, 0x199A, 0xA3D8, 0x8313);
      const __m128i M_SHIFTS_u16 = _mm_set_epi32(0x0000, 0x0000, 0x0006, 0x0009);

      const __m128i INDICES = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);

      const auto res_1 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x39A5652FB1137857ULL) >> 115U);
      const auto prod_2 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x232F33025BD42233ULL) >> 101U);
      const auto prod_3 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0xABCC77118461CEFDULL) >> 90U);
      const auto prod_4 = static_cast<uint64_t>((static_cast<uint128_t>(input) * 0x346DC5D63886594BULL) >> 75U);

      const uint64_t res_2 = prod_2 - (res_1 * 10'000);
      const uint64_t res_3 = prod_3 - (prod_2 * 10'000);
      const uint64_t res_4 = prod_4 - (prod_3 * 10'000);
      const uint64_t res_5 = input - (prod_4 * 10'000);

      const __m128i u64_res_1 = _mm_set1_epi32(static_cast<int32_t>(res_1));
      const __m128i u64_res_2 = _mm_set1_epi32(static_cast<int32_t>(res_2));
      const __m128i u64_res_3 = _mm_set1_epi32(static_cast<int32_t>(res_3));
      const __m128i u64_res_4 = _mm_set1_epi32(static_cast<int32_t>(res_4));
      const __m128i u64_res_5 = _mm_set1_epi32(static_cast<int32_t>(res_5));

      const unsigned len = calculate_len(input);

      const unsigned lead_z_top = 20U - len;
      const unsigned lead_z_bot = (lead_z_top < 16U) ? 0U : lead_z_top;
      const unsigned bot_offset = (len < 4U) ? 0U : 16U - lead_z_top;

      const __m128i u16_orig_12 = _mm_packus_epi32(u64_res_1, u64_res_2);
      const __m128i u16_orig_34 = _mm_packus_epi32(u64_res_3, u64_res_4);
      const __m128i u16_orig_5 = _mm_packus_epi32(u64_res_5, u64_res_5);

      const __m128i u16_prod_1 = _mm_mulhi_epu16(u64_res_1, M_MAGICS_u16);
      const __m128i u16_prod_2 = _mm_mulhi_epu16(u64_res_2, M_MAGICS_u16);
      const __m128i u16_prod_3 = _mm_mulhi_epu16(u64_res_3, M_MAGICS_u16);
      const __m128i u16_prod_4 = _mm_mulhi_epu16(u64_res_4, M_MAGICS_u16);
      const __m128i u16_prod_5 = _mm_mulhi_epu16(u64_res_5, M_MAGICS_u16);

      const __m128i u16_shifted_1 = _mm_srlv_epi32(u16_prod_1, M_SHIFTS_u16);
      const __m128i u16_shifted_2 = _mm_srlv_epi32(u16_prod_2, M_SHIFTS_u16);
      const __m128i u16_shifted_3 = _mm_srlv_epi32(u16_prod_3, M_SHIFTS_u16);
      const __m128i u16_shifted_4 = _mm_srlv_epi32(u16_prod_4, M_SHIFTS_u16);
      const __m128i u16_shif_5 = _mm_srlv_epi32(u16_prod_5, M_SHIFTS_u16);

      const __m128i u16_shifted_12 = _mm_packus_epi32(u16_shifted_1, u16_shifted_2);
      const __m128i u16_shifted_34 = _mm_packus_epi32(u16_shifted_3, u16_shifted_4);
      const __m128i u16_shifted_5 = _mm_packus_epi32(u16_shif_5, u16_shif_5);

      const __m128i u16_shifted_12_x8 = _mm_slli_epi16(u16_shifted_12, 3);
      const __m128i u16_shifted_34_x8 = _mm_slli_epi16(u16_shifted_34, 3);
      const __m128i u16_shifted_5_x8 = _mm_slli_epi16(u16_shifted_5, 3);
      const __m128i u16_shifted_12_x2 = _mm_slli_epi16(u16_shifted_12, 1);
      const __m128i u16_shifted_34_x2 = _mm_slli_epi16(u16_shifted_34, 1);
      const __m128i u16_shifted_5_x2 = _mm_slli_epi16(u16_shifted_5, 1);

      const __m128i u16_shf_x10_12 = _mm_add_epi16(u16_shifted_12_x8, u16_shifted_12_x2);
      const __m128i u16_shf_x10_34 = _mm_add_epi16(u16_shifted_34_x8, u16_shifted_34_x2);
      const __m128i u16_shf_x10_5 = _mm_add_epi16(u16_shifted_5_x8, u16_shifted_5_x2);

      const __m128i ZERO_CHAR = _mm_set1_epi8('0');
      const __m128i LEAZ_Z_TOP_MID_LANES = _mm_set1_epi8(static_cast<int8_t>(lead_z_top));
      const __m128i LEAZ_Z_BOT_LANES = _mm_set1_epi8(static_cast<int8_t>(lead_z_bot));

      const __m128i u16_slided_12 = _mm_slli_si128(u16_shf_x10_12, 2);
      const __m128i u16_slided_34 = _mm_slli_si128(u16_shf_x10_34, 2);
      const __m128i u16_slided_5 = _mm_slli_si128(u16_shf_x10_5, 2);
      const __m128i u16_to_sub_12 = _mm_blend_epi16(u16_shifted_12, u16_orig_12, 0b1000'1000);
      const __m128i u16_to_sub_34 = _mm_blend_epi16(u16_shifted_34, u16_orig_34, 0b1000'1000);
      const __m128i u16_to_sub_5 = _mm_blend_epi16(u16_shifted_5, u16_orig_5, 0b1000'1000);

      const __m128i u16_res_12 = _mm_sub_epi16(u16_to_sub_12, u16_slided_12);
      const __m128i u16_res_34 = _mm_sub_epi16(u16_to_sub_34, u16_slided_34);
      const __m128i u16_res_5 = _mm_sub_epi16(u16_to_sub_5, u16_slided_5);

      const __m128i u8_res_packed_top = _mm_packus_epi16(u16_res_12, u16_res_34);
      const __m128i u8_res_packed_bot = _mm_packus_epi16(u16_res_5, u16_res_5);

      const __m128i final_indices_top_mid = _mm_add_epi8(INDICES, LEAZ_Z_TOP_MID_LANES);
      const __m128i final_indices_bot = _mm_add_epi8(INDICES, LEAZ_Z_BOT_LANES);

      const __m128i ascii_vec_top = _mm_add_epi8(u8_res_packed_top, ZERO_CHAR);
      const __m128i ascii_vec_bot = _mm_add_epi8(u8_res_packed_bot, ZERO_CHAR);

      const __m128i output_chars_top = _mm_shuffle_epi8(ascii_vec_top, final_indices_top_mid);
      const __m128i output_chars_bot = _mm_shuffle_epi8(ascii_vec_bot, final_indices_bot);

      _mm_storeu_si128(reinterpret_cast<__m128i_u *>(buff), output_chars_top);

      _mm_storeu_si32(reinterpret_cast<void *>(buff + bot_offset), output_chars_bot);

      return len;
    }

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint32_t>(char *buff, const uint32_t &input) noexcept
    {
      constexpr uint32_t MAGIC_u32[] = { 0x55E63B89U, 0x431BDE83U, 0xD1B71759U, 0x51EB851FU };
      constexpr uint32_t SHIFTS_u32[] = { 57, 50, 45, 37 };
      constexpr uint8_t IND_u16[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

      const __m256i VAL = _mm256_set1_epi32(static_cast<int32_t>(input));

      const __m256i M_MAGIC_u64 = _mm256_cvtepi32_epi64(_mm_loadu_si128(reinterpret_cast<const __m128i_u *>(static_cast<const void *>(&MAGIC_u32[0]))));
      const __m256i M_SHIFTS_u64 = _mm256_cvtepi32_epi64(_mm_loadu_si128(reinterpret_cast<const __m128i_u *>(static_cast<const void *>(&SHIFTS_u32[0]))));

      const __m128i INDICES = _mm_loadu_si128(reinterpret_cast<const __m128i_u *>(static_cast<const void *>(&IND_u16[0])));

      const __m256i prod = _mm256_mul_epu32(VAL, M_MAGIC_u64);

      const unsigned len = calculate_len(input);
      const unsigned lead_z = 10U - len;

      const __m256i shifted = _mm256_srlv_epi64(prod, M_SHIFTS_u64);
      const __m128i shifted_64 = _mm256_castsi256_si128(_mm256_permute4x64_epi64(_mm256_shuffle_epi32(shifted, _MM_SHUFFLE(1, 3, 2, 0)), 0b11'01'10'00));

      const __m128i shifted_64_x_2 = _mm_slli_epi32(shifted_64, 1);
      const __m128i shifted_64_x_3 = _mm_add_epi32(shifted_64, shifted_64_x_2);
      const __m128i shifted_64_x_24 = _mm_slli_epi32(shifted_64_x_3, 3);
      const __m128i shifted_64_x_25 = _mm_add_epi32(shifted_64_x_24, shifted_64);
      const __m128i shifted_64_x_100 = _mm_slli_epi32(shifted_64_x_25, 2);

      const __m128i top_lanes = _mm_slli_si128(shifted_64_x_100, 4);
      const __m128i bot_lanes = _mm_shuffle_epi32(shifted_64_x_100, _MM_SHUFFLE(0, 1, 2, 3));

      const __m128i F_6554 = _mm_set1_epi16(6554);

      const __m128i res_u64_top = _mm_sub_epi64(shifted_64, top_lanes);
      const __m128i res_u64_bot = _mm_sub_epi64(_mm256_castsi256_si128(VAL), bot_lanes);

      const __m128i shifted_top_16 = _mm_slli_epi64(res_u64_top, 16);
      const __m128i shifted_bot_16 = _mm_slli_epi64(res_u64_bot, 16);

      const __m128i res_packed_top = _mm_or_si128(shifted_top_16, res_u64_top);
      const __m128i res_packed_bot = _mm_or_si128(shifted_bot_16, res_u64_bot);

      const __m128i res_prod_top = _mm_mulhi_epu16(res_packed_top, F_6554);
      const __m128i res_prod_bot = _mm_mulhi_epu16(res_packed_bot, F_6554);

      const __m128i res_shifted_top_x8 = _mm_slli_epi16(res_prod_top, 3);
      const __m128i res_shifted_bot_x8 = _mm_slli_epi16(res_prod_bot, 3);
      const __m128i res_shifted_top_x2 = _mm_slli_epi16(res_prod_top, 1);
      const __m128i res_shifted_bot_x2 = _mm_slli_epi16(res_prod_bot, 1);

      const __m128i res_shifted_top_x10 = _mm_add_epi16(res_shifted_top_x8, res_shifted_top_x2);
      const __m128i res_shifted_bot_x10 = _mm_add_epi16(res_shifted_bot_x8, res_shifted_bot_x2);

      const __m128i ZERO_NUMS = _mm_setzero_si128();
      const __m128i ZERO_CHAR = _mm_set1_epi8('0');
      const __m128i LEAD_Z_LANES = _mm_set1_epi8(static_cast<int8_t>(lead_z));

      const __m128i res_shf_blen_top = _mm_blend_epi16(res_shifted_top_x10, ZERO_NUMS, 0b0101'0101);
      const __m128i res_shf_blen_bot = _mm_blend_epi16(res_shifted_bot_x10, ZERO_NUMS, 0b0101'0101);
      const __m128i res_to_sub_top = _mm_blend_epi16(res_prod_top, res_packed_top, 0b1010'1010);
      const __m128i res_to_sub_bot = _mm_blend_epi16(res_prod_bot, res_packed_bot, 0b1010'1010);
      const __m128i res_com_top = _mm_sub_epi16(res_to_sub_top, res_shf_blen_top);
      const __m128i res_com_bot = _mm_sub_epi16(res_to_sub_bot, res_shf_blen_bot);

      const __m128i trunc_u8 = _mm_packus_epi16(res_com_top, res_com_bot);

      const __m128i ascii_vec = _mm_add_epi8(trunc_u8, ZERO_CHAR);
      const __m128i final_indices = _mm_add_epi8(INDICES, LEAD_Z_LANES);
      const __m128i output_chars = _mm_shuffle_epi8(ascii_vec, final_indices);

      _mm_storeu_si64(reinterpret_cast<void *>(buff), output_chars);

      const __m128i top_top = _mm_srli_si128(output_chars, 8);

      _mm_storeu_si16(reinterpret_cast<void *>(buff + 8), top_top);

      return len;
    }

    template <size_t Num>
    inline uint32_t WriteExactlyNumCharsToPtrFowardReturnLength(char *buff, const uint32_t &input) noexcept
    {
      static_assert(Num >= 1 && Num <= 10, "uint32_t requires 1-10 digits");
      constexpr unsigned MIN_LEN = Num;
      constexpr unsigned MIN_LEAD_Z = 10 - Num;

      const __m256i VAL = _mm256_set1_epi32(static_cast<int32_t>(input));

      const __m256i M_MAGIC_u64 = { 0x55E63B89ULL, 0x431BDE83ULL, 0xD1B71759ULL, 0x51EB851FULL };
      const __m256i M_SHIFTS_u64 = { 57, 50, 45, 37 };

      const __m256i PERMUTE_SHF_64 = _mm256_setr_epi32(0, 2, 4, 6, 1, 3, 5, 7);
      const __m128i INDICES = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);

      const __m256i prod = _mm256_mul_epu32(VAL, M_MAGIC_u64);

      const __m256i shifted = _mm256_srlv_epi64(prod, M_SHIFTS_u64);
      const __m128i shifted_64 = _mm256_castsi256_si128(_mm256_permutevar8x32_epi32(shifted, PERMUTE_SHF_64));

      const __m128i shifted_64_x_64 = _mm_slli_epi64(shifted_64, 6);
      const __m128i shifted_64_x_32 = _mm_slli_epi64(shifted_64, 5);

      const __m128i shifted_64_x_4 = _mm_slli_epi64(shifted_64, 2);
      const __m128i shifted_64_x_96 = _mm_add_epi64(shifted_64_x_64, shifted_64_x_32);

      const __m128i shifted_64_x_100 = _mm_add_epi64(shifted_64_x_96, shifted_64_x_4);

      const __m128i top_lanes = _mm_slli_si128(shifted_64_x_100, 4);
      const __m128i bot_lanes = _mm_shuffle_epi32(shifted_64_x_100, _MM_SHUFFLE(0, 1, 2, 3));

      const __m128i F_6554 = _mm_set1_epi16(6554);

      const __m128i res_u64_top = _mm_sub_epi64(shifted_64, top_lanes);
      const __m128i res_u64_bot = _mm_sub_epi64(_mm256_castsi256_si128(VAL), bot_lanes);

      const __m128i shifted_top_16 = _mm_slli_epi64(res_u64_top, 16);
      const __m128i shifted_bot_16 = _mm_slli_epi64(res_u64_bot, 16);

      const __m128i res_packed_top = _mm_or_si128(shifted_top_16, res_u64_top);
      const __m128i res_packed_bot = _mm_or_si128(shifted_bot_16, res_u64_bot);

      const __m128i res_prod_top = _mm_mulhi_epu16(res_packed_top, F_6554);
      const __m128i res_prod_bot = _mm_mulhi_epu16(res_packed_bot, F_6554);

      const __m128i res_shifted_top_x8 = _mm_slli_epi16(res_prod_top, 3);
      const __m128i res_shifted_bot_x8 = _mm_slli_epi16(res_prod_bot, 3);
      const __m128i res_shifted_top_x2 = _mm_slli_epi16(res_prod_top, 1);
      const __m128i res_shifted_bot_x2 = _mm_slli_epi16(res_prod_bot, 1);

      const __m128i res_shifted_top_x10 = _mm_add_epi16(res_shifted_top_x8, res_shifted_top_x2);
      const __m128i res_shifted_bot_x10 = _mm_add_epi16(res_shifted_bot_x8, res_shifted_bot_x2);

      const __m128i ZERO_NUMS = _mm_setzero_si128();
      const __m128i ZERO_CHAR = _mm_set1_epi8('0');
      const __m128i LEAD_Z_LANES = _mm_set1_epi8(static_cast<int8_t>(MIN_LEAD_Z));

      const __m128i res_shf_blen_top = _mm_blend_epi16(res_shifted_top_x10, ZERO_NUMS, 0b0101'0101);
      const __m128i res_shf_blen_bot = _mm_blend_epi16(res_shifted_bot_x10, ZERO_NUMS, 0b0101'0101);
      const __m128i res_to_sub_top = _mm_blend_epi16(res_prod_top, res_packed_top, 0b1010'1010);
      const __m128i res_to_sub_bot = _mm_blend_epi16(res_prod_bot, res_packed_bot, 0b1010'1010);
      const __m128i res_com_top = _mm_sub_epi16(res_to_sub_top, res_shf_blen_top);
      const __m128i res_com_bot = _mm_sub_epi16(res_to_sub_bot, res_shf_blen_bot);

      const __m128i trunc_u8 = _mm_packus_epi16(res_com_top, res_com_bot);

      const __m128i ascii_vec = _mm_add_epi8(trunc_u8, ZERO_CHAR);
      const __m128i final_indices = _mm_add_epi8(INDICES, LEAD_Z_LANES);
      const __m128i output_chars = _mm_shuffle_epi8(ascii_vec, final_indices);

      StoreExactBytes<Num>(buff, output_chars);

      return MIN_LEN;
    }

#else
    constexpr char digits[201] = "0001020304050607080910111213141516171819"
                                 "2021222324252627282930313233343536373839"
                                 "4041424344454647484950515253545556575859"
                                 "6061626364656667686970717273747576777879"
                                 "8081828384858687888990919293949596979899";
    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint64_t>(char *buff, const uint64_t &input) noexcept
    {
      const unsigned len = calculate_len(input);
      unsigned pos = len - 1;
      auto val = input;
      while(val >= 100)
      {
        const auto num = (val % 100) * 2;
        val /= 100;
        buff[pos] = digits[num + 1];
        buff[pos - 1] = digits[num];
        pos -= 2;
      }

      if(val >= 10)
      {
        const auto num = val * 2;
        buff[1] = digits[num + 1];
        buff[0] = digits[num];
      }
      else
      {
        buff[0] = static_cast<char>('0' + val);
      }

      return len;
    }

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint32_t>(char *buff, const uint32_t &input) noexcept
    {
      const unsigned len = calculate_len(input);
      unsigned pos = len - 1;
      auto val = input;
      while(val >= 100)
      {
        const auto num = (val % 100) * 2;
        val /= 100;
        buff[pos] = digits[num + 1];
        buff[pos - 1] = digits[num];
        pos -= 2;
      }

      if(val >= 10)
      {
        const auto num = val * 2;
        buff[1] = digits[num + 1];
        buff[0] = digits[num];
      }
      else
      {
        buff[0] = static_cast<char>('0' + val);
      }

      return len;
    }

    template <size_t Num>
    inline uint32_t WriteExactlyNumCharsToPtrFowardReturnLength(char *buff, const uint32_t &input) noexcept
    {
      static_assert(Num >= 1 && Num <= 10, "uint32_t requires 1-10 digits");
      constexpr unsigned MIN_LEN = Num;

      std::memset(buff, '0', MIN_LEN);
      unsigned pos = MIN_LEN - 1;
      auto val = input;
      while(val >= 100 && pos > 1)
      {
        const auto num = (val % 100) * 2;
        val /= 100;
        buff[pos] = digits[num + 1];
        buff[pos - 1] = digits[num];
        pos -= 2;
      }

      if(val >= 10)
      {
        const auto num = (val % 100) * 2;
        buff[pos] = digits[num + 1];
        if(pos >= 1)
        {
          buff[pos - 1] = digits[num];
        }
      }
      else
      {
        buff[pos] = static_cast<char>('0' + val);
      }

      return MIN_LEN;
    }

#endif

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint16_t>(char *buff, const uint16_t &input) noexcept
    {
      const uint64_t u8_acii_zero = 0x3030'3030'3030'3030ULL;

      const uint64_t dig_1 = (static_cast<uint64_t>(input) * 0xD1B71759U) >> 45U;
      const auto prod_2 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x10624DD3U) >> 38U);
      const auto prod_3 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x51EB851FU) >> 37U);
      const auto prod_4 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0xCCCCCCCDU) >> 35U);

      const unsigned len = calculate_len(input);
      const unsigned lead_z = (5U - len) << 3U;

      const uint64_t dig_2 = prod_2 - ((dig_1 << 3U) + (dig_1 << 1U));
      const uint64_t dig_3 = prod_3 - ((prod_2 << 3U) + (prod_2 << 1U));
      const uint64_t dig_4 = prod_4 - ((prod_3 << 3U) + (prod_3 << 1U));
      const uint64_t dig_5 = input - ((prod_4 << 3U) + (prod_4 << 1U));

      const uint64_t u8_res = dig_1 | dig_2 << 8U | dig_3 << 16U | dig_4 << 24U | dig_5 << 32U;

      const uint64_t u8_res_shf = u8_res >> lead_z;
      const uint64_t u8_chars = u8_res_shf + u8_acii_zero;

      // Final Store (8 bytes)
      std::memcpy(buff, &u8_chars, sizeof(u8_chars));

      return len;
    }

    template <>
    inline uint32_t WriteCharsToPtrFowardReturnLength<uint8_t>(char *buff, const uint8_t &input) noexcept
    {
      const unsigned u8_acii_zero = 0x3030'3030U;

      const unsigned dig_1 = static_cast<unsigned>(input) * 0x0290U >> 16U;
      const unsigned prod_2 = static_cast<unsigned>(input) * 0x199A >> 16U;

      const unsigned len = (input < 10) ? 1U : (input < 100) ? 2U : 3U;
      const unsigned lead_z = (3U - len) << 3U;

      const unsigned dig_2 = prod_2 - ((dig_1 << 3U) + (dig_1 << 1U));
      const unsigned dig_3 = input - ((prod_2 << 3U) + (prod_2 << 1U));

      const unsigned u8_packed = dig_1 | dig_2 << 8U | dig_3 << 16U;

      const unsigned u8_res_shf = u8_packed >> lead_z;
      const unsigned u8_chars = u8_res_shf + u8_acii_zero;

      std::memcpy(buff, &u8_chars, sizeof(u8_chars));

      return len;
    }

    template <size_t Num>
    inline uint32_t WriteAtLeastNumCharsToPtrFowardReturnLength(char *buff, const uint16_t &input) noexcept
    {
      static_assert(Num >= 1 && Num <= 5, "uint16_t requires 1-5 digits");
      constexpr unsigned MIN_LEN = Num;
      constexpr unsigned MIN_LEAD_Z = (5 - Num) << 3U;

      const uint64_t u8_acii_zero = 0x3030'3030'3030'3030ULL;

      const uint64_t dig_1 = (static_cast<uint64_t>(input) * 0xD1B71759U) >> 45U;
      const auto prod_2 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x10624DD3U) >> 38U);
      const auto prod_3 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0x51EB851FU) >> 37U);
      const auto prod_4 = static_cast<uint32_t>((static_cast<uint64_t>(input) * 0xCCCCCCCDU) >> 35U);

      const unsigned len = calculate_len(input);
      const unsigned lead_z = std::min((5U - len) << 3U, MIN_LEAD_Z);

      const uint64_t dig_2 = prod_2 - ((dig_1 << 3U) + (dig_1 << 1U));
      const uint64_t dig_3 = prod_3 - ((prod_2 << 3U) + (prod_2 << 1U));
      const uint64_t dig_4 = prod_4 - ((prod_3 << 3U) + (prod_3 << 1U));
      const uint64_t dig_5 = input - ((prod_4 << 3U) + (prod_4 << 1U));

      const uint64_t u8_res = dig_1 | dig_2 << 8U | dig_3 << 16U | dig_4 << 24U | dig_5 << 32U;

      const uint64_t u8_res_shf = u8_res >> lead_z;
      const uint64_t u8_chars = u8_res_shf + u8_acii_zero;

      // Final Store (8 bytes)
      std::memcpy(buff, &u8_chars, sizeof(u8_chars));

      return std::max(len, MIN_LEN);
    }

  } // namespace x86_64

#endif
} // namespace Bin2Chars::Helpers::Simd
