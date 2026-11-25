#pragma once

#include "PrKey.h"
#include "PrMouseButton.h"
#include "PrKeyState.h"

#include "Core/Events/InputEvents.h"
#include "Core/Math/Math.h"
#include "Core/Utils/ISystem.h" 

#include <bitset>

namespace PrCore {

	class InputManager : public Utils::ISystem {
	public:
		// Count is not reliable as we have invalid button in the middle, but this should not be a problem
		static constexpr size_t KeyCount    = static_cast<size_t>(PrKey::COUNT);
		static constexpr size_t ButtonCount = static_cast<size_t>(PrMouseButton::COUNT);

		InputManager();
		~InputManager();

		bool IsKeyPressed(PrKey p_key) const;
		bool IsKeyReleased(PrKey p_key) const;
		bool IsKeyHold(PrKey p_key) const;

		bool IsButtonPressed(PrMouseButton p_button) const;
		bool IsButtonReleased(PrMouseButton p_button) const;
		bool IsButtonHold(PrMouseButton p_button) const;

		bool IsAnyKeyPressed() const;
		bool IsAnyKeyHold() const;
		bool IsAnyButtonPressed() const;
		bool IsAnyButtonHold() const;

		double     GetMouseScrollY() const;
		double     GetMouseScrollX() const;
		double     GetMouseX() const;
		double     GetMouseY() const;
		Math::vec2 GetMousePosition() const;
		Math::vec2 GetMouseDelta() const;

		void ResetFlags();

	private:
		void OnKeyPressed(const KeyPressedEvent& p_event);
		void OnKeyReleased(const KeyReleasedEvent& p_event);

		void OnMouseButtonPressed(const MouseButtonPressedEvent& p_event);
		void OnMouseButtonReleased(const MouseButtonReleasedEvent& p_event);

		void OnMouseMoved(const MouseMovedEvent& p_event);
		void OnMouseScroll(const MouseScrollEvent& p_event);

		std::bitset<KeyCount> m_keyDown;
		std::bitset<KeyCount> m_keyPressed;
		std::bitset<KeyCount> m_keyReleased;

		std::bitset<ButtonCount> m_buttonDown;
		std::bitset<ButtonCount> m_buttonPressed;
		std::bitset<ButtonCount> m_buttonReleased;

		double m_mouseXPos     = 0.0;
		double m_mouseYPos     = 0.0;
		double m_prevMouseXPos = 0.0;
		double m_prevMouseYPos = 0.0;
		bool   m_hasMousePos   = false;

		double m_mouseScrollX = 0.0;
		double m_mouseScrollY = 0.0;
	};
}

