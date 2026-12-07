#pragma once
#include "Concat.h"
#define IF_ELSE0(a,b) b
#define IF_ELSE1(a,b) a
#define IF_ELSE(x,a,b) CAT(IF_ELSE,x)(a,b)
#define IF0(...)
#define IF1(...) __VA_ARGS__
#define IF(x,...) CAT(IF,x)(__VA_ARGS__)