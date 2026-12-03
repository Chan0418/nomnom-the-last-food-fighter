#include "game.hpp"
#include <sstream>
#include <iomanip>
#include <cstdlib>

using namespace std;

using namespace Gdiplus;

// Convert UTF-8 game data for the Windows text and file APIs
wstring wide(const string &utf8) {
	int characterCount = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), nullptr, 0);
	wstring result(characterCount, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), result.data(), characterCount);
	return result;
}
string number(double value) {
	ostringstream text;
	text << setprecision(12) << value;
	return text.str();
}
string get(const Vars &variables, const string &key) {
	auto entry = variables.find(key);
	return entry == variables.end() ? "" : entry->second;
}
double numeric(const string &s) {
	return strtod(s.c_str(), nullptr);
}
bool truth(const string &s) {
	return s == "true" || s == "True" || s == "yes" || numeric(s) != 0;
}
const Vars &Object::behavior(const string &name) const {
	static const Vars empty;
	auto i = def->behaviors.find(name);
	return i == def->behaviors.end() ? empty : i->second;
}
const Animation *Object::anim() const {
	return def->animations.empty() ? nullptr : &def->animations[animation];
}
// Loop repeating animations and hold the last frame of one-shot animations
const Frame *Object::frame() const {
	auto currentAnimation = anim();
	if (!currentAnimation || currentAnimation->frames.empty()) {
		return nullptr;
	}
	size_t frameIndex = size_t(animTime / currentAnimation->interval);
	return &currentAnimation
	            ->frames[currentAnimation->loop ? frameIndex % currentAnimation->frames.size()
	                                            : min(frameIndex, currentAnimation->frames.size() - 1)];
}

// Load saved settings before opening the first screen
Game::Game(HWND w, filesystem::path dir)
    : window(w), root(move(dir)), project(loadProject()), globals(project.globals) {
	loadBestTimes();
	loadControls();
	enter(project.layouts.front().name);
}
Game::~Game() {
	videoStop();
	for (auto &entry : audioTracks) {
		entry.second.player->Shutdown();
	}
}

void Game::update() {
	if (!state) {
		return;
	}
	for (auto &o : state->objects) {
		o.oldX = o.x;
	}
	// Read the current input and apply the level rules before moving objects
	events(state->layout->events, {});
	if (state->hazardRespawn) {
		respawnFromHazard();
	}
	physics();
	settleFireAnimation();
	rememberSafeGround();
	updateAudio();
	++state->tick;
	state->time += dt * state->scale;
	state->runSeconds += dt;
	state->resumed = false;
	previous = keys;
	if (quit) {
		PostMessageW(window, WM_CLOSE, 0, 0);
		return;
	}
	// Return to the suspended level when the pause menu closes
	if (pop && states.size() > 1) {
		states.pop_back();
		state = &states.back();
		state->resumed = true;
	}
	pop = false;
	// Record the departing level before switching to its results or next screen
	if (!next.empty()) {
		auto name = move(next);
		next.clear();
		if (name == "win" && campaignIndex(state->layout->name) >= 0) {
			finishRun();
		}
		if (name == "tutorial" && state->layout->name == "cutscene") {
			saveAutosave(name, nullptr, true);
		}
		enter(name, push);
		push = false;
	}
	if (saveRequest == "continue") {
		if (!continueCampaign()) {
			enter("tutorial");
		}
	} else if (saveRequest == "save") {
		save();
	} else if (saveRequest == "restore") {
		restore();
	}
	saveRequest.clear();
	// Keep the original placement IDs of removed objects for checkpoint saves
	auto &objects = state->objects;
	for (const auto &object : objects) {
		if (object.gone && object.placementIndex >= 0) {
			state->removedPlacements.insert(object.placementIndex);
		}
	}
	if (any_of(objects.begin(), objects.end(), [](auto &o) { return o.gone; })) {
		objects.erase(remove_if(objects.begin(), objects.end(), [](auto &o) { return o.gone; }),
		              objects.end());
		state->objectsByName.clear();
		state->solidPlatforms.clear();
		for (size_t i = 0; i < objects.size(); ++i) {
			indexObject(i);
		}
	}
}
string Game::line() const {
	if (!state->dialogue || state->line >= state->dialogue->size()) {
		return {};
	}
	return (*state->dialogue)[state->line];
}
