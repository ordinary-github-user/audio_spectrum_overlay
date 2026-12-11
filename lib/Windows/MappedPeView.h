#pragma once
#include "../Util/Algorithm/InBetween.h"
#include "../Util/BasicTypes.h"
#include "../Util/Compiler.h"
#include "../Util/DataStructures/Optional.h"
#include "../Util/DataStructures/Span.h"
#include "../Util/DataStructures/StringView.h"
#include "../Util/DataStructures/TString.h"
#include "../Util/EnumImpl.h"
#include "../Util/Inline.h"
#include "../Util/Reference.h"
#include "Structs/PeStructs.h"
#include "TibTebPeb.h"
#include "WinSock2_NoMinMax.h"
namespace Windows
{
	struct MappedPeView
	{
	private:
		const u8* m_base;
	public:
		template<class T>INLINE const T& get(usize offset)const noexcept { return *reinterpret_cast<const T*>(m_base + offset); }
		template<class T>INLINE const T* getPointer(usize offset)const noexcept { return reinterpret_cast<const T*>(m_base + offset); }

		INLINE MappedPeView(const void* base)noexcept :m_base{ reinterpret_cast<const u8*>(base) } { }

		INLINE const u8* pBase()const noexcept { return m_base; }

		INLINE const ImageDosHeader& dosHeader()const noexcept { return get<ImageDosHeader>(0); }
		INLINE const ImageNtHeader<BITNESS>& ntHeader()const noexcept { return get<ImageNtHeader<BITNESS>>(dosHeader().e_lfanew); }
		INLINE const ImageFileHeader& fileHeader()const noexcept { return ntHeader().FileHeader; }
		INLINE const ImageOptionalHeader<BITNESS>& optHeader()const noexcept { return ntHeader().OptionalHeader; }

		INLINE u32 size()const noexcept { return optHeader().SizeOfImage; }
		INLINE Span<const u8> bytes()const noexcept { return { m_base, size() }; }

