#include "game.hpp"
#include "gameApp.hpp"
#include <evr.h>

using namespace std;

void Game::resize(int clientWidth, int clientHeight) {
	windowW = clientWidth;
	windowH = clientHeight;
	if (videoWindow) {
		MoveWindow(videoWindow, 0, 0, clientWidth, clientHeight, TRUE);
		if (video) {
			video->UpdateVideo();
		}
		if (introSkipButton) {
			// Keep the skip button above the video when the window changes size
			SetWindowPos(introSkipButton,
			             HWND_TOP,
			             clientWidth * 1656 / 1920,
			             clientHeight * 915 / 1080,
			             max(1, clientWidth * 224 / 1920),
			             max(1, clientHeight * 112 / 1080),
			             SWP_NOACTIVATE | SWP_SHOWWINDOW);
			InvalidateRect(introSkipButton, nullptr, FALSE);
		}
	}
}

// Give the video its own child window so it can resize independently
void Game::videoPlay(const string &file) {
	videoStop();
	videoWindow = CreateWindowExW(0,
	                              L"STATIC",
	                              nullptr,
	                              WS_CHILD | WS_VISIBLE | WS_DISABLED | WS_CLIPSIBLINGS,
	                              0,
	                              0,
	                              windowW,
	                              windowH,
	                              window,
	                              nullptr,
	                              nullptr,
	                              nullptr);
	videoEvents = new MediaEvents;
	if (!videoWindow ||
	    FAILED(MFPCreateMediaPlayer(path(file).c_str(), TRUE, 0, videoEvents, videoWindow, &video))) {
		videoStop();
		return;
	}
	video->SetAspectRatioMode(MFVideoARMode_None);
	introSkipButton = CreateWindowExW(0,
	                                  L"BUTTON",
	                                  L"Skip intro",
	                                  WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | BS_OWNERDRAW,
	                                  0,
	                                  0,
	                                  0,
	                                  0,
	                                  window,
	                                  reinterpret_cast<HMENU>(introSkipCommand),
	                                  GetModuleHandleW(nullptr),
	                                  nullptr);
	resize(windowW, windowH);
	SetFocus(window);
}
// Release the media player before destroying its window
void Game::videoStop() {
	introSkipped = false;
	if (introSkipButton) {
		DestroyWindow(introSkipButton);
		introSkipButton = nullptr;
	}
	if (video) {
		video->Shutdown();
		video->Release();
		video = nullptr;
	}
	if (videoEvents) {
		videoEvents->Release();
		videoEvents = nullptr;
	}
	if (videoWindow) {
		DestroyWindow(videoWindow);
		videoWindow = nullptr;
	}
}
bool Game::videoEnded() {
	MFP_MEDIAPLAYER_STATE media = MFP_MEDIAPLAYER_STATE_EMPTY;
	if (!video || (videoEvents && (videoEvents->ended || videoEvents->failed)) ||
	    FAILED(video->GetState(&media))) {
		return true;
	}
	if (videoEvents && videoEvents->ready.exchange(false)) {
		video->SetAspectRatioMode(MFVideoARMode_None);
		resize(windowW, windowH);
	}
	return introSkipped || keyState("Escape", 1) || media == MFP_MEDIAPLAYER_STATE_SHUTDOWN ||
	       (state->tick > 300 && media == MFP_MEDIAPLAYER_STATE_EMPTY);
}

// Paint the original pixel-art button over the video
bool Game::drawIntroButton(const DRAWITEMSTRUCT &item) {
	if (item.CtlType != ODT_BUTTON || item.CtlID != introSkipCommand) {
		return false;
	}
	auto bounds = item.rcItem;
	const bool pressed = (item.itemState & ODS_SELECTED) != 0;
	if (pressed) {
		InflateRect(&bounds, -2, -2);
		FillRect(item.hDC, &item.rcItem, GetSysColorBrush(COLOR_3DDKSHADOW));
	}
	if (auto art = image("Green_Buttons_Pixel15")) {
		Gdiplus::Graphics graphics(item.hDC);
		graphics.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
		graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		graphics.DrawImage(
		    art,
		    Gdiplus::Rect(bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top));
	} else {
		FillRect(item.hDC, &bounds, GetSysColorBrush(COLOR_BTNFACE));
		DrawTextW(item.hDC, L"Next", -1, &bounds, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	}
	if (item.itemState & ODS_FOCUS) {
		InflateRect(&bounds, -4, -4);
		DrawFocusRect(item.hDC, &bounds);
	}
	return true;
}
