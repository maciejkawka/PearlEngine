#include "CommonUnitTest/Common/common.h"
#include "CommonUnitTest/Mocking/Core/Logger.h"

#include "Core/Events/EventManager.h"
#include "Core/Utils/SystemProvider.h"

#include <string>
#include <vector>

using namespace PrCore;

namespace {

	struct TestEvent {
		int value;
	};

	struct OtherEvent {
		std::string text;
	};

	struct EmptyEvent {};

	class Listener {
	public:
		void OnTest(const TestEvent& p_event)  { testSum += p_event.value; testCalls++; }
		void OnTestB(const TestEvent& p_event) { testBCalls++; }
		void OnOther(const OtherEvent& p_event) { lastText = p_event.text; }
		void OnConst(const EmptyEvent&) const  { constCalls++; }

		int         testSum = 0;
		int         testCalls = 0;
		int         testBCalls = 0;
		std::string lastText;
		mutable int constCalls = 0;
	};

	// Unsubscribes itself (or another listener) from inside its handler
	class SelfRemover {
	public:
		void OnTest(const TestEvent&)
		{
			calls++;
			PrSystems::Get<EventManager>()->Unsubscribe<&SelfRemover::OnTest>(this);
		}

		int calls = 0;
	};
}

class EventManagerTest : public ::testing::Test {
protected:
	void SetUp() override
	{
		PrSystems::Register<PrCore::Utils::ILogger, Mock::MockLogger>();
		m_events = PrSystems::Register<EventManager>();
	}

	void TearDown() override
	{
		PrSystems::Unregister<EventManager>();
		PrSystems::Unregister<PrCore::Utils::ILogger>();
	}

	EventManager* m_events = nullptr;
};

TEST_F(EventManagerTest, TypedDelivery)
{
	Listener listener;
	EXPECT_NE(m_events->Subscribe<&Listener::OnTest>(&listener), InvalidListenerID);
	EXPECT_NE(m_events->Subscribe<&Listener::OnOther>(&listener), InvalidListenerID);

	m_events->Fire<TestEvent>(5);
	m_events->Fire(TestEvent{ 7 });
	m_events->Fire<OtherEvent>("hello");

	EXPECT_EQ(listener.testSum, 12);
	EXPECT_EQ(listener.testCalls, 2);
	EXPECT_EQ(listener.lastText, "hello");

	m_events->UnsubscribeAll(&listener);
}

TEST_F(EventManagerTest, FireWithoutListenersDoesNothing)
{
	m_events->Fire<TestEvent>(1);
	m_events->Fire<EmptyEvent>();
	SUCCEED();
}

TEST_F(EventManagerTest, ConstHandler)
{
	const Listener listener;
	m_events->Subscribe<&Listener::OnConst>(&listener);

	m_events->Fire<EmptyEvent>();
	EXPECT_EQ(listener.constCalls, 1);

	m_events->UnsubscribeAll(&listener);
}

TEST_F(EventManagerTest, TwoHandlersOfSameObjectOnSameEvent)
{
	Listener listener;
	EXPECT_NE(m_events->Subscribe<&Listener::OnTest>(&listener), InvalidListenerID);
	EXPECT_NE(m_events->Subscribe<&Listener::OnTestB>(&listener), InvalidListenerID);

	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(listener.testCalls, 1);
	EXPECT_EQ(listener.testBCalls, 1);

	// Removing one handler keeps the other one
	EXPECT_TRUE(m_events->Unsubscribe<&Listener::OnTest>(&listener));
	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(listener.testCalls, 1);
	EXPECT_EQ(listener.testBCalls, 2);

	m_events->UnsubscribeAll(&listener);
}

TEST_F(EventManagerTest, DuplicateSubscribeRejected)
{
	Listener listener;
	EXPECT_NE(m_events->Subscribe<&Listener::OnTest>(&listener), InvalidListenerID);
	EXPECT_EQ(m_events->Subscribe<&Listener::OnTest>(&listener), InvalidListenerID);

	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(listener.testCalls, 1);

	m_events->UnsubscribeAll(&listener);
}

TEST_F(EventManagerTest, SameHandlerOnDifferentObjects)
{
	Listener a, b;
	m_events->Subscribe<&Listener::OnTest>(&a);
	m_events->Subscribe<&Listener::OnTest>(&b);

	m_events->Fire<TestEvent>(3);
	EXPECT_EQ(a.testSum, 3);
	EXPECT_EQ(b.testSum, 3);

	m_events->UnsubscribeAll(&a);
	m_events->Fire<TestEvent>(3);
	EXPECT_EQ(a.testSum, 3);
	EXPECT_EQ(b.testSum, 6);

	m_events->UnsubscribeAll(&b);
}

