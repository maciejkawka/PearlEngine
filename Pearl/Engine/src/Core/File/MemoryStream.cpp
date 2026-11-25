#include"Core/Common/pearl_pch.h"

#include"Core/File/MemoryStream.h"

using namespace PrCore;

MemoryStream::MemoryStream(void* p_data, size_t p_size) :
	DataStream(),
	m_pointerPos(0)
{
	m_data = static_cast<unsigned char*>(p_data);
	m_size = p_size;
}

MemoryStream::MemoryStream(void* p_data, size_t p_size, const std::string& p_name, DataAccess p_dataAccess) :
	DataStream(p_name, p_dataAccess),
	m_pointerPos(0)
{
	m_data = static_cast<unsigned char*>(p_data);
	m_size = p_size;

}

MemoryStream::MemoryStream(void* p_data, size_t p_size, DataAccess p_dataAccess) :
	DataStream(p_dataAccess),
	m_pointerPos(0)
{
	m_data = static_cast<unsigned char*>(p_data);
	m_size = p_size;

}

MemoryStream::MemoryStream(const std::string& p_name, size_t p_size, DataAccess p_dataAccess) :
	DataStream(p_name, p_dataAccess),
	m_pointerPos(0)
{
	m_size = p_size;
	m_autoDelete = true;
	m_data = new unsigned char[m_size];
}

MemoryStream::~MemoryStream()
{
	Close(m_autoDelete);
}

size_t MemoryStream::Read(void* p_data, size_t p_size)
{
	if (m_data == nullptr)
		return 0;

	if (m_dataAccess == DataAccess::Write)
	{
		PRLOG_WARN("File {0} cannot be read", m_name);
		return m_pointerPos;
	}

	const size_t remaining = m_size - m_pointerPos;
	if (p_size == 0 || p_size > remaining)
		p_size = remaining;

	std::memcpy(p_data, m_data + m_pointerPos, p_size);
	m_pointerPos += p_size;

	return m_pointerPos;
}

size_t MemoryStream::Write(const void* p_data, size_t p_size)
{
	if (m_data == nullptr)
		return 0;

	if (m_dataAccess == DataAccess::Read)
	{
		PRLOG_WARN("File {0} cannot be write", m_name);
		return m_pointerPos;
	}

	if (p_size > m_size - m_pointerPos)
		return m_pointerPos;

	std::memcpy(m_data + m_pointerPos, p_data, p_size);
	m_pointerPos += p_size;

	return m_pointerPos;
}

void MemoryStream::Clear()
{
	if (m_data == nullptr)
		return;
	if (m_dataAccess == DataAccess::Read)
		return;

	std::memset(m_data, 0, m_size);
}

void MemoryStream::Close(bool p_deleteStream)
{
	if (m_data == nullptr)
		return;

	if (p_deleteStream)
		delete[] m_data;

	m_data = nullptr;
	m_size = 0;
	m_pointerPos = 0;
}

std::string MemoryStream::GetLine(size_t p_dataSize, char delim)
{
	if (m_data == nullptr || m_pointerPos >= m_size)
		return std::string();

	const size_t remaining = m_size - m_pointerPos;
	if (p_dataSize > remaining)
		p_dataSize = remaining;

	const char* begin = reinterpret_cast<const char*>(m_data + m_pointerPos);
	const void* foundChar = std::memchr(begin, static_cast<int>(static_cast<unsigned char>(delim)), p_dataSize);

	if (foundChar)
	{
		const size_t lineSize = static_cast<const char*>(foundChar) - begin;
		// Consume the delimiter as well
		m_pointerPos += lineSize + 1;
		return std::string(begin, lineSize);
	}

	m_pointerPos += p_dataSize;
	return std::string(begin, p_dataSize);
}

int MemoryStream::Peek()
{
	if (m_data == nullptr)
		return INT_MAX;

	if (m_pointerPos >= m_size)
		return INT_MAX;

	return static_cast<int>(m_data[m_pointerPos]);
}

bool MemoryStream::End()
{
	return m_pointerPos == m_size;
}

void MemoryStream::Seek(size_t p_newPosition)
{
	if (m_data == nullptr)
		return;

	if (p_newPosition > m_size)
		return;

	m_pointerPos = p_newPosition;
}

size_t MemoryStream::Tell()
{
	return m_pointerPos;
}


