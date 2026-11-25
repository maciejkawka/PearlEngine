#include "Core/Common/pearl_pch.h"

#include "Core/File/FileSystem.h"

#include "physfs/physfs.h"

using namespace PrCore;

// Shared with FileWrapper.cpp
namespace PrCore::Detail {

	PHYSFS_File* ToPhys(FileHandle p_handle)
	{
		return reinterpret_cast<PHYSFS_File*>(p_handle);
	}

	void PrintPhysError()
	{
		PHYSFS_ErrorCode errorCode = PHYSFS_getLastErrorCode();
		if (errorCode != PHYSFS_ERR_OK)
		{
			auto error = PHYSFS_getErrorByCode(errorCode);
			PRLOG_ERROR("Filesystem error: {}", error);
		}
	}

	FileStats ToFileStats(const PHYSFS_Stat& p_stat)
	{
		FileStats prStat;
		prStat.accessTime = p_stat.accesstime;
		prStat.createTime = p_stat.createtime;
		prStat.fileSize = p_stat.filesize;
		prStat.modTime = p_stat.modtime;
		prStat.readOnly = p_stat.readonly != 0;

		switch (p_stat.filetype)
		{
		case PHYSFS_FILETYPE_REGULAR:   prStat.type = FileType::RegularFile; break;
		case PHYSFS_FILETYPE_DIRECTORY: prStat.type = FileType::Directory;   break;
		case PHYSFS_FILETYPE_SYMLINK:   prStat.type = FileType::Symlink;     break;
		default:                        prStat.type = FileType::Other;       break;
		}

		return prStat;
	}
}

// PhysFS expects NULL-terminated strings, string_view does not guarantee that.
inline const char* AsCStr(std::string_view p_view)
{
	PR_ASSERT(p_view.data() == nullptr || p_view.data()[p_view.size()] == '\0',
		"string_view passed to FileSystem must be null-terminated");
	return p_view.data();
}

FileSystem::FileSystem()
{
	if (!PHYSFS_init(NULL))
		Detail::PrintPhysError();
}

FileSystem::~FileSystem()
{
	if (!PHYSFS_deinit())
		Detail::PrintPhysError();
}

bool FileSystem::MountDir(std::string_view p_path, std::string_view p_mountPoint, bool p_appendToPath)
{
	if (!PHYSFS_mount(AsCStr(p_path), AsCStr(p_mountPoint), p_appendToPath ? 1 : 0))
	{
		Detail::PrintPhysError();
		return false;
	}

	return true;
}

bool FileSystem::UnmountDir(std::string_view p_path)
{
	if (!PHYSFS_unmount(AsCStr(p_path)))
	{
		Detail::PrintPhysError();
		return false;
	}

	return true;
}

bool FileSystem::OpenArchive(std::string_view p_path, std::string_view p_mountPoint)
{
	return true;
}

bool FileSystem::CloseArchive(std::string_view p_path)
{
	return true;
}

bool FileSystem::SetWriteDir(std::string_view p_path)
{
	if (!PHYSFS_setWriteDir(AsCStr(p_path)))
	{
		Detail::PrintPhysError();
		return false;
	}

	return true;
}

std::string_view FileSystem::GetWriteDir()
{
	const char* writeDir = PHYSFS_getWriteDir();
	return writeDir ? std::string_view{ writeDir } : std::string_view{};
}

std::vector<std::string> FileSystem::GetMountPaths()
{
	std::vector<std::string> retVec;

	char** searchPath = PHYSFS_getSearchPath();
	if (searchPath == nullptr)
	{
		Detail::PrintPhysError();
		return retVec;
	}

	for (char** it = searchPath; *it != nullptr; ++it)
		retVec.emplace_back(*it);

	PHYSFS_freeList(searchPath);
	return retVec;
}

bool FileSystem::CreateDir(std::string_view p_path)
{
	if (!PHYSFS_mkdir(AsCStr(p_path)))
	{
		Detail::PrintPhysError();
		return false;
	}

	return true;
}

bool FileSystem::DeleteDir(std::string_view p_path)
{
	if (!PHYSFS_delete(AsCStr(p_path)))
	{
		Detail::PrintPhysError();
		return false;
	}

	return true;
}

bool FileSystem::IsDir(std::string_view p_path)
{
	PHYSFS_Stat stat;
	if (!PHYSFS_stat(AsCStr(p_path), &stat))
		return false;

	return stat.filetype == PHYSFS_FILETYPE_DIRECTORY;
}

bool FileSystem::FileDelete(std::string_view p_path)
{
	if (!PHYSFS_delete(AsCStr(p_path)))
	{
		Detail::PrintPhysError();
		return false;
	}

	return true;
}

bool FileSystem::FileExist(std::string_view p_path)
{
	return PHYSFS_exists(AsCStr(p_path)) != 0;
}

