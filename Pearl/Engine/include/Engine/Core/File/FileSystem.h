#pragma once

#include "FileWrapper.h"

#include "Core/Utils/ISystem.h"

#include <string>
#include <string_view>
#include <vector>

namespace PrCore {

	// Exclusive open modes, these are NOT bit flags and cannot be combined
	enum FileOpenMode : uint8_t
	{
		Append = 0,
		Read   = 1,
		Write  = 2
	};

	class FileSystem : public Utils::ISystem {
	public:
		FileSystem();
		virtual ~FileSystem();

		// Mounts the directory to the search paths.
		// p_appendToPath == false puts it in front of the search path (highest priority),
		// p_appendToPath == true puts it at the end (lowest priority)
		bool MountDir(std::string_view p_path, std::string_view p_mountPoint = "/", bool p_appendToPath = false);

		// Unmounts the directory from the search path
		bool UnmountDir(std::string_view p_path);

		// To be used later, open and close zip archives
		bool OpenArchive(std::string_view p_path, std::string_view p_mountPoint = "/");
		bool CloseArchive(std::string_view p_path);

		// Writing directory is a directory where file system can write files
		bool              SetWriteDir(std::string_view p_path);
		// Returns empty string if write dir is not set
		std::string_view  GetWriteDir();

		std::vector<std::string> GetMountPaths();

		bool     CreateDir(std::string_view p_path);
		bool     DeleteDir(std::string_view p_path);
		bool     IsDir(std::string_view p_path);

		bool     FileDelete(std::string_view p_path);
		bool     FileExist(std::string_view p_path);
		bool     IsFile(std::string_view p_path);

		FileStats                 GetStat(std::string_view p_path);

		// Enumerates files and dirs inside the p_path directory
		std::vector<std::string>  EnumerateFiles(std::string_view p_path = "/");

		// Main Engine Paths
		void              SetEngineRoot(std::string_view p_root) { m_engineRoot = p_root; }
		std::string_view  GetEngineRoot() { return m_engineRoot; }

		void              SetEngineAssetsPath(std::string_view p_assetPath) { m_engineAssets = p_assetPath; }
		std::string_view  GetEngineAssetsPath() { return m_engineAssets; }

		void              SetGameAssetsPath(std::string_view p_assetPath) { m_gameAssets = p_assetPath; }
		std::string_view  GetGameAssetsPath() { return m_gameAssets; }

		// Returns empty string if not available
		std::string_view  GetExecutablePath();

		// Opens read only file handle wrapper to easier read contents, returns nullptr on failure
		PrFilePtr    OpenFileWrapper(std::string_view p_path);

		// Opens write/read file returns handle (nullptr on failure), use below functions to read/write file
		FileHandle   FileOpen(std::string_view p_path, FileOpenMode p_fileOpenMode = FileOpenMode::Read);
		bool         FileClose(FileHandle p_handle);

		int64_t      FileRead(FileHandle p_handle, void* p_buffer, size_t p_length);
		int64_t      FileWrite(FileHandle p_handle, const void* p_buffer, size_t p_length);

		bool         FileSeek(FileHandle p_handle, uint64_t p_pos);
		int64_t      FileTell(FileHandle p_handle);
		int64_t      FileSize(FileHandle p_handle);
		bool         FileEOF(FileHandle p_handle);

		bool         FileSetBuffer(FileHandle p_handle, size_t p_bufferSize);
		bool         FileFlush(FileHandle p_handle);

	private:
		std::string  m_engineRoot;
		std::string  m_engineAssets;
		std::string  m_gameAssets;
	};
}
