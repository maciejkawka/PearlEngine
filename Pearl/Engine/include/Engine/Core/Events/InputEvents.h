#pragma once

#include "Core/Input/PrKey.h"
#include "Core/Input/PrKeyState.h"
#include "Core/Input/PrMouseButton.h"

namespace PrCore {

	struct KeyPressedEvent {
		PrKey key;
	};

	struct KeyReleasedEvent {
		PrKey key;
	};

	struct MouseButtonPressedEvent {
		PrMouseButton button;
	};

	struct MouseButtonReleasedEvent {
		PrMouseButton button;
	};

	struct MouseMovedEvent {
		double xPos;
		double yPos;
	};

	struct MouseScrollEvent {
		double xOffset;
		double yOffset;
	};
}
