#pragma once
#include "../TextEncoding/TextEncoding.h"
#include "StaticStringImpl.h"
template<class Stream, class Char, usize N>
constexpr Stream& operator<<(Stream& os, const StaticString<Char, N>& str)noexcept
requires(sizeof(Char) == sizeof(typename Stream::char_type))
{
	os.write(str.data(), str.size());
	return os;
}

template<class Stream, class Char, usize N>
constexpr Stream& operator<<(Stream& os, const StaticString<Char, N>& str)noexcept
requires(sizeof(Char) == 1 && sizeof(typename Stream::char_type) == 2)
{
	Utf8::decode(str, [&](const u32 codePoint)LAMBDA_INLINE{ Utf16::encode(codePoint,[&](const c16 unit)LAMBDA_INLINE{os.put(unit); }); });
	return os;
}