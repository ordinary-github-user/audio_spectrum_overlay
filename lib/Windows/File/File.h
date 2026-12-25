#pragma once
#include "../../Util/Algorithm/Copy.h"
#include "../../Util/Algorithm/MinMax.h"
#include "../../Util/Compiler.h"
#include "../../Util/Concepts/Same.h"
#include "../../Util/Concepts/Sig.h"
#include "../../Util/DataStructures/DynamicArray.h"
#include "../../Util/IterationControl.h"
#include "../../Util/Macro/MovForward.h"
#include "../../Util/Macro/NoCopyMove.h"
#include "../NtStatusImpl.h"
#include "../Structs/WinStructs.h"
#include "../WinAPI/NTDLL.h"
#include "Path.h"
enum class EnumFileResult: u8{ error, success, stop };
namespace Windows
{
	struct FileDirInfo//FILE_DIRECTORY_INFORMATION
	{
		u32 NextEntryOffset;
		u32 FileIndex;
		u64 CreationTime;
		u64 LastAccessTime;
		u64 LastWriteTime;
		u64 ChangeTime;
		u64 EndOfFile;
		u64 AllocationSize;
		FileAttributeFlag FileAttributes;
		u32 FileNameLength;
		c16 FileName[1];

		INLINE bool valid()const noexcept
		{
			return FileNameLength != 0
				&& !(FileNameLength == 2 && FileName[0] == '.')
				&& !(FileNameLength == 4 && FileName[0] == '.' && FileName[1] == '.');
		}

		INLINE bool isReadonly()          const noexcept { return FileAttributes & FileAttributeFlag::readonly; }
		INLINE bool isHidden()            const noexcept { return FileAttributes & FileAttributeFlag::hidden; }
		INLINE bool isSystem()            const noexcept { return FileAttributes & FileAttributeFlag::system; }
		INLINE bool isDirectory()         const noexcept { return FileAttributes & FileAttributeFlag::directory; }
		INLINE bool isArchive()           const noexcept { return FileAttributes & FileAttributeFlag::archive; }
		INLINE bool isDevice()            const noexcept { return FileAttributes & FileAttributeFlag::device; }
		INLINE bool isNormal()            const noexcept { return FileAttributes & FileAttributeFlag::normal; }
		INLINE bool isTemporary()         const noexcept { return FileAttributes & FileAttributeFlag::temporary; }
		INLINE bool isSparseFile()        const noexcept { return FileAttributes & FileAttributeFlag::sparse_file; }
		INLINE bool isReparsePoint()      const noexcept { return FileAttributes & FileAttributeFlag::reparse_point; }
		INLINE bool isCompressed()        const noexcept { return FileAttributes & FileAttributeFlag::compressed; }
		INLINE bool isOffline()           const noexcept { return FileAttributes & FileAttributeFlag::offline; }
		INLINE bool isNotContentIndexed() const noexcept { return FileAttributes & FileAttributeFlag::not_content_indexed; }
		INLINE bool isEncrypted()         const noexcept { return FileAttributes & FileAttributeFlag::encrypted; }
		INLINE bool isIntegrityStream()   const noexcept { return FileAttributes & FileAttributeFlag::integrity_stream; }
		INLINE bool isVirtual()           const noexcept { return FileAttributes & FileAttributeFlag::virtual_; }
		INLINE bool isNoScrubData()       const noexcept { return FileAttributes & FileAttributeFlag::no_scrub_data; }
		INLINE bool isEa()                const noexcept { return FileAttributes & FileAttributeFlag::ea; }
		INLINE bool isPinned()            const noexcept { return FileAttributes & FileAttributeFlag::pinned; }
		INLINE bool isUnpinned()          const noexcept { return FileAttributes & FileAttributeFlag::unpinned; }
		INLINE bool isRecallOnOpen()      const noexcept { return FileAttributes & FileAttributeFlag::recall_on_open; }
		INLINE bool isRecallOnDataAccess()const noexcept { return FileAttributes & FileAttributeFlag::recall_on_data_access; }

		INLINE FileDirInfo* pNext()const noexcept
		{
			if (!NextEntryOffset)return nullptr;
			return reinterpret_cast<FileDirInfo*>(reinterpret_cast<usize>(this) + NextEntryOffset);
		}

