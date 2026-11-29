#pragma once

#include "IContext.h"
#include "GameFramework.h"

namespace PrCore {

	class EngineCore {
	public:
		EngineCore(std::unique_ptr<IContext>&& p_context);

		bool Initalize(const EngineCoreParams& p_params);
		bool Run();
		void Terminate();

	private:
		std::unique_ptr<IContext>  m_context;
		IGameFramework*            m_game;

		const float m_physicsFixStep = 1.0f / 60.0f;
		// Upper bound of fixed steps run in one frame, prevents the simulation from falling further behind after a long frame
		const int   m_physicsMaxStepsPerFrame = 5;
		float       m_physicsStepAccumulator;
	};
	using EngineCorePtr = std::unique_ptr<EngineCore>;

	// Use to create a Core
	EngineCorePtr CreateEngineCore(std::unique_ptr<IContext>&& p_context);
}