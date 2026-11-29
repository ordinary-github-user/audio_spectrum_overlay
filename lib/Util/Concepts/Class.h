#pragma once
#include <utility>
template<class T>concept $Class    =  std::is_class_v<std::remove_cvref_t<T>>;
template<class T>concept $NotClass = !std::is_class_v<std::remove_cvref_t<T>>;