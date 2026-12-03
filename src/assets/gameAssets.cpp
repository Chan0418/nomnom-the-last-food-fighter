#include "game.hpp"
#include <fstream>
#include <sstream>

using namespace std;

using namespace Gdiplus;

// Resolve an imported resource name to its file in the asset folder
filesystem::path Game::path(const string &name) const {
	auto found = project.resources.find(name);
	auto relative = filesystem::path(wide(found == project.resources.end() ? name : found->second));
	if (!name.empty() && !filesystem::exists(root / relative)) {
		auto fallback = root / L"assets" / relative.filename();
		if (filesystem::exists(fallback)) {
			return fallback;
		}
	}
	return root / relative;
}
// Cache each decoded image so repeated sprites share the same bitmap
Bitmap *Game::image(const string &name) {
	if (name.empty()) {
		return nullptr;
	}
	auto [cacheEntry, firstLoad] = images.try_emplace(name);
	if (firstLoad) {
		auto loadedImage = make_unique<Bitmap>(path(name).c_str());
		if (loadedImage->GetLastStatus() == Ok) {
			cacheEntry->second = move(loadedImage);
		}
	}
	return cacheEntry->second.get();
}
// Read the line height and glyph metrics used by the bitmap font renderer
BitmapFont &Game::font(const string &name) {
	auto [cacheEntry, firstLoad] = fonts.try_emplace(name);
	if (!firstLoad) {
		return cacheEntry->second;
	}
	ifstream input(path(name));
	string row;
	while (getline(input, row)) {
		if (row.rfind("common ", 0) != 0 && row.rfind("char ", 0) != 0) {
			continue;
		}
		Vars fields;
		istringstream line(row);
		for (string part; line >> part;) {
			auto equals = part.find('=');
			if (equals != string::npos) {
				fields[part.substr(0, equals)] = part.substr(equals + 1);
			}
		}
		auto readMetric = [&](const char *key) { return numeric(get(fields, key)); };
		if (fields.count("lineHeight")) {
			cacheEntry->second.line = max(1.0, readMetric("lineHeight"));
		}
		if (fields.count("id")) {
			cacheEntry->second.glyphs[wchar_t(readMetric("id"))] = {int(readMetric("x")),
			                                                        int(readMetric("y")),
			                                                        int(readMetric("width")),
			                                                        int(readMetric("height")),
			                                                        readMetric("xoffset"),
			                                                        readMetric("yoffset"),
			                                                        readMetric("xadvance")};
		}
	}
	return cacheEntry->second;
}
