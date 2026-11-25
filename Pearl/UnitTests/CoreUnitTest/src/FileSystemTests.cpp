#include "CommonUnitTest/Common/common.h"
#include "CommonUnitTest/Mocking/Core/Logger.h"

#include "Core/File/FileSystem.h"
#include "Core/Utils/ILogger.h"
#include "Core/Utils/StringUtils.h"
#include "Core/Utils/PathUtils.h"
#include "Core/Utils/SystemProvider.h"

#include <algorithm>

using namespace PrCore;

const char* g_unitTestPath = "UnitTests";
const char* g_subUnitTestPath = "UnitTests/SubFolder";

class FileSystemTest : public ::testing::Test {
public:
	// Mount test data, see PrepareMountDirs
	static constexpr const char* s_fileName   = "text.txt";
	static constexpr const char* s_engine     = "EnginePath";
	static constexpr const char* s_engineText = "This is Engine Text";
	static constexpr const char* s_game       = "GamePath";
	static constexpr const char* s_gameText   = "This is Game Text";

	static void SetUpTestSuite()
	{
		//Register
		PrSystems::Register<PrCore::Utils::ILogger, Mock::MockLogger>();
		PrSystems::Register<FileSystem>();

		// Create UnitTests files
		auto fileSystem = PrSystems::Get<FileSystem>();
		auto exePath = fileSystem->GetExecutablePath();
		fileSystem->SetWriteDir(exePath);
		fileSystem->MountDir(exePath);

		fileSystem->CreateDir(g_unitTestPath);
		fileSystem->CreateDir(g_subUnitTestPath);
		for (int i = 0; i < 10; i++)
		{
			{
				auto path = PrCore::PathUtils::MakePath(g_unitTestPath, PrCore::StringUtils::ToString(i));
				FileHandle handle = fileSystem->FileOpen(path, FileOpenMode::Write);
				const char* text = "Test Text";
				fileSystem->FileWrite(handle, text, strlen(text));
				fileSystem->FileClose(handle);

				EXPECT_TRUE(fileSystem->FileExist(path));
			}

			{
				auto path = PrCore::PathUtils::MakePath(g_subUnitTestPath, PrCore::StringUtils::ToString(i * 10));
				FileHandle handle = fileSystem->FileOpen(path, FileOpenMode::Write);
				const char* text = "Test Text";
				fileSystem->FileWrite(handle, text, strlen(text));
				fileSystem->FileClose(handle);

				EXPECT_TRUE(fileSystem->FileExist(path));
			}
		}
	}

	static void TearDownTestSuite()
	{
		// Delete UnitTests files
		auto fileSystem = PrSystems::Get<FileSystem>();
		for (int i = 0; i < 10; i++)
		{
			{
				auto path = PrCore::PathUtils::MakePath(g_unitTestPath, PrCore::StringUtils::ToString(i));
				fileSystem->FileDelete(path);

				EXPECT_FALSE(fileSystem->FileExist(path));
			}

			{
				auto path = PrCore::PathUtils::MakePath(g_subUnitTestPath, PrCore::StringUtils::ToString(i * 10));
				fileSystem->FileDelete(path);

				EXPECT_FALSE(fileSystem->FileExist(path));
			}
		}
		fileSystem->DeleteDir(g_subUnitTestPath);
		fileSystem->DeleteDir(g_unitTestPath);

		PrSystems::Unregister<FileSystem>();
		PrSystems::Unregister<PrCore::Utils::ILogger>();
	}

	void SetUp() override
	{
		m_log = static_cast<Mock::MockLogger*>(PrSystems::Get<Utils::ILogger>());
		::testing::Mock::VerifyAndClearExpectations(m_log);

		m_fileSystem = PrSystems::Get<FileSystem>();
		m_exePath = std::string(m_fileSystem->GetExecutablePath());
		m_enginePath = PrCore::PathUtils::MakePath(m_exePath, s_engine);
		m_gamePath = PrCore::PathUtils::MakePath(m_exePath, s_game);
	}

