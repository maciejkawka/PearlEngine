#include "Core/Common/pearl_pch.h"

#include "Core/Entry/EngineCore.h"

#include "Core/Events/EventManager.h"
#include "Core/Events/WindowEvents.h"
#include "Core/Utils/Logger.h"
#include "Core/Utils/Clock.h"
#include "Core/Utils/PathUtils.h"
#include "Core/File/ConfigFile.h"
#include "Core/File/FileSystem.h"
#include "Core/ECS/SceneManager.h"
#include "Core/Threading/ThreadSystem.h"
#include "Core/Threading/JobSystem.h"
#include "Core/Resources/ResourceDatabase.h"
#include "Core/Resources/ResourceSystem.h"
#include "Core/Windowing/Window.h"
#include "Core/Windowing/WindowContext.h"
#include "Core/Windowing/WindowSettings.h"
#include "Core/Windowing/GLWindow.h"

#include "Renderer/Core/DeferRenderFrontend.h"
#include "Renderer/OpenGL/GLContext.h"

#include "Renderer/Resources/Shader.h"
#include "Renderer/Resources/Cubemap.h"
#include "Renderer/Resources/Material.h"
#include "Renderer/Resources/Mesh.h"
#include "Renderer/Resources/Texture.h"

#include "Renderer/Resources/BasicCubemapLoader.h"
#include "Renderer/Resources/HdrCubemapLoader.h"
#include "Renderer/Resources/MaterialLoader.h"
#include "Renderer/Resources/MeshOBJLoader.h"
#include "Renderer/Resources/ShaderLoader.h"
#include "Renderer/Resources/Texture2DLoader.h"

#include "Physics/Core/PhysicsSystem.h"
#include "Physics/Shape/IConvexMesh.h"
#include "Physics/Shape/ITriangleMesh.h"
#include "Physics/Resources/ConvexMeshLoader.h"
#include "Physics/Resources/TriangleMeshLoader.h"

#include "Audio/Impl/FmodAudioSystem.h"
#include "Audio/Resources/ISoundBank.h"
#include "Audio/Resources/SoundBankLoader.h"

#include "Core/Utils/SystemProvider.h"

namespace PrCore {

	const std::string_view GraphicConfig{ "config/graphic.cfg" };
	const std::string_view RendererConfig{ "config/renderer.cfg" };

	EngineCore::EngineCore(std::unique_ptr<IContext>&& p_context) :
		m_context(std::move(p_context)),
		m_physicsStepAccumulator(0.0f)
	{
	}