		INLINE StringView16 name()const noexcept { return { &FileName[0],FileNameLength / 2 }; }

		template<class Stream>
		requires($Same<c16, typename Stream::char_type>)
		friend Stream& operator<<(Stream& os, const FileDirInfo& info)noexcept
		{
			if (info.isDirectory())os << TS("Directory = \"");
			else                   os << TS("File      = \"");
			os << info.name() << '"';
			return os;
		}
	};

	struct BasicFile
	{
		NO_COPY_MOVE(BasicFile)
	protected:
		HANDLE m_handle{};
		INLINE constexpr BasicFile()noexcept = default;
		template<FileInformationClass InfoClass, class InfoType>
		Opt<InfoType> getInfo()const noexcept
		{
			IO_STATUS_BLOCK statusBlock;
			InfoType result;
			if (NT_SUCCESS(NTDLL::NtQueryInformationFile(m_handle, &statusBlock, &result, sizeof(InfoType), InfoClass)))[[likely]]return result;
			else                                                                                                      [[unlikely]]return {};
		}

	public:
		~BasicFile()noexcept { dispose(); }

		HANDLE handle()const noexcept { return m_handle; }

		bool dispose()noexcept
		{
			if (!m_handle)return true;
			const bool result{ NT_SUCCESS(NTDLL::NtClose(m_handle)) };
			m_handle = {};
			return result;
		}
	};

	struct File: BasicFile
	{
		bool openDirImpl(auto&& path, bool createIfNotExist, ACCESS_MASK desiredAccess = FILE_LIST_DIRECTORY | SYNCHRONIZE)noexcept
		{
			return createImpl(path, desiredAccess, FILE_ATTRIBUTE_NORMAL, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, createIfNotExist ? FILE_OPEN_IF : FILE_OPEN, FILE_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT);
		}

		bool readImpl(u64 offset, u32 size, u8* pBuffer, IO_STATUS_BLOCK& statusBlock)const noexcept
		{
			return NT_SUCCESS(NTDLL::NtReadFile(m_handle, nullptr, nullptr, nullptr, &statusBlock, pBuffer, size, &offset, nullptr));
		}

		bool writeImpl(u64 offset, u32 size, const void* pBuffer, IO_STATUS_BLOCK& statusBlock)const noexcept
		{
			return NT_SUCCESS(NTDLL::NtWriteFile(m_handle, nullptr, nullptr, nullptr, &statusBlock, const_cast<void*>(pBuffer), size, &offset, nullptr));
		}

		bool createImpl($NtPath auto&& ntPath, ACCESS_MASK desiredAccess, u32 fileAttributes, u32 shareAccess, u32 createDisposition, u32 createOptions)noexcept
		{
			dispose();
			UnicodeString pathUnicodeString{ ntPath };
			ObjectAttributes attributes{ ObjectAttributes::create(pathUnicodeString) };
			IO_STATUS_BLOCK ioStatus;
			return NT_SUCCESS(NTDLL::NtCreateFile(&m_handle, desiredAccess, &attributes, &ioStatus, nullptr, fileAttributes, shareAccess, createDisposition, createOptions, nullptr, 0));
		}
		bool openImpl($NtPath auto&& ntPath, ACCESS_MASK desiredAccess, u32 shareAccess, u32 openOptions)noexcept
		{
			dispose();
			UnicodeString pathUnicodeString{ ntPath };
			ObjectAttributes attributes{ ObjectAttributes::create(pathUnicodeString) };
			IO_STATUS_BLOCK ioStatus;
			return NT_SUCCESS(NTDLL::NtOpenFile(&m_handle, desiredAccess, &attributes, &ioStatus, shareAccess, openOptions));
		}

		bool createImpl($DosPath auto&& path, ACCESS_MASK desiredAccess, u32 fileAttributes, u32 shareAccess, u32 createDisposition, u32 createOptions)noexcept { return createImpl(NtPath{ path }, desiredAccess, fileAttributes, shareAccess, createDisposition, createOptions); }
		bool openImpl($DosPath auto&& path, ACCESS_MASK desiredAccess, u32 shareAccess, u32 openOptions)noexcept { return openImpl(NtPath{ path }, desiredAccess, shareAccess, openOptions); }