	void TearDown() override
	{
		if (m_mountDirsPrepared)
			CleanupMountDirs();
	}

	// Creates Engine and Game dirs with the same file inside and unmounts the exe dir,
	// so only the explicitly mounted directories are visible. Reverted in TearDown
	void PrepareMountDirs()
	{
		m_mountDirsPrepared = true;
		EXPECT_TRUE(m_fileSystem->CreateDir(s_engine));
		EXPECT_TRUE(m_fileSystem->CreateDir(s_game));
		WriteWholeFile(PrCore::PathUtils::MakePath(s_engine, s_fileName), s_engineText);
		WriteWholeFile(PrCore::PathUtils::MakePath(s_game, s_fileName), s_gameText);

		EXPECT_TRUE(m_fileSystem->UnmountDir(m_exePath));
	}

	bool IsMounted(std::string_view p_path) const
	{
		auto mountPaths = m_fileSystem->GetMountPaths();
		return std::find(mountPaths.begin(), mountPaths.end(), p_path) != mountPaths.end();
	}

	std::string ReadWholeFile(std::string_view p_path) const
	{
		auto file = m_fileSystem->OpenFileWrapper(p_path);
		if (!file)
			return {};

		std::string content(file->GetSize(), '\0');
		size_t readBytes = file->Read(content.data(), content.size());
		content.resize(readBytes);
		return content;
	}

	void WriteWholeFile(std::string_view p_path, std::string_view p_content, FileOpenMode p_mode = FileOpenMode::Write) const
	{
		auto handle = m_fileSystem->FileOpen(p_path, p_mode);
		EXPECT_TRUE(handle);
		EXPECT_EQ(m_fileSystem->FileWrite(handle, p_content.data(), p_content.size()), p_content.size());
		EXPECT_TRUE(m_fileSystem->FileClose(handle));
	}

	FileSystem*       m_fileSystem = nullptr;
	Mock::MockLogger* m_log = nullptr;

	std::string m_exePath;
	std::string m_enginePath;
	std::string m_gamePath;

private:
	void CleanupMountDirs()
	{
		// Unmount whatever the test left behind
		if (IsMounted(m_enginePath))
			EXPECT_TRUE(m_fileSystem->UnmountDir(m_enginePath));
		if (IsMounted(m_gamePath))
			EXPECT_TRUE(m_fileSystem->UnmountDir(m_gamePath));
		if (!IsMounted(m_exePath))
			EXPECT_TRUE(m_fileSystem->MountDir(m_exePath));

		EXPECT_TRUE(m_fileSystem->FileDelete(PrCore::PathUtils::MakePath(s_engine, s_fileName)));
		EXPECT_TRUE(m_fileSystem->FileDelete(PrCore::PathUtils::MakePath(s_game, s_fileName)));
		EXPECT_TRUE(m_fileSystem->DeleteDir(s_engine));
		EXPECT_TRUE(m_fileSystem->DeleteDir(s_game));

		m_mountDirsPrepared = false;
	}

	bool m_mountDirsPrepared = false;
};

TEST_F(FileSystemTest, FileRead)
{
	auto handle = m_fileSystem->FileOpen(PrCore::PathUtils::MakePath(g_unitTestPath, PrCore::StringUtils::ToString(0)), FileOpenMode::Read);
	EXPECT_TRUE(handle);

	int size = m_fileSystem->FileSize(handle);
	EXPECT_EQ(size, 9);

	bool EoF = m_fileSystem->FileEOF(handle);
	EXPECT_TRUE(EoF == false);

	char* buffer = new char[size];
	m_fileSystem->FileRead(handle, buffer, size);
	std::string compStr{ buffer, (size_t)size };
	EXPECT_TRUE(compStr == "Test Text");
	delete[] buffer;

	EoF = m_fileSystem->FileEOF(handle);
	EXPECT_TRUE(EoF);

	m_fileSystem->FileSeek(handle, 5);
	int pos = m_fileSystem->FileTell(handle);
	EXPECT_EQ(pos, 5);

	char symbol;
	m_fileSystem->FileRead(handle, &symbol, 1);
	EXPECT_EQ(symbol, 'T');

	m_fileSystem->FileSeek(handle, 20);
	pos = m_fileSystem->FileTell(handle);
	EXPECT_EQ(pos, 20);

	auto stat = m_fileSystem->GetStat(PrCore::PathUtils::MakePath(g_unitTestPath, PrCore::StringUtils::ToString(0)));
	EXPECT_EQ(stat.fileSize, size);
	EXPECT_FALSE(stat.readOnly);
	EXPECT_EQ(stat.type, FileType::RegularFile);

	m_fileSystem->FileClose(handle);
}

