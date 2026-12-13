#pragma once
#include <Geode/binding/GJGameLevel.hpp>

// discord-rpc only ships Windows/macOS/Linux IPC transports (it talks to a
// local Discord desktop client over a named pipe / unix socket). There is no
// Discord desktop client running alongside the game on Android, so the whole
// feature is compiled out there. See CMakeLists.txt: the discord-rpc
// dependency itself is only fetched/linked `if (NOT ANDROID)`.
#ifndef GEODE_IS_ANDROID
#include <discord_register.h>
#include <discord_rpc.h>
#endif

namespace DiscordRPCManager
{
	enum class State
	{
		PLAYING_LEVEL,
		EDITING_LEVEL,
		DEFAULT
	};

	inline const char* clientID = "1055528380956672081";

	inline std::string playerName = "";
	inline long long rpcStartTime = 0;
	inline long long levelStartTime = 0;
	inline bool hasInit = false;

	void init();
	void updateState();
	void updateRPC(State, GJGameLevel* = nullptr);

#ifndef GEODE_IS_ANDROID
	const char* getLevelDifficultyAssetName(GJGameLevel*);

	void handleDiscordReady(const DiscordUser*);
	void handleDiscordError(int, const char*);
	void handleDiscordDisconnected(int, const char*);
#endif
};