		bool createToRead(auto&& path)noexcept
		{
			return createImpl(path, FILE_GENERIC_READ, FILE_ATTRIBUTE_NORMAL, FILE_SHARE_READ, FILE_OPEN, FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT);
		}

		bool openToReadImpl(auto&& path)noexcept
		{
			return openImpl(path, FILE_GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, FILE_NON_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT);
		}

		bool createToWriteImpl(auto&& path, ACCESS_MASK desiredAccess, bool createIfNotExist)noexcept
		{
			return createImpl(path, desiredAccess, FILE_ATTRIBUTE_NORMAL, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, createIfNotExist ? FILE_OVERWRITE_IF : FILE_OVERWRITE, FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT);
		}

		bool openFileToDeleteImpl(auto&& path)noexcept
		{
			return openImpl(path, DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, FILE_NON_DIRECTORY_FILE | FILE_OPEN_FOR_BACKUP_INTENT);
		}

		bool openSymlinkFileToDeleteImpl(auto&& path)noexcept
		{
			return openImpl(path, DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, FILE_NON_DIRECTORY_FILE | FILE_OPEN_REPARSE_POINT | FILE_OPEN_FOR_BACKUP_INTENT);
		}

		bool openSymlinkDirectoryToDeleteImpl(auto&& path)noexcept
		{
			return openImpl(path, DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, FILE_DIRECTORY_FILE | FILE_OPEN_REPARSE_POINT | FILE_OPEN_FOR_BACKUP_INTENT);
		}

		bool openToReadOrEnumImpl(auto&& path)noexcept
		{
			return openImpl(path, FILE_READ_DATA | SYNCHRONIZE | FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, FILE_SYNCHRONOUS_IO_NONALERT | FILE_OPEN_FOR_BACKUP_INTENT);// FILE_READ_DATA == FILE_LIST_DIRECTORY == 0x0001
		}

		//bool createToWriteTransactedImpl(const Transaction& transaction, auto&& path, ACCESS_MASK desiredAccess, bool createIfNotExist)noexcept
		//{
		//	transaction.start();
		//	const bool result{ createToWriteImpl(path, desiredAccess, createIfNotExist) };
		//	transaction.end();
		//	return result;
		//}
	public:

		Opt<FILE_STANDARD_INFO> standardInfo()const noexcept { return getInfo<FileInformationClass::FileStandardInformation, FILE_STANDARD_INFO>(); }
		Opt<FILE_BASIC_INFO> basicInfo()const noexcept { return getInfo<FileInformationClass::FileBasicInformation, FILE_BASIC_INFO>(); }
		//Opt<FILE_NAME_INFO> nameInfo()const noexcept { return getInfo<FileInformationClass::FileNameInformation, FILE_NAME_INFO>(); }//TODO

		constexpr File()noexcept = default;

		bool openToRead($Path auto&& path)noexcept { return openToReadImpl(path); /*return createToRead(path);*/ }

		bool openToReadOrEnum($Path auto&& path)noexcept { return openToReadOrEnumImpl(path); }

		bool createToWrite($Path auto&& path, ACCESS_MASK desiredAccess = FILE_GENERIC_WRITE, bool createIfNotExist = true)noexcept { return createToWriteImpl(path, desiredAccess, createIfNotExist); }

		bool createToWriteDelete($Path auto&& path, ACCESS_MASK desiredAccess = FILE_GENERIC_WRITE | DELETE, bool createIfNotExist = true)noexcept { return createToWriteImpl(path, desiredAccess, createIfNotExist); }

		//bool createToWriteTransacted(const Transaction& transaction, $Path auto&& path, ACCESS_MASK desiredAccess = FILE_GENERIC_WRITE, bool createIfNotExist = true)noexcept { return createToWriteTransactedImpl(transaction, path, desiredAccess, createIfNotExist); }

		bool openFileToDelete($Path auto&& path)noexcept { return openFileToDeleteImpl(path); }

		bool openDirToDelete($Path auto&& path)noexcept { return openDirImpl(path, false, DELETE | FILE_LIST_DIRECTORY | SYNCHRONIZE); }

		bool openSymlinkFileToDelete($Path auto&& path)noexcept { return openSymlinkFileToDeleteImpl(path); }

