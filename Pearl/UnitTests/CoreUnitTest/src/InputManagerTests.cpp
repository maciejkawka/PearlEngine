#include "CommonUnitTest/Common/common.h"
#include "CommonUnitTest/Mocking/Core/Logger.h"

#include "Core/Utils/SystemProvider.h"
#include "Core/Events/EventManager.h"
#include "Core/Events/InputEvents.h"
#include "Core/Input/InputManager.h"

using namespace PrCore;

class InputManagerTest : public ::testing::Test {
protected:
	void SetUp() override
	{
		PrSystems::Register<PrCore::Utils::ILogger, Mock::MockLogger>();
		m_events = PrSystems::Register<EventManager>();
		m_input = PrSystems::Register<InputManager>();
	}

	void TearDown() override
	{
		PrSystems::Unregister<InputManager>();
		PrSystems::Unregister<EventManager>();
		PrSystems::Unregister<PrCore::Utils::ILogger>();
	}

	// Simulates the engine frame boundary: flags are reset before new events are polled
	void NextFrame() { m_input->ResetFlags(); }

	void PressKey(PrKey p_key)   { m_events->Fire<KeyPressedEvent>(p_key); }
	void ReleaseKey(PrKey p_key) { m_events->Fire<KeyReleasedEvent>(p_key); }

	void PressButton(PrMouseButton p_button)   { m_events->Fire<MouseButtonPressedEvent>(p_button); }
	void ReleaseButton(PrMouseButton p_button) { m_events->Fire<MouseButtonReleasedEvent>(p_button); }

	void MoveMouse(double p_x, double p_y)       { m_events->Fire<MouseMovedEvent>(p_x, p_y); }
	void Scroll(double p_xOffset, double p_yOffset) { m_events->Fire<MouseScrollEvent>(p_xOffset, p_yOffset); }

	EventManager* m_events = nullptr;
	InputManager* m_input = nullptr;
};
TEST_F(InputManagerTest, InitialStateIsEmpty)
{
	EXPECT_FALSE(m_input->IsKeyPressed(PrKey::A));
	EXPECT_FALSE(m_input->IsKeyReleased(PrKey::A));
	EXPECT_FALSE(m_input->IsKeyHold(PrKey::A));
	EXPECT_FALSE(m_input->IsButtonPressed(PrMouseButton::BUTTON_LEFT));
	EXPECT_FALSE(m_input->IsButtonReleased(PrMouseButton::BUTTON_LEFT));
	EXPECT_FALSE(m_input->IsButtonHold(PrMouseButton::BUTTON_LEFT));

	EXPECT_FALSE(m_input->IsAnyKeyPressed());
	EXPECT_FALSE(m_input->IsAnyKeyHold());
	EXPECT_FALSE(m_input->IsAnyButtonPressed());
	EXPECT_FALSE(m_input->IsAnyButtonHold());

	EXPECT_DOUBLE_EQ(m_input->GetMouseScrollX(), 0.0);
	EXPECT_DOUBLE_EQ(m_input->GetMouseScrollY(), 0.0);
	EXPECT_DOUBLE_EQ(m_input->GetMouseX(), 0.0);
	EXPECT_DOUBLE_EQ(m_input->GetMouseY(), 0.0);
	EXPECT_EQ(m_input->GetMouseDelta(), Math::vec2(0.0f, 0.0f));
}

TEST_F(InputManagerTest, KeyPressSetsPressedAndHold)
{
	PressKey(PrKey::W);

	EXPECT_TRUE(m_input->IsKeyPressed(PrKey::W));
	EXPECT_TRUE(m_input->IsKeyHold(PrKey::W));
	EXPECT_FALSE(m_input->IsKeyReleased(PrKey::W));
}

TEST_F(InputManagerTest, KeyReleaseSetsReleasedAndClearsHold)
{
	PressKey(PrKey::W);
	NextFrame();
	ReleaseKey(PrKey::W);

	EXPECT_TRUE(m_input->IsKeyReleased(PrKey::W));
	EXPECT_FALSE(m_input->IsKeyPressed(PrKey::W));
	EXPECT_FALSE(m_input->IsKeyHold(PrKey::W));
}

TEST_F(InputManagerTest, KeyPressAndReleaseInSameFrameKeepsBothEdges)
{
	PressKey(PrKey::SPACE);
	ReleaseKey(PrKey::SPACE);

	EXPECT_TRUE(m_input->IsKeyPressed(PrKey::SPACE));
	EXPECT_TRUE(m_input->IsKeyReleased(PrKey::SPACE));
	EXPECT_FALSE(m_input->IsKeyHold(PrKey::SPACE));
}

