#include "Core/Common/pearl_pch.h"

#include "Core/Input/InputManager.h"
#include "Core/Events/EventManager.h"
#include "Core/Events/InputEvents.h"
#include "Core/Utils/SystemProvider.h"

using namespace PrCore;

InputManager::InputManager()
{
	auto events = PrSystems::Get<EventManager>();
	events->Subscribe<&InputManager::OnKeyPressed>(this);
	events->Subscribe<&InputManager::OnKeyReleased>(this);
	events->Subscribe<&InputManager::OnMouseButtonPressed>(this);
	events->Subscribe<&InputManager::OnMouseButtonReleased>(this);
	events->Subscribe<&InputManager::OnMouseMoved>(this);
	events->Subscribe<&InputManager::OnMouseScroll>(this);
}

InputManager::~InputManager()
{
	PrSystems::Get<EventManager>()->UnsubscribeAll(this);
}

bool InputManager::IsKeyPressed(PrKey p_key) const
{
	return m_keyPressed[static_cast<size_t>(p_key)];
}

bool InputManager::IsKeyReleased(PrKey p_key) const
{
	return m_keyReleased[static_cast<size_t>(p_key)];
}

bool InputManager::IsKeyHold(PrKey p_key) const
{
	return m_keyDown[static_cast<size_t>(p_key)];
}

bool InputManager::IsButtonPressed(PrMouseButton p_button) const
{
	return m_buttonPressed[static_cast<size_t>(p_button)];
}

bool InputManager::IsButtonReleased(PrMouseButton p_button) const
{
	return m_buttonReleased[static_cast<size_t>(p_button)];
}

bool InputManager::IsButtonHold(PrMouseButton p_button) const
{
	return m_buttonDown[static_cast<size_t>(p_button)];
}

bool InputManager::IsAnyKeyPressed() const
{
	return m_keyPressed.any();
}

bool InputManager::IsAnyKeyHold() const
{
	return m_keyDown.any();
}

bool InputManager::IsAnyButtonPressed() const
{
	return m_buttonPressed.any();
}

bool InputManager::IsAnyButtonHold() const
{
	return m_buttonDown.any();
}

double InputManager::GetMouseScrollY() const
{
	return m_mouseScrollY;
}

double InputManager::GetMouseScrollX() const
{
	return m_mouseScrollX;
}

double InputManager::GetMouseX() const
{
	return m_mouseXPos;
}

double InputManager::GetMouseY() const
{
	return m_mouseYPos;
}

PrCore::Math::vec2 InputManager::GetMousePosition() const
{
	return Math::vec2(GetMouseX(), GetMouseY());
}

PrCore::Math::vec2 InputManager::GetMouseDelta() const
{
	return Math::vec2(m_mouseXPos - m_prevMouseXPos, m_mouseYPos - m_prevMouseYPos);
}

void InputManager::ResetFlags()
{
	m_keyPressed.reset();
	m_keyReleased.reset();
	m_buttonPressed.reset();
	m_buttonReleased.reset();

	m_mouseScrollX = 0.0;
	m_mouseScrollY = 0.0;

	m_prevMouseXPos = m_mouseXPos;
	m_prevMouseYPos = m_mouseYPos;
}

void InputManager::OnKeyPressed(const KeyPressedEvent& p_event)
{
	m_keyDown[static_cast<size_t>(p_event.key)] = true;
	m_keyPressed[static_cast<size_t>(p_event.key)] = true;
}

void InputManager::OnKeyReleased(const KeyReleasedEvent& p_event)
{
	m_keyDown[static_cast<size_t>(p_event.key)] = false;
	m_keyReleased[static_cast<size_t>(p_event.key)] = true;
}

void InputManager::OnMouseButtonPressed(const MouseButtonPressedEvent& p_event)
{
	m_buttonDown[static_cast<size_t>(p_event.button)] = true;
	m_buttonPressed[static_cast<size_t>(p_event.button)] = true;
}

void InputManager::OnMouseButtonReleased(const MouseButtonReleasedEvent& p_event)
{
	m_buttonDown[static_cast<size_t>(p_event.button)] = false;
	m_buttonReleased[static_cast<size_t>(p_event.button)] = true;
}

void InputManager::OnMouseMoved(const MouseMovedEvent& p_event)
{
	m_mouseXPos = p_event.xPos;
	m_mouseYPos = p_event.yPos;

	if (!m_hasMousePos)
	{
		m_prevMouseXPos = m_mouseXPos;
		m_prevMouseYPos = m_mouseYPos;
		m_hasMousePos = true;
	}
}

void InputManager::OnMouseScroll(const MouseScrollEvent& p_event)
{
	m_mouseScrollX += p_event.xOffset;
	m_mouseScrollY += p_event.yOffset;
}
