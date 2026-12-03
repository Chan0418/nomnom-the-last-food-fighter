#include "game.hpp"

using namespace std;

namespace {
float component(int value) {
	return clamp(value, 0, 255) / 255.f;
}

D2D1_COLOR_F color(int r, int g, int b, double opacity = 255) {
	return D2D1::ColorF(component(r), component(g), component(b), component(int(opacity)));
}
} // namespace

// Cache Direct2D textures by asset name and tint
ID2D1Bitmap *Game::texture(const string &name, int r, int g, int b) {
	if (name.empty()) {
		return nullptr;
	}
	auto [entry, added] = textures.try_emplace(tuple{name, r, g, b});
	if (!added) {
		return entry->second.Get();
	}
	auto bitmap = image(name);
	if (!bitmap) {
		return nullptr;
	}

	const auto w = bitmap->GetWidth(), h = bitmap->GetHeight();
	Gdiplus::Rect bounds(0, 0, int(w), int(h));
	Gdiplus::BitmapData pixels{};
	if (bitmap->LockBits(&bounds, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &pixels) !=
	    Gdiplus::Ok) {
		return nullptr;
	}
	const auto pitch = w * 4;
	vector<BYTE> buffer(pitch * h);
	for (UINT y = 0; y < h; ++y) {
		const auto *src = static_cast<const BYTE *>(pixels.Scan0) + ptrdiff_t(y) * pixels.Stride;
		auto *dst = buffer.data() + pitch * y;
		for (UINT x = 0; x < pitch; x += 4) {
			dst[x] = BYTE(src[x] * b / 255);
			dst[x + 1] = BYTE(src[x + 1] * g / 255);
			dst[x + 2] = BYTE(src[x + 2] * r / 255);
			dst[x + 3] = src[x + 3];
		}
	}
	bitmap->UnlockBits(&pixels);
	const auto properties = D2D1::BitmapProperties(
	    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
	renderTarget->CreateBitmap(
	    D2D1::SizeU(w, h), buffer.data(), pitch, properties, entry->second.GetAddressOf());
	return entry->second.Get();
}

// Scroll the background using a fraction of the followed camera movement
double Game::parallaxOffset(const Object &object) {
	const auto &behavior = object.behavior("Parallax::HorizontalTiledSpriteParallax");
	const auto &followed = camera(get(behavior, "FollowedLayer"));
	const auto &own = camera(object.layer);
	return (followed.x - width / 2) * numeric(get(behavior, "ParallaxFactor")) +
	       (own.zoom - 1) * width / (2 * own.zoom);
}

void Game::drawObject(Object &object, float scaleX, float scaleY) {
	if (object.hidden || object.gone) {
		return;
	}
	auto &layerCamera = camera(object.layer);
	auto bounds = box(object);
	const bool parallax = !object.behavior("Parallax::HorizontalTiledSpriteParallax").empty();
	if (parallax) {
		bounds.x = layerCamera.x - width / (2 * layerCamera.zoom);
		bounds.w = width / layerCamera.zoom;
	}
	const float x = float((bounds.x - layerCamera.x) * layerCamera.zoom + width / 2);
	const float y = float((bounds.y - layerCamera.y) * layerCamera.zoom + height / 2);
	const float w = float(bounds.w), h = float(bounds.h);
	if (object.angle == 0 &&
	    (x + w * layerCamera.zoom < 0 || x > width || y + h * layerCamera.zoom < 0 || y > height)) {
		return;
	}

	// Apply the sprite transform before camera zoom and window scaling
	auto transform = D2D1::Matrix3x2F::Identity();
	if (object.flip) {
		transform = D2D1::Matrix3x2F::Scale(-1.f, 1.f, D2D1::Point2F(w / 2, h / 2));
	}
	if (object.angle != 0) {
		transform = transform * D2D1::Matrix3x2F::Rotation(float(object.angle), D2D1::Point2F(w / 2, h / 2));
	}
	transform = transform * D2D1::Matrix3x2F::Scale(float(layerCamera.zoom), float(layerCamera.zoom)) *
	            D2D1::Matrix3x2F::Translation(x, y) * D2D1::Matrix3x2F::Scale(scaleX, scaleY);
	renderTarget->SetTransform(transform);
	const auto frame = object.frame();
	if (auto bitmap = texture(frame ? frame->image : object.def->texture)) {
		const auto rect = D2D1::RectF(0, 0, w, h);
		if (object.def->type.find("TiledSprite") != string::npos) {
			if (!tileBrush) {
				const auto props =
				    D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_WRAP,
				                                D2D1_EXTEND_MODE_WRAP,
				                                D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
				renderTarget->CreateBitmapBrush(bitmap, props, tileBrush.GetAddressOf());
			}
			if (tileBrush) {
				tileBrush->SetBitmap(bitmap);
				const auto offset = parallax ? fmod(parallaxOffset(object), bitmap->GetSize().width) : 0;
				tileBrush->SetTransform(D2D1::Matrix3x2F::Translation(float(-offset), 0));
				renderTarget->FillRectangle(rect, tileBrush.Get());
			}
		} else {
			renderTarget->DrawBitmap(bitmap, rect, 1, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
		}
	}
	if (object.def->type.find("Text") == string::npos || object.text.empty()) {
		return;
	}

	const auto content = wide(object.text);
	auto &face = font(object.def->font);
	int r = 255, g = 255, b = 255;
	if (!object.def->tint.empty()) {
		sscanf_s(object.def->tint.c_str(), "%d;%d;%d", &r, &g, &b);
	}
	auto scale = object.def->scale;
	const auto alpha = float(object.def->opacity / 255);
	auto atlas = texture(object.def->atlas, r, g, b);
	// Draw the original pixel font from its glyph atlas
	if (atlas && !face.glyphs.empty()) {
		double left = 0, top = 0;
		const bool centerLine =
		    object.sized && object.def->align == "center" && content.find(L'\n') == wstring::npos;
		if (centerLine) {
			double advance = 0, minX = 0, maxX = 0;
			for (const auto ch : content) {
				const auto glyph = face.glyphs.find(ch);
				if (glyph == face.glyphs.end()) {
					continue;
				}
				const auto &glyphMetrics = glyph->second;
				if (glyphMetrics.w > 0) {
					minX = min(minX, advance + glyphMetrics.dx);
					maxX = max(maxX, advance + glyphMetrics.dx + glyphMetrics.w);
				}
				advance += glyphMetrics.advance;
			}
			const auto unscaledWidth = maxX - minX;
			if (unscaledWidth > 0) {
				scale = min(scale, max(1.0, (w - 12) / unscaledWidth));
			}
			left = (w - unscaledWidth * scale) / 2 - minX * scale;
		}
		for (auto ch : content) {
			if (ch == L'\n' || (!centerLine && object.sized && left > w - 15 && ch == L' ')) {
				left = 0;
				top += face.line * scale;
				continue;
			}
			const auto glyph = face.glyphs.find(ch);
			if (glyph == face.glyphs.end()) {
				continue;
			}
			const auto &glyphMetrics = glyph->second;
			if (glyphMetrics.w && glyphMetrics.h) {
				const auto destX = left + glyphMetrics.dx * scale, destY = top + glyphMetrics.dy * scale;
				renderTarget->DrawBitmap(atlas,
				                         D2D1::RectF(float(destX),
				                                     float(destY),
				                                     float(destX + glyphMetrics.w * scale),
				                                     float(destY + glyphMetrics.h * scale)),
				                         alpha,
				                         D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR,
				                         D2D1::RectF(float(glyphMetrics.x),
				                                     float(glyphMetrics.y),
				                                     float(glyphMetrics.x + glyphMetrics.w),
				                                     float(glyphMetrics.y + glyphMetrics.h)));
			}
			left += glyphMetrics.advance * scale;
		}
	} else {
		drawTextLabel(content,
		              object.def->fontSize * scale,
		              color(r, g, b, object.def->opacity),
		              D2D1::RectF(0, 0, float(width), float(height)),
		              D2D1_DRAW_TEXT_OPTIONS_NONE);
	}
}

void Game::drawTextLabel(const wstring &content, double fontSize, D2D1_COLOR_F tint, D2D1_RECT_F bounds,
                         D2D1_DRAW_TEXT_OPTIONS options) {
	if (!textFactory || !textBrush) {
		return;
	}
	auto [format, added] = textFormats.try_emplace(fontSize);
	if (added) {
		textFactory->CreateTextFormat(L"Consolas",
		                              nullptr,
		                              DWRITE_FONT_WEIGHT_NORMAL,
		                              DWRITE_FONT_STYLE_NORMAL,
		                              DWRITE_FONT_STRETCH_NORMAL,
		                              float(fontSize),
		                              L"",
		                              format->second.GetAddressOf());
		if (format->second) {
			format->second->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
		}
	}
	if (format->second) {
		textBrush->SetColor(tint);
		renderTarget->DrawText(
		    content.data(), UINT32(content.size()), format->second.Get(), bounds, textBrush.Get(), options);
	}
}

void Game::draw(int w, int h) {
	if (w <= 0 || h <= 0 || !state || videoWindow) {
		return;
	}
	// The first gameplay update installs the camera zoom and starts the scene.
	if (state->tick == 0 && campaignIndex(state->layout->name) >= 0) {
		return;
	}
	const auto size = D2D1::SizeU(w, h);
	if (!renderTarget) {
		if (!renderFactory &&
		    FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, renderFactory.GetAddressOf()))) {
			return;
		}
		if (!textFactory) {
			DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
			                    __uuidof(IDWriteFactory),
			                    reinterpret_cast<IUnknown **>(textFactory.GetAddressOf()));
		}
		auto props = D2D1::RenderTargetProperties();
		props.dpiX = props.dpiY = 96;
		if (FAILED(renderFactory->CreateHwndRenderTarget(
		        props,
		        D2D1::HwndRenderTargetProperties(window, size, D2D1_PRESENT_OPTIONS_IMMEDIATELY),
		        renderTarget.GetAddressOf()))) {
			return;
		}
		renderTarget->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), textBrush.GetAddressOf());
		renderTarget->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
	} else if (auto current = renderTarget->GetPixelSize();
	           current.width != size.width || current.height != size.height) {
		if (FAILED(renderTarget->Resize(size))) {
			resetRenderer();
			return;
		}
	}
	prepareTextures();
	renderTarget->BeginDraw();
	renderTarget->Clear(color(state->layout->r, state->layout->g, state->layout->b));
	const float scaleX = float(w / width), scaleY = float(h / height);
	for (auto &layer : state->layout->layers) {
		vector<Object *> order;
		for (auto &o : state->objects) {
			if (!o.gone && !o.hidden && o.layer == layer) {
				order.push_back(&o);
			}
		}
		stable_sort(order.begin(), order.end(), [](auto a, auto b) { return a->z < b->z; });
		for (auto o : order) {
			drawObject(*o, scaleX, scaleY);
		}
	}
	drawFoodHud(scaleX, scaleY);
	if (FAILED(renderTarget->EndDraw())) {
		resetRenderer();
	}
}

// Prepare sprite textures before drawing the active layout
void Game::prepareTextures() {
	if (preparedLayout == state->layout) {
		return;
	}
	preparedLayout = state->layout;
	auto load = [&](const Definition &def) {
		if (!def.texture.empty()) {
			texture(def.texture);
		}
		for (const auto &animation : def.animations) {
			for (const auto &frame : animation.frames) {
				texture(frame.image);
			}
		}
	};
	for (const auto &object : state->objects) {
		load(*object.def);
	}
	for (const char *name : {"Fireball", "Chain", "Wood_Platform"}) {
		const auto found = preparedLayout->objects.find(name);
		if (found != preparedLayout->objects.end()) {
			load(found->second);
		}
	}
}

void Game::resetRenderer() {
	preparedLayout = nullptr;
	tileBrush.Reset();
	textBrush.Reset();
	textures.clear();
	renderTarget.Reset();
}
