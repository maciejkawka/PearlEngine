#include"Core/Common/pearl_pch.h"

#include"Core/File/StandardFileStream.h"

using namespace PrCore;

namespace {
	size_t ComputeStreamSize(std::fstream* p_fstream)
	{
		if (p_fstream == nullptr || !p_fstream->is_open())
			return 0;

		p_fstream->seekg(0, std::ios_base::end);
		const auto end = p_fstream->tellg();
		p_fstream->seekg(0, std::ios_base::beg);
		p_fstream->clear();

		return end < 0 ? 0 : static_cast<size_t>(end);
	}
}

StandardFileStream::StandardFileStream(std::fstream* p_fstream) :
	DataStream(),
	m_fileStream(p_fstream),
	m_pointerPos(0)
{
	m_size = ComputeStreamSize(m_fileStream);
}

StandardFileStream::StandardFileStream(std::fstream* p_fstream, const std::string& p_name, DataAccess p_dataAccess) :
	DataStream(p_name, p_dataAccess),
	m_fileStream(p_fstream),
	m_pointerPos(0)
{
	m_size = ComputeStreamSize(m_fileStream);
}

StandardFileStream::StandardFileStream(std::fstream* p_fstream, DataAccess p_dataAccess) :
	DataStream(p_dataAccess),
	m_fileStream(p_fstream),
	m_pointerPos(0)
{
	m_size = ComputeStreamSize(m_fileStream);
}

StandardFileStream::~StandardFileStream()
{
	Close(m_autoDelete);
}

size_t StandardFileStream::Read(void* p_data, size_t p_size)
{
	if (m_fileStream == nullptr)
		return 0;

	if (m_dataAccess == DataAccess::Write)
	{
		PRLOG_WARN("File {0} cannot be read", m_name);
		return m_pointerPos;
	}

	const size_t remaining = m_size > m_pointerPos ? m_size - m_pointerPos : 0;
	if (p_size == 0 || p_size > remaining)
		p_size = remaining;

	m_fileStream->read(static_cast<char*>(p_data), static_cast<std::streamsize>(p_size));
	m_pointerPos += static_cast<size_t>(m_fileStream->gcount());

	if (m_fileStream->fail())
		m_fileStream->clear();

	return m_pointerPos;
}

size_t StandardFileStream::Write(const void* p_data, size_t p_size)
{
	if (m_fileStream == nullptr)
		return 0;

	if (m_dataAccess == DataAccess::Read)
	{
		PRLOG_WARN("File {0} cannot be write", m_name);
		return 0;
	}

	m_fileStream->seekp(static_cast<std::streamoff>(m_pointerPos));
	m_fileStream->write(static_cast<const char*>(p_data), static_cast<std::streamsize>(p_size));
	if (m_fileStream->fail())
	{
		PRLOG_WARN("Cannot write to file {0}", m_name);
		m_fileStream->clear();
		return m_pointerPos;
	}

	m_pointerPos += p_size;
	if (m_size < m_pointerPos)
		m_size = m_pointerPos;

	return m_pointerPos;
}

void StandardFileStream::Clear()
{

}

void StandardFileStream::Close(bool p_deleteStream)
{
	if (m_fileStream == nullptr)
		return;

	if (m_fileStream->is_open())
		m_fileStream->close();

	m_size = 0;
	m_name = "";
	m_pointerPos = 0;

	if (p_deleteStream)
		delete m_fileStream;

	m_fileStream = nullptr;
}

std::string StandardFileStream::GetLine(size_t p_dataSize, char delim)
{
	if (m_fileStream == nullptr || p_dataSize == 0)
		return std::string();

	m_fileStream->seekg(static_cast<std::streamoff>(m_pointerPos));

	std::vector<char> data(p_dataSize + 1, '\0');
	m_fileStream->getline(data.data(), static_cast<std::streamsize>(data.size()), delim);

	const auto extracted = static_cast<size_t>(m_fileStream->gcount());
	m_pointerPos += extracted;

	const bool failed = m_fileStream->fail();
	m_fileStream->clear();

	if (failed && extracted == 0)
		return std::string();

	return std::string(data.data(), std::strlen(data.data()));
}

int StandardFileStream::Peek()
{
	if (m_fileStream == nullptr)
		return EOF;

	m_fileStream->seekg(static_cast<std::streamoff>(m_pointerPos));
	const int value = m_fileStream->peek();
	m_fileStream->clear();
	return value;
}

bool StandardFileStream::End()
{
	return m_pointerPos >= m_size;
}

void StandardFileStream::Seek(size_t p_newPosition)
{
	if (m_fileStream == nullptr)
		return;

	m_fileStream->seekg(static_cast<std::streamoff>(p_newPosition));
	if (m_fileStream->fail() || m_fileStream->bad())
	{
		PRLOG_WARN("File {0} corrupted", m_name);
		m_fileStream->clear();
		m_fileStream->seekg(static_cast<std::streamoff>(m_pointerPos));
	}
	else
		m_pointerPos = p_newPosition;
}

size_t StandardFileStream::Tell()
{
	return m_pointerPos;
}
