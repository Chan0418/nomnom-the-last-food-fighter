#include "game.hpp"

using namespace std;

namespace {
struct Rotation {
	double x, y, cosine, sine;
	Rotation(const Box &box, double angle)
	    : x(box.x + box.w / 2), y(box.y + box.h / 2), cosine(cos(angle * radians)),
	      sine(sin(angle * radians)) {
	}
	Point apply(Point p) const {
		const auto dx = p.x - x, dy = p.y - y;
		return {x + dx * cosine - dy * sine, y + dx * sine + dy * cosine};
	}
};
} // namespace

// Calculate the world-space bounds from the sprite dimensions and collision mask
Box Game::box(Object &o, bool collision) {
	auto f = o.frame();
	auto b = image(f ? f->image : o.def->texture);
	double iw = b ? b->GetWidth() : max(1.0, o.w);
	double ih = b ? b->GetHeight() : max(1.0, o.h);
	double w = o.w > 0 ? o.w : iw * o.def->spriteScale, h = o.h > 0 ? o.h : ih * o.def->spriteScale;
	if (o.def->type.find("Text") != string::npos && !o.sized) {
		w = 0;
		h = o.def->fontSize * o.def->scale;
		for (auto c : wide(o.text)) {
			auto &glyphs = font(o.def->font).glyphs;
			auto i = glyphs.find(c);
			w += (i == glyphs.end() ? o.def->fontSize / 2 : i->second.advance) * o.def->scale;
		}
	}
	Box out{o.x - (f ? f->origin.x * w / iw : 0), o.y - (f ? f->origin.y * h / ih : 0), w, h};
	if (!collision) {
		return out;
	}
	if (o.angle != 0) {
		const Rotation rotation(out, o.angle);
		auto first = rotation.apply({out.x, out.y});
		double left = first.x, right = first.x, top = first.y, bottom = first.y;
		bool found = false;
		auto include = [&](Point q) {
			q = rotation.apply(q);
			if (!found) {
				left = right = q.x;
				top = bottom = q.y;
				found = true;
			}
			left = min(left, q.x);
			right = max(right, q.x);
			top = min(top, q.y);
			bottom = max(bottom, q.y);
		};
		if (f) {
			for (const auto &polygon : f->masks) {
				for (auto p : polygon) {
					const auto x = o.flip ? iw - p.x : p.x;
					include({out.x + x * w / iw, out.y + p.y * h / ih});
				}
			}
		}
		if (!found) {
			include({out.x, out.y});
			include({out.x + w, out.y});
			include({out.x, out.y + h});
			include({out.x + w, out.y + h});
		}
		return {left, top, right - left, bottom - top};
	}
	if (!f || f->masks.empty()) {
		return out;
	}
	double x1 = iw, y1 = ih, x2 = 0, y2 = 0;
	for (auto &polygon : f->masks) {
		for (auto p : polygon) {
			double x = o.flip ? iw - p.x : p.x;
			x1 = min(x1, x);
			x2 = max(x2, x);
			y1 = min(y1, p.y);
			y2 = max(y2, p.y);
		}
	}
	if (x2 <= x1 || y2 <= y1) {
		return out;
	}
	return {out.x + x1 * w / iw, out.y + y1 * h / ih, (x2 - x1) * w / iw, (y2 - y1) * h / ih};
}
::Point Game::point(Object &o, const string &name) {
	auto f = o.frame();
	if (!f) {
		return {o.x, o.y};
	}
	auto i = f->points.find(name);
	auto b = image(f->image);
	if (i == f->points.end() || !b) {
		return {o.x, o.y};
	}
	auto r = box(o);
	return Rotation(r, o.angle)
	    .apply({r.x + (o.flip ? b->GetWidth() - i->second.x : i->second.x) * r.w / b->GetWidth(),
	            r.y + i->second.y * r.h / b->GetHeight()});
}
static bool overlap(const Box &a, const Box &b) {
	return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}
