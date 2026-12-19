#pragma once

#include <World/export.h>

#include <LevelObject.h>

namespace GameEngine::World
{
	class WORLD_API Level final
	{
	public:
		using LevelObjectList = std::vector<LevelObject>;

	public:
		Level() = delete;
		Level(std::string& name);
		~Level() = default;

	public:
		void AddLevelObject(const LevelObject& levelObject);
		const LevelObjectList& GetLevelObjects() const { return m_LevelObjectList; }
		LevelObjectList& GetLevelObjects() { return m_LevelObjectList; }

		const std::string& GetName() const { return m_Name; }

		void SetSoundBank(const std::string& soundBank)
		{
			m_SoundBank = soundBank;
		}

		void SetAmbient(const std::string& ambient)
		{
			m_Ambient = ambient;
		}

		const std::string& GetSoundBank() const { return m_SoundBank; }
		const std::string& GetAmbient() const { return m_Ambient; }


	private:
		std::string m_Name;
		LevelObjectList m_LevelObjectList;

		std::string m_SoundBank;
		std::string m_Ambient;
	};
}