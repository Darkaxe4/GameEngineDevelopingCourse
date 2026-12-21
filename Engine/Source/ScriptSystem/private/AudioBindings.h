#pragma once

struct lua_State;

namespace GameEngine::ScriptSystem
{
	void RegisterAudioBindings(lua_State* L);
}
