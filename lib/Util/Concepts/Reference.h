#pragma once
#include <utility>
#include "Same.h"
template<class T>concept $Reference = std::is_reference_v<T>;
template<class T>concept $LRef = std::is_lvalue_reference_v<T>;
template<class T>concept $RRef = std::is_rvalue_reference_v<T>;
template<class T>concept $NotReference = !std::is_reference_v<T>;
template<class T>concept $NotCvref = $Same<T, std::remove_cvref_t<T>>;