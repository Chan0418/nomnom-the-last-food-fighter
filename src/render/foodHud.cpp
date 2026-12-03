#include "game.hpp"
#include <cctype>

using namespace std;

// Use the active food and current bindings to build the ability prompts
optional<Game::FoodHud> Game::foodHud() {
	const auto player = find_if(state->objects.begin(), state->objects.end(), [](const Object &o) {
		return !o.gone && o.def->name == "player";
	});
	if (player == state->objects.end() || campaignIndex(state->layout->name) < 0) {
		return nullopt;
	}

	auto element = get(player->vars, "element");
	transform(element.begin(), element.end(), element.begin(), [](unsigned char c) {
		return char(tolower(c));
	});
	auto bindingLabel = [&](const char *action) {
		auto value = variable(string("Controls.") + action);
		if (value.empty()) {
			return wstring(L"Unbound");
		}
		if (value.size() == 1) {
			value[0] = char(toupper(static_cast<unsigned char>(value[0])));
		}
		if (value == "LShift") {
			value = "Left Shift";
		}
		if (value == "RShift") {
			value = "Right Shift";
		}
		return wide(value);
	};
	FoodHud hud;
	if (element == "earth") {
		hud.title = L"FRIES";
		hud.controls =
		    L"Kick [" + bindingLabel("kick") + L"]  Place platform [" + bindingLabel("make_platform") + L"]";
		hud.accent = D2D1::ColorF(0.98f, 0.73f, 0.39f);
	} else if (element == "fire") {
		hud.title = L"TOMYAM";
		hud.controls = L"Fireball [" + bindingLabel("attack") + L"]";
		hud.accent = D2D1::ColorF(1.f, 0.52f, 0.41f);
	} else if (element == "air") {
		hud.title = L"POPCORN";
		hud.controls = L"Double jump [" + bindingLabel("jump") + L"]  Dash [" + bindingLabel("dash") + L"]";
		hud.accent = D2D1::ColorF(0.58f, 0.88f, 1.f);
	} else if (element == "electric") {
		hud.title = L"ENERGY BAR";
		hud.controls = L"Dash [" + bindingLabel("dash") + L"]  Touch levers to activate";
		hud.accent = D2D1::ColorF(0.99f, 0.89f, 0.40f);
	} else {
		return nullopt;
	}

	// Use the first idle frame as the portrait for the active food
	const auto &animations = player->def->animations;
	const auto idleAnimation = find_if(animations.begin(), animations.end(), [&](const Animation &a) {
		return a.name == element + "_idle";
	});
	if (idleAnimation != animations.end() && !idleAnimation->frames.empty()) {
		hud.portrait = idleAnimation->frames.front().image;
	}
	return hud;
}

void Game::drawFoodHud(float scaleX, float scaleY) {
	const auto hud = foodHud();
	if (!hud || !textFactory || !textBrush) {
		return;
	}
	renderTarget->SetTransform(D2D1::Matrix3x2F::Scale(scaleX, scaleY));

	constexpr float x = 363, y = 34, w = 730, h = 110;
	if (const auto portrait = texture(hud->portrait)) {
		renderTarget->DrawBitmap(portrait,
		                         D2D1::RectF(x + 22, y + 19, x + 94, y + 91),
		                         1.f,
		                         D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
	}

	const auto title = D2D1::RectF(x + 110, y + 12, x + w - 14, y + 56);
	// Shrink long binding labels to fit the HUD width
	const double controlSize = min(24.0, (w - 135) / (0.62 * hud->controls.size()));
	const auto controls = D2D1::RectF(x + 110, y + 59, x + w - 14, y + h - 6);
	const auto shadow = D2D1::ColorF(0.03f, 0.05f, 0.06f, 0.95f);
	for (const float dx : {-2.f, 2.f}) {
		for (const float dy : {-2.f, 2.f}) {
			drawTextLabel(hud->title,
			              34,
			              shadow,
			              D2D1::RectF(title.left + dx, title.top + dy, title.right + dx, title.bottom + dy));
			drawTextLabel(
			    hud->controls,
			    controlSize,
			    shadow,
			    D2D1::RectF(
			        controls.left + dx, controls.top + dy, controls.right + dx, controls.bottom + dy));
		}
	}
	drawTextLabel(hud->title, 34, hud->accent, title);
	drawTextLabel(hud->controls, controlSize, D2D1::ColorF(0.95f, 0.97f, 0.94f), controls);
}