bool Game::touches(Object &a, Object &b) {
	if (!overlap(box(a, true), box(b, true))) {
		return false;
	}
	auto polygons = [&](Object &o) {
		auto rect = box(o);
		auto f = o.frame();
		auto bitmap = f ? image(f->image) : nullptr;
		vector<vector<::Point>> result;
		if (bitmap && !f->masks.empty()) {
			result = f->masks;
			for (auto &polygon : result) {
				for (auto &q : polygon) {
					if (o.flip) {
						q.x = bitmap->GetWidth() - q.x;
					}
					q.x = rect.x + q.x * rect.w / bitmap->GetWidth();
					q.y = rect.y + q.y * rect.h / bitmap->GetHeight();
				}
			}
		} else {
			result.push_back({{rect.x, rect.y},
			                  {rect.x + rect.w, rect.y},
			                  {rect.x + rect.w, rect.y + rect.h},
			                  {rect.x, rect.y + rect.h}});
		}
		if (o.angle != 0) {
			const Rotation rotation(rect, o.angle);
			for (auto &polygon : result) {
				for (auto &p : polygon) {
					p = rotation.apply(p);
				}
			}
		}
		return result;
	};
	auto hasSeparatingAxis = [](const vector<::Point> &u, const vector<::Point> &v) {
		for (size_t j = 0; j < u.size(); ++j) {
			auto p = u[j], q = u[(j + 1) % u.size()];
			double nx = p.y - q.y, ny = q.x - p.x;
			if (nx == 0 && ny == 0) {
				continue;
			}
			auto extent = [&](const vector<::Point> &poly) {
				auto projection = [&](::Point t) { return t.x * nx + t.y * ny; };
				double low = projection(poly.front()), high = low;
				for (auto corner : poly) {
					auto d = projection(corner);
					low = min(low, d);
					high = max(high, d);
				}
				return pair{low, high};
			};
			auto [minU, maxU] = extent(u);
			auto [minV, maxV] = extent(v);
			if (maxU <= minV || maxV <= minU) {
				return true;
			}
		}
		return false;
	};
	auto left = polygons(a), right = polygons(b);
	for (auto &u : left) {
		for (auto &v : right) {
			if (u.size() >= 3 && v.size() >= 3 && !hasSeparatingAxis(u, v) && !hasSeparatingAxis(v, u)) {
				return true;
			}
		}
	}
	return false;
}
// Limit horizontal movement when a solid wall crosses the object path
void Game::moveX(Object &movingObject, double delta) {
	if (delta == 0) {
		return;
	}
	auto previousBox = box(movingObject, true);
	movingObject.x += delta;
	if (movingObject.behavior("PlatformBehavior::PlatformerObjectBehavior").empty()) {
		return;
	}
	auto hit = box(movingObject, true);
	for (const auto i : state->solidPlatforms) {
		auto &platform = state->objects[i];
		auto &settings = platform.behavior("PlatformBehavior::PlatformBehavior");
		if (&platform == &movingObject || platform.gone || settings.empty() ||
		    get(settings, "platformType") != "NormalPlatform") {
			continue;
		}
		auto b = box(platform, true);
		if (previousBox.y + previousBox.h <= b.y + 0.01 || !overlap(hit, b)) {
			continue;
		}
		if (delta > 0 && previousBox.x + previousBox.w <= b.x + 0.01) {
			movingObject.x -= hit.x + hit.w - b.x;
		}
		if (delta < 0 && previousBox.x >= b.x + b.w - 0.01) {
			movingObject.x += b.x + b.w - hit.x;
		}
		hit = box(movingObject, true);
	}
}
void Game::physics() {
	// Resolve all platform motion before testing where riders can stand.
	vector<pair<Object *, ::Point>> platforms;
	platforms.reserve(state->solidPlatforms.size());
	for (const auto i : state->solidPlatforms) {
		auto &o = state->objects[i];
		if (!o.gone) {
			platforms.emplace_back(&o, ::Point{o.x, o.y});
		}
	}
	for (auto &o : state->objects) {
		if (o.gone) {
			continue;
		}
		double step = (camera(o.layer).speed < 0 ? state->scale : camera(o.layer).speed) * dt;
		o.age += step;
		o.animTime += step;
		o.dash = max(0.0, o.dash - step);
		o.dashCooldown = max(0.0, o.dashCooldown - step);
		o.shot = max(0.0, o.shot - step);
		for (auto i = o.tweens.begin(); i != o.tweens.end();) {
			auto &t = i->second;
			double f = clamp((o.age - t.start) / max(0.001, t.duration), 0.0, 1.0);
			(t.horizontal ? o.x : o.y) = t.from + (t.to - t.from) * f;
			if (f >= 1) {
				i = o.tweens.erase(i);
			} else {
				++i;
			}
		}
		const auto &platformer = o.behavior("PlatformBehavior::PlatformerObjectBehavior");
		if (platformer.empty()) {
			o.x += o.vx * step;
			o.y += o.vy * step;
			if ((o.def->name == "Fireball" || o.def->name == "Chain") && o.age > 8) {
				o.gone = true;
			}
		}
	}
	for (auto &[platform, start] : platforms) {
		start = {platform->x - start.x, platform->y - start.y};
	}

	for (auto &o : state->objects) {
		if (o.gone) {
			continue;
		}
		const auto &platformer = o.behavior("PlatformBehavior::PlatformerObjectBehavior");
		if (platformer.empty()) {
			continue;
		}
		double step = (camera(o.layer).speed < 0 ? state->scale : camera(o.layer).speed) * dt;
		if (o.jump && (o.floor || o.canJump || o.air < o.airMax)) {
			if (!o.floor && !o.canJump) {
				++o.air;
			}
			o.jumpSpeed = numeric(get(platformer, "jumpSpeed"));
			o.jumpTime = 0;
			o.sustainingJump = true;
			o.vy = 0;
			o.floor = false;
			o.canJump = false;
		}
		if (o.floor) {
			const auto feet = box(o, true);
			for (const auto &[platform, shift] : platforms) {
				if (platform == &o || platform->gone || (shift.x == 0 && shift.y == 0)) {
					continue;
				}
				const auto surface = box(*platform, true);
				// Use the platform position from the previous step to identify its rider
				const auto oldLeft = surface.x - shift.x;
				const auto oldTop = surface.y - shift.y;
				if (abs(feet.y + feet.h - oldTop) > 0.05 || feet.x >= oldLeft + surface.w ||
				    feet.x + feet.w <= oldLeft) {
					continue;
				}
				moveX(o, shift.x);
				if (shift.y != 0) {
					const auto rider = box(o, true);
					if (rider.x < surface.x + surface.w && rider.x + rider.w > surface.x) {
						double carryY = shift.y;
						for (const auto &[obstacle, movement] : platforms) {
							if (obstacle == platform || obstacle == &o || obstacle->gone) {
								continue;
							}
							const auto bounds = box(*obstacle, true);
							if (rider.x >= bounds.x + bounds.w || rider.x + rider.w <= bounds.x) {
								continue;
							}
							if (carryY > 0 && rider.y + rider.h <= bounds.y) {
								carryY = min(carryY, bounds.y - rider.y - rider.h);
							}
							if (carryY < 0 && rider.y >= bounds.y + bounds.h &&
							    get(obstacle->behavior("PlatformBehavior::PlatformBehavior"),
							        "platformType") == "NormalPlatform") {
								carryY = max(carryY, bounds.y + bounds.h - rider.y);
							}
						}
						o.y += carryY;
					}
				}
				break;
			}
		}
		o.sustainingJump = o.sustainingJump && o.jump;
		o.jump = false;
		const auto &patrol = o.behavior("RectangleMovement::RectangleMovement");
		if (!patrol.empty()) {
			const auto span = o.vars.count("patrol_span") ? numeric(get(o.vars, "patrol_span"))
			                                              : numeric(get(patrol, "Width"));
			const auto duration = max(0.01, numeric(get(patrol, "HorizontalEdgeDuration")));
			const auto right = o.vars.count("patrol_right") == 0 || truth(get(o.vars, "patrol_right"));
			const auto end = right ? o.startX + span : o.startX;
			const auto speed = abs(span) / duration;
			const auto travel = clamp(end - o.x, -speed * step, speed * step);
			const auto before = o.x;
			bool supported = true;
			if (o.floor && travel != 0) {
				const auto body = box(o, true);
				// Check for ground ahead before moving a patrolling enemy
				const auto toe = body.x + body.w / 2 + travel;
				const auto feet = body.y + body.h;
				supported = any_of(platforms.begin(), platforms.end(), [&](const auto &entry) {
					auto &surface = *entry.first;
					if (&surface == &o || surface.gone || surface.def->name == "Lava") {
						return false;
					}
					const auto b = box(surface, true);
					return toe >= b.x && toe <= b.x + b.w && abs(feet - b.y) <= 2.1;
				});
			}
			if (supported) {
				moveX(o, travel);
			}
			if (!supported || abs(o.x - end) < 0.01 || abs(o.x - before - travel) > 0.01) {
				o.vars["patrol_right"] = right ? "false" : "true";
			}
		}
		double steeringY = 0;
		if (o.boid) {
			const auto dx = o.target.x - o.x, dy = o.target.y - o.y;
			const auto distance = hypot(dx, dy);
			if (distance > 1) {
				const auto travel = min(65 * step, distance);
				moveX(o, dx / distance * travel);
				steeringY = dy / distance * travel;
			}
		}
		double dy = 0;
		if (o.dash > 0) {
			moveX(o, (o.flip ? -1 : 1) * 500 * step);
			o.vy = o.jumpSpeed = 0;
		} else {
			moveX(o, o.vx * step);
			o.vx *= max(0.0, 1 - step * 5);
			const auto gravity = numeric(get(platformer, "gravity"));
			const auto previousFallSpeed = o.vy;
			o.vy = min(o.vy + gravity * step, numeric(get(platformer, "maxFallingSpeed")));
			dy = (previousFallSpeed + o.vy) * step / 2;
			if (o.jumpSpeed > 0) {
				const auto previousJumpSpeed = o.jumpSpeed;
				o.jumpTime += step;
				if (!o.sustainingJump || o.jumpTime >= numeric(get(platformer, "jumpSustainTime"))) {
					o.jumpSpeed -= gravity * step;
				}
				dy -= (previousJumpSpeed + o.jumpSpeed) * step / 2;
				o.jumpSpeed = max(0.0, o.jumpSpeed);
			}
		}
		dy += steeringY;
		auto previousBox = box(o, true);
		o.y += dy;
		auto hit = box(o, true);
		// A different animation frame can move the feet slightly into the floor.
		const double landingSlop = o.floor ? 2.0 : 0.05;
		o.floor = false;
		for (const auto i : state->solidPlatforms) {
			auto &platform = state->objects[i];
			auto &settings = platform.behavior("PlatformBehavior::PlatformBehavior");
			if (&platform == &o || platform.gone || settings.empty()) {
				continue;
			}
			auto b = box(platform, true);
			if (hit.x >= b.x + b.w || hit.x + hit.w <= b.x) {
				continue;
			}
			if (dy >= 0 && previousBox.y + previousBox.h <= b.y + landingSlop && hit.y + hit.h >= b.y) {
				o.y -= hit.y + hit.h - b.y;
				o.vy = o.jumpSpeed = 0;
				o.floor = true;
				o.air = 0;
			} else if (dy < 0 && get(settings, "platformType") == "NormalPlatform" &&
			           previousBox.y >= b.y + b.h && hit.y < b.y + b.h) {
				o.y += b.y + b.h - hit.y;
				o.jumpSpeed = 0;
			}
			hit = box(o, true);
		}
	}
}

