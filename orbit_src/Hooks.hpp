#pragma once

#include "Objects/AlcatrazConfig.hpp"
#include "Helpers/Failure.hpp"
#include "Utils/Singleton.hpp"

#include "ProfileManager.hpp"
#include "ExceptionHandler.hpp"
#include "PortMapping.hpp"
#include "GameMods.hpp"
#include "VoiceChat.hpp"

#include <detours.h>


class SandboxSelector {
public:
	// Default constructor in case if needed
	SandboxSelector()
	{
		strcpy_s(m_cOnlineConfigKey, 64, "885642bfde8842b79bbcf2c1f8102403");
		strcpy_s(m_cSandboxKey, 32, "w6kAtr3T");
		strcpy_s(m_cSandboxName, 32, "PC Sandbox PA");
		m_iSandboxTrackingID = 4;
	}

	char m_cOnlineConfigKey[64];
	char m_cSandboxKey[32];
	char m_cSandboxName[32];
	unsigned __int8 m_iSandboxTrackingID;
};

struct SDisplayMode
{
	uint width;
	uint height;
	uint frequency;
	uint bitsPerPixel;
};

namespace driveplatform {
	enum EFilteringMode : int
	{
		EFilteringMode_None = 0x0,
		EFilteringMode_BiLinear = 0x1,
		EFilteringMode_TriLinear = 0x2,
		EFilteringMode_Invalid = 0x3,
	};
}

struct SRendererSettings
{
	SDisplayMode displayMode;
	float gammaR;
	float gammaG;
	float gammaB;
	bool enableVSync;
	bool enablePreciseVSync;
	bool enableAntialiasing;
	bool enableRadialBlur;
	driveplatform::EFilteringMode filteringMode;
	uint vsyncCount;
	int _unknown;
	int pcRenderQuality;
};

struct SInitialisationParams
{
	SRendererSettings* settings;
	void* hWindow;
	bool bWindowed;
};

class IRenderer {
	void* vtbl;
public:
	SInitialisationParams m_InitialisationParams;
	// others aren't yet needed...
};

namespace Quazal {
	struct URLProbe
	{
		char _unknown[0x90];
		int m_tiPingTime;			// -1 until the station answers
		char _unknown2[0xC];
		bool m_bRequestRemoteProbe;	// ask the server to make the station probe us too
		char _unknown3[3];
		uint m_uiNbSentProbes;
	};
	static_assert(offsetof(URLProbe, m_tiPingTime) == 0x90, "URLProbe layout");
	static_assert(offsetof(URLProbe, m_bRequestRemoteProbe) == 0xA0, "URLProbe layout");
	static_assert(offsetof(URLProbe, m_uiNbSentProbes) == 0xA4, "URLProbe layout");

	struct URLProbeList
	{
		void* _unknown;
		CRITICAL_SECTION* m_csList;
		// others aren't yet needed...
	};

	struct NATTraversalEngine
	{
		char _unknown[0x10];
		URLProbeList m_lstURLProbe;
		// others aren't yet needed...
	};
}

// fuz::fixed_list<StatisticByPlayer, 47>
struct StatisticByPlayerList
{
	char* m_NextFreeNode;
	uint m_NumNodesFreed;
	uint m_Size;
	char m_Nodes[47][56];
	void* m_End[2];
};
static_assert(offsetof(StatisticByPlayerList, m_End) == 0xA54, "StatisticByPlayerList layout");

namespace Hermes {
	struct PartyService
	{
		char _unknown[0x2A8];
		uint m_idGathering;
		bool m_isInParty;
		char _unknown2[0xAF];
		uint m_numMembers;
	};
	static_assert(offsetof(PartyService, m_numMembers) == 0x35C, "PartyService layout");

	// comes when the player accepts an invitation to a party
	struct OnlineEventGameInviteData
	{
		void* _vtable;
		int _refCount;
		int m_type;
		int m_padIndex;
		void* _unknown[3];
		uint m_idGathering;		// this one is used by the game...
		uint m_idGathering2;	// ...and this is a copy
		uint m_idHost[2];
		const char* m_text;
	};
	static_assert(offsetof(OnlineEventGameInviteData, m_idGathering) == 0x1C, "OnlineEventGameInviteData layout");
	static_assert(sizeof(OnlineEventGameInviteData) == 0x30, "OnlineEventGameInviteData layout");
}

struct SessionManager
{
	char _unknown[0x5C];
	int m_gameVersion;
};

