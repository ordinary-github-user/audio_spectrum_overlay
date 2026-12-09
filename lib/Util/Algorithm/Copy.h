#pragma once
#include <memory>
#include <utility>
#include "../Concepts/ForEach.h"
#include "../Concepts/Integral.h"
#include "../ElementOf.h"
#include "../Inline.h"
#include "../Macro/MovForward.h"
#include "../Macro/PlacementNew.h"
#include "../Traits/Like.h"
namespace Algorithm
{
	INLINE constexpr void copy_assign($ForEach auto&& container, auto pDest)noexcept
	{
		for (auto&& entry : FWD(container))
		{
			*pDest = entry;
			++pDest;
		}
	}

	INLINE constexpr void copy_assign(auto pBegin, auto pEnd, auto pDest)noexcept
	requires(requires{pBegin != pEnd; *pDest = *pBegin; })
	{
		while (pBegin != pEnd)
		{
			*pDest = *pBegin;
			++pDest;
			++pBegin;
		}
	}

	INLINE constexpr void copy_assign(auto pBegin, $UInt auto size, auto pDest)noexcept
	requires(requires{*pDest = *pBegin; })
	{
		copy_assign(pBegin, pBegin + size, pDest);
	}

	INLINE constexpr void copy_ctor($ForEach auto&& container, auto pDest)noexcept
	{
		for (auto&& entry : FWD(container))
		{
			CTOR_CONST_AT(pDest, entry);
			++pDest;
		}
	}

	INLINE constexpr void copy_ctor(auto pBegin, auto pEnd, auto pDest)noexcept
	requires(requires{pBegin != pEnd; CTOR_CONST_AT(pDest, *pBegin); })
	{
		while (pBegin != pEnd)
		{
			CTOR_CONST_AT(pDest, *pBegin);
			++pDest;
			++pBegin;
		}
	}

	INLINE constexpr void copy_ctor(auto pBegin, $UInt auto size, auto pDest)noexcept
	requires(requires{CTOR_CONST_AT(pDest, *pBegin); })
	{
		copy_ctor(pBegin, pBegin + size, pDest);
	}
	
	INLINE constexpr void fwd_assign($ForEach auto&& container, auto pDest)noexcept
	{
		for (auto&& entry : FWD(container))
		{
			if constexpr(std::is_const_v<std::remove_reference_t<decltype(entry)>>)*pDest =                 FWD(entry);
			else                                                                   *pDest = FWD_LIKE(container, entry);
			++pDest;
		}
	}
	INLINE constexpr void fwd_ctor($ForEach auto&& container, auto pDest)noexcept
	{
		for (auto&& entry : FWD(container))
		{
			if constexpr(std::is_const_v<std::remove_reference_t<decltype(entry)>>)CTOR_CONST_AT(pDest,                 FWD(entry));
			else                                                                   CTOR_CONST_AT(pDest, FWD_LIKE(container, entry));
			++pDest;
		}
	}
}