TEST_F(InputManagerTest, KeyHoldPersistsAcrossFrames)
{
	PressKey(PrKey::D);

	for (int frame = 0; frame < 3; ++frame)
	{
		NextFrame();
		EXPECT_TRUE(m_input->IsKeyHold(PrKey::D));
		EXPECT_FALSE(m_input->IsKeyPressed(PrKey::D));
		EXPECT_FALSE(m_input->IsKeyReleased(PrKey::D));
	}
}

TEST_F(InputManagerTest, ResetFlagsClearsKeyEdges)
{
	PressKey(PrKey::E);
	ReleaseKey(PrKey::E);
	NextFrame();

	EXPECT_FALSE(m_input->IsKeyPressed(PrKey::E));
	EXPECT_FALSE(m_input->IsKeyReleased(PrKey::E));
	EXPECT_FALSE(m_input->IsKeyHold(PrKey::E));
}

TEST_F(InputManagerTest, KeysAreIndependent)
{
	PressKey(PrKey::A);
	PressKey(PrKey::B);
	ReleaseKey(PrKey::A);

	EXPECT_FALSE(m_input->IsKeyHold(PrKey::A));
	EXPECT_TRUE(m_input->IsKeyHold(PrKey::B));
	EXPECT_TRUE(m_input->IsKeyReleased(PrKey::A));
	EXPECT_FALSE(m_input->IsKeyReleased(PrKey::B));
	EXPECT_FALSE(m_input->IsKeyHold(PrKey::C));
}

TEST_F(InputManagerTest, KeyRangeBoundaries)
{
	PressKey(PrKey::SPACE);
	PressKey(PrKey::MENU);

	EXPECT_TRUE(m_input->IsKeyHold(PrKey::SPACE));
	EXPECT_TRUE(m_input->IsKeyHold(PrKey::MENU));

	ReleaseKey(PrKey::MENU);
	EXPECT_FALSE(m_input->IsKeyHold(PrKey::MENU));
	EXPECT_TRUE(m_input->IsKeyReleased(PrKey::MENU));
}

TEST_F(InputManagerTest, AnyKeyReflectsCurrentFrame)
{
	PressKey(PrKey::Q);

	EXPECT_TRUE(m_input->IsAnyKeyPressed());
	EXPECT_TRUE(m_input->IsAnyKeyHold());

	NextFrame();
	EXPECT_FALSE(m_input->IsAnyKeyPressed());
	EXPECT_TRUE(m_input->IsAnyKeyHold());

	ReleaseKey(PrKey::Q);
	EXPECT_FALSE(m_input->IsAnyKeyPressed());
	EXPECT_FALSE(m_input->IsAnyKeyHold());
}

TEST_F(InputManagerTest, AnyKeyIgnoresMouseButtons)
{
	PressButton(PrMouseButton::BUTTON_LEFT);

	EXPECT_FALSE(m_input->IsAnyKeyPressed());
	EXPECT_FALSE(m_input->IsAnyKeyHold());
	EXPECT_TRUE(m_input->IsAnyButtonPressed());
	EXPECT_TRUE(m_input->IsAnyButtonHold());
}
TEST_F(InputManagerTest, ButtonPressSetsPressedAndHold)
{
	PressButton(PrMouseButton::BUTTON_RIGHT);

	EXPECT_TRUE(m_input->IsButtonPressed(PrMouseButton::BUTTON_RIGHT));
	EXPECT_TRUE(m_input->IsButtonHold(PrMouseButton::BUTTON_RIGHT));
	EXPECT_FALSE(m_input->IsButtonReleased(PrMouseButton::BUTTON_RIGHT));
	EXPECT_FALSE(m_input->IsButtonHold(PrMouseButton::BUTTON_LEFT));
}

TEST_F(InputManagerTest, ButtonReleaseSetsReleasedAndClearsHold)
{
	PressButton(PrMouseButton::BUTTON_LEFT);
	NextFrame();
	ReleaseButton(PrMouseButton::BUTTON_LEFT);

	EXPECT_TRUE(m_input->IsButtonReleased(PrMouseButton::BUTTON_LEFT));
	EXPECT_FALSE(m_input->IsButtonPressed(PrMouseButton::BUTTON_LEFT));
	EXPECT_FALSE(m_input->IsButtonHold(PrMouseButton::BUTTON_LEFT));
}

