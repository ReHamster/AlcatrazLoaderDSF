#pragma once

#include <algorithm>

#include <shlwapi.h>

#pragma comment(lib, "shlwapi.lib")

// Finds out if the game runs changed Lua scripts. Such game plays online only with other changed ones
// and its records are not saved, see the server.
namespace GameMods
{
	// Top bit in the numbers sent to the server, the game does not use it
	static constexpr int kModifiedFlag = INT_MIN;

	static bool s_isModified = false;

	// All Scripts*.fchunk of the game 1.04.1114, FNV-1a of the script chunk
	static constexpr uint32_t kOriginalScripts[] = {
		0xB1508384,	// ScriptsActionActivities
		0xE1C1445A,	// ScriptsChallenges
		0xA97D06D4,	// ScriptsChapter1
		0xA6155CA3,	// ScriptsChapter2
		0xA72DC5C7,	// ScriptsChapter3
		0x1BB2C4B0,	// ScriptsChapter4
		0xD0CF8E5E,	// ScriptsChapter5
		0x7E3C579A,	// ScriptsChapter6
		0xD545EB60,	// ScriptsChapter7
		0x17A2500C,	// ScriptsCompetitive
		0x4F4947C1,	// ScriptsCore
		0x01C4D58D,	// ScriptsEpilogue
		0xA8BE56F2,	// ScriptsExposition
		0x6523219E,	// ScriptsFinale
		0x61E09EE0,	// ScriptsLuaScripts
		0x17CA51FB,	// ScriptsRaceActivities
		0x6ACD28C4,	// ScriptsSplitScreen
		0x342A19A9,	// ScriptsStuntActivities
		0xACDF3E84,	// ScriptsTutorials
	};

	inline void CheckScriptPackage(const void* data, unsigned int bufferSize)
	{
		// the buffer is longer than the chunk and has garbage at the end
		const unsigned int size = min(((const uint32_t*)data)[1], bufferSize);

		uint32_t hash = 0x811C9DC5;
		for (unsigned int i = 0; i < size; ++i)
			hash = (hash ^ ((const uint8_t*)data)[i]) * 0x01000193;

		if (std::find(std::begin(kOriginalScripts), std::end(kOriginalScripts), hash) == std::end(kOriginalScripts))
			s_isModified = true;
	}

	// Mods are loaded from the disk. The game takes its scripts from packages, except for regionArtStatus.lua.
	// DriverNGHook itself does not change the game
	inline void CheckScriptFile(const char* fileName)
	{
		if (!StrStrIA(fileName, "DriverNGHook") && !StrStrIA(fileName, "bootstrap.lua") && !StrStrIA(fileName, "regionArtStatus.lua"))
			s_isModified = true;
	}
}
