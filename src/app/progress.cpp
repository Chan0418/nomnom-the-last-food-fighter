#include "game.hpp"
#include <fstream>
#include <iomanip>
#include <sstream>

using namespace std;

static filesystem::path savePath() {
	wchar_t dir[MAX_PATH]{};
	if (!GetEnvironmentVariableW(L"LOCALAPPDATA", dir, MAX_PATH)) {
		return L"Nomnom-save.txt";
	}
	auto folder = filesystem::path(dir) / L"NomnomTheLastFoodFighter";
	error_code error;
	filesystem::create_directories(folder, error);
	return folder / L"progress.txt";
}
// Write the manual save with prefixes for global and player values
void Game::save() {
	auto players = select("player", {});
	if (players.empty()) {
		return;
	}
	ofstream saveFile(savePath());
	auto &player = *players.front();
	saveFile << quoted(state->layout->name) << ' ' << player.x << ' ' << player.y << '\n';
	for (auto &[key, value] : globals) {
		saveFile << quoted("g:" + key) << ' ' << quoted(value) << '\n';
	}
	for (auto &[key, value] : player.vars) {
		saveFile << quoted("p:" + key) << ' ' << quoted(value) << '\n';
	}
}
void Game::restore() {
	ifstream saveFile(savePath());
	string layout;
	double x, y;
	if (!(saveFile >> quoted(layout) >> x >> y)) {
		return;
	}
	if (state->layout->name != layout) {
		enter(layout);
	}
	auto players = select("player", {});
	if (players.empty()) {
		return;
	}
	auto &player = *players.front();
	state->safeGround.clear();
	player.x = x;
	player.y = y;
	player.vx = player.vy = player.jumpSpeed = 0;
	string key, value;
	while (saveFile >> quoted(key) >> quoted(value)) {
		if (key.rfind("g:", 0) == 0) {
			globals[key.substr(2)] = value;
		}
		if (key.rfind("p:", 0) == 0) {
			player.vars[key.substr(2)] = value;
		}
	}
}

namespace {
// Write to a temporary file before replacing the previous save
void writeProgress(const filesystem::path &path, const function<void(ostream &)> &write) {
	error_code error;
	filesystem::create_directories(path.parent_path(), error);
	if (error) {
		return;
	}
	auto temp = path;
	temp += L".tmp";
	ofstream out(temp, ios::trunc);
	if (!out) {
		return;
	}
	write(out);
	out.close();
	if (!out ||
	    !MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
		filesystem::remove(temp, error);
	}
}

string timeLabel(double seconds) {
	const auto ms = llround(seconds * 1000);
	ostringstream out;
	out << ms / 60000 << ':' << setfill('0') << setw(2) << (ms / 1000) % 60 << '.' << setw(3)
	    << ms % 1000;
	return out.str();
}
} // namespace

filesystem::path Game::progressFolder() const {
	wchar_t dir[MAX_PATH]{};
	const auto size = GetEnvironmentVariableW(L"LOCALAPPDATA", dir, MAX_PATH);
	return size && size < MAX_PATH ? filesystem::path(dir) / L"NomnomTheLastFoodFighter"
	                               : filesystem::current_path();
}

void Game::loadControls() {
	ifstream in(progressFolder() / L"controls.txt");
	for (string key, value; in >> quoted(key) >> quoted(value);) {
		if (key.rfind("Controls.", 0) == 0 && project.globals.count(key) && !value.empty()) {
			globals[key] = value;
		}
	}
}

void Game::saveControls() {
	writeProgress(progressFolder() / L"controls.txt", [&](ostream &out) {
		for (const auto &[key, value] : globals) {
			if (key.rfind("Controls.", 0) == 0 && !value.empty()) {
				out << quoted(key) << ' ' << quoted(value) << '\n';
			}
		}
	});
}

int Game::campaignIndex(const string &name) const {
	for (int index = 0; !name.empty(); ++index) {
		const auto level = get(project.globals, "Levels[" + to_string(index) + "]");
		if (level.empty()) {
			break;
		}
		if (level == name) {
			return index;
		}
	}
	return -1;
}