bool Game::isSafeGround(Object &player) {
	const auto body = box(player, true);
	const auto feet = body.y + body.h;
	if (player.x <= numeric(get(state->vars, "x_boundary_min")) ||
	    player.x >= numeric(get(state->vars, "x_boundary_max")) ||
	    player.y <= numeric(get(state->vars, "y_boundary_min")) ||
	    player.y >= numeric(get(state->vars, "y_boundary_max"))) {
		return false;
	}

	bool supported = false;
	for (auto &o : state->objects) {
		if (o.gone || &o == &player) {
			continue;
		}
		const auto &name = o.def->name;
		const bool hazard = name == "Spikes" || name == "Lava" || name == "Fire" ||
		                    name == "FireContinuous" || name == "electric_trap1" || name == "electric_trap2";
		const auto &platform = o.behavior("PlatformBehavior::PlatformBehavior");
		if (!hazard && platform.empty()) {
			continue;
		}
		const auto bounds = box(o, true);
		if (hazard) {
			if (body.x < bounds.x + bounds.w + 14 && body.x + body.w > bounds.x - 14 &&
			    body.y - 8 < bounds.y + bounds.h && feet + 52 > bounds.y) {
				return false;
			}
			continue;
		}
		if (get(platform, "platformType") == "NormalPlatform" && body.x < bounds.x + bounds.w &&
		    body.x + body.w > bounds.x && body.y < bounds.y + bounds.h && feet > bounds.y + 1) {
			return false;
		}
		if (name == "Falling_Platform" || name == "MoveableBlock" || name == "Wood_Platform" ||
		    !o.tweens.empty() || o.vx != 0 || o.vy != 0 || get(platform, "platformType") == "Ladder") {
			continue;
		}
		const auto contact = min(body.x + body.w, bounds.x + bounds.w) - max(body.x, bounds.x);
		supported = supported || (contact >= body.w / 2 && abs(feet - bounds.y) <= 1);
	}
	return supported;
}

