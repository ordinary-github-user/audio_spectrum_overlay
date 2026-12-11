#pragma once
#include "../Math/Numeric/GcdLcm.h"
#include "DataStructures/OString.h"
#include "EnumImpl.h"
#include "StringFormat/HexToStream.h"
#include "StringFormat/ToTString.h"
template<class Stream, $Enum T>
INLINE constexpr Stream& operator<<(Stream& os, T e)noexcept
{
	Switch<Enum<T>::entries>
	(
		e,
		[&](auto E)LAMBDA_INLINE{ os << enum_name<E()>; },
		[&]LAMBDA_INLINE{ os << UNDERLYING(e); }
	);
	return os;
}

template<class Stream, $Flag T>
INLINE constexpr Stream& operator<<(Stream& os, T e)noexcept
{
	bool isFirst{ true };
	Fold::for_each<Flag<T>::entries>([&]<T flag>(ImmediateValue<flag>)LAMBDA_INLINE
	{
		static constexpr std::underlying_type_t<T> flagValue{ UNDERLYING(flag) };
		if (UNDERLYING(e) & flagValue)
		{
			if constexpr (is_named_enum<flag>)
			{
				if (isFirst)
				{
					isFirst = false;
					os << enum_name<flag>;
				}
				else
					os << TS("|") + enum_name<flag>;
			}
			else
			{
				static constexpr auto str{ toTString8<TS("0x"),Hex{ flagValue }> };
				if (isFirst)
				{
					isFirst = false;
					os << str;
				}
				else
					os << TS("|") + str;
			}
		}
	});
	if (isFirst)
	{
		if constexpr(is_named_enum<T{}>)
			os << enum_name<T{}>;
		else
			os << TS("0");
	}
	return os;
}