struct CNetworkStation
{
	char _unknown[0xA0];
	int m_stationID;	// -1 until the game session is ready
};

struct PartyManager
{
	enum EPrivacyType : int
	{
		EPrivacyType_Closed = 0,
		EPrivacyType_InviteOnly = 1,
		EPrivacyType_LeaderFriends = 2,
		EPrivacyType_PartyFriends = 3,
		EPrivacyType_Open = 4,
	};

	char _unknown[0x47C];
	Hermes::PartyService* m_partyService;
	char _unknown2[0x20];
	EPrivacyType m_privacyType;
};
static_assert(offsetof(PartyManager, m_privacyType) == 0x4A0, "PartyManager layout");

// keeps the status that friends see on Xbox: menu, mission, multiplayer mode...
struct PresenceService
{
	void* _vtable;
	int m_phraseID;		// -1 when there is no status
	char _unknown[0x10];
	char m_text[0xFC];	// UTF-8, in the language of the game
};
static_assert(offsetof(PresenceService, m_text) == 0x18, "PresenceService layout");

// best results of the challenges are a part of the player's save file
struct ProfileSettings
{
	char _unknown[0x3120];
	uint m_challengeNeedsUpload[16];	// a bit for each of the results
	struct
	{
		int m_statID;	// -1 when not used
		float m_value;
	} m_challengeResults[500];
	char _unknown2[0x5AEE];
	bool m_isLoaded;
};
static_assert(offsetof(ProfileSettings, m_isLoaded) == 0x9BEE, "ProfileSettings layout");

struct CScriptLoadHelper
{
	char _unknown[0xAC78];
	void* m_pFileData;
	void* m_pMallocFileData;
	unsigned int m_uFileDataSize;
};

struct GameSingletons
{
	char _unknown[0x36C];
	ProfileSettings* m_profileSettings;
	char _unknown4[0x250];
	PresenceService* m_presenceService;
	char _unknown2[8];
	PartyManager* m_partyManager;
	char _unknown3[0x60];
	SessionManager* m_sessionManager;
};
static_assert(offsetof(GameSingletons, m_sessionManager) == 0x630, "GameSingletons layout");

namespace AlcatrazUplayR2
{
	static constexpr uintptr_t kOnlineConfigServiceHostPRODAddress = 0x016DD358;
	static constexpr uintptr_t kMutexNoOpAddr = 0x016DB582;
	static constexpr uintptr_t kGameSingletonsAddr = 0x00FE7228;
	static constexpr uintptr_t kLocalStationAddr = 0x011904E4;

	static char** s_OnlineConfigServiceHostPROD = reinterpret_cast<char**>(kOnlineConfigServiceHostPRODAddress);

	// Game functions. The second argument of __fastcall is a dummy (EDX) to match __thiscall.
	// Once hooked, the pointer leads to the original code.
	using WndProc_t = LRESULT(__stdcall*)(HWND, UINT, WPARAM, LPARAM);
	using IRendererLoadGraphicsIni_t = bool(__fastcall*)(IRenderer*);
	using SandboxSelectorConstructor_t = SandboxSelector*(__fastcall*)(SandboxSelector*);
	using FindProbe_t = Quazal::URLProbe*(__fastcall*)(Quazal::URLProbeList*, void*, const void*);
	using AddURLToProbe_t = bool(__fastcall*)(Quazal::NATTraversalEngine*, void*, const void*, bool);
	using AllocStatNode_t = void*(__fastcall*)(StatisticByPlayerList*, void*, const void*);
	using GetHostURLs_t = void(__fastcall*)(void*, void*, void*);
	using SessionManagerStep_t = void(__fastcall*)(SessionManager*);
	using ExitProcess_t = void(__stdcall*)(UINT);
	using BindSocket_t = bool(__fastcall*)(void*, void*, unsigned short, unsigned short*, unsigned int);
	using HermesMemcpy_t = void(__cdecl*)(void*, unsigned int, const void*, unsigned int);
	using NetworkMemoryManagerConstructor_t = void*(__fastcall*)(void*);
	using StatisticsSynchronizerStep_t = void(__fastcall*)(void*);
	using AcceptGameInvite_t = void(__fastcall*)(SessionManager*, void*, const Hermes::OnlineEventGameInviteData*);

	using ProcessScriptData_t = bool(__fastcall*)(CScriptLoadHelper*);
	using LuaLoadFile_t = int(__cdecl*)(void*, const char*);
	using ComputeSessionParams_t = void(__fastcall*)(void*, void*, void*, int, int);
	using AddStatisticsBoard_t = void(__cdecl*)(void*, int*);

