#pragma once
#include "../../Util/Compiler.h"
#include "../../Util/Concepts/Floating.h"
#include "../../Util/IEEE754.h"
#include "../../Util/Inline.h"
#include "../../Util/Pure.h"
namespace Math
{
	NO_SIDE_EFFECTS INLINE constexpr bool isNaN($Floating auto x)noexcept
	{
	#if FAST_MATH
		return IEEE754{ x }.is_nan();
	#else
		return x != x;
	#endif
	}
}