TEST_F(EventManagerTest, UnsubscribeAndUnsubscribeAll)
{
	Listener listener;
	m_events->Subscribe<&Listener::OnTest>(&listener);
	m_events->Subscribe<&Listener::OnOther>(&listener);

	EXPECT_TRUE(m_events->Unsubscribe<&Listener::OnTest>(&listener));
	EXPECT_FALSE(m_events->Unsubscribe<&Listener::OnTest>(&listener));   // already removed

	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(listener.testCalls, 0);

	m_events->UnsubscribeAll(&listener);
	m_events->Fire<OtherEvent>("x");
	EXPECT_TRUE(listener.lastText.empty());

	// Re-subscribing after removal works
	EXPECT_NE(m_events->Subscribe<&Listener::OnTest>(&listener), InvalidListenerID);
	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(listener.testCalls, 1);

	m_events->UnsubscribeAll(&listener);
}

TEST_F(EventManagerTest, LambdaSubscribeAndUnsubscribe)
{
	int owner = 0;
	int calls = 0;

	auto id = m_events->Subscribe<TestEvent>(&owner, [&calls](const TestEvent& p_event) { calls += p_event.value; });
	EXPECT_NE(id, InvalidListenerID);

	m_events->Fire<TestEvent>(2);
	EXPECT_EQ(calls, 2);

	EXPECT_TRUE(m_events->Unsubscribe(id));
	EXPECT_FALSE(m_events->Unsubscribe(id));
	m_events->Fire<TestEvent>(2);
	EXPECT_EQ(calls, 2);

	// UnsubscribeAll uses the owner
	m_events->Subscribe<TestEvent>(&owner, [&calls](const TestEvent&) { calls++; });
	m_events->UnsubscribeAll(&owner);
	m_events->Fire<TestEvent>(2);
	EXPECT_EQ(calls, 2);
}

TEST_F(EventManagerTest, UnsubscribeSelfDuringDispatch)
{
	SelfRemover remover;
	Listener after;
	m_events->Subscribe<&SelfRemover::OnTest>(&remover);
	m_events->Subscribe<&Listener::OnTest>(&after);

	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(remover.calls, 1);
	EXPECT_EQ(after.testCalls, 1);    // listeners after the removed one are still called

	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(remover.calls, 1);
	EXPECT_EQ(after.testCalls, 2);

	m_events->UnsubscribeAll(&after);
}

TEST_F(EventManagerTest, UnsubscribeLastListenerDuringDispatch)
{
	SelfRemover remover;
	m_events->Subscribe<&SelfRemover::OnTest>(&remover);

	m_events->Fire<TestEvent>(1);
	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(remover.calls, 1);

	// The channel is still usable
	Listener listener;
	m_events->Subscribe<&Listener::OnTest>(&listener);
	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(listener.testCalls, 1);

	m_events->UnsubscribeAll(&listener);
}

TEST_F(EventManagerTest, UnsubscribeOtherListenerDuringDispatch)
{
	Listener later;
	int owner = 0;

	m_events->Subscribe<TestEvent>(&owner, [this, &later](const TestEvent&)
	{
		m_events->UnsubscribeAll(&later);
	});
	m_events->Subscribe<&Listener::OnTest>(&later);

	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(later.testCalls, 0);   // removed before its turn

	m_events->UnsubscribeAll(&owner);
}

TEST_F(EventManagerTest, LambdaUnsubscribesItselfDuringDispatch)
{
	int owner = 0;
	std::vector<int> log;
	ListenerID id = InvalidListenerID;

	// Captures are used after Unsubscribe: the lambda must stay alive until dispatch ends
	id = m_events->Subscribe<TestEvent>(&owner, [this, &id, &log, tag = std::string("still alive")](const TestEvent& p_event)
	{
		m_events->Unsubscribe(id);
		log.push_back(p_event.value);
		EXPECT_EQ(tag, "still alive");
	});

	m_events->Fire<TestEvent>(4);
	m_events->Fire<TestEvent>(5);
	ASSERT_EQ(log.size(), 1u);
	EXPECT_EQ(log[0], 4);
}

TEST_F(EventManagerTest, SubscribeDuringDispatch)
{
	Listener late;
	int owner = 0;
	bool subscribed = false;

	m_events->Subscribe<TestEvent>(&owner, [this, &late, &subscribed](const TestEvent&)
	{
		if (!subscribed)
		{
			m_events->Subscribe<&Listener::OnTest>(&late);
			subscribed = true;
		}
	});

	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(late.testCalls, 0);    // not called for the event that is being dispatched

	m_events->Fire<TestEvent>(1);
	EXPECT_EQ(late.testCalls, 1);

	m_events->UnsubscribeAll(&owner);
	m_events->UnsubscribeAll(&late);
}

TEST_F(EventManagerTest, NestedFire)
{
	Listener listener;
	int owner = 0;

	m_events->Subscribe<OtherEvent>(&owner, [this](const OtherEvent&)
	{
		m_events->Fire<TestEvent>(10);
	});
	m_events->Subscribe<&Listener::OnTest>(&listener);
	m_events->Subscribe<&Listener::OnOther>(&listener);

	m_events->Fire<OtherEvent>("outer");
	EXPECT_EQ(listener.testSum, 10);
	EXPECT_EQ(listener.lastText, "outer");

	m_events->UnsubscribeAll(&owner);
	m_events->UnsubscribeAll(&listener);
}
