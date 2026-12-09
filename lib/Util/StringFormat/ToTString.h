#pragma once
#include "../DataStructures/GrowableArray.h"
#include "../DataStructures/StaticString.h"
#include "StringBuilderImpl.h"
template<auto...args>
constexpr auto toTString8{ [] static
{
	static constexpr auto result{StringBuilderImpl<StaticString<c8, StringBuilderImpl<GrowableArray<c8>>{ args... }.str().size()>>{ args... }.str()};
	return[]<usize...I>(std::index_sequence<I...>)static
	{
		return TString<c8, result[I]...>{};
	}(std::make_index_sequence<result.size()>{});
}() };
template<auto...args>
constexpr auto toFString8{ [] static
{
	static constexpr auto result{StringBuilderImpl<StaticString<c8, StringBuilderImpl<GrowableArray<c8>>{ args... }.str().size()>>{ args... }.str()};
	return[]<usize...I>(std::index_sequence<I...>)static
	{
		return FixedString<c8, sizeof...(I)>{ result[I]... };
	}(std::make_index_sequence<result.size()>{});
}() };