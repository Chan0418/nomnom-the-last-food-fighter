#include "game.hpp"
#include <cctype>

using namespace std;

::Point Game::cursor(const string &layer) {
	POINT cursorPosition{};
	GetCursorPos(&cursorPosition);
	ScreenToClient(window, &cursorPosition);
	// Convert window pixels to coordinates on the selected camera layer
	auto &layerCamera = camera(layer);
	return {layerCamera.x + (cursorPosition.x * width / max(1, windowW) - width / 2) / layerCamera.zoom,
	        layerCamera.y +
	            (cursorPosition.y * height / max(1, windowH) - height / 2) / layerCamera.zoom};
}

// Map named bindings to the Windows key codes used by the input state
static constexpr pair<unsigned, const char *> specialKeys[] = {{VK_SPACE, "Space"},
                                                                    {VK_ESCAPE, "Escape"},
                                                                    {VK_RETURN, "Return"},
                                                                    {VK_LSHIFT, "LShift"},
                                                                    {VK_RSHIFT, "RShift"},
                                                                    {VK_LEFT, "Left"},
                                                                    {VK_RIGHT, "Right"},
                                                                    {VK_UP, "Up"},
                                                                    {VK_DOWN, "Down"},
                                                                    {VK_TAB, "Tab"},
                                                                    {VK_BACK, "Back"},
                                                                    {VK_LCONTROL, "LControl"},
                                                                    {VK_RCONTROL, "RControl"},
                                                                    {VK_LMENU, "LAlt"},
                                                                    {VK_RMENU, "RAlt"}};
void Game::key(unsigned code, bool down) {
	if (code >= keys.size()) {
		return;
	}
	// Capture a new key press for the Settings binding field
	if (down && !keys[code]) {
		if (code >= 'A' && code <= 'Z') {
			lastKey = string(1, char(code - 'A' + 'a'));
		} else if (code >= '0' && code <= '9') {
			lastKey = string(1, char(code));
		} else {
			for (auto [key, name] : specialKeys) {
				if (key == code) {
					lastKey = name;
				}
			}
		}
	}
	keys[code] = down;
}
void Game::mouse(bool down) {
	keys[VK_LBUTTON] = down;
}
bool Game::keyState(const string &name, int mode) const {
	unsigned k = 0;
	if (name.size() == 1) {
		k = unsigned(toupper(static_cast<unsigned char>(name[0])));
	} else {
		for (auto [key, label] : specialKeys) {
			if (name == label) {
				k = key;
			}
		}
	}

	if (k == 0 || k >= keys.size()) {
		return false;
	}

	// Held, newly pressed, and newly released keys are separate rule conditions.
	if (mode == 0) {
		return keys[k];
	}
	if (mode == 1) {
		return keys[k] && !previous[k];
	}
	return !keys[k] && previous[k];
}