TEST_F(FileSystemTest, FileWrapper)
{
	auto file = m_fileSystem->OpenFileWrapper(PrCore::PathUtils::MakePath(g_unitTestPath, PrCore::StringUtils::ToString(0)));
	EXPECT_TRUE(file);

	int size = file->GetSize();
	EXPECT_EQ(size, 9);

	bool EoF = file->IsEof();
	EXPECT_FALSE(EoF);

	char* buffer = new char[size];
	file->Read(buffer, size);
	std::string compStr{ buffer, (size_t)size };
	EXPECT_TRUE(compStr == "Test Text");
	delete[] buffer;

	EoF = file->IsEof();
	EXPECT_TRUE(EoF);

	file->Seek(5);
	int pos = file->Tell();
	EXPECT_EQ(pos, 5);

	char symbol;
	file->Read(&symbol, 1);
	EXPECT_EQ(symbol, 'T');

	file->Seek(20);
	pos = file->Tell();
	EXPECT_EQ(pos, 20);

	auto path = file->GetPath();
	EXPECT_STRCASEEQ(path.data(), PrCore::PathUtils::MakePath(g_unitTestPath, PrCore::StringUtils::ToString(0)).data());

	auto stat = file->GetStat();
	EXPECT_EQ(stat.fileSize, size);
	EXPECT_FALSE(stat.readOnly);
	EXPECT_EQ(stat.type, FileType::RegularFile);
}

TEST_F(FileSystemTest, SystemFeatures)
{
	// Check file
	auto filePath = PrCore::PathUtils::MakePath(g_unitTestPath, PrCore::StringUtils::ToString(5));
	auto wrongFilePath = PrCore::PathUtils::MakePath(g_unitTestPath, PrCore::StringUtils::ToString(20));
	{
		bool fileExist = m_fileSystem->FileExist(filePath);
		EXPECT_TRUE(fileExist);
		fileExist = m_fileSystem->FileExist(wrongFilePath);
		EXPECT_FALSE(fileExist);

		bool isFile = m_fileSystem->IsFile(filePath);
		EXPECT_TRUE(isFile);
		bool isDir = m_fileSystem->IsDir(filePath);
		EXPECT_FALSE(isDir);
	}

	// Check directory
	{
		bool isDir = m_fileSystem->IsDir(g_unitTestPath);
		EXPECT_TRUE(isDir);
		isDir = m_fileSystem->IsDir(PrCore::PathUtils::MakePath(g_unitTestPath, ""));
		EXPECT_TRUE(isDir);
		bool isFile = m_fileSystem->IsFile(g_unitTestPath);
		EXPECT_FALSE(isFile);
	}

	// Enumerate files and directories
	{
		auto files = m_fileSystem->EnumerateFiles(g_unitTestPath);
		int i = 0;
		for(auto file : files)
		{
			if (m_fileSystem->IsFile(PrCore::PathUtils::MakePath(g_unitTestPath, file)))
			{
				auto expectedFileName = PrCore::StringUtils::ToString(i);
				EXPECT_TRUE(file == expectedFileName);
				i++;
			}
		}

		files = m_fileSystem->EnumerateFiles(g_subUnitTestPath);
		i = 0;
		for (auto file : files)
		{
			if (m_fileSystem->IsFile(PrCore::PathUtils::MakePath(g_subUnitTestPath, file)))
			{
				auto expectedFileName = PrCore::StringUtils::ToString(i * 10);
				EXPECT_TRUE(file == expectedFileName);
				i++;
			}
		}
	}
}

