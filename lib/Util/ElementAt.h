#pragma once
#include "BasicTypes.h"
#include "Compiler.h"
#include "Inline.h"
#include "Macro/MovForward.h"
#include "StaticAssert.h"
#include "TypeAt.h"

#if PACK_INDEXING
	template<usize N, class...Ts>
	requires(N < sizeof...(Ts))
	[[nodiscard]] INLINE constexpr Ts...[N]&& element_at(Ts&&...args)noexcept
	{
		return FWD(args...[N]);
	}
#else
	template<usize N, class...Ts>
	requires(N < sizeof...(Ts))
	[[nodiscard]] INLINE constexpr TYPE_AT<N, Ts...>&& element_at(Ts&&...args)noexcept
	{
		return []<usize...I>(std::index_sequence<I...>)static consteval
		{
			return [](TYPE_AT<I, Ts...>&&..., auto&& result, auto&&...)STATIC_LAMBDA_INLINE->TYPE_AT<N, Ts...>&& {return FWD(result); };
		}(std::make_index_sequence<N>{})(FWD(args)...);
	}
#endif

STATIC_ASSERT([]static
{
	int a [[maybe_unused]] {};
	return std::is_same_v<int&, decltype(element_at<0>(a))>;
}(), "&");

STATIC_ASSERT([]static
{
	const int a [[maybe_unused]] {};
	return std::is_same_v<const int&, decltype(element_at<0>(a))>;
}(), "const &");

STATIC_ASSERT([]static
{
	volatile int a [[maybe_unused]] {};
	return std::is_same_v<volatile int&, decltype(element_at<0>(a))>;
}(), "volatile &");

STATIC_ASSERT([]static
{
	const volatile int a [[maybe_unused]] {};
	return std::is_same_v<const volatile int&, decltype(element_at<0>(a))>;
}(), "const volatile &");

STATIC_ASSERT([]static
{
	int a [[maybe_unused]] {};
	return std::is_same_v<int&&, decltype(element_at<0>(MOV(a)))>;
}(), "&&");

STATIC_ASSERT([]static
{
	const int a [[maybe_unused]] {};
	return std::is_same_v<const int&&, decltype(element_at<0>(MOV(a)))>;
}(), "const &&");

STATIC_ASSERT([]static
{
	volatile int a [[maybe_unused]] {};
	return std::is_same_v<volatile int&&, decltype(element_at<0>(MOV(a)))>;
}(), "volatile &&");

STATIC_ASSERT([]static
{
	const volatile int a [[maybe_unused]] {};
	return std::is_same_v<const volatile int&&, decltype(element_at<0>(MOV(a)))>;
}(), "const volatile &&");