#pragma once

#include "Physics/Impl/PhysRigidBody.h"
#include "Physics/Events/Events.h"

#include "PhysX/PxPhysicsAPI.h"

#include "Core/Events/EventManager.h"
#include "Core/ECS/Components/CoreComponents.h"

namespace PrPhysics {

	using namespace physx;

	inline PxFilterFlags ContactReportFilterShader(PxFilterObjectAttributes attributes0, PxFilterData filterData0,
		PxFilterObjectAttributes attributes1, PxFilterData filterData1,
		PxPairFlags& pairFlags, const void* constantBlock, PxU32 constantBlockSize)
	{
		// Trigger pairs are not solved, they only report enter/exit
		if (PxFilterObjectIsTrigger(attributes0) || PxFilterObjectIsTrigger(attributes1))
		{
			pairFlags = PxPairFlag::eTRIGGER_DEFAULT;
			return PxFilterFlag::eDEFAULT;
		}

		// Contact points are not used by the collision events, so they are not requested
		pairFlags = PxPairFlag::eCONTACT_DEFAULT
			| PxPairFlag::eNOTIFY_TOUCH_FOUND
			| PxPairFlag::eNOTIFY_TOUCH_PERSISTS
			| PxPairFlag::eNOTIFY_TOUCH_LOST;

		return PxFilterFlag::eDEFAULT;
	}

	// PhysX calls onContact/onTrigger inside PxScene::fetchResults, where the scene must not be
	// modified (no forces, no adding/removing actors). The callbacks only record the events;
	// PhysicsSystem::FetchResults fires them with FlushEvents once the step is complete.
	class CollisionDispatcher: public physx::PxSimulationEventCallback {
	public:
		void onContact(const physx::PxContactPairHeader& pairHeader, const physx::PxContactPair* pairs, physx::PxU32 nbPairs) override
		{
			// Removed or deleted actors are reported with a touch lost event, their entity is gone
			// and the actor pointer may already be released, so skip them before touching userData
			if (pairHeader.flags & (PxContactPairHeaderFlag::eREMOVED_ACTOR_0 | PxContactPairHeaderFlag::eREMOVED_ACTOR_1))
				return;

			physx::PxActor* actorA = pairHeader.actors[0];
			physx::PxActor* actorB = pairHeader.actors[1];

			if (actorA->userData == nullptr || actorB->userData == nullptr)
				return;

			const CollisionInfo collisionInfo = MakeCollisionInfo(actorA, actorB);

			for (PxU32 i = 0; i < nbPairs; ++i)
			{
				const physx::PxContactPair& pair = pairs[i];

				if (pair.flags & (PxContactPairFlag::eREMOVED_SHAPE_0 | PxContactPairFlag::eREMOVED_SHAPE_1))
					continue;

				// A fast contact can start and end within one step, so the flags are not exclusive
				if (pair.events & PxPairFlag::Enum::eNOTIFY_TOUCH_FOUND)
					m_pendingEvents.push_back({ PendingType::CollisionEnter, collisionInfo });
				if (pair.events & PxPairFlag::Enum::eNOTIFY_TOUCH_PERSISTS)
					m_pendingEvents.push_back({ PendingType::CollisionStay, collisionInfo });
				if (pair.events & PxPairFlag::Enum::eNOTIFY_TOUCH_LOST)
					m_pendingEvents.push_back({ PendingType::CollisionExit, collisionInfo });
			}
		}

		void onTrigger(physx::PxTriggerPair* pairs, physx::PxU32 count) override
		{
			for (PxU32 i = 0; i < count; ++i)
			{
				const physx::PxTriggerPair& pair = pairs[i];

				// Removed shapes are reported with a touch lost event, their actor may already be released
				if (pair.flags & (PxTriggerPairFlag::eREMOVED_SHAPE_TRIGGER | PxTriggerPairFlag::eREMOVED_SHAPE_OTHER))
					continue;

				physx::PxActor* actorA = pair.triggerActor;
				physx::PxActor* actorB = pair.otherActor;

				if (actorA->userData == nullptr || actorB->userData == nullptr)
					continue;

				const CollisionInfo collisionInfo = MakeCollisionInfo(actorA, actorB);

				if (pair.status & PxPairFlag::Enum::eNOTIFY_TOUCH_FOUND)
					m_pendingEvents.push_back({ PendingType::TriggerEnter, collisionInfo });
				else if (pair.status & PxPairFlag::Enum::eNOTIFY_TOUCH_LOST)
					m_pendingEvents.push_back({ PendingType::TriggerExit, collisionInfo });
			}
		}

		// Fires the events recorded during the last fetchResults
		void FlushEvents()
		{
			if (m_pendingEvents.empty())
				return;

			std::vector<PendingEvent> events;
			events.swap(m_pendingEvents);

			auto eventManager = PrSystems::Get<PrCore::EventManager>();
			for (const auto& event : events)
			{
				switch (event.type)
				{
				case PendingType::CollisionEnter: eventManager->Fire<CollisionEnter>(event.info); break;
				case PendingType::CollisionStay:  eventManager->Fire<CollisionStay>(event.info);  break;
				case PendingType::CollisionExit:  eventManager->Fire<CollisionExit>(event.info);  break;
				case PendingType::TriggerEnter:   eventManager->Fire<TriggerEnter>(event.info);   break;
				case PendingType::TriggerExit:    eventManager->Fire<TriggerExit>(event.info);    break;
				}
			}

			// Keep the allocated capacity for the next step.
			events.clear();
			if (m_pendingEvents.empty())
				m_pendingEvents.swap(events);
		}

		//Unused yet
		void onConstraintBreak(physx::PxConstraintInfo* constraints, physx::PxU32 count) override {}
		void onWake(physx::PxActor** actors, physx::PxU32 count) override {}
		void onSleep(physx::PxActor** actors, physx::PxU32 count) override {}
		void onAdvance(const physx::PxRigidBody* const* bodyBuffer, const physx::PxTransform* poseBuffer, const physx::PxU32 count) override {}

	private:
		enum class PendingType {
			CollisionEnter,
			CollisionStay,
			CollisionExit,
			TriggerEnter,
			TriggerExit
		};

		struct PendingEvent {
			PendingType   type;
			CollisionInfo info;
		};

		static CollisionInfo MakeCollisionInfo(physx::PxActor* p_actorA, physx::PxActor* p_actorB)
		{
			CollisionInfo collisionInfo;
			collisionInfo.entityA = *static_cast<PrCore::Entity*>(p_actorA->userData);
			collisionInfo.entityB = *static_cast<PrCore::Entity*>(p_actorB->userData);
			return collisionInfo;
		}

		std::vector<PendingEvent> m_pendingEvents;
	};
}