TEST_F(FileSystemTest, BufferedWrite)
{
	auto filePath = PrCore::PathUtils::MakePath(g_unitTestPath, "BufferedWrite.txt");
	auto writeHandle = m_fileSystem->FileOpen(filePath, Write);
	auto readHandle = m_fileSystem->FileOpen(filePath, Read);

	// Write to file only on flush
	{
		m_fileSystem->FileSetBuffer(writeHandle, 50);
		m_fileSystem->FileWrite(writeHandle, "FirstLine\n", 10);
		m_fileSystem->FileWrite(writeHandle, "SecondLine\n", 11);

		char* buffer = new char[50];
		std::memset(buffer, 0, 50);

		m_fileSystem->FileRead(readHandle, buffer, 21);
		EXPECT_STRCASEEQ(buffer, "");

		m_fileSystem->FileFlush(writeHandle);

		m_fileSystem->FileRead(readHandle, buffer, 21);
		EXPECT_STRCASEEQ(buffer, "FirstLine\nSecondLine\n");

		// The second buffered write
		m_fileSystem->FileWrite(writeHandle, "ThirdLine\n", 10);
		m_fileSystem->FileWrite(writeHandle, "ForthLine\n", 10);

		m_fileSystem->FileRead(readHandle, buffer, 21);
		EXPECT_STRCASEEQ(buffer, "FirstLine\nSecondLine\n");

		m_fileSystem->FileFlush(writeHandle);
		m_fileSystem->FileSeek(readHandle, 0);
		m_fileSystem->FileRead(readHandle, buffer, 41);
		EXPECT_STRCASEEQ(buffer, "FirstLine\nSecondLine\nThirdLine\nForthLine\n");
	}

	m_fileSystem->FileClose(writeHandle);
	m_fileSystem->FileClose(readHandle);
	m_fileSystem->FileDelete(filePath);
}

TEST_F(FileSystemTest, MountPriority)
{
	PrepareMountDirs();

	// Mount Engine -> Game, Game wins
	{
		EXPECT_TRUE(m_fileSystem->MountDir(m_enginePath));
		EXPECT_TRUE(m_fileSystem->MountDir(m_gamePath));

		EXPECT_EQ(ReadWholeFile(s_fileName), s_gameText);

		EXPECT_TRUE(m_fileSystem->UnmountDir(m_enginePath));
		EXPECT_TRUE(m_fileSystem->UnmountDir(m_gamePath));
	}

	// Mount Game -> Engine, Engine wins
	{
		EXPECT_TRUE(m_fileSystem->MountDir(m_gamePath));
		EXPECT_TRUE(m_fileSystem->MountDir(m_enginePath));

		EXPECT_EQ(ReadWholeFile(s_fileName), s_engineText);

		EXPECT_TRUE(m_fileSystem->UnmountDir(m_enginePath));
		EXPECT_TRUE(m_fileSystem->UnmountDir(m_gamePath));
	}

	// Mount Game Only
	{
		EXPECT_TRUE(m_fileSystem->MountDir(m_gamePath));

		EXPECT_EQ(ReadWholeFile(s_fileName), s_gameText);

		EXPECT_TRUE(m_fileSystem->UnmountDir(m_gamePath));
	}

	// Nothing mounted, file is not visible, errors called
	{
		EXPECT_CALL(*m_log, Error).Times(2);
		EXPECT_TRUE(m_fileSystem->GetMountPaths().empty());
		EXPECT_FALSE(m_fileSystem->FileExist(s_fileName));		
		EXPECT_FALSE(m_fileSystem->OpenFileWrapper(s_fileName));
	}
}

