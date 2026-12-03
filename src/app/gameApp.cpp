#include "gameApp.hpp"
#include "game.hpp"
#include <chrono>
#include <stdexcept>

using namespace std;

namespace {
unique_ptr<Game> game;
// Window placement saved before switching to borderless fullscreen
WINDOWPLACEMENT windowedPlacement{sizeof(WINDOWPLACEMENT)};
LONG_PTR windowedStyle = 0;
bool fullscreen = false;

void toggleFullscreen(HWND window) {
	if (fullscreen) {
		SetWindowLongPtrW(window, GWL_STYLE, windowedStyle);
		SetWindowPlacement(window, &windowedPlacement);
		SetWindowPos(window,
		             nullptr,
		             0,
		             0,
		             0,
		             0,
		             SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		fullscreen = false;
		return;
	}
	MONITORINFO monitor{sizeof(MONITORINFO)};
	if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor) ||
	    !GetWindowPlacement(window, &windowedPlacement)) {
		return;
	}
	windowedStyle = GetWindowLongPtrW(window, GWL_STYLE);
	SetWindowLongPtrW(window, GWL_STYLE, windowedStyle & ~WS_OVERLAPPEDWINDOW);
	const auto &bounds = monitor.rcMonitor;
	SetWindowPos(window,
	             HWND_TOP,
	             bounds.left,
	             bounds.top,
	             bounds.right - bounds.left,
	             bounds.bottom - bounds.top,
	             SWP_FRAMECHANGED | SWP_NOACTIVATE);
	fullscreen = true;
}
// Read scan-code flags to distinguish the left and right modifier keys
unsigned keyCode(WPARAM virtualKey, LPARAM keyFlags) {
	if (virtualKey == VK_SHIFT) {
		return MapVirtualKeyW((keyFlags >> 16) & 255, MAPVK_VSC_TO_VK_EX);
	}
	if (virtualKey == VK_CONTROL) {
		return (keyFlags & (1 << 24)) ? VK_RCONTROL : VK_LCONTROL;
	}
	if (virtualKey == VK_MENU) {
		return (keyFlags & (1 << 24)) ? VK_RMENU : VK_LMENU;
	}
	return unsigned(virtualKey);
}
// Route Windows messages to the game and handle window shortcuts
LRESULT CALLBACK windowProc(HWND window, UINT event, WPARAM messageValue, LPARAM messageData) {
	switch (event) {
	case WM_SIZE:
		if (game) {
			game->resize(LOWORD(messageData), HIWORD(messageData));
		}
		return 0;
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
		if (messageValue == VK_F11 ||
		    (event == WM_SYSKEYDOWN && messageValue == VK_RETURN && (messageData & (1L << 29)))) {
			if (!(messageData & (1L << 30))) {
				toggleFullscreen(window);
			}
			return 0;
		}
		if (game) {
			game->key(keyCode(messageValue, messageData), true);
		}
		break;
	case WM_KEYUP:
	case WM_SYSKEYUP:
		if (game) {
			game->key(keyCode(messageValue, messageData), false);
		}
		break;
	case WM_DRAWITEM:
		if (game && messageData &&
		    game->drawIntroButton(*reinterpret_cast<const DRAWITEMSTRUCT *>(messageData))) {
			return TRUE;
		}
		break;
	case WM_COMMAND:
		if (game && LOWORD(messageValue) == introSkipCommand && HIWORD(messageValue) == BN_CLICKED) {
			game->skipIntro();
			SetFocus(window);
			return 0;
		}
		break;
	case WM_LBUTTONDOWN:
		if (game) {
			SetCapture(window);
			game->mouse(true);
		}
		return 0;
	case WM_LBUTTONUP:
		if (game) {
			ReleaseCapture();
			game->mouse(false);
		}
		return 0;
	case WM_KILLFOCUS:
		if (game) {
			for (unsigned key = 0; key < 256; ++key) {
				game->key(key, false);
			}
		}
		break;
	case WM_PAINT: {
		PAINTSTRUCT paint{};
		BeginPaint(window, &paint);
		RECT clientArea{};
		GetClientRect(window, &clientArea);
		if (game) {
			game->draw(clientArea.right, clientArea.bottom);
		}
		EndPaint(window, &paint);
		return 0;
	}
	case WM_ERASEBKGND:
		return 1;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcW(window, event, messageValue, messageData);
}
// Run simulation updates on a fixed step and draw the current frame
void runFrameLoop(HWND window) {
	using Clock = chrono::steady_clock;
	const auto frame = chrono::duration_cast<Clock::duration>(chrono::duration<double>(1.0 / 60));
	auto nextUpdate = Clock::now();
	HANDLE timer =
	    CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
	if (!timer) {
		timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
	}
	struct TimerHandle {
		HANDLE handle;
		~TimerHandle() {
			if (handle) {
				CloseHandle(handle);
			}
		}
	} cleanup{timer};

	for (;;) {
		MSG message{};
		while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
			if (message.message == WM_QUIT) {
				return;
			}
			TranslateMessage(&message);
			DispatchMessageW(&message);
		}

		const auto now = Clock::now();
		if (now >= nextUpdate) {
			// Keep event sheets at 60 updates per second and cap catch-up after a stall.
			const auto catchUp = min<Clock::duration::rep>(4, 1 + (now - nextUpdate) / frame);
			for (auto tick = 0; tick < catchUp; ++tick) {
				game->update();
			}
			nextUpdate = max(nextUpdate + frame * catchUp, now - frame);
			if (!IsIconic(window)) {
				RedrawWindow(window, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
			}
		}

		const auto left = nextUpdate - Clock::now();
		if (left <= Clock::duration::zero()) {
			continue;
		}
		const auto nanos = chrono::duration_cast<chrono::nanoseconds>(left).count();
		LARGE_INTEGER due{};
		due.QuadPart = -max<decltype(nanos)>(1, nanos / 100);
		if (timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) {
			MsgWaitForMultipleObjectsEx(1, &timer, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
		} else {
			MsgWaitForMultipleObjectsEx(
			    0, nullptr, DWORD((nanos + 999999) / 1000000), QS_ALLINPUT, MWMO_INPUTAVAILABLE);
		}
	}
}

// Find the asset directory when the executable starts from bin/Release
filesystem::path assetRoot() {
	wchar_t exe[32768]{};
	GetModuleFileNameW(nullptr, exe, 32768);
	auto place = filesystem::path(exe).parent_path();
	while (!place.empty()) {
		if (filesystem::is_directory(place / L"assets")) {
			return place;
		}
		auto parent = place.parent_path();
		if (parent == place) {
			break;
		}
		place = parent;
	}
	auto working = filesystem::current_path();
	if (filesystem::is_directory(working / L"assets")) {
		return working;
	}
	throw runtime_error(
	    "Place the executable beside the assets folder or in a subfolder of the game project.");
}
} // namespace
// Initialize Windows graphics and COM before creating the game window
int runGame() {
	const HINSTANCE instance = GetModuleHandleW(nullptr);
	using namespace Gdiplus;
	ULONG_PTR graphicsToken = 0;
	GdiplusStartupInput graphicsSettings;
	if (GdiplusStartup(&graphicsToken, &graphicsSettings, nullptr) != Ok) {
		return 1;
	}
	HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	int result = 0;
	try {
		WNDCLASSW windowClass{};
		windowClass.lpfnWndProc = windowProc;
		windowClass.hInstance = instance;
		windowClass.lpszClassName = L"NomnomNativeWindow";
		windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		RegisterClassW(&windowClass);
		RECT bounds{0, 0, 1280, 720};
		AdjustWindowRect(&bounds, WS_OVERLAPPEDWINDOW, FALSE);
		auto gameWindow = CreateWindowExW(0,
		                                  windowClass.lpszClassName,
		                                  L"Nomnom: The Last Food Fighter",
		                                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
		                                  CW_USEDEFAULT,
		                                  CW_USEDEFAULT,
		                                  bounds.right - bounds.left,
		                                  bounds.bottom - bounds.top,
		                                  nullptr,
		                                  nullptr,
		                                  instance,
		                                  nullptr);
		if (!gameWindow) {
			throw runtime_error("Could not create the game window.");
		}
		game = make_unique<Game>(gameWindow, assetRoot());
		game->resize(1280, 720);
		ShowWindow(gameWindow, SW_SHOWDEFAULT);
		runFrameLoop(gameWindow);
		game.reset();
	} catch (const exception &e) {
		MessageBoxW(nullptr, wide(e.what()).c_str(), L"Nomnom", MB_ICONERROR);
		game.reset();
		result = 1;
	}
	if (SUCCEEDED(comResult)) {
		CoUninitialize();
	}
	GdiplusShutdown(graphicsToken);
	return result;
}
