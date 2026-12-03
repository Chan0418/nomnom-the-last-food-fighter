#include "game.hpp"
#include <cctype>
#include <cstdlib>
#include <stdexcept>

using namespace std;

namespace {
constexpr const char *onceType = "BuiltinCommonInstructions::Once";
constexpr const char *orType = "BuiltinCommonInstructions::Or";
string clipUtf8(const string &value, size_t count) {
	size_t end = min(count, value.size());
	while (end < value.size() && (static_cast<unsigned char>(value[end]) & 0xc0) == 0x80) {
		++end;
	}
	return value.substr(0, end);
}
double math(double old, const string &op, double val) {
	if (op == "+") {
		return old + val;
	}
	if (op == "-") {
		return old - val;
	}
	if (op == "*") {
		return old * val;
	}
	if (op == "/") {
		return val ? old / val : 0;
	}
	return val;
}
bool compare(double a, const string &op, double b) {
	if (op == "<") {
		return a < b;
	}
	if (op == "<=") {
		return a <= b;
	}
	if (op == ">") {
		return a > b;
	}
	if (op == ">=") {
		return a >= b;
	}
	if (op == "!=") {
		return a != b;
	}
	return a == b;
}
bool contains(const Box &b, Point p) {
	return p.x >= b.x && p.y >= b.y && p.x < b.x + b.w && p.y < b.y + b.h;
}

// Read numeric and text expressions from the compiled level rules
class Expression {
  public:
	using Read = function<string(const string &, const vector<string> &, bool)>;
	Expression(const string &input, Read read) : text(input), resolve(move(read)) {
	}
	string sum() {
		auto lhs = product();
		for (;;) {
			if (eat('+')) {
				auto rhs = product();
				if ((!lhs.empty() && !isNumber(lhs)) || (!rhs.empty() && !isNumber(rhs))) {
					lhs += rhs;
				} else {
					lhs = number(numeric(lhs) + numeric(rhs));
				}
			} else if (eat('-')) {
				lhs = number(numeric(lhs) - numeric(product()));
			} else {
				return lhs;
			}
		}
	}