TEST_F(FileSystemTest, MountAppend)
{
	PrepareMountDirs();

	// Appended directory goes to the end of the search path, so it has the lowest priority
	EXPECT_TRUE(m_fileSystem->MountDir(m_enginePath));
	EXPECT_TRUE(m_fileSystem->MountDir(m_gamePath, "/", true));

	EXPECT_EQ(ReadWholeFile(s_fileName), s_engineText);

	// After removing the higher priority dir the appended one is visible
	EXPECT_TRUE(m_fileSystem->UnmountDir(m_enginePath));
	EXPECT_EQ(ReadWholeFile(s_fileName), s_gameText);
}

TEST_F(FileSystemTest, MountPoint)
{
	PrepareMountDirs();

	EXPECT_TRUE(m_fileSystem->MountDir(m_enginePath, "Engine"));
	EXPECT_TRUE(m_fileSystem->MountDir(m_gamePath, "Game"));

	// Both files are visible under their own mount point, nothing at the root
	EXPECT_EQ(ReadWholeFile(PrCore::PathUtils::MakePath("Engine", s_fileName)), s_engineText);
	EXPECT_EQ(ReadWholeFile(PrCore::PathUtils::MakePath("Game", s_fileName)), s_gameText);
	EXPECT_FALSE(m_fileSystem->FileExist(s_fileName));

	EXPECT_TRUE(m_fileSystem->IsDir("Engine"));
	EXPECT_TRUE(m_fileSystem->IsDir("Game"));
}

TEST_F(FileSystemTest, GetMountPaths)
{
	PrepareMountDirs();

	EXPECT_TRUE(m_fileSystem->MountDir(m_enginePath));
	EXPECT_TRUE(m_fileSystem->MountDir(m_gamePath, "/", true));

	auto mountPaths = m_fileSystem->GetMountPaths();
	ASSERT_EQ(mountPaths.size(), 2);
	// Search path order, prepended engine first and appended game last
	EXPECT_EQ(mountPaths[0], m_enginePath);
	EXPECT_EQ(mountPaths[1], m_gamePath);

	EXPECT_TRUE(m_fileSystem->UnmountDir(m_enginePath));
	mountPaths = m_fileSystem->GetMountPaths();
	ASSERT_EQ(mountPaths.size(), 1);
	EXPECT_EQ(mountPaths[0], m_gamePath);
}

TEST_F(FileSystemTest, UnmountNotMounted)
{
	PrepareMountDirs();

	EXPECT_CALL(*m_log, Error).Times(2);
	EXPECT_FALSE(m_fileSystem->UnmountDir(m_enginePath));
	EXPECT_FALSE(m_fileSystem->UnmountDir("NotExistingDir"));
}

TEST_F(FileSystemTest, MountNotExisting)
{
	PrepareMountDirs();

	EXPECT_CALL(*m_log, Error).Times(1);
	EXPECT_FALSE(m_fileSystem->MountDir(PrCore::PathUtils::MakePath(m_exePath, "NotExistingDir")));
}

TEST_F(FileSystemTest, WriteDir)
{
	// Set in the SetUpTestSuite
	EXPECT_EQ(m_fileSystem->GetWriteDir(), m_exePath);
	EXPECT_FALSE(m_exePath.empty());
}

TEST_F(FileSystemTest, DirectoryLifetime)
{
	const std::string dirPath = PrCore::PathUtils::MakePath(g_unitTestPath, "DirLifetime");
	const std::string nestedPath = PrCore::PathUtils::MakePath(dirPath, "Nested");
	const std::string filePath = PrCore::PathUtils::MakePath(nestedPath, "File.txt");

	EXPECT_FALSE(m_fileSystem->IsDir(dirPath));

	// Creates the whole chain of directories
	EXPECT_TRUE(m_fileSystem->CreateDir(nestedPath));
	EXPECT_TRUE(m_fileSystem->IsDir(dirPath));
	EXPECT_TRUE(m_fileSystem->IsDir(nestedPath));
	EXPECT_TRUE(m_fileSystem->FileExist(nestedPath));
	EXPECT_FALSE(m_fileSystem->IsFile(nestedPath));

	auto stat = m_fileSystem->GetStat(nestedPath);
	EXPECT_EQ(stat.type, FileType::Directory);

	// Non empty directory cannot be deleted
	WriteWholeFile(filePath, "Text");
	EXPECT_CALL(*m_log, Error).Times(1);
	EXPECT_FALSE(m_fileSystem->DeleteDir(nestedPath));

	EXPECT_TRUE(m_fileSystem->IsDir(nestedPath));

	EXPECT_TRUE(m_fileSystem->FileDelete(filePath));
	EXPECT_TRUE(m_fileSystem->DeleteDir(nestedPath));
	EXPECT_TRUE(m_fileSystem->DeleteDir(dirPath));
	EXPECT_FALSE(m_fileSystem->IsDir(dirPath));
	EXPECT_FALSE(m_fileSystem->FileExist(dirPath));
}