	static WndProc_t origWndProc = (WndProc_t)0x008641C0;
	static IRendererLoadGraphicsIni_t origLoadGraphicsIni = (IRendererLoadGraphicsIni_t)0x00BAA8F0;
	static SandboxSelectorConstructor_t origSandboxSelectorConstructor = (SandboxSelectorConstructor_t)0x004CF530;
	static const FindProbe_t findProbe = (FindProbe_t)0x00985BA0;
	static AddURLToProbe_t origAddURLToProbe = (AddURLToProbe_t)0x0098FA40;
	static AllocStatNode_t origAllocStatNode = (AllocStatNode_t)0x004C8D20;
	static GetHostURLs_t origGetHostURLs = (GetHostURLs_t)0x004E0A40;
	static SessionManagerStep_t origSessionManagerStep = (SessionManagerStep_t)0x004A77A0;
	static ExitProcess_t origExitProcess = ExitProcess;
	static BindSocket_t origBindSocket = (BindSocket_t)0x00980C90;
	static HermesMemcpy_t origHermesMemcpy = (HermesMemcpy_t)0x009AE5D0;
	static NetworkMemoryManagerConstructor_t origNetworkMemoryManagerConstructor = (NetworkMemoryManagerConstructor_t)0x004A3B60;
	static StatisticsSynchronizerStep_t origStatisticsSynchronizerStep = (StatisticsSynchronizerStep_t)0x004D1AB0;
	static ProcessScriptData_t origProcessScriptData = (ProcessScriptData_t)0x0065A2C0;
	static LuaLoadFile_t origLuaLoadFile = (LuaLoadFile_t)0x00607800;
	static ComputeSessionParams_t origComputeSessionParams = (ComputeSessionParams_t)0x004B89D0;
	static AddStatisticsBoard_t origAddStatisticsBoard = (AddStatisticsBoard_t)0x00A470A0;
	static const AcceptGameInvite_t acceptGameInvite = (AcceptGameInvite_t)0x004A6A80;

	// The game was asked from Discord to join a party. Act as if the player accepted an invitation to it.
	inline void JoinDiscordParty(const char* secret)
	{
		const GameSingletons* game = *(const GameSingletons**)kGameSingletonsAddr;
		const Hermes::PartyService* party = game->m_partyManager->m_partyService;

		Hermes::OnlineEventGameInviteData invite = { 0 };
		if (sscanf_s(secret, "join-%u", &invite.m_idGathering) != 1)
			return;

		if (party->m_isInParty && party->m_idGathering == invite.m_idGathering)
			return;

		invite.m_type = 38;
		invite.m_idGathering2 = invite.m_idGathering;
		acceptGameInvite(game->m_sessionManager, nullptr, &invite);
	}

	// Runs every frame. Shows the status in Discord, with a button to join the party when friends are allowed to.
	inline void __fastcall SessionManagerStep_Hooked(SessionManager* self)
	{
		static char shownStatus[sizeof(PresenceService::m_text) + 16] = "";
		static uint shownParty = 0;
		static uint shownMembers = 0;

		const GameSingletons* game = *(const GameSingletons**)kGameSingletonsAddr;
		const PresenceService* gamePresence = game->m_presenceService;
		const PartyManager* partyManager = game->m_partyManager;
		const Hermes::PartyService* party = partyManager ? partyManager->m_partyService : nullptr;
		const bool canJoin = party && party->m_isInParty && partyManager->m_privacyType >= PartyManager::EPrivacyType_LeaderFriends;

		char status[sizeof(shownStatus)];
		sprintf_s(status, "%s%s", gamePresence && gamePresence->m_phraseID != -1 && gamePresence->m_text[0] ? gamePresence->m_text : "Started the game",
			GameMods::s_isModified ? " (modded)" : "");
		const uint partyId = canJoin ? party->m_idGathering : 0;
		const uint members = canJoin ? party->m_numMembers : 0;

		if (strcmp(status, shownStatus) != 0 || partyId != shownParty || members != shownMembers)
		{
			DiscordRichPresence presence = { 0 };
			char partyName[32], secret[32];

			if (partyId && members)
			{
				sprintf_s(partyName, "party-%u", partyId);
				sprintf_s(secret, "join-%u", partyId);
				presence.partyId = partyName;
				presence.partySize = members;
				presence.partyMax = 8;
				presence.joinSecret = secret;
			}

			auto& profile = Singleton<ProfileData>::Instance().Get();
			GetDiscordManager()->SetStatus(presence, (const char*)profile.AccountId, status);

			strcpy_s(shownStatus, status);
			shownParty = partyId;
			shownMembers = members;
		}

		GetDiscordManager()->UpdateDiscordConnection();

		origSessionManagerStep(self);
	}

