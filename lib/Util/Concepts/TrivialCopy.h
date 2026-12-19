#pragma once
#include <utility>
template<class T>
concept $TrivialCopy = __is_trivially_copyable(std::remove_cvref_t<T>);