	bool EngineCore::Initalize(const EngineCoreParams& p_params)
	{
		if (m_context == nullptr)
		{
			PR_ASSERT(false, "Cannot create Engine Core without context!");
			return false;
		}

		// Init Engine Subsystems
		PrSystems::Register<PrCore::Utils::ILogger, PrCore::Utils::Logger>();
		PRLOG_INFO("Initalizing EngineCore");

		PRLOG_INFO("Init Clock");
		PrSystems::Register<PrCore::Utils::Clock>();

		//-----------------------
		// Init threading
		PRLOG_INFO("Init Thread System");
		PrSystems::Register<ThreadSystem>();

		//-----------------------
		// Init Job System
		const int workerCount = 10;
		PRLOG_INFO("Init Job System with {} Job Workers", workerCount);
		PrSystems::Register<JobSystem>(workerCount);

		//-----------------------
		// Init File System
		PRLOG_INFO("Init File System");
		auto* pFileSystem = PrSystems::Register<FileSystem>();
		std::string_view engineAssetsPath = "EngineAssets";
		std::string_view gameAssetPath = "GameAssets";

		auto binView = pFileSystem->GetExecutablePath();
		auto sanitized = PrCore::PathUtils::Sanitize(binView.data());

		auto rootEngine = PrCore::PathUtils::RemoveSubFolderInPlace(sanitized, 2);
		auto engineAssets = PrCore::PathUtils::MakePath(rootEngine, engineAssetsPath);
		pFileSystem->SetEngineRoot(rootEngine);
		pFileSystem->SetEngineAssetsPath(engineAssets);
		pFileSystem->MountDir(engineAssets);

		// This is going to be moved to PrGame system
		auto gameAssets = PrCore::PathUtils::MakePath(rootEngine, gameAssetPath);
		pFileSystem->SetGameAssetsPath(gameAssets);
		pFileSystem->MountDir(gameAssets);
		pFileSystem->SetWriteDir(gameAssets);

		//-----------------------
		// Init Event System
		PRLOG_INFO("Init Event Manager");
		PrSystems::Register<EventManager>();

		//-----------------------
		// Init Resource System
		PRLOG_INFO("Init Resource System");
		auto pResourceSystem = PrSystems::Register<ResourceSystem>();

		{
			using namespace PrRenderer;
			auto textureDatabase = std::make_unique<ResourceDatabase>();
			textureDatabase->RegisterLoader(".png", std::make_unique<Texture2DLoader>());
			textureDatabase->RegisterLoader(".jpg", std::make_unique<Texture2DLoader>());
			textureDatabase->RegisterLoader(".tga", std::make_unique<Texture2DLoader>());
			textureDatabase->RegisterLoader(".hdr", std::make_unique<Texture2DLoader>());
			pResourceSystem->RegisterDatabase<Texture>(std::move(textureDatabase));

			auto materialLoader = std::make_unique<ResourceDatabase>();
			materialLoader->RegisterLoader(".mat", std::make_unique<MaterialLoader>());
			pResourceSystem->RegisterDatabase<Material>(std::move(materialLoader));

			auto shaderLoader = std::make_unique<ResourceDatabase>();
			shaderLoader->RegisterLoader(".shader", std::make_unique<ShaderLoader>());
			pResourceSystem->RegisterDatabase<Shader>(std::move(shaderLoader));

			auto meshLoader = std::make_unique<ResourceDatabase>();
			meshLoader->RegisterLoader(".obj", std::make_unique<MeshOBJLoader>());
			pResourceSystem->RegisterDatabase<Mesh>(std::move(meshLoader));

			auto cubemapDatabase = std::make_unique<ResourceDatabase>();
			cubemapDatabase->RegisterLoader(".cubemap", std::make_unique<BasicCubemapLoader>());
			cubemapDatabase->RegisterLoader(".hdr", std::make_unique<HdrCubemapLoader>());
			pResourceSystem->RegisterDatabase<Cubemap>(std::move(cubemapDatabase));
		}

		//-----------------------
		// Init Window
		PRLOG_INFO("Init Window");
		ConfigFile contexConfig;
		if (contexConfig.OpenFromFile(GraphicConfig))
		{
			WindowContext context;
			context.debugMode = contexConfig.GetSetting<bool>("debugMode");
			context.forwardCompatibility = contexConfig.GetSetting<bool>("forwardCompatibility");
			context.multiSampling = contexConfig.GetSetting("multiSampling");
			context.versionMinor = contexConfig.GetSetting("versionMinor");
			context.versionMajor = contexConfig.GetSetting("versionMajor");

			WindowSettings windowSettings;
			windowSettings.title = contexConfig.GetSetting<std::string>("title");
			windowSettings.height = contexConfig.GetSetting("height");
			windowSettings.width = contexConfig.GetSetting("width");
			windowSettings.fullScreen = contexConfig.GetSetting<bool>("fullScreen");
			windowSettings.resizable = contexConfig.GetSetting<bool>("resizable");
			windowSettings.decorated = contexConfig.GetSetting<bool>("decorated");
			windowSettings.vSync = contexConfig.GetSetting<bool>("vSync");
			windowSettings.iconPath = contexConfig.GetSetting<std::string>("iconPath");

			PrSystems::Register<IWindow, GLWindow>(context, windowSettings);
		}
		else
		{
			PRLOG_ERROR("Cannot open graphic config file: {0}", GraphicConfig);
			return false;
		}

		//-----------------------
		// Init Renderer System
		PRLOG_INFO("Init Render System");
		ConfigFile rendererConfig;
		if (rendererConfig.OpenFromFile(RendererConfig))
		{
			PrRenderer::RendererSettings rendererSettings;
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, dirLightMaxShadows);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, dirLightShadowsMapSize);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, dirLightCombineMapSize);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, dirLightShadowBias);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, dirLightCascadeExtend);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, dirLightSize);

			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, pointLightMaxShadows);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, pointLightShadowMapSize);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, pointLightCombineShadowMapSize);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, pointLightShadowBias);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, pointLightSize);

			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, spotLightMaxShadows);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, spotLightShadowMapSize);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, spotLightCombineShadowMapSize);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, spotLightShadowBias);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, spotLightSize);

			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, mainLightShadowMapSize);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, mainLightShadowCombineMapSize);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, mainLightShadowBias);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, mainLightSize);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, mainLightBlendDist);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, mainLightCascadeExtend);

			rendererSettings.cascadeShadowBorders[0] = rendererConfig.GetSetting<float>("CSMBorder1");
			rendererSettings.cascadeShadowBorders[1] = rendererConfig.GetSetting<float>("CSMBorder2");
			rendererSettings.cascadeShadowBorders[2] = rendererConfig.GetSetting<float>("CSMBorder3");
			rendererSettings.cascadeShadowBorders[3] = rendererConfig.GetSetting<float>("CSMBorder4");

			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, ambientColor);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, ambientIntensity);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, skyColor);

			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, enableFog);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, fogColor);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, fogDencity);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, fogMaxDistance);

			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, enableFXAAA);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, FXAAThreasholdMax);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, FXAAThreasholdMin);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, FXAAEdgeIterations);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, FXAASubpixelQuiality);

			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, enableSSAO);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, SSAOKenrelSize);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, SSAORadius);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, SSAObias);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, SSAOMagnitude);
			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, SSAOBlureSize);

			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, enableInstancing);

			rendererConfig.GET_CONFIG_SETTING_NAME(rendererSettings, toneMappingExposure);

			rendererSettings.rendererAPI = PrRenderer::GraphicsAPI::OpenGL;

			PrSystems::Register<PrRenderer::IRenderFrontend, PrRenderer::DeferRenderFrontend>(rendererSettings);
		}
		else
		{
			PRLOG_ERROR("Cannot open renderer config file: {0}", RendererConfig);
			return false;
		}

		//-----------------------
		// Init Physics System
		PRLOG_INFO("Init Physics System");
		{
			PrPhysics::PhysicsSettings physSettings;
			PrSystems::Register<PrPhysics::PhysicsSystem>(physSettings);

			auto convexMeshDatabase = std::make_unique<ResourceDatabase>();
			convexMeshDatabase->RegisterLoader(".physc", std::make_unique<PrPhysics::ConvexMeshLoader>());
			pResourceSystem->RegisterDatabase<PrPhysics::IConvexMesh>(std::move(convexMeshDatabase));

			auto triangleMeshDatabase = std::make_unique<ResourceDatabase>();
			triangleMeshDatabase->RegisterLoader(".physt", std::make_unique<PrPhysics::TriangleMeshLoader>());
			pResourceSystem->RegisterDatabase<PrPhysics::ITriangleMesh>(std::move(triangleMeshDatabase));
		}

		//-----------------------
		// Init Audio System
		PRLOG_INFO("Init Audio System");
		{
			PrSystems::Register<PrAudio::IAudioSystem, PrAudio::FmodAudioSystem>();
			auto soundBankDatabase = std::make_unique<ResourceDatabase>();
			soundBankDatabase->RegisterLoader(".bank", std::make_unique<PrAudio::SoundBankLoader>());
			pResourceSystem->RegisterDatabase<PrAudio::ISoundBank>(std::move(soundBankDatabase));
		}

		//-----------------------
		// Init Input Manager
		PRLOG_INFO("Init Input Manager");
		PrSystems::Register<InputManager>();

		//-----------------------
		// Init Scene Manager
		PRLOG_INFO("Init Scene Manager");
		PrSystems::Register<SceneManager>();

		//-----------------------
		// Init Context
		if (!m_context->OnInitalize(p_params))
		{
			PRLOG_ERROR("Cannot initalize context!");
			return false;
		}

		//-----------------------
		// Init Game Framework
		if (m_game = CreateGameFramework())
		{
			m_game->OnInitalize();
		}

		return true;
	}

	bool EngineCore::Run()
	{
		//-----------------------
		// PreFrame
		auto pClock = PrSystems::Get<Utils::Clock>();
		auto pWindow = PrSystems::Get<IWindow>();
		auto pRenderer = PrSystems::Get<PrRenderer::IRenderFrontend>();

		float deltaTime = pClock->GetUnscaledDeltaTime();

		//-----------------------
		// Frame Update

		//-----------------------
		// Input and Window Update 
		PrSystems::Get<PrCore::InputManager>()->ResetFlags();
		pWindow->PollEvents();

		//-----------------------
		// Context Update
		if (!m_context->OnUpdate(deltaTime))
			return false;

		//-----------------------
		// Scene logic update
		if (m_game && !m_game->OnUpdate(deltaTime))
			return false;

		auto scene = PrSystems::Get<SceneManager>()->GetActiveScene();
		if (scene)
		{
			scene->OnEnable();

			scene->Update(deltaTime);

			// Fix Time Physics Update
			// Max 5 frames accumulation to avoid physics artefacts
			m_physicsStepAccumulator = std::min(m_physicsStepAccumulator + deltaTime, m_physicsFixStep * m_physicsMaxStepsPerFrame);
			while (m_physicsStepAccumulator >= m_physicsFixStep)
			{
				scene->PhysicsUpdate(m_physicsFixStep);
				scene->FixUpdate(m_physicsFixStep);
				m_physicsStepAccumulator -= m_physicsFixStep;
			}

			scene->LateUpdate(deltaTime);

			scene->UpdateHierrarchicalEntities(deltaTime);

			//-----------------------
			// Audio Update
			scene->AudioUpdate(deltaTime);

			//-----------------------
			// Move world to renderer
			scene->RenderUpdate(deltaTime);

			scene->OnDisable();
		}

		//-----------------------
		// Renderer Update
		auto pRendererBackend = pRenderer->GetRendererBackend();
		pRenderer->BuildFrame();
		pRendererBackend->PreparePipeline();
		pRendererBackend->Render();
		pRendererBackend->PostRender();
		pWindow->SwapBuffers();
		pRenderer->PrepareFrame();

		//-----------------------
		// Frame Cleanup
		if (scene)
		{
			scene->CleanDestroyedEntities();
			scene->PhysicsCleanup(deltaTime);
		}

		//-----------------------
		// Post Frame
		pClock->Tick();

		return !m_context->ShouldClose();
	}

	void EngineCore::Terminate()
	{
		if (m_game)
			m_game->OnTerminate();

		m_context->OnTerminate();

		PRLOG_INFO("Terminating EngineCore");
		PRLOG_INFO("Terminating Scene Manager");
		PrSystems::Unregister<SceneManager>();

		PRLOG_INFO("Terminating Input Manager");
		PrSystems::Unregister<InputManager>();

		PRLOG_INFO("Terminating Audio System");
		{
			PrSystems::Get<ResourceSystem>()->RemoveAll<PrAudio::ISoundBank>();
			PrSystems::Get<ResourceSystem>()->UnregisterLoader<PrAudio::ISoundBank>(".bank");
			PrSystems::Unregister<PrAudio::IAudioSystem>();
		}

		PRLOG_INFO("Terminating Physics System");
		{
			PrSystems::Get<ResourceSystem>()->RemoveAll<PrPhysics::IConvexMesh>();
			PrSystems::Get<ResourceSystem>()->UnregisterLoader<PrPhysics::IConvexMesh>(".physc");
			PrSystems::Get<ResourceSystem>()->RemoveAll<PrPhysics::ITriangleMesh>();
			PrSystems::Get<ResourceSystem>()->UnregisterLoader<PrPhysics::ITriangleMesh>(".physt");
			PrSystems::Unregister<PrPhysics::PhysicsSystem>();
		}

		PRLOG_INFO("Terminating Render System");
		{
			auto pResourceSystem = PrSystems::Get<ResourceSystem>();
			pResourceSystem->RemoveAll<PrRenderer::Material>();
			pResourceSystem->RemoveAll<PrRenderer::Mesh>();
			pResourceSystem->RemoveAll<PrRenderer::Cubemap>();
			pResourceSystem->RemoveAll<PrRenderer::Texture>();
			pResourceSystem->RemoveAll<PrRenderer::Shader>();
		}
		PrSystems::Unregister< PrRenderer::IRenderFrontend>();

		PRLOG_INFO("Terminating Window");
		PrSystems::Unregister<IWindow>();

		PRLOG_INFO("Terminating Resource System");
		PrSystems::Unregister<ResourceSystem>();

		PRLOG_INFO("Terminating Event Manager");
		PrSystems::Unregister<EventManager>();

		PRLOG_INFO("Terminating File System");
		PrSystems::Unregister<FileSystem>();

		PRLOG_INFO("Terminating Job System");
		PrSystems::Unregister<JobSystem>();

		PRLOG_INFO("Terminating Thread System");
		PrSystems::Unregister<ThreadSystem>();

		PRLOG_INFO("Terminating Clock");
		PrSystems::Unregister<PrCore::Utils::Clock>();

		PRLOG_INFO("Terminating Logger");
		PRLOG_INFO("Say goodbye to PearlEngine. See you soon");
		PrSystems::Unregister<PrCore::Utils::ILogger>();
	}

	EngineCorePtr CreateEngineCore(std::unique_ptr<IContext>&& p_context)
	{
		return std::make_unique<EngineCore>(std::move(p_context));
	}
}