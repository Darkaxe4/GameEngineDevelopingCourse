#include <AudioManager.h>
#include <FileSystem.h>
#include <Camera.h>
#include <DefaultGeometry.h>
#include <EntityManager.h>
#include <Game.h>
#include <GUIContext.h>
#include <Input/InputHandler.h>

namespace GameEngine
{
	Game::Game(
		std::function<bool()> PlatformLoopFunc
	) :
		PlatformLoop(PlatformLoopFunc)
	{
		Core::g_MainCamera = new Core::Camera();
		Core::g_MainCamera->SetPosition(Math::Vector3f(0.0f, 12.0f, -10.0f));
		Core::g_MainCamera->SetViewDir(Math::Vector3f(0.0f, -6.0f, 12.0f));

		m_renderThread = std::make_unique<Render::RenderThread>();

		GUI::GUIContext::GetInstance()->PlatformInit();

		m_EntityManager = std::make_unique<EntitySystem::EntityManager>(m_renderThread.get());
		AudioSystem::AudioManager::GetInstance()->Init(Core::g_FileSystem->GetFilePath("Audio/Banks"));
		m_GameFramework = std::make_unique<GameFramework>(m_EntityManager->GetWorld());
		m_ScriptManager = std::make_unique<ScriptSystem::ScriptManager>(m_EntityManager->GetWorld());
	}

	Game::~Game()
	{
		m_ScriptManager.reset();
		m_GameFramework.reset();
		AudioSystem::AudioManager::GetInstance()->Shutdown();
	}

	void Game::Run()
	{
		assert(PlatformLoop != nullptr);

		m_GameTimer.Reset();

		m_renderThread->WaitForRenderEngineToInit();

		Core::g_GUIWindowsCallback = [](Core::PackedVariables& packedVariables) { return GUI::GUIContext::GetInstance()->UpdateInput(packedVariables); };

		bool quit = false;
		while (!quit)
		{
			m_GameTimer.Tick();
			float dt = m_GameTimer.GetDeltaTime();

			Core::g_MainWindowsApplication->Update();

			Update(dt);

			m_renderThread->OnEndFrame();

			// The most common idea for such a loop is that it returns false when quit is required, or true otherwise
			quit = !PlatformLoop();
		}
	}

	void Game::Update(float dt)
	{
		m_EntityManager->Update(dt);
		m_ScriptManager->Update(dt);
		m_GameFramework->Update(dt);
		AudioSystem::AudioManager::GetInstance()->Update();

		// Should be updated last since a lot of logic is binned to the input handler
		Core::InputHandler::GetInstance()->Update(dt);
	}
}