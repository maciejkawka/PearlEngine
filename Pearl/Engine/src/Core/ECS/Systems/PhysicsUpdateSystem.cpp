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
	// Update Physics Scene
	{
		for (auto& actor : m_createdActors)
			m_physics->AddActor(actor);
		m_createdActors.clear();
	}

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

PhysicsCleanupSyatem::PhysicsCleanupSyatem()
{
	m_physics = PrSystems::Get<PrPhysics::PhysicsSystem>();
}

PhysicsCleanupSyatem::~PhysicsCleanupSyatem()
{
	PrSystems::Get<EventManager>()->UnsubscribeAll(this);
}

void PhysicsCleanupSyatem::OnCreate()
{
	m_updateGroup = (uint8_t)UpdateGroupType::Custom;

	auto events = PrSystems::Get<EventManager>();
	events->Subscribe<&PhysicsCleanupSyatem::OnComponentDynamicRemoved>(this);
	events->Subscribe<&PhysicsCleanupSyatem::OnComponentStaticRemoved>(this);
}

void PhysicsCleanupSyatem::OnUpdate(float p_dt)
{
	for (auto& actor : m_removedActors)
	{
		m_physics->RemoveActor(actor);
	}

	m_removedActors.clear();
}

void PhysicsCleanupSyatem::OnComponentStaticRemoved(const ComponentRemovedEvent<RigidBodyStaticComponent>& p_event)
{
	m_removedActors.push_back(p_event.component->rigidBody);
}

void PhysicsCleanupSyatem::OnComponentDynamicRemoved(const ComponentRemovedEvent<RigidBodyDynamicComponent>& p_event)
{
	m_removedActors.push_back(p_event.component->rigidBody);
}
