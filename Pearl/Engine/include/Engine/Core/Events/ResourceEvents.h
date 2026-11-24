#pragma once

#include "Core/Resources/IResource.h"

#include <string>

namespace PrCore {

	struct ResourceLoadedEvent {
		ResourceID  id;
		std::string path;
	};

	struct ResourceUnloadedEvent {
		ResourceID  id;
		std::string path;
	};

	struct ResourceCorruptedEvent {
		ResourceID  id;
		std::string path;
	};

	struct CacheMissEvent {
		ResourceID  id;
		std::string path;
	};

	struct BudgetExceededEvent {
		ResourceID  id;
		std::string path;
		size_t      usage;
		size_t      budget;
	};
}
