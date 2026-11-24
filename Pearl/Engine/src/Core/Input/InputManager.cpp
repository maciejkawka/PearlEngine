#include "Core/Common/pearl_pch.h"

#include "Core/Input/InputManager.h"
#include "Core/Events/EventManager.h"
#include "Core/Events/InputEvents.h"

using namespace PrCore;

InputManager::InputManager() :
	s_mouseXPos(0.0f),
	s_mouseYPos(0.0f),
	s_mouseScroll(0.0f),
	s_anyPressed(false),
	s_anyHold(false)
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
	auto keyIterator = s_keyState.find(p_key);
	if (keyIterator == s_keyState.end())
		return false;
	return keyIterator->second  == PrInputState::PRESS;
}

bool InputManager::IsKeyReleased(PrKey p_key) const
{
	auto keyIterator = s_keyState.find(p_key);
	if (keyIterator == s_keyState.end())
		return false;
	return keyIterator->second == PrInputState::RELEASE;
}

bool InputManager::IsKeyHold(PrKey p_key) const
{
	auto keyHoldIterator = s_keyHold.find(p_key);
	if (keyHoldIterator == s_keyHold.end())
		return false;
	return keyHoldIterator->second;
}

bool InputManager::IsButtonPressed(PrMouseButton p_key) const
{
	auto buttonIterator = s_buttonState.find(p_key);
	if (buttonIterator == s_buttonState.end())
		return false;
	return buttonIterator->second == PrInputState::PRESS;
}

bool InputManager::IsButtonReleased(PrMouseButton p_key) const
{
	auto buttonIterator = s_buttonState.find(p_key);
	if (buttonIterator == s_buttonState.end())
		return false;
	return buttonIterator->second == PrInputState::RELEASE;
}

bool InputManager::IsButtonHold(PrMouseButton p_key) const
{
	auto buttonHoldIterator = s_buttonHold.find(p_key);
	if (buttonHoldIterator == s_buttonHold.end())
		return false;
	return buttonHoldIterator->second;
}

bool InputManager::IsAnyKeyPressed() const
{
	return s_anyPressed;
}

bool InputManager::IsAnyKeyHold() const
{
	return s_anyHold;
}

double InputManager::GetMouseScroll() const
{
	return s_mouseScroll;
}

double InputManager::GetMouseX() const
{
	return s_mouseXPos;
}

double InputManager::GetMouseY() const
{
	return s_mouseYPos;
}

PrCore::Math::vec2 InputManager::GetMousePosition() const
{
	return Math::vec2(GetMouseX(), GetMouseY());
}

void InputManager::ResetFlags()
{
	s_anyPressed = false;
	for (auto it = s_keyState.begin(); it != s_keyState.end(); ++it)
		s_anyPressed |= (it->second == PrInputState::PRESS);

	s_anyHold = false;
	for (auto it = s_keyHold.begin(); it != s_keyHold.end(); ++it)
		s_anyHold |= it->second;

	s_mouseScroll = 0.0f;
	s_keyState.clear();
	s_buttonState.clear();
}

void InputManager::OnKeyPressed(const KeyPressedEvent& p_event)
{
	s_keyState[p_event.key] = PrInputState::PRESS;
	s_keyHold[p_event.key] = true;
}

void InputManager::OnKeyReleased(const KeyReleasedEvent& p_event)
{
	s_keyState[p_event.key] = PrInputState::RELEASE;
	s_keyHold[p_event.key] = false;
}

void InputManager::OnMouseButtonPressed(const MouseButtonPressedEvent& p_event)
{
	s_buttonState[p_event.button] = PrInputState::PRESS;
	s_buttonHold[p_event.button] = true;
}

void InputManager::OnMouseButtonReleased(const MouseButtonReleasedEvent& p_event)
{
	s_buttonState[p_event.button] = PrInputState::RELEASE;
	s_buttonHold[p_event.button] = false;
}

void InputManager::OnMouseMoved(const MouseMovedEvent& p_event)
{
	s_mouseXPos = p_event.xPos;
	s_mouseYPos = p_event.yPos;
}

void InputManager::OnMouseScroll(const MouseScrollEvent& p_event)
{
	s_mouseScroll = p_event.yOffset;
}
