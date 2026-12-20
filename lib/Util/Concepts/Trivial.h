#pragma once
#include <utility>
template<class T>concept $TrivialCopy = __is_trivially_copyable     (std::remove_cvref_t<T>);
template<class T>concept $TrivialCtor = __is_trivially_constructible(std::remove_cvref_t<T>);
template<class T>concept $TrivialDtor = __is_trivially_destructible (std::remove_cvref_t<T>);