#include"Core/Common/pearl_pch.h"

#include"Core/File/FileSystem.h"
#include"Core/File/ConfigFile.h"

using namespace PrCore;

bool ConfigFile::OpenFromFile(std::string_view p_filePath)
{
	auto file = PrSystems::Get<FileSystem>()->OpenFileWrapper(p_filePath);
	if (file == nullptr)
		return false;

	const int64_t fileSize = file->GetSize();
	if (fileSize <= 0)
	{
		PRLOG_ERROR("Config file {0} is empty or its size cannot be read", p_filePath);
		return false;
	}

	std::vector<uint8_t> data(static_cast<size_t>(fileSize));
	const size_t readBytes = file->Read(data.data(), data.size());
	if (readBytes != data.size())
	{
		PRLOG_ERROR("Cannot read config file {0}, read {1} of {2} bytes", p_filePath, readBytes, data.size());
		return false;
	}

	auto json = Utils::JSON::json::parse(data, nullptr, false);
	if (json.is_discarded())
	{
		PRLOG_ERROR("Config file {0} is not a valid JSON", p_filePath);
		return false;
	}

	m_jsonFile = std::move(json);
	m_filePath = p_filePath;
	return true;
}

bool ConfigFile::SaveToFile(std::string_view p_filePath)
{
	auto pFileSystem = PrSystems::Get<FileSystem>();
	auto file = pFileSystem->FileOpen(p_filePath, FileOpenMode::Write);
	if (file == nullptr)
		return false;

	m_filePath = p_filePath;
	const std::string dumpJson = m_jsonFile.dump(4);
	const size_t writtenBytes = pFileSystem->FileWrite(file, dumpJson.data(), dumpJson.size());
	pFileSystem->FileClose(file);

	if (writtenBytes != dumpJson.size())
	{
		PRLOG_ERROR("Cannot write config file {0}", p_filePath);
		return false;
	}

	return true;
}
