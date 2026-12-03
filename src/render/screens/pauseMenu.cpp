// Object definitions, rules, and placements for this part of the game.
#include "gameData.hpp"

using namespace std;

// Imported object definitions and rules for this layout
static void addObjectsAndRules1(Layout &layout) {
	layout.objects.emplace("TinyGreenButton",
	                       Definition{"TinyGreenButton",
	                                  "PanelSpriteButton::PanelSpriteButton",
	                                  "",
	                                  "Button",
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
	                                  1,
	                                  {},
	                                  {},
	                                  {}});
	layout.objects.emplace(
	    "continue",
	    Definition{"continue",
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
	                 {{"Green_Buttons_Pixel9", {0, 0}, {}, {{{1, 0}, {49, 0}, {49, 16}, {1, 16}}}}}}}});
	layout.objects.emplace(
	    "options",
	    Definition{"options",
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
	                 {{"Green_Buttons_Pixel13", {0, 0}, {}, {{{1, 0}, {49, 0}, {49, 16}, {1, 16}}}}}}}});
	layout.objects.emplace(
	    "menu",
	    Definition{"menu",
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
	                 {{"Green_Buttons_Pixel14", {0, 0}, {}, {{{8, 0}, {40, 0}, {40, 16}, {8, 16}}}}}}}});
	layout.objects.emplace(
	    "Mr__Chomps",
	    Definition{
	        "Mr__Chomps",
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
	        10,
	        {},
	        {},
	        {{"Eye Blink",
	          0.025,
	          true,
	          {{"Mr. Chomps_Eye Blink.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}}}},
	         {"Hurt",
	          0.025,
	          true,
	          {{"Mr. Chomps_Hurt.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}}}},
	         {"Chomp",
	          0.1667,
	          false,
	          {{"Mr. Chomps_Chomp_1.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}},
	           {"Mr. Chomps_Chomp_2.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}},
	           {"Mr. Chomps_Chomp_3.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}},
	           {"Mr. Chomps_Chomp_4.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}},
	           {"Mr. Chomps_Chomp_5.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}},
	           {"Mr. Chomps_Chomp_6.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}}}},
	         {"Crawling",
	          0.1667,
	          true,
	          {{"Mr. Chomps_Crawling_1.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}},
	           {"Mr. Chomps_Crawling_2.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}},
	           {"Mr. Chomps_Crawling_3.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}},
	           {"Mr. Chomps_Crawling_4.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}},
	           {"Mr. Chomps_Crawling_5.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}},
	           {"Mr. Chomps_Crawling_6.png", {0, 0}, {}, {{{2, 18}, {31, 18}, {31, 32}, {2, 32}}}}}}}});
	layout.objects.emplace(
	    "Bored_Emote_Mid",
	    Definition{"Bored_Emote_Mid",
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
	               {{"",
	                 0.025,
	                 true,
	                 {{"Bored Emote Mid.png", {0, 0}, {}, {{{2, 1}, {14, 1}, {14, 12}, {2, 12}}}}}}}});
	layout.events.push_back(Event{false,
	                              {{"IsCursorOnObject", false, {"continue", "", "", ""}, {}},
	                               {"MouseButtonFromTextReleased", false, {"", "\"Left\""}, {}},
	                               {"BuiltinCommonInstructions::Once", false, {}, {}}},
	                              {{"PopScene", false, {""}, {}}},
	                              {}});
	layout.events.push_back(Event{false,
	                              {{"IsCursorOnObject", false, {"menu", "", "", ""}, {}},
	                               {"MouseButtonFromTextReleased", false, {"", "\"Left\""}, {}},
	                               {"BuiltinCommonInstructions::Once", false, {}, {}}},
	                              {{"Scene", false, {"", "\"main menu\"", ""}, {}}},
	                              {}});
	layout.events.push_back(Event{false,
	                              {{"IsCursorOnObject", false, {"options", "", "", ""}, {}},
	                               {"MouseButtonFromTextReleased", false, {"", "\"Left\""}, {}},
	                               {"BuiltinCommonInstructions::Once", false, {}, {}}},
	                              {{"PushScene", false, {"", "\"settings\""}, {}}},
	                              {}});
}

// Set up the pause overlay and its return action
Layout makePauseMenu() {
	Layout layout;
	layout.name = "pause";
	layout.r = 32;
	layout.g = 32;
	layout.b = 32;
	layout.layers = {""};
	layout.groups = {};
	layout.vars = {};
	// Object, layer, X, Y, width, height, angle, draw order, custom size, variables.
	// Initial object positions, sizes, and draw order
	layout.placements = {{"continue", "", 791, 456, 0, 0, 0, 2, false, {}},
	                     {"options", "", 794, 577, 0, 0, 0, 3, false, {}},
	                     {"menu", "", 794, 695, 0, 0, 0, 4, false, {}},
	                     {"Mr__Chomps", "", 796, 153, 0, 0, 0, 5, false, {}},
	                     {"Bored_Emote_Mid", "", 1014, 254, 0, 0, 0, 6, false, {}}};
	addObjectsAndRules1(layout);
	return layout;
}
