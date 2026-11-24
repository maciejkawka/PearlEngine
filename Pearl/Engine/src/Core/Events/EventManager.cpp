#include "Core/Common/pearl_pch.h"

#include "Core/Events/EventManager.h"
#include "Core/Utils/ILogger.h"

using namespace PrCore;

EventManager::EventManager()
{
}

EventManager::~EventManager()
{
	size_t leftListeners = 0;
	for (auto& [type, channel] : m_channels)
	{
		for (auto& listener : channel.listeners)
		{
			if (listener.alive)
				leftListeners++;

			if (listener.destroy)
				listener.destroy(listener.stub);
		}
	}

	if (leftListeners > 0)
	{
		PRLOG_WARN("EventManager destroyed with {0} listener(s) still subscribed. Missing Unsubscribe/UnsubscribeAll call.", leftListeners);
	}
}

bool EventManager::Unsubscribe(ListenerID p_id)
{
	if (p_id == InvalidListenerID)
		return false;

	for (auto& [type, channel] : m_channels)
	{
		for (auto& listener : channel.listeners)
		{
			if (listener.alive && listener.id == p_id)
			{
				KillListener(channel, listener);
				CleanListeners(channel);
				return true;
			}
		}
	}

	return false;
}

void EventManager::UnsubscribeAll(const void* p_owner)
{
	for (auto& [type, channel] : m_channels)
	{
		bool removed = false;
		for (auto& listener : channel.listeners)
		{
			if (listener.alive && listener.owner == p_owner)
			{
				KillListener(channel, listener);
				removed = true;
			}
		}

		if (removed)
			CleanListeners(channel);
	}
}

ListenerID EventManager::AddListener(EventTypeID p_type, const Listener& p_listener)
{
	auto& channel = m_channels[p_type];

	// Same object + same member handler is subscribed only once.
	if (p_listener.tag != nullptr)
	{
		for (const auto& listener : channel.listeners)
		{
			if (listener.alive && listener.owner == p_listener.owner && listener.tag == p_listener.tag)
			{
				PRLOG_WARN("Event handler already subscribed for this object, ignoring the second Subscribe");
				return InvalidListenerID;
			}
		}
	}

	Listener listener = p_listener;
	listener.id = m_nextListenerID++;
	if (m_nextListenerID == InvalidListenerID)
		m_nextListenerID = 1;

	channel.listeners.push_back(listener);
	return listener.id;
}

bool EventManager::RemoveMemberListener(EventTypeID p_type, const void* p_owner, const void* p_tag)
{
	auto findChannel = m_channels.find(p_type);
	if (findChannel == m_channels.end())
		return false;

	auto& channel = findChannel->second;
	for (auto& listener : channel.listeners)
	{
		if (listener.alive && listener.owner == p_owner && listener.tag == p_tag)
		{
			KillListener(channel, listener);
			CleanListeners(channel);
			return true;
		}
	}

	return false;
}

void EventManager::KillListener(Channel& p_channel, Listener& p_listener)
{
	// The listener is only marked as dead. It is erased (and a lambda freed) in Compact,
	// once no dispatch of this channel is running - the handler may be executing right now.
	p_listener.alive = false;
	p_channel.needsCompact = true;
}

void EventManager::CleanListeners(Channel& p_channel)
{
	if (p_channel.dispatchDepth > 0 || !p_channel.needsCompact)
		return;

	auto& listeners = p_channel.listeners;
	auto newEnd = std::remove_if(listeners.begin(), listeners.end(), [](const Listener& p_listener)
	{
		if (p_listener.alive)
			return false;

		if (p_listener.destroy)
			p_listener.destroy(p_listener.stub);
		return true;
	});

	listeners.erase(newEnd, listeners.end());
	p_channel.needsCompact = false;
}

void EventManager::Dispatch(EventTypeID p_type, const void* p_event)
{
	auto findChannel = m_channels.find(p_type);
	if (findChannel == m_channels.end())
		return;

	// References to unordered_map elements stay valid when handlers subscribe to new event types.
	auto& channel = findChannel->second;

	channel.dispatchDepth++;

	// Listeners added during dispatch are not called for this event.
	const size_t listenersCount = channel.listeners.size();
	for (size_t i = 0; i < listenersCount; ++i)
	{
		// Copy: a handler may subscribe and reallocate the vector.
		const Listener listener = channel.listeners[i];
		if (listener.alive)
			listener.call(listener.stub, p_event);
	}

	channel.dispatchDepth--;
	CleanListeners(channel);
}
