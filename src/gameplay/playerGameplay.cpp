#include "game.hpp"

using namespace std;

// Run the named gameplay checks in the same order as the level events.
void Game::runGameplayRule(GameplayRule rule, const Picks &picks) {
	if (rule == GameplayRule::EnemyContact) {
		enemyContact();
		return;
	}

	const auto players = select("player", picks);
	if (players.empty()) {
		return;
	}
	Object &player = *players.front();
	switch (rule) {
	case GameplayRule::MoveRight:
		movePlayer(player, false);
		break;
	case GameplayRule::MoveLeft:
		movePlayer(player, true);
		break;
	case GameplayRule::Jump:
		jumpPlayer(player);
		break;
	case GameplayRule::EarthKick:
		updateEarthKick(player);
		break;
	case GameplayRule::Dash:
		dashPlayer(player);
		break;
	case GameplayRule::Fireball:
		firePlayerShot(player);
		break;
	case GameplayRule::OrchidOwl:
		updateOrchidOwls(player, picks);
		break;
	case GameplayRule::Lava:
		checkHazard(player, "Lava", "fire");
		break;
	case GameplayRule::Fire:
		checkHazard(player, "Fire", "fire");
		break;
	case GameplayRule::FireContinuous:
		checkHazard(player, "FireContinuous", "fire");
		break;
	case GameplayRule::Spikes:
		checkHazard(player, "Spikes");
		break;
	case GameplayRule::ElectricTrapOne:
		checkHazard(player, "electric_trap1", "electric");
		break;
	case GameplayRule::ElectricTrapTwo:
		checkHazard(player, "electric_trap2", "electric");
		break;
	case GameplayRule::None:
	case GameplayRule::EnemyContact:
		break;
	}
}

// Energy Bar increases the distance covered on each movement step.
void Game::movePlayer(Object &player, bool left) {
	const char *binding = left ? "Controls.left" : "Controls.right";
	if (!keyState(variable(binding), 0) || truth(get(player.vars, "no_movement"))) {
		return;
	}
	const string element = get(player.vars, "element");
	const double distance = element == "electric" ? 4.5 : 3.0;
	player.flip = left;
	player.vars["facingLeft"] = left ? "True" : "False";
	playAnimation(player, element + "_move");
	const double targetX = player.x + (left ? -distance : distance) * state->scale;
	moveX(player, targetX - player.x);
}

// Popcorn can jump again in the air until the player lands.
void Game::jumpPlayer(Object &player) {
	const double jumpsUsed = numeric(get(player.vars, "hasJumped"));
	const double jumpLimit = numeric(get(player.vars, "num_jumps"));
	const bool isPopcorn = get(player.vars, "element") == "air";
	if (jumpsUsed >= jumpLimit || !keyState(variable("Controls.jump"), 1) ||
	    truth(get(player.vars, "no_movement")) || (!isPopcorn && !player.floor)) {
		return;
	}

	player.jump = true;
	sound("assets/Stereo/mp3/JDSherbert - Pixel Game Essentials SFX Pack - Jump 1.mp3",
	      "effect" + to_string(soundIndex++ % 16),
	      false,
	      100);
	if (player.floor) {
		player.vars["hasJumped"] = number(jumpsUsed + 1);
	} else {
		player.vars["hasJumped"] = number(jumpLimit);
	}
}

// A kick can start a block's break animation during its half-second attack window.
void Game::updateEarthKick(Object &player) {
	const bool isFries = get(player.vars, "element") == "earth";
	if (isFries && keyState(variable("Controls.kick"), 1) && !truth(variable("inDialog"))) {
		playAnimation(player, "earth_kick");
		player.timers["earth_mode"] = player.age;
		player.vars["isKicking"] = "True";
		sound("assets/freesound_community-punch-2-37333.mp3",
		      "effect" + to_string(soundIndex++ % 16),
		      false,
		      100);
	}

	const auto kick = player.timers.find("earth_mode");
	if (!isFries || (kick != player.timers.end() && player.age - kick->second >= 0.5)) {
		player.timers.erase("earth_mode");
		player.vars["isKicking"] = "False";
	}

	bool brokeBlock = false;
	for (Object *block : select("BreakableBlock", {})) {
		if (truth(get(player.vars, "isKicking")) && earthKickReach(player, *block)) {
			playAnimation(*block, "HitSide");
			block->vars["breaking"] = "True";
		}
		const Animation *animation = block->anim();
		if (truth(get(block->vars, "breaking")) && animation && !animation->loop &&
		    block->animTime >= animation->interval * animation->frames.size()) {
			block->gone = true;
			brokeBlock = true;
		}
	}
	if (brokeBlock) {
		sound("Block Break 1.wav", "effect" + to_string(soundIndex++ % 16), false, 100);
	}
}

// Hold the dash key through a frame without starting a new dash on the next frame.
void Game::dashPlayer(Object &player) {
	const string element = get(player.vars, "element");
	if (!keyState(variable("Controls.dash"), 0) || truth(get(player.vars, "no_movement")) ||
	    truth(variable("inDialog")) || (element != "air" && element != "electric")) {
		return;
	}
	const bool continued = state->lastDashInputTick && *state->lastDashInputTick + 1 == state->tick;
	state->lastDashInputTick = state->tick;
	if (!continued && player.dashCooldown <= 0) {
		player.dash = 0.25;
		player.dashCooldown = 0.5;
	}
}

// Aim with Up or Crouch. A horizontal shot uses the direction Nomnom faces.
void Game::firePlayerShot(Object &player) {
	if (!keyState(variable("Controls.attack"), 0) || get(player.vars, "element") != "fire" ||
	    truth(variable("inDialog")) || player.shot > 0) {
		return;
	}

	constexpr double shotSpeed = 400;
	const bool aimUp = keyState(variable("Controls.up"), 0);
	const bool aimDown = keyState(variable("Controls.crouch"), 0);
	Point origin = point(player, "Fireball_Side");
	double direction = player.flip ? 180 : 0;
	double spriteAngle = 0;

	if (aimUp) {
		origin = point(player, "Fireball_Up");
		origin.x -= 12;
		direction = 270;
		spriteAngle = 90;
	} else if (aimDown) {
		origin = point(player, "Platform");
		origin.x -= 12;
		direction = 90;
		spriteAngle = 270;
	} else {
		origin.y -= 12;
		if (player.flip) {
			origin.x -= 24;
		}
	}

	const auto &settings = player.behavior("FireBullet::FireBullet");
	player.shot = numeric(get(settings, "FireCooldown"));
	sound("assets/fireball maybe.wav", "effect" + to_string(soundIndex++ % 16), false, 100);
	const double angle = direction * radians;
	if (Object *shot =
	        create({"Fireball", get(settings, "BulletLayer"), origin.x, origin.y, 0, 0, 0, 100, false, {}})) {
		shot->vx = cos(angle) * shotSpeed;
		shot->vy = sin(angle) * shotSpeed;
		shot->angle = spriteAngle;
		shot->flip = !aimUp && !aimDown && player.flip;
	}

	// Recoil pushes away from the shot. Crouch takes precedence for vertical recoil.
	const double recoil = (aimDown ? 90 : aimUp ? 270 : player.flip ? 0 : 180) * radians;
	player.vx = cos(recoil) * shotSpeed;
	player.vy = sin(recoil) * shotSpeed;
}