		bool openSymlinkDirectoryToDelete($Path auto&& path)noexcept { return openSymlinkDirectoryToDeleteImpl(path); }

		bool createDevice($NtPath auto&& path, ACCESS_MASK desiredAccess = FILE_READ_DATA | FILE_WRITE_DATA, u32 fileAttributes = 0, u32 shareAccess = FILE_SHARE_READ | FILE_SHARE_WRITE, u32 createDisposition = FILE_OPEN | FILE_CREATE, u32 createOptions = 0)noexcept
		{
			return createImpl(path, desiredAccess, fileAttributes, shareAccess, createDisposition, createOptions);
		}

		template<FixedString Path>
		requires(sizeof(Path[0]) == 2)
		bool createDevice(ACCESS_MASK desiredAccess = FILE_READ_DATA | FILE_WRITE_DATA, u32 fileAttributes = 0, u32 shareAccess = FILE_SHARE_READ | FILE_SHARE_WRITE, u32 createDisposition = FILE_OPEN | FILE_CREATE, u32 createOptions = 0)noexcept
		{
			return createDevice(NtPathView{ OString{ tstring<Path> } }, desiredAccess, fileAttributes, shareAccess, createDisposition, createOptions);
		}

		bool openDir($Path auto&& path)noexcept { return openDirImpl(path, false); }

		bool createDir($Path auto&& path)noexcept { return openDirImpl(path, true); }

		template<u32 BufferSize = 0x4000, $SigAnyOf<void(const FileDirInfo), IterationControl(const FileDirInfo), EnumFileResult(const FileDirInfo)> Action>
		EnumFileResult enumContainedFiles(Action&& action) const noexcept
		{
			alignas(FileDirInfo) u8 buffer[BufferSize];
			IO_STATUS_BLOCK statusBlock;
			NtStatus status{ NTDLL::NtQueryDirectoryFileEx(m_handle,nullptr,nullptr,nullptr,&statusBlock,&buffer,BufferSize,FileInformationClass::FileDirectoryInformation,QueryDirectoryFlag::restart_scan,nullptr) };
			for (; NT_SUCCESS(status); status = NTDLL::NtQueryDirectoryFileEx(m_handle, nullptr, nullptr, nullptr, &statusBlock, &buffer, BufferSize, FileInformationClass::FileDirectoryInformation, {}, nullptr))
			{
				FileDirInfo* pFileInfo{ reinterpret_cast<FileDirInfo*>(&buffer) };
				while (pFileInfo)
				{
					if (pFileInfo->valid())
					{
						/* */if constexpr($Sig<Action,             void(const FileDirInfo)>)      action(*pFileInfo);
						else if constexpr($Sig<Action, IterationControl(const FileDirInfo)>){ if (action(*pFileInfo) == IterationControl::stop)return EnumFileResult::stop; }
						else if constexpr($Sig<Action,   EnumFileResult(const FileDirInfo)>)
							switch(action(*pFileInfo))
							{
								case EnumFileResult::error:  return EnumFileResult::error;
								case EnumFileResult::stop:   return EnumFileResult::stop;
								case EnumFileResult::success:break;
								default: UNREACHABLE;
							}
						else static_assert(0);
					}
					pFileInfo = pFileInfo->pNext();
				}
			}
			return (status == NtStatus::no_more_files) ? EnumFileResult:: success : EnumFileResult::error;
		}

		Opt<u64> size()const noexcept
		{
			if (const Opt<FILE_STANDARD_INFO> optInfo{ standardInfo() })[[likely]]return static_cast<u64>(optInfo->EndOfFile.QuadPart);
			else                                                      [[unlikely]]return {};
		}

		Opt<DynamicArray<u8>> read()const noexcept
		{
			const Opt<u64> optSize{ size() };
			if (!optSize)[[unlikely]]return {};
		#if BITNESS == 64
			DynamicArray<u8> result{ uninitialized, *optSize };
			usize currentOffset{};
			usize bytesLeft{ *optSize };
			IO_STATUS_BLOCK statusBlock;
			while (bytesLeft)
			{
				const u32 chunkSize{ Algo::min(std::numeric_limits<u32>::max(), bytesLeft) };
				bytesLeft -= chunkSize;
				if (!readImpl(currentOffset, chunkSize, result.data() + currentOffset, statusBlock))[[unlikely]]
					return {};
				currentOffset += chunkSize;
			}
			return result;
		#else
			if (*optSize > std::numeric_limits<usize>::max())[[unlikely]]return {};
			DynamicArray<u8> result{ uninitialized, static_cast<usize>(*optSize) };
			IO_STATUS_BLOCK statusBlock;
			if (!readImpl(0, static_cast<usize>(*optSize), result.data(), statusBlock))[[unlikely]]return {};
			return result;
		#endif
		}

