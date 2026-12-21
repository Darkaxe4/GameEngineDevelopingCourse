#include <AudioManager.h>

#include <AK/SoundEngine/Common/AkMemoryMgr.h>
#include <AK/SoundEngine/Common/AkMemoryMgrModule.h>
#include <AK/SoundEngine/Common/AkSoundEngine.h>
#include <AK/SoundEngine/Common/AkStreamMgrModule.h>
#include <AK/MusicEngine/Common/AkMusicEngine.h>
#include <AK/Plugin/AkVorbisDecoderFactory.h>
#include <AK/Plugin/AkOpusDecoderFactory.h>
#include <AkFilePackageLowLevelIODeferred.h>

#include <FileSystem.h>
#include <Debug/Console.h>

namespace GameEngine::AudioSystem
{
	namespace
	{
		struct AudioGameObject final
		{
			static constexpr AkGameObjectID Listener = 1;
			static constexpr AkGameObjectID GlobalEmitter = 2;
		};

		CAkFilePackageLowLevelIODeferred g_IO;
		std::unordered_map<std::string, AkBankID> g_Banks;
		
		
		bool g_MemoryReady = false;
		bool g_StreamReady = false;
		bool g_IOReady = false;
		bool g_SoundReady = false;
		bool g_MusicReady = false;
		bool g_Initialized = false;

		bool Check(AKRESULT result)
		{
			return result == AK_Success;
		}


		bool Start()
		{
			const Core::FileSystem::Path bankPath = Core::g_FileSystem->GetAudioPath("Banks");

			AkMemSettings memorySettings;
			AK::MemoryMgr::GetDefaultSettings(memorySettings);
			g_MemoryReady = Check(AK::MemoryMgr::Init(&memorySettings));
			if (!g_MemoryReady)
			{
				assert( ! "Could not create the memory manager.");
				return false;
			}

			AkStreamMgrSettings streamSettings;
			AK::StreamMgr::GetDefaultSettings(streamSettings);
			g_StreamReady = AK::StreamMgr::Create(streamSettings) != nullptr;
			if (!g_StreamReady)
			{
				assert( ! "Could not create the stream manager.");
				return false;
			}

			AkDeviceSettings deviceSettings;
			AK::StreamMgr::GetDefaultDeviceSettings(deviceSettings);
			g_IOReady = Check(g_IO.Init(deviceSettings));
			if (!g_IOReady)
			{
				assert(!"Could not initialize the IO System.");
				return false;
			}

			if (!Check(g_IO.SetBasePath(bankPath.c_str())))
			{
				assert(!"Could not set the path to soundbanks.");
				return false;
			}

			AkInitSettings settings;
			AkPlatformInitSettings platformSettings;
			AK::SoundEngine::GetDefaultInitSettings(settings);
			AK::SoundEngine::GetDefaultPlatformInitSettings(platformSettings);
			g_SoundReady = Check(AK::SoundEngine::Init(&settings, &platformSettings));
			if (!g_SoundReady)
			{
				assert(!"Could not initialize the Sound Engine.");
				return false;
			}

			g_MusicReady = Check(AK::MusicEngine::Init(nullptr));
			assert(g_MusicReady && "Could not initialize the Music Engine.");

			AkBankID initBank = AK_INVALID_BANK_ID;
			return g_MusicReady
				&& Check(AK::SoundEngine::RegisterGameObj(AudioGameObject::Listener))
				&& Check(AK::SoundEngine::RegisterGameObj(AudioGameObject::GlobalEmitter))
				&& Check(AK::SoundEngine::SetDefaultListeners(&AudioGameObject::Listener, 1))
				&& Check(AK::SoundEngine::LoadBank("Init.bnk", initBank));
		}
	}

	bool AudioManager::Init()
	{
		if (!g_Initialized)
		{
			g_Initialized = Start();
			if (!g_Initialized)
			{
				assert ( ! "Fatal: Could not initialize the Sound Engine.");
				Shutdown();
			}
		}

		return g_Initialized;
	}

	void AudioManager::Shutdown()
	{
		g_Initialized = false;
		g_Banks.clear();
		if (g_SoundReady)
		{
			AK::SoundEngine::StopAll();
			AK::SoundEngine::RenderAudio();
			AK::SoundEngine::ClearBanks();
			AK::SoundEngine::UnregisterAllGameObj();
		}
		if (g_MusicReady)
		{
			AK::MusicEngine::Term();
			g_MusicReady = false;
		}
		if (g_SoundReady)
		{
			AK::SoundEngine::Term();
			g_SoundReady = false;
		}
		if (g_IOReady)
		{
			g_IO.Term();
			g_IOReady = false;
		}
		if (g_StreamReady)
		{
			AK::IAkStreamMgr::Get()->Destroy();
			g_StreamReady = false;
		}
		if (g_MemoryReady)
		{
			AK::MemoryMgr::Term();
			g_MemoryReady = false;
		}
	}

	bool AudioManager::IsInitialized() const
	{
		return g_Initialized;
	}

	void AudioManager::Update()
	{
		if (g_Initialized)
		{
			AK::SoundEngine::RenderAudio();
		}
	}

	bool AudioManager::LoadBank(const char* name)
	{
		assert(g_Initialized);
		assert(name != nullptr);
		std::string bankName(name);
		assert(bankName.ends_with(".bnk"));

		if (g_Banks.contains(bankName))
		{
			return true;
		}

		AkBankID bank = AK_INVALID_BANK_ID;
		if (!Check(AK::SoundEngine::LoadBank(bankName.c_str(), bank)))
		{
			return false;
		}

		g_Banks.emplace(bankName, bank);

		Core::Console::PrintDebug(
			"[Wwise] Loaded bank: {}. ID = {}",
			bankName,
			bank
		);
		return true;
	}

	bool AudioManager::UnloadBank(const char* name)
	{
		assert(g_Initialized);
		assert(name != nullptr);
		std::string bankName(name);
		assert(bankName.ends_with(".bnk"));

		std::unordered_map<std::string, AkBankID>::iterator bank = g_Banks.find(bankName);
		if (bank == g_Banks.end() || !Check(AK::SoundEngine::UnloadBank(bank->second, nullptr)))
		{
			return false;
		}

		g_Banks.erase(bank);
		return true;
	}

	AudioManager::PlayingID AudioManager::PostEvent(const char* name)
	{
		assert(g_Initialized);
		assert(name != nullptr);

		AkPlayingID id = AK::SoundEngine::PostEvent(name, AudioGameObject::GlobalEmitter);
		if (id == AK_INVALID_PLAYING_ID)
		{
			Core::Console::PrintDebug("Wwise: PostEvent failed for {}", name);
		}
		return id;
	}

	void AudioManager::Stop(PlayingID playingID, int fadeMilliseconds)
	{
		assert (g_Initialized);
		if (playingID != 0 && fadeMilliseconds >= 0)
		{
			AK::SoundEngine::ExecuteActionOnPlayingID(AK::SoundEngine::AkActionOnEventType_Stop, playingID, fadeMilliseconds);
		}
	}
}
