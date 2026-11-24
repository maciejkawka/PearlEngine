#pragma once

#include "Physics/Actor/IRigidBody.h"

#include "Core/ECS/EntityManager.h"

namespace PrPhysics {

	struct CollisionInfo
	{
		PrCore::Entity entityA;
		PrCore::Entity entityB;
	};

	struct CollisionEnter {
		CollisionInfo collisionInfo;
	};

	struct CollisionExit {
		CollisionInfo collisionInfo;
	};

	struct CollisionStay {
		CollisionInfo collisionInfo;
	};

	struct TriggerEnter {
		CollisionInfo collisionInfo;
	};

	struct TriggerExit {
		CollisionInfo collisionInfo;
	};

	// TriggerStay is not supported by PhysX, will implement when necessary
	// Constraints and OnSleep OnWake in the future
}