	inline void InitDiscordRichPresence()
	{
		auto& config = Singleton<AlcatrazConfig>::Instance().Get();

		CDiscord::CreateInstance();
		CDiscord* mgr = GetDiscordManager();

		// Enable it, this needs to be set via a config file of some sort. 
		mgr->SetUseDiscord(config.discordRichPresence, JoinDiscordParty);
	}

	inline SandboxSelector* __fastcall SandboxSelectorConstructor_Hooked(SandboxSelector* self)
	{
		origSandboxSelectorConstructor(self);

		auto& profile = Singleton<ProfileData>::Instance().Get();

		if (profile.ServiceUrl.length() > 0)
		{
			// since it's pointer to string we can safely
			// replace it without copying into 28 char buffer
			*s_OnlineConfigServiceHostPROD = (char*)profile.ServiceUrl;

			// not that necessary but we can play with that one too
			// (maybe we have another Alcatraz server but on different port)
			strcpy_s(self->m_cOnlineConfigKey, 64, profile.ConfigKey);
			strcpy_s(self->m_cSandboxKey, 32, profile.SandboxAccessKey);
			strcpy_s(self->m_cSandboxName, 32, "DriverMadness Sandbox A");
		}

		InitDiscordRichPresence();

		return self;
	}

	inline bool IsSupportedGameVersion()
	{
		enum class GameVersion {
			DriverSanFrancisco_PC_1_0_4,
			// Not a version
			UnknownBuild = 0xDEAD
		};

		struct VersionDef
		{
			std::string Id;
			intptr_t StrAddr;
			bool Supported;
		};

		static constexpr size_t kMaxVersionLen = 32;
		static constexpr intptr_t kUnknownAddr = 0xDEADBEEF;

		static std::pair<GameVersion, VersionDef> PossibleGameVersions[] = {
			{ GameVersion::DriverSanFrancisco_PC_1_0_4, { "1.04.1114", 0x00DD6480, true } },
		};

		for (const auto p : PossibleGameVersions)
		{
			if (p.second.StrAddr == kUnknownAddr) continue; // SKip, unable to check it

			const auto valueInGame = reinterpret_cast<const char*>(p.second.StrAddr);
			if (valueInGame == p.second.Id)
				return true;
		}

		return false;
	}

	inline void GetDesktopRes(int& width, int& height)
	{
		HMONITOR monitor = MonitorFromWindow(GetDesktopWindow(), MONITOR_DEFAULTTONEAREST);
		MONITORINFO info = {};
		info.cbSize = sizeof(MONITORINFO);
		GetMonitorInfo(monitor, &info);

		width = info.rcMonitor.right - info.rcMonitor.left;
		height = info.rcMonitor.bottom - info.rcMonitor.top;
	}

	inline LRESULT WINAPI Hamster_WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		auto& config = Singleton<AlcatrazConfig>::Instance().Get();

		if (config.borderlessWindow && (msg == WM_SIZE || msg == WM_MOVE))
		{
			int desktopResW, desktopResH;
			GetDesktopRes(desktopResW, desktopResH);

			LONG lStyle = GetWindowLong(hWnd, GWL_STYLE);
			lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
			SetWindowLong(hWnd, GWL_STYLE, lStyle);

			static tagRECT REKT;
			REKT.left = 0;
			REKT.top = 0;
			REKT.right = desktopResW;
			REKT.bottom = desktopResH;
			SetWindowPos(hWnd, NULL, REKT.left, REKT.top, REKT.right, REKT.bottom, SWP_NOACTIVATE | SWP_NOZORDER);

			return 1;
		}

		// This one should fixes a bug that prevents launching the game 
		// BEFORE IFramework::Initialise() is called
		// otherwise original WndProc will try to access non-existent ESingletonType_OSControl (by poor programming)
		if(HIWORD(lParam) == WM_MOUSEMOVE)
		{
			return DefWindowProc(hWnd, msg, wParam, lParam);
		}

