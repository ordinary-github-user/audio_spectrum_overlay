#pragma once
#include "Identity.h"
#include "If.h"
#include "Parenthesized.h"
#define DEPAREN(...) IF(PARENTHESIZED(__VA_ARGS__), IDENTITY) __VA_ARGS__
#define DEPAREN2(...) DEPAREN(DEPAREN(__VA_ARGS__))