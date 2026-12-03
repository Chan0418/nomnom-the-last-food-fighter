#include "game.hpp"

using namespace std;

// A hazard costs one life and returns the player to the most recent safe ground.
void Game::checkHazard(Object &player, const string &name, const string &immuneElement) {
	const string element = get(player.vars, "element");
	if (truth(get(player.vars, "isInvulnerable")) || (!immuneElement.empty() && element == immuneElement)) {
		return;
	}

	for (Object *hazard : select(name, {})) {
		bool contact = false;
		if (name == "Lava") {
			// Landing on a solid lava tile counts as contact with its surface.
			const Box lava = box(*hazard, true);
			const Box body = box(player, true);
			contact = body.x < lava.x + lava.w && body.x + body.w > lava.x && body.y < lava.y + lava.h &&
			          body.y + body.h + 2.0 >= lava.y;
		} else {
			contact = touches(*hazard, player);
		}
		if (!contact) {
			continue;
		}

		player.vars["num_lives"] = number(numeric(get(player.vars, "num_lives")) - 1);
		playAnimation(player, element + "_hurt");
		sound("assets/Stereo/mp3/JDSherbert - Pixel Game Essentials SFX Pack - Damage 1.mp3",
		      "effect" + to_string(soundIndex++ % 16),
		      false,
		      100);
		player.timers["hurt_timer"] = player.age;
		player.vars["isInvulnerable"] = "True";
		state->hazardRespawn = true;
		return;
	}
}
