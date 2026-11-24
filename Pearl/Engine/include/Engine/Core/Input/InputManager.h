#pragma once

#include "PrKey.h"
#include "PrMouseButton.h"
#include "PrKeyState.h"

#include "Core/Events/InputEvents.h"
#include "Core/Math/Math.h"
#include "Core/Utils/SystemProvider.h"

#include <unordered_map>

namespace PrCore {

	class InputManager : public Utils::ISystem {

		typedef std::unordered_map<PrKey, PrInputState>				KeyStateMap;
		typedef std::unordered_map<PrKey, bool>						KeyHoldMap;
		typedef std::unordered_map<PrMouseButton, PrInputState>		ButtonStateMap;
		typedef std::unordered_map<PrMouseButton, bool>				ButtonHoldMap;

	public:
		InputManager();
		~InputManager();

		bool IsKeyPressed(PrKey p_key) const;
		bool IsKeyReleased(PrKey p_key) const;
		bool IsKeyHold(PrKey p_key) const;

		bool IsButtonPressed(PrMouseButton p_key) const;
		bool IsButtonReleased(PrMouseButton p_key) const;
		bool IsButtonHold(PrMouseButton p_key) const;

		bool IsAnyKeyPressed() const;
		bool IsAnyKeyHold() const;

		double GetMouseScroll() const;
		double GetMouseX() const;
		double GetMouseY() const;
		Math::vec2 GetMousePosition() const;

		void ResetFlags();

	private:
		void OnKeyPressed(const KeyPressedEvent& p_event);
		void OnKeyReleased(const KeyReleasedEvent& p_event);

		void OnMouseButtonPressed(const MouseButtonPressedEvent& p_event);
		void OnMouseButtonReleased(const MouseButtonReleasedEvent& p_event);

		void OnMouseMoved(const MouseMovedEvent& p_event);
		void OnMouseScroll(const MouseScrollEvent& p_event);

		KeyStateMap s_keyState;
		KeyHoldMap s_keyHold;
		ButtonStateMap s_buttonState;
		ButtonHoldMap s_buttonHold;

		double s_mouseXPos;
		double s_mouseYPos;
		double s_mouseScroll;

		bool s_anyPressed;
		bool s_anyHold;
	};
}