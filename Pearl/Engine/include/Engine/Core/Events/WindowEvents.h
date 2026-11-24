#pragma once

#include <cstdint>

namespace PrCore {

	struct WindowCloseEvent {};

	struct WindowResizeEvent {
		uint32_t width;
		uint32_t height;
	};

	struct WindowMinimizeEvent {
		bool minimized;
	};
}