		bool write(Span<const u8> buffer)const noexcept
		{
		#if BITNESS == 64
			IO_STATUS_BLOCK statusBlock;
			usize currentOffset{};
			usize bytesLeft{ buffer.size() };
			while (bytesLeft)
			{
				const u32 chunkSize{ Algo::min(std::numeric_limits<u32>::max(), bytesLeft) };
				bytesLeft -= chunkSize;
				if (!writeImpl(currentOffset, chunkSize, buffer.data() + currentOffset, statusBlock))[[unlikely]]
					return false;
				currentOffset += chunkSize;
			}
			return true;
		#else
			IO_STATUS_BLOCK statusBlock;
			return writeImpl(0, buffer.size(), buffer.data(), statusBlock);
		#endif
		}

		bool deleteFileOrEmptyDirOrSymlink()const noexcept
		{
			IO_STATUS_BLOCK ioStatusBlock;
#if 0
			FILE_DISPOSITION_INFORMATION_EX deleteInfo{ FILE_DISPOSITION_INFORMATION_EX::Flags::FILE_DISPOSITION_DELETE | FILE_DISPOSITION_INFORMATION_EX::Flags::FILE_DISPOSITION_POSIX_SEMANTICS };
			return NT_SUCCESS(NTDLL::NtSetInformationFile(m_handle, &ioStatusBlock, &deleteInfo, sizeof(deleteInfo), FileInformationClass::FileDispositionInformationEx));
#else
			FILE_DISPOSITION_INFORMATION deleteInfo{ true };
			return NT_SUCCESS(NTDLL::NtSetInformationFile(m_handle, &ioStatusBlock, &deleteInfo, sizeof(deleteInfo), FileInformationClass::FileDispositionInformation));
#endif
		}

		bool renameFileOrDir($LinearContainerOf<c16> auto&& filename, FileRenameFlag flag)const noexcept
		{
			if constexpr ($FixSized<decltype(filename)>)
			{
				FILE_RENAME_INFORMATION_EX<static_size<decltype(filename)>> info;
				info.Flags = flag;
				info.RootDirectory = nullptr;
				info.FileNameLength = static_size<decltype(filename)> * sizeof(c16);
				Algo::copy_assign(filename, &info.FileName[0]);
				IO_STATUS_BLOCK ioStatusBlock;
				return NT_SUCCESS(NTDLL::NtSetInformationFile(m_handle, &ioStatusBlock, &info, sizeof(info), FileInformationClass::FileRenameInformationEx));
			}
			else
			{
				DynamicArray<u8> buffer{ uninitialized, __builtin_offsetof(FILE_RENAME_INFORMATION_EX<1>, FileName) + sizeof(c16) * filename.size() };
				reinterpret_cast<FILE_RENAME_INFORMATION_EX<1>*>(buffer.data())->Flags = flag;
				reinterpret_cast<FILE_RENAME_INFORMATION_EX<1>*>(buffer.data())->RootDirectory = nullptr;
				reinterpret_cast<FILE_RENAME_INFORMATION_EX<1>*>(buffer.data())->FileNameLength = static_cast<u32>(filename.size() * sizeof(c16));
				Algo::copy_assign(filename, &reinterpret_cast<FILE_RENAME_INFORMATION_EX<1>*>(buffer.data())->FileName[0]);
				IO_STATUS_BLOCK ioStatusBlock;
				return NT_SUCCESS(NTDLL::NtSetInformationFile(m_handle, &ioStatusBlock, buffer.data(), static_cast<u32>(buffer.size()), FileInformationClass::FileRenameInformationEx));
			}
		}
	};
}

