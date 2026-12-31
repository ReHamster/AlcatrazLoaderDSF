#pragma once

#include "Objects/AlcatrazConfig.hpp"
#include "Helpers/Failure.hpp"
#include "Utils/Singleton.hpp"

#include "ProfileManager.hpp"
#include "ExceptionHandler.hpp"

#include <detours.h>


namespace Hermes {
	enum LogChannel {
		LC_error = 0,
		LC_warning = 1,
		LC_info = 2,
		LC_sample = 3,
		LC_system_info = 4,
		LC_result = 5,
		LC_debug1 = 6,
		LC_debug2 = 7,
	};

	typedef void(__cdecl* LogCallback)(Hermes::LogChannel, const char*);
}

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

namespace AlcatrazUplayR2
{
	static constexpr uintptr_t kOnlineConfigServiceHostPRODAddress = 0x016DD358;
	static constexpr uintptr_t kHermesLogCallbackAddr = 0x016DB558;
	static constexpr uintptr_t kMutexNoOpAddr = 0x016DB582;

	static Hermes::LogCallback& hermesLogCallbackVar = *reinterpret_cast<Hermes::LogCallback*>(kHermesLogCallbackAddr);
	static Hermes::LogCallback origOrDNGHookLogCallback = nullptr;
	static char** s_OnlineConfigServiceHostPROD = reinterpret_cast<char**>(kOnlineConfigServiceHostPRODAddress);

	// Game functions. The second argument of __fastcall is a dummy (EDX) to match __thiscall.
	// Once hooked, the pointer leads to the original code.
	using WndProc_t = LRESULT(__stdcall*)(HWND, UINT, WPARAM, LPARAM);
	using IRendererLoadGraphicsIni_t = bool(__fastcall*)(IRenderer*);
	using SandboxSelectorConstructor_t = SandboxSelector*(__fastcall*)(SandboxSelector*);
	using FindProbe_t = Quazal::URLProbe*(__fastcall*)(Quazal::URLProbeList*, void*, const void*);
	using AddURLToProbe_t = bool(__fastcall*)(Quazal::NATTraversalEngine*, void*, const void*, bool);
	using AllocStatNode_t = void*(__fastcall*)(StatisticByPlayerList*, void*, const void*);

	static WndProc_t origWndProc = (WndProc_t)0x008641C0;
	static IRendererLoadGraphicsIni_t origLoadGraphicsIni = (IRendererLoadGraphicsIni_t)0x00BAA8F0;
	static SandboxSelectorConstructor_t origSandboxSelectorConstructor = (SandboxSelectorConstructor_t)0x004CF530;
	static const FindProbe_t findProbe = (FindProbe_t)0x00985BA0;
	static AddURLToProbe_t origAddURLToProbe = (AddURLToProbe_t)0x0098FA40;
	static AllocStatNode_t origAllocStatNode = (AllocStatNode_t)0x004C8D20;

	void OnlineLogCallback(Hermes::LogChannel channel, const char* msg)
	{
		if (origOrDNGHookLogCallback) {
			origOrDNGHookLogCallback(channel, msg);
		}

		std::string message;

		// parse for presence
		if (strstr(msg, "Finished task")) {
			if (strstr(msg, "TaskRDV_Signin") || strstr(msg, "TaskRDV_LeaveParty")) {
				message = "In game";
			} else if (strstr(msg, "TaskRDV_CreateParty") || strstr(msg, "TaskRDV_JoinParty") || strstr(msg, "TaskRDV2_LeaveSession")) {
				message = "In online lobby";
			} else if (strstr(msg, "TaskRDV_JoinSessionStatus")) {
				message = "In online game session";
			} else if (strstr(msg, "TaskRDV2_ListSessions")) {
				message = "Searching for online matches";
			}
		}

		if (message.length())
		{
			auto& profile = Singleton<ProfileData>::Instance().Get();
			GetDiscordManager()->SetStatus({ 0 }, (const char*)profile.AccountId, message);
		}
	}

	inline void InitDiscordRichPresence()
	{
		auto& config = Singleton<AlcatrazConfig>::Instance().Get();
		auto& profile = Singleton<ProfileData>::Instance().Get();

		CDiscord::CreateInstance();
		CDiscord* mgr = GetDiscordManager();

		// Enable it, this needs to be set via a config file of some sort. 
		mgr->SetUseDiscord(config.discordRichPresence);
		mgr->SetStatus({0}, (const char*)profile.AccountId, "Started the game");

		if (config.discordRichPresence)
		{
			// DNGHook-friendly callback
			Hermes::LogCallback oldCallback = hermesLogCallbackVar;
			hermesLogCallbackVar = OnlineLogCallback;
			origOrDNGHookLogCallback = oldCallback;
		}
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
