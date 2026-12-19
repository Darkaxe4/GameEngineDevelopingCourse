#pragma once

#include <AudioSystem/export.h>
#include <cstdint>
#include <filesystem>

namespace GameEngine::AudioSystem
{
	class AUDIO_SYSTEM_API AudioManager final
	{
	public:
		using PlayingID = std::uint32_t;

		static AudioManager* GetInstance();

		AudioManager(const AudioManager&) = delete;
		AudioManager& operator=(const AudioManager&) = delete;

		bool Init(const std::filesystem::path& bankPath);
		void Shutdown();
		bool IsInitialized() const;
		void Update();

		bool LoadBank(const char* name);
		bool UnloadBank(const char* name);
		PlayingID PostEvent(const char* name);
		void Stop(PlayingID playingID, int fadeMilliseconds = 0);

	private:
		AudioManager() = default;
		~AudioManager();
	};
}
