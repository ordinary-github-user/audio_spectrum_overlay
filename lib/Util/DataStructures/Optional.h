#pragma once
#include "../Concepts/Printable.h"
#include "OptionalImpl.h"
#include "TString.h"
template<class Stream, $Printable<Stream> T, auto...Args>
constexpr Stream& operator<<(Stream& os, const Opt<T, Args...>& v)noexcept
{
	if (v.has_value())os << v.value();
	else              os << TS("null");
	return os;
}