bool FileSystem::IsFile(std::string_view p_path)
{
	PHYSFS_Stat stat;
	if (!PHYSFS_stat(AsCStr(p_path), &stat))
		return false;

	return stat.filetype == PHYSFS_FILETYPE_REGULAR;
}

FileStats FileSystem::GetStat(std::string_view p_path)
{
	PHYSFS_Stat physStat;
	if (!PHYSFS_stat(AsCStr(p_path), &physStat))
	{
		Detail::PrintPhysError();
		return FileStats();
	}

	return Detail::ToFileStats(physStat);
}

std::vector<std::string> FileSystem::EnumerateFiles(std::string_view p_path)
{
	char** rc = PHYSFS_enumerateFiles(AsCStr(p_path));
	if (rc == nullptr)
	{
		Detail::PrintPhysError();
		return std::vector<std::string>();
	}

	std::vector<std::string> retVec;
	for (char** it = rc; *it != nullptr; ++it)
		retVec.emplace_back(*it);

	PHYSFS_freeList(rc);
	return retVec;
}

std::string_view FileSystem::GetExecutablePath()
{
	const char* baseDir = PHYSFS_getBaseDir();
	return baseDir ? std::string_view{ baseDir } : std::string_view{};
}

PrFilePtr FileSystem::OpenFileWrapper(std::string_view p_path)
{
	FileHandle handle = FileOpen(p_path, FileOpenMode::Read);
	if (handle == nullptr)
		return nullptr;

	return std::make_shared<PrFile>(handle, p_path);
}

FileHandle FileSystem::FileOpen(std::string_view p_path, FileOpenMode p_fileOpenMode)
{
	const char* path = AsCStr(p_path);

	FileHandle handle = nullptr;
	switch (p_fileOpenMode)
	{
	case FileOpenMode::Append:
		handle = PHYSFS_openAppend(path);
		break;
	case FileOpenMode::Write:
		handle = PHYSFS_openWrite(path);
		break;
	case FileOpenMode::Read:
		handle = PHYSFS_openRead(path);
		break;
	default:
		PRLOG_ERROR("Cannot open file {}, invalid FileOpenMode", path);
		return nullptr;
	}

	if (handle == nullptr)
	{
		PRLOG_ERROR("Cannot open file {}", path);
		Detail::PrintPhysError();
	}

	return handle;
}

bool FileSystem::FileClose(FileHandle p_handle)
{
	if (p_handle == nullptr)
		return false;

	if (!PHYSFS_close(Detail::ToPhys(p_handle)))
	{
		Detail::PrintPhysError();
		return false;
	}

	return true;
}

int64_t FileSystem::FileRead(FileHandle p_handle, void* p_buffer, size_t p_length)
{
	PR_ASSERT(p_handle, "File handle is invalid");
	PR_ASSERT(p_buffer, "Buffer is invalid");

	int64_t readBytes = PHYSFS_readBytes(Detail::ToPhys(p_handle), p_buffer, p_length);
	if (readBytes < 0)
	{
		Detail::PrintPhysError();
		return 0;
	}

	return static_cast<size_t>(readBytes);
}

int64_t FileSystem::FileWrite(FileHandle p_handle, const void* p_buffer, size_t p_length)
{
	PR_ASSERT(p_handle, "File handle is invalid");
	PR_ASSERT(p_buffer, "Buffer is invalid");

	int64_t writeBytes = PHYSFS_writeBytes(Detail::ToPhys(p_handle), p_buffer, p_length);
	if (writeBytes < 0)
	{
		Detail::PrintPhysError();
		return 0;
	}

	return static_cast<size_t>(writeBytes);
}

bool FileSystem::FileSeek(FileHandle p_handle, uint64_t p_pos)
{
	if (!PHYSFS_seek(Detail::ToPhys(p_handle), p_pos))
	{
		Detail::PrintPhysError();
		return false;
	}

	return true;
}

int64_t FileSystem::FileTell(FileHandle p_handle)
{
	int64_t pos = PHYSFS_tell(Detail::ToPhys(p_handle));
	if (pos < 0)
		Detail::PrintPhysError();

	return pos;
}

int64_t FileSystem::FileSize(FileHandle p_handle)
{
	int64_t size = PHYSFS_fileLength(Detail::ToPhys(p_handle));
	if (size < 0)
		Detail::PrintPhysError();

	return size;
}

bool FileSystem::FileEOF(FileHandle p_handle)
{
	return PHYSFS_eof(Detail::ToPhys(p_handle)) != 0;
}

bool FileSystem::FileSetBuffer(FileHandle p_handle, size_t p_bufferSize)
{
	if (!PHYSFS_setBuffer(Detail::ToPhys(p_handle), p_bufferSize))
	{
		Detail::PrintPhysError();
		return false;
	}

	return true;
}

bool FileSystem::FileFlush(FileHandle p_handle)
{
	if (!PHYSFS_flush(Detail::ToPhys(p_handle)))
	{
		Detail::PrintPhysError();
		return false;
	}
	
	return true;
}
