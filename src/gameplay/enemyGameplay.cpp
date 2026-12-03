#include "game.hpp"

using namespace std;

void Game::playAnimation(Object &object, const string &name) {
	const auto &animations = object.def->animations;
	for (size_t i = 0; i < animations.size(); ++i) {
		if (animations[i].name != name) {
			continue;
		}
		if (object.animation != int(i)) {
			object.animation = int(i);
			object.animTime = 0;
		}
		return;
	}
}

bool Game::earthKickReach(Object &player, Object &target) {
	if (get(player.vars, "element") != "earth") {
		return false;
	}
	const auto body = box(player, true);
	const auto obstacle = box(target, true);
	const auto middle = body.x + body.w / 2;
	const auto left = player.flip ? body.x - 14 : middle;
	const auto right = player.flip ? middle : body.x + body.w + 14;
	return left < obstacle.x + obstacle.w && right > obstacle.x && body.y < obstacle.y + obstacle.h &&
	       body.y + body.h > obstacle.y;
}

// Check kick hits before resolving enemy contact damage
void Game::enemyContact() {
	const auto players = select("player", {});
	if (players.empty()) {
		return;
	}
	auto &player = *players.front();
	const auto kick = player.timers.find("earth_mode");
	const auto damage = [&] {
		sound("assets/Stereo/mp3/JDSherbert - Pixel Game Essentials SFX Pack - Damage 1.mp3",
		      "effect" + to_string(soundIndex++ % 16),
		      false,
		      100);
	};
	for (auto *enemy : select("Enemy", {})) {
		const bool kicking = kick != player.timers.end() && truth(get(player.vars, "isKicking")) &&
		                     earthKickReach(player, *enemy);
		const bool contact = touches(player, *enemy);
		const auto playerBody = box(player, true);
		const auto enemyBody = box(*enemy, true);
		const bool stomp = contact && enemy->def->name != "Orchid_Owl" && !player.floor &&
		                   player.vy > player.jumpSpeed && playerBody.y + playerBody.h <= enemyBody.y + 9;
		if (kicking || stomp) {
			if (kicking) {
				const auto hit = enemy->timers.find("last_player_kick");
				if (hit != enemy->timers.end() && hit->second == kick->second) {
					continue;
				}
				enemy->timers["last_player_kick"] = kick->second;
			}
			const auto hp = numeric(get(enemy->vars, "hp")) - 1;
			enemy->vars["hp"] = number(hp);
			playAnimation(*enemy, "Hurt");
			enemy->gone = hp <= 0;
			if (stomp) {
				player.canJump = player.jump = true;
			}
			damage();
		} else if (contact && !truth(get(player.vars, "isInvulnerable"))) {
			player.vars["num_lives"] = number(numeric(get(player.vars, "num_lives")) - 1);
			player.vars["isInvulnerable"] = "true";
			player.timers["hurt_timer"] = player.age;
			playAnimation(player, get(player.vars, "element") + "_hurt");
			damage();
		}
	}
}

void Game::settleFireAnimation() {
	if (keyState(variable("Controls.left"), 0) || keyState(variable("Controls.right"), 0)) {
		return;
	}
	for (auto *player : select("player", {})) {
		const auto animation = player->anim();
		if (animation && animation->name == "fire_move") {
			playAnimation(*player, "fire_idle");
		}
	}
}

// Place eight shots just outside the owl's sprite so the volley spreads evenly.
void Game::fireOwlVolley(Object &owl) {
	if (owl.shot > 0) {
		return;
	}
	const auto &settings = owl.behavior("FireBullet::FireBullet");
	const string layer = get(settings, "BulletLayer");
	owl.shot = numeric(get(settings, "FireCooldown"));
	const Box bounds = box(owl);
	const double centerX = bounds.x + bounds.w / 2;
	const double centerY = bounds.y + bounds.h / 2;
	const double reach = max(bounds.w, bounds.h) / 2 + 4;
	for (int direction = 0; direction < 8; ++direction) {
		const double angle = direction * 45 * radians;
		const double x = cos(angle);
		const double y = sin(angle);
		if (Object *shot =
		        create({"Chain", layer, centerX + x * reach, centerY + y * reach, 0, 0, 0, 100, false, {}})) {
			shot->vx = x * 100;
			shot->vy = y * 100;
		}
	}
}

// Nearby owls pursue Nomnom and steer away when they get too close.
void Game::updateOrchidOwls(Object &player, const Picks &picks) {
	for (Object *owl : select("Orchid_Owl", picks)) {
		const double dx = owl->x - player.x;
		const double dy = owl->y - player.y;
		const double distance = hypot(dx, dy);
		if (distance > 150) {
			continue;
		}
		fireOwlVolley(*owl);
		owl->boid = true;
		owl->target = {player.x, player.y};
		if (distance > 0 && distance < 10) {
			owl->target = {owl->x + dx, owl->y + dy};
		}
	}
}
