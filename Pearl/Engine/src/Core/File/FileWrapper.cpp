#include "Core/Common/pearl_pch.h"

#include "Core/File/FileWrapper.h"

#include "physfs/physfs.h"

using namespace PrCore;

// Defined in the FileSystem.cpp
namespace PrCore::Detail {
	extern PHYSFS_File* ToPhys(FileHandle p_handle);
	extern void         PrintPhysError();
	extern FileStats    ToFileStats(const PHYSFS_Stat& p_stat);
}

PrFile::~PrFile()
{
	if (m_handle == nullptr)
		return;

	if (!PHYSFS_close(Detail::ToPhys(m_handle)))
		Detail::PrintPhysError();
}

int64_t PrFile::Read(void* p_buffer, size_t p_length)
{
	PR_ASSERT(p_buffer, "Buffer is invalid");

	int64_t readBytes = PHYSFS_readBytes(Detail::ToPhys(m_handle), p_buffer, p_length);
	if (readBytes < 0)
	{
		Detail::PrintPhysError();
		return 0;
	}

	return static_cast<size_t>(readBytes);
}

bool PrFile::Seek(uint64_t p_pos)
{
	if (!PHYSFS_seek(Detail::ToPhys(m_handle), p_pos))
	{
		Detail::PrintPhysError();
		return false;
	}

	return true;
}

int64_t PrFile::Tell()
{
	int64_t pos = PHYSFS_tell(Detail::ToPhys(m_handle));
	if (pos < 0)
		Detail::PrintPhysError();

	return pos;
}

bool PrFile::IsEof()
{
	return PHYSFS_eof(Detail::ToPhys(m_handle));
}

int64_t PrFile::GetSize()
{
	int64_t size = PHYSFS_fileLength(Detail::ToPhys(m_handle));
	if (size < 0)
		Detail::PrintPhysError();

	return size;
}

FileStats PrFile::GetStat()
{
	PHYSFS_Stat physStat;
	if (!PHYSFS_stat(m_path.c_str(), &physStat))
	{
		Detail::PrintPhysError();
		return FileStats{};
	}

	return Detail::ToFileStats(physStat);
}
