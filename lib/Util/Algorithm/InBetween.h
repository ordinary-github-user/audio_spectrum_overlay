#pragma once
#include "../Inline.h"
namespace  Algo
{
	template<class T>
	INLINE constexpr bool in_between(const T& x, const T& begin, const T& end)noexcept
	{
		return x >= begin && x < end;
	}
}