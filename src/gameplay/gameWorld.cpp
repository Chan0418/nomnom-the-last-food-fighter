#include "game.hpp"

using namespace std;

void Game::enter(const string &name, bool overlay) {
	auto layout = find_if(
	    project.layouts.begin(), project.layouts.end(), [&](const Layout &s) { return s.name == name; });
	if (layout == project.layouts.end()) {
		return;
	}
	videoStop();
	// An overlay keeps the previous level available for resuming
	if (!overlay) {
		states.clear();
	}
	states.emplace_back();
	state = &states.back();
	state->layout = &*layout;
	state->vars = layout->vars;
	const int index = campaignIndex(name);
	if (index >= 0) {
		globals["Current_Level"] = number(index);
	}
	for (size_t i = 0; i < layout->placements.size(); ++i) {
		if (auto object = create(layout->placements[i])) {
			object->placementIndex = int(i);
		}
	}
	if (name == "win") {
		showRunTimes();
	}
}
// Build an instance from the level definition or shared object data
Object *Game::create(const Placement &p) {
	const Definition *d = nullptr;
	auto local = state->layout->objects.find(p.name);
	auto global = project.objects.find(p.name);
	if (local != state->layout->objects.end()) {
		d = &local->second;
	} else if (global != project.objects.end()) {
		d = &global->second;
	}
	if (!d) {
		return nullptr;
	}
	Object o{};
	o.def = d;
	o.layer = p.layer;
	o.x = o.startX = o.oldX = p.x;
	o.y = o.startY = p.y;
	o.w = p.sized ? p.w : d->w;
	o.h = p.sized ? p.h : d->h;
	o.sized = p.sized;
	o.angle = p.angle;
	o.z = p.z;
	o.vars = d->vars;
	o.text = d->text;
	if (p.name == "Bub" || p.name == "Mr__Chomps" || p.name == "Orchid_Owl") {
		o.vars["hp"] = "1";
	}
	if (p.name == "player") {
		o.vars["respawn_point.X"] = number(p.x);
		o.vars["respawn_point.Y"] = number(p.y);
	}
	// Placed instances can override the default variables from their definition
	for (auto &[key, val] : p.vars) {
		o.vars[key] = val;
	}
	o.airMax = int(numeric(get(o.behavior("AdvancedJump::AdvancedJump"), "AirJumpCountMaximum")));
	state->objects.push_back(move(o));
	indexObject(state->objects.size() - 1);
	return &state->objects.back();
}
// Index objects by name and keep a separate list of platform surfaces
void Game::indexObject(size_t i) {
	const auto &o = state->objects[i];
	state->objectsByName[o.def->name].push_back(i);
	if (!o.behavior("PlatformBehavior::PlatformBehavior").empty()) {
		state->solidPlatforms.push_back(i);
	}
}

vector<Object *> Game::select(const string &name, const Picks &picks) {
	auto match = picks.find(name);
	if (match != picks.end()) {
		vector<Object *> result;
		for (auto *o : match->second) {
			if (!o->gone) {
				result.push_back(o);
			}
		}
		return result;
	}
	for (auto *groups :
	     {&state->layout->groups, static_cast<const decltype(project.groups) *>(&project.groups)}) {
		auto g = groups->find(name);
		if (g == groups->end()) {
			continue;
		}
		vector<Object *> result;
		for (auto &member : g->second) {
			auto items = select(member, picks);
			result.insert(result.end(), items.begin(), items.end());
		}
		return result;
	}
	vector<Object *> result;
	const auto instances = state->objectsByName.find(name);
	if (instances != state->objectsByName.end()) {
		result.reserve(instances->second.size());
		for (const auto i : instances->second) {
			auto &o = state->objects[i];
			if (!o.gone) {
				result.push_back(&o);
			}
		}
	}
	return result;
}
Camera &Game::camera(const string &layer) {
	return state->cameras[layer];
}