void Game::rememberSafeGround() {
	auto players = select("player", {});
	if (players.empty()) {
		return;
	}
	auto &player = *players.front();
	auto &history = state->safeGround;
	if (!player.floor || numeric(get(player.vars, "num_lives")) <= 0) {
		return;
	}
	if (!history.empty() && hypot(history.back().x - player.x, history.back().y - player.y) < 8) {
		return;
	}
	if (!isSafeGround(player)) {
		return;
	}
	history.push_back({player.x, player.y});
	if (history.size() > 96) {
		history.pop_front();
	}
}

// Return the player to safe ground or fall back to the recorded checkpoint
void Game::respawnFromHazard() {
	state->hazardRespawn = false;
	auto players = select("player", {});
	if (players.empty()) {
		return;
	}
	auto &player = *players.front();
	auto &history = state->safeGround;
	while (!history.empty()) {
		player.x = history.back().x;
		player.y = history.back().y;
		if (isSafeGround(player)) {
			break;
		}
		history.pop_back();
	}
	if (history.empty()) {
		player.x = numeric(get(player.vars, "respawn_point.X"));
		player.y = numeric(get(player.vars, "respawn_point.Y"));
	}
	player.vx = player.vy = player.jumpSpeed = player.dash = 0;
	player.jump = player.canJump = player.floor = player.sustainingJump = false;
	player.air = 0;
	player.tweens.clear();
	player.vars["isInvulnerable"] = "true";
	player.timers["hurt_timer"] = player.age;
}
