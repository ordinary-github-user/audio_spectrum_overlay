#pragma once
#include <algorithm>
#include <limits>
#include "../../Math/Numeric/OddEven.h"
#include "../BasicTypes.h"
#include "../CommonType.h"
#include "../Compiler.h"
#include "../Concepts/Same.h"
#include "../Concepts/Trivial.h"
#include "../Inline.h"
#include "../Iota.h"
#include "../Macro/If.h"
#include "../Macro/Not.h"
#include "../Macro/UnsignedCast.h"
#include "../StaticAssert.h"
namespace Algo
{
	#if PACK_INDEXING && VARIADIC_STRUCTURED_BINDING
		INLINE constexpr auto min($TrivialCopy auto...args)noexcept
		-> decltype(args...[0])
		requires(all_same<decltype(args)...> && sizeof(args...[0]) <= sizeof(u64))
		{
			if constexpr (sizeof...(args) == 1)return args...[0];
			else
			{
				static constexpr auto half{ compact<sizeof...(args) / 2> };
				static constexpr auto [...I]{ iota<half> };
				if constexpr(is_odd(sizeof...(args)))return Algo::min(((args...[I + half] < args...[I]) ? auto{ args...[I + half] } : auto{ args...[I] })..., args...[sizeof...(args) - 1]);
				else                                 return Algo::min(((args...[I + half] < args...[I]) ? auto{ args...[I + half] } : auto{ args...[I] })...);
			}
		}
		INLINE constexpr auto max($TrivialCopy auto...args)noexcept
		-> decltype(args...[0])
		requires(all_same<decltype(args)...> && sizeof(args...[0]) <= sizeof(u64))
		{
			if constexpr (sizeof...(args) == 1)return args...[0];
			else
			{
				static constexpr auto half{ compact<sizeof...(args) / 2> };
				static constexpr auto [...I]{ iota<half> };
				if constexpr(is_odd(sizeof...(args)))return Algo::max(((args...[I] < args...[I + half]) ? auto{ args...[I + half] } : auto{ args...[I] })..., args...[sizeof...(args) - 1]);
				else                                 return Algo::max(((args...[I] < args...[I + half]) ? auto{ args...[I + half] } : auto{ args...[I] })...);
			}
		}
	#else
		INLINE constexpr auto min($TrivialCopy auto arg0, $TrivialCopy auto...args)noexcept
		-> decltype(arg0)
		requires(all_same<decltype(arg0), decltype(args)...> && sizeof(arg0) <= sizeof(u64))
		{
			(..., void(arg0 = (args < arg0) ? args : arg0));
			return arg0;
		}
		INLINE constexpr auto max($TrivialCopy auto arg0, $TrivialCopy auto...args)noexcept
		-> decltype(arg0)
		requires(all_same<decltype(arg0), decltype(args)...> && sizeof(arg0) <= sizeof(u64))
		{
			(..., void(arg0 = (arg0 < args) ? args : arg0));
			return arg0;
		}
	#endif
	INLINE constexpr auto min($UInt auto...args)noexcept IF(NOT(MSVC),-> Smallest<decltype(args)...>)//msvc bug: internal compiler error
	requires(sizeof...(args) != 0 && !all_same<decltype(args)...> && (...&&($TrivialCopy<decltype(args)> && sizeof(decltype(args)) <= sizeof(u64)))IF(MSVC, && requires { typename Smallest<decltype(args)...>; }))
	{
		return static_cast<Smallest<decltype(args)...>>(min(Common<decltype(args)...>{ args }...));
	}
	INLINE constexpr auto min(auto...args)noexcept IF(NOT(MSVC),-> Common<decltype(args)...>)//msvc bug: internal compiler error
	requires(sizeof...(args) != 0 && !all_same<decltype(args)...> && (...&&($TrivialCopy<decltype(args)> && sizeof(decltype(args)) <= sizeof(u64))) && !(...&&$UInt<decltype(args)>)IF(MSVC, && requires { typename Common<decltype(args)...>; }))
	{
		return min(Common<decltype(args)...>{ args }...);
	}
	INLINE constexpr auto max(auto...args)noexcept IF(NOT(MSVC),-> Common<decltype(args)...>)//msvc bug: internal compiler error
	requires(sizeof...(args) != 0 && !all_same<decltype(args)...> && (...&&($TrivialCopy<decltype(args)> && sizeof(decltype(args)) <= sizeof(u64)))IF(MSVC, && requires { typename Common<decltype(args)...>; }))
	{
		return max(Common<decltype(args)...>{ args }...);
	}
}
STATIC_ASSERT(UNSIGNED(std::min(0.f, std::numeric_limits<f32>::quiet_NaN())) == UNSIGNED(Algo::min(0.f, std::numeric_limits<f32>::quiet_NaN())));
STATIC_ASSERT(UNSIGNED(std::min(std::numeric_limits<f32>::quiet_NaN(), 0.f)) == UNSIGNED(Algo::min(std::numeric_limits<f32>::quiet_NaN(), 0.f)));
STATIC_ASSERT(UNSIGNED(std::max(0.f, std::numeric_limits<f32>::quiet_NaN())) == UNSIGNED(Algo::max(0.f, std::numeric_limits<f32>::quiet_NaN())));
STATIC_ASSERT(UNSIGNED(std::max(std::numeric_limits<f32>::quiet_NaN(), 0.f)) == UNSIGNED(Algo::max(std::numeric_limits<f32>::quiet_NaN(), 0.f)));
#if 0
	#include "../Macro/ForEach.h"
	#include "../Macro/Indexes.h"

	#define ALGO_MIN_TEST_TYPE_NAME(T, n) T CAT(_,n)
	#define ALGO_MIN_TEST_NAME(n) CAT(_,n)
	#define ALGO_MIN_TEST_IMPL(T, ...) T algo_min_test(FOR_EACH_COMMA_EX(ALGO_MIN_TEST_TYPE_NAME,T,__VA_ARGS__))noexcept{ return Algo::min(FOR_EACH_COMMA(ALGO_MIN_TEST_NAME,__VA_ARGS__)); }
	#define ALGO_MIN_TEST(T, n) ALGO_MIN_TEST_IMPL(T, INDEXES(n))

	ALGO_MIN_TEST(f64, 8)
	ALGO_MIN_TEST(f64, 16)
	ALGO_MIN_TEST(u64, 8)
	ALGO_MIN_TEST(u64, 16)
#endif