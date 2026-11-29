#pragma once

#include "Physics/Shape/IShape.h"

#include "PhysX/PxPhysicsAPI.h"

namespace PrPhysics {

	class PhysShape : public IShape {
	public:
		PhysShape(physx::PxShape* p_shape, const IGeometry& p_geometry, const Material& p_mat);
		~PhysShape();

		// Owns the native PhysX shape and m_visitor captures this - copying would release it twice
		PhysShape(const PhysShape&) = delete;
		PhysShape& operator=(const PhysShape&) = delete;

		void             SetGeometry(const IGeometry& p_geometry) override;
		const IGeometry* GetGeometry() const override;

		void             SetLocalPose(const Transform& p_transform) override;
		const Transform GetLocalPose() const override;

		void  SetContactOffset(float p_contactOffset) override;
		float GetContactOffset() const override;

		void       SetFlags(ShapeFlags p_flag) override;
		void       SetFlag(ShapeFlags p_flag, bool p_value) override;
		ShapeFlags GetFlags() const override;

		void        SetName(const char* p_name) override;
		const char* GetName() const override;

		void*  GetNativePtr() override;
		void   ReleaseNativePtr() override;

		const Material& GetMaterial() override;

	private:
		void AssignGeometery(const IGeometry* p_geometry);

		physx::PxShape*            m_impl;

		// Proxy Objects
		GeometeryVisitor           m_visitor;
		std::unique_ptr<IGeometry> m_geometery;
		Material                   m_material;
	};

}