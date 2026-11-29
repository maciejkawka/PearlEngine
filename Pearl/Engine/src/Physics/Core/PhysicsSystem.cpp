#include "Core/Common/pearl_pch.h"

#include "Physics/Core/PhysicsSystem.h"
#include "Physics/Actor/IActor.h"
#include "Physics/Impl/ConvertUtils.h"

#include "Core/Utils/ILogger.h"

#include "PhysX/PxPhysicsAPI.h"
#include "Physics/Impl/PhysFactory.h"
#include "Physics/Impl/PhysCollisionDispatcher.h"

using namespace PrPhysics;
using namespace physx;

#define PVD_HOST "127.0.0.1"

class ErrorCallback : public PxErrorCallback {
public:
	void reportError(PxErrorCode::Enum code,
		const char* message,
		const char* file,
		int line) override
	{
		PRLOG_ERROR("PhysX Error [{}]: %s (File:{}:Line{})", code, message, file, line);
	}
};

// Implementation PhysX Variables
static PxDefaultAllocator     s_defaultAllocatorCallback;
static ErrorCallback          s_errorCallback;
static PxFoundation*          s_foundation = nullptr;
static PxPhysics*             s_physics = nullptr;
static PxPvd*                 s_pvd = nullptr;

static PxDefaultCpuDispatcher*          s_dispatcher = nullptr;
static PxScene*                         s_scene = nullptr;
static CollisionDispatcher*             s_simulationCallback = nullptr;

// Max number of hits reported by a single RaycastAll call
static constexpr PxU32                  s_maxRaycastHits = 64;

// Optionally skips trigger shapes and reports every other shape with the given hit type.
// eBLOCK - only the closest hit is reported (Raycast)
// eTOUCH - every hit along the ray is reported (RaycastAll)
class RaycastFilterCallback : public PxQueryFilterCallback {
public:
	RaycastFilterCallback(bool p_ignoreTriggers, PxQueryHitType::Enum p_hitType) :
		m_ignoreTriggers(p_ignoreTriggers),
		m_hitType(p_hitType)
	{}

	PxQueryHitType::Enum preFilter(const PxFilterData& filterData, const PxShape* shape, const PxRigidActor* actor, PxHitFlags& queryFlags) override
	{
		if (m_ignoreTriggers && (shape->getFlags() & PxShapeFlag::eTRIGGER_SHAPE))
			return PxQueryHitType::eNONE;

		return m_hitType;
	}

	PxQueryHitType::Enum postFilter(const PxFilterData& filterData, const PxQueryHit& hit, const PxShape* shape, const PxRigidActor* actor) override
	{
		return m_hitType;
	}

private:
	bool                 m_ignoreTriggers;
	PxQueryHitType::Enum m_hitType;
};

PhysicsSystem::PhysicsSystem(const PhysicsSettings& p_settings)
{
	s_foundation = PxCreateFoundation(PX_PHYSICS_VERSION, s_defaultAllocatorCallback, s_errorCallback);
	if (!s_foundation)
		PRLOG_ERROR("Physics failed to initalize! No fundation created!");

	s_pvd = PxCreatePvd(*s_foundation);
	PxPvdTransport* transport = PxDefaultPvdSocketTransportCreate(PVD_HOST, 5425, 10);
	s_pvd->connect(*transport, PxPvdInstrumentationFlag::eALL);

	s_physics = PxCreatePhysics(PX_PHYSICS_VERSION, *s_foundation, PxTolerancesScale(), true, s_pvd);
	if (!s_physics)
		PRLOG_ERROR("Physics failed to initalize! PxCreatePhysics failed!");

	s_dispatcher = PxDefaultCpuDispatcherCreate(2);
	s_simulationCallback = new CollisionDispatcher();

	PxSceneDesc sceneDesc(s_physics->getTolerancesScale());
	sceneDesc.gravity = ToPxVec3(p_settings.gravity);
	sceneDesc.cpuDispatcher = s_dispatcher;
	sceneDesc.filterShader = PxDefaultSimulationFilterShader;
	sceneDesc.simulationEventCallback = s_simulationCallback;
	sceneDesc.filterShader = ContactReportFilterShader;
	s_scene = s_physics->createScene(sceneDesc);

	PxPvdSceneClient* pvdClient = s_scene->getScenePvdClient();
	if (pvdClient)
	{
		pvdClient->setScenePvdFlag(PxPvdSceneFlag::eTRANSMIT_CONSTRAINTS, true);
		pvdClient->setScenePvdFlag(PxPvdSceneFlag::eTRANSMIT_CONTACTS, true);
		pvdClient->setScenePvdFlag(PxPvdSceneFlag::eTRANSMIT_SCENEQUERIES, true);
	}

	m_physicsFactory = std::make_unique<PhysFactory>(s_physics);
}

