#include <AudioManager.h>

namespace GameEngine::AudioSystem
{
	AudioManager* AudioManager::GetInstance()
	{
		static AudioManager instance;
		return &instance;
	}

	AudioManager::~AudioManager()
	{
		Shutdown();
	}
}