void Game::loadBestTimes() {
	bestTimes.clear();
	ifstream in(progressFolder() / L"best-times.txt");
	string layout;
	double time;
	while (in >> quoted(layout) >> time) {
		if (campaignIndex(layout) >= 0 && isfinite(time) && time > 0 && time <= 86400) {
			bestTimes[layout] = time;
		}
	}
}

// Write the resume point and the level changes that must survive a restart
void Game::saveAutosave(const string &layout, const Object *player, bool newCampaign) {
	const auto file = progressFolder() / L"autosave.txt";
	if (!newCampaign) {
		ifstream existing(file);
		string savedLayout;
		if (existing >> quoted(savedLayout) && campaignIndex(savedLayout) > campaignIndex(layout)) {
			return;
		}
	}
	writeProgress(file, [&](ostream &out) {
		out << quoted(layout) << ' ' << bool(player) << '\n';
		if (!player) {
			return;
		}
		out << setprecision(17) << numeric(get(player->vars, "respawn_point.X")) << ' '
		    << numeric(get(player->vars, "respawn_point.Y")) << ' ' << state->runSeconds << ' '
		    << quoted(state->lastCheckpoint) << '\n';
		for (const auto &[key, value] : player->vars) {
			out << quoted(key) << ' ' << quoted(value) << '\n';
		}
		for (const auto &object : state->objects) {
			if (object.placementIndex < 0 || &object == player || object.layer == "ui" || object.gone) {
				continue;
			}
			ostringstream record;
			record << setprecision(17) << quoted(object.def->name) << ' ' << object.x << ' '
			       << object.y << ' ' << object.animation << ' ' << object.animTime << ' ' << object.age
			       << ' ' << object.flip << ' ' << object.hidden << ' ' << object.vars.size();
			for (const auto &[key, value] : object.vars) {
				record << ' ' << quoted(key) << ' ' << quoted(value);
			}
			record << ' ' << object.tweens.size();
			for (const auto &[key, tween] : object.tweens) {
				record << ' ' << quoted(key) << ' ' << tween.horizontal << ' ' << tween.from << ' '
				       << tween.to << ' ' << tween.start << ' ' << tween.duration;
			}
			out << quoted("world:" + to_string(object.placementIndex)) << ' '
			    << quoted(record.str()) << '\n';
		}
		auto removed = state->removedPlacements;
		for (const auto &object : state->objects) {
			if (object.gone && object.placementIndex >= 0) {
				removed.insert(object.placementIndex);
			}
		}
		for (const int index : removed) {
			out << quoted("removed:" + to_string(index)) << ' '
			    << quoted(state->layout->placements[index].name) << '\n';
		}
	});
}

void Game::autosaveCheckpoint(const string &name, const Picks &picks) {
	const auto markers = select(name, picks);
	const auto players = select("player", picks);
	if (markers.empty() || players.empty()) {
		return;
	}
	const auto &marker = *markers.front();
	const auto id = name + ":" + number(marker.startX) + "," + number(marker.startY);
	if (state->lastCheckpoint == id) {
		return;
	}
	state->lastCheckpoint = id;
	saveAutosave(state->layout->name, players.front());
}

