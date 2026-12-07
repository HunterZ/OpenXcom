#pragma once
/*
 * OnScreenKeyboard - Wii-only on-screen keyboard overlay.
 *
 * Appears when a TextEdit is focused. Renders a QWERTY keyboard near the
 * focused input field, visually integrated with the game by reusing the
 * menu button font (FONT_SMALL) and the State's UI palette colours.
 *
 * Memory strategy: the cached background Surface and the 37 per-key
 * label Text objects are allocated once and held in static storage for
 * the application's lifetime. Opening/closing the keyboard repeatedly
 * therefore does not fragment the heap.
 */
#ifdef __wii__

#include "../Engine/Surface.h"
#include "../Engine/Font.h"
#include "../Engine/Game.h"
#include "../Engine/State.h"
#include "../Engine/Sound.h"
#include "../Engine/Screen.h"
#include "../Interface/Text.h"
#include <utility>

namespace OpenXcom
{
class TextEdit;

/**
 * On-screen keyboard overlay for the Wii.
 *
 * - Shown automatically when a TextEdit gains focus (via setModal);
 *   hidden when the TextEdit loses focus.
 * - Positioned below the focused input field (or above it if there is
 *   no room) so it never obscures the input.
 * - Blocks mouse events that land on the keyboard so clicks do not
 *   pass through to the base game.
 * - Injects synthetic SDL key events into the SDL queue, which are
 *   routed to the focused TextEdit by the normal state handling path.
 * - Three content pages: lowercase (abc), uppercase (ABC), symbols/digits (123).
 *   Page-select buttons in the function row switch pages explicitly.
 * - Function row: abc, ABC, 123, SPACE, DEL, CLR, OK (7 keys).
 * - Reuses TextButton::soundPress for audible key feedback.
 *
 * The keyboard is NOT added to any state's surface list. It is
 * blitted directly onto the screen BEFORE the cursor in Game::run(),
 * so the cursor remains visible on top of the keyboard.
 */
class OnScreenKeyboard
{
public:

	/// Creates the keyboard controller.
	OnScreenKeyboard();

	/// Cleans up the keyboard (static caches persist for app lifetime).
	~OnScreenKeyboard();

	/// One-time setup; creates the cached background and label Text
	/// objects and loads the click sound. Called after each mod load.
	/// If the keyboard was already initialized (restart case), the stale
	/// static caches are freed and re-initialized with the new mod's
	/// fonts, language, and sound.
	void init(Game *game);

	/// Frees the cached static resources (background Surface, label Text
	/// objects) and clears the shared sound reference. Called by init()
	/// before re-initialization when a restart is detected. Does NOT free
	/// the shared click sound (owned by Mod).
	void reset();

	/// Shows the keyboard for the given focused TextEdit, positioned near it.
	/// Pass 0 to hide the keyboard.
	void setModal(TextEdit *edit);

	/// Polls the active state for a focused TextEdit and shows/hides the
	/// keyboard accordingly. Called every frame from Game::run().
	void update(State *state);

	/// Is the keyboard currently displayed?
	bool isVisible() const { return _visible; }

	/// Is the given (screen-space) mouse position over the keyboard area?
	bool isMouseOver(int mx, int my) const;

	/// Consumes a mouse event that landed on the keyboard
	/// (highlights the key, plays sound, injects the appropriate event).
	void handleMouse(SDL_Event *ev);

	/// Draws the keyboard onto the screen surface at the current position.
	void blitTo(Screen *screen);

private:

	// ---- Layout constants ----
	static constexpr int KB_WIDTH = 320;
	static constexpr int KB_HEIGHT = 64;
	static constexpr int CONTENT_ROWS = 3;
	static constexpr int CONTENT_COLS = 10;
	static constexpr int CONTENT_KEYS = CONTENT_ROWS * CONTENT_COLS; // 30
	static constexpr int FUNC_KEYS = 7;
	static constexpr int TOTAL_KEYS = CONTENT_KEYS + FUNC_KEYS;      // 37

	static constexpr int KEY_W = 30;
	static constexpr int KEY_H = 13;
	static constexpr int GAP = 1;

	// Content rows: 10 keys × (30+1) = 310 wide. Centered in 320: (320-310)/2 = 5
	static constexpr int PADDING = 5;
	// Function row: 7 keys × (30+1) = 217 wide. Centered in 320: (320-217)/2 = 51
	static constexpr int FUNC_OFFSET = 51;

	// ---- Colour indices (into the active State's 256-entry palette) ----
	// Derived from the focused TextEdit's colour block so the keyboard
	// matches whatever UI theme is active (geoscape green, basescape, etc.).
	int _panelColor        = 0; // panel background (mid-dark tone)
	int _keyFaceColor      = 0; // key face (mid-tone)
	int _keyBorderColor    = 0; // key border (darkest shade)
	int _keyPressedColor   = 0; // pressed key face (lighter than face)
	int _labelColor        = 0; // key label text (brightest shade)
	int _labelPressedColor = 0; // label when key is pressed

	// ---- Static, app-lifetime layout data ----
	static const UCode s_lowerLayout[CONTENT_KEYS];   // 30 lowercase letters (last 4 empty)
	static const UCode s_upperLayout[CONTENT_KEYS];   // 30 uppercase letters (last 4 empty)
	static const UCode s_symbolLayout[CONTENT_KEYS];  // 30 symbols/digits

	// ---- Cached, app-lifetime graphics ----
	static Surface *s_background;         // cached keyboard base (rectangles)
	static Text *s_keyLabels[TOTAL_KEYS]; // cached per-key label Text objects
	static Sound *s_keySound;           // click sound (reused from menu buttons)
	static bool s_initialized;

	// ---- Per-instance state ----
	Game *_game        = nullptr;
	Font *_font        = nullptr;
	TextEdit *_modal   = nullptr;
	int _page          = 0;         // 0=lowercase, 1=uppercase, 2=symbols
	bool _visible      = false;
	int _heldKey       = -1;        // key index highlighted, -1 = none
	int _kbX           = 0;         // dynamic X position
	int _kbY           = KB_HEIGHT; // dynamic Y position
	int _colorBase     = -1;        // last applied color base; -1 = none yet

	// ---- Color computation from State palette ----
	void computeColors(State *state);
	void redrawBackground();

	// ---- Geometry / logic ----
	void buildCachedGraphics();
	void reposition(int mx, int my);
	int keyX(int idx) const;
	int keyY(int idx) const;
	UCode keyChar(int idx) const;
	int hitTest(int mx, int my) const;
	void activate(int idx);
	void injectKey(SDLKey key, UCode c);
	void refreshLabels();
	// Convert SDL screen coordinate pair into game "base" buffer equivalents
	std::pair<int, int> toBaseCoords(const int mx, const int my) const;
};
} // namespace OpenXcom

#endif // __wii__