		INLINE const ImageDataDirectory& dataDirectory(u8 index)const noexcept { return optHeader().DataDirectory[index]; }
		INLINE const ImageDataDirectory& dataDirectoryExport()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_EXPORT); }
		INLINE const ImageDataDirectory& dataDirectoryImport()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_IMPORT); }
		INLINE const ImageDataDirectory& dataDirectoryResource()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_RESOURCE); }
		INLINE const ImageDataDirectory& dataDirectoryException()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_EXCEPTION); }
		INLINE const ImageDataDirectory& dataDirectorySecurity()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_SECURITY); }
		INLINE const ImageDataDirectory& dataDirectoryReloc()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_BASERELOC); }
		INLINE const ImageDataDirectory& dataDirectoryDebug()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_DEBUG); }
		INLINE const ImageDataDirectory& dataDirectoryArchitecture()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_ARCHITECTURE); }
		INLINE const ImageDataDirectory& dataDirectoryGlobalptr()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_GLOBALPTR); }
		INLINE const ImageDataDirectory& dataDirectoryTls()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_TLS); }
		INLINE const ImageDataDirectory& dataDirectoryLoadConfig()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_LOAD_CONFIG); }
		INLINE const ImageDataDirectory& dataDirectoryBoundImport()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_BOUND_IMPORT); }
		INLINE const ImageDataDirectory& dataDirectoryIat()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_IAT); }
		INLINE const ImageDataDirectory& dataDirectoryDelayImport()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT); }
		INLINE const ImageDataDirectory& dataDirectoryComDescriptor()const noexcept { return dataDirectory(IMAGE_DIRECTORY_ENTRY_COM_DESCRIPTOR); }
		INLINE const ImageDataDirectory& dataDirectoryUnknown()const noexcept { return dataDirectory(IMAGE_NUMBEROF_DIRECTORY_ENTRIES - 1); }

		INLINE const ImageExportDirectory& exportDir()const noexcept { return get<ImageExportDirectory>(dataDirectoryExport().VirtualAddress); }
		INLINE const ImageImportDescriptor& importDescriptorFirst()const noexcept { return get<ImageImportDescriptor>(optHeader().DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress); }

		template<class T, u8 type>
		INLINE Opt<Ref<const T>> directory()const noexcept
		{
			if (dataDirectory(type).Size == 0)
				return {};
			return *reinterpret_cast<const T*>(m_base + dataDirectory(type).VirtualAddress);
		}

		INLINE Opt<Ref<const ImageExportDirectory>> exportDirectory()const noexcept { return directory<ImageExportDirectory, IMAGE_DIRECTORY_ENTRY_EXPORT>(); }
		INLINE Opt<Ref<const ImageDebugDirectory>> debugDirectory()const noexcept { return directory<ImageDebugDirectory, IMAGE_DIRECTORY_ENTRY_DEBUG>(); }
		INLINE Opt<Ref<const ImageResourceDirectory>> resourceDirectory()const noexcept { return directory<ImageResourceDirectory, IMAGE_DIRECTORY_ENTRY_RESOURCE>(); }
		INLINE Opt<Ref<const ImageLoadConfigDirectory<BITNESS>>> loadConfigDirectory()const noexcept { return directory<ImageLoadConfigDirectory<BITNESS>, IMAGE_DIRECTORY_ENTRY_LOAD_CONFIG>(); }

		INLINE Span<const ImageImportDescriptor> importDescriptors()const noexcept
		{
			if (optHeader().DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].Size == 0)
				return {};
			const ImageImportDescriptor* pBegin{ &importDescriptorFirst() };
			const ImageImportDescriptor* pEnd{ pBegin };
			while (pEnd->Name)++pEnd;
			return { pBegin, pEnd };
		}

		INLINE void pagein()const noexcept
		{
			for (const ImageSectionHeader& secHeader : sectionHeaders())
				if(!(secHeader.Characteristics & ImageSectionFlag::mem_discardable))
				{
					const u8* pBegin{secHeader.VirtualAddress + m_base};
					const u8* pEnd{pBegin + secHeader.VirtualSize};
					for (const u8* p{ pBegin }; p < pEnd; p += 0x1000)
						[[maybe_unused]] const u8 _{ *const_cast<const volatile u8*>(p) };
				}
		}

		INLINE u16 sectionCount()const noexcept { return fileHeader().NumberOfSections; }
		INLINE u32 functionNamesCount()const noexcept { return dataDirectoryExport().Size? exportDir().NumberOfNames:0; }
		INLINE u32 ordinalBase()const noexcept { return exportDir().Base; }

		INLINE StringView8 dllName()const noexcept { return getPointer<const c8>(exportDir().Name); }
		INLINE const u32* pFunctionTable()const noexcept { return getPointer<u32>(exportDir().AddressOfFunctions); }
		INLINE const u16* pOrdinalTable()const noexcept { return getPointer<u16>(exportDir().AddressOfNameOrdinals); }
		INLINE const u32* pNameTable()const noexcept { return getPointer<u32>(exportDir().AddressOfNames); }

		INLINE Span<const ImageSectionHeader> sectionHeaders()const noexcept { return { reinterpret_cast<const ImageSectionHeader*>(reinterpret_cast<const u8*>(&optHeader()) + fileHeader().SizeOfOptionalHeader), sectionCount() }; }

		template<auto scanner>
		INLINE const u8* searchExecutable()const noexcept
		{
			for (const ImageSectionHeader& secHeader : sectionHeaders())
				if (secHeader.Characteristics & ImageSectionFlag::mem_execute)
				{
					const u8* pBegin{ secHeader.VirtualAddress + m_base };
					const u8* pEnd{ pBegin + secHeader.VirtualSize };
					if (const u8* pResult{ scanner.search(pBegin, pEnd) })
						return pResult;
				}
			return nullptr;
		}

		//const ImageSectionHeader & sectionHeader(usize index)const noexcept { return IMAGE_FIRST_SECTION(&ntHeader())[index]; }
		INLINE u32 functionOrdinal(usize index)const noexcept { return ordinalBase() + pOrdinalTable()[index]; }
		INLINE const c8* functionName(usize index)const noexcept { return getPointer<const c8>(pNameTable()[index]); }
		INLINE const void* functionAddress(usize index)const noexcept { return getPointer<void>(pFunctionTable()[pOrdinalTable()[index]]); }

		struct FunctionForwardInfo
		{
			StringView8 dllName;
			StringView8 funcName;
			constexpr FunctionForwardInfo(const c8* names)noexcept :dllName{}, funcName{}
			{
				const StringView8 dllNameAndFunctionName{ names };
				const c8* pDot{ dllNameAndFunctionName.find('.') };//todo
				dllName = { dllNameAndFunctionName.begin(), pDot };
				funcName = { pDot + 1,dllNameAndFunctionName.end() };
			}
			constexpr bool valid()const noexcept { return !dllName.empty() && !funcName.empty(); }
			constexpr explicit operator bool()const noexcept{ return valid(); }
		};

		INLINE bool isFunctionAddressForwarded(const void* addr)const noexcept
		{
			return Algo::in_between((usize)addr, (usize)&exportDir(), (usize)&exportDir() + dataDirectoryExport().Size);
		}

		template<class Function>
		INLINE Function getFunctionTrueAddressFromLocalAddress(Function localAddr)const noexcept
		{
			if (!isFunctionAddressForwarded(reinterpret_cast<const void*>(localAddr)))
				return localAddr;
			else
			{
				const FunctionForwardInfo forwardInfo{ reinterpret_cast<const c8*>(localAddr) };
				if (!forwardInfo.valid())
					return nullptr;
				const void* forwardModuleBase{ LocalModules{}.getModuleBase(forwardInfo.dllName) };
				if (!forwardModuleBase || forwardModuleBase == reinterpret_cast<const void*>(m_base))
					return nullptr;
				return MappedPeView{ forwardModuleBase }.getFunctionTrueAddressByName<Function>(forwardInfo.funcName);
			}
		}

		INLINE Opt<u32> getFunctionIndexByNameEx($Sig<bool(const c8*)> auto&& match)const noexcept
		{
			const u32 count{ functionNamesCount() };
			for (u32 i{}; i != count; i++)
				if (match(functionName(i)))
					return i;
			return {};
		}

		template<class Function>
		INLINE Function getFunctionLocalAddressByNameEx($Sig<bool(const c8*)> auto&& match)const noexcept
		{
			const Opt<u32> index{ getFunctionIndexByNameEx(match) };
			return index ? reinterpret_cast<Function>(const_cast<void*>(functionAddress(*index))) : Function{};
		}

		template<class Function>
		INLINE Function getFunctionLocalAddressByName(auto&& name)const noexcept
		{
			return getFunctionLocalAddressByNameEx<Function>([&](const c8* funcName)LAMBDA_INLINE{ return name == StringView8{funcName}; });
		}

		template<class Function>
		INLINE Function getFunctionTrueAddressByName(auto&& name)const noexcept
		{
			const Function localAddr{ getFunctionLocalAddressByName<Function>(name) };
			const Function trueAddr{ getFunctionTrueAddressFromLocalAddress(localAddr) };
			return trueAddr;
		}

		struct ExportFunction
		{
			u32 ordinal;
			const u8* localAddress;
			const u8* forwardedAddress;
			Opt<FunctionForwardInfo> forwardInfo;
			StringView8 name;
			template<class Stream>
			friend Stream& operator<<(Stream& os, const ExportFunction& func)noexcept
			{
				os << TS("Ordinal = ") << Hex{ func.ordinal };
				os << TS(", Address = ") << func.localAddress;
				os << TS(", ForwardAddress = ");
				if (func.localAddress != func.forwardedAddress)
					os << hex(func.forwardedAddress);
				else
					for (u8 i{}; i != sizeof(void*) * 2; ++i)os << ' ';
				os << TS(", Name = ") << func.name;
				if (func.forwardInfo && func.forwardInfo->valid())
				{
					os << "\t, Forward DLL = " << &func.forwardInfo->dllName[0];
					os << "\t, Forward Name = " << &func.forwardInfo->funcName[0];
				}
				return os;
			}
		};

		INLINE void exports($Sig<void(const u8*, const c8*)> auto&& action)const noexcept
		{
			const u32 count{ functionNamesCount() };
			for (u32 i{}; i != count; ++i)
			{
				const u8* localAddr{ reinterpret_cast<const u8*>(functionAddress(i)) };
				const c8* name{ functionName(i) };
				action(localAddr, name);
			}
		}

		INLINE void exports($Sig<void(ExportFunction)> auto&& action)const noexcept
		{
			const u32 count{ functionNamesCount() };
			for (u32 i{}; i != count; ++i)
			{
				const u32 ordinal{ functionOrdinal(i) };
				const u8* localAddr{ reinterpret_cast<const u8*>(functionAddress(i)) };
				const u8* forwardAddr{ getFunctionTrueAddressFromLocalAddress(localAddr) };
				const Opt<FunctionForwardInfo> forwardInfo{ localAddr == forwardAddr ? Opt<FunctionForwardInfo>{} : Opt<FunctionForwardInfo>{ reinterpret_cast<const c8*>(localAddr)} };
				const c8* name{ functionName(i) };
				action(ExportFunction{ ordinal, localAddr, forwardAddr, forwardInfo, name });
			}
		}

		struct ImportFunction
		{
			StringView8 moduleName;
			usize address;
			Opt<usize> ordinal;
			Opt<u16> hint;
			Opt<StringView8> name;
			template<class Stream>
			friend Stream& operator<<(Stream& os, const ImportFunction& func)noexcept
			{
				os << func.moduleName;
				os << TS(": addr = ") << hex(func.address);
				if (func.ordinal)os << TS(", ordinal = ") << Hex{ *func.ordinal };
				if (func.hint)os << TS(", hint = ") << hex(*func.hint);
				if (func.name)os << TS(", name = ") << *func.name;
				return os;
			}
		};

		INLINE void imports($Sig<void(ImportFunction)> auto&& action)const noexcept
		{
			for (const ImageImportDescriptor& descriptor : importDescriptors())
			{
				const StringView8 moduleName{ reinterpret_cast<const c8*>(descriptor.Name + pBase()) };
				const usize* pThunkRef;
				/* */if (descriptor.OriginalFirstThunk)pThunkRef = reinterpret_cast<const usize*>(pBase() + descriptor.OriginalFirstThunk);
				else if (descriptor.FirstThunk)        pThunkRef = reinterpret_cast<const usize*>(pBase() + descriptor.FirstThunk);
				else continue;
				u32 index{};
				for (; *pThunkRef; ++pThunkRef)
				{
					const usize addr{ *(reinterpret_cast<const usize*>(pBase() + descriptor.FirstThunk) + index) };
					if ((*pThunkRef & imageOridinalFlag<BITNESS>) != 0)
					{
						const usize ordinal{ *pThunkRef & 0xFFFF };
						action(ImportFunction{ moduleName, addr, ordinal, {}, {} });
					}
					else
					{
						const IMAGE_IMPORT_BY_NAME& import{ *reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(pBase() + *pThunkRef) };
						action(ImportFunction{ moduleName, addr, {}, import.Hint, StringView8{ &import.Name[0] } });
					}
					++index;
				}
			}
		}
		static INLINE MappedPeView exe()noexcept { return LocalModules::exeBase(); }
		static INLINE MappedPeView ntdll()noexcept { return LocalModules::ntdllBase(); }
	};
}