// Restore the recorded level before applying saved object state
bool Game::continueCampaign() {
	const auto file = progressFolder() / L"autosave.txt";
	ifstream in(file);
	string layout, checkpoint;
	bool atCheckpoint = false;
	if (!(in >> quoted(layout) >> atCheckpoint) || campaignIndex(layout) < 0) {
		return false;
	}
	double x = 0, y = 0, elapsed = 0;
	Vars vars;
	if (atCheckpoint) {
		if (!(in >> x >> y >> elapsed >> quoted(checkpoint)) || !isfinite(x) || !isfinite(y) ||
		    !isfinite(elapsed) || elapsed < 0) {
			return false;
		}
		for (string key, value; in >> quoted(key);) {
			if (!(in >> quoted(value))) {
				return false;
			}
			vars[key] = value;
		}
	}
	enter(layout);
	if (atCheckpoint) {
		auto players = select("player", {});
		if (players.empty()) {
			return false;
		}
		auto &player = *players.front();
		player.x = x;
		player.y = y;
		for (const auto &[key, value] : vars) {
			if (key.rfind("world:", 0) != 0 && key.rfind("removed:", 0) != 0) {
				player.vars[key] = value;
			}
		}
		for (auto &object : state->objects) {
			if (object.placementIndex < 0 || &object == &player || object.layer == "ui") {
				continue;
			}
			const auto index = to_string(object.placementIndex);
			if (get(vars, "removed:" + index) == object.def->name) {
				object.gone = true;
				continue;
			}
			istringstream record(get(vars, "world:" + index));
			string name;
			double ox, oy, animTime, age;
			int animation;
			bool flip, hidden;
			size_t count;
			if (!(record >> quoted(name) >> ox >> oy >> animation >> animTime >> age >> flip >> hidden >>
			      count) ||
			    name != object.def->name || !isfinite(ox) || !isfinite(oy) ||
			    !isfinite(animTime) || animTime < 0 || !isfinite(age) || age < 0 || count > 1000) {
				continue;
			}
			object.x = ox;
			object.y = oy;
			if (animation >= 0 && size_t(animation) < object.def->animations.size()) {
				object.animation = animation;
			}
			object.animTime = animTime;
			object.age = age;
			object.flip = flip;
			object.hidden = hidden;
			string key, value;
			while (count-- && record >> quoted(key) >> quoted(value)) {
				object.vars[key] = value;
			}
			if (record >> count && count <= 100) {
				Tween tween{};
				while (count-- && record >> quoted(key) >> tween.horizontal >> tween.from >> tween.to >>
				                      tween.start >> tween.duration) {
					object.tweens[key] = tween;
				}
			}
		}
		player.vars["canPlatform"] = "true";
		player.vars["isInvulnerable"] = "false";
		player.vars["isKicking"] = "false";
		player.vars["no_movement"] = "false";
		player.vars["hasJumped"] = "0";
		player.vars["num_lives"] = number(max(1.0, numeric(get(player.vars, "num_lives"))));
		player.flip = truth(get(player.vars, "facingLeft"));
		const auto element = get(player.vars, "element");
		player.airMax = element == "air" ? 1 : 0;
		const auto &animations = player.def->animations;
		for (size_t i = 0; i < animations.size(); ++i) {
			if (animations[i].name == element + "_idle") {
				player.animation = int(i);
			}
		}
		state->runSeconds = elapsed;
		state->lastCheckpoint = checkpoint;
	}
	return true;
}

// Compare this run with the saved best time before opening the results
void Game::finishRun() {
	finishedLevel = state->layout->name;
	finishedTime = state->runSeconds;
	const auto current = bestTimes.find(finishedLevel);
	personalBest = current == bestTimes.end() || finishedTime < current->second;
	if (personalBest) {
		bestTimes[finishedLevel] = finishedTime;
		writeProgress(progressFolder() / L"best-times.txt", [&](ostream &out) {
			for (const auto &[layout, time] : bestTimes) {
				out << quoted(layout) << ' ' << setprecision(17) << time << '\n';
			}
		});
	}
	const auto nextLevel = get(globals, "Levels[" + to_string(campaignIndex(finishedLevel) + 1) + "]");
	saveAutosave(nextLevel.empty() ? finishedLevel : nextLevel);
}

void Game::showRunTimes() {
	if (finishedLevel.empty()) {
		return;
	}
	auto set = [&](const string &name, const string &label) {
		for (auto object : select(name, {})) {
			object->text = label;
		}
	};
	set("RunTime", "Time  " + timeLabel(finishedTime));
	set("BestTime", "Best  " + timeLabel(bestTimes.at(finishedLevel)) + (personalBest ? "  NEW BEST!" : ""));
	const auto nextLevel = get(globals, "Levels[" + to_string(campaignIndex(finishedLevel) + 1) + "]");
	set("ResultAction", nextLevel.empty() ? "MAIN MENU" : "NEXT LEVEL");
	if (nextLevel.empty()) {
		set("LEVEL_COMPLETED_", "CAMPAIGN COMPLETE!");
	}
}