INLINE bool fileExist(Windows::$Path auto&& path)noexcept{ Windows::File file; return file.openToRead(path); }
INLINE Opt<DynamicArray<u8>> readFile(Windows::$Path auto&& filename)noexcept
{
	Windows::File file;
	if (file.openToRead(filename))[[likely]]return file.read();
	else                        [[unlikely]]return {};
}
INLINE bool writeFile(Windows::$Path auto&& filename, Span<const u8> buffer)noexcept
{
	Windows::File file;
	return file.createToWrite(filename) && file.write(buffer);
}
INLINE bool writeFile(Windows::$Path auto&& filename, Span<const c8> buffer)noexcept
{
	return writeFile(filename, { (const u8*)buffer.data(), (const u8*)buffer.data() + buffer.size() });
}

inline bool renameFile(Windows::$Path auto&& filename, $LinearContainerOf<c16> auto&& name, Windows::FileRenameFlag flag = Windows::FileRenameFlag::replace_if_exists)noexcept { Windows::File file; return file.openFileToDelete(filename) && file.renameFileOrDir(name, flag); }
inline bool renameDir (Windows::$Path auto&& filename, $LinearContainerOf<c16> auto&& name, Windows::FileRenameFlag flag = Windows::FileRenameFlag::replace_if_exists)noexcept { Windows::File file; return file.openDirToDelete (filename) && file.renameFileOrDir(name, flag); }
template<class Char, Char...cs>inline bool renameFile(Windows::$Path auto&& filename, TString<Char, cs...>, Windows::FileRenameFlag flag = Windows::FileRenameFlag::replace_if_exists)noexcept { Windows::File file; return file.openFileToDelete(filename) && file.renameFileOrDir(OString{ TString<c16, cs...>{} }, flag); }
template<class Char, Char...cs>inline bool renameDir (Windows::$Path auto&& filename, TString<Char, cs...>, Windows::FileRenameFlag flag = Windows::FileRenameFlag::replace_if_exists)noexcept { Windows::File file; return file.openDirToDelete (filename) && file.renameFileOrDir(OString{ TString<c16, cs...>{} }, flag); }

inline bool deleteSymlinkFile(Windows::$Path auto&& filename)noexcept
{
	Windows::File file;
	return file.openSymlinkFileToDelete(filename) && file.deleteFileOrEmptyDirOrSymlink();
}

inline bool deleteSymlinkDirectory(Windows::$Path auto&& filename)noexcept
{
	Windows::File file;
	return file.openSymlinkDirectoryToDelete(filename) && file.deleteFileOrEmptyDirOrSymlink();
}

inline bool deleteFile(Windows::$NtPath auto&& path)noexcept
{
	UnicodeString pathUnicodeString{ path };
	ObjectAttributes attributes{ ObjectAttributes::create(pathUnicodeString) };
	return NT_SUCCESS(NTDLL::NtDeleteFile(&attributes));
}

inline bool deleteFile(Windows::$DosPath auto&& path)noexcept { return deleteFile(Windows::NtPath{ path }); }

inline bool deleteEmptyDir(Windows::$Path auto&& filename)noexcept
{
	Windows::File file;
	return file.openDirToDelete(filename) && file.deleteFileOrEmptyDirOrSymlink();
}

template<u32 BufferSize = 0x4000>
inline EnumFileResult enumFiles(Windows::$Path auto&& dirname, $SigAnyOf<void(const Windows::FileDirInfo), IterationControl(const Windows::FileDirInfo)> auto&& action)noexcept
{
	Windows::File file;
	return file.openDir(dirname) ? file.enumContainedFiles<BufferSize>(action) : EnumFileResult::error;
}
template<u32 BufferSize = 0x4000, Windows::$Path Path>
INLINE EnumFileResult enumFilesRecursive(const Path& dirname, $SigAnyOf<void(const Windows::FileDirInfo), IterationControl(const Windows::FileDirInfo), void(const Path, const Windows::FileDirInfo), IterationControl(const Path, const Windows::FileDirInfo)> auto&& action)noexcept;

