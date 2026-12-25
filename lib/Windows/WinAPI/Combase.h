#pragma once
#include "../DllCaller.h"
#include "../MappedPeView.h"
#include "../TibTebPeb.h"
#include "../Windows_NoMinMax.h"
namespace Combase
{
	DLLCALL_CALLER(CoTaskMemFree, __stdcall, void, (LPVOID, pv));
	DLLCALL_CALLER(PropVariantClear, __stdcall, HRESULT, (PROPVARIANT*, p));
};