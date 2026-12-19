#pragma once
#include "../BasicTypes.h"
#include "../CommonType.h"
#include "../Compiler.h"
#include "../Concepts/Same.h"
#include "../Concepts/TrivialCopy.h"
#include "../Inline.h"
namespace Algo
{
	INLINE constexpr auto min($TrivialCopy auto arg0, $TrivialCopy auto...args)noexcept
	-> decltype(arg0)
	requires(all_same<decltype(arg0), decltype(args)...> && ((sizeof(arg0) <= sizeof(u64)) && ... && (sizeof(args) <= sizeof(u64))))
	{
		(..., (arg0 = (args < arg0) ? args : arg0));
		return arg0;
	}
	INLINE constexpr auto max($TrivialCopy auto arg0, $TrivialCopy auto...args)noexcept
	-> decltype(arg0)
	requires(all_same<decltype(arg0), decltype(args)...> && ((sizeof(arg0) <= sizeof(u64)) && ... && (sizeof(args) <= sizeof(u64))))
	{
		(..., (arg0 = (args > arg0) ? args : arg0));
		return arg0;
	}
	INLINE constexpr auto min($UInt auto...args)noexcept
#if !MSVC//msvc bug: internal compiler error
	-> Smallest<decltype(args)...>
#endif
	requires(sizeof...(args) != 0 && !all_same<decltype(args)...> && (...&&($TrivialCopy<decltype(args)> && sizeof(decltype(args)) <= sizeof(u64))))
	{
		return static_cast<Smallest<decltype(args)...>>(min(Common<decltype(args)...>{ args }...));
	}
	INLINE constexpr auto min(auto...args)noexcept
#if !MSVC//msvc bug: internal compiler error
	-> Common<decltype(args)...>
#endif
	requires(sizeof...(args) != 0 && !all_same<decltype(args)...> && (...&&($TrivialCopy<decltype(args)> && sizeof(decltype(args)) <= sizeof(u64))) && !(...&&$UInt<decltype(args)>))
	{
		return min(Common<decltype(args)...>{ args }...);
	}
	INLINE constexpr auto max(auto...args)noexcept
#if !MSVC//msvc bug: internal compiler error
	-> Common<decltype(args)...>
#endif
	requires(sizeof...(args) != 0 && !all_same<decltype(args)...> && (...&&($TrivialCopy<decltype(args)> && sizeof(decltype(args)) <= sizeof(u64))))
	{
		return max(Common<decltype(args)...>{ args }...);
	}
}