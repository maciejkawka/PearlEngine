#include "Core/Common/pearl_pch.h"

#include "Physics/Impl/PhysConvexMesh.h"
#include "Physics/Impl/ConvertUtils.h"

using namespace PrPhysics;
using namespace physx;

PhysConvexMesh::PhysConvexMesh(physx::PxConvexMesh* p_convexMesh) :
	m_impl(p_convexMesh)
{
}

PhysConvexMesh::~PhysConvexMesh()
{
	// Shapes using this mesh hold their own PhysX reference, so it is safe to drop ours
	PhysConvexMesh::ReleaseNativePtr();
}

size_t PhysConvexMesh::GetVerticesCount() const
{
	return m_impl->getNbVertices();
}

size_t PhysConvexMesh::GetPolygonsCount() const
{
	return m_impl->getNbPolygons();
}

const void* PhysConvexMesh::GetVertices() const
{
	return m_impl->getVertices();
}

size_t PhysConvexMesh::GetByteSize() const
{
	return 0;
}

void* PhysConvexMesh::GetNativePtr()
{
	return static_cast<void*>(m_impl);
}

void PhysConvexMesh::ReleaseNativePtr()
{
	if (!m_impl)
		return;

	m_impl->release();
	m_impl = nullptr;
}
