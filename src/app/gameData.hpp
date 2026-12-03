#pragma once
#include <map>
#include <string>
#include <vector>

using Vars = std::map<std::string, std::string>;
struct Point {
	double x, y;
};
struct Frame {
	std::string image;
	Point origin;
	std::map<std::string, Point> points;
	std::vector<std::vector<Point>> masks;
};
struct Animation {
	std::string name;
	double interval;
	bool loop;
	std::vector<Frame> frames;
};
struct Definition {
	std::string name, type, texture, text, font, atlas, tint, align, video;
	double w, h, scale, fontSize, opacity, spriteScale;
	Vars vars;
	std::map<std::string, Vars> behaviors;
	std::vector<Animation> animations;
};
struct Placement {
	std::string name, layer;
	double x, y, w, h, angle;
	int z;
	bool sized;
	Vars vars;
};
struct Instruction {
	std::string type;
	bool inverted;
	std::vector<std::string> params;
	std::vector<Instruction> nested;
};
enum class GameplayRule {
	None,
	MoveRight,
	MoveLeft,
	Jump,
	EarthKick,
	Dash,
	Fireball,
	EnemyContact,
	OrchidOwl,
	Lava,
	Fire,
	FireContinuous,
	Spikes,
	ElectricTrapOne,
	ElectricTrapTwo
};

struct Event {
	bool disabled;
	std::vector<Instruction> conditions, actions;
	std::vector<Event> children;
	GameplayRule gameplay = GameplayRule::None;

	static Event gameplayCheck(GameplayRule rule) {
		return {false, {}, {}, {}, rule};
	}
};
struct Layout {
	std::string name;
	int r, g, b;
	std::vector<std::string> layers;
	std::map<std::string, Definition> objects;
	std::vector<Placement> placements;
	std::map<std::string, std::vector<std::string>> groups;
	Vars vars;
	std::vector<Event> events;
};
struct Project {
	Vars resources, globals;
	std::map<std::string, std::vector<std::string>> dialogue;
	std::map<std::string, Definition> objects;
	std::map<std::string, std::vector<std::string>> groups;
	std::vector<Layout> layouts;
};
Project loadProject();