  private:
	const string &text;
	Read resolve;
	size_t i = 0;
	static bool isNumber(const string &str) {
		char *end = nullptr;
		strtod(str.c_str(), &end);
		return *end == 0;
	}
	void ws() {
		while (i < text.size() && isspace(static_cast<unsigned char>(text[i]))) {
			++i;
		}
	}
	bool eat(char ch) {
		ws();
		if (i == text.size() || text[i] != ch) {
			return false;
		}
		++i;
		return true;
	}
	string product() {
		auto lhs = atom();
		for (;;) {
			if (eat('*')) {
				lhs = number(numeric(lhs) * numeric(atom()));
			} else if (eat('/')) {
				auto n = numeric(atom());
				lhs = number(n ? numeric(lhs) / n : 0);
			} else {
				return lhs;
			}
		}
	}
	string atom() {
		if (eat('-')) {
			return number(-numeric(atom()));
		}
		if (eat('(')) {
			auto value = sum();
			eat(')');
			return value;
		}
		if (eat('"')) {
			string value;
			while (i < text.size() && text[i] != '"') {
				if (text[i] == '\\' && i + 1 < text.size()) {
					++i;
					value += text[i] == 'n' ? '\n' : text[i];
				} else {
					value += text[i];
				}
				++i;
			}
			eat('"');
			return value;
		}
		if (i == text.size()) {
			return {};
		}
		if (isdigit(static_cast<unsigned char>(text[i])) || text[i] == '.') {
			char *end = nullptr;
			auto start = text.c_str() + i;
			auto value = strtod(start, &end);
			if (end == start) {
				return {};
			}
			i += end - start;
			return number(value);
		}
		string name;
		while (i < text.size()) {
			char ch = text[i];
			if (isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == '.' || ch == ':') {
				name += ch;
				++i;
			} else if (eat('[')) {
				name += "[" + sum() + "]";
				eat(']');
			} else {
				break;
			}
		}
		if (name.empty()) {
			return {};
		}
		if (!eat('(')) {
			return resolve(name, {}, false);
		}
		vector<string> args;
		if (!eat(')')) {
			do {
				args.push_back(sum());
			} while (eat(','));
			eat(')');
		}
		return resolve(name, args, true);
	}
};
} // namespace
string Game::variable(const string &name) const {
	return state->vars.count(name) ? get(state->vars, name) : get(globals, name);
}
void Game::setVariable(const string &name, const string &op, const string &value) {
	auto &table = (state->vars.count(name) || !globals.count(name)) ? state->vars : globals;
	table[name] = op == "=" ? value : number(math(numeric(get(table, name)), op, numeric(value)));
	if (state->layout->name == "settings" && name.rfind("Controls.", 0) == 0 && !table[name].empty()) {
		saveControls();
	}
}
string Game::index(const string &name, const Picks &picks, Object *object) {
	auto start = name.find('[');
	if (start == string::npos) {
		return name;
	}
	auto end = name.rfind(']');
	return name.substr(0, start + 1) + eval(name.substr(start + 1, end - start - 1), picks, object) +
	       name.substr(end);
}
string Game::eval(const string &input, const Picks &picks, Object *selected) {
	return Expression(input,
	                  [&](const string &name, const vector<string> &a, bool call) -> string {
		                  if (name == "lerp" && a.size() == 3) {
			                  return number(numeric(a[0]) + (numeric(a[1]) - numeric(a[0])) * numeric(a[2]));
		                  }
		                  if (name == "CameraCenterX") {
			                  return number(camera(a.empty() ? "" : a[0]).x);
		                  }
		                  if (name == "CameraCenterY") {
			                  return number(camera(a.empty() ? "" : a[0]).y);
		                  }
		                  if (name == "TimeScale") {
			                  return number(state->scale);
		                  }
		                  if (name == "LastPressedKey") {
			                  return lastKey;
		                  }
		                  if (name == "TimerElapsedTime" && !a.empty() && state->timers.count(a[0])) {
			                  return number(state->time - state->timers[a[0]]);
		                  }
		                  if (name == "DialogueTree::ClippedLineText") {
			                  return clipUtf8(line(), state->clip);
		                  }
		                  auto split = name.find('.');
		                  if (split == string::npos) {
			                  return variable(name);
		                  }
		                  auto who = name.substr(0, split), field = name.substr(split + 1);
		                  if (who == "Controls") {
			                  return variable(name);
		                  }
		                  auto items = select(who, picks);
		                  auto o = (selected && selected->def->name == who)
		                               ? selected
		                               : (items.empty() ? nullptr : items.front());
		                  if (!o) {
			                  return variable(name);
		                  }
		                  if (!call) {
			                  return get(o->vars, field);
		                  }
		                  if (field == "X") {
			                  return number(o->x);
		                  }
		                  if (field == "Y") {
			                  return number(o->y);
		                  }
		                  if (field == "PointX" || field == "PointY") {
			                  auto xy = point(*o, a.empty() ? "" : a[0]);
			                  return number(field == "PointX" ? xy.x : xy.y);
		                  }
		                  return {};
	                  })
	    .sum();
}
// Pass matching object instances from each rule to its child rules
void Game::events(const vector<Event> &list, const Picks &inherited) {
	for (auto &e : list) {
		if (state->hazardRespawn) {
			return;
		}
		if (e.disabled) {
			continue;
		}
		if (e.gameplay != GameplayRule::None) {
			runGameplayRule(e.gameplay, inherited);
			continue;
		}
		Picks picks = inherited;
		bool run = true;
		for (auto &c : e.conditions) {
			if (!condition(c, picks)) {
				run = false;
				break;
			}
		}
		if (!run) {
			continue;
		}
		for (auto &a : e.actions) {
			action(a, picks);
		}
		events(e.children, picks);
	}
}
// Evaluate a rule condition and keep the objects that matched it
bool Game::condition(const Instruction &instruction, Picks &picks) {
	auto &conditionType = instruction.type;
	auto parameter = [&](size_t n) {
		return n < instruction.params.size() ? instruction.params[n] : string{};
	};
	auto readValue = [&](size_t n, Object *o = nullptr) { return eval(parameter(n), picks, o); };
	auto readNumber = [&](size_t n, Object *o = nullptr) { return numeric(readValue(n, o)); };
	auto testObjects = [&](auto test) {
		auto n = parameter(0);
		auto list = select(n, picks);
		vector<Object *> accepted;
		for (auto *o : list) {
			if (test(*o) != instruction.inverted) {
				accepted.push_back(o);
			}
		}
		picks[n] = accepted;
		return !accepted.empty();
	};
	bool yes = false;
	if (conditionType == onceType) {
		auto it = state->once.find(&instruction);
		yes = it == state->once.end() || it->second + 1 != state->tick;
		state->once[&instruction] = state->tick;
	} else if (conditionType == orType) {
		Picks merged;
		for (auto &sub : instruction.nested) {
			Picks branch = picks;
			if (!condition(sub, branch)) {
				continue;
			}
			yes = true;
			for (auto &[name, list] : branch) {
				for (auto *o : list) {
					auto &dst = merged[name];
					if (find(dst.begin(), dst.end(), o) == dst.end()) {
						dst.push_back(o);
					}
				}
			}
		}
		if (yes) {
			for (auto &[name, list] : merged) {
				picks[name] = move(list);
			}
		}
	} else if (conditionType == "SceneJustBegins") {
		yes = state->tick == 0;
	} else if (conditionType == "SceneJustResumed") {
		yes = state->resumed;
	} else if (conditionType == "KeyFromTextPressed") {
		yes = keyState(readValue(1), 0);
	} else if (conditionType == "KeyFromTextJustPressed") {
		yes = keyState(readValue(1), 1);
	} else if (conditionType == "KeyFromTextReleased") {
		yes = keyState(readValue(1), 2);
	} else if (conditionType == "MouseButtonFromTextPressed") {
		yes = keys[VK_LBUTTON];
	} else if (conditionType == "MouseButtonFromTextReleased") {
		yes = !keys[VK_LBUTTON] && previous[VK_LBUTTON];
	} else if (conditionType == "AnyKeyPressed" || conditionType == "AnyKeyReleased") {
		for (size_t k = 8; k < keys.size(); ++k) {
			if (conditionType == "AnyKeyPressed" ? keys[k] : (!keys[k] && previous[k])) {
				yes = true;
				break;
			}
		}
	} else if (conditionType == "IsCursorOnObject") {
		return testObjects([&](Object &o) { return !o.hidden && contains(box(o), cursor(o.layer)); });
	} else if (conditionType == "BooleanVariable") {
		yes = truth(variable(index(parameter(0), picks, nullptr))) == truth(parameter(1));
	} else if (conditionType == "StringVariable") {
		yes = (variable(index(parameter(0), picks, nullptr)) == readValue(2)) == (parameter(1) != "!=");
	} else if (conditionType == "BooleanObjectVariable") {
		return testObjects([&](Object &o) {
			return truth(get(o.vars, index(parameter(1), picks, &o))) == truth(parameter(2));
		});
	} else if (conditionType == "StringObjectVariable") {
		return testObjects([&](Object &o) {
			return (get(o.vars, index(parameter(1), picks, &o)) == readValue(3, &o)) ==
			       (parameter(2) != "!=");
		});
	} else if (conditionType == "NumberObjectVariable") {
		return testObjects([&](Object &o) {
			return compare(
			    numeric(get(o.vars, index(parameter(1), picks, &o))), parameter(2), readNumber(3, &o));
		});
	} else if (conditionType == "PosX" || conditionType == "PosY") {
		return testObjects([&](Object &o) {
			return compare(conditionType == "PosX" ? o.x : o.y, parameter(1), readNumber(2, &o));
		});
	} else if (conditionType == "CompareTimer") {
		auto key = readValue(1);
		auto it = state->timers.find(key);
		yes = it != state->timers.end() && compare(state->time - it->second, parameter(2), readNumber(3));
	} else if (conditionType == "CompareObjectTimer") {
		return testObjects([&](Object &o) {
			auto it = o.timers.find(readValue(1, &o));
			return it != o.timers.end() && compare(o.age - it->second, parameter(2), readNumber(3, &o));
		});
	} else if (conditionType == "CollisionNP" || conditionType == "Distance") {
		auto others = select(parameter(1), picks);
		vector<Object *> hit;
		bool ok = testObjects([&](Object &o) {
			bool found = false;
			auto matches = [&](Object &target) {
				if (conditionType == "CollisionNP") {
					return touches(o, target);
				}
				return hypot(o.x - target.x, o.y - target.y) <= readNumber(2, &o);
			};
			for (auto *b : others) {
				if (b != &o && matches(*b)) {
					found = true;
					if (find(hit.begin(), hit.end(), b) == hit.end()) {
						hit.push_back(b);
					}
				}
			}
			return found;
		});
		if (!instruction.inverted) {
			picks[parameter(1)] = move(hit);
		}
		return ok;
	} else if (conditionType == "AnimatableCapability::AnimatableBehavior::HasAnimationEnded") {
		return testObjects([](Object &o) {
			auto a = o.anim();
			return a && !a->loop && o.animTime >= a->interval * a->frames.size();
		});
	} else if (conditionType == "PlatformBehavior::IsOnFloor") {
		return testObjects([](Object &o) { return o.floor; });
	} else if (conditionType == "PlatformBehavior::IsFalling") {
		return testObjects([](Object &o) { return !o.floor && o.vy > o.jumpSpeed; });
	} else if (conditionType == "PlatformBehavior::PlatformerObjectBehavior::IsMovingEvenALittle") {
		return testObjects([&](Object &o) {
			return abs(o.x - o.oldX) > 0.001 || abs(o.vx) > 0.1 ||
			       (!truth(get(o.vars, "no_movement")) &&
			        (keyState(variable("Controls.left"), 0) || keyState(variable("Controls.right"), 0)));
		});
	} else if (conditionType == "AdvancedJump::HorizontalDash::IsDashing") {
		return testObjects([](Object &o) { return o.dash > 0; });
	} else if (conditionType == "FlippableCapability::FlippableBehavior::FlippedX") {
		return testObjects([](Object &o) { return o.flip; });
	} else if (conditionType == "FireBullet::FireBullet::IsFiringCooldownActive") {
		return testObjects([](Object &o) { return o.shot > 0; });
	} else if (conditionType == "RectangleMovement::RectangleMovement::IsMovingRight" ||
	           conditionType == "RectangleMovement::RectangleMovement::IsMovingLeft") {
		return testObjects([&](Object &o) {
			const bool right = !o.vars.count("patrol_right") || truth(get(o.vars, "patrol_right"));
			return (right != (numeric(get(o.vars, "patrol_span")) < 0)) ==
			       (conditionType == "RectangleMovement::RectangleMovement::IsMovingRight");
		});
	} else if (conditionType == "DialogueTree::HasClippedTextScrollingCompleted") {
		yes = state->clip >= line().size();
	} else if (conditionType == "DialogueTree::IsDialogueLineType") {
		yes = state->dialogue && state->line < state->dialogue->size() && readValue(0) == "text";
	} else if (conditionType == "DialogueTree::IsDialogueRunning") {
		yes = state->dialogue && state->line < state->dialogue->size();
	} else if (conditionType == "Video::Ended") {
		yes = videoEnded();
	} else {
		throw runtime_error("Unsupported condition: " + conditionType);
	}
	return yes != instruction.inverted;
}
// Apply the rule to the objects selected by its conditions
void Game::action(const Instruction &instruction, Picks &picks) {
	auto &actionType = instruction.type;
	auto parameter = [&](size_t n) {
		return n < instruction.params.size() ? instruction.params[n] : string{};
	};
	auto readValue = [&](size_t n, Object *o = nullptr) { return eval(parameter(n), picks, o); };
	auto readNumber = [&](size_t n, Object *o = nullptr) { return numeric(readValue(n, o)); };
	auto forEachObject = [&](auto apply) {
		for (auto *o : select(parameter(0), picks)) {
			apply(*o);
		}
	};
	if (actionType == "Scene" || actionType == "PushScene") {
		next = readValue(1);
		push = actionType == "PushScene";
	} else if (actionType == "PopScene") {
		pop = true;
	} else if (actionType == "ContinueCampaign") {
		saveRequest = "continue";
	} else if (actionType == "AutosaveCheckpoint") {
		autosaveCheckpoint(parameter(0), picks);
	} else if (actionType == "NextFromResults") {
		const int index = campaignIndex(finishedLevel);
		next = index < 0 ? "main menu" : get(globals, "Levels[" + to_string(index + 1) + "]");
		if (next.empty()) {
			next = "main menu";
		}
	} else if (actionType == "RespawnFromHazard") {
		state->hazardRespawn = true;
	} else if (actionType == "Quit") {
		quit = true;
	} else if (actionType == "PickAllInstances") {
		picks.erase(parameter(1));
	} else if (actionType == "Hide" || actionType == "Show") {
		forEachObject([&](Object &o) { o.hidden = actionType == "Hide"; });
	} else if (actionType == "Delete") {
		forEachObject([](Object &o) { o.gone = true; });
	} else if (actionType == "ResetTimer") {
		state->timers[readValue(1)] = state->time;
	} else if (actionType == "RemoveTimer") {
		state->timers.erase(readValue(1));
	} else if (actionType == "ResetObjectTimer") {
		forEachObject([&](Object &o) { o.timers[readValue(1, &o)] = o.age; });
	} else if (actionType == "RemoveObjectTimer") {
		forEachObject([&](Object &o) { o.timers.erase(readValue(1, &o)); });
	} else if (actionType == "SetBooleanVariable") {
		setVariable(index(parameter(0), picks, nullptr), "=", parameter(1));
	} else if (actionType == "SetStringVariable" || actionType == "SetNumberVariable") {
		setVariable(index(parameter(0), picks, nullptr), parameter(1), readValue(2));
	} else if (actionType == "SetBooleanObjectVariable") {
		forEachObject([&](Object &o) { o.vars[index(parameter(1), picks, &o)] = parameter(2); });
	} else if (actionType == "SetStringObjectVariable" || actionType == "SetNumberObjectVariable") {
		forEachObject([&](Object &o) {
			auto k = index(parameter(1), picks, &o);
			auto value = readValue(3, &o);
			o.vars[k] = parameter(2) == "="
			                ? value
			                : number(math(numeric(get(o.vars, k)), parameter(2), numeric(value)));
		});
	} else if (actionType == "SetX" || actionType == "SetY") {
		forEachObject([&](Object &o) {
			if (actionType == "SetY") {
				o.y = math(o.y, parameter(1), readNumber(2, &o));
			} else if (parameter(1) == "=") {
				o.x = readNumber(2, &o);
			} else {
				moveX(o, math(o.x, parameter(1), readNumber(2, &o)) - o.x);
			}
		});
	} else if (actionType == "ZoomCamera") {
		camera(readValue(2)).zoom = max(0.01, readNumber(1));
	} else if (actionType == "SetCameraCenterX" || actionType == "SetCameraCenterY") {
		auto &c = camera(readValue(3));
		auto &v = actionType == "SetCameraCenterX" ? c.x : c.y;
		v = math(v, parameter(1), readNumber(2));
	} else if (actionType == "CenterCameraOnObject") {
		auto list = select(parameter(1), picks);
		if (!list.empty()) {
			for (auto &layer : state->layout->layers) {
				if (layer == "ui" || layer == "bg") {
					continue;
				}
				auto &c = camera(layer);
				c.x = list.front()->x;
				c.y = list.front()->y;
			}
		}
	} else if (actionType == "ChangeTimeScale") {
		state->scale = readNumber(1);
	} else if (actionType == "ChangeLayerTimeScale") {
		camera(readValue(1)).speed = readNumber(2);
	} else if (actionType == "AnimatableCapability::AnimatableBehavior::SetName") {
		forEachObject([&](Object &o) { playAnimation(o, readValue(3, &o)); });
	} else if (actionType == "TextContainerCapability::TextContainerBehavior::SetValue") {
		forEachObject([&](Object &o) { o.text = readValue(3, &o); });
	} else if (actionType == "FlippableCapability::FlippableBehavior::FlipX") {
		forEachObject([&](Object &o) { o.flip = truth(parameter(2)); });
	} else if (actionType == "PlatformBehavior::SetCanJump") {
		forEachObject([](Object &o) { o.canJump = true; });
	} else if (actionType == "AdvancedJump::AdvancedJump::SetAirJumpCountMaximum") {
		forEachObject([&](Object &o) { o.airMax = int(readNumber(2, &o)); });
	} else if (actionType == "ClearForces") {
		forEachObject([](Object &o) { o.vx = o.vy = 0; });
	} else if (actionType == "AddForceAL") {
		forEachObject([&](Object &o) {
			auto a = readNumber(1, &o) * radians, s = readNumber(2, &o);
			o.vx = cos(a) * s;
			o.vy = sin(a) * s;
		});
	} else if (actionType == "AddForceXY") {
		forEachObject([&](Object &o) {
			o.vx = readNumber(1, &o);
			if (readNumber(2, &o) != 0) {
				o.vy = readNumber(2, &o);
			}
		});
	} else if (actionType == "RotateTowardAngle") {
		forEachObject([&](Object &o) { o.angle = readNumber(1, &o); });
	} else if (actionType == "Create") {
		if (auto *o =
		        create({parameter(1), readValue(4), readNumber(2), readNumber(3), 0, 0, 0, 100, false, {}})) {
			picks[parameter(1)] = {o};
		}
	} else if (actionType == "Tween::TweenBehavior::AddObjectPositionXTween2" ||
	           actionType == "Tween::TweenBehavior::AddObjectPositionYTween2") {
		forEachObject([&](Object &o) {
			bool x = actionType.find("PositionX") != string::npos;
			const auto name = readValue(2, &o);
			const auto destination = readNumber(3, &o);
			// Face the destination when Chichi moves to the next tutorial stop
			if (x && name == "chichi_reposition" && destination != o.x) {
				o.flip = destination < o.x;
			}
			o.tweens[name] = {x, x ? o.x : o.y, destination, o.age, readNumber(5, &o)};
		});
	} else if (actionType == "PlaySound") {
		sound(parameter(1),
		      "effect" + to_string(soundIndex++ % 16),
		      truth(parameter(2)),
		      parameter(3).empty() ? 100 : int(readNumber(3)));
	} else if (actionType == "PlayMusicOnChannel") {
		sound(parameter(1),
		      "music" + parameter(2),
		      truth(parameter(3)),
		      parameter(4).empty() ? 100 : int(readNumber(4)));
	} else if (actionType == "PauseMusicChannel" || actionType == "ResumeMusicChannel") {
		pauseMusic(parameter(1), actionType == "PauseMusicChannel");
	} else if (actionType == "Video::Play") {
		forEachObject([&](Object &o) { videoPlay(o.def->video); });
	} else if (actionType == "DialogueTree::LoadDialogueFromJsonFile") {
		// The supplied dialogue file is compiled into the project table.
	} else if (actionType == "DialogueTree::StartDialogueFromBranch") {
		auto d = project.dialogue.find(readValue(0));
		state->dialogue = d == project.dialogue.end() ? nullptr : &d->second;
		state->line = state->clip = 0;
	} else if (actionType == "DialogueTree::ScrollClippedText") {
		state->clip += max<size_t>(1, size_t(numeric(variable("TextSpeedScroll"))));
	} else if (actionType == "DialogueTree::CompleteClippedTextScrolling") {
		state->clip = line().size();
	} else if (actionType == "DialogueTree::GoToNextLine") {
		++state->line;
		state->clip = 0;
	} else if (actionType == "SaveState::CreateGameSaveStateInStorage") {
		saveRequest = "save";
	} else if (actionType == "SaveState::RestoreGameSaveStateFromStorage") {
		saveRequest = "restore";
	} else {
		throw runtime_error("Unsupported action: " + actionType);
	}
}
