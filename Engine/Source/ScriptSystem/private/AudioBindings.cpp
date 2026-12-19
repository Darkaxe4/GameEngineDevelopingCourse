#include <AudioBindings.h>
#include <AudioManager.h>
#include <lua.hpp>
#include <climits>

namespace GameEngine::ScriptSystem
{
	namespace
	{
		using AudioSystem::AudioManager;

		int IsInitialized(lua_State* L)
		{
			lua_pushboolean(L, AudioManager::GetInstance()->IsInitialized());
			return 1;
		}

		int LoadBank(lua_State* L)
		{
			lua_pushboolean(L, AudioManager::GetInstance()->LoadBank(luaL_checkstring(L, 1)));
			return 1;
		}

		int UnloadBank(lua_State* L)
		{
			lua_pushboolean(L, AudioManager::GetInstance()->UnloadBank(luaL_checkstring(L, 1)));
			return 1;
		}

		int PostEvent(lua_State* L)
		{
			lua_pushinteger(L, AudioManager::GetInstance()->PostEvent(luaL_checkstring(L, 1)));
			return 1;
		}

		int Stop(lua_State* L)
		{
			lua_Integer id = luaL_checkinteger(L, 1);
			lua_Integer fade = luaL_optinteger(L, 2, 0);
			luaL_argcheck(L, id >= 0 && id <= UINT32_MAX, 1, "invalid playing ID");
			luaL_argcheck(L, fade >= 0 && fade <= INT_MAX, 2, "invalid fade duration");
			AudioManager::GetInstance()->Stop(static_cast<AudioManager::PlayingID>(id), static_cast<int>(fade));
			return 0;
		}
	}

	void RegisterAudioBindings(lua_State* L)
	{
		const luaL_Reg functions[] = {
			{ "IsInitialized", IsInitialized },
			{ "LoadBank", LoadBank },
			{ "UnloadBank", UnloadBank },
			{ "PostEvent", PostEvent },
			{ "Stop", Stop },
			{ nullptr, nullptr }
		};
		luaL_newlib(L, functions);
		lua_setglobal(L, "Audio");
	}
}
