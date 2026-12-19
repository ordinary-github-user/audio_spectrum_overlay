#pragma once
#include "Concepts/Floating.h"
#include "Concepts/Integral.h"
#include "Concepts/Same.h"
#include "SmallBigType.h"
template<class...>struct CommonImpl;
template<class T, class    ...Ts>requires( all_same<T, Ts...>)struct CommonImpl<T, Ts...>{ using type = T; };
template<         $Floating...Ts>requires(!all_same<   Ts...>)struct CommonImpl<Ts...>{ using type = Biggest<Ts...>; };
template<         $UInt    ...Ts>requires(!all_same<   Ts...>)struct CommonImpl<Ts...>{ using type = Biggest<Ts...>; };
template<         $SInt    ...Ts>requires(!all_same<   Ts...>)struct CommonImpl<Ts...>{ using type = Biggest<Ts...>; };
template<class...Ts>
using Common = CommonImpl<Ts...>::type;