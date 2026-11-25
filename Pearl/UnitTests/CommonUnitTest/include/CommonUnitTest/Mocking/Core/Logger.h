#pragma once

#include "CommonUnitTest/Common/common.h"
#include "Core/Utils/ILogger.h"

#include <string>

namespace Mock {

	class MockLogger : public PrCore::Utils::ILogger {
	public:
		MOCK_METHOD(void, Log, (std::string_view), (override));
		MOCK_METHOD(void, Warning, (std::string_view), (override));
		MOCK_METHOD(void, Error, (std::string_view), (override));
	};
}