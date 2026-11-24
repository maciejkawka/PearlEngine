#pragma once

#include "Core/ECS/BaseSystem.h"
#include "Physics/Core/PhysicsSystem.h"

namespace PrCore {

	class RigidBodyDynamicComponent;
	class RigidBodyStaticComponent;

	class PhysicsUpdateSystem : public BaseSystem {
	public:
		PhysicsUpdateSystem();
		~PhysicsUpdateSystem() override;

		void OnCreate() override;
		void OnUpdate(float p_dt) override;

		virtual void OnSerialize(Utils::JSON::json& p_serialized) override {}
		virtual void OnDeserialize(const Utils::JSON::json& p_deserialized) override {}

		void OnComponentDynamicCreated(const ComponentAddedEvent<RigidBodyDynamicComponent>& p_event);
		void OnComponentStaticCreated(const ComponentAddedEvent<RigidBodyStaticComponent>& p_event);

	private:
		PrPhysics::PhysicsSystem*         m_physics;

		std::vector<PrPhysics::IActorPtr> m_createdActors;
	};

	class PhysicsCleanupSyatem : public BaseSystem {
	public:
		PhysicsCleanupSyatem();
		virtual ~PhysicsCleanupSyatem() override;

		void OnCreate() override;
		void OnUpdate(float p_dt) override;

		virtual void OnSerialize(Utils::JSON::json& p_serialized) override {}
		virtual void OnDeserialize(const Utils::JSON::json& p_deserialized) override {}

		void OnComponentDynamicRemoved(const ComponentRemovedEvent<RigidBodyDynamicComponent>& p_event);
		void OnComponentStaticRemoved(const ComponentRemovedEvent<RigidBodyStaticComponent>& p_event);

	private:
		PrPhysics::PhysicsSystem*         m_physics;
		std::vector<PrPhysics::IActorPtr> m_removedActors;
	};
}