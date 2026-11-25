#pragma once

#include <memory>
#include <string>
#include <string_view>

namespace PrCore {

	using FileHandle = void*;

	enum class FileType
	{
		RegularFile,
		Directory,
		Symlink,
		Other
	};

	struct FileStats
	{
		int64_t fileSize = 0;
		int64_t modTime = 0;
		int64_t createTime = 0;
		int64_t accessTime = 0;

		FileType type = FileType::Other;
		bool readOnly = false;
	};

	// Read only RAII wrapper over the file handle, closes the handle on destruction
	class PrFile {
	public:
		PrFile(FileHandle p_handle, std::string_view p_path) :
			m_handle(p_handle),
			m_path(p_path)
		{}

		~PrFile();

		// Owns the handle, copying would double close it
		PrFile(const PrFile&) = delete;
		PrFile& operator=(const PrFile&) = delete;

		int64_t    Read(void* p_buffer, size_t p_length);
		bool       Seek(uint64_t p_pos);
		int64_t    Tell();
		bool       IsEof();

		int64_t   GetSize();
		FileStats GetStat();

		std::string_view GetPath() const { return m_path; }

	private:
		FileHandle  m_handle;
		std::string m_path;
	};
	using PrFilePtr = std::shared_ptr<PrFile>;
}
