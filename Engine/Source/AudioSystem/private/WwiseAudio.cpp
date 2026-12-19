#include <AudioManager.h>

#include <AK/SoundEngine/Common/AkMemoryMgr.h>
#include <AK/SoundEngine/Common/AkMemoryMgrModule.h>
#include <AK/SoundEngine/Common/AkSoundEngine.h>
#include <AK/SoundEngine/Common/AkStreamMgrModule.h>
#include <AK/MusicEngine/Common/AkMusicEngine.h>
#include <AK/Plugin/AkVorbisDecoderFactory.h>
#include <AK/Plugin/AkOpusDecoderFactory.h>
#include <AkFilePackageLowLevelIODeferred.h>

#include <cstdio>
#include <unordered_map>
#include <string>
#include <windows.h>

namespace GameEngine::AudioSystem
{
	namespace
	{
		constexpr AkGameObjectID Listener = 1;
		constexpr AkGameObjectID Emitter = 2;

		CAkFilePackageLowLevelIODeferred g_IO;
		std::unordered_map<std::string, AkBankID> g_Banks;
		bool g_MemoryReady = false;
		bool g_StreamReady = false;
		bool g_IOReady = false;
		bool g_SoundReady = false;
		bool g_MusicReady = false;
		bool g_Initialized = false;

		bool Check(AKRESULT result, const char* operation)
		{
			if (result == AK_Success)
			{
				return true;
			}

			char message[512];
			std::snprintf(message, sizeof(message), "Wwise: %s failed (AKRESULT %d)\n",
				operation, static_cast<int>(result));
			OutputDebugStringA(message);
			return false;
		}

		template <typename IOHook>
		AKRESULT SetBankPath(IOHook& io, const AkOSChar* path)
		{
			if constexpr (requires { io.SetBasePath(path); })
			{
				return io.SetBasePath(path);
			}
			else
			{
				return io.AddBasePath(path);
			}
		}

		bool Start(const std::filesystem::path& bankPath)
		{
			AkMemSettings memorySettings;
			AK::MemoryMgr::GetDefaultSettings(memorySettings);
			g_MemoryReady = Check(AK::MemoryMgr::Init(&memorySettings), "MemoryMgr::Init");
			if (!g_MemoryReady)
			{
				return false;
			}

			AkStreamMgrSettings streamSettings;
			AK::StreamMgr::GetDefaultSettings(streamSettings);
			g_StreamReady = AK::StreamMgr::Create(streamSettings) != nullptr;
			if (!g_StreamReady)
			{
				OutputDebugStringA("Wwise: StreamMgr::Create failed\n");
				return false;
			}

			AkDeviceSettings deviceSettings;
			AK::StreamMgr::GetDefaultDeviceSettings(deviceSettings);
			g_IOReady = Check(g_IO.Init(deviceSettings), "IO::Init");
			if (!g_IOReady || !Check(SetBankPath(g_IO, bankPath.c_str()), "SetBasePath"))
			{
				return false;
			}

			AkInitSettings settings;
			AkPlatformInitSettings platformSettings;
			AK::SoundEngine::GetDefaultInitSettings(settings);
			AK::SoundEngine::GetDefaultPlatformInitSettings(platformSettings);
			g_SoundReady = Check(AK::SoundEngine::Init(&settings, &platformSettings), "SoundEngine::Init");
			if (!g_SoundReady)
			{
				return false;
			}

			g_MusicReady = Check(AK::MusicEngine::Init(nullptr), "MusicEngine::Init");
			AkBankID initBank = AK_INVALID_BANK_ID;
			return g_MusicReady
				&& Check(AK::SoundEngine::RegisterGameObj(Listener), "Register listener")
				&& Check(AK::SoundEngine::RegisterGameObj(Emitter), "Register emitter")
				&& Check(AK::SoundEngine::SetDefaultListeners(&Listener, 1), "SetDefaultListeners")
				&& Check(AK::SoundEngine::LoadBank("Init.bnk", initBank), "Init.bnk");
		}
	}

	bool AudioManager::Init(const std::filesystem::path& bankPath)
	{
		if (!g_Initialized)
		{
			g_Initialized = Start(bankPath / "");
			if (!g_Initialized)
			{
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
		if (!g_Initialized || !name || !*name)
		{
			return false;
		}

		std::string bankName(name);
		if (!bankName.ends_with(".bnk"))
		{
			bankName += ".bnk";
		}
		if (g_Banks.contains(bankName))
		{
			return true;
		}

		AkBankID bank = AK_INVALID_BANK_ID;
		if (!Check(AK::SoundEngine::LoadBank(bankName.c_str(), bank), name))
		{
			return false;
		}

		g_Banks.emplace(bankName, bank);
		return true;
	}

	bool AudioManager::UnloadBank(const char* name)
	{
		if (!g_Initialized || !name || !*name)
		{
			return false;
		}

		std::string bankName(name);
		if (!bankName.ends_with(".bnk"))
		{
			bankName += ".bnk";
		}
		std::unordered_map<std::string, AkBankID>::iterator bank = g_Banks.find(bankName);
		if (bank == g_Banks.end() || !Check(AK::SoundEngine::UnloadBank(bank->second, nullptr), name))
		{
			return false;
		}

		g_Banks.erase(bank);
		return true;
	}

	AudioManager::PlayingID AudioManager::PostEvent(const char* name)
	{
		if (!g_Initialized || !name || !*name)
		{
			return 0;
		}

		AkPlayingID id = AK::SoundEngine::PostEvent(name, Emitter);
		if (id == AK_INVALID_PLAYING_ID)
		{
			OutputDebugStringA("Wwise: PostEvent failed for ");
			OutputDebugStringA(name);
			OutputDebugStringA("\n");
		}
		return id;
	}

	void AudioManager::Stop(PlayingID playingID, int fadeMilliseconds)
	{
		if (g_Initialized && playingID != 0 && fadeMilliseconds >= 0)
		{
			AK::SoundEngine::ExecuteActionOnPlayingID(AK::SoundEngine::AkActionOnEventType_Stop, playingID, fadeMilliseconds);
		}
	}
}
