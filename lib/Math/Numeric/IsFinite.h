#pragma once
#include <limits>
#include <utility>
#include "../../Util/Compiler.h"
#include "../../Util/Concepts/Floating.h"
#include "../../Util/Concepts/ForEach.h"
#include "../../Util/IEEE754.h"
#include "../../Util/Inline.h"
#include "../../Util/Pure.h"
namespace Math
{
	NO_SIDE_EFFECTS INLINE constexpr bool isFinite($Floating auto x)noexcept
	{
	#if FAST_MATH
		return IEEE754{ x }.is_finite();
	#elif CLANG || GCC
		return __builtin_isfinite(x);
	#else
		using T = std::remove_cvref_t<decltype(x)>;
		return x > -std::numeric_limits<T>::infinity() && x < std::numeric_limits<T>::infinity();
	#endif
	}

	INLINE constexpr bool isFinite($ForEach auto const& x)noexcept
	{
		for (const auto& e : x)
			if (!isFinite(e))
				return false;
		return true;
	}
}