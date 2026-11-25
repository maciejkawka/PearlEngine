#pragma once
#include <string>
#include <string_view>

#include "Core/Utils/JSONParser.h"

namespace PrCore {

	class ConfigFile {
	public:
		ConfigFile() = default;
		~ConfigFile() = default;

		bool SaveToFile(std::string_view p_filePath);
		bool OpenFromFile(std::string_view p_filePath);

		std::string_view GetFilePath() const { return m_filePath; }

		bool HasSetting(const std::string& p_settingName) const
		{
			return m_jsonFile.is_object() && m_jsonFile.contains(p_settingName);
		}

		template<typename T>
		void SetSetting(const std::string& p_settingName, T settingValue)
		{
			m_jsonFile[p_settingName] = settingValue;
		}

		// Returns default constructed T if the setting is missing or has incompatible type
		template<typename T = int>
		T GetSetting(const std::string& p_settingName) const
		{
			T value{};
			GetSetting(p_settingName, value);
			return value;
		}

		// Leaves p_value unchanged if the setting is missing or has incompatible type
		template<typename T>
		void GetSetting(const std::string& p_settingName, T& p_value) const
		{
			if (!HasSetting(p_settingName))
				return;

			p_value = m_jsonFile.at(p_settingName).get<T>();
		}

		//Can return only int
		int operator[](const std::string& p_settingName) const
		{
			return GetSetting<int>(p_settingName);
		}

	private:
		Utils::JSON::json  m_jsonFile;
		std::string        m_filePath;
	};

	template<>
	inline void ConfigFile::GetSetting<PrCore::Math::vec2>(const std::string& p_settingName, PrCore::Math::vec2& p_value) const
	{
		if (!HasSetting(p_settingName))
			return;

		p_value = PrCore::Utils::JSONParser::ToVec2(m_jsonFile.at(p_settingName));
	}

	template<>
	inline void ConfigFile::GetSetting<PrCore::Math::vec4>(const std::string& p_settingName, PrCore::Math::vec4& p_value) const
	{
		if (!HasSetting(p_settingName))
			return;

		p_value = PrCore::Utils::JSONParser::ToVec4(m_jsonFile.at(p_settingName));
	}

	template<>
	inline void ConfigFile::GetSetting<PrCore::Math::vec3>(const std::string& p_settingName, PrCore::Math::vec3& p_value) const
	{
		if (!HasSetting(p_settingName))
			return;

		p_value = PrCore::Utils::JSONParser::ToVec3(m_jsonFile.at(p_settingName));
	}

	template<>
	inline void ConfigFile::GetSetting<PrCore::Math::mat4>(const std::string& p_settingName, PrCore::Math::mat4& p_value) const
	{
		if (!HasSetting(p_settingName))
			return;

		p_value = PrCore::Utils::JSONParser::ToMat4(m_jsonFile.at(p_settingName));
	}

	template<>
	inline void ConfigFile::GetSetting<PrCore::Math::mat3>(const std::string& p_settingName, PrCore::Math::mat3& p_value) const
	{
		if (!HasSetting(p_settingName))
			return;

		p_value = PrCore::Utils::JSONParser::ToMat3(m_jsonFile.at(p_settingName));
	}

#define GET_CONFIG_SETTING_NAME(configVar, settingsName) \
		GetSetting(#settingsName, configVar.settingsName)
}
