#pragma once

#include "Core/ECS/BaseSystem.h"
#include "Core/ECS/Components.h"
#include "Core/Input/InputManager.h"
#include "Core/Utils/SystemProvider.h"
#include "Physics/Actor/IActor.h"
#include "Physics/Events/Events.h"

namespace PrCore
{
	class TestSystem : public BaseSystem {
	public:

		void OnUpdate(float p_dt) override
		{
			for (auto [entity, transform, _] : m_entityViewer.EntitesWithComponents<TransformComponent, CameraComponent>())
			{
				auto position = transform->GetPosition();
				if (PrSystems::Get<InputManager>()->IsKeyHold(PrKey::W))
					position.x += p_dt;

				transform->SetPosition(position);
			}
		}

		inline virtual void OnSerialize(Utils::JSON::json& p_serialized) override {}
		inline virtual void OnDeserialize(const Utils::JSON::json& p_deserialized) override {}
	};

	class RenderStressTest : public BaseSystem {
	public:

		virtual ~RenderStressTest() override;

		void OnEnable() override;
		void OnDisable() override;
		void OnUpdate(float p_dt) override;

		TransformComponent*     m_cameraTransform;
		PrRenderer::Camera*     m_camera;
		int                     m_selectedLight = 0;
		int                     m_maxLight = 0;
		PrRenderer::LightPtr    m_mainLightPtr;
		PrRenderer::Color       m_lightColor;


		inline virtual void OnSerialize(Utils::JSON::json& p_serialized) override {}
		inline virtual void OnDeserialize(const Utils::JSON::json& p_deserialized) override {}

		void OnCollisionEnter(const PrPhysics::CollisionEnter& p_event);
		void OnCollisionExit(const PrPhysics::CollisionExit& p_event);
		void OnCollisionStay(const PrPhysics::CollisionStay& p_event);

		void OnTriggerEnter(const PrPhysics::TriggerEnter& p_event);
		void OnTriggerExit(const PrPhysics::TriggerExit& p_event);
	};
}