TEST_F(FileSystemTest, NotExistingFile)
{
	const std::string filePath = PrCore::PathUtils::MakePath(g_unitTestPath, "NotExisting.txt");

	EXPECT_CALL(*m_log, Error).Times(6);

	EXPECT_FALSE(m_fileSystem->FileExist(filePath));
	EXPECT_FALSE(m_fileSystem->IsFile(filePath));
	EXPECT_FALSE(m_fileSystem->IsDir(filePath));

	EXPECT_EQ(m_fileSystem->FileOpen(filePath, FileOpenMode::Read), nullptr);
	EXPECT_EQ(m_fileSystem->OpenFileWrapper(filePath), nullptr);
	EXPECT_FALSE(m_fileSystem->FileDelete(filePath));
	EXPECT_TRUE(m_fileSystem->EnumerateFiles(filePath).empty());

	// Default stats are returned on failure
	auto stat = m_fileSystem->GetStat(filePath);
	EXPECT_EQ(stat.fileSize, 0);
	EXPECT_EQ(stat.type, FileType::Other);

	EXPECT_FALSE(m_fileSystem->FileClose(nullptr));
}

TEST_F(FileSystemTest, FileWriteModes)
{
	const std::string filePath = PrCore::PathUtils::MakePath(g_unitTestPath, "WriteModes.txt");

	// Append creates the file if it does not exist
	WriteWholeFile(filePath, "First", FileOpenMode::Append);
	EXPECT_EQ(ReadWholeFile(filePath), "First");

	WriteWholeFile(filePath, "Second", FileOpenMode::Append);
	EXPECT_EQ(ReadWholeFile(filePath), "FirstSecond");

	// Write truncates the file
	WriteWholeFile(filePath, "Third", FileOpenMode::Write);
	EXPECT_EQ(ReadWholeFile(filePath), "Third");
	EXPECT_EQ(m_fileSystem->GetStat(filePath).fileSize, 5);

	EXPECT_TRUE(m_fileSystem->FileDelete(filePath));
	EXPECT_FALSE(m_fileSystem->FileExist(filePath));
}

TEST_F(FileSystemTest, StringViewPaths)
{
	// Paths given as different null terminated sources must resolve to the same file
	const std::string ownedPath = PrCore::PathUtils::MakePath(g_unitTestPath, "0");
	const std::string_view viewPath = ownedPath;
	const char* literalPath = "UnitTests/0";

	EXPECT_TRUE(m_fileSystem->FileExist(ownedPath));
	EXPECT_TRUE(m_fileSystem->FileExist(viewPath));
	EXPECT_TRUE(m_fileSystem->FileExist(literalPath));

	EXPECT_EQ(ReadWholeFile(viewPath), "Test Text");
	EXPECT_EQ(ReadWholeFile(literalPath), "Test Text");
}

TEST_F(FileSystemTest, EnumerateRoot)
{
	// Default enumerates the root of the search path, exe dir is mounted there
	auto files = m_fileSystem->EnumerateFiles();
	EXPECT_NE(std::find(files.begin(), files.end(), std::string(g_unitTestPath)), files.end());

	// Sub folder is listed as an entry of the parent directory
	files = m_fileSystem->EnumerateFiles(g_unitTestPath);
	EXPECT_NE(std::find(files.begin(), files.end(), std::string("SubFolder")), files.end());
	EXPECT_EQ(files.size(), 11);
}