PhysicsSystem::~PhysicsSystem()
{
	m_physicsFactory.reset();

	delete s_simulationCallback;
	PX_RELEASE(s_scene)
	PX_RELEASE(s_dispatcher)
	PX_RELEASE(s_physics);

	if (s_pvd)
	{
		PxPvdTransport* transport = s_pvd->getTransport();
		PX_RELEASE(s_pvd);
		PX_RELEASE(transport);
	}

	PX_RELEASE(s_foundation);
}

void PhysicsSystem::Simulate(float p_dt)
{
	s_scene->simulate(p_dt);
}

void PhysicsSystem::FetchResults()
{
	s_scene->fetchResults(true);
	s_simulationCallback->FlushEvents();
}

bool PhysicsSystem::AddActor(IActorPtr p_actor)
{
	return s_scene->addActor(*static_cast<PxActor*>(p_actor->GetNativePtr()));
}

void PhysicsSystem::RemoveActor(IActorPtr p_actor, bool p_wakeOnLastTouch /*= true*/)
{
	if (!p_actor)
		return;

	// Actors that never reached the scene (or were already removed) would trigger a PhysX error
	PxActor* pxActor = static_cast<PxActor*>(p_actor->GetNativePtr());
	if (!pxActor || pxActor->getScene() != s_scene)
		return;

	s_scene->removeActor(*pxActor, p_wakeOnLastTouch);
}

void PhysicsSystem::SetGravity(const PrCore::Math::vec3& p_gravity)
{
	s_scene->setGravity(ToPxVec3(p_gravity));
}

PrCore::Math::vec3 PhysicsSystem::GetGravity() const
{
	return ToVec3(s_scene->getGravity());
}

float PhysicsSystem::GetBounceThresholdVelocity() const
{
	return s_scene->getBounceThresholdVelocity();
}

void PhysicsSystem::SetBounceThresholdVelocity(float p_threshold)
{
	s_scene->setBounceThresholdVelocity(p_threshold);
}

void PhysicsSystem::SetFrictionOffsetThreshold(float p_threshold)
{
	s_scene->setFrictionOffsetThreshold(p_threshold);
}

float PhysicsSystem::GetFrictionOffsetThreshold() const
{
	return s_scene->getFrictionOffsetThreshold();
}

PrPhysics::IFactory* PhysicsSystem::GetFactory() const
{
	return m_physicsFactory.get();
}

PrPhysics::IRigidStaticPtr PhysicsSystem::CreateRigidStatic(const Transform& p_transform)
{
	return m_physicsFactory->CreateRigidStatic(p_transform);
}

PrPhysics::IRigidBodyDynamicPtr PhysicsSystem::CreateRigidDynamic(const Transform& p_transform)
{
	return m_physicsFactory->CreateRigidDynamic(p_transform);
}

PrPhysics::IShapePtr PhysicsSystem::CreateShape(const IGeometry& p_geometery, const Material& p_mat, bool isExclusive /*= false*/, ShapeFlags p_flags /*= ShapeFlags::Visualization | ShapeFlags::SceneQuery | ShapeFlags::Simulation*/)
{
	return m_physicsFactory->CreateShape(p_geometery, p_mat, isExclusive, p_flags);
}

