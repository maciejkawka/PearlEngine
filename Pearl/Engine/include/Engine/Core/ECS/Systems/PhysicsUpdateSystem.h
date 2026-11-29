#pragma once

#include "Core/ECS/BaseSystem.h"
#include "Physics/Core/PhysicsSystem.h"

namespace PrCore {

	class RigidBodyDynamicComponent;
	class RigidBodyStaticComponent;

	// Bridges the ECS with the physics scene. Owns actor creation and removal for rigid body components,
	class PhysicsUpdateSystem : public BaseSystem {
	public:
		PhysicsUpdateSystem();
		~PhysicsUpdateSystem() override;

		void OnCreate() override;
		void OnUpdate(float p_dt) override;

		virtual void OnSerialize(Utils::JSON::json& p_serialized) override {}
		virtual void OnDeserialize(const Utils::JSON::json& p_deserialized) override {}

		// Removes actors of rigid body components removed since the last call from the physics scene.
		void FlushRemovedActors();

		void OnComponentDynamicCreated(const ComponentAddedEvent<RigidBodyDynamicComponent>& p_event);
		void OnComponentStaticCreated(const ComponentAddedEvent<RigidBodyStaticComponent>& p_event);

		void OnComponentDynamicRemoved(const ComponentRemovedEvent<RigidBodyDynamicComponent>& p_event);
		void OnComponentStaticRemoved(const ComponentRemovedEvent<RigidBodyStaticComponent>& p_event);

	private:
		void QueueRemoval(const PrPhysics::IActorPtr& p_actor);

		PrPhysics::PhysicsSystem*         m_physics;

		std::vector<PrPhysics::IActorPtr> m_createdActors;
		std::vector<PrPhysics::IActorPtr> m_removedActors;
	};
}
