#pragma once
#include <algorithm>
#include "BasicTypes.h"
#include "Concepts/Same.h"
#include "StaticAssert.h"
#include "TypeAt.h"
#include "Unreachable.h"
template<usize size, class...Ts>
requires(sizeof...(Ts) != 0)
struct TypeOfSizeImpl
{
	using type = TYPE_AT<[]static
	{
		static constexpr usize sizes[]{ sizeof(Ts)... };
		for (auto i{ sizeof...(Ts) }; i--; )
			if (sizes[i] == size)
				return i;
		UNREACHABLE;
	}(), Ts...>;
	STATIC_ASSERT((... && (sizeof(type) != sizeof(Ts) || $Same<type, Ts>)));
};
template<class...Ts>requires(sizeof...(Ts) != 0)using Smallest = TypeOfSizeImpl<std::min({sizeof(Ts)...}), Ts...>::type;
template<class...Ts>requires(sizeof...(Ts) != 0)using Biggest  = TypeOfSizeImpl<std::max({sizeof(Ts)...}), Ts...>::type;
STATIC_ASSERT($Same<Smallest<u8>, u8>);
STATIC_ASSERT($Same<Smallest<u8, u16>, u8>);
STATIC_ASSERT($Same<Smallest<u16, u8>, u8>);
STATIC_ASSERT($Same<Smallest<u8, u16, u32>, u8>);
STATIC_ASSERT($Same<Smallest<u16, u32, u8>, u8>);
STATIC_ASSERT($Same<Smallest<u16, u8, u32, u8>, u8>);
STATIC_ASSERT($Same<Biggest<u64>, u64>);
STATIC_ASSERT($Same<Biggest<u64, u16>, u64>);
STATIC_ASSERT($Same<Biggest<u64, u8>, u64>);
STATIC_ASSERT($Same<Biggest<u64, u16, u32>, u64>);
STATIC_ASSERT($Same<Biggest<u16, u32, u64>, u64>);
STATIC_ASSERT($Same<Biggest<u16, u64, u32, u64>, u64>);