TEST_F(InputManagerTest, ButtonClickInSameFrameKeepsBothEdges)
{
	PressButton(PrMouseButton::BUTTON_LEFT);
	ReleaseButton(PrMouseButton::BUTTON_LEFT);

	EXPECT_TRUE(m_input->IsButtonPressed(PrMouseButton::BUTTON_LEFT));
	EXPECT_TRUE(m_input->IsButtonReleased(PrMouseButton::BUTTON_LEFT));
	EXPECT_FALSE(m_input->IsButtonHold(PrMouseButton::BUTTON_LEFT));
}

TEST_F(InputManagerTest, ButtonHoldPersistsAndEdgesReset)
{
	PressButton(PrMouseButton::BUTTON_MIDDLE);
	NextFrame();

	EXPECT_TRUE(m_input->IsButtonHold(PrMouseButton::BUTTON_MIDDLE));
	EXPECT_FALSE(m_input->IsButtonPressed(PrMouseButton::BUTTON_MIDDLE));
	EXPECT_FALSE(m_input->IsAnyButtonPressed());
	EXPECT_TRUE(m_input->IsAnyButtonHold());
}

TEST_F(InputManagerTest, ButtonAliasesShareState)
{
	PressButton(PrMouseButton::BUTTON_1);

	EXPECT_TRUE(m_input->IsButtonHold(PrMouseButton::BUTTON_LEFT));
	EXPECT_FALSE(m_input->IsButtonHold(PrMouseButton::BUTTON_RIGHT));
}

TEST_F(InputManagerTest, LastButtonIsTracked)
{
	PressButton(PrMouseButton::BUTTON_8);
	EXPECT_TRUE(m_input->IsButtonHold(PrMouseButton::BUTTON_8));

	ReleaseButton(PrMouseButton::BUTTON_8);
	EXPECT_FALSE(m_input->IsButtonHold(PrMouseButton::BUTTON_8));
	EXPECT_TRUE(m_input->IsButtonReleased(PrMouseButton::BUTTON_8));
}

TEST_F(InputManagerTest, AnyButtonIgnoresKeys)
{
	PressKey(PrKey::A);

	EXPECT_FALSE(m_input->IsAnyButtonPressed());
	EXPECT_FALSE(m_input->IsAnyButtonHold());
}
TEST_F(InputManagerTest, ScrollAccumulatesWithinFrame)
{
	Scroll(0.5, 1.0);
	Scroll(0.25, 2.0);
	Scroll(0.0, -0.5);

	EXPECT_DOUBLE_EQ(m_input->GetMouseScrollX(), 0.75);
	EXPECT_DOUBLE_EQ(m_input->GetMouseScrollY(), 2.5);
}

TEST_F(InputManagerTest, ScrollResetsEachFrame)
{
	Scroll(1.0, 3.0);
	NextFrame();

	EXPECT_DOUBLE_EQ(m_input->GetMouseScrollX(), 0.0);
	EXPECT_DOUBLE_EQ(m_input->GetMouseScrollY(), 0.0);

	Scroll(0.0, -1.0);
	EXPECT_DOUBLE_EQ(m_input->GetMouseScrollY(), -1.0);
}
TEST_F(InputManagerTest, MouseMoveUpdatesPosition)
{
	MoveMouse(120.0, 45.0);

	EXPECT_DOUBLE_EQ(m_input->GetMouseX(), 120.0);
	EXPECT_DOUBLE_EQ(m_input->GetMouseY(), 45.0);
	EXPECT_EQ(m_input->GetMousePosition(), Math::vec2(120.0f, 45.0f));
}

TEST_F(InputManagerTest, FirstMouseMoveDoesNotProduceDelta)
{
	MoveMouse(500.0, 300.0);

	EXPECT_EQ(m_input->GetMouseDelta(), Math::vec2(0.0f, 0.0f));
}

TEST_F(InputManagerTest, MouseDeltaIsRelativeToPreviousFrame)
{
	MoveMouse(100.0, 100.0);
	NextFrame();

	MoveMouse(110.0, 95.0);
	MoveMouse(130.0, 90.0);

	EXPECT_EQ(m_input->GetMouseDelta(), Math::vec2(30.0f, -10.0f));
	EXPECT_EQ(m_input->GetMousePosition(), Math::vec2(130.0f, 90.0f));
}

TEST_F(InputManagerTest, MouseDeltaIsZeroWithoutMovement)
{
	MoveMouse(100.0, 100.0);
	NextFrame();
	MoveMouse(150.0, 100.0);
	NextFrame();

	EXPECT_EQ(m_input->GetMouseDelta(), Math::vec2(0.0f, 0.0f));
	EXPECT_EQ(m_input->GetMousePosition(), Math::vec2(150.0f, 100.0f));
}