		return origWndProc(hWnd, msg, wParam, lParam);
	}

	inline bool __fastcall IRendererLoadGraphicsIni_Hooked(IRenderer* _this)
	{
		const bool result = origLoadGraphicsIni(_this);

		int desktopResW, desktopResH;
		GetDesktopRes(desktopResW, desktopResH);
		_this->m_InitialisationParams.bWindowed = true;
		_this->m_InitialisationParams.settings->displayMode.width = desktopResW;
		_this->m_InitialisationParams.settings->displayMode.height = desktopResH;

		return result;
	}

	// The game caches a NAT probe for 60 seconds and only extends its lifetime when the same player is
	// probed again. A probe that got no answer soon runs out of packets and never asks the server again, so
	// further attempts to connect fail at once. Start such a probe over.
	inline bool __fastcall AddURLToProbe_Hooked(Quazal::NATTraversalEngine* engine, void*, const void* url, bool requestRemoteProbe)
	{
		auto& probes = engine->m_lstURLProbe;
		const bool needsLock = !*(const bool*)kMutexNoOpAddr;

		if (needsLock)
			EnterCriticalSection(probes.m_csList);

		Quazal::URLProbe* probe = findProbe(&probes, nullptr, url);
		if (probe && probe->m_tiPingTime == -1)
		{
			probe->m_uiNbSentProbes = 0;
			probe->m_bRequestRemoteProbe |= requestRemoteProbe;
		}

		if (needsLock)
			LeaveCriticalSection(probes.m_csList);

		return origAddURLToProbe(engine, nullptr, url, requestRemoteProbe);
	}

	// Received player stats go to a list which has room for 47 values and is not checked for overflow.
	// The friends list reads 3 values per friend, so it breaks at 16 friends. Continue in a bigger storage.
	inline void* __fastcall AllocStatNode_Hooked(StatisticByPlayerList* list, void*, const void* stat)
	{
		static char moreNodes[101 * 30][sizeof(list->m_Nodes[0])];	// max players * max values per player

		if (list->m_NextFreeNode == (char*)list->m_End)
			list->m_NextFreeNode = moreNodes[0];

		return origAllocStatNode(list, nullptr, stat);
	}

	// When someone joins the party, the host sends URLs of its game session. While that session is still being
	// created, the game takes the unfinished local station for the host (both have ID -1) and crashes.
	// Hide the station, then the game uses its own way for this case.
	inline void __fastcall GetHostURLs_Hooked(void* self, void*, void* urls)
	{
		CNetworkStation*& localStation = *(CNetworkStation**)kLocalStationAddr;
		CNetworkStation* const station = localStation;

		if (station && station->m_stationID == -1)
			localStation = nullptr;

		origGetHostURLs(self, nullptr, urls);
		localStation = station;
	}

	// The game takes port 3074 or another one if it is busy
	inline bool __fastcall BindSocket_Hooked(void* self, void*, unsigned short port, unsigned short* boundPort, unsigned int transportType)
	{
		const bool result = origBindSocket(self, nullptr, port, boundPort, transportType);

		if (result)
			PortMapping::Open(*boundPort);

		return result;
	}

	inline void __stdcall ExitProcess_Hooked(UINT exitCode)
	{
		PortMapping::Close();
		origExitProcess(exitCode);
	}

	// Text from the network goes to small fixed buffers, and the game closes without a crash dump if it does not fit.
	// Addresses of a match host with VPN or virtual machine adapters are longer than 255 characters. Cut the text.
	inline void __cdecl HermesMemcpy_Hooked(void* dst, unsigned int dstSize, const void* src, unsigned int count)
	{
		origHermesMemcpy(dst, dstSize, src, count > dstSize ? dstSize - 1 : count);
	}

	// The game gives its online services 650 KB of memory and crashes when it runs out: 17 friends leave 74 KB.
	// Let all network code use the regular heap instead of these console-sized pools.
	inline void* __fastcall NetworkMemoryManagerConstructor_Hooked(void* self)
	{
		origNetworkMemoryManagerConstructor(self);

		// free, realloc, alloc
		void** const hermesScratch = (void**)0x016DD210;
		void** const hermes = (void**)0x016DD21C;
		hermes[0] = hermesScratch[0] = &free;
		hermes[1] = hermesScratch[1] = &realloc;	// game passes a name after the size, cdecl lets us ignore it
		hermes[2] = hermesScratch[2] = &malloc;

		void** const quazal = (void**)0x016DB584;
		quazal[0] = &malloc;
		quazal[1] = &free;

		return self;
	}

	// The game sends a challenge result only once, when the player sets a new record. The server used to keep the
	// worst ones, so mark all saved records as not sent. The game sends them after login, the server keeps the best.
	inline void __fastcall StatisticsSynchronizerStep_Hooked(void* self)
	{
		static bool marked = false;
		ProfileSettings* profile = (*(const GameSingletons**)kGameSingletonsAddr)->m_profileSettings;

		if (!marked && profile && profile->m_isLoaded)
		{
			for (int i = 0; i < _countof(profile->m_challengeResults); i++)
			{
				if (profile->m_challengeResults[i].m_statID != -1)
					profile->m_challengeNeedsUpload[i / 32] |= 1u << (i % 32);
			}

			marked = true;
		}

		origStatisticsSynchronizerStep(self);
	}

	inline bool __fastcall ProcessScriptData_Hooked(CScriptLoadHelper* self)
	{
		GameMods::CheckScriptPackage(self->m_pFileData, self->m_uFileDataSize);
		return origProcessScriptData(self);
	}

	inline int __cdecl LuaLoadFile_Hooked(void* lua, const char* fileName)
	{
		const int error = origLuaLoadFile(lua, fileName);

		// the game also tries some files that do not exist
		if (!error && fileName)
			GameMods::CheckScriptFile(fileName);
		return error;
	}

	// Search and creation of a match. The game sends its version there
	inline void __fastcall ComputeSessionParams_Hooked(void* self, void* edx, void* params, int matchType, int action)
	{
		int& version = (*(const GameSingletons**)kGameSingletonsAddr)->m_sessionManager->m_gameVersion;
		const int originalVersion = version;

		if (GameMods::s_isModified)
			version |= GameMods::kModifiedFlag;

		origComputeSessionParams(self, edx, params, matchType, action);
		version = originalVersion;
	}

	// Puts results of one statistics board into a message to the server. The board number goes after the vtable
	inline void __cdecl AddStatisticsBoard_Hooked(void* message, int* board)
	{
		if (GameMods::s_isModified)
			board[1] |= GameMods::kModifiedFlag;

		origAddStatisticsBoard(message, board);
	}

	inline void InitHooks()
	{
		auto& config = Singleton<AlcatrazConfig>::Instance().Get();

		if (!IsSupportedGameVersion())
		{
			Fail("Unsupported game version for Alcatraz. Your game must be 1.04.1114.", false);
			return;
		}

		if(config.exceptionHandler)
		{
			InitExceptionHandler();
		}

		DetourTransactionBegin();
		DetourUpdateThread(GetCurrentThread());

		// DriverNGHook has its own window procedure
		if (GetModuleHandleA("DriverNGHook.asi") == NULL)
			DetourAttach((void**)&origWndProc, Hamster_WndProc);

		if (config.borderlessWindow)
			DetourAttach((void**)&origLoadGraphicsIni, IRendererLoadGraphicsIni_Hooked);

		DetourAttach((void**)&origSandboxSelectorConstructor, SandboxSelectorConstructor_Hooked);
		DetourAttach((void**)&origAddURLToProbe, AddURLToProbe_Hooked);
		DetourAttach((void**)&origAllocStatNode, AllocStatNode_Hooked);
		DetourAttach((void**)&origGetHostURLs, GetHostURLs_Hooked);
		DetourAttach((void**)&origExitProcess, ExitProcess_Hooked);
		DetourAttach((void**)&origBindSocket, BindSocket_Hooked);
		DetourAttach((void**)&origHermesMemcpy, HermesMemcpy_Hooked);
		DetourAttach((void**)&origNetworkMemoryManagerConstructor, NetworkMemoryManagerConstructor_Hooked);
		DetourAttach((void**)&origStatisticsSynchronizerStep, StatisticsSynchronizerStep_Hooked);

		DetourAttach((void**)&origProcessScriptData, ProcessScriptData_Hooked);
		DetourAttach((void**)&origLuaLoadFile, LuaLoadFile_Hooked);
		DetourAttach((void**)&origComputeSessionParams, ComputeSessionParams_Hooked);
		DetourAttach((void**)&origAddStatisticsBoard, AddStatisticsBoard_Hooked);

		VoiceChat::AttachHooks(config.voiceChat);

		if (config.discordRichPresence)
			DetourAttach((void**)&origSessionManagerStep, SessionManagerStep_Hooked);

		// also reports a failure of any DetourAttach above
		if (DetourTransactionCommit() != NO_ERROR)
		{
			Fail("Failed to setup game hooks!", false);
		}
	}

	inline void DestroyHooks()
	{
		GetDiscordManager()->DestroyInstance();
	}
}
