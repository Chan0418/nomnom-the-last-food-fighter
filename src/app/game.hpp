#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <mfplay.h>
#include <filesystem>
#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <set>
#include <tuple>
#include <algorithm>
#include <cmath>
#include <functional>
#include "gameData.hpp"
#include "mediaEvents.hpp"

constexpr double width = 1920, height = 1080, radians = 3.141592653589793 / 180;
std::wstring wide(const std::string &);
std::string number(double);
std::string get(const Vars &, const std::string &);
double numeric(const std::string &);
bool truth(const std::string &);
struct Camera {
	double x = width / 2, y = height / 2, zoom = 1, speed = -1;
};
struct Box {
	double x, y, w, h;
};
struct Tween {
	bool horizontal;
	double from, to, start, duration;
};
struct Object {
	const Definition *def;
	std::string layer, text;
	double x, y, w, h, angle, startX, startY, oldX, vx = 0, vy = 0, animTime = 0, age = 0;
	double jumpSpeed = 0, jumpTime = 0;
	bool sustainingJump = false;
	double shot = 0, dash = 0, dashCooldown = 0;
	int placementIndex = -1;
	int z, animation = 0, air = 0, airMax = 0;
	bool gone = false, hidden = false, flip = false, floor = false, jump = false, canJump = false;
	bool sized = false, boid = false;
	Point target{};
	Vars vars;
	std::map<std::string, double> timers;
	std::map<std::string, Tween> tweens;
	const Vars &behavior(const std::string &) const;
	const Animation *anim() const;
	const Frame *frame() const;
};
struct State {
	const Layout *layout;
	std::deque<Object> objects;
	std::map<std::string, std::vector<size_t>> objectsByName;
	std::vector<size_t> solidPlatforms;
	std::map<std::string, Camera> cameras;
	std::map<const Instruction *, unsigned> once;
	std::map<std::string, double> timers;
	Vars vars;
	unsigned tick = 0;
	std::optional<unsigned> lastDashInputTick;
	double time = 0, scale = 1, runSeconds = 0;
	std::string lastCheckpoint;
	std::set<int> removedPlacements;
	bool resumed = false, hazardRespawn = false;
	std::deque<Point> safeGround;
	const std::vector<std::string> *dialogue = nullptr;
	size_t line = 0, clip = 0;
};
using Picks = std::map<std::string, std::vector<Object *>>;
struct Glyph {
	int x = 0, y = 0, w = 0, h = 0;
	double dx = 0, dy = 0, advance = 0;
};
struct BitmapFont {
	double line = 20;
	std::map<wchar_t, Glyph> glyphs;
};

class Game {
  public:
	Game(HWND window, std::filesystem::path path);
	~Game();
	void enter(const std::string &, bool push = false);
	void update();
	void draw(int, int);
	void resize(int, int);
	void skipIntro() {
		introSkipped = true;
	}
	bool drawIntroButton(const DRAWITEMSTRUCT &);
	void key(unsigned, bool);
	void mouse(bool down);