PrPhysics::IConvexMeshPtr PhysicsSystem::CreateConvexMesh(PrRenderer::MeshPtr p_mesh)
{
	return m_physicsFactory->CreateConvexMesh(p_mesh);
}

PrPhysics::IConvexMeshPtr PhysicsSystem::CreateConvexMesh(uint8_t* p_data, size_t p_size)
{
	return m_physicsFactory->CreateConvexMesh(p_data, p_size);
}

PrPhysics::PhysicsStatistics PhysicsSystem::GetStatistics() const
{
	return PhysicsStatistics{};
}

bool PhysicsSystem::Raycast(const PrCore::Math::vec3& p_origin, const PrCore::Math::vec3& p_dir, float p_maxDistance, RaycastHit& p_rayInfo, bool ignoreTriggerObjects)
{
	RaycastFilterCallback customRayFilterCallback(ignoreTriggerObjects, PxQueryHitType::eBLOCK);
	PxQueryFilterData customRayFilterData;
	
	if(ignoreTriggerObjects)
		customRayFilterData.flags |= PxQueryFlag::ePREFILTER;

	PxRaycastBuffer hitBuffer;
	bool hasHit = s_scene->raycast(ToPxVec3(p_origin), ToPxVec3(p_dir), p_maxDistance, hitBuffer, PxHitFlag::ePOSITION | PxHitFlag::eNORMAL, customRayFilterData, &customRayFilterCallback);

	if (hasHit && hitBuffer.hasBlock)
	{
		const PxRaycastHit& raycastHit = hitBuffer.block;

		p_rayInfo.position = ToVec3(raycastHit.position);
		p_rayInfo.normal = ToVec3(raycastHit.normal);;
		p_rayInfo.distance = raycastHit.distance;

		p_rayInfo.entity = ConvertToEntity(raycastHit.actor);

		return true;
	}

	return false;
}

bool PhysicsSystem::RaycastAll(const PrCore::Math::vec3& p_origin, const PrCore::Math::vec3& p_dir, float p_maxDistance, std::vector<RaycastHit>& p_rayInfoVec, bool ignoreTriggerObjects)
{
	RaycastFilterCallback customRayFilterCallback(ignoreTriggerObjects, PxQueryHitType::eTOUCH);
	PxQueryFilterData customRayFilterData;
	customRayFilterData.flags |= PxQueryFlag::ePREFILTER;

	PxRaycastHit hitArray[s_maxRaycastHits];
	PxRaycastBuffer hitBuffer(hitArray, s_maxRaycastHits);
	s_scene->raycast(ToPxVec3(p_origin), ToPxVec3(p_dir), p_maxDistance, hitBuffer, PxHitFlag::eDEFAULT, customRayFilterData, &customRayFilterCallback);

	// Assume the vector might be no empty, count only new entries
	const size_t firstNewHit = p_rayInfoVec.size();
	for (PxU32 i = 0; i < hitBuffer.nbTouches; ++i)
	{
		const PxRaycastHit& raycastHit = hitBuffer.touches[i];

		RaycastHit rayInfo;
		rayInfo.position = ToVec3(raycastHit.position);
		rayInfo.normal = ToVec3(raycastHit.normal);
		rayInfo.distance = raycastHit.distance;

		rayInfo.entity = ConvertToEntity(raycastHit.actor);

		p_rayInfoVec.push_back(rayInfo);
	}

	// Sort hits by distance
	std::sort(p_rayInfoVec.begin() + firstNewHit, p_rayInfoVec.end(), [](const RaycastHit& p_a, const RaycastHit& p_b) {
		return p_a.distance < p_b.distance;
	});

	return p_rayInfoVec.size() > firstNewHit;
}

PrPhysics::ITriangleMeshPtr PhysicsSystem::CreateTriangleMesh(PrRenderer::MeshPtr p_mesh)
{
	return m_physicsFactory->CreateTriangleMesh(p_mesh);
}

PrPhysics::ITriangleMeshPtr PhysicsSystem::CreateTriangleMesh(uint8_t* p_data, size_t p_size)
{
	return m_physicsFactory->CreateTriangleMesh(p_data, p_size);
}
