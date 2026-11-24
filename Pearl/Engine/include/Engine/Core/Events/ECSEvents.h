#pragma once

#include "Core/ECS/EntityManager.h"

namespace PrCore {

	struct EntityCreatedEvent {
		Entity entity;
	};

	struct EntityDestroyedEvent {
		Entity entity;
	};

	// Fired right after the component is allocated, before AddComponent returns.
	// component points into the component pool: valid only while the event is handled.
	template<class Component>
	struct ComponentAddedEvent {
		Entity     entity;
		Component* component;
	};

	// Fired before the component is removed from its pool.
	template<class Component>
	struct ComponentRemovedEvent {
		Entity     entity;
		Component* component;
	};
}