  private:
	HWND window;
	std::filesystem::path root;
	Project project;
	Vars globals;
	std::deque<State> states;
	State *state = nullptr;
	std::map<std::string, std::unique_ptr<Gdiplus::Bitmap>> images;
	std::map<std::string, BitmapFont> fonts;
	std::array<bool, 256> keys{}, previous{};
	std::string lastKey;
	std::string next, saveRequest;
	std::map<std::string, double> bestTimes;
	std::string finishedLevel;
	double finishedTime = 0;
	bool personalBest = false;
	bool push = false, pop = false, quit = false;
	unsigned soundIndex = 0;
	IMFPMediaPlayer *video = nullptr;
	MediaEvents *videoEvents = nullptr;
	HWND videoWindow = nullptr;
	HWND introSkipButton = nullptr;
	bool introSkipped = false;
	int windowW = 0, windowH = 0;
	double dt = 1.0 / 60;
	std::filesystem::path path(const std::string &) const;
	Gdiplus::Bitmap *image(const std::string &);
	BitmapFont &font(const std::string &);
	Object *create(const Placement &);
	void indexObject(size_t);
	std::vector<Object *> select(const std::string &, const Picks &);
	std::string eval(const std::string &, const Picks &, Object * = nullptr);
	std::string index(const std::string &, const Picks &, Object *);
	std::string variable(const std::string &) const;
	void setVariable(const std::string &, const std::string &, const std::string &);
	void events(const std::vector<Event> &, const Picks &);
	bool condition(const Instruction &, Picks &);
	void action(const Instruction &, Picks &);
	void physics();
	bool isSafeGround(Object &player);
	void rememberSafeGround();
	void respawnFromHazard();
	void moveX(Object &, double);
	Box box(Object &, bool collision = false);
	bool touches(Object &, Object &);
	bool earthKickReach(Object &, Object &);
	void enemyContact();
	void runGameplayRule(GameplayRule, const Picks &);
	void playAnimation(Object &, const std::string &);
	void movePlayer(Object &, bool left);
	void jumpPlayer(Object &);
	void updateEarthKick(Object &);
	void dashPlayer(Object &);
	void firePlayerShot(Object &);
	void updateOrchidOwls(Object &, const Picks &);
	void fireOwlVolley(Object &);
	void checkHazard(Object &, const std::string &name, const std::string &immuneElement = "");
	void settleFireAnimation();
	Point point(Object &, const std::string &);
	Camera &camera(const std::string &);
	Point cursor(const std::string &);
	struct AudioTrack {
		std::string file;
		int volume;
		bool loop, paused = false, playing = false;
		Microsoft::WRL::ComPtr<MediaEvents> events;
		Microsoft::WRL::ComPtr<IMFPMediaPlayer> player;
	};
	std::map<std::string, AudioTrack> audioTracks;
	bool openAudio(AudioTrack &);
	void updateAudio();
	void pauseMusic(const std::string &, bool);
	void sound(const std::string &, const std::string &, bool, int);
	void videoPlay(const std::string &);
	void videoStop();
	bool videoEnded();
	int campaignIndex(const std::string &) const;
	std::filesystem::path progressFolder() const;
	void loadBestTimes();
	void loadControls();
	void saveControls();
	void saveAutosave(const std::string &layout, const Object *player = nullptr, bool newCampaign = false);
	void autosaveCheckpoint(const std::string &, const Picks &);
	bool continueCampaign();
	void finishRun();
	void showRunTimes();
	void save();
	void restore();
	std::string line() const;
	Microsoft::WRL::ComPtr<ID2D1Factory> renderFactory;
	Microsoft::WRL::ComPtr<IDWriteFactory> textFactory;
	Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> renderTarget;
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> textBrush;
	Microsoft::WRL::ComPtr<ID2D1BitmapBrush> tileBrush;
	void resetRenderer();
	const Layout *preparedLayout = nullptr;
	void prepareTextures();
	std::map<std::tuple<std::string, int, int, int>, Microsoft::WRL::ComPtr<ID2D1Bitmap>> textures;
	std::map<double, Microsoft::WRL::ComPtr<IDWriteTextFormat>> textFormats;
	ID2D1Bitmap *texture(const std::string &, int r = 255, int g = 255, int b = 255);
	double parallaxOffset(const Object &);
	void drawObject(Object &, float scaleX, float scaleY);
	void drawTextLabel(const std::wstring &, double, D2D1_COLOR_F, D2D1_RECT_F,
	                   D2D1_DRAW_TEXT_OPTIONS options = D2D1_DRAW_TEXT_OPTIONS_CLIP);
	struct FoodHud {
		std::string portrait;
		std::wstring title, controls;
		D2D1_COLOR_F accent;
	};
	std::optional<FoodHud> foodHud();
	void drawFoodHud(float scaleX, float scaleY);
	bool keyState(const std::string &, int) const;
};