template<u32 BufferSize = 0x4000, Windows::$Path Path>
inline EnumFileResult enumFilesRecursive(Windows::File& file, const Path& dirname, $SigAnyOf<void(const Windows::FileDirInfo), IterationControl(const Windows::FileDirInfo), void(const Path, const Windows::FileDirInfo), IterationControl(const Path, const Windows::FileDirInfo)> auto&& action)noexcept
{
	static constexpr bool requires_path{ $SigAnyOf
	<
		decltype(action),
		void            (const Path, const Windows::FileDirInfo),
		IterationControl(const Path, const Windows::FileDirInfo)
	>};
	return file.enumContainedFiles<BufferSize>([&](const Windows::FileDirInfo& info)LAMBDA_INLINE -> EnumFileResult
	{
		const bool isSymlink{ info.FileAttributes & Windows::FileAttributeFlag::reparse_point };
		const bool isDirectory{ info.FileAttributes & Windows::FileAttributeFlag::directory };
		if constexpr (requires_path)
		{
			const auto path{ dirname / info.name() };
			if (!isDirectory)
			{
				/* */if constexpr ($Sig<decltype(action), void            (const Path, const Windows::FileDirInfo)>){         action(path, info);                                             return EnumFileResult::success; }
				else if constexpr ($Sig<decltype(action), IterationControl(const Path, const Windows::FileDirInfo)>){ return (action(path, info) == IterationControl::stop) ? EnumFileResult::stop : EnumFileResult::success; }
				else static_assert(0);
			}
			else return isSymlink ? EnumFileResult::success : enumFilesRecursive<BufferSize>(path, FWD(action));
		}
		else
		{
			if (!isDirectory)
			{
				/* */if constexpr ($Sig<decltype(action), void            (const Windows::FileDirInfo)>){         action(info);                                             return EnumFileResult::success; }
				else if constexpr ($Sig<decltype(action), IterationControl(const Windows::FileDirInfo)>){ return (action(info) == IterationControl::stop) ? EnumFileResult::stop : EnumFileResult::success; }
				else static_assert(0);
			}
			else return isSymlink ? EnumFileResult::success : enumFilesRecursive<BufferSize>(dirname / info.name(), FWD(action));
		}
	});
}
template<u32 BufferSize, Windows::$Path Path>
INLINE EnumFileResult enumFilesRecursive(const Path& dirname, $SigAnyOf<void(const Windows::FileDirInfo), IterationControl(const Windows::FileDirInfo), void(const Path, const Windows::FileDirInfo), IterationControl(const Path, const Windows::FileDirInfo)> auto&& action)noexcept
{
	Windows::File file;
	return file.openDir(dirname) ? enumFilesRecursive<BufferSize>(file, dirname, FWD(action)) : EnumFileResult::error;
}

//todo:check if file exist, if not exist return true
template<u32 BufferSize = 0x4000>
inline bool deleteDir(Windows::$Path auto&& dirname)noexcept
{
	Windows::File file;
	if (!file.openDirToDelete(dirname))
		return false;
	bool failedToDeleteSubFileOrDir{ false };
	return EnumFileResult::success == file.enumContainedFiles<BufferSize>([&](const Windows::FileDirInfo& info)LAMBDA_INLINE
	{
		const auto path{ dirname / info.name() };
		const bool isSymlink{ info.FileAttributes & Windows::FileAttributeFlag::reparse_point };
		const bool isDirectory{ info.FileAttributes & Windows::FileAttributeFlag::directory };
		if (isSymlink)
		{
			if (isDirectory)
			{
				if (!deleteSymlinkDirectory(path))
				{
					failedToDeleteSubFileOrDir = true;
					return IterationControl::stop;
				}
			}
			else
			{
				if (!deleteSymlinkFile(path))
				{
					failedToDeleteSubFileOrDir = true;
					return IterationControl::stop;
				}
			}
		}
		else
		{
			if (isDirectory)
			{
				if (!deleteDir<BufferSize>(path))
				{
					failedToDeleteSubFileOrDir = true;
					return IterationControl::stop;
				}
			}
			else
			{
				if (!deleteFile(path))
				{
					failedToDeleteSubFileOrDir = true;
					return IterationControl::stop;
				}
			}
		}
		return IterationControl::resume;
	}) && !failedToDeleteSubFileOrDir && deleteEmptyDir(dirname);
}

inline bool createDir(Windows::$Path auto&& path)noexcept
{
	Windows::File file;
	return file.createDir(path);
}