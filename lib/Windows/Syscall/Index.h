#pragma once
#include "../../Util/BasicTypes.h"
#include "../../Util/Compact.h"
#include "../../Util/Compiler.h"
#include "../../Util/Constant.h"
#include "../../Util/DataStructures/BytePatternImpl.h"
#include "../../Util/DataStructures/FixedStringImpl.h"
#include "../MappedPeView.h"
namespace Windows
{
	INLINE bool is_win32u_fake_syscall(const void* pFunc)noexcept
	{
	#if BITNESS == 64
		//26040
		//.text:0000000180001010                                                  public NtDCompositionGetMaterialProperty
		//.text:0000000180001010 48 83 EC 28                                      sub     rsp, 28h        ; Alternative name is 'NtUserInitializePointe
		//.text:0000000180001014 45 33 C0                                         xor     r8d, r8d        ; dwFlags
		//.text:0000000180001017 33 D2                                            xor     edx, edx        ; pContextRecord
		//.text:0000000180001019 33 C9                                            xor     ecx, ecx        ; pExceptionRecord
		//.text:000000018000101B 48 FF 15 2E C1 00 00                             call    cs:__imp_RaiseFailFastException ; api-ms-win-core-errorhandling-l1-1-2
		//.text:0000000180001022 0F 1F 44 00 00                                   nop     dword ptr [rax+rax+00h]
		//.text:0000000180001027 33 C0                                            xor     eax, eax
		//.text:0000000180001029 48 83 C4 28                                      add     rsp, 28h
		//.text:000000018000102D C3                                               retn
		return byte_pattern_simd_preload<"48 83 EC 28 45 33 C0 33 D2 33 C9 48 FF 15 ? ? ? ? 0F 1F 44 00 00 33 C0 48 83 C4 28 C3">.match((const u8*)pFunc);
	#else
		static constexpr auto is_dead_export{ [](const void* pFunc)STATIC_LAMBDA_INLINE{ return byte_pattern_simd_preload<"33 C0 50 50 50 FF 15 ? ? ? ? 33 C0 C3">.match((const u8*)pFunc); }};
		//26040
		//.text:10001006                                  ; _DWORD __stdcall DeadExport()
		//.text:10001006 33 C0                                            xor     eax, eax
		//.text:10001008 50                                               push    eax             ; dwFlags
		//.text:10001009 50                                               push    eax             ; pContextRecord
		//.text:1000100A 50                                               push    eax             ; pExceptionRecord
		//.text:1000100B FF 15 D0 70 00 10                                call    ds:__imp__RaiseFailFastException@12 ; api-ms-win-core-errorhandling-l1-1-2
		//.text:10001011 33 C0                                            xor     eax, eax
		//.text:10001013 C3                                               retn
		//.text:10001020                                                  public _NtUserDirectedYield@4
		//.text:10001020 E8 E1 FF FF FF                                   call    ?DeadExport@@YG@XZ ; DeadExport(void)
		//.text:10001025 C2 04 00                                         retn    4
		//.text:10001030                                                  public _NtUserCallHwndSafe@8
		//.text:10001030 E8 D1 FF FF FF                                   call    ?DeadExport@@YG@XZ ; DeadExport(void)
		//.text:10001035 C2 08 00                                         retn    8
		//.text:10001040                                                  public _NtUserGetInternalWindowPos@12
		//.text:10001040 E8 C1 FF FF FF                                   call    ?DeadExport@@YG@XZ ; DeadExport(void)
		//.text:10001045 C2 0C 00                                         retn    0Ch
		//.text:10001050                                                  public _NtUserSetWindowArrangement@16
		//.text:10001050 E8 B1 FF FF FF                                   call    ?DeadExport@@YG@XZ ; DeadExport(void)
		//.text:10001055 C2 10 00                                         retn    10h
		//.text:10001060                                                  public _NtUserEnablePerMonitorMenuScaling@0
		//.text:10001060 E9 A1 FF FF FF                                   jmp     ?DeadExport@@YG@XZ ; DeadExport(void)
		//.text:10001070                                                  public _NtRIMRegisterForInput@36
		//.text:10001070 E8 91 FF FF FF                                   call    ?DeadExport@@YG@XZ ; DeadExport(void)
		//.text:10001075 C2 24 00                                         retn    24h ; '$'
		//.text:10001080                                                  public _NtUserInitTask@48
		//.text:10001080 E8 81 FF FF FF                                   call    ?DeadExport@@YG@XZ ; DeadExport(void)
		//.text:10001085 C2 30 00                                         retn    30h ; '0'
		//.text:10001090                                                  public _NtUserInitializePointerDeviceInjection@20
		//.text:10001090 E8 71 FF FF FF                                   call    ?DeadExport@@YG@XZ ; DeadExport(void)
		//.text:10001095 C2 14 00                                         retn    14h
		//.text:100010A0                                                  public _NtUserInitializePointerDeviceInjectionEx@24
		//.text:100010A0 E8 61 FF FF FF                                   call    ?DeadExport@@YG@XZ ; DeadExport(void)
		//.text:100010A5 C2 18 00                                         retn    18h
		return is_dead_export(pFunc) ||
		(
			(byte_pattern_simd_preload<"E9 ? ? ? ?">.match((const u8*)pFunc) || byte_pattern_simd_preload<"E8 ? ? ? ? C2 ? ?">.match((const u8*)pFunc)) &&
			is_dead_export((const u8*)pFunc + *(const i32*)((const u8*)pFunc + 1) + 5)
		);
	#endif
	}
	template<FixedString dll>
	requires(dll == "ntdll" || dll == "win32u")
	[[nodiscard]] INLINE u32 ssn(const void* p, MappedPeView pe)noexcept
	{
		static constexpr auto base{ compact<(dll == "ntdll") ? 0 : 0x1000> };
		static constexpr auto prefix{ (dll == "ntdll") ? FixedString{"Zw"} : FixedString{"Nt"}};
		static constexpr auto prefix_match{[]<usize...I>(std::index_sequence<I...>)static consteval
		{
			return [](const c8* p)STATIC_LAMBDA_INLINE
			{
				return (... && (p[I] == constant<prefix[I]>));
			};
		}(std::make_index_sequence<prefix.size()>{})};
		u32 position{};
		pe.exports([&](const void* addr, const c8* name)LAMBDA_INLINE
		{
			if constexpr (dll == "ntdll")
			{
				if (addr < p && prefix_match(name))
					++position;
			}
			else
			{
				if (addr < p && prefix_match(name) && !is_win32u_fake_syscall(addr))
					++position;
			}
		});
	#if BITNESS == 64
		return base + position;
	#else
		//win32u.NtUserSelectPalette  - B8 1D100C00          - mov eax,000C101D
		//win32u.NtUserSelectPalette+5- BA 1063B675          - mov edx,win32u.gDispatchTableValues+F0
		//win32u.NtUserSelectPalette+A- FF D2                - call edx
		//win32u.NtUserSelectPalette+C- C2 0C00              - ret 000C
		//------------------------------
		//win32u.NtUserGetForegroundWindow - B8 3C100100 - mov eax, 0001103C
		//win32u.NtUserGetForegroundWindow + 5 - BA 1063B675 - mov edx, win32u.gDispatchTableValues + F0
		//win32u.NtUserGetForegroundWindow + A - FF D2 - call edx
		//win32u.NtUserGetForegroundWindow + C - C3 - ret
		//------------------------------
		//Win8.1
		//_ZwQueryInformationProcess@20 proc near
		//B8 18 00 00 00                   mov     eax, 18h        ; NtQueryInformationProcess
		//64 FF 15 C0 00 00 00             call    large dword ptr fs:0C0h
		//C2 14 00                         retn    14h
		//else if (BYTE_PATTERN("B8 ? ? ? ? 64 FF 15 C0 00 00 00 C2 ? ?").match(pFunc))
		//	return Result{ *reinterpret_cast<const u32*>(pFunc + 1), reinterpret_cast<u32>(Windows::thisTeb().pHeavensGate()), static_cast<u16>(*reinterpret_cast<const u16*>(pFunc + 13) / 4) };
		//.text:4B2F1790                                     public _ZwQueryInformationProcess@20
		//.text:4B2F1790 B8 19 00 00 00                      mov     eax, 19h        ; NtQueryInformationProcess
		//.text:4B2F1795 E8 00 00 00 00                      call    $+5
		//.text:4B2F179A 5A                                  pop     edx
		//.text:4B2F179B 80 7A 14 4B                         cmp     byte ptr [edx+14h], 4Bh ; 'K'
		//.text:4B2F179F 75 0E                               jnz     short loc_4B2F17AF
		//.text:4B2F17A1 64 FF 15 C0 00 00 00                call    large dword ptr fs:0C0h
		//.text:4B2F17A8 C2 14 00                            retn    14h
		//.text:4B2F17AB 00 00 28 4B                         dd 4B280000h
		//.text:4B2F17AF                     loc_4B2F17AF:                           ; CODE XREF: ZwQueryInformationProcess(x,x,x,x,x)+F↑j
		//.text:4B2F17AF BA 70 71 30 4B                      mov     edx, offset _Wow64SystemServiceCall@0 ; Wow64SystemServiceCall()
		//.text:4B2F17B4 FF D2                               call    edx ; Wow64SystemServiceCall() ; Wow64SystemServiceCall()
		//.text:4B2F17B6 C2 14 00                            retn    14h
		const u32 idx{ base + position };
		return ((idx == *reinterpret_cast<const u16*>((const u8*)p + 1) &&//TurboThunk
				(
					byte_pattern_simd_preload<"B8 ? ? ? ? BA ? ? ? ? FF D2 C2 ? ?">.match((const u8*)p) ||
					byte_pattern_simd_preload<"B8 ? ? ? ? BA ? ? ? ? FF D2 C3">.match((const u8*)p) ||
					byte_pattern_simd_preload<"B8 ? ? ? ? E8 00 00 00 00 5A 80 7A ? ? 75 0E 64 FF 15 C0 00 00 00 C2 ? ? ? ? ? ? BA ? ? ? ? FF D2 C2 ? ?">.match((const u8*)p))
				)) ?
				*reinterpret_cast<const u32*>((const u8*)p + 1) :
				idx;
	#endif
	}
}