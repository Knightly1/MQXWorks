#include <mq/Plugin.h>

PreSetup("MQXWorks");
PLUGIN_VERSION(0.1);

#ifdef ROF2EMU
static WNDPROC s_originalWndProc = nullptr;
static HWND s_eqHWnd = nullptr;

static LRESULT CALLBACK XWorksWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	if (msg == WM_CLOSE || (msg == WM_SYSCOMMAND && (wParam & 0xFFF0) == SC_CLOSE))
	{
		// If we're in game and camping
		if (GetGameState() == GAMESTATE_INGAME && pEverQuestInfo && pEverQuestInfo->ExitCounter != 0)
		{
			if (HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, GetCurrentProcessId()))
			{
				TerminateProcess(hProcess, 0);
				CloseHandle(hProcess);
			}

			return 0;
		}
	}

	return CallWindowProc(s_originalWndProc, hWnd, msg, wParam, lParam);
}

static void InstallHook()
{
	if (s_originalWndProc)
		return;

	s_eqHWnd = *reinterpret_cast<HWND*>(EQADDR_HWND);
	if (s_eqHWnd)
	{
		s_originalWndProc = reinterpret_cast<WNDPROC>(
			SetWindowLongPtr(s_eqHWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(XWorksWndProc)));
		WriteChatf("\ag[MQXWorks]\ax Clicking X while camping will exit the game.");
	}
}

static void RemoveHook()
{
	if (!s_eqHWnd || !s_originalWndProc)
		return;

	// Only restore if we're still at the top of the subclass chain.
	auto currentProc = reinterpret_cast<WNDPROC>(GetWindowLongPtr(s_eqHWnd, GWLP_WNDPROC));
	if (currentProc == XWorksWndProc)
	{
		SetWindowLongPtr(s_eqHWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(s_originalWndProc));
	}

	s_originalWndProc = nullptr;
	s_eqHWnd = nullptr;
}
#endif

PLUGIN_API void InitializePlugin()
{
	DebugSpewAlways("MQXWorks::Initializing version %f", MQ2Version);

#ifdef ROF2EMU
	// If we're already in game, install now. Otherwise SetGameState will handle it.
	if (GetGameState() == GAMESTATE_INGAME)
	{
		InstallHook();
	}
#endif
}

PLUGIN_API void ShutdownPlugin()
{
	DebugSpewAlways("MQXWorks::Shutting down");

#ifdef ROF2EMU
	RemoveHook();
#endif
}

PLUGIN_API void SetGameState(int GameState)
{
#ifdef ROF2EMU
	if (GameState == GAMESTATE_INGAME)
	{
		InstallHook();
	}
	else
	{
		RemoveHook();
	}
#endif
}
