// Object definitions, rules, and placements for this part of the game.
#include "gameData.hpp"

using namespace std;

// Imported object definitions and rules for this layout
static void addObjectsAndRules1(Layout &layout) {
	layout.objects.emplace("intro",
	                       Definition{"intro",
	                                  "Video::VideoObject",
	                                  "",
	                                  "",
	                                  "",
	                                  "",
	                                  "",
	                                  "",
	                                  "nomnomintro.mp4",
	                                  0,
	                                  0,
	                                  1,
	                                  20,
	                                  255,
	                                  1,
	                                  {},
	                                  {},
	                                  {}});
	layout.objects.emplace(
	    "skip",
	    Definition{"skip",
	               "Sprite",
	               "",
	               "",
	               "",
	               "",
	               "",
	               "",
	               "",
	               0,
	               0,
	               1,
	               20,
	               255,
	               7,
	               {},
	               {},
	               {{"Green_Buttons_Pixel",
	                 0.08,
	                 false,
	                 {{"Green_Buttons_Pixel15", {0, 0}, {}, {{{0, 0}, {32, 0}, {32, 16}, {0, 16}}}}}}}});
	layout.events.push_back(
	    Event{false, {{"SceneJustBegins", false, {""}, {}}}, {{"Video::Play", false, {"intro"}, {}}}, {}});
	layout.events.push_back(
	    Event{false,
	          {{"Video::Ended", false, {"intro"}, {}}},
	          {{"PauseMusicChannel", false, {"", "0"}, {}}, {"Scene", false, {"", "Levels[0]", ""}, {}}},
	          {}});
	layout.events.push_back(
	    Event{false,
	          {{"IsCursorOnObject", false, {"skip", "", "", ""}, {}},
	           {"MouseButtonFromTextPressed", false, {"", "\"Left\""}, {}},
	           {"BuiltinCommonInstructions::Once", false, {}, {}}},
	          {{"PauseMusicChannel", false, {"", "0"}, {}}, {"Scene", false, {"", "Levels[0]", ""}, {}}},
	          {}});
}

// Set up intro playback and the transition to the tutorial
Layout makeIntro() {
	Layout layout;
	layout.name = "cutscene";
	layout.r = 247;
	layout.g = 249;
	layout.b = 255;
	layout.layers = {""};
	layout.groups = {};
	layout.vars = {};
	// Object, layer, X, Y, width, height, angle, draw order, custom size, variables.
	// Initial object positions, sizes, and draw order
	layout.placements = {{"intro", "", -8, -3, 1933, 1091, 0, 1, true, {}},
	                     {"skip", "", 1656, 915, 0, 0, 0, 2, false, {}}};
	addObjectsAndRules1(layout);
	return layout;
}
