#include "Core/Common/pearl_pch.h"

#include "Core/ECS/Systems/PhysicsUpdateSystem.h"

#include "Core/ECS/Components/PhysicsComponents.h"
#include "Core/ECS/Components/TransformComponent.h"
#include "Core/ECS/Components/CoreComponents.h"
#include "Core/Input/InputManager.h"

using namespace PrCore;

PhysicsUpdateSystem::PhysicsUpdateSystem()
{
	m_physics = PrSystems::Get<PrPhysics::PhysicsSystem>();
}

void PhysicsUpdateSystem::OnUpdate(float p_dt)
{
	// Update Physics Scene - removals first, so a removed actor is never simulated in this step
	FlushRemovedActors();

	for (auto& actor : m_createdActors)
		m_physics->AddActor(actor);
	m_createdActors.clear();

	m_entityViewer.MT_EntitesWithComponents<TransformComponent, RigidBodyStaticComponent>([](Entity entity, auto transform, auto rigidStatic) {

		//if (transform->IsDirty())
		{
			auto position = transform->GetPosition();
			auto rotation = transform->GetRotation();

			PrPhysics::Transform physTransform{ rotation, position };
			rigidStatic->rigidBody->SetGlobalPose(physTransform);
		}
	});

	m_entityViewer.MT_EntitesWithComponents<TransformComponent, RigidBodyDynamicComponent>([](Entity entity, auto transform, auto rigidDynamic) {

		auto position = transform->GetPosition();
		auto rotation = transform->GetRotation();

		PrPhysics::Transform physTransform{ rotation, position };
		rigidDynamic->rigidBody->SetGlobalPose(physTransform);
	});

	m_physics->Simulate(p_dt);
	m_physics->FetchResults();

	m_entityViewer.MT_EntitesWithComponents<TransformComponent, RigidBodyDynamicComponent>([](Entity entity, auto transform, auto rigidDynamic) {

		PrPhysics::Transform physTransform = rigidDynamic->rigidBody->GetGlobalPose();
		transform->SetPosition(physTransform.position);
		transform->SetRotation(physTransform.rotation);
	});
}

PhysicsUpdateSystem::~PhysicsUpdateSystem()
{
	PrSystems::Get<EventManager>()->UnsubscribeAll(this);
}

void PhysicsUpdateSystem::OnCreate()
{
	m_updateGroup = (uint8_t)UpdateGroupType::Custom;

	auto events = PrSystems::Get<EventManager>();
	events->Subscribe<&PhysicsUpdateSystem::OnComponentDynamicCreated>(this);
	events->Subscribe<&PhysicsUpdateSystem::OnComponentStaticCreated>(this);
	events->Subscribe<&PhysicsUpdateSystem::OnComponentDynamicRemoved>(this);
	events->Subscribe<&PhysicsUpdateSystem::OnComponentStaticRemoved>(this);
}

void PhysicsUpdateSystem::FlushRemovedActors()
{
	for (auto& actor : m_removedActors)
		m_physics->RemoveActor(actor);

	// Dropping the last reference releases the native actor
	m_removedActors.clear();
}

void PhysicsUpdateSystem::QueueRemoval(const PrPhysics::IActorPtr& p_actor)
{
	if (!p_actor)
		return;

	// Component added and removed before the next step: the actor never reached the scene, just forget it
	auto createdIt = std::find(m_createdActors.begin(), m_createdActors.end(), p_actor);
	if (createdIt != m_createdActors.end())
	{
		m_createdActors.erase(createdIt);
		return;
	}

	m_removedActors.push_back(p_actor);
}

void PhysicsUpdateSystem::OnComponentDynamicRemoved(const ComponentRemovedEvent<RigidBodyDynamicComponent>& p_event)
{
	QueueRemoval(p_event.component->rigidBody);
}

void PhysicsUpdateSystem::OnComponentStaticRemoved(const ComponentRemovedEvent<RigidBodyStaticComponent>& p_event)
{
	QueueRemoval(p_event.component->rigidBody);
}

void PhysicsUpdateSystem::OnComponentDynamicCreated(const ComponentAddedEvent<RigidBodyDynamicComponent>& p_event)
{
	auto component = p_event.component;

	component->rigidBody = m_physics->CreateRigidDynamic(PrPhysics::Transform{});
	if (!component->rigidBody)
		return;

	component->rigidBody->SetEntity(p_event.entity);
	m_createdActors.push_back(component->rigidBody);
}

void PhysicsUpdateSystem::OnComponentStaticCreated(const ComponentAddedEvent<RigidBodyStaticComponent>& p_event)
{
	auto component = p_event.component;
	auto entity = p_event.entity;

	PrPhysics::Transform physTransform{};
	if (auto transformComponent = entity.GetComponent<PrCore::TransformComponent>())
	{
		physTransform.position = transformComponent->GetPosition();
		physTransform.rotation = transformComponent->GetRotation();
	}

	component->rigidBody = m_physics->CreateRigidStatic(physTransform);
	if (!component->rigidBody)
		return;

	component->rigidBody->SetEntity(p_event.entity);
	m_createdActors.push_back(component->